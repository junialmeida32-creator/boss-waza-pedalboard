#pragma once

#include "AnalogModels.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Analog-modeled simulation of the Boss CE-2w Chorus Waza Craft pedal.
 *
 * Models the MN3007 BBD (Bucket Brigade Device) analog chorus/vibrato circuit:
 *  - Mode 0 (Standard S): Classic CE-2 warm mid-focused stereo chorus
 *  - Mode 1 (CE-1 Chorus): Deeper, wider vintage CE-1 stereo chorus
 *  - Mode 2 (CE-1 Vibrato): 100% wet pitch vibrato
 *  - Zero audio-thread allocations, 8 ms clickless bypass, 20 ms parameter smoothing
 */
class BossCE2w final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        Standard   = 0,
        CE1Chorus  = 1,
        CE1Vibrato = 2
    };

    BossCE2w() = default;
    ~BossCE2w() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setRate(float normalizedRate) noexcept;
    void setDepth(float normalizedDepth) noexcept;
    void setMode(Mode newMode) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

private:
    struct ChannelBBD
    {
        OnePoleTPT preEmphasisLpf;
        OnePoleTPT postBbdLpf;
        OnePoleTPT dcBlocker;

        void prepare(double sampleRate) noexcept;
        void reset() noexcept;
    };

    static constexpr double kSmoothingTimeSec       = 0.020;
    static constexpr double kBypassSmoothingTimeSec = 0.008;
    static constexpr int kMaxDelaySamples           = 2048;

    double baseSampleRate = 44100.0;
    int preparedChannels  = 2;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> bbdDelayLine { kMaxDelaySamples };
    std::vector<ChannelBBD> channelFilters;

    double lfoPhase = 0.0;

    float targetRate    = 0.38f;
    float targetDepth   = 0.55f;
    Mode targetMode     = Mode::Standard;
    bool targetBypassed = false;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedRateHz;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDepth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedActiveMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDryBlend;
};

} // namespace BossBD2Sim::DSP
