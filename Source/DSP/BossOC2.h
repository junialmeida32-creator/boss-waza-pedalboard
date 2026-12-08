#pragma once

#include "Amp/AmpDsp.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS OC-2 Octave (Analog Monophonic Sub-Octave Divider).
 *
 * Uses a ~220 Hz pre-filtering stage + zero-crossing flip-flop /2 (-1 oct) and /4 (-2 oct)
 * dividers tracked by a smooth input amplitude envelope follower, plus warm analog low-pass
 * shaping on the sub-octaves and phase-coherent mix with the direct signal.
 * Latency: 0 samples, zero allocations, 8 ms clickless bypass.
 */
class BossOC2 final : public IPedalEffect
{
public:
    BossOC2() = default;
    ~BossOC2() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setDirectLevel(float normalized) noexcept;
    void setOct1Level(float normalized) noexcept;
    void setOct2Level(float normalized) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }
    [[nodiscard]] juce::String getName() const { return "OC-2 Octave"; }

private:
    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float targetDirect = 0.70f;
    float targetOct1   = 0.65f;
    float targetOct2   = 0.35f;
    bool bypassed      = true;
    bool wasBypassed   = true;

    // Monophonic pitch-tracking front-end (~240 Hz LPF + subsonic HPF) + 4th-order analog sub LPFs
    Biquad detectHp;
    Biquad detectLp;
    Biquad oct1PostLp;
    Biquad oct1PostLp2;
    Biquad oct2PostLp;
    Biquad oct2PostLp2;
    Biquad subOutHp;

    float envFollower   = 0.0f;
    float envAtkCoeff   = 0.99f;
    float envRelCoeff   = 0.999f;
    bool prevPositive   = false;
    bool oct1Flip       = false;
    bool oct2Flip       = false;
    int samplesSinceZc  = 0;
    int minHalfPeriod   = 12;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> directSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> oct1Sm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> oct2Sm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
};

} // namespace BossBD2Sim::DSP
