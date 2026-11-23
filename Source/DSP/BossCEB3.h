#pragma once

#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS CEB-3 Bass Chorus (Variable Crossover Stereo Bass Chorus).
 *
 * Splits the signal with a phase-coherent variable Linkwitz-Riley-style TPT crossover
 * (`ceb3_low_filter`, 80 Hz..800 Hz):
 *  - Low band (< crossover): kept 100% dry and mono-centered for rock-solid bass fundamentals.
 *  - High band (> crossover): modulated by a BBD-style stereo quadrature chorus (L/R 90 deg)
 *    controlled by RATE, DEPTH, and E.LEVEL.
 * Latency: 0 samples, zero allocations, 8 ms clickless bypass.
 */
class BossCEB3 final : public IPedalEffect
{
public:
    BossCEB3() = default;
    ~BossCEB3() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setEffectLevel(float normalized) noexcept;
    void setLowFilter(float normalized) noexcept;
    void setRate(float normalized) noexcept;
    void setDepth(float normalized) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] juce::String getName() const { return "CEB-3 Bass Chorus"; }

private:
    static constexpr int kDelayBufSize = 4096;
    static constexpr int kDelayMask    = kDelayBufSize - 1;

    [[nodiscard]] static float mapLowFilterHz(float norm) noexcept;
    [[nodiscard]] float readDelayLinear(int ch, float delaySamples) const noexcept;

    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float targetELevel    = 0.55f;
    float targetLowFilter = 0.35f;
    float targetRate      = 0.38f;
    float targetDepth     = 0.55f;
    bool bypassed         = true;
    bool wasBypassed      = true;
    float lastCutoffHz    = -1.0f;

    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> lowCrossoverLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> highCrossoverHP;

    std::array<std::array<float, kDelayBufSize>, 2> delayLines {};
    int writePos   = 0;
    float lfoPhase = 0.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> eLevelSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> lowFilterSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rateSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> depthSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
};

} // namespace BossBD2Sim::DSP
