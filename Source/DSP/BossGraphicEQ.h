#pragma once

#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief Reusable 7-band double-precision peaking/shelf biquad Graphic EQ engine.
 *
 * Designed to power both the BOSS GEB-7 Bass Equalizer (50, 120, 400, 500, 800, 4500, 10000 Hz)
 * and future BOSS GE-7 Guitar Equalizer (100..6400 Hz).
 * - Band 0: Low Shelf; Bands 1..5: Constant-Q Peaking; Band 6: High Shelf.
 * - All biquad math runs in IEEE-754 double precision for sub-bass phase/numerical integrity.
 * - Master LEVEL (-15..+15 dB) + safety soft-clip above +12 dBFS.
 * - Latency: 0 samples, zero allocations, 8 ms clickless bypass.
 */
class BossGraphicEQ : public IPedalEffect
{
public:
    static constexpr int kNumBands = 7;

    explicit BossGraphicEQ(std::array<double, kNumBands> bandFreqsHz);
    ~BossGraphicEQ() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    /** Normalized 0..1 maps linearly to -15 dB .. +15 dB (0.5 = 0 dB). */
    void setBandNormalized(int bandIndex, float normalized) noexcept;
    void setLevelNormalized(float normalized) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] const std::array<double, kNumBands>& getBandFrequencies() const noexcept { return freqsHz; }

private:
    struct DoubleBiquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;

        void reset() noexcept { z1 = 0.0; z2 = 0.0; }
        void setLowShelf(double sr, double freq, double q, double gainDb) noexcept;
        void setHighShelf(double sr, double freq, double q, double gainDb) noexcept;
        void setPeaking(double sr, double freq, double q, double gainDb) noexcept;

        [[nodiscard]] inline double process(double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    void updateBandFilter(int bandIndex, float gainDb) noexcept;

    std::array<double, kNumBands> freqsHz;
    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    std::array<float, kNumBands> targetBandNorm { 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f };
    std::array<float, kNumBands> lastBandDb     { -99.0f, -99.0f, -99.0f, -99.0f, -99.0f, -99.0f, -99.0f };
    float targetLevelNorm = 0.5f;
    bool bypassed         = true;
    bool wasBypassed      = true;

    std::array<std::array<DoubleBiquad, kNumBands>, 2> filters {};
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, kNumBands> bandSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
};

/**
 * @brief BOSS GEB-7 Bass Equalizer (50, 120, 400, 500, 800, 4500, 10000 Hz).
 */
class BossGEB7 final : public BossGraphicEQ
{
public:
    BossGEB7()
        : BossGraphicEQ({ 50.0, 120.0, 400.0, 500.0, 800.0, 4500.0, 10000.0 })
    {
    }

    [[nodiscard]] juce::String getName() const { return "GEB-7 Bass Equalizer"; }
};

/**
 * @brief BOSS GE-7 Guitar Equalizer (100, 200, 400, 800, 1600, 3200, 6400 Hz) - reuses BossGraphicEQ.
 */
class BossGE7 final : public BossGraphicEQ
{
public:
    BossGE7()
        : BossGraphicEQ({ 100.0, 200.0, 400.0, 800.0, 1600.0, 3200.0, 6400.0 })
    {
    }

    [[nodiscard]] juce::String getName() const { return "GE-7 Equalizer"; }
};

} // namespace BossBD2Sim::DSP
