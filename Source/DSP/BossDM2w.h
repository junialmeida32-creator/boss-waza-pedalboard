#pragma once

#include "AnalogModels.h"
#include "IPedalEffect.h"

#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Analog-modeled simulation of the Boss DM-2W Delay Waza Craft pedal.
 *
 * Models the MN3205 BBD + NE570 compander analog delay circuit:
 *  - Mode 0 (Standard S): 20..300 ms classic dark/warm DM-2 analog delay
 *  - Mode 1 (Custom C): 20..800 ms extended delay with clearer high-mid voicing
 *  - Musical soft-limited BBD feedback loop (self-oscillation safe)
 *  - Zero audio-thread allocations, 8 ms clickless bypass, smooth pitch-glide on Repeat Rate
 */
class BossDM2w final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        Standard = 0,
        Custom   = 1
    };

    BossDM2w() = default;
    ~BossDM2w() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setRepeatRate(float normalizedRate) noexcept;
    void setEcho(float normalizedEcho) noexcept;
    void setIntensity(float normalizedIntensity) noexcept;
    void setMode(Mode newMode) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

private:
    struct ChannelBBD
    {
        OnePoleTPT preLpfStd;
        OnePoleTPT preLpfCust;
        OnePoleTPT postLpfStd;
        OnePoleTPT postLpfCust;
        OnePoleTPT dcBlocker;
        float feedbackState = 0.0f;

        void prepare(double sampleRate) noexcept;
        void reset() noexcept;
    };

    static constexpr double kSmoothingTimeSec       = 0.020;
    static constexpr double kRateGlideTimeSec       = 0.060; // Smooth BBD clock pitch-glide
    static constexpr double kBypassSmoothingTimeSec = 0.008;
    static constexpr float kMaxDelayMs              = 850.0f;

    double baseSampleRate = 44100.0;
    int preparedChannels  = 2;
    int maxDelaySamples   = 44100;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> bbdDelayLine { 44100 };
    std::vector<ChannelBBD> channelStates;

    float targetRepeatRate = 0.45f;
    float targetEcho       = 0.50f;
    float targetIntensity  = 0.38f;
    Mode targetMode        = Mode::Standard;
    bool targetBypassed    = false;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedEcho;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedFeedback;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedCustomMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedActiveMix;
};

} // namespace BossBD2Sim::DSP
