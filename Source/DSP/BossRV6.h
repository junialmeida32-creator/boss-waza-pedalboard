#pragma once

#include "AnalogModels.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Stereo 8-line FDN reverb engine modeling the BOSS RV-6 Reverb.
 *
 * Architecture:
 *  - True stereo input diffusion (2 x 4-stage series all-pass diffusers)
 *  - Mode-aware spring dispersion network (for Spring mode chirp & metallic bounce)
 *  - 8-line Householder FDN (out_i = in_i - 0.25 * sum) with mutually prime delay lengths
 *    scaled cleanly to any sample rate and modulated via quadrature LFOs
 *  - Per-line loop damping low-pass filter, DC blocker, and soft saturation
 *  - Dual-tap overlapping Hann-windowed +1 octave shimmer engine in feedback (for Shimmer mode)
 *  - 5 authentic RV-6 modes: Room, Hall, Plate, Spring, Shimmer
 *  - Zero latency (0 samples), zero audio-thread allocations, 25 ms parameter smoothers,
 *    and 8 ms clickless bypass crossfade
 */
class BossRV6 final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        Room    = 0,
        Hall    = 1,
        Plate   = 2,
        Spring  = 3,
        Shimmer = 4
    };

    BossRV6() = default;
    ~BossRV6() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setELevel(float normalizedLevel) noexcept;
    void setTone(float normalizedTone) noexcept;
    void setTime(float normalizedTime) noexcept;
    void setMode(Mode newMode) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] Mode getMode() const noexcept { return targetMode; }
    [[nodiscard]] bool isBypassed() const noexcept { return targetBypassed; }

private:
    static constexpr int kNumLines                = 8;
    static constexpr int kNumDiffuserStages       = 4;
    static constexpr double kParamSmoothTimeSec   = 0.025;
    static constexpr double kBypassSmoothTimeSec  = 0.008;

    struct AllPassDelay
    {
        std::vector<float> buffer;
        int mask       = 0;
        int writeIdx   = 0;
        int delaySamps = 1;

        void allocate(int maxSamples);
        void reset() noexcept;
        [[nodiscard]] float process(float input, float coeff) noexcept;
    };

    struct TankLine
    {
        std::vector<float> buffer;
        int mask           = 0;
        int writeIdx       = 0;
        float baseSamples  = 1000.0f;
        float lfoPhase     = 0.0f;
        float fbGain       = 0.5f;

        OnePoleTPT dampLpf;
        OnePoleTPT dcBlocker;

        void allocate(int maxSamples);
        void reset() noexcept;
        void write(float sample) noexcept;
        [[nodiscard]] float readInterpolated(float delayInSamples) const noexcept;
    };

    struct ShimmerShifter
    {
        std::vector<float> buffer;
        int mask        = 0;
        int writeIdx    = 0;
        int grainLen    = 2048;
        float phaseA    = 0.0f;

        OnePoleTPT hpf;
        OnePoleTPT silkLpf;

        void prepare(double sampleRate);
        void reset() noexcept;
        [[nodiscard]] float process(float input) noexcept;
    };

    void updateControlDerivedState(float toneVal, float timeVal, float activeModeIdx) noexcept;
    void resetTankOnly() noexcept;

    double baseSampleRate = 48000.0;
    int preparedChannels  = 2;

    std::array<AllPassDelay, kNumDiffuserStages> diffuserL;
    std::array<AllPassDelay, kNumDiffuserStages> diffuserR;
    std::array<AllPassDelay, 2> springChirpL;
    std::array<AllPassDelay, 2> springChirpR;
    std::array<TankLine, kNumLines> tankLines;
    ShimmerShifter shimmerShifter;

    std::array<OnePoleTPT, 2> wetOutHpf;
    std::array<OnePoleTPT, 2> wetOutLpf;
    std::array<OnePoleTPT, 2> springMidLpf;
    std::array<OnePoleTPT, 2> preDelayFilter;

    std::vector<float> preDelayBufL;
    std::vector<float> preDelayBufR;
    int preDelayMask  = 0;
    int preDelayWrite = 0;
    float preDelaySamples = 64.0f;

    float lfoPhaseInc = 0.0f;
    float lfoDepth    = 6.0f;

    float diffuserCoeff      = 0.62f;
    float modeWetTrim        = 1.0f;
    float dampCutoffHz       = 5500.0f;
    float outCutoffHz        = 8500.0f;
    float hpCutoffHz         = 95.0f;
    bool clearedWhileBypassed = false;

    float targetELevel  = 0.38f;
    float targetTone    = 0.55f;
    float targetTime    = 0.48f;
    Mode targetMode     = Mode::Hall;
    bool targetBypassed = false;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedELevel;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedTone;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedTime;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedShimmerMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedSpringMix;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedActiveMix;
};

} // namespace BossBD2Sim::DSP
