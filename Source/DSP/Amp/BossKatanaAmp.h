#pragma once

#include "AmpDsp.h"
#include "IAmpModel.h"

#include <array>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS KATANA ARTIST Gen 3 (100W) guitar amplifier model.
 *
 * Complete signal chain:
 *  - Preamp (before FX Loop):
 *      [Internal BOOSTER] -> Tight HP + Mid Push (Voicing x VARIATION) ->
 *      Gen 3 BLOOM dynamic transient shaper -> Oversampled (2x/4x) asymmetric Tube Logic stages ->
 *      Fizz LP -> DC Blocker -> 3-Band Tone Stack (BASS / MIDDLE / TREBLE) + 3-curve CONTOUR ->
 *      Preamp VOLUME -> [Internal MOD / FX / DELAY / REVERB]
 *  - Power Amp (after FX Loop):
 *      [SOLO Level Boost + SOLO Delay] -> Tube Logic Power Stage (RESONANCE + PRESENCE +
 *      CAB RESONANCE [Vintage/Modern/Deep] + POWER CONTROL [Standby / 0.5W / Half / Max] + MASTER) ->
 *      [LINE OUT AIR FEEL (Custom/Rec/Blend/Live)] -> [GLOBAL EQ]
 */
class BossKatanaAmp final : public IAmpModel
{
public:
    enum class Voicing : int
    {
        Clean    = 0,
        Pushed   = 1,
        Crunch   = 2,
        Lead     = 3,
        Brown    = 4,
        Acoustic = 5
    };

    static constexpr int kNumVoicings = 6;

    BossKatanaAmp() = default;
    ~BossKatanaAmp() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void setParams(const AmpParams& newParams) noexcept override;
    void processPreamp(juce::AudioBuffer<float>& buffer) override;
    void processPowerAmp(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override;

private:
    static constexpr int kChunk = 64;

    struct VoicingSpec
    {
        float gainMinDb;
        float gainMaxDb;
        float bias;
        float stage2;
        float hpHz;
        float midPushHz;
        float midPushDb;
        float fizzHz;
        float outTrim;
        bool highGain;
    };

    static VoicingSpec specFor(int voicing, bool variation) noexcept;
    static float shape(float v, float bias, float stage2, bool bloomActive) noexcept;
    void applyVoicingFilters() noexcept;
    void updateContourAndAuxFilters() noexcept;
    void preChunk(juce::AudioBuffer<float>& sub) noexcept;
    void powerChunk(juce::AudioBuffer<float>& sub) noexcept;
    [[nodiscard]] juce::dsp::Oversampling<float>& activeOversampler() noexcept;
    [[nodiscard]] const juce::dsp::Oversampling<float>& activeOversampler() const noexcept;

    double sampleRate = 48000.0;
    int numCh         = 2;

    std::unique_ptr<juce::dsp::Oversampling<float>> os2;
    std::unique_ptr<juce::dsp::Oversampling<float>> os4;
    bool useFourX = false;

    AmpParams params;
    int voicingIdx       = 0;
    bool variationActive = false;
    bool bloomActive     = false;
    int contourIdx       = 0;
    int cabResIdx        = 0;
    int airFeelIdx       = 1;

    std::array<float, kChunk> gainLin {};

    std::array<Biquad, 2> boosterMid, tight, push, bloomLow, bloomAir, fizz, dcBlock;
    std::array<Biquad, 2> bassEq, midEq, trebleEq, contourEq1, contourEq2;
    std::array<Biquad, 2> resonanceEq, presenceEq, cabResEq1, cabResEq2;
    std::array<Biquad, 2> airFeelEq1, airFeelEq2, globalEqHp, globalEqMid, globalEqHigh;
    std::array<Biquad, 2> delayDampLp, soloDelayDampLp, reverbDampLp;

    // Preallocated internal effects circular buffers (zero audio-thread allocations)
    std::array<std::vector<float>, 2> modBuf;
    int modMask     = 0;
    int modWritePos = 0;
    float modPhase  = 0.0f;

    std::array<std::array<float, 4>, 2> phaserState {};
    float phaserPhase = 0.0f;

    std::array<std::vector<float>, 2> delayBuf;
    int delayMask     = 0;
    int delayWritePos = 0;

    std::array<std::vector<float>, 2> soloDelayBuf;
    int soloDelayMask     = 0;
    int soloDelayWritePos = 0;

    std::array<std::vector<float>, 2> revBuf1;
    std::array<std::vector<float>, 2> revBuf2;
    int revMask1 = 0, revMask2 = 0;
    int revPos1  = 0, revPos2  = 0;

    float powerEnv   = 0.0f;
    float envAttack  = 0.0f;
    float envRelease = 0.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSm, volumeSm, bassSm, midSm, trebleSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> resonanceSm, presenceSm, masterSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> standbyMixSm, soloMixSm;
};

} // namespace BossBD2Sim::DSP
