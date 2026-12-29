#pragma once

#include "IPedalEffect.h"
#include "LoudnessTrim.h"
#include <juce_dsp/juce_dsp.h>
#include <array>

namespace BossBD2Sim::DSP
{

/**
 * Boss PX-1 Plugout FX — 8-model digital multi-effects pedal.
 *
 * Implements 9 classic Boss stompbox algorithms with zero audio-thread allocations,
 * smoothed parameter updates, 8 ms clickless bypass, and 15 ms glitch-free model crossfading:
 *  0: OD-1 OverDrive  (P1: LEVEL,  P2: OVER DRIVE)
 *  1: PH-1 Phaser     (P1: RATE,   P2: DEPTH, P3: RES)
 *  2: BF-2 Flanger    (P1: MANUAL, P2: DEPTH, P3: RATE)
 *  3: VB-2 Vibrato    (P1: RATE,   P2: DEPTH, P3: RISE)
 *  4: PN-2 Tremolo/Pan(P1: RATE,   P2: DEPTH, P3: PAN)
 *  5: SG-1 Slow Gear  (P1: SENS,   P2: ATTACK,P3: LEVEL)
 *  6: TW-1 T-Wah      (P1: SENS,   P2: PEAK,  P3: DIR)
 *  7: OC-2 Octave     (P1: DIRECT, P2: OCT 1, P3: OCT 2)
 *  8: DS-1 Distortion (P1: TONE,   P2: LEVEL, P3: DIST)
 */
class BossPX1 final : public IPedalEffect
{
public:
    enum class Model : int
    {
        OD1OverDrive  = 0,
        PH1Phaser     = 1,
        BF2Flanger    = 2,
        VB2Vibrato    = 3,
        PN2TremoloPan = 4,
        SG1SlowGear   = 5,
        TW1TWah       = 6,
        OC2Octave     = 7,
        DS1Distortion = 8,
        kNumModels    = 9
    };

    BossPX1() = default;
    ~BossPX1() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override;

    void setModel(Model newModel) noexcept;
    void setParam1(float normalizedValue) noexcept;
    void setParam2(float normalizedValue) noexcept;
    void setParam3(float normalizedValue) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] Model getModel() const noexcept { return targetModel; }
    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }

private:
    void processModelBlock(Model modelToRun, juce::AudioBuffer<float>& buffer);
    void resetModelStates(Model modelToReset);

    void processOD1(juce::AudioBuffer<float>& buffer);
    void processPH1(juce::AudioBuffer<float>& buffer);
    void processBF2(juce::AudioBuffer<float>& buffer);
    void processVB2(juce::AudioBuffer<float>& buffer);
    void processPN2(juce::AudioBuffer<float>& buffer);
    void processSG1(juce::AudioBuffer<float>& buffer);
    void processTW1(juce::AudioBuffer<float>& buffer);
    void processOC2(juce::AudioBuffer<float>& buffer);
    void processDS1(juce::AudioBuffer<float>& buffer);

    double currentSampleRate = 48000.0;
    int currentMaxBlockSize  = 512;
    int currentNumChannels   = 2;

    Model activeModel = Model::OD1OverDrive;
    Model targetModel = Model::OD1OverDrive;
    bool bypassed     = true;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> p1Smooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> p2Smooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> p3Smooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> modelFadeSmooth;
    std::array<LoudnessTrim, static_cast<std::size_t>(Model::kNumModels)> loudnessTrims; // per model: two run while switching

    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> crossfadeBuffer;

    // 0: OD-1 OverDrive
    std::array<juce::dsp::IIR::Filter<float>, 2> od1InputHP;
    std::array<juce::dsp::IIR::Filter<float>, 2> od1MidFocus;
    std::array<juce::dsp::IIR::Filter<float>, 2> od1PostLP;

    // 1: PH-1 Phaser (4-stage all-pass per channel)
    std::array<std::array<float, 4>, 2> ph1States {};
    std::array<float, 2> ph1Feedback {};
    double ph1Phase = 0.0;

    // 1: BF-2 Flanger
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> bf2Delay { 4096 };
    std::array<float, 2> bf2Feedback {};
    double bf2Phase = 0.0;

    // 2: VB-2 Vibrato
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> vb2Delay { 4096 };
    double vb2Phase    = 0.0;
    float vb2RiseEnv   = 0.0f;
    float vb2DepthEnv  = 0.0f;

    // 3: PN-2 Tremolo/Pan
    double pn2Phase = 0.0;

    // 4: SG-1 Slow Gear
    float sg1FastEnv   = 0.0f;
    float sg1SlowGain  = 0.0f;
    bool sg1Triggered  = false;

    // 5: TW-1 T-Wah
    float tw1Env = 0.0f;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> tw1Filter;

    // 6: OC-2 Octave
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> oc2InputLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> oc2SubLP1;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> oc2SubLP2;
    std::array<float, 2> oc2PrevSample {};
    std::array<int, 2> oc2Div2State { 1, 1 };
    std::array<int, 2> oc2Div4State { 1, 1 };
    std::array<int, 2> oc2EdgeCount {};
    std::array<float, 2> oc2Env {};

    // 7: DS-1 Distortion (4x oversampled)
    juce::dsp::Oversampling<float> ds1Oversampling {
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true
    };
    std::array<juce::dsp::IIR::Filter<float>, 2> ds1PreMidFilter;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> ds1ToneLP;
    std::array<juce::dsp::StateVariableTPTFilter<float>, 2> ds1ToneHP;
};

} // namespace BossBD2Sim::DSP
