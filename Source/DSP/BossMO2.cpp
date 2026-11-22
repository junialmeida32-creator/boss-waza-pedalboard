#include "BossMO2.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossMO2::prepare(double sampleRate, int /*maxBlockSize*/, int /*numChannels*/)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    for (auto& dl : detuneDelays)
        dl.assign(kDelaySize, 0.0f);

    balanceSmoother.reset(currentSampleRate, 0.015);
    toneSmoother.reset(currentSampleRate, 0.015);
    detuneSmoother.reset(currentSampleRate, 0.015);
    bypassMixSmoother.reset(currentSampleRate, 0.008);

    balanceSmoother.setCurrentAndTargetValue(balance);
    toneSmoother.setCurrentAndTargetValue(0.55f);
    detuneSmoother.setCurrentAndTargetValue(0.45f);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    reset();
}

void BossMO2::reset()
{
    for (auto& dl : detuneDelays)
        std::fill(dl.begin(), dl.end(), 0.0f);

    writePos  = 0;
    lfoPhase  = 0.0f;
    dcInPrev  = 0.0f;
    dcOutPrev = 0.0f;
    prevMono  = 0.0f;
    subSign   = 1.0f;
    envFollow = 0.0f;
    subLp1    = 0.0f;
    subLp2    = 0.0f;
    toneLp1   = { 0.0f, 0.0f };
    toneLp2   = { 0.0f, 0.0f };

    balanceSmoother.setCurrentAndTargetValue(balance);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossMO2::setBalance(float newBalance) noexcept
{
    balance = juce::jlimit(0.0f, 1.0f, newBalance);
    balanceSmoother.setTargetValue(balance);
}

void BossMO2::setTone(float newTone) noexcept
{
    toneSmoother.setTargetValue(juce::jlimit(0.0f, 1.0f, newTone));
}

void BossMO2::setDetune(float newDetune) noexcept
{
    detuneSmoother.setTargetValue(juce::jlimit(0.0f, 1.0f, newDetune));
}

void BossMO2::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    bypassMixSmoother.setTargetValue(bypassed ? 0.0f : 1.0f);
}

float BossMO2::readLinear(const std::vector<float>& buf, float exactPos) noexcept
{
    const float wrapped = std::fmod(exactPos, static_cast<float>(kDelaySize));
    const float pos     = (wrapped < 0.0f) ? (wrapped + static_cast<float>(kDelaySize)) : wrapped;
    const int i0        = static_cast<int>(pos) & kDelayMask;
    const int i1        = (i0 + 1) & kDelayMask;
    const float frac    = pos - std::floor(pos);
    return buf[static_cast<std::size_t>(i0)] * (1.0f - frac)
         + buf[static_cast<std::size_t>(i1)] * frac;
}

void BossMO2::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    constexpr float kTwoPi   = 2.0f * std::numbers::pi_v<float>;
    constexpr float kDcCoeff = 0.994f;
    const float sr           = static_cast<float>(currentSampleRate);

    const float envAttack  = 1.0f - std::exp(-1.0f / (0.005f * sr));
    const float envRelease = 1.0f - std::exp(-1.0f / (0.060f * sr));
    const float subAlpha   = 1.0f - std::exp(-kTwoPi * 280.0f / sr);
    const float lfoInc     = 0.85f / sr;

    const float oct2Gain = (mode == Mode::Mode1) ? 0.55f : (mode == Mode::Mode2 ? 1.15f : 0.85f);
    const float harm3Gain = (mode == Mode::Mode1) ? 0.35f : (mode == Mode::Mode2 ? 0.42f : 0.30f);
    const float subGain  = (mode == Mode::Mode3) ? 0.72f : 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float bal = balanceSmoother.getNextValue();
        const float ton = toneSmoother.getNextValue();
        const float det = detuneSmoother.getNextValue();
        const float mix = bypassMixSmoother.getNextValue();

        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0f)
            lfoPhase -= 1.0f;

        const float inL  = buffer.getSample(0, n);
        const float inR  = (numChannels > 1) ? buffer.getSample(1, n) : inL;
        const float mono = 0.5f * (inL + inR);

        // Smooth input envelope for natural level-proportional harmonic generation
        const float absIn = std::abs(mono);
        envFollow += (absIn > envFollow ? envAttack : envRelease) * (absIn - envFollow);
        const float normScale = 1.0f / std::max(0.08f, envFollow);

        // Quadratic (2f) + odd (3f) harmonic overtone generator (DC-blocked full-wave + tanh cube)
        const float normSig = std::clamp(mono * normScale, -1.5f, 1.5f);
        const float oct2Raw = (std::abs(mono) + 0.5f * mono * normSig) * oct2Gain;
        const float dcOut   = oct2Raw - dcInPrev + kDcCoeff * dcOutPrev;
        dcInPrev            = oct2Raw;
        dcOutPrev           = std::isfinite(dcOut) ? dcOut : 0.0f;

        const float harm3   = std::tanh(normSig * normSig * mono * 1.4f) * harm3Gain;

        // Smoothed sub-octave divider (positive-going zero-crossing flip-flop)
        if (prevMono <= 0.0f && mono > 0.0f)
            subSign = -subSign;
        prevMono = mono;

        const float subRaw = subSign * envFollow * 1.15f;
        subLp1 += subAlpha * (subRaw - subLp1);
        subLp2 += subAlpha * (subLp1 - subLp2);

        const float overtoneMono = dcOutPrev + harm3 + subLp2 * subGain;

        // Write synthesized overtone to dual stereo detune buffers
        detuneDelays[0][static_cast<std::size_t>(writePos)] = overtoneMono;
        detuneDelays[1][static_cast<std::size_t>(writePos)] = overtoneMono;

        const float modL = std::sin(kTwoPi * lfoPhase);
        const float modR = std::cos(kTwoPi * lfoPhase);
        const float delL = (5.0f + 1.6f * det * modL) * 0.001f * sr;
        const float delR = (5.0f - 1.6f * det * modR) * 0.001f * sr;

        const float toneHz = 1800.0f * std::pow(12000.0f / 1800.0f, ton);
        const float toneA  = 1.0f - std::exp(-kTwoPi * toneHz / sr);

        for (int ch = 0; ch < std::min(2, numChannels); ++ch)
        {
            const float delPos = static_cast<float>(writePos) - (ch == 0 ? delL : delR);
            const float rawWet = readLinear(detuneDelays[static_cast<std::size_t>(ch)], delPos);

            toneLp1[static_cast<std::size_t>(ch)] += toneA * (rawWet - toneLp1[static_cast<std::size_t>(ch)]);
            toneLp2[static_cast<std::size_t>(ch)] += toneA * (toneLp1[static_cast<std::size_t>(ch)] - toneLp2[static_cast<std::size_t>(ch)]);

            const float drySample = (ch == 0) ? inL : inR;
            const float wetSample = toneLp2[static_cast<std::size_t>(ch)];
            const float active    = drySample * (1.0f - bal) + (drySample * 0.35f + wetSample * 1.15f) * bal;
            const float outSample = drySample * (1.0f - mix) + active * mix;

            buffer.setSample(ch, n, outSample);
        }

        writePos = (writePos + 1) & kDelayMask;
    }
}

} // namespace BossBD2Sim::DSP
