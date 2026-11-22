#pragma once

#include "IPedalEffect.h"

#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS RT-2 Rotary Ensemble DSP module.
 *
 * Dual-rotor (Horn + Drum) rotary speaker emulation with 800 Hz crossover,
 * realistic mechanical inertia for SLOW/FAST speed transitions, Doppler pitch
 * modulation, quadrature stereo AM/pan rotation, warm tube preamp drive, and
 * real-time rotor phase telemetry for the animated circular virtual rotor display.
 */
class BossRT2 final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        Classic122 = 0,
        Bright147  = 1,
        WideStudio = 2
    };

    BossRT2() = default;
    ~BossRT2() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setLevel(float newLevel) noexcept;
    void setDrive(float newDrive) noexcept;
    void setSlowSpeed(float newSlowNorm) noexcept;
    void setFastSpeed(float newFastNorm) noexcept;
    void setMode(Mode newMode) noexcept { mode = newMode; }
    void setFastActive(bool isFast) noexcept { fastActive = isFast; }
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] float getHornPhase() const noexcept { return uiHornPhase.load(std::memory_order_relaxed); }
    [[nodiscard]] float getDrumPhase() const noexcept { return uiDrumPhase.load(std::memory_order_relaxed); }
    [[nodiscard]] bool isFastActive() const noexcept { return fastActive; }
    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }

private:
    static constexpr int kDelaySize = 1024;
    static constexpr int kDelayMask = kDelaySize - 1;

    static float readLinear(const std::vector<float>& buf, float exactPos) noexcept;

    std::vector<float> hornDelay;
    std::vector<float> drumDelay;
    int writePos = 0;

    double currentSampleRate = 48000.0;
    Mode mode                = Mode::Classic122;
    bool fastActive          = false;
    bool bypassed            = false;

    float slowNorm = 0.35f;
    float fastNorm = 0.65f;

    float hornRateHz = 0.8f;
    float drumRateHz = 0.65f;
    float hornPhase  = 0.0f;
    float drumPhase  = 0.25f;

    float lpCrossState  = 0.0f;
    float hornToneState = 0.0f;

    std::atomic<float> uiHornPhase { 0.0f };
    std::atomic<float> uiDrumPhase { 0.25f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassMixSmoother;
};

} // namespace BossBD2Sim::DSP
