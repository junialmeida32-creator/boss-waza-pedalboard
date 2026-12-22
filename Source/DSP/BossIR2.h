#pragma once

#include "Amp/AmpDsp.h"
#include "LoudnessTrim.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS IR-2 Amp & Cabinet DSP engine.
 *
 * 11 classic & BOSS original amp models paired with minimum-phase Celestion-style
 * cabinet IR filter cascades, 3-band tone stack (BASS / MIDDLE / TREBLE),
 * GAIN / LEVEL, stereo room AMBIENCE, and Channel A/B switching.
 *
 * Zero latency (0 samples), zero audio-thread allocations, 20 ms parameter smoothers,
 * and 8 ms clickless bypass crossfade.
 */
class BossIR2 final : public IPedalEffect
{
public:
    static constexpr int kNumTypes = 11;

    enum class Type : int
    {
        Clean   = 0,
        Twin    = 1,
        Tweed   = 2,
        Diamond = 3,
        Crunch  = 4,
        Brit    = 5,
        HiGain  = 6,
        Sldn    = 7,
        Brown   = 8,
        Modded  = 9,
        Rfier   = 10
    };

    BossIR2() = default;
    ~BossIR2() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setType(Type newType) noexcept;
    void setGain(float normalizedGain) noexcept;
    void setLevel(float normalizedLevel) noexcept;
    void setBass(float normalizedBass) noexcept;
    void setMiddle(float normalizedMiddle) noexcept;
    void setTreble(float normalizedTreble) noexcept;
    void setAmbience(float normalizedAmbience) noexcept;
    void setChannelB(bool isChannelB) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] Type getType() const noexcept { return targetType; }
    [[nodiscard]] bool isChannelB() const noexcept { return targetChannelB; }
    [[nodiscard]] bool isBypassed() const noexcept { return targetBypassed; }

private:
    static constexpr double kParamSmoothTimeSec  = 0.020;
    static constexpr double kBypassSmoothTimeSec = 0.008;
    static constexpr int kNumAmbLines            = 4;

    void updateAmpAndCabVoicing() noexcept;
    void updateToneStack(float bassVal, float midVal, float trebleVal) noexcept;

    double currentSampleRate = 48000.0;
    int maxBlock             = 512;
    int numCh                = 2;

    Type targetType      = Type::Brit;
    Type activeType      = Type::Brit;
    float targetGain     = 0.50f;
    float targetLevel    = 0.55f;
    float targetBass     = 0.50f;
    float targetMiddle   = 0.50f;
    float targetTreble   = 0.50f;
    float targetAmbience = 0.25f;
    bool targetChannelB  = false;
    bool targetBypassed  = true;

    float lastBassCoeff   = -1.0f;
    float lastMidCoeff    = -1.0f;
    float lastTrebleCoeff = -1.0f;

    // Amp voicing parameters derived from activeType
    float modelDriveMin   = 1.5f;
    float modelDriveMax   = 12.0f;
    float modelAsym       = 0.14f;
    float modelMidFreq    = 700.0f;
    float modelCabTrim    = 1.0f;

    // Preamp + Power-amp + Tone stack + 4-stage Cab IR per channel
    std::array<Biquad, 2> inputHpf;
    std::array<Biquad, 2> preMidPush;
    std::array<Biquad, 2> interStageHpf;
    std::array<Biquad, 2> eqBass;
    std::array<Biquad, 2> eqMid;
    std::array<Biquad, 2> eqTreble;
    std::array<std::array<Biquad, 4>, 2> cabStages;

    // Preallocated stereo room ambience (short damped delay network)
    std::array<std::array<std::vector<float>, kNumAmbLines>, 2> ambBuffers;
    std::array<std::array<int, kNumAmbLines>, 2> ambWriteIdx {};
    std::array<std::array<int, kNumAmbLines>, 2> ambLengths {};
    std::array<float, 2> ambDampState { 0.0f, 0.0f };
    float ambDampCoeff = 0.45f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bassSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> midSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> trebleSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> ambienceSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassWetSmooth;
    LoudnessTrim loudnessTrim;

    juce::AudioBuffer<float> dryBuffer;
};

} // namespace BossBD2Sim::DSP
