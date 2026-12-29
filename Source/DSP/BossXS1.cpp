#include "BossXS1.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossXS1::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    latencySamples    = std::max(1, juce::roundToInt(0.008 * currentSampleRate)); // ~8 ms
    grainSpanSamples  = static_cast<float>(std::max(64, juce::roundToInt(0.016 * currentSampleRate))); // ~16 ms

    const int chCount = std::max(1, numChannels);
    channels.resize(static_cast<std::size_t>(chCount));
    for (auto& ch : channels)
    {
        ch.ringBuffer.assign(kBufferSize, 0.0f);
        ch.dryDelayBuffer.assign(kBufferSize, 0.0f);
    }

    balanceSmoother.reset(currentSampleRate, 0.010);
    ratioLSmoother.reset(currentSampleRate, 0.015);
    ratioRSmoother.reset(currentSampleRate, 0.015);
    bypassMixSmoother.reset(currentSampleRate, 0.008);

    updateTargetRatios();
    balanceSmoother.setCurrentAndTargetValue(targetBalance);
    ratioLSmoother.setCurrentAndTargetValue(targetRatioL);
    ratioRSmoother.setCurrentAndTargetValue(targetRatioR);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);

    reset();
}

void BossXS1::reset()
{
    for (auto& ch : channels)
    {
        std::fill(ch.ringBuffer.begin(), ch.ringBuffer.end(), 0.0f);
        std::fill(ch.dryDelayBuffer.begin(), ch.dryDelayBuffer.end(), 0.0f);
        ch.writePos        = 0;
        ch.masterPhase     = 0.0f;
        ch.headPrevPhase   = { 0.0f, 0.25f, 0.50f, 0.75f };
        ch.headWsolaOffset = { 0.0f, 0.0f, 0.0f, 0.0f };
        ch.aaLpState       = 0.0f;
        ch.dcInPrev        = 0.0f;
        ch.dcOutPrev       = 0.0f;
    }

    balanceSmoother.setCurrentAndTargetValue(targetBalance);
    ratioLSmoother.setCurrentAndTargetValue(targetRatioL);
    ratioRSmoother.setCurrentAndTargetValue(targetRatioR);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossXS1::setBalance(float newBalance) noexcept
{
    targetBalance = juce::jlimit(0.0f, 1.0f, newBalance);
    balanceSmoother.setTargetValue(targetBalance);
}

void BossXS1::setShiftIndex(int newShiftIndex) noexcept
{
    shiftIndex = juce::jlimit(0, kNumShiftPositions - 1, newShiftIndex);
    updateTargetRatios();
}

void BossXS1::setDirection(int newDirectionIndex) noexcept
{
    direction = static_cast<Direction>(juce::jlimit(0, 2, newDirectionIndex));
    updateTargetRatios();
}

void BossXS1::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    bypassMixSmoother.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossXS1::updateTargetRatios() noexcept
{
    const std::size_t idx = static_cast<std::size_t>(juce::jlimit(0, kNumShiftPositions - 1, shiftIndex));

    if (direction == Direction::Detune)
    {
        const float cents = kDetuneCents[idx];
        targetRatioL = std::pow(2.0f,  cents / 1200.0f);
        targetRatioR = std::pow(2.0f, -cents / 1200.0f);
    }
    else
    {
        const float semis = static_cast<float>(kShiftSemitones[idx])
                          * (direction == Direction::Down ? -1.0f : 1.0f);
        const float r = std::pow(2.0f, semis / 12.0f);
        targetRatioL = r;
        targetRatioR = r;
    }

    ratioLSmoother.setTargetValue(targetRatioL);
    ratioRSmoother.setTargetValue(targetRatioR);
}

float BossXS1::readLagrange4(const std::vector<float>& buf, float exactReadPos) noexcept
{
    const float wrapped = std::fmod(exactReadPos, static_cast<float>(kBufferSize));
    const float pos     = (wrapped < 0.0f) ? (wrapped + static_cast<float>(kBufferSize)) : wrapped;

    const int i1     = static_cast<int>(pos) & kBufferMask;
    const float frac = pos - std::floor(pos);

    const float y0 = buf[(i1 - 1) & kBufferMask];
    const float y1 = buf[static_cast<std::size_t>(i1)];
    const float y2 = buf[(i1 + 1) & kBufferMask];
    const float y3 = buf[(i1 + 2) & kBufferMask];

    const float c0 = -frac * (frac - 1.0f) * (frac - 2.0f) / 6.0f;
    const float c1 = (frac + 1.0f) * (frac - 1.0f) * (frac - 2.0f) * 0.5f;
    const float c2 = -(frac + 1.0f) * frac * (frac - 2.0f) * 0.5f;
    const float c3 = (frac + 1.0f) * frac * (frac - 1.0f) / 6.0f;

    return c0 * y0 + c1 * y1 + c2 * y2 + c3 * y3;
}

float BossXS1::findZeroCrossingOffset(const std::vector<float>& buf, int nominalIdx) noexcept
{
    float bestOffset = 0.0f;
    float bestScore  = 1e9f;

    for (int d = -kWsolaSearchRadius; d <= kWsolaSearchRadius; ++d)
    {
        const int idx  = (nominalIdx + d) & kBufferMask;
        const int prev = (idx - 1) & kBufferMask;
        const float s0 = buf[static_cast<std::size_t>(prev)];
        const float s1 = buf[static_cast<std::size_t>(idx)];

        if (s0 <= 0.0f && s1 > 0.0f)
        {
            const float distPenalty = 0.002f * static_cast<float>(std::abs(d));
            const float ampScore    = std::abs(s1) + distPenalty;
            if (ampScore < bestScore)
            {
                bestScore  = ampScore;
                bestOffset = static_cast<float>(d);
            }
        }
    }

    return bestOffset;
}

void BossXS1::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = std::min(buffer.getNumChannels(), static_cast<int>(channels.size()));
    if (numSamples <= 0 || numChannels <= 0)
        return;

    constexpr float kTwoPi   = 2.0f * std::numbers::pi_v<float>;
    constexpr float kDcCoeff = 0.995f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float bal    = balanceSmoother.getNextValue();
        const float ratioL = ratioLSmoother.getNextValue();
        const float ratioR = ratioRSmoother.getNextValue();
        const float actMix = bypassMixSmoother.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& st = channels[static_cast<std::size_t>(ch)];
            const float inSample = buffer.getSample(ch, n);

            // Latency-aligned dry delay line
            st.dryDelayBuffer[static_cast<std::size_t>(st.writePos)] = inSample;
            const int dryReadIdx = (st.writePos - latencySamples) & kBufferMask;
            const float dryAligned = st.dryDelayBuffer[static_cast<std::size_t>(dryReadIdx)];

            const float ratio = (ch == 0) ? ratioL : ratioR;

            // Soft anti-aliasing lowpass on extreme upward pitch shifts (> +1 OCT)
            float pitchFeed = inSample;
            if (ratio > 2.05f)
            {
                const float cutoffHz = juce::jlimit(2200.0f, 18000.0f,
                                                    0.42f * static_cast<float>(currentSampleRate) / ratio);
                const float alpha    = 1.0f - std::exp(-kTwoPi * cutoffHz / static_cast<float>(currentSampleRate));
                st.aaLpState += alpha * (inSample - st.aaLpState);
                pitchFeed = st.aaLpState;
            }
            else
            {
                st.aaLpState = inSample;
            }

            st.ringBuffer[static_cast<std::size_t>(st.writePos)] = pitchFeed;

            // 4-head Hann overlap-add polyphonic pitch shifter
            const float rateDiff = std::abs(ratio - 1.0f);
            const bool isUp      = (ratio > 1.0f);
            st.masterPhase += rateDiff / grainSpanSamples;
            if (st.masterPhase >= 1.0f)
                st.masterPhase -= std::floor(st.masterPhase);

            float wetSum = 0.0f;
            for (int h = 0; h < 4; ++h)
            {
                float pk = st.masterPhase + 0.25f * static_cast<float>(h);
                if (pk >= 1.0f)
                    pk -= 1.0f;

                // WSOLA zero-crossing alignment when grain wraps
                if (pk < st.headPrevPhase[static_cast<std::size_t>(h)])
                {
                    const float baseDelay = isUp ? (kMinGuardSamples + grainSpanSamples) : kMinGuardSamples;
                    const int nomIdx      = st.writePos - juce::roundToInt(baseDelay);
                    st.headWsolaOffset[static_cast<std::size_t>(h)] = findZeroCrossingOffset(st.ringBuffer, nomIdx);
                }
                st.headPrevPhase[static_cast<std::size_t>(h)] = pk;

                const float delaySamples = kMinGuardSamples
                    + (isUp ? (1.0f - pk) : pk) * grainSpanSamples
                    + st.headWsolaOffset[static_cast<std::size_t>(h)];

                const float clampedDelay = juce::jlimit(4.0f, static_cast<float>(kBufferSize - 8), delaySamples);
                const float readPos      = static_cast<float>(st.writePos) - clampedDelay;
                const float grainSample  = readLagrange4(st.ringBuffer, readPos);
                const float hannWeight   = 0.5f * (1.0f - std::cos(kTwoPi * pk));

                wetSum += grainSample * hannWeight;
            }

            // Sum of 4 Hann windows spaced by 0.25 is identically 2.0
            float wet = wetSum * 0.5f;

            // DC blocker on wet signal
            const float dcOut = wet - st.dcInPrev + kDcCoeff * st.dcOutPrev;
            st.dcInPrev       = wet;
            st.dcOutPrev      = dcOut;
            wet               = std::isfinite(dcOut) ? dcOut : 0.0f;

            // Shifted and dry signals add as power, so a plain crossfade dips about 3 dB in the middle.
            const float dryGain   = 1.0f - bal;
            const float shifted   = std::min(1.0f, rateDiff * 20.0f);
            const float makeUp    = 1.0f + shifted * (1.0f / std::sqrt(dryGain * dryGain + bal * bal) - 1.0f);
            const float activeOut = (dryAligned * dryGain + wet * bal) * makeUp;
            const float outSample = dryAligned * (1.0f - actMix) + activeOut * actMix;

            buffer.setSample(ch, n, outSample);
            st.writePos = (st.writePos + 1) & kBufferMask;
        }
    }
}

} // namespace BossBD2Sim::DSP
