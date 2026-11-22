#pragma once

#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS DC-2W Dimension C (Waza Craft) DSP module.
 *
 * Models the iconic knobless spatial chorus with 4 preset buttons (1..4) and
 * S (DC-2) / SDD-320 (Dimension D) voicing, using dual opposite-polarity
 * triangle-LFO BBD delay lines for lush 3D stereo width without pitch wobble.
 */
class BossDC2w final : public IPedalEffect
{
public:
    enum class Voicing : int
    {
        Standard = 0, // Classic DC-2
        SDD320   = 1  // Roland Dimension D rack voicing
    };

    BossDC2w() = default;
    ~BossDC2w() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setVoicing(Voicing newVoicing) noexcept { voicing = newVoicing; }
    void setButtonIndex(int newButtonIndex) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] Voicing getVoicing() const noexcept { return voicing; }
    [[nodiscard]] int getButtonIndex() const noexcept { return buttonIndex; }
    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }

private:
    static constexpr int kDelaySize = 2048;
    static constexpr int kDelayMask = kDelaySize - 1;

    static float readCubic(const std::vector<float>& buf, float exactPos) noexcept;

    std::array<std::vector<float>, 2> delayLines;
    int writePos = 0;

    double currentSampleRate = 48000.0;
    Voicing voicing          = Voicing::Standard;
    int buttonIndex          = 0; // 0..3 -> Buttons 1..4
    bool bypassed            = false;

    float lfoPhase = 0.0f;
    std::array<float, 2> lpfState { 0.0f, 0.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> depthMsSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rateHzSmoother;
};

} // namespace BossBD2Sim::DSP
