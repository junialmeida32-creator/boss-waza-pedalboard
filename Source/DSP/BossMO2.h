#pragma once

#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS MO-2 Multi Overtone DSP module.
 *
 * Polyphonic harmonic overtone synthesizer + stereo detune modulation
 * modeling the 3 MO-2 modes (Harmonic Unison, Octave-Up Shimmer, and Sub +
 * Octave Pad) with tone filter, stereo micro-detune delay lines, and
 * clickless 8 ms bypass.
 */
class BossMO2 final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        Mode1 = 0, // Harmonic Unison
        Mode2 = 1, // Octave-Up Shimmer
        Mode3 = 2  // Sub + Octave-Up Pad
    };

    BossMO2() = default;
    ~BossMO2() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setBalance(float newBalance) noexcept;
    void setTone(float newTone) noexcept;
    void setDetune(float newDetune) noexcept;
    void setMode(Mode newMode) noexcept { mode = newMode; }
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] float getBalance() const noexcept { return balance; }
    [[nodiscard]] Mode getMode() const noexcept { return mode; }
    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }

private:
    static constexpr int kDelaySize = 1024;
    static constexpr int kDelayMask = kDelaySize - 1;

    static float readLinear(const std::vector<float>& buf, float exactPos) noexcept;

    std::array<std::vector<float>, 2> detuneDelays;
    int writePos = 0;

    double currentSampleRate = 48000.0;
    Mode mode                = Mode::Mode2;
    float balance            = 0.50f;
    bool bypassed            = false;

    float lfoPhase = 0.0f;

    // Harmonic / Sub tracking & filtering state
    float dcInPrev      = 0.0f;
    float dcOutPrev     = 0.0f;
    float prevMono      = 0.0f;
    float subSign       = 1.0f;
    float envFollow     = 0.0f;
    float subLp1        = 0.0f;
    float subLp2        = 0.0f;
    std::array<float, 2> toneLp1 { 0.0f, 0.0f };
    std::array<float, 2> toneLp2 { 0.0f, 0.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> balanceSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> toneSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> detuneSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassMixSmoother;
};

} // namespace BossBD2Sim::DSP
