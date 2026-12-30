#pragma once

#include "UI/LevelMeter.h"
#include "DSP/BossAC2.h"
#include "DSP/BossBassDynamics.h"
#include "DSP/BossCEB3.h"
#include "DSP/BossNS1X.h"
#include "DSP/BossGraphicEQ.h"
#include "DSP/BossIR2.h"
#include "DSP/BossOC2.h"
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
#include "DSP/BossRV6.h"
#include "DSP/BossDM2w.h"
#include "DSP/ModularPedalboard.h"
#include "DSP/OutputLimiter.h"
#include "DSP/ExtraPedalSpecs.h"
#include "DSP/PedalID.h"
#include "Presets/Ex4Memories.h"
#include "Presets/Ex4Pedals.h"
#include "Presets/LoopMemories.h"
#include "Presets/PresetManager.h"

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
    RV6       = 11,
    AC2       = 12,
    BC1X      = 13,
    BB1X      = 14,
    OC2       = 15,
    GEB7      = 16,
    CEB3      = 17,
    NS1X      = 18,
    GE7       = 19,
    IR2       = 20,
    OD1       = 21,
    SD1       = 22,
    SD1w      = 23,
    IR200     = 24,
    NAM       = 25,
    AllChain  = kRouteAllChain // pedals added later have routes after this one, see PedalID.h
};
} // namespace BossBD2Sim

class BossBD2SimAudioProcessor final : public juce::AudioProcessor,
                                       private juce::AsyncUpdater
{
public:
    BossBD2SimAudioProcessor();
    ~BossBD2SimAudioProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    // Input mute (the ENTRADA jack on the case). The standalone app starts muted so a laptop's
    // own mic and speakers can't feed back; inside a DAW it starts open.
    void setInputMuted(bool shouldMute) noexcept { inputMuted.store(shouldMute, std::memory_order_relaxed); }
    [[nodiscard]] bool isInputMuted() const noexcept { return inputMuted.load(std::memory_order_relaxed); }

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
    [[nodiscard]] BossBD2Sim::Presets::PresetManager& getPresetManager() noexcept { return presetManager; }
    [[nodiscard]] const BossBD2Sim::Presets::PresetManager& getPresetManager() const noexcept { return presetManager; }
    [[nodiscard]] float getCp1xGainReductionDb() const noexcept
    {
        return cp1xPedal != nullptr ? cp1xPedal->getGainReductionDb() : 0.0f;
    }
    [[nodiscard]] float getNs1xReductionDb() const noexcept
    {
        return (ns1xPedal != nullptr) ? ns1xPedal->getReductionDb() : 0.0f;
    }
    [[nodiscard]] float getBc1xGainReductionDb() const noexcept
    {
        return bc1xPedal != nullptr ? bc1xPedal->getGainReductionDb() : 0.0f;
    }
    [[nodiscard]] int getTu3wNoteIndex() const noexcept
    {
        return tu3wPedal != nullptr ? tu3wPedal->getDetectedNoteIndex() : -1;
    }
    [[nodiscard]] int getTu3wMidiNote() const noexcept
    {
        return tu3wPedal != nullptr ? tu3wPedal->getDetectedMidiNote() : -1;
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

    bool loadIr200UserIr(bool isSlotB, const juce::File& file)
    {
        if (ir200Pedal == nullptr)
            return false;
        return isSlotB ? ir200Pedal->loadUserIrB(file) : ir200Pedal->loadUserIrA(file);
    }
    [[nodiscard]] float getInputLevelLinear() const noexcept
    {
        return inputLevelLinear.load(std::memory_order_relaxed);
    }
    [[nodiscard]] float getOutputLevelLinear() const noexcept
    {
        return outputLevelLinear.load(std::memory_order_relaxed);
    }
    /** UI thread, once per refresh: loudest input / output since the last call (feeds the header meters). */
    [[nodiscard]] float takeInputPeak() noexcept  { return inputPeakTap.take(); }
    [[nodiscard]] float takeOutputPeak() noexcept { return outputPeakTap.take(); }
    void requestDspReset() noexcept
    {
        pendingDspReset.store(true, std::memory_order_release);
    }
    void setLastEditorSize(int w, int h) noexcept
    {
        lastEditorWidth  = std::clamp(w, 735, 2940);
        lastEditorHeight = std::clamp(h, 540, 2160);
    }
    [[nodiscard]] int getLastEditorWidth() const noexcept  { return lastEditorWidth; }
    [[nodiscard]] int getLastEditorHeight() const noexcept { return lastEditorHeight; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    /** Message thread: loads a .wav into the User IR cabinet and stores its path in the preset metadata. */
    bool loadUserCabIR(const juce::File& file);
    [[nodiscard]] BossBD2Sim::DSP::BossRC5& getLooper() noexcept { return modularBoard.getLooper(); }
    [[nodiscard]] BossBD2Sim::Presets::LoopMemories& getLoopMemories() noexcept { return loopMemories; }
    [[nodiscard]] BossBD2Sim::Presets::Ex4Memories& getEx4Memories() noexcept { return ex4Memories; }
    [[nodiscard]] BossBD2Sim::Presets::Ex4Pedals& getEx4Pedals() noexcept { return ex4Pedals; }
    [[nodiscard]] juce::String getUserCabIRName() const { return modularBoard.getUserIRName(); }

    /** Message thread: loads a .nam neural capture file into the NAM stage. */
    bool loadNamModel(const juce::File& file);
    void clearNamModel();
    [[nodiscard]] bool hasNamModel() const noexcept { return modularBoard.getAmpStage().getNam().hasModel(); }
    [[nodiscard]] juce::String getNamModelName() const { return modularBoard.getAmpStage().getNam().getModelName(); }
    [[nodiscard]] float getNamInputLevelLinear() const noexcept { return modularBoard.getAmpStage().getNam().getInputLevelLinear(); }
    [[nodiscard]] float getNamOutputLevelLinear() const noexcept { return modularBoard.getAmpStage().getNam().getOutputLevelLinear(); }
    [[nodiscard]] double getLastHostBpm() const noexcept { return lastHostBpm.load(std::memory_order_relaxed); }

private:
    juce::AudioProcessorValueTreeState apvts;
    BossBD2Sim::Presets::PresetManager presetManager;
    BossBD2Sim::DSP::ModularPedalboard modularBoard;
    BossBD2Sim::Presets::LoopMemories loopMemories;
    BossBD2Sim::Presets::Ex4Memories ex4Memories;
    BossBD2Sim::Presets::Ex4Pedals ex4Pedals { apvts, ex4Memories };
    BossBD2Sim::DSP::BossTU3w* tu3wPedal = nullptr;
    BossBD2Sim::DSP::BossXS1*  xs1Pedal  = nullptr;
    BossBD2Sim::DSP::BossCP1X* cp1xPedal = nullptr;
    BossBD2Sim::DSP::BossMO2*  mo2Pedal  = nullptr;
    BossBD2Sim::DSP::BossBP1w* bp1wPedal = nullptr;
    BossBD2Sim::DSP::BossBD2*  bd2Pedal  = nullptr;
    BossBD2Sim::DSP::BossPX1*  px1Pedal  = nullptr;
    BossBD2Sim::DSP::BossCE2w* ce2wPedal = nullptr;
    BossBD2Sim::DSP::BossDC2w* dc2wPedal = nullptr;
    BossBD2Sim::DSP::BossRT2*  rt2Pedal  = nullptr;
    BossBD2Sim::DSP::BossDM2w* dm2wPedal = nullptr;
    BossBD2Sim::DSP::BossRV6*  rv6Pedal  = nullptr;
    BossBD2Sim::DSP::BossAC2*  ac2Pedal  = nullptr;
    BossBD2Sim::DSP::BossBC1X* bc1xPedal = nullptr;
    BossBD2Sim::DSP::BossBB1X* bb1xPedal = nullptr;
    BossBD2Sim::DSP::BossOC2*  oc2Pedal  = nullptr;
    BossBD2Sim::DSP::BossGEB7* geb7Pedal = nullptr;
    BossBD2Sim::DSP::BossCEB3* ceb3Pedal = nullptr;
    BossBD2Sim::DSP::BossNS1X* ns1xPedal = nullptr;
    BossBD2Sim::DSP::BossGE7*  ge7Pedal  = nullptr;
    BossBD2Sim::DSP::BossIR2*  ir2Pedal  = nullptr;
    BossBD2Sim::DSP::BossOD1*  od1Pedal  = nullptr;
    BossBD2Sim::DSP::BossSD1*   sd1Pedal   = nullptr;
    BossBD2Sim::DSP::BossSD1w*  sd1wPedal  = nullptr;
    BossBD2Sim::DSP::BossIR200* ir200Pedal = nullptr;

    std::array<std::atomic<float>*, BossBD2Sim::kNumModularSlots> slotIdParams {};

    std::atomic<float>* px1ModelParam    = nullptr;
    std::atomic<float>* px1P1Param       = nullptr;
    std::atomic<float>* px1P2Param       = nullptr;
    std::atomic<float>* px1P3Param       = nullptr;
    std::atomic<float>* px1PositionParam = nullptr;
    std::atomic<float>* px1BypassParam   = nullptr;

    std::atomic<float>* tu3wBypassParam      = nullptr;
    std::atomic<float>* tu3wDisplayModeParam = nullptr;
    std::atomic<float>* tu3wTuningModeParam  = nullptr;
    std::atomic<float>* tu3wRefPitchParam    = nullptr;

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
    std::atomic<float>* outputGainParam       = nullptr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputGainSmooth;
    std::atomic<float> inputLevelLinear       { 0.0f };
    std::atomic<float> outputLevelLinear      { 0.0f };
    BossBD2Sim::DSP::OutputLimiter outputLimiter;
    BossBD2Sim::UI::PeakTap inputPeakTap, outputPeakTap;
    std::atomic<bool>  pendingDspReset        { false };
    int lastEditorWidth                       = 1470;
    int lastEditorHeight                      = 1080;
    std::atomic<float>* bypassParam           = nullptr;
    std::atomic<float>* wazaModeParam         = nullptr;
    std::atomic<float>* oversamplingModeParam = nullptr;

    struct ExtraPedalParams
    {
        std::array<std::atomic<float>*, BossBD2Sim::kMaxExtraParams> values {};
        std::atomic<float>* bypass = nullptr;
    };
    std::array<ExtraPedalParams, BossBD2Sim::kNumExtraPedals> extraParams {};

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

    std::atomic<float>* rv6ELevelParam = nullptr;
    std::atomic<float>* rv6ToneParam   = nullptr;
    std::atomic<float>* rv6TimeParam   = nullptr;
    std::atomic<float>* rv6ModeParam   = nullptr;
    std::atomic<float>* rv6BypassParam = nullptr;

    std::atomic<float>* ac2LevelParam  = nullptr;
    std::atomic<float>* ac2TopParam    = nullptr;
    std::atomic<float>* ac2BodyParam   = nullptr;
    std::atomic<float>* ac2ModeParam   = nullptr;
    std::atomic<float>* ac2BypassParam = nullptr;

    std::atomic<float>* bc1xLevelParam     = nullptr;
    std::atomic<float>* bc1xReleaseParam   = nullptr;
    std::atomic<float>* bc1xRatioParam     = nullptr;
    std::atomic<float>* bc1xThresholdParam = nullptr;
    std::atomic<float>* bc1xBypassParam    = nullptr;

    std::atomic<float>* bb1xLevelParam  = nullptr;
    std::atomic<float>* bb1xBlendParam  = nullptr;
    std::atomic<float>* bb1xLowParam    = nullptr;
    std::atomic<float>* bb1xHighParam   = nullptr;
    std::atomic<float>* bb1xDriveParam  = nullptr;
    std::atomic<float>* bb1xBypassParam = nullptr;

    std::atomic<float>* oc2DirectLevelParam = nullptr;
    std::atomic<float>* oc2Oct1LevelParam   = nullptr;
    std::atomic<float>* oc2Oct2LevelParam   = nullptr;
    std::atomic<float>* oc2BypassParam      = nullptr;

    std::array<std::atomic<float>*, 7> geb7BandParams {};
    std::atomic<float>* geb7LevelParam  = nullptr;
    std::atomic<float>* geb7BypassParam = nullptr;

    std::atomic<float>* ceb3ELevelParam    = nullptr;
    std::atomic<float>* ceb3LowFilterParam = nullptr;
    std::atomic<float>* ceb3RateParam      = nullptr;
    std::atomic<float>* ceb3DepthParam     = nullptr;
    std::atomic<float>* ceb3BypassParam    = nullptr;

    std::atomic<float>* ns1xThresholdParam = nullptr;
    std::atomic<float>* ns1xDecayParam     = nullptr;
    std::atomic<float>* ns1xDampParam      = nullptr;
    std::atomic<float>* ns1xModeParam      = nullptr;
    std::atomic<float>* ns1xKeySourceParam = nullptr;
    std::atomic<float>* ns1xBypassParam    = nullptr;

    std::array<std::atomic<float>*, 7> ge7BandParams {};
    std::atomic<float>* ge7LevelParam  = nullptr;
    std::atomic<float>* ge7BypassParam = nullptr;

    std::atomic<float>* ir2TypeParam     = nullptr;
    std::atomic<float>* ir2GainParam     = nullptr;
    std::atomic<float>* ir2LevelParam    = nullptr;
    std::atomic<float>* ir2BassParam     = nullptr;
    std::atomic<float>* ir2MiddleParam   = nullptr;
    std::atomic<float>* ir2TrebleParam   = nullptr;
    std::atomic<float>* ir2AmbienceParam = nullptr;
    std::atomic<float>* ir2ChannelParam  = nullptr;
    std::atomic<float>* ir2BypassParam   = nullptr;

    std::atomic<float>* od1LevelParam    = nullptr;
    std::atomic<float>* od1DriveParam    = nullptr;
    std::atomic<float>* od1BypassParam   = nullptr;

    std::atomic<float>* sd1LevelParam    = nullptr;
    std::atomic<float>* sd1ToneParam     = nullptr;
    std::atomic<float>* sd1DriveParam    = nullptr;
    std::atomic<float>* sd1BypassParam   = nullptr;

    std::atomic<float>* sd1wLevelParam   = nullptr;
    std::atomic<float>* sd1wToneParam    = nullptr;
    std::atomic<float>* sd1wDriveParam   = nullptr;
    std::atomic<float>* sd1wModeParam    = nullptr;
    std::atomic<float>* sd1wBypassParam  = nullptr;

    std::atomic<float>* ir200AmpTypeParam  = nullptr;
    std::atomic<float>* ir200GainParam     = nullptr;
    std::atomic<float>* ir200LevelParam    = nullptr;
    std::atomic<float>* ir200BassParam     = nullptr;
    std::atomic<float>* ir200MiddleParam   = nullptr;
    std::atomic<float>* ir200TrebleParam   = nullptr;
    std::atomic<float>* ir200AmbienceParam = nullptr;
    std::atomic<float>* ir200AmbTypeParam  = nullptr;
    std::atomic<float>* ir200CabAParam     = nullptr;
    std::atomic<float>* ir200CabBParam     = nullptr;
    std::atomic<float>* ir200IrMixParam    = nullptr;
    std::atomic<float>* ir200OutModeParam  = nullptr;
    std::atomic<float>* ir200BypassParam   = nullptr;

    std::atomic<float>* ampEnabledParam        = nullptr;
    std::atomic<float>* ampModelParam          = nullptr;
    std::atomic<float>* ampVoicingParam        = nullptr;
    std::atomic<float>* ampVariationParam      = nullptr;
    std::atomic<float>* ampBloomParam          = nullptr;
    std::atomic<float>* ampBrightParam         = nullptr;
    std::atomic<float>* ampGainParam           = nullptr;
    std::atomic<float>* ampVolumeParam         = nullptr;
    std::atomic<float>* ampBassParam           = nullptr;
    std::atomic<float>* ampMidParam            = nullptr;
    std::atomic<float>* ampTrebleParam         = nullptr;
    std::atomic<float>* ampContourParam        = nullptr;
    std::atomic<float>* ampResonanceParam      = nullptr;
    std::atomic<float>* ampPresenceParam       = nullptr;
    std::atomic<float>* ampMasterParam         = nullptr;
    std::atomic<float>* ampPowerControlParam   = nullptr;
    std::atomic<float>* ampCabResonanceParam   = nullptr;
    std::atomic<float>* ampFxBoosterOnParam    = nullptr;
    std::atomic<float>* ampFxBoosterValParam   = nullptr;
    std::atomic<float>* ampFxModOnParam        = nullptr;
    std::atomic<float>* ampFxModValParam       = nullptr;
    std::atomic<float>* ampFxFxOnParam         = nullptr;
    std::atomic<float>* ampFxFxValParam        = nullptr;
    std::atomic<float>* ampFxDelayOnParam      = nullptr;
    std::atomic<float>* ampFxDelayValParam     = nullptr;
    std::atomic<float>* ampFxTapMsParam        = nullptr;
    std::atomic<float>* ampFxReverbOnParam     = nullptr;
    std::atomic<float>* ampFxReverbValParam    = nullptr;
    std::atomic<float>* ampSoloOnParam         = nullptr;
    std::atomic<float>* ampSoloLevelParam      = nullptr;
    std::atomic<float>* ampSoloDelayParam      = nullptr;
    std::atomic<float>* ampSoloTapMsParam      = nullptr;
    std::atomic<float>* ampLineOutOnParam      = nullptr;
    std::atomic<float>* ampLineOutAirFeelParam = nullptr;
    std::atomic<float>* ampGlobalEqOnParam     = nullptr;
    std::atomic<float>* ampAirFeelParam        = nullptr;
    std::atomic<float>* ampAcResonanceParam    = nullptr;
    std::atomic<float>* ampAntiFeedbackParam   = nullptr;
    std::atomic<float>* ampBassTypeParam       = nullptr;
    std::atomic<float>* ampBassShapeParam      = nullptr;
    std::atomic<float>* ampBassBlendParam      = nullptr;
    std::atomic<float>* ampBassHiMidParam      = nullptr;
    std::atomic<float>* cabEnabledParam        = nullptr;
    std::atomic<float>* cabModelParam          = nullptr;
    std::atomic<float>* cabLowCutParam         = nullptr;
    std::atomic<float>* cabHighCutParam        = nullptr;
    std::atomic<float>* fxLoopModeParam        = nullptr;
    std::atomic<float>* namEnabledParam        = nullptr;
    std::atomic<float>* namInputDbParam        = nullptr;
    std::atomic<float>* namOutputDbParam       = nullptr;
    std::atomic<float>* namGateEnabledParam    = nullptr;
    std::atomic<float>* namGateThresholdParam  = nullptr;
    std::atomic<float>* namEqEnabledParam      = nullptr;
    std::atomic<float>* namBassParam           = nullptr;
    std::atomic<float>* namMidParam            = nullptr;
    std::atomic<float>* namTrebleParam         = nullptr;
    std::atomic<float>* globalStereoModeParam  = nullptr;
    std::atomic<float>* tempoSyncEnabledParam  = nullptr;
    std::atomic<float>* tempoSyncSubdivParam   = nullptr;
    std::atomic<double> lastHostBpm            { 120.0 };

    [[nodiscard]] BossBD2Sim::DSP::AmpCabSettings readAmpCabSettings() const noexcept;

    int lastReportedLatency = -1;
    int preparedBlockSize   = 512;
    std::atomic<int> pendingLatency { -1 };

    void processChunk(juce::AudioBuffer<float>& buffer);
    void handleAsyncUpdate() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BossBD2SimAudioProcessor)

    std::atomic<bool> inputMuted { false };
};
