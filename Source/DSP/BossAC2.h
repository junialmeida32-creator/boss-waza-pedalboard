#pragma once

#include "Amp/AmpDsp.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS AC-2 Acoustic Simulator DSP engine.
 *
 * Converts electric guitar magnetic-pickup signals into an acoustic guitar voice across 4 modes
 * (Standard, Jumbo, Enhance, Piezo), while remaining 100% transparent in bypass for real plugged
 * acoustic guitars:
 *  - Stage 1: Subsonic filter (~65 Hz) + mode-adaptive anti-magnetic pickup mid scoop (~450-850 Hz)
 *             + subtle pick-attack transient enhancer.
 *  - Stage 2 (BODY): 3 parallel acoustic soundboard / Helmholtz cavity modal resonators
 *             (~105 Hz, ~215 Hz, ~430 Hz, Q ~ 3.5-4.8; shifted deeper in Jumbo mode).
 *  - Stage 3 (4 Voicings): Standard (Dreadnought), Jumbo (deep body ~95/185 Hz),
 *             Enhance (articulate presence ~3.2-6.5 kHz), Piezo (tight lows + percussive 2.4-4.2 kHz).
 *  - Stage 4 (TOP & LEVEL): High-shelf / peak air control (~3-8.5 kHz) + clean protection soft-clip
 *             + output LEVEL gain.
 *  - Zero latency (0 samples), zero audio-thread allocations, 20 ms parameter smoothers,
 *    and 8 ms clickless bypass crossfade.
 */
class BossAC2 final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        Standard = 0,
        Jumbo    = 1,
        Enhance  = 2,
        Piezo    = 3
    };

    BossAC2() = default;
    ~BossAC2() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setLevel(float normalizedLevel) noexcept;
    void setTop(float normalizedTop) noexcept;
    void setBody(float normalizedBody) noexcept;
    void setMode(Mode newMode) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] Mode getMode() const noexcept { return targetMode; }
    [[nodiscard]] bool isBypassed() const noexcept { return targetBypassed; }

private:
    static constexpr double kParamSmoothTimeSec  = 0.020;
    static constexpr double kBypassSmoothTimeSec = 0.008;

    void updateModeFilters() noexcept;
    void updateDynamicFilters(float topVal, float bodyVal) noexcept;

    double currentSampleRate = 48000.0;
    int maxBlock             = 512;
    int numCh                = 2;

    float targetLevel  = 0.55f;
    float targetTop    = 0.55f;
    float targetBody   = 0.55f;
    Mode targetMode    = Mode::Standard;
    Mode activeMode    = Mode::Standard;
    bool targetBypassed = true;
    bool wasBypassed   = true;

    float lastTopCoeff  = -1.0f;
    float lastBodyCoeff = -1.0f;

    // Stage 1: subsonic HPF + anti-magnetic pickup mid scoop + pick-transient high-pass detector
    std::array<Biquad, 2> subsonicHp;
    std::array<Biquad, 2> magScoop1;
    std::array<Biquad, 2> magScoop2;
    std::array<Biquad, 2> pickHp;
    std::array<float, 2> fastEnv { 0.0f, 0.0f };
    std::array<float, 2> slowEnv { 0.0f, 0.0f };
    float fastAtk = 0.9f;
    float fastRel = 0.995f;
    float slowAtk = 0.995f;
    float slowRel = 0.9995f;

    // Stage 2: 3 parallel modal body resonators (Helmholtz air mode + top plate dipole + cross-grain mode)
    std::array<Biquad, 2> modal1;
    std::array<Biquad, 2> modal2;
    std::array<Biquad, 2> modal3;
    std::array<Biquad, 2> bodyWarmShelf;

    // Stage 3: Mode voicing shaping filters
    std::array<Biquad, 2> modeShape1;
    std::array<Biquad, 2> modeShape2;

    // Stage 4: TOP control (high-shelf + upper-harmonic brilliance peak) & ultrasonic tame LP
    std::array<Biquad, 2> topShelf;
    std::array<Biquad, 2> topPeak;
    std::array<Biquad, 2> airLimitLp;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> topSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bodySm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassMixSm;
};

} // namespace BossBD2Sim::DSP
