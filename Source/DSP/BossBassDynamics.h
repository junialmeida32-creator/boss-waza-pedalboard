#pragma once

#include "Amp/AmpDsp.h"
#include "LoudnessTrim.h"
#include "IPedalEffect.h"

#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS BC-1X Bass Comp (MDP Multiband Bass Dynamics Simulation).
 *
 * Splits the bass signal into 3 phase-coherent bass-calibrated bands (Low < 140 Hz,
 * Mid 140 Hz - 1.2 kHz, High > 1.2 kHz) and applies independent envelope detection
 * and soft-knee gain reduction per band. Preserves sub-fundamental weight (40-100 Hz)
 * while controlling finger/slap transients and upper harmonics without pumping.
 * Zero latency (0 samples), zero audio-thread allocations, 8 ms clickless bypass.
 */
class BossBC1X final : public IPedalEffect
{
public:
    BossBC1X() = default;
    ~BossBC1X() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setLevel(float normalizedLevel) noexcept;
    void setRelease(float normalizedRelease) noexcept;
    void setRatio(float normalizedRatio) noexcept;
    void setThreshold(float normalizedThreshold) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] juce::String getName() const { return "BC-1X Bass Comp"; }

    /** Thread-safe readout of current peak gain reduction in dB (0..24 dB) for the 12-LED GR meter. */
    [[nodiscard]] float getGainReductionDb() const noexcept
    {
        return currentGainReductionDb.load(std::memory_order_relaxed);
    }

private:
    static constexpr int kNumBands = 3;

    void updateParameters() noexcept;

    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float levelNorm     = 0.55f;
    float releaseNorm   = 0.45f;
    float ratioNorm     = 0.45f;
    float thresholdNorm = 0.50f;
    bool bypassed       = true;

    // 2-way TPT crossovers per channel (140 Hz & 1200 Hz)
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> lowCrossoverLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> lowCrossoverHP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> highCrossoverLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> highCrossoverHP;

    std::array<float, kNumBands> bandEnvelopes  { 0.0f, 0.0f, 0.0f };
    std::array<float, kNumBands> bandGainSmooth { 1.0f, 1.0f, 1.0f };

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

/**
 * @brief BOSS BB-1X Bass Driver (MDP Multiband Bass Preamp / Overdrive).
 *
 * Splits the signal around ~130 Hz so sub-fundamentals (< 130 Hz) remain tight, phase-coherent,
 * and clean/punchy while mids/highs (> 130 Hz) pass through an asymmetric MDP drive stage with
 * lightweight zero-latency 2x linear-interpolation oversampling + post-drive active 2-band EQ
 * (LOW shelf ~65 Hz, HIGH shelf ~3.2 kHz) and phase-coherent parallel BLEND with the direct bass.
 * Zero latency (0 samples), zero audio-thread allocations, 8 ms clickless bypass.
 */
class BossBB1X final : public IPedalEffect
{
public:
    BossBB1X() = default;
    ~BossBB1X() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setLevel(float normalizedLevel) noexcept;
    void setBlend(float normalizedBlend) noexcept;
    void setLow(float normalizedLow) noexcept;
    void setHigh(float normalizedHigh) noexcept;
    void setDrive(float normalizedDrive) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] juce::String getName() const { return "BB-1X Bass Driver"; }

private:
    void updateEqFilters(float lowVal, float highVal) noexcept;
    [[nodiscard]] static float shapeBassDriveSample(float x, float driveGain) noexcept;

    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float targetLevel = 0.55f;
    float targetBlend = 0.55f;
    float targetLow   = 0.50f;
    float targetHigh  = 0.50f;
    float targetDrive = 0.45f;
    bool bypassed     = true;
    bool wasBypassed  = true;

    float lastLowCoeff  = -1.0f;
    float lastHighCoeff = -1.0f;

    // Phase-coherent 130 Hz crossover (TPT LP + HP sum to unity flat phase)
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> subCrossoverLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> midHighCrossoverHP;

    // Pre-drive focus & post-drive 2x anti-aliasing + active LOW/HIGH EQ
    std::array<Biquad, 2> preMidFocus;
    std::array<Biquad, 2> postDriveLp;
    std::array<Biquad, 2> lowShelfEq;
    std::array<Biquad, 2> highShelfEq;
    std::array<float, 2> prevMidHighIn { 0.0f, 0.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> blendSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> lowSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> highSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSm;
    LoudnessTrim loudnessTrim;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
};

} // namespace BossBD2Sim::DSP
