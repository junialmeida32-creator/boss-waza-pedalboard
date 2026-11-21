#include "BossCE2w.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossCE2w::ChannelBBD::prepare(double sampleRate) noexcept
{
    preEmphasisLpf.prepare(sampleRate);
    preEmphasisLpf.setCutoff(6200.0f);

    postBbdLpf.prepare(sampleRate);
    postBbdLpf.setCutoff(4800.0f);

    dcBlocker.prepare(sampleRate);
    dcBlocker.setCutoff(15.0f);
}

void BossCE2w::ChannelBBD::reset() noexcept
{
    preEmphasisLpf.reset();
    postBbdLpf.reset();
    dcBlocker.reset();
}

void BossCE2w::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    baseSampleRate   = (sampleRate > 0.0) ? sampleRate : 44100.0;
    preparedChannels = std::max(1, numChannels);

    const juce::dsp::ProcessSpec spec {
        baseSampleRate,
        static_cast<juce::uint32>(std::max(1, maxBlockSize)),
        static_cast<juce::uint32>(preparedChannels)
    };

    bbdDelayLine.setMaximumDelayInSamples(kMaxDelaySamples);
    bbdDelayLine.prepare(spec);

    channelFilters.resize(static_cast<size_t>(preparedChannels));
    for (auto& ch : channelFilters)
        ch.prepare(baseSampleRate);

    smoothedRateHz.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedDepth.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedActiveMix.reset(baseSampleRate, kBypassSmoothingTimeSec);
    smoothedDryBlend.reset(baseSampleRate, kSmoothingTimeSec);

    reset();
}

void BossCE2w::reset()
{
    bbdDelayLine.reset();
    for (auto& ch : channelFilters)
        ch.reset();

    lfoPhase = 0.0;

    const float rateHz = 0.15f * std::pow(30.0f, targetRate); // 0.15 Hz .. 4.5 Hz
    smoothedRateHz.setCurrentAndTargetValue(rateHz);
    smoothedDepth.setCurrentAndTargetValue(targetDepth);
    smoothedActiveMix.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);
    smoothedDryBlend.setCurrentAndTargetValue(targetMode == Mode::CE1Vibrato ? 0.0f : 0.5f);
}

void BossCE2w::setRate(float normalizedRate) noexcept
{
    targetRate = std::clamp(normalizedRate, 0.0f, 1.0f);
    const float rateHz = 0.15f * std::pow(30.0f, targetRate);
    smoothedRateHz.setTargetValue(rateHz);
}

void BossCE2w::setDepth(float normalizedDepth) noexcept
{
    targetDepth = std::clamp(normalizedDepth, 0.0f, 1.0f);
    smoothedDepth.setTargetValue(targetDepth);
}

void BossCE2w::setMode(Mode newMode) noexcept
{
    targetMode = newMode;
    smoothedDryBlend.setTargetValue(targetMode == Mode::CE1Vibrato ? 0.0f : 0.5f);
}

void BossCE2w::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    smoothedActiveMix.setTargetValue(targetBypassed ? 0.0f : 1.0f);
}

void BossCE2w::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    const float baseDelayMs  = (targetMode == Mode::Standard) ? 6.2f : 8.0f;
    const float maxSweepMs   = (targetMode == Mode::Standard) ? 2.6f : 4.2f;
    const float samplesPerMs = static_cast<float>(baseSampleRate) * 0.001f;
    const float maxAllowed   = static_cast<float>(kMaxDelaySamples - 4);

    for (int i = 0; i < numSamples; ++i)
    {
        const float rateHz    = smoothedRateHz.getNextValue();
        const float depth     = smoothedDepth.getNextValue();
        const float activeMix = smoothedActiveMix.getNextValue();
        const float dryBlend  = smoothedDryBlend.getNextValue();

        lfoPhase += static_cast<double>(rateHz) / baseSampleRate;
        if (lfoPhase >= 1.0)
            lfoPhase -= 1.0;

        // Smooth triangle-sine hybrid LFO [0, 1] per channel (stereo anti-phase spread)
        const float lfoL = 0.5f - 0.5f * std::cos(2.0f * std::numbers::pi_v<float> * static_cast<float>(lfoPhase));
        const float lfoR = 1.0f - lfoL;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample(ch, i);
            auto& f         = channelFilters[static_cast<size_t>(ch)];

            // Pre-BBD filtering + subtle analog BBD saturation
            const float pre = std::tanh(f.preEmphasisLpf.processLowPass(dry) * 1.15f) * 0.87f;
            bbdDelayLine.pushSample(ch, pre);

            const float lfoVal  = (ch % 2 == 0) ? lfoL : lfoR;
            const float delayMs = baseDelayMs + depth * maxSweepMs * lfoVal;
            const float delaySamps = std::clamp(delayMs * samplesPerMs, 1.0f, maxAllowed);

            float wet = bbdDelayLine.popSample(ch, delaySamps);
            wet = f.postBbdLpf.processLowPass(wet);
            wet = f.dcBlocker.processHighPass(wet);

            // Chorus (50/50 dry+wet) vs CE-1 Vibrato (100% wet)
            const float effectOut = dry * dryBlend + wet * (1.0f - dryBlend * 0.35f);
            const float out       = dry + activeMix * (effectOut - dry);

            buffer.setSample(ch, i, out);
        }
    }
}

} // namespace BossBD2Sim::DSP
