#pragma once

#include "DSP/BossTU3w.h"
#include "DSP/BossXS1.h"
#include "DSP/BossCP1X.h"
#include "DSP/BossBP1w.h"
#include "DSP/BossPX1.h"
#include "DSP/BossBD2.h"
#include "DSP/BossCE2w.h"
#include "DSP/BossDC2w.h"
#include "DSP/BossMO2.h"
#include "DSP/BossRT2.h"
#include "DSP/BossDM2w.h"
#include "DSP/PedalboardChain.h"

#include <array>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

namespace BossBD2Sim
{
enum class PedalRoute : int
{
    TU3w      = 0,
    XS1       = 1,
    CP1X      = 2,
    MO2       = 3,
    BP1w      = 4,
    BD2w      = 5,
    PX1       = 6,
    CE2w      = 7,
    DC2w      = 8,
    RT2       = 9,
    DM2w      = 10,
    AllChain  = 11,
    NumPedals = 11
};
} // namespace BossBD2Sim

class BossBD2SimAudioProcessor final : public juce::AudioProcessor
{
public:
    BossBD2SimAudioProcessor();
    ~BossBD2SimAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    [[nodiscard]] juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    [[nodiscard]] float getCp1xGainReductionDb() const noexcept
    {
        return cp1xPedal != nullptr ? cp1xPedal->getGainReductionDb() : 0.0f;
    }
    [[nodiscard]] int getTu3wNoteIndex() const noexcept
    {
        return tu3wPedal != nullptr ? tu3wPedal->getDetectedNoteIndex() : -1;
    }
    [[nodiscard]] float getTu3wCents() const noexcept
    {
        return tu3wPedal != nullptr ? tu3wPedal->getDetectedCents() : 0.0f;
    }
    [[nodiscard]] bool getTu3wHasSignal() const noexcept
    {
        return tu3wPedal != nullptr && tu3wPedal->hasSignal();
    }
    [[nodiscard]] float getRt2HornPhase() const noexcept
    {
        return rt2Pedal != nullptr ? rt2Pedal->getHornPhase() : 0.0f;
    }
    [[nodiscard]] float getRt2DrumPhase() const noexcept
    {
        return rt2Pedal != nullptr ? rt2Pedal->getDrumPhase() : 0.25f;
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct FactoryPreset
    {
        const char* name;
        float gain;
        float tone;
        float level;
        int px1Model;
        float px1P1;
        float px1P2;
        float px1P3;
        int px1Position;
        bool px1Bypass;
        float xs1Balance;
        int xs1Shift;
        int xs1Direction;
        bool xs1Bypass;
    };

    static constexpr std::array<FactoryPreset, 12> kFactoryPresets {{
        { "Classic Blues",        0.45f, 0.50f, 0.50f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.50f, 7, 0, true  },
        { "Clean Boost",          0.12f, 0.55f, 0.72f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.50f, 7, 0, true  },
        { "Edge of Breakup",      0.28f, 0.52f, 0.58f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.50f, 7, 0, true  },
        { "Full Vintage Drive",   0.85f, 0.46f, 0.48f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.50f, 7, 0, true  },
        { "Funk T-Wah",           0.22f, 0.58f, 0.55f, 6, 0.68f, 0.65f, 0.15f, 0, false, 0.50f, 7, 0, true  },
        { "80s Flanger Lead",     0.72f, 0.52f, 0.50f, 2, 0.42f, 0.72f, 0.32f, 1, false, 0.50f, 7, 0, true  },
        { "Ambient Swell SG-1",   0.35f, 0.54f, 0.52f, 5, 0.65f, 0.68f, 0.62f, 1, false, 0.50f, 7, 0, true  },
        { "Vintage Phaser Blues", 0.48f, 0.48f, 0.52f, 1, 0.32f, 0.70f, 0.52f, 0, false, 0.50f, 7, 0, true  },
        { "Eb Half-Step Drop",    0.62f, 0.52f, 0.54f, 0, 0.55f, 0.45f, 0.50f, 1, true,  1.00f, 0, 0, false },
        { "12-String Shimmer",    0.16f, 0.56f, 0.55f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.42f, 7, 2, false },
        { "Sub-Octave Blues",     0.52f, 0.50f, 0.52f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.48f, 7, 0, false },
        { "80s Studio Detune",    0.25f, 0.54f, 0.55f, 0, 0.55f, 0.45f, 0.50f, 1, true,  0.55f, 3, 1, false }
    }};

    juce::AudioProcessorValueTreeState apvts;
    BossBD2Sim::DSP::PedalboardChain pedalChain;
    BossBD2Sim::DSP::BossTU3w* tu3wPedal = nullptr;
    BossBD2Sim::DSP::BossXS1*  xs1Pedal  = nullptr;
    BossBD2Sim::DSP::BossCP1X* cp1xPedal = nullptr;
    BossBD2Sim::DSP::BossMO2*  mo2Pedal  = nullptr;
    BossBD2Sim::DSP::BossBP1w* bp1wPedal = nullptr;
    BossBD2Sim::DSP::BossBD2* bd2Pedal   = nullptr;
    BossBD2Sim::DSP::BossPX1* px1Pedal   = nullptr;
    BossBD2Sim::DSP::BossCE2w* ce2wPedal = nullptr;
    BossBD2Sim::DSP::BossDC2w* dc2wPedal = nullptr;
    BossBD2Sim::DSP::BossRT2*  rt2Pedal  = nullptr;
    BossBD2Sim::DSP::BossDM2w* dm2wPedal = nullptr;
    bool currentPx1PostDrive = true;
    int currentProgramIndex = 0;

    std::atomic<float>* px1ModelParam    = nullptr;
    std::atomic<float>* px1P1Param       = nullptr;
    std::atomic<float>* px1P2Param       = nullptr;
    std::atomic<float>* px1P3Param       = nullptr;
    std::atomic<float>* px1PositionParam = nullptr;
    std::atomic<float>* px1BypassParam   = nullptr;

    std::atomic<float>* tu3wBypassParam      = nullptr;
    std::atomic<float>* tu3wDisplayModeParam = nullptr;

    std::atomic<float>* xs1BalanceParam    = nullptr;
    std::atomic<float>* xs1ShiftParam      = nullptr;
    std::atomic<float>* xs1DirectionParam  = nullptr;
    std::atomic<float>* xs1SwitchModeParam = nullptr;
    std::atomic<float>* xs1BypassParam     = nullptr;

    std::atomic<float>* cp1xLevelParam  = nullptr;
    std::atomic<float>* cp1xAttackParam = nullptr;
    std::atomic<float>* cp1xRatioParam  = nullptr;
    std::atomic<float>* cp1xCompParam   = nullptr;
    std::atomic<float>* cp1xBypassParam = nullptr;

    std::atomic<float>* bp1wLevelParam  = nullptr;
    std::atomic<float>* bp1wGainParam   = nullptr;
    std::atomic<float>* bp1wModeParam   = nullptr;
    std::atomic<float>* bp1wBypassParam = nullptr;

    std::atomic<float>* gainParam             = nullptr;
    std::atomic<float>* toneParam             = nullptr;
    std::atomic<float>* levelParam            = nullptr;
    std::atomic<float>* inputTrimParam        = nullptr;
    std::atomic<float>* bypassParam           = nullptr;
    std::atomic<float>* wazaModeParam         = nullptr;
    std::atomic<float>* oversamplingModeParam = nullptr;

    std::atomic<float>* pedalRoutingParam = nullptr;
    std::atomic<float>* ce2wRateParam     = nullptr;
    std::atomic<float>* ce2wDepthParam    = nullptr;
    std::atomic<float>* ce2wModeParam     = nullptr;
    std::atomic<float>* ce2wBypassParam   = nullptr;

    std::atomic<float>* dm2wRepeatRateParam = nullptr;
    std::atomic<float>* dm2wEchoParam       = nullptr;
    std::atomic<float>* dm2wIntensityParam  = nullptr;
    std::atomic<float>* dm2wModeParam       = nullptr;
    std::atomic<float>* dm2wBypassParam     = nullptr;

    std::atomic<float>* mo2BalanceParam = nullptr;
    std::atomic<float>* mo2ToneParam    = nullptr;
    std::atomic<float>* mo2DetuneParam  = nullptr;
    std::atomic<float>* mo2ModeParam    = nullptr;
    std::atomic<float>* mo2BypassParam  = nullptr;
    std::atomic<float>* dc2wModeParam   = nullptr;
    std::atomic<float>* dc2wButtonParam = nullptr;
    std::atomic<float>* dc2wBypassParam = nullptr;

    std::atomic<float>* rt2LevelParam  = nullptr;
    std::atomic<float>* rt2DriveParam  = nullptr;
    std::atomic<float>* rt2SlowParam   = nullptr;
    std::atomic<float>* rt2FastParam   = nullptr;
    std::atomic<float>* rt2ModeParam   = nullptr;
    std::atomic<float>* rt2SpeedParam  = nullptr;
    std::atomic<float>* rt2BypassParam = nullptr;

    int lastReportedLatency = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BossBD2SimAudioProcessor)
};
