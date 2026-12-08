#include "BossCP1X.h"
#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossCP1X::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
    spec.numChannels      = 1;

    for (int ch = 0; ch < 2; ++ch)
    {
        lowCrossoverLP[static_cast<size_t>(ch)].prepare(spec);
        lowCrossoverLP[static_cast<size_t>(ch)].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowCrossoverLP[static_cast<size_t>(ch)].setCutoffFrequency(220.0f);
        lowCrossoverLP[static_cast<size_t>(ch)].setResonance(0.5f);

        lowCrossoverHP[static_cast<size_t>(ch)].prepare(spec);
        lowCrossoverHP[static_cast<size_t>(ch)].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        lowCrossoverHP[static_cast<size_t>(ch)].setCutoffFrequency(220.0f);
        lowCrossoverHP[static_cast<size_t>(ch)].setResonance(0.5f);

        highCrossoverLP[static_cast<size_t>(ch)].prepare(spec);
        highCrossoverLP[static_cast<size_t>(ch)].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        highCrossoverLP[static_cast<size_t>(ch)].setCutoffFrequency(2200.0f);
        highCrossoverLP[static_cast<size_t>(ch)].setResonance(0.5f);

        highCrossoverHP[static_cast<size_t>(ch)].prepare(spec);
        highCrossoverHP[static_cast<size_t>(ch)].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        highCrossoverHP[static_cast<size_t>(ch)].setCutoffFrequency(2200.0f);
        highCrossoverHP[static_cast<size_t>(ch)].setResonance(0.5f);
    }

    dryBuffer.setSize(2, std::max(1, maxBlockSize), false, true, true);

    levelGainSmooth.reset(currentSampleRate, 0.015);
    wetMixSmooth.reset(currentSampleRate, 0.008); // 8 ms clickless bypass

    updateParameters();
    levelGainSmooth.setCurrentAndTargetValue(makeupGain);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);

    reset();
}

void BossCP1X::reset()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        lowCrossoverLP[static_cast<size_t>(ch)].reset();
        lowCrossoverHP[static_cast<size_t>(ch)].reset();
        highCrossoverLP[static_cast<size_t>(ch)].reset();
        highCrossoverHP[static_cast<size_t>(ch)].reset();
    }

    bandEnvelopes.fill(0.0f);
    bandGainSmooth.fill(1.0f);
    dryBuffer.clear();
    currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
}

void BossCP1X::setLevel(float normalizedLevel) noexcept
{
    levelNorm = juce::jlimit(0.0f, 1.0f, normalizedLevel);
    updateParameters();
}

void BossCP1X::setAttack(float normalizedAttack) noexcept
{
    attackNorm = juce::jlimit(0.0f, 1.0f, normalizedAttack);
    updateParameters();
}

void BossCP1X::setRatio(float normalizedRatio) noexcept
{
    ratioNorm = juce::jlimit(0.0f, 1.0f, normalizedRatio);
    updateParameters();
}

void BossCP1X::setComp(float normalizedComp) noexcept
{
    compNorm = juce::jlimit(0.0f, 1.0f, normalizedComp);
    updateParameters();
}

void BossCP1X::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
    if (bypassed)
        currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
}

void BossCP1X::updateParameters()
{
    // COMP controls MDP threshold from -12 dB (subtle) down to -46 dB (deep sustain for direct guitar)
    thresholdDb = -12.0f - compNorm * 34.0f;

    // RATIO: 1.5:1 to 12.0:1
    ratioValue = 1.5f + std::pow(ratioNorm, 1.4f) * 10.5f;

    // ATTACK: 0.5 ms (fast clamp) up to 55 ms (lets pick transient punch through)
    const float attackSec = 0.0005f + std::pow(attackNorm, 1.6f) * 0.0545f;
    attackCoeff           = std::exp(-1.0f / static_cast<float>(currentSampleRate * attackSec));

    // Adaptive musical release (~110 ms)
    constexpr float releaseSec = 0.110f;
    releaseCoeff               = std::exp(-1.0f / static_cast<float>(currentSampleRate * releaseSec));

    // LEVEL: -12 dB to +12 dB output trim + gentle auto-makeup for MDP transparency
    const float userLevelDb  = (levelNorm - 0.5f) * 24.0f;
    const float autoMakeupDb = compNorm * 4.5f;
    makeupGain               = juce::Decibels::decibelsToGain(userLevelDb + autoMakeupDb);
    levelGainSmooth.setTargetValue(makeupGain);
}

void BossCP1X::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (bypassed && ! wetMixSmooth.isSmoothing())
    {
        currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
        return;
    }

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize(2, numSamples, false, false, true);

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

    auto* left  = buffer.getWritePointer(0);
    auto* right = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    const auto* dryL = dryBuffer.getReadPointer(0);
    const auto* dryR = (numChannels > 1) ? dryBuffer.getReadPointer(1) : dryL;

    // Band-specific threshold offsets (MDP: keep low-end fundamentals open, control upper mids/highs smoothly)
    constexpr std::array<float, kNumBands> bandThreshOffsetDb { 3.5f, 0.0f, -1.5f };
    constexpr std::array<float, kNumBands> bandRatioScale     { 0.72f, 1.0f, 1.12f };
    constexpr float kneeWidthDb = 6.0f;

    float maxBlockGrDb = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inL = left[i];
        const float inR = (right != nullptr) ? right[i] : inL;

        // 1. Split L and R into Low, Mid, High bands (Linkwitz-Riley 2nd-order: Q=0.5, HP inverted)
        const float lowL  = lowCrossoverLP[0].processSample(0, inL);
        const float restL = -lowCrossoverHP[0].processSample(0, inL);
        const float midL  = highCrossoverLP[0].processSample(0, restL);
        const float highL = -highCrossoverHP[0].processSample(0, restL);

        float lowR = lowL, midR = midL, highR = highL;
        if (right != nullptr)
        {
            lowR              = lowCrossoverLP[1].processSample(0, inR);
            const float restR = -lowCrossoverHP[1].processSample(0, inR);
            midR              = highCrossoverLP[1].processSample(0, restR);
            highR             = -highCrossoverHP[1].processSample(0, restR);
        }

        const std::array<float, kNumBands> bandPeak {
            std::max(std::abs(lowL), std::abs(lowR)),
            std::max(std::abs(midL), std::abs(midR)),
            std::max(std::abs(highL), std::abs(highR))
        };

        std::array<float, kNumBands> bandGain { 1.0f, 1.0f, 1.0f };

        for (size_t b = 0; b < kNumBands; ++b)
        {
            const float envIn = bandPeak[b];
            const float coeff = (envIn > bandEnvelopes[b]) ? attackCoeff : releaseCoeff;
            bandEnvelopes[b]  = coeff * bandEnvelopes[b] + (1.0f - coeff) * envIn;

            const float envDb  = juce::Decibels::gainToDecibels(bandEnvelopes[b] + 1.0e-7f, -90.0f);
            const float thresh = thresholdDb + bandThreshOffsetDb[b];
            const float ratio  = std::max(1.0f, ratioValue * bandRatioScale[b]);
            const float slope  = 1.0f - (1.0f / ratio);

            // Soft-knee gain computer
            const float overDb = envDb - thresh;
            float grDb         = 0.0f;
            if (overDb > 0.5f * kneeWidthDb)
            {
                grDb = overDb * slope;
            }
            else if (overDb > -0.5f * kneeWidthDb)
            {
                const float x = overDb + 0.5f * kneeWidthDb;
                grDb          = slope * (x * x) / (2.0f * kneeWidthDb);
            }

            maxBlockGrDb      = std::max(maxBlockGrDb, grDb);
            const float tgtG  = juce::Decibels::decibelsToGain(-grDb);
            bandGainSmooth[b] = 0.92f * bandGainSmooth[b] + 0.08f * tgtG;
            bandGain[b]       = bandGainSmooth[b];
        }

        const float outGain = levelGainSmooth.getNextValue();
        const float wetMix  = wetMixSmooth.getNextValue();

        const float wetL = (lowL * bandGain[0] + midL * bandGain[1] + highL * bandGain[2]) * outGain;
        left[i]          = dryL[i] + wetMix * (wetL - dryL[i]);

        if (right != nullptr)
        {
            const float wetR = (lowR * bandGain[0] + midR * bandGain[1] + highR * bandGain[2]) * outGain;
            right[i]         = dryR[i] + wetMix * (wetR - dryR[i]);
        }
    }

    if (bypassed)
    {
        currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
    }
    else
    {
        const float prevGr  = currentGainReductionDb.load(std::memory_order_relaxed);
        const float decay   = std::exp(-static_cast<float>(numSamples) / static_cast<float>(currentSampleRate * 0.14));
        const float nextGr  = std::max(maxBlockGrDb, prevGr * decay);
        currentGainReductionDb.store(nextGr, std::memory_order_relaxed);
    }
}

} // namespace BossBD2Sim::DSP
