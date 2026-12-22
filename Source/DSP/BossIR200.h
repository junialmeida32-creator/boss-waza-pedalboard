#pragma once

#include "Amp/AmpDsp.h"
#include "LoudnessTrim.h"
#include "Amp/CabProcessor.h"
#include "IPedalEffect.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS IR-200 Amp & IR Cabinet DSP engine.
 *
 * Features:
 * - 11 amp models: 8 Guitar amps (JC-120, Twin, Tweed, Diamond, Brit Stack, High-Gain, Brown, X-Modded)
 *   + 3 Bass amps (Natural Bass, Concert Bass, Drive Bass).
 * - Dual simultaneous IR Cabinet engine (Cab A + Cab B via CabProcessor) supporting built-in BOSS/Celestion
 *   voicings and custom user .wav IR files on both slots with blendable Mix.
 * - 3-band active EQ (BASS, MIDDLE, TREBLE) + GAIN + LEVEL.
 * - Stereo Ambience engine with Room, Studio, and Hall modes.
 * - Zero latency (0 samples), zero audio-thread allocations, 20 ms parameter smoothing, 8 ms clickless bypass.
 */
class BossIR200 final : public IPedalEffect
{
public:
    static constexpr int kNumAmpTypes        = 11;
    static constexpr int kNumGuitarAmps      = 8;
    static constexpr int kNumAmbienceType    = 3; // Room, Studio, Hall
    static constexpr int kNumIrPresets       = 155; // 96 BOSS Guitar + 48 BOSS Bass + 10 Celestion Digital + 1 User WAV
    static constexpr int kUserIrPresetIdx    = 154;
    static constexpr int kNumFactoryMemories = 32; // Official BOSS IR-200 Sound List (001-028 Guitar, 029-032 Bass)

    struct FactoryMemory
    {
        int number;
        const char* name;
        const char* description;
        int ampType;
        int cabA;
        int cabB;
        bool isBass;
    };

    enum class AmpType : int
    {
        Natural      = 0,
        JC120        = 1,
        TwinCombo    = 2,
        DiamondAmp   = 3,
        TweedCombo   = 4,
        XHiGain      = 5,
        BritishStack = 6,
        BgrUbMetal   = 7,
        NaturalBass  = 8,
        XDriveBass   = 9,
        ConcertBass  = 10
    };

    enum class AmbienceType : int
    {
        Room   = 0,
        Studio = 1,
        Hall   = 2
    };

    BossIR200() = default;
    ~BossIR200() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setAmpType(AmpType type) noexcept;
    void setGain(float norm) noexcept;
    void setLevel(float norm) noexcept;
    void setBass(float norm) noexcept;
    void setMiddle(float norm) noexcept;
    void setTreble(float norm) noexcept;
    void setAmbienceLevel(float norm) noexcept;
    void setAmbienceType(AmbienceType type) noexcept;
    void setCabAModel(int cabPresetIdx) noexcept;
    void setCabBModel(int cabPresetIdx) noexcept;
    [[nodiscard]] static juce::String getIrPresetCabName(int idx);
    [[nodiscard]] static juce::String getIrPresetMicName(int idx);
    [[nodiscard]] static juce::String getIrPresetCabDescription(int idx);
    [[nodiscard]] static juce::String getIrPresetMicDescription(int idx);
    [[nodiscard]] static const std::array<FactoryMemory, kNumFactoryMemories>& getFactoryMemories() noexcept;
    void setDualIrMix(float normMix) noexcept;
    void setCabOutModeStereo(bool isStereo) noexcept { cabOutStereo = isStereo; }
    void setBypassed(bool shouldBypass) noexcept;

    bool loadUserIrA(const juce::File& file);
    bool loadUserIrB(const juce::File& file);
    void clearUserIrA();
    void clearUserIrB();
    [[nodiscard]] bool hasUserIrA() const noexcept { return cabA.hasUserIR(); }
    [[nodiscard]] bool hasUserIrB() const noexcept { return cabB.hasUserIR(); }
    [[nodiscard]] juce::String getUserIrAName() const { return cabA.getUserIRName(); }
    [[nodiscard]] juce::String getUserIrBName() const { return cabB.getUserIRName(); }

    [[nodiscard]] AmpType getAmpType() const noexcept { return targetAmpType; }
    [[nodiscard]] AmbienceType getAmbienceType() const noexcept { return targetAmbType; }
    [[nodiscard]] bool isBypassed() const noexcept { return targetBypassed; }

private:
    static constexpr double kParamSmoothTimeSec  = 0.020;
    static constexpr double kBypassSmoothTimeSec = 0.008;
    static constexpr int kNumAmbLines            = 4;

    void updateAmpVoicing() noexcept;
    void updateToneStack(float bassVal, float midVal, float trebleVal) noexcept;

    double currentSampleRate = 48000.0;
    int maxBlock             = 512;
    int numCh                = 2;

    AmpType targetAmpType      = AmpType::BritishStack;
    AmpType activeAmpType      = AmpType::BritishStack;
    AmbienceType targetAmbType = AmbienceType::Room;

    float targetGain     = 0.50f;
    float targetLevel    = 0.55f;
    float targetBass     = 0.50f;
    float targetMiddle   = 0.50f;
    float targetTreble   = 0.50f;
    float targetAmbLevel = 0.22f;
    float targetIrMix    = 0.50f;
    bool cabOutStereo    = false;
    bool targetBypassed  = true;

    float lastBassCoeff   = -1.0f;
    float lastMidCoeff    = -1.0f;
    float lastTrebleCoeff = -1.0f;

    float modelDriveMin = 1.4f;
    float modelDriveMax = 12.0f;
    float modelAsym     = 0.14f;
    float modelMidFreq  = 720.0f;

    std::array<Biquad, 2> inputHpf;
    std::array<Biquad, 2> midShape;
    std::array<Biquad, 2> bassFilter;
    std::array<Biquad, 2> midFilter;
    std::array<Biquad, 2> trebleFilter;
    std::array<Biquad, 2> dcBlocker;

    CabProcessor cabA;
    CabProcessor cabB;
    int cabAPresetIdx = 148; // 412 CEL-V30 D57 FAT
    int cabBPresetIdx = 0;   // 112 NATURAL DYN57-S
    std::array<Biquad, 2> cabAMicFilter;
    std::array<Biquad, 2> cabADistFilter;
    std::array<Biquad, 2> cabBMicFilter;
    std::array<Biquad, 2> cabBDistFilter;
    juce::AudioBuffer<float> cabABuffer;
    juce::AudioBuffer<float> cabBBuffer;

    // 4-line stereo ambience FDN/comb network
    std::array<std::vector<float>, kNumAmbLines> ambLines;
    std::array<int, kNumAmbLines> ambLengths {{ 311, 467, 673, 919 }};
    std::array<int, kNumAmbLines> ambWriteIdx {{ 0, 0, 0, 0 }};
    std::array<float, kNumAmbLines> ambLpState {{ 0.0f, 0.0f, 0.0f, 0.0f }};

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bassSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> midSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> trebleSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> ambSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> irMixSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassWetSmooth;
    LoudnessTrim loudnessTrim;

    juce::AudioBuffer<float> dryBuffer;
};

} // namespace BossBD2Sim::DSP
