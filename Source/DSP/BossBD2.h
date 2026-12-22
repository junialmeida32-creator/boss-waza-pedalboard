#pragma once

#include "AnalogModels.h"
#include "LoudnessTrim.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Analog-modeled simulation of the Boss BD-2w Waza Craft overdrive pedal.
 *
 * Architecture:
 *  - Input Trim (-12..+12 dB) & virtual voltage conversion (9V / +-4.5V)
 *  - Selectable 1x / 2x / 4x minimum-phase polyphase IIR oversampling (pre-allocated)
 *  - 3 discrete JFET/BJT/diode stages with Waza S/C voicing:
 *      * S (Standard): ~140 Hz pre-gain HPF, open & bright response
 *      * C (Custom): ~80 Hz pre-gain HPF, +18% gain boost, ~4400 Hz post-drive LPF
 *  - Base-rate post-processing:
 *      * Passive tone stack (~820 Hz pivot)
 *      * Output anti-fizz filter (blended S/C)
 *      * Level control with soft digital clipping protection
 *  - 8 ms clickless latency-aligned bypass & 20 ms parameter smoothing
 */
class BossBD2 final : public IPedalEffect
{
public:
    enum class WazaMode : int
    {
        Standard = 0,
        Custom   = 1
    };

    enum class OversamplingMode : int
    {
        Off1x  = 0,
        Over2x = 1,
        Over4x = 2
    };

    BossBD2() = default;
    ~BossBD2() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override;

    void setGain(float normalizedGain) noexcept;
    void setTone(float normalizedTone) noexcept;
    void setLevel(float normalizedLevel) noexcept;
    void setInputTrimDb(float trimDb) noexcept;
    void setBypassed(bool shouldBypass) noexcept;
    void setWazaMode(WazaMode mode) noexcept;
    void setOversamplingMode(OversamplingMode mode) noexcept;

private:
    struct OversampledFilters
    {
        OnePoleTPT inputDcBlocker;
        OnePoleTPT stage1PreHpfStd;
        OnePoleTPT stage1PreHpfCust;
        OnePoleTPT stage1To2DcBlocker;
        OnePoleTPT stage1To2Lpf;
        OnePoleTPT stage2To3DcBlocker;
        OnePoleTPT stage2To3Lpf;
        OnePoleTPT stage3PostDcBlocker;

        void prepare(double sampleRate) noexcept;
        void reset() noexcept;
    };

    struct BaseRateFilters
    {
        OnePoleTPT tonePivotFilter;
        OnePoleTPT antiFizzLpfStd;
        OnePoleTPT antiFizzLpfCust;

        void prepare(double sampleRate) noexcept;
        void reset() noexcept;
    };

    struct ChannelState
    {
        // Pre-prepared for 1x (0), 2x (1), and 4x (2) so mode switching is allocation-free
        std::array<OversampledFilters, 3> osFilters;
        BaseRateFilters baseFilters;

        void prepare(double baseRate, double rate2x, double rate4x) noexcept;
        void reset() noexcept;
    };

    [[nodiscard]] static float applySoftDigitalCeiling(float sample) noexcept;
    void updateLatencyForActiveMode() noexcept;

    double baseSampleRate    = 44100.0;
    int preparedChannels     = 0;
    int preparedMaxBlockSize = 0;

    static constexpr double kSmoothingTimeSec       = 0.020; // 20 ms parameter smoothing
    static constexpr double kBypassSmoothingTimeSec = 0.008; // 8 ms clickless bypass crossfade

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling4x;
    std::array<int, 3> latencyByMode { 0, 0, 0 };
    OversamplingMode activeOversamplingMode = OversamplingMode::Over4x;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelayLine { 64 };
    int alignedLatencySamples = 0;

    std::vector<ChannelState> channelStates;
    juce::AudioBuffer<float> dryBuffer;

    // Target parameter values
    float targetGain      = 0.5f;
    float targetTone      = 0.5f;
    float targetLevel     = 0.5f;
    float targetTrimDb    = 0.0f;
    bool targetBypassed   = false;
    WazaMode targetWaza   = WazaMode::Standard;

    // Smoothed parameter values (per-mode gain smoothers to keep exact 20 ms timing)
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, 3> smoothedGainByMode;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedTone;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedLevel;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedInputTrimLinear;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedActiveMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedWazaMix;
    LoudnessTrim loudnessTrim;

    // Stage templates
    DiscreteGainStage::Params stage1Params;
    DiscreteGainStage::Params stage2Params;
    DiscreteGainStage::Params stage3Params;
};

} // namespace BossBD2Sim::DSP
