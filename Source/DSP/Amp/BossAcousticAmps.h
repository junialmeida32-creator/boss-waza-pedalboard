#pragma once

#include "AmpDsp.h"
#include "IAmpModel.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS AC-22LX Acoustic Amplifier with 5-mode stereo Air Feel engine.
 *
 * - Crystalline high-headroom acoustic preamp + acoustic-calibrated 3-band EQ (Bass 95 Hz,
 *   Middle 720 Hz, Treble 5.2 kHz).
 * - Zero-latency real-stereo Air Feel engine (`params.airFeel`: 0..4):
 *     * 0 = Dry      : clean direct stereo signal without spatialization.
 *     * 1 = XY       : focused, phase-coherent stereo image with short studio early reflections.
 *     * 2 = AB       : wide spaced-pair stereo image with subtle inter-channel time & spectral
 *                      offsets (mono-compatible).
 *     * 3 = ORTF     : natural 17 cm 110-deg stereo mic balance with gentle high-frequency air.
 *     * 4 = Mid-Side : solid center with rich, enveloping stereo side ambience.
 */
class BossAC22LXAmp final : public IAmpModel
{
public:
    static constexpr int kNumAirFeelModes = 5;

    BossAC22LXAmp() = default;
    ~BossAC22LXAmp() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void setParams(const AmpParams& newParams) noexcept override;
    void processPreamp(juce::AudioBuffer<float>& buffer) override;
    void processPowerAmp(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

private:
    static constexpr int kChunk = 64;

    void preChunk(juce::AudioBuffer<float>& sub) noexcept;
    void powerChunk(juce::AudioBuffer<float>& sub) noexcept;
    void updateAirFeelFilters() noexcept;

    double sampleRate = 48000.0;
    int numCh         = 2;
    AmpParams params;
    int activeAirFeel = -1;

    std::array<Biquad, 2> dcBlock, subHp, bassEq, midEq, trebleEq;

    // Air Feel per-channel spectral shaping & side-chain reflection filters
    Biquad airSpecL, airSpecR;
    Biquad sideHp, sideAirShelf;

    // Pre-allocated short early-reflection delay ring buffers (zero allocation in process)
    std::array<std::vector<float>, 2> reflBuf;
    int reflMask     = 0;
    int reflWritePos = 0;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSm, volumeSm, bassSm, midSm, trebleSm, masterSm;
};

/**
 * @brief BOSS Acoustic Singer Pro Bi-Amp Acoustic Amplifier.
 *
 * - Acoustic Resonance circuit (`params.acResonance`: 0..1): dynamic top-plate wood resonance
 *   restoration (~115 Hz & ~235 Hz modal filters) combined with transient-sensitive piezo quack
 *   smoothing around 2.4-3.8 kHz.
 * - Musical 3-band EQ (Bass 90 Hz, Middle 780 Hz, Treble 5.5 kHz).
 * - Anti-Feedback Notch filter (`params.antiFeedback`: 0..1): disabled when <= 0.05; above 0.05
 *   applies a narrow Q ~ 10 surgical notch filter sweeping 80 Hz..800 Hz.
 * - Latency: 0 samples, zero audio-thread allocations.
 */
class BossAcousticSingerAmp final : public IAmpModel
{
public:
    BossAcousticSingerAmp() = default;
    ~BossAcousticSingerAmp() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void setParams(const AmpParams& newParams) noexcept override;
    void processPreamp(juce::AudioBuffer<float>& buffer) override;
    void processPowerAmp(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    /** Maps normalized antiFeedback (0.05..1.0) logarithmically to 80 Hz..800 Hz. */
    [[nodiscard]] static double mapAntiFeedbackFreqHz(float normVal) noexcept;

private:
    static constexpr int kChunk = 64;

    void preChunk(juce::AudioBuffer<float>& sub) noexcept;
    void powerChunk(juce::AudioBuffer<float>& sub) noexcept;

    double sampleRate = 48000.0;
    int numCh         = 2;
    AmpParams params;

    std::array<Biquad, 2> dcBlock, subHp, bassEq, midEq, trebleEq;

    // Acoustic Resonance modal & piezo-taming filters
    std::array<Biquad, 2> resModalLow, resModalMid, piezoTameEq, resAirShelf;
    std::array<float, 2> resEnv { 0.0f, 0.0f };
    float envAtk = 0.95f;
    float envRel = 0.998f;

    // Anti-feedback surgical notch filter (Q = 10, 80..800 Hz)
    std::array<Biquad, 2> notchFilter;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSm, volumeSm, bassSm, midSm, trebleSm, masterSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> acResSm, antiFbSm;
};

} // namespace BossBD2Sim::DSP
