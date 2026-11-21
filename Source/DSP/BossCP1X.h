#pragma once

#include "IPedalEffect.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

namespace BossBD2Sim::DSP
{

/**
 * Boss CP-1X Compressor (MDP Multiband Dynamics Simulation).
 *
 * Splits the stereo signal into 3 phase-coherent bands (Low < 220 Hz,
 * Mid 220 Hz - 2.2 kHz, High > 2.2 kHz) and applies independent envelope
 * detection & gain reduction per band to preserve note fundamentals and
 * pick-attack clarity without pumping.
 */
class BossCP1X final : public IPedalEffect
{
public:
    BossCP1X() = default;
    ~BossCP1X() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setLevel(float normalizedLevel) noexcept;
    void setAttack(float normalizedAttack) noexcept;
    void setRatio(float normalizedRatio) noexcept;
    void setComp(float normalizedComp) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] juce::String getName() const { return "CP-1X Compressor"; }

    /** Thread-safe readout of current peak gain reduction in dB (0..24 dB) for the LED meter. */
    [[nodiscard]] float getGainReductionDb() const noexcept
    {
        return currentGainReductionDb.load(std::memory_order_relaxed);
    }

private:
    static constexpr int kNumBands = 3;

    void updateParameters();

    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float levelNorm  = 0.50f;
    float attackNorm = 0.45f;
    float ratioNorm  = 0.40f;
    float compNorm   = 0.50f;
    bool bypassed    = false;

    // 2-way Linkwitz-Riley style 2nd-order crossovers per channel (Low / Mid / High)
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> lowCrossoverLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> lowCrossoverHP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> highCrossoverLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> highCrossoverHP;

    // Per-band envelope followers (linked stereo)
    std::array<float, kNumBands> bandEnvelopes { 0.0f, 0.0f, 0.0f };
    std::array<float, kNumBands> bandGainSmooth { 1.0f, 1.0f, 1.0f };

    // Smoothed user parameters
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelGainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;

    float thresholdDb  = -22.0f;
    float ratioValue   = 4.0f;
    float attackCoeff  = 0.99f;
    float releaseCoeff = 0.999f;
    float makeupGain   = 1.0f;

    juce::AudioBuffer<float> dryBuffer;
    std::atomic<float> currentGainReductionDb { 0.0f };
};

} // namespace BossBD2Sim::DSP
