#include "BossDC2w.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossDC2w::prepare(double sampleRate, int /*maxBlockSize*/, int /*numChannels*/)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    for (auto& dl : delayLines)
        dl.assign(kDelaySize, 0.0f);

    bypassMixSmoother.reset(currentSampleRate, 0.008);
    depthMsSmoother.reset(currentSampleRate, 0.025);
    rateHzSmoother.reset(currentSampleRate, 0.025);

    setButtonIndex(buttonIndex);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    reset();
}

void BossDC2w::reset()
{
    for (auto& dl : delayLines)
        std::fill(dl.begin(), dl.end(), 0.0f);

    writePos = 0;
    lfoPhase = 0.0f;
    lpfState = { 0.0f, 0.0f };
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossDC2w::setButtonIndex(int newButtonIndex) noexcept
{
    buttonIndex = juce::jlimit(0, 3, newButtonIndex);
    static constexpr std::array<float, 4> kRatesHz  {{ 0.35f, 0.50f, 0.68f, 0.88f }};
    static constexpr std::array<float, 4> kDepthsMs {{ 0.65f, 1.15f, 1.75f, 2.45f }};
    rateHzSmoother.setTargetValue(kRatesHz[static_cast<std::size_t>(buttonIndex)]);
    depthMsSmoother.setTargetValue(kDepthsMs[static_cast<std::size_t>(buttonIndex)]);
}

void BossDC2w::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    bypassMixSmoother.setTargetValue(bypassed ? 0.0f : 1.0f);
}

float BossDC2w::readCubic(const std::vector<float>& buf, float exactPos) noexcept
{
    const float wrapped = std::fmod(exactPos, static_cast<float>(kDelaySize));
    const float pos     = (wrapped < 0.0f) ? (wrapped + static_cast<float>(kDelaySize)) : wrapped;
    const int i1        = static_cast<int>(pos) & kDelayMask;
    const float f       = pos - std::floor(pos);

    const float y0 = buf[static_cast<std::size_t>((i1 - 1) & kDelayMask)];
    const float y1 = buf[static_cast<std::size_t>(i1)];
    const float y2 = buf[static_cast<std::size_t>((i1 + 1) & kDelayMask)];
    const float y3 = buf[static_cast<std::size_t>((i1 + 2) & kDelayMask)];

    const float c0 = -f * (f - 1.0f) * (f - 2.0f) / 6.0f;
    const float c1 = (f + 1.0f) * (f - 1.0f) * (f - 2.0f) * 0.5f;
    const float c2 = -(f + 1.0f) * f * (f - 2.0f) * 0.5f;
    const float c3 = (f + 1.0f) * f * (f - 1.0f) / 6.0f;

    return c0 * y0 + c1 * y1 + c2 * y2 + c3 * y3;
}

void BossDC2w::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    const bool isSdd320     = (voicing == Voicing::SDD320);
    const float baseDelayMs = isSdd320 ? 5.2f : 6.0f;
    const float lpfCutoff   = isSdd320 ? 13500.0f : 9500.0f;
    const float lpfAlpha    = 1.0f - std::exp(-2.0f * std::numbers::pi_v<float> * lpfCutoff / static_cast<float>(currentSampleRate));
    const float wetGain     = isSdd320 ? 0.56f : 0.48f;
    const float dryGain     = isSdd320 ? 0.78f : 0.82f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float mix     = bypassMixSmoother.getNextValue();
        const float rateHz  = rateHzSmoother.getNextValue();
        const float depthMs = depthMsSmoother.getNextValue();

        lfoPhase += rateHz / static_cast<float>(currentSampleRate);
        if (lfoPhase >= 1.0f)
            lfoPhase -= 1.0f;

        // Triangle LFO (-1..+1) for classic Dimension C pitch-stable sweep
        const float triA = 4.0f * std::abs(lfoPhase - 0.5f) - 1.0f;
        const float triB = -triA;

        const float dSamplesA = (baseDelayMs + triA * depthMs) * 0.001f * static_cast<float>(currentSampleRate);
        const float dSamplesB = (baseDelayMs + triB * depthMs) * 0.001f * static_cast<float>(currentSampleRate);

        const float inL = buffer.getSample(0, n);
        const float inR = (numChannels > 1) ? buffer.getSample(1, n) : inL;

        delayLines[0][static_cast<std::size_t>(writePos)] = inL;
        delayLines[1][static_cast<std::size_t>(writePos)] = inR;

        const float tapLA = readCubic(delayLines[0], static_cast<float>(writePos) - dSamplesA);
        const float tapRB = readCubic(delayLines[1], static_cast<float>(writePos) - dSamplesB);

        // Classic Dimension cross-matrixed stereo sum (zero pitch wobble in mono, wide 3D in stereo)
        lpfState[0] += lpfAlpha * ((tapLA - 0.35f * tapRB) - lpfState[0]);
        lpfState[1] += lpfAlpha * ((tapRB - 0.35f * tapLA) - lpfState[1]);

        const float activeL = dryGain * inL + wetGain * lpfState[0];
        const float activeR = dryGain * inR + wetGain * lpfState[1];

        buffer.setSample(0, n, inL * (1.0f - mix) + activeL * mix);
        if (numChannels > 1)
            buffer.setSample(1, n, inR * (1.0f - mix) + activeR * mix);

        writePos = (writePos + 1) & kDelayMask;
    }
}

} // namespace BossBD2Sim::DSP
