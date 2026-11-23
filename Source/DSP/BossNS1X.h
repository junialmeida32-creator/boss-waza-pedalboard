#pragma once

#include "IPedalEffect.h"

#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS NS-1X Noise Suppressor.
 *
 * - Sidechain band-pass 85 Hz..6 kHz (2nd-order HP + LP, double precision).
 * - 3 dB hysteresis between open/close thresholds.
 * - Modes: 0 = Reduction (soft, DAMP dB), 1 = Gate (hard, -80 dB), 2 = Mute (full silence).
 * - Key source: 0 = Inline (own input), 1 = Guitar Input 4CM (pre-board input, read-only pointer).
 * - Latency 0, zero allocations, 8 ms clickless bypass.
 */
class BossNS1X final : public IPedalEffect
{
public:
    BossNS1X() = default;
    ~BossNS1X() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setThresholdDb(float db) noexcept;   // -75..-15
    void setDecayMs(float ms) noexcept;       // 20..800
    void setDampDb(float db) noexcept;        // 0..-60
    void setMode(int mode) noexcept;          // 0..2
    void setKeySource(int src) noexcept;      // 0 inline, 1 4CM
    void setBypassed(bool shouldBypass) noexcept;

    /** Read-only pointer to the pre-board guitar input (set by ModularPedalboard / Processor). */
    void setExternalKey(const juce::AudioBuffer<float>* keyBuffer) noexcept { externalKey.store(keyBuffer, std::memory_order_release); }

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] juce::String getName() const { return "NS-1X Noise Suppressor"; }
    [[nodiscard]] float getReductionDb() const noexcept { return reductionDb.load(std::memory_order_relaxed); }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        void reset() noexcept { z1 = z2 = 0.0; }
        void setHighPass(double sr, double f, double q) noexcept;
        void setLowPass(double sr, double f, double q) noexcept;
        [[nodiscard]] inline double process(double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    void updateCoefficients() noexcept;

    double sampleRate = 48000.0;
    int numChannelsCfg = 2;

    std::atomic<float> thresholdDb { -45.0f };
    std::atomic<float> decayMs     { 200.0f };
    std::atomic<float> dampDb      { -30.0f };
    std::atomic<int>   mode        { 0 };
    std::atomic<int>   keySource   { 1 };
    bool bypassed = true;

    std::atomic<const juce::AudioBuffer<float>*> externalKey { nullptr };
    std::atomic<float> reductionDb { 0.0f };

    Biquad keyHP, keyLP;
    double envelope = 0.0;
    float  gain     = 1.0f;
    bool   open     = true;
    float  envAttackCoeff = 0.0f, envReleaseCoeff = 0.0f, gainAttackCoeff = 0.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
};

} // namespace BossBD2Sim::DSP
