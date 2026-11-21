#pragma once

#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Boss XS-1 Poly Shifter DSP module.
 *
 * Implements a low-latency polyphonic pitch shifter (4-head Hann overlap-add
 * with 4-point Lagrange interpolation and short WSOLA zero-crossing alignment)
 * plus a studio stereo micro-detune mode and clickless 8 ms bypass.
 */
class BossXS1 final : public IPedalEffect
{
public:
    enum class Direction : int
    {
        Down   = 0,
        Detune = 1,
        Up     = 2
    };

    static constexpr int kNumShiftPositions = 10;
    static constexpr std::array<int, kNumShiftPositions> kShiftSemitones {{
        1, 2, 3, 4, 5, 6, 7, 12, 24, 36
    }};
    static constexpr std::array<float, kNumShiftPositions> kDetuneCents {{
        4.0f, 6.0f, 8.5f, 11.0f, 13.5f, 16.0f, 18.5f, 21.0f, 23.0f, 25.0f
    }};

    BossXS1() = default;
    ~BossXS1() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return latencySamples; }

    void setBalance(float newBalance) noexcept;
    void setShiftIndex(int newShiftIndex) noexcept;
    void setDirection(int newDirectionIndex) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] float getBalance() const noexcept { return targetBalance; }
    [[nodiscard]] int getShiftIndex() const noexcept { return shiftIndex; }
    [[nodiscard]] int getDirection() const noexcept { return static_cast<int>(direction); }
    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }

private:
    static constexpr int kBufferSize = 8192;
    static constexpr int kBufferMask = kBufferSize - 1;
    static constexpr float kMinGuardSamples = 8.0f;
    static constexpr int kWsolaSearchRadius = 24;

    struct ChannelState
    {
        std::vector<float> ringBuffer;
        std::vector<float> dryDelayBuffer;
        int writePos = 0;
        float masterPhase = 0.0f;
        std::array<float, 4> headPrevPhase { 0.0f, 0.25f, 0.50f, 0.75f };
        std::array<float, 4> headWsolaOffset { 0.0f, 0.0f, 0.0f, 0.0f };
        float aaLpState = 0.0f;
        float dcInPrev  = 0.0f;
        float dcOutPrev = 0.0f;
    };

    void updateTargetRatios() noexcept;
    static float readLagrange4(const std::vector<float>& buf, float exactReadPos) noexcept;
    static float findZeroCrossingOffset(const std::vector<float>& buf, int nominalIdx) noexcept;

    std::vector<ChannelState> channels;

    double currentSampleRate = 48000.0;
    int latencySamples       = 384;
    float grainSpanSamples   = 768.0f;

    float targetBalance = 0.5f;
    int shiftIndex      = 7; // Default: 1 OCT
    Direction direction = Direction::Down;
    bool bypassed       = false;

    float targetRatioL = 0.5f;
    float targetRatioR = 0.5f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> balanceSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> ratioLSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> ratioRSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassMixSmoother;
};

} // namespace BossBD2Sim::DSP
