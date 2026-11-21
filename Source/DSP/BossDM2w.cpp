#include "BossDM2w.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossDM2w::ChannelBBD::prepare(double sampleRate) noexcept
{
    preLpfStd.prepare(sampleRate);
    preLpfStd.setCutoff(3400.0f);

    preLpfCust.prepare(sampleRate);
    preLpfCust.setCutoff(5200.0f);

    postLpfStd.prepare(sampleRate);
    postLpfStd.setCutoff(2800.0f);

    postLpfCust.prepare(sampleRate);
    postLpfCust.setCutoff(4400.0f);

    dcBlocker.prepare(sampleRate);
    dcBlocker.setCutoff(15.0f);

    feedbackState = 0.0f;
}

void BossDM2w::ChannelBBD::reset() noexcept
{
    preLpfStd.reset();
    preLpfCust.reset();
    postLpfStd.reset();
    postLpfCust.reset();
    dcBlocker.reset();
    feedbackState = 0.0f;
}

void BossDM2w::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    baseSampleRate   = (sampleRate > 0.0) ? sampleRate : 44100.0;
    preparedChannels = std::max(1, numChannels);
    maxDelaySamples  = static_cast<int>(std::ceil(baseSampleRate * (kMaxDelayMs * 0.001))) + 64;

    const juce::dsp::ProcessSpec spec {
        baseSampleRate,
        static_cast<juce::uint32>(std::max(1, maxBlockSize)),
        static_cast<juce::uint32>(preparedChannels)
    };

    bbdDelayLine.setMaximumDelayInSamples(maxDelaySamples);
    bbdDelayLine.prepare(spec);

    channelStates.resize(static_cast<size_t>(preparedChannels));
    for (auto& ch : channelStates)
        ch.prepare(baseSampleRate);

    smoothedDelayMs.reset(baseSampleRate, kRateGlideTimeSec);
    smoothedEcho.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedFeedback.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedCustomMix.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedActiveMix.reset(baseSampleRate, kBypassSmoothingTimeSec);

    reset();
}

void BossDM2w::reset()
{
    bbdDelayLine.reset();
    for (auto& ch : channelStates)
        ch.reset();

    const float maxMs   = (targetMode == Mode::Custom) ? 800.0f : 300.0f;
    const float delayMs = 20.0f + targetRepeatRate * (maxMs - 20.0f);

    smoothedDelayMs.setCurrentAndTargetValue(delayMs);
    smoothedEcho.setCurrentAndTargetValue(targetEcho);
    smoothedFeedback.setCurrentAndTargetValue(targetIntensity * 0.94f);
    smoothedCustomMix.setCurrentAndTargetValue(targetMode == Mode::Custom ? 1.0f : 0.0f);
    smoothedActiveMix.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);
}

void BossDM2w::setRepeatRate(float normalizedRate) noexcept
{
    targetRepeatRate = std::clamp(normalizedRate, 0.0f, 1.0f);
    const float maxMs   = (targetMode == Mode::Custom) ? 800.0f : 300.0f;
    const float delayMs = 20.0f + targetRepeatRate * (maxMs - 20.0f);
    smoothedDelayMs.setTargetValue(delayMs);
}

void BossDM2w::setEcho(float normalizedEcho) noexcept
{
    targetEcho = std::clamp(normalizedEcho, 0.0f, 1.0f);
    smoothedEcho.setTargetValue(targetEcho);
}

void BossDM2w::setIntensity(float normalizedIntensity) noexcept
{
    targetIntensity = std::clamp(normalizedIntensity, 0.0f, 1.0f);
    smoothedFeedback.setTargetValue(targetIntensity * 0.94f);
}

void BossDM2w::setMode(Mode newMode) noexcept
{
    if (targetMode == newMode)
        return;

    targetMode = newMode;
    smoothedCustomMix.setTargetValue(targetMode == Mode::Custom ? 1.0f : 0.0f);
    setRepeatRate(targetRepeatRate);
}

void BossDM2w::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    smoothedActiveMix.setTargetValue(targetBypassed ? 0.0f : 1.0f);
}

void BossDM2w::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    const float samplesPerMs = static_cast<float>(baseSampleRate) * 0.001f;
    const float maxAllowed   = static_cast<float>(maxDelaySamples - 4);

    for (int i = 0; i < numSamples; ++i)
    {
        const float delayMs   = smoothedDelayMs.getNextValue();
        const float echoLevel = smoothedEcho.getNextValue();
        const float fbGain    = smoothedFeedback.getNextValue();
        const float customMix = smoothedCustomMix.getNextValue();
        const float activeMix = smoothedActiveMix.getNextValue();

        const float delaySamps = std::clamp(delayMs * samplesPerMs, 1.0f, maxAllowed);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = buffer.getSample(ch, i);
            auto& state     = channelStates[static_cast<size_t>(ch)];

            // Pre-BBD anti-aliasing LPF (blended Standard ~3.4kHz vs Custom ~5.2kHz)
            const float inSum  = dry + state.feedbackState * fbGain;
            const float preStd = state.preLpfStd.processLowPass(inSum);
            const float preCst = state.preLpfCust.processLowPass(inSum);
            const float pre    = preStd + customMix * (preCst - preStd);

            // Soft BBD/compander saturation before delay line
            const float bbdIn = std::tanh(pre * 0.85f) * 1.15f;
            bbdDelayLine.pushSample(ch, bbdIn);

            float delayed = bbdDelayLine.popSample(ch, delaySamps);

            // Post-BBD reconstruction LPF + DC blocker
            const float postStd = state.postLpfStd.processLowPass(delayed);
            const float postCst = state.postLpfCust.processLowPass(delayed);
            delayed = postStd + customMix * (postCst - postStd);
            delayed = state.dcBlocker.processHighPass(delayed);

            // Soft-limit feedback state for musical self-oscillation
            state.feedbackState = std::tanh(delayed * 0.95f);

            const float effectOut = dry + delayed * echoLevel;
            const float out       = dry + activeMix * (effectOut - dry);

            buffer.setSample(ch, i, out);
        }
    }
}

} // namespace BossBD2Sim::DSP
