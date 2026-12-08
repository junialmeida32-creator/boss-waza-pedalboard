#include "BossCEB3.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

float BossCEB3::mapLowFilterHz(float norm) noexcept
{
    const float clamped = juce::jlimit(0.0f, 1.0f, norm);
    // Logarithmic sweep from 80 Hz to 800 Hz
    return 80.0f * std::pow(10.0f, clamped);
}

void BossCEB3::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
    spec.numChannels      = 1;

    lastCutoffHz = -1.0f;
    const float initHz = mapLowFilterHz(targetLowFilter);
    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        lowCrossoverLP[ch].prepare(spec);
        lowCrossoverLP[ch].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowCrossoverLP[ch].setCutoffFrequency(initHz);
        lowCrossoverLP[ch].setResonance(0.5f);

        highCrossoverHP[ch].prepare(spec);
        highCrossoverHP[ch].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        highCrossoverHP[ch].setCutoffFrequency(initHz);
        highCrossoverHP[ch].setResonance(0.5f);
    }

    for (auto* sm : { &eLevelSm, &lowFilterSm, &rateSm, &depthSm })
        sm->reset(currentSampleRate, 0.020);
    wetMixSmooth.reset(currentSampleRate, 0.008);

    reset();
}

void BossCEB3::reset()
{
    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        lowCrossoverLP[ch].reset();
        highCrossoverHP[ch].reset();
        delayLines[ch].fill(0.0f);
    }

    writePos = 0;
    lfoPhase = 0.0f;

    eLevelSm.setCurrentAndTargetValue(targetELevel);
    lowFilterSm.setCurrentAndTargetValue(targetLowFilter);
    rateSm.setCurrentAndTargetValue(targetRate);
    depthSm.setCurrentAndTargetValue(targetDepth);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    wasBypassed = bypassed;
}

void BossCEB3::setEffectLevel(float normalized) noexcept
{
    targetELevel = juce::jlimit(0.0f, 1.0f, normalized);
    eLevelSm.setTargetValue(targetELevel);
}

void BossCEB3::setLowFilter(float normalized) noexcept
{
    targetLowFilter = juce::jlimit(0.0f, 1.0f, normalized);
    lowFilterSm.setTargetValue(targetLowFilter);
}

void BossCEB3::setRate(float normalized) noexcept
{
    targetRate = juce::jlimit(0.0f, 1.0f, normalized);
    rateSm.setTargetValue(targetRate);
}

void BossCEB3::setDepth(float normalized) noexcept
{
    targetDepth = juce::jlimit(0.0f, 1.0f, normalized);
    depthSm.setTargetValue(targetDepth);
}

void BossCEB3::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

float BossCEB3::readDelayLinear(int ch, float delaySamples) const noexcept
{
    const float clamped = std::clamp(delaySamples, 1.0f, static_cast<float>(kDelayBufSize - 4));
    const float readPos = static_cast<float>(writePos) - clamped;
    const int idx0      = static_cast<int>(std::floor(readPos)) & kDelayMask;
    const int idx1      = (idx0 + 1) & kDelayMask;
    const float frac    = readPos - std::floor(readPos);

    const auto& line = delayLines[static_cast<std::size_t>(ch)];
    return line[static_cast<std::size_t>(idx0)] * (1.0f - frac)
         + line[static_cast<std::size_t>(idx1)] * frac;
}

void BossCEB3::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (bypassed && !wetMixSmooth.isSmoothing())
    {
        wasBypassed = true;
        return;
    }

    if (wasBypassed)
    {
        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            lowCrossoverLP[ch].reset();
            highCrossoverHP[ch].reset();
            delayLines[ch].fill(0.0f);
        }
        wasBypassed = false;
    }

    auto* ch0 = buffer.getWritePointer(0);
    auto* ch1 = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    const float sr = static_cast<float>(currentSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        const float eLvl   = eLevelSm.getNextValue();
        const float lfNorm = lowFilterSm.getNextValue();
        const float rateN  = rateSm.getNextValue();
        const float depthN = depthSm.getNextValue();
        const float wetMix = wetMixSmooth.getNextValue();

        if ((i & 15) == 0)
        {
            const float cutHz = mapLowFilterHz(lfNorm);
            if (std::abs(cutHz - lastCutoffHz) > 0.5f)
            {
                lastCutoffHz = cutHz;
                for (std::size_t c = 0; c < 2; ++c)
                {
                    lowCrossoverLP[c].setCutoffFrequency(cutHz);
                    highCrossoverHP[c].setCutoffFrequency(cutHz);
                }
            }
        }

        const float lfoHz = 0.18f + std::pow(rateN, 1.5f) * 5.82f; // 0.18..6.0 Hz
        lfoPhase += lfoHz / sr;
        if (lfoPhase >= 1.0f)
            lfoPhase -= 1.0f;

        const float twoPi    = 2.0f * std::numbers::pi_v<float>;
        const float lfoL     = 0.5f + 0.5f * std::sin(twoPi * lfoPhase);
        const float lfoR     = 0.5f + 0.5f * std::sin(twoPi * lfoPhase + 0.5f * std::numbers::pi_v<float>);
        const float baseMs   = 4.5f;
        const float modMs    = 0.6f + depthN * 6.2f;
        const float delaySmpL = (baseMs + lfoL * modMs) * 0.001f * sr;
        const float delaySmpR = (baseMs + lfoR * modMs) * 0.001f * sr;

        const float inL = ch0[i];
        const float inR = (ch1 != nullptr) ? ch1[i] : inL;

        // Low band (< crossover): 100% dry & mono-centered
        const float lowL = lowCrossoverLP[0].processSample(0, inL);
        const float lowR = (ch1 != nullptr) ? lowCrossoverLP[1].processSample(0, inR) : lowL;
        const float lowMono = (ch1 != nullptr) ? 0.5f * (lowL + lowR) : lowL;

        // High band (> crossover, Linkwitz-Riley 2nd-order HP inverted): stereo chorus delay
        const float highL = -highCrossoverHP[0].processSample(0, inL);
        const float highR = (ch1 != nullptr) ? -highCrossoverHP[1].processSample(0, inR) : highL;

        delayLines[0][static_cast<std::size_t>(writePos)] = highL;
        delayLines[1][static_cast<std::size_t>(writePos)] = highR;

        const float chorusL = readDelayLinear(0, delaySmpL);
        const float chorusR = readDelayLinear(1, delaySmpR);

        writePos = (writePos + 1) & kDelayMask;

        const float wetHighL = highL + eLvl * chorusL;
        const float wetHighR = highR + eLvl * chorusR;

        const float outL = lowMono + wetHighL;
        ch0[i]           = inL + wetMix * (outL - inL);

        if (ch1 != nullptr)
        {
            const float outR = lowMono + wetHighR;
            ch1[i]           = inR + wetMix * (outR - inR);
        }
    }
}

} // namespace BossBD2Sim::DSP
