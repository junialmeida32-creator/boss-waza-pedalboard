#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ResourcePaths.h"

namespace
{
// The app was renamed from "Boss Waza Pedalboard" to "J" and then "JP". JUCE's standalone keeps the audio
// device setup and the last board in "<app name>.settings", and reads it before the plugin is
// created, so the old file is copied to the new name at program start. Runs only inside the
// standalone app itself (never inside a DAW) and never overwrites a newer file.
const bool legacyStandaloneSettingsMigrated = []
{
    const auto app = juce::File::getSpecialLocation(juce::File::currentApplicationFile);
    if (app.getFileNameWithoutExtension() != juce::String(JucePlugin_Name))
        return false;
    auto settingsFile = [](const juce::String& name)
    {
        juce::PropertiesFile::Options o;
        o.applicationName     = name;
        o.filenameSuffix      = ".settings";
        o.osxLibrarySubFolder = "Application Support";
       #if JUCE_LINUX || JUCE_BSD
        o.folderName = "~/.config";
       #endif
        return o.getDefaultFile();
    };
    // Newest earlier name first: "J" (short-lived), then the original name.
    const auto newFile = settingsFile(JucePlugin_Name);
    if (newFile.exists())
        return false;
    for (const char* oldName : { "J", "Boss Waza Pedalboard" })
    {
        const auto oldFile = settingsFile(oldName);
        if (oldFile != newFile && oldFile.existsAsFile())
            return oldFile.copyFileTo(newFile);
    }
    return false;
}();
} // namespace

BossBD2SimAudioProcessor::BossBD2SimAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()),
      presetManager(apvts),
      loopMemories(apvts, modularBoard.getLooper(), getCallbackLock(), BossBD2Sim::Presets::LoopMemories::defaultFolder()),
      ex4Memories(apvts, BossBD2Sim::Presets::Ex4Memories::defaultFolder())
{
    inputMuted.store(wrapperType == wrapperType_Standalone); // no feedback on first launch
    gainParam             = apvts.getRawParameterValue("gain");
    toneParam             = apvts.getRawParameterValue("tone");
    levelParam            = apvts.getRawParameterValue("level");
    inputTrimParam        = apvts.getRawParameterValue("inputTrim");
    outputGainParam       = apvts.getRawParameterValue("outputGain");
    bypassParam           = apvts.getRawParameterValue("bypass");
    wazaModeParam         = apvts.getRawParameterValue("wazaMode");
    oversamplingModeParam = apvts.getRawParameterValue("oversamplingMode");

    tu3wBypassParam      = apvts.getRawParameterValue("tu3wBypass");
    tu3wDisplayModeParam = apvts.getRawParameterValue("tu3wDisplayMode");
    tu3wTuningModeParam  = apvts.getRawParameterValue("tu3wTuningMode");
    tu3wRefPitchParam    = apvts.getRawParameterValue("tu3wRefPitch");

    xs1BalanceParam    = apvts.getRawParameterValue("xs1_balance");
    xs1ShiftParam      = apvts.getRawParameterValue("xs1_shift");
    xs1DirectionParam  = apvts.getRawParameterValue("xs1_direction");
    xs1SwitchModeParam = apvts.getRawParameterValue("xs1_switch_mode");
    xs1BypassParam     = apvts.getRawParameterValue("xs1_bypass");

    cp1xLevelParam  = apvts.getRawParameterValue("cp1xLevel");
    cp1xAttackParam = apvts.getRawParameterValue("cp1xAttack");
    cp1xRatioParam  = apvts.getRawParameterValue("cp1xRatio");
    cp1xCompParam   = apvts.getRawParameterValue("cp1xComp");
    cp1xBypassParam = apvts.getRawParameterValue("cp1xBypass");

    bp1wLevelParam  = apvts.getRawParameterValue("bp1wLevel");
    bp1wGainParam   = apvts.getRawParameterValue("bp1wGain");
    bp1wModeParam   = apvts.getRawParameterValue("bp1wMode");
    bp1wBypassParam = apvts.getRawParameterValue("bp1wBypass");

    px1ModelParam    = apvts.getRawParameterValue("px1_model");
    px1P1Param       = apvts.getRawParameterValue("px1_p1");
    px1P2Param       = apvts.getRawParameterValue("px1_p2");
    px1P3Param       = apvts.getRawParameterValue("px1_p3");
    px1PositionParam = apvts.getRawParameterValue("px1_position");
    px1BypassParam   = apvts.getRawParameterValue("px1_bypass");

    pedalRoutingParam = apvts.getRawParameterValue("pedalRouting");
    for (std::size_t e = 0; e < extraParams.size(); ++e)
    {
        const auto& spec      = BossBD2Sim::kExtraPedals[e];
        extraParams[e].bypass = apvts.getRawParameterValue(spec.bypassId);
        for (std::size_t i = 0; i < static_cast<std::size_t>(spec.numParams); ++i)
            extraParams[e].values[i] = apvts.getRawParameterValue(spec.params[i].id);
    }
    ce2wRateParam     = apvts.getRawParameterValue("ce2wRate");
    ce2wDepthParam    = apvts.getRawParameterValue("ce2wDepth");
    ce2wModeParam     = apvts.getRawParameterValue("ce2wMode");
    ce2wBypassParam   = apvts.getRawParameterValue("ce2wBypass");

    dm2wRepeatRateParam = apvts.getRawParameterValue("dm2wRepeatRate");
    dm2wEchoParam       = apvts.getRawParameterValue("dm2wEcho");
    dm2wIntensityParam  = apvts.getRawParameterValue("dm2wIntensity");
    dm2wModeParam       = apvts.getRawParameterValue("dm2wMode");
    dm2wBypassParam     = apvts.getRawParameterValue("dm2wBypass");

    mo2BalanceParam = apvts.getRawParameterValue("mo2_balance");
    mo2ToneParam    = apvts.getRawParameterValue("mo2_tone");
    mo2DetuneParam  = apvts.getRawParameterValue("mo2_detune");
    mo2ModeParam    = apvts.getRawParameterValue("mo2_mode");
    mo2BypassParam  = apvts.getRawParameterValue("mo2_bypass");
    dc2wModeParam   = apvts.getRawParameterValue("dc2w_mode");
    dc2wButtonParam = apvts.getRawParameterValue("dc2w_button");
    dc2wBypassParam = apvts.getRawParameterValue("dc2w_bypass");

    rt2LevelParam  = apvts.getRawParameterValue("rt2_level");
    rt2DriveParam  = apvts.getRawParameterValue("rt2_drive");
    rt2SlowParam   = apvts.getRawParameterValue("rt2_slow");
    rt2FastParam   = apvts.getRawParameterValue("rt2_fast");
    rt2ModeParam   = apvts.getRawParameterValue("rt2_mode");
    rt2SpeedParam  = apvts.getRawParameterValue("rt2_speed");
    rt2BypassParam = apvts.getRawParameterValue("rt2_bypass");

    rv6ELevelParam = apvts.getRawParameterValue("rv6_e_level");
    rv6ToneParam   = apvts.getRawParameterValue("rv6_tone");
    rv6TimeParam   = apvts.getRawParameterValue("rv6_time");
    rv6ModeParam   = apvts.getRawParameterValue("rv6_mode");
    rv6BypassParam = apvts.getRawParameterValue("rv6_bypass");

    ac2LevelParam  = apvts.getRawParameterValue("ac2_level");
    ac2TopParam    = apvts.getRawParameterValue("ac2_top");
    ac2BodyParam   = apvts.getRawParameterValue("ac2_body");
    ac2ModeParam   = apvts.getRawParameterValue("ac2_mode");
    ac2BypassParam = apvts.getRawParameterValue("ac2_bypass");

    bc1xLevelParam     = apvts.getRawParameterValue("bc1x_level");
    bc1xReleaseParam   = apvts.getRawParameterValue("bc1x_release");
    bc1xRatioParam     = apvts.getRawParameterValue("bc1x_ratio");
    bc1xThresholdParam = apvts.getRawParameterValue("bc1x_threshold");
    bc1xBypassParam    = apvts.getRawParameterValue("bc1x_bypass");

    bb1xLevelParam  = apvts.getRawParameterValue("bb1x_level");
    bb1xBlendParam  = apvts.getRawParameterValue("bb1x_blend");
    bb1xLowParam    = apvts.getRawParameterValue("bb1x_low");
    bb1xHighParam   = apvts.getRawParameterValue("bb1x_high");
    bb1xDriveParam  = apvts.getRawParameterValue("bb1x_drive");
    bb1xBypassParam = apvts.getRawParameterValue("bb1x_bypass");

    oc2DirectLevelParam = apvts.getRawParameterValue("oc2_direct_level");
    oc2Oct1LevelParam   = apvts.getRawParameterValue("oc2_oct1_level");
    oc2Oct2LevelParam   = apvts.getRawParameterValue("oc2_oct2_level");
    oc2BypassParam      = apvts.getRawParameterValue("oc2_bypass");

    static constexpr std::array<const char*, 7> kGeb7Ids {{
        "geb7_b50", "geb7_b120", "geb7_b400", "geb7_b500", "geb7_b800", "geb7_b4500", "geb7_b10000"
    }};
    for (std::size_t b = 0; b < 7; ++b)
        geb7BandParams[b] = apvts.getRawParameterValue(kGeb7Ids[b]);
    geb7LevelParam  = apvts.getRawParameterValue("geb7_level");
    geb7BypassParam = apvts.getRawParameterValue("geb7_bypass");

    ceb3ELevelParam    = apvts.getRawParameterValue("ceb3_e_level");
    ceb3LowFilterParam = apvts.getRawParameterValue("ceb3_low_filter");
    ceb3RateParam      = apvts.getRawParameterValue("ceb3_rate");
    ceb3DepthParam     = apvts.getRawParameterValue("ceb3_depth");
    ceb3BypassParam    = apvts.getRawParameterValue("ceb3_bypass");

    ns1xThresholdParam = apvts.getRawParameterValue("ns1x_threshold");
    ns1xDecayParam     = apvts.getRawParameterValue("ns1x_decay");
    ns1xDampParam      = apvts.getRawParameterValue("ns1x_damp");
    ns1xModeParam      = apvts.getRawParameterValue("ns1x_mode");
    ns1xKeySourceParam = apvts.getRawParameterValue("ns1x_key_source");
    ns1xBypassParam    = apvts.getRawParameterValue("ns1x_bypass");

    static constexpr std::array<const char*, 7> kGe7Ids {{
        "ge7_b100", "ge7_b200", "ge7_b400", "ge7_b800", "ge7_b1600", "ge7_b3200", "ge7_b6400"
    }};
    for (std::size_t b = 0; b < 7; ++b)
        ge7BandParams[b] = apvts.getRawParameterValue(kGe7Ids[b]);
    ge7LevelParam  = apvts.getRawParameterValue("ge7_level");
    ge7BypassParam = apvts.getRawParameterValue("ge7_bypass");

    ir2TypeParam     = apvts.getRawParameterValue("ir2_type");
    ir2GainParam     = apvts.getRawParameterValue("ir2_gain");
    ir2LevelParam    = apvts.getRawParameterValue("ir2_level");
    ir2BassParam     = apvts.getRawParameterValue("ir2_bass");
    ir2MiddleParam   = apvts.getRawParameterValue("ir2_middle");
    ir2TrebleParam   = apvts.getRawParameterValue("ir2_treble");
    ir2AmbienceParam = apvts.getRawParameterValue("ir2_ambience");
    ir2ChannelParam  = apvts.getRawParameterValue("ir2_channel");
    ir2BypassParam   = apvts.getRawParameterValue("ir2_bypass");

    od1LevelParam    = apvts.getRawParameterValue("od1_level");
    od1DriveParam    = apvts.getRawParameterValue("od1_drive");
    od1BypassParam   = apvts.getRawParameterValue("od1_bypass");

    sd1LevelParam    = apvts.getRawParameterValue("sd1_level");
    sd1ToneParam     = apvts.getRawParameterValue("sd1_tone");
    sd1DriveParam    = apvts.getRawParameterValue("sd1_drive");
    sd1BypassParam   = apvts.getRawParameterValue("sd1_bypass");

    sd1wLevelParam   = apvts.getRawParameterValue("sd1w_level");
    sd1wToneParam    = apvts.getRawParameterValue("sd1w_tone");
    sd1wDriveParam   = apvts.getRawParameterValue("sd1w_drive");
    sd1wModeParam    = apvts.getRawParameterValue("sd1w_mode");
    sd1wBypassParam  = apvts.getRawParameterValue("sd1w_bypass");

    ir200AmpTypeParam  = apvts.getRawParameterValue("ir200_amp_type");
    ir200GainParam     = apvts.getRawParameterValue("ir200_gain");
    ir200LevelParam    = apvts.getRawParameterValue("ir200_level");
    ir200BassParam     = apvts.getRawParameterValue("ir200_bass");
    ir200MiddleParam   = apvts.getRawParameterValue("ir200_middle");
    ir200TrebleParam   = apvts.getRawParameterValue("ir200_treble");
    ir200AmbienceParam = apvts.getRawParameterValue("ir200_ambience");
    ir200AmbTypeParam  = apvts.getRawParameterValue("ir200_amb_type");
    ir200CabAParam     = apvts.getRawParameterValue("ir200_cab_a");
    ir200CabBParam     = apvts.getRawParameterValue("ir200_cab_b");
    ir200IrMixParam    = apvts.getRawParameterValue("ir200_ir_mix");
    ir200OutModeParam  = apvts.getRawParameterValue("ir200_out_mode");
    ir200BypassParam   = apvts.getRawParameterValue("ir200_bypass");

    ampEnabledParam        = apvts.getRawParameterValue("amp_enabled");
    ampModelParam          = apvts.getRawParameterValue("amp_model");
    ampVoicingParam        = apvts.getRawParameterValue("amp_voicing");
    ampVariationParam      = apvts.getRawParameterValue("amp_variation");
    ampBloomParam          = apvts.getRawParameterValue("amp_bloom");
    ampBrightParam         = apvts.getRawParameterValue("amp_bright");
    ampGainParam           = apvts.getRawParameterValue("amp_gain");
    ampVolumeParam         = apvts.getRawParameterValue("amp_volume");
    ampBassParam           = apvts.getRawParameterValue("amp_bass");
    ampMidParam            = apvts.getRawParameterValue("amp_mid");
    ampTrebleParam         = apvts.getRawParameterValue("amp_treble");
    ampContourParam        = apvts.getRawParameterValue("amp_contour");
    ampResonanceParam      = apvts.getRawParameterValue("amp_resonance");
    ampPresenceParam       = apvts.getRawParameterValue("amp_presence");
    ampMasterParam         = apvts.getRawParameterValue("amp_master");
    ampPowerControlParam   = apvts.getRawParameterValue("amp_power_control");
    ampCabResonanceParam   = apvts.getRawParameterValue("amp_cab_resonance");
    ampFxBoosterOnParam    = apvts.getRawParameterValue("amp_fx_booster_on");
    ampFxBoosterValParam   = apvts.getRawParameterValue("amp_fx_booster_val");
    ampFxModOnParam        = apvts.getRawParameterValue("amp_fx_mod_on");
    ampFxModValParam       = apvts.getRawParameterValue("amp_fx_mod_val");
    ampFxFxOnParam         = apvts.getRawParameterValue("amp_fx_fx_on");
    ampFxFxValParam        = apvts.getRawParameterValue("amp_fx_fx_val");
    ampFxDelayOnParam      = apvts.getRawParameterValue("amp_fx_delay_on");
    ampFxDelayValParam     = apvts.getRawParameterValue("amp_fx_delay_val");
    ampFxTapMsParam        = apvts.getRawParameterValue("amp_fx_tap_ms");
    ampFxReverbOnParam     = apvts.getRawParameterValue("amp_fx_reverb_on");
    ampFxReverbValParam    = apvts.getRawParameterValue("amp_fx_reverb_val");
    ampSoloOnParam         = apvts.getRawParameterValue("amp_solo_on");
    ampSoloLevelParam      = apvts.getRawParameterValue("amp_solo_level");
    ampSoloDelayParam      = apvts.getRawParameterValue("amp_solo_delay");
    ampSoloTapMsParam      = apvts.getRawParameterValue("amp_solo_tap_ms");
    ampLineOutOnParam      = apvts.getRawParameterValue("amp_line_out_on");
    ampLineOutAirFeelParam = apvts.getRawParameterValue("amp_line_out_air_feel");
    ampGlobalEqOnParam     = apvts.getRawParameterValue("amp_global_eq_on");
    ampAirFeelParam        = apvts.getRawParameterValue("amp_air_feel");
    ampAcResonanceParam    = apvts.getRawParameterValue("amp_ac_resonance");
    ampAntiFeedbackParam   = apvts.getRawParameterValue("amp_anti_feedback");
    ampBassTypeParam       = apvts.getRawParameterValue("amp_bass_type");
    ampBassShapeParam      = apvts.getRawParameterValue("amp_bass_shape");
    ampBassBlendParam      = apvts.getRawParameterValue("amp_bass_blend");
    ampBassHiMidParam      = apvts.getRawParameterValue("amp_bass_hi_mid");
    cabEnabledParam        = apvts.getRawParameterValue("cab_enabled");
    cabModelParam          = apvts.getRawParameterValue("cab_model");
    cabLowCutParam         = apvts.getRawParameterValue("cab_low_cut");
    cabHighCutParam        = apvts.getRawParameterValue("cab_high_cut");
    fxLoopModeParam        = apvts.getRawParameterValue("fx_loop_mode");
    namEnabledParam        = apvts.getRawParameterValue("nam_enabled");
    namInputDbParam        = apvts.getRawParameterValue("nam_input_db");
    namOutputDbParam       = apvts.getRawParameterValue("nam_output_db");
    namGateEnabledParam    = apvts.getRawParameterValue("nam_gate_enabled");
    namGateThresholdParam  = apvts.getRawParameterValue("nam_gate_threshold");
    namEqEnabledParam      = apvts.getRawParameterValue("nam_eq_enabled");
    namBassParam           = apvts.getRawParameterValue("nam_bass");
    namMidParam            = apvts.getRawParameterValue("nam_mid");
    namTrebleParam         = apvts.getRawParameterValue("nam_treble");
    globalStereoModeParam  = apvts.getRawParameterValue("global_stereo_mode");
    tempoSyncEnabledParam  = apvts.getRawParameterValue("tempo_sync_enabled");
    tempoSyncSubdivParam   = apvts.getRawParameterValue("tempo_sync_subdiv");

    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        slotIdParams[static_cast<std::size_t>(s)] =
            apvts.getRawParameterValue(BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(s)]);
    }

    tu3wPedal = modularBoard.getTU3w();
    xs1Pedal  = modularBoard.getXS1();
    cp1xPedal = modularBoard.getCP1X();
    mo2Pedal  = modularBoard.getMO2();
    bp1wPedal = modularBoard.getBP1w();
    bd2Pedal  = modularBoard.getBD2();
    px1Pedal  = modularBoard.getPX1();
    ce2wPedal = modularBoard.getCE2w();
    dc2wPedal = modularBoard.getDC2w();
    rt2Pedal  = modularBoard.getRT2();
    dm2wPedal = modularBoard.getDM2w();
    rv6Pedal  = modularBoard.getRV6();
    ac2Pedal  = modularBoard.getAC2();
    bc1xPedal = modularBoard.getBC1X();
    bb1xPedal = modularBoard.getBB1X();
    oc2Pedal  = modularBoard.getOC2();
    geb7Pedal = modularBoard.getGEB7();
    ceb3Pedal = modularBoard.getCEB3();
    ns1xPedal = modularBoard.getNS1X();
    ge7Pedal  = modularBoard.getGE7();
    ir2Pedal  = modularBoard.getIR2();
    od1Pedal  = modularBoard.getOD1();
    sd1Pedal   = modularBoard.getSD1();
    sd1wPedal  = modularBoard.getSD1w();
    ir200Pedal = modularBoard.getIR200();

    presetManager.onUserIrPathChanged = [this](const juce::File& f)
    {
        modularBoard.getAmpStage().getCab().loadUserIR(f);
    };
    presetManager.onPresetLoaded = [this]()
    {
        requestDspReset();
    };

    presetManager.loadFactoryPreset(0, false); // Pure pedalboard boot (no separate amp stage)

    // Always open on TU-3W Chromatic Tuner in Solo view on startup
    if (auto* routeParam = apvts.getParameter("pedalRouting"))
        routeParam->setValueNotifyingHost(routeParam->convertTo0to1(static_cast<float>(static_cast<int>(BossBD2Sim::PedalRoute::TU3w))));

    {
        const auto appDataDir = BossBD2Sim::ResourcePaths::getAppDataDir();
        const auto lastNamState = appDataDir.getChildFile("last_nam.txt");
        if (lastNamState.existsAsFile())
        {
            const juce::File lastFile(lastNamState.loadFileAsString().trim());
            if (lastFile.existsAsFile())
                modularBoard.getAmpStage().getNam().loadModel(lastFile);
        }
    }

    modularBoard.setAmpCabSettings(readAmpCabSettings());
    modularBoard.setInitialSlots(presetManager.getCurrentSlots());
}

BossBD2Sim::DSP::AmpCabSettings BossBD2SimAudioProcessor::readAmpCabSettings() const noexcept
{
    auto ld = [](const std::atomic<float>* p, float fallback) noexcept
    {
        return p != nullptr ? p->load(std::memory_order_relaxed) : fallback;
    };

    BossBD2Sim::DSP::AmpCabSettings s;
    s.ampEnabled      = ld(ampEnabledParam, 0.0f) >= 0.5f;
    s.ampModel        = juce::jlimit(0, 4, juce::roundToInt(ld(ampModelParam, 0.0f)));
    s.voicing         = juce::jlimit(0, 5, juce::roundToInt(ld(ampVoicingParam, 0.0f)));
    s.variation       = ld(ampVariationParam, 0.0f) >= 0.5f;
    s.bloom           = ld(ampBloomParam, 0.0f) >= 0.5f;
    s.bright          = ld(ampBrightParam, 0.0f) >= 0.5f;
    s.gain            = ld(ampGainParam, 0.45f);
    s.volume          = ld(ampVolumeParam, 0.70f);
    s.bass            = ld(ampBassParam, 0.50f);
    s.mid             = ld(ampMidParam, 0.50f);
    s.treble          = ld(ampTrebleParam, 0.55f);
    s.contour         = juce::jlimit(0, 3, juce::roundToInt(ld(ampContourParam, 0.0f)));
    s.resonance       = ld(ampResonanceParam, 0.50f);
    s.presence        = ld(ampPresenceParam, 0.50f);
    s.master          = ld(ampMasterParam, 0.70f);
    s.powerControl    = juce::jlimit(0, 3, juce::roundToInt(ld(ampPowerControlParam, 3.0f)));
    s.cabResonance    = juce::jlimit(0, 2, juce::roundToInt(ld(ampCabResonanceParam, 0.0f)));
    s.fxBoosterOn     = ld(ampFxBoosterOnParam, 0.0f) >= 0.5f;
    s.fxBoosterVal    = ld(ampFxBoosterValParam, 0.45f);
    s.fxModOn         = ld(ampFxModOnParam, 0.0f) >= 0.5f;
    s.fxModVal        = ld(ampFxModValParam, 0.45f);
    s.fxFxOn          = ld(ampFxFxOnParam, 0.0f) >= 0.5f;
    s.fxFxVal         = ld(ampFxFxValParam, 0.45f);
    s.fxDelayOn       = ld(ampFxDelayOnParam, 0.0f) >= 0.5f;
    s.fxDelayVal      = ld(ampFxDelayValParam, 0.35f);
    s.fxTapMs         = ld(ampFxTapMsParam, 420.0f);
    s.fxReverbOn      = ld(ampFxReverbOnParam, 0.0f) >= 0.5f;
    s.fxReverbVal     = ld(ampFxReverbValParam, 0.35f);
    s.soloOn          = ld(ampSoloOnParam, 0.0f) >= 0.5f;
    s.soloLevel       = ld(ampSoloLevelParam, 0.50f);
    s.soloDelay       = ld(ampSoloDelayParam, 0.30f);
    s.soloTapMs       = ld(ampSoloTapMsParam, 360.0f);
    s.lineOutOn       = ld(ampLineOutOnParam, 0.0f) >= 0.5f;
    s.lineOutAirFeel  = juce::jlimit(0, 3, juce::roundToInt(ld(ampLineOutAirFeelParam, 1.0f)));
    s.globalEqOn      = ld(ampGlobalEqOnParam, 0.0f) >= 0.5f;
    s.airFeel         = juce::jlimit(0, 4, juce::roundToInt(ld(ampAirFeelParam, 1.0f)));
    s.acResonance     = ld(ampAcResonanceParam, 0.50f);
    s.antiFeedback    = ld(ampAntiFeedbackParam, 0.00f);
    s.bassType        = juce::jlimit(0, 2, juce::roundToInt(ld(ampBassTypeParam, 1.0f)));
    s.bassShape       = juce::jlimit(0, 3, juce::roundToInt(ld(ampBassShapeParam, 0.0f)));
    s.bassBlend       = ld(ampBassBlendParam, 0.25f);
    s.bassHiMid       = ld(ampBassHiMidParam, 0.50f);
    s.cabEnabled      = ld(cabEnabledParam, 0.0f) >= 0.5f;
    s.cabModel        = juce::jlimit(0, 6, juce::roundToInt(ld(cabModelParam, 0.0f)));
    s.lowCutHz        = ld(cabLowCutParam, 80.0f);
    s.highCutHz       = ld(cabHighCutParam, 11000.0f);
    s.fxLoopMode      = juce::jlimit(0, 1, juce::roundToInt(ld(fxLoopModeParam, 0.0f)));
    s.namEnabled      = ld(namEnabledParam, 0.0f) >= 0.5f;
    s.namInputDb      = ld(namInputDbParam, 0.0f);
    s.namOutputDb     = ld(namOutputDbParam, 0.0f);
    s.namGateEnabled  = ld(namGateEnabledParam, 0.0f) >= 0.5f;
    s.namGateThreshDb = ld(namGateThresholdParam, -80.0f);
    s.namEqEnabled    = ld(namEqEnabledParam, 0.0f) >= 0.5f;
    s.namBass         = ld(namBassParam, 5.0f);
    s.namMid          = ld(namMidParam, 5.0f);
    s.namTreble       = ld(namTrebleParam, 5.0f);
    return s;
}

bool BossBD2SimAudioProcessor::loadUserCabIR(const juce::File& file)
{
    if (!modularBoard.getAmpStage().getCab().loadUserIR(file))
        return false;

    presetManager.setUserIrPath(file.getFullPathName(), false);
    return true;
}

bool BossBD2SimAudioProcessor::loadNamModel(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    const auto appDataDir = BossBD2Sim::ResourcePaths::getAppDataDir();
    const auto userNamDir = BossBD2Sim::ResourcePaths::getUserNamDir();
    userNamDir.createDirectory();

    juce::File fileToLoad = file;
    const auto factoryNamDir = BossBD2Sim::ResourcePaths::getFactoryNamDir();
    const bool inUserDir     = file.isAChildOf(userNamDir);
    const bool inFactoryDir  = factoryNamDir.isDirectory() && file.isAChildOf(factoryNamDir);
    if (!inUserDir && !inFactoryDir)
    {
        const auto copied = userNamDir.getChildFile(file.getFileName());
        if (file.copyFileTo(copied))
            fileToLoad = copied;
    }

    if (!modularBoard.getAmpStage().getNam().loadModel(fileToLoad))
        return false;

    appDataDir.getChildFile("last_nam.txt").replaceWithText(fileToLoad.getFullPathName());
    return true;
}

void BossBD2SimAudioProcessor::clearNamModel()
{
    modularBoard.getAmpStage().getNam().clearModel();
    const auto lastNamState = BossBD2Sim::ResourcePaths::getAppDataDir().getChildFile("last_nam.txt");
    lastNamState.deleteFile();
}

juce::AudioProcessorValueTreeState::ParameterLayout BossBD2SimAudioProcessor::createParameterLayout()
{
    return BossBD2Sim::Presets::createParameterLayout();
}

const juce::String BossBD2SimAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BossBD2SimAudioProcessor::acceptsMidi() const
{
    return false;
}

bool BossBD2SimAudioProcessor::producesMidi() const
{
    return false;
}

bool BossBD2SimAudioProcessor::isMidiEffect() const
{
    return false;
}

double BossBD2SimAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int BossBD2SimAudioProcessor::getNumPrograms()
{
    // Songs stay out of the host list: hosts store the program as a fraction of this count, so growing it
    // would make old sessions recall a different preset.
    return BossBD2Sim::Presets::PresetManager::kNumCoreFactoryPresets;
}

int BossBD2SimAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentHostProgramIndex();
}

void BossBD2SimAudioProcessor::setCurrentProgram(int index)
{
    if (index >= 0 && index < getNumPrograms())
        presetManager.loadFactoryPreset(index, true);
}

const juce::String BossBD2SimAudioProcessor::getProgramName(int index)
{
    const auto& presets = presetManager.getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<std::size_t>(index)].name;

    return {};
}

void BossBD2SimAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void BossBD2SimAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int numChannels = std::max(getTotalNumInputChannels(), getTotalNumOutputChannels());
    preparedBlockSize = std::max(1, samplesPerBlock);
    modularBoard.prepare(sampleRate, preparedBlockSize, std::max(1, numChannels));

    if (bd2Pedal != nullptr && oversamplingModeParam != nullptr)
    {
        const int osIdx = juce::jlimit(0, 2, juce::roundToInt(oversamplingModeParam->load(std::memory_order_relaxed)));
        bd2Pedal->setOversamplingMode(static_cast<BossBD2Sim::DSP::BossBD2::OversamplingMode>(osIdx));
    }

    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> slots {};
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const auto idx = static_cast<std::size_t>(s);
        const auto* p  = slotIdParams[idx];
        const int val  = (p != nullptr)
                             ? juce::jlimit(0, static_cast<int>(BossBD2Sim::PedalID::Count) - 1,
                                            juce::roundToInt(p->load(std::memory_order_relaxed)))
                             : 0;
        slots[idx] = static_cast<BossBD2Sim::PedalID>(val);
    }

    modularBoard.setAmpCabSettings(readAmpCabSettings());
    modularBoard.setInitialSlots(slots);
    lastReportedLatency = modularBoard.getLatencySamples(slots);
    pendingLatency.store(lastReportedLatency, std::memory_order_release);
    setLatencySamples(lastReportedLatency);

    outputLimiter.prepare(sampleRate);
    outputGainSmooth.reset(sampleRate, 0.010);
    const float initOutDb = (outputGainParam != nullptr) ? outputGainParam->load(std::memory_order_relaxed) : 0.0f;
    outputGainSmooth.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initOutDb));
}

void BossBD2SimAudioProcessor::releaseResources()
{
    modularBoard.reset();
}

bool BossBD2SimAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn == juce::AudioChannelSet::mono() && mainOut == juce::AudioChannelSet::stereo())
        return true;

    if (mainIn != mainOut)
        return false;

    return mainIn == juce::AudioChannelSet::mono()
        || mainIn == juce::AudioChannelSet::stereo();
}

void BossBD2SimAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    if (isInputMuted())
        buffer.clear(); // input silenced at the ENTRADA jack; effects tails still ring out

    // Hosts may deliver blocks larger than the size announced in prepareToPlay() (FL Studio, offline
    // renders, some standalone drivers). Every DSP stage sizes its scratch buffers from that announced
    // size, so split oversized blocks into chunks that are guaranteed to fit.
    const int totalSamples = buffer.getNumSamples();
    const int chunkSize    = std::max(1, preparedBlockSize);
    if (totalSamples <= chunkSize)
    {
        processChunk(buffer);
        return;
    }

    float inPeak = 0.0f, outPeak = 0.0f;
    for (int offset = 0; offset < totalSamples; offset += chunkSize)
    {
        const int n = std::min(chunkSize, totalSamples - offset);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), offset, n);
        processChunk(sub);
        inPeak  = std::max(inPeak, inputLevelLinear.load(std::memory_order_relaxed));
        outPeak = std::max(outPeak, outputLevelLinear.load(std::memory_order_relaxed));
    }
    inputLevelLinear.store(inPeak, std::memory_order_relaxed);
    outputLevelLinear.store(outPeak, std::memory_order_relaxed);
}

void BossBD2SimAudioProcessor::processChunk(juce::AudioBuffer<float>& buffer)
{

    if (pendingDspReset.exchange(false, std::memory_order_acq_rel))
        modularBoard.reset();

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    if (totalNumInputChannels == 1 && totalNumOutputChannels == 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, buffer.getNumSamples());

    float inPeak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        inPeak = std::max(inPeak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    inputLevelLinear.store(inPeak, std::memory_order_relaxed);
    inputPeakTap.pushBlock(buffer);

    if (tu3wPedal != nullptr)
    {
        tu3wPedal->setBypassed(tu3wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
        const int dispIdx = juce::jlimit(0, 1, juce::roundToInt(tu3wDisplayModeParam->load(std::memory_order_relaxed)));
        tu3wPedal->setDisplayMode(static_cast<BossBD2Sim::DSP::BossTU3w::DisplayMode>(dispIdx));
        if (tu3wTuningModeParam != nullptr)
        {
            const int modeIdx = juce::jlimit(0, 13, juce::roundToInt(tu3wTuningModeParam->load(std::memory_order_relaxed)));
            tu3wPedal->setTuningMode(static_cast<BossBD2Sim::DSP::BossTU3w::TuningMode>(modeIdx));
        }
        if (tu3wRefPitchParam != nullptr)
        {
            tu3wPedal->setReferencePitchHz(juce::roundToInt(tu3wRefPitchParam->load(std::memory_order_relaxed)));
        }
    }

    if (xs1Pedal != nullptr)
    {
        xs1Pedal->setBalance(xs1BalanceParam->load(std::memory_order_relaxed));
        xs1Pedal->setShiftIndex(juce::roundToInt(xs1ShiftParam->load(std::memory_order_relaxed)));
        xs1Pedal->setDirection(juce::roundToInt(xs1DirectionParam->load(std::memory_order_relaxed)));
        xs1Pedal->setBypassed(xs1BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (cp1xPedal != nullptr)
    {
        cp1xPedal->setLevel(cp1xLevelParam->load(std::memory_order_relaxed));
        cp1xPedal->setAttack(cp1xAttackParam->load(std::memory_order_relaxed));
        cp1xPedal->setRatio(cp1xRatioParam->load(std::memory_order_relaxed));
        cp1xPedal->setComp(cp1xCompParam->load(std::memory_order_relaxed));
        cp1xPedal->setBypassed(cp1xBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (bp1wPedal != nullptr)
    {
        const int bpModeIdx = juce::jlimit(0, 2, juce::roundToInt(bp1wModeParam->load(std::memory_order_relaxed)));
        bp1wPedal->setMode(static_cast<BossBD2Sim::DSP::BossBP1w::Mode>(bpModeIdx));
        bp1wPedal->setLevel(bp1wLevelParam->load(std::memory_order_relaxed));
        bp1wPedal->setGain(bp1wGainParam->load(std::memory_order_relaxed));
        bp1wPedal->setBypassed(bp1wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (bd2Pedal != nullptr)
    {
        bd2Pedal->setGain(gainParam->load(std::memory_order_relaxed));
        bd2Pedal->setTone(toneParam->load(std::memory_order_relaxed));
        bd2Pedal->setLevel(levelParam->load(std::memory_order_relaxed));
        bd2Pedal->setInputTrimDb(inputTrimParam->load(std::memory_order_relaxed));
        bd2Pedal->setBypassed(bypassParam->load(std::memory_order_relaxed) >= 0.5f);

        const int wazaIdx = juce::jlimit(0, 1, juce::roundToInt(wazaModeParam->load(std::memory_order_relaxed)));
        bd2Pedal->setWazaMode(static_cast<BossBD2Sim::DSP::BossBD2::WazaMode>(wazaIdx));

        const int osIdx = juce::jlimit(0, 2, juce::roundToInt(oversamplingModeParam->load(std::memory_order_relaxed)));
        bd2Pedal->setOversamplingMode(static_cast<BossBD2Sim::DSP::BossBD2::OversamplingMode>(osIdx));
    }

    double hostBpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (const auto pos = ph->getPosition())
        {
            if (const auto bpm = pos->getBpm())
            {
                if (*bpm >= 30.0 && *bpm <= 300.0)
                    hostBpm = *bpm;
            }
        }
    }
    lastHostBpm.store(hostBpm, std::memory_order_relaxed);

    const bool tempoSyncOn = (tempoSyncEnabledParam != nullptr)
                          && (tempoSyncEnabledParam->load(std::memory_order_relaxed) >= 0.5f);
    const int syncSubdiv   = (tempoSyncSubdivParam != nullptr)
                               ? juce::jlimit(0, 4, juce::roundToInt(tempoSyncSubdivParam->load(std::memory_order_relaxed)))
                               : 0;
    static constexpr double kSubdivMult[5] = { 1.0, 0.5, 0.75, 0.25, 2.0 / 3.0 };
    const double beatMs = (60000.0 / hostBpm) * kSubdivMult[syncSubdiv];
    const float syncModRateNorm = juce::jlimit(0.0f, 1.0f,
        (static_cast<float>((hostBpm / 60.0) / (kSubdivMult[syncSubdiv] * 4.0)) - 0.15f) / 5.0f);

    if (ce2wPedal != nullptr)
    {
        ce2wPedal->setRate(tempoSyncOn ? syncModRateNorm : ce2wRateParam->load(std::memory_order_relaxed));
        ce2wPedal->setDepth(ce2wDepthParam->load(std::memory_order_relaxed));
        const int ceModeIdx = juce::jlimit(0, 2, juce::roundToInt(ce2wModeParam->load(std::memory_order_relaxed)));
        ce2wPedal->setMode(static_cast<BossBD2Sim::DSP::BossCE2w::Mode>(ceModeIdx));
        ce2wPedal->setBypassed(ce2wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (dm2wPedal != nullptr)
    {
        const int dmModeIdx = juce::jlimit(0, 1, juce::roundToInt(dm2wModeParam->load(std::memory_order_relaxed)));
        dm2wPedal->setMode(static_cast<BossBD2Sim::DSP::BossDM2w::Mode>(dmModeIdx));
        if (tempoSyncOn)
        {
            const float maxMs  = (dmModeIdx == 1) ? 800.0f : 300.0f;
            const float target = juce::jlimit(20.0f, maxMs, static_cast<float>(beatMs));
            dm2wPedal->setRepeatRate((target - 20.0f) / (maxMs - 20.0f));
        }
        else
        {
            dm2wPedal->setRepeatRate(dm2wRepeatRateParam->load(std::memory_order_relaxed));
        }
        dm2wPedal->setEcho(dm2wEchoParam->load(std::memory_order_relaxed));
        dm2wPedal->setIntensity(dm2wIntensityParam->load(std::memory_order_relaxed));
        dm2wPedal->setBypassed(dm2wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (px1Pedal != nullptr)
    {
        const int modelIdx = juce::jlimit(0, 8, juce::roundToInt(px1ModelParam->load(std::memory_order_relaxed)));
        px1Pedal->setModel(static_cast<BossBD2Sim::DSP::BossPX1::Model>(modelIdx));
        px1Pedal->setParam1(px1P1Param->load(std::memory_order_relaxed));
        px1Pedal->setParam2(px1P2Param->load(std::memory_order_relaxed));
        px1Pedal->setParam3(px1P3Param->load(std::memory_order_relaxed));
        px1Pedal->setBypassed(px1BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (mo2Pedal != nullptr)
    {
        mo2Pedal->setBalance(mo2BalanceParam->load(std::memory_order_relaxed));
        mo2Pedal->setTone(mo2ToneParam->load(std::memory_order_relaxed));
        mo2Pedal->setDetune(mo2DetuneParam->load(std::memory_order_relaxed));
        const int moMode = juce::jlimit(0, 2, juce::roundToInt(mo2ModeParam->load(std::memory_order_relaxed)));
        mo2Pedal->setMode(static_cast<BossBD2Sim::DSP::BossMO2::Mode>(moMode));
        mo2Pedal->setBypassed(mo2BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (dc2wPedal != nullptr)
    {
        const int dcMode = juce::jlimit(0, 1, juce::roundToInt(dc2wModeParam->load(std::memory_order_relaxed)));
        dc2wPedal->setVoicing(static_cast<BossBD2Sim::DSP::BossDC2w::Voicing>(dcMode));
        dc2wPedal->setButtonIndex(juce::roundToInt(dc2wButtonParam->load(std::memory_order_relaxed)));
        dc2wPedal->setBypassed(dc2wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (rt2Pedal != nullptr)
    {
        rt2Pedal->setLevel(rt2LevelParam->load(std::memory_order_relaxed));
        rt2Pedal->setDrive(rt2DriveParam->load(std::memory_order_relaxed));
        rt2Pedal->setSlowSpeed(rt2SlowParam->load(std::memory_order_relaxed));
        rt2Pedal->setFastSpeed(rt2FastParam->load(std::memory_order_relaxed));
        const int rtMode = juce::jlimit(0, 2, juce::roundToInt(rt2ModeParam->load(std::memory_order_relaxed)));
        rt2Pedal->setMode(static_cast<BossBD2Sim::DSP::BossRT2::Mode>(rtMode));
        rt2Pedal->setFastActive(rt2SpeedParam->load(std::memory_order_relaxed) >= 0.5f);
        rt2Pedal->setBypassed(rt2BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (rv6Pedal != nullptr)
    {
        rv6Pedal->setELevel(rv6ELevelParam->load(std::memory_order_relaxed));
        rv6Pedal->setTone(rv6ToneParam->load(std::memory_order_relaxed));
        rv6Pedal->setTime(rv6TimeParam->load(std::memory_order_relaxed));
        const int rvMode = juce::jlimit(0, 4, juce::roundToInt(rv6ModeParam->load(std::memory_order_relaxed)));
        rv6Pedal->setMode(static_cast<BossBD2Sim::DSP::BossRV6::Mode>(rvMode));
        rv6Pedal->setBypassed(rv6BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (ac2Pedal != nullptr)
    {
        ac2Pedal->setLevel(ac2LevelParam->load(std::memory_order_relaxed));
        ac2Pedal->setTop(ac2TopParam->load(std::memory_order_relaxed));
        ac2Pedal->setBody(ac2BodyParam->load(std::memory_order_relaxed));
        const int acMode = juce::jlimit(0, 3, juce::roundToInt(ac2ModeParam->load(std::memory_order_relaxed)));
        ac2Pedal->setMode(static_cast<BossBD2Sim::DSP::BossAC2::Mode>(acMode));
        ac2Pedal->setBypassed(ac2BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (bc1xPedal != nullptr)
    {
        bc1xPedal->setLevel(bc1xLevelParam->load(std::memory_order_relaxed));
        bc1xPedal->setRelease(bc1xReleaseParam->load(std::memory_order_relaxed));
        bc1xPedal->setRatio(bc1xRatioParam->load(std::memory_order_relaxed));
        bc1xPedal->setThreshold(bc1xThresholdParam->load(std::memory_order_relaxed));
        bc1xPedal->setBypassed(bc1xBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (bb1xPedal != nullptr)
    {
        bb1xPedal->setLevel(bb1xLevelParam->load(std::memory_order_relaxed));
        bb1xPedal->setBlend(bb1xBlendParam->load(std::memory_order_relaxed));
        bb1xPedal->setLow(bb1xLowParam->load(std::memory_order_relaxed));
        bb1xPedal->setHigh(bb1xHighParam->load(std::memory_order_relaxed));
        bb1xPedal->setDrive(bb1xDriveParam->load(std::memory_order_relaxed));
        bb1xPedal->setBypassed(bb1xBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (oc2Pedal != nullptr)
    {
        oc2Pedal->setDirectLevel(oc2DirectLevelParam->load(std::memory_order_relaxed));
        oc2Pedal->setOct1Level(oc2Oct1LevelParam->load(std::memory_order_relaxed));
        oc2Pedal->setOct2Level(oc2Oct2LevelParam->load(std::memory_order_relaxed));
        oc2Pedal->setBypassed(oc2BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (geb7Pedal != nullptr)
    {
        for (int b = 0; b < 7; ++b)
            geb7Pedal->setBandNormalized(b, geb7BandParams[static_cast<std::size_t>(b)]->load(std::memory_order_relaxed));
        geb7Pedal->setLevelNormalized(geb7LevelParam->load(std::memory_order_relaxed));
        geb7Pedal->setBypassed(geb7BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (ceb3Pedal != nullptr)
    {
        ceb3Pedal->setEffectLevel(ceb3ELevelParam->load(std::memory_order_relaxed));
        ceb3Pedal->setLowFilter(ceb3LowFilterParam->load(std::memory_order_relaxed));
        ceb3Pedal->setRate(ceb3RateParam->load(std::memory_order_relaxed));
        ceb3Pedal->setDepth(ceb3DepthParam->load(std::memory_order_relaxed));
        ceb3Pedal->setBypassed(ceb3BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (ns1xPedal != nullptr)
    {
        ns1xPedal->setThresholdDb(ns1xThresholdParam->load(std::memory_order_relaxed));
        ns1xPedal->setDecayMs(ns1xDecayParam->load(std::memory_order_relaxed));
        ns1xPedal->setDampDb(ns1xDampParam->load(std::memory_order_relaxed));
        ns1xPedal->setMode(juce::roundToInt(ns1xModeParam->load(std::memory_order_relaxed)));
        ns1xPedal->setKeySource(juce::roundToInt(ns1xKeySourceParam->load(std::memory_order_relaxed)));
        ns1xPedal->setBypassed(ns1xBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (ge7Pedal != nullptr)
    {
        for (int b = 0; b < 7; ++b)
            ge7Pedal->setBandNormalized(b, ge7BandParams[static_cast<std::size_t>(b)]->load(std::memory_order_relaxed));
        ge7Pedal->setLevelNormalized(ge7LevelParam->load(std::memory_order_relaxed));
        ge7Pedal->setBypassed(ge7BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (ir2Pedal != nullptr)
    {
        const int typeIdx = juce::jlimit(0, BossBD2Sim::DSP::BossIR2::kNumTypes - 1,
                                         juce::roundToInt(ir2TypeParam->load(std::memory_order_relaxed)));
        ir2Pedal->setType(static_cast<BossBD2Sim::DSP::BossIR2::Type>(typeIdx));
        ir2Pedal->setGain(ir2GainParam->load(std::memory_order_relaxed));
        ir2Pedal->setLevel(ir2LevelParam->load(std::memory_order_relaxed));
        ir2Pedal->setBass(ir2BassParam->load(std::memory_order_relaxed));
        ir2Pedal->setMiddle(ir2MiddleParam->load(std::memory_order_relaxed));
        ir2Pedal->setTreble(ir2TrebleParam->load(std::memory_order_relaxed));
        ir2Pedal->setAmbience(ir2AmbienceParam->load(std::memory_order_relaxed));
        ir2Pedal->setChannelB(ir2ChannelParam->load(std::memory_order_relaxed) >= 0.5f);
        ir2Pedal->setBypassed(ir2BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (od1Pedal != nullptr)
    {
        od1Pedal->setLevel(od1LevelParam->load(std::memory_order_relaxed));
        od1Pedal->setDrive(od1DriveParam->load(std::memory_order_relaxed));
        od1Pedal->setBypassed(od1BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (sd1Pedal != nullptr)
    {
        sd1Pedal->setLevel(sd1LevelParam->load(std::memory_order_relaxed));
        sd1Pedal->setTone(sd1ToneParam->load(std::memory_order_relaxed));
        sd1Pedal->setDrive(sd1DriveParam->load(std::memory_order_relaxed));
        sd1Pedal->setBypassed(sd1BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (sd1wPedal != nullptr)
    {
        sd1wPedal->setLevel(sd1wLevelParam->load(std::memory_order_relaxed));
        sd1wPedal->setTone(sd1wToneParam->load(std::memory_order_relaxed));
        sd1wPedal->setDrive(sd1wDriveParam->load(std::memory_order_relaxed));
        sd1wPedal->setCustomMode(sd1wModeParam->load(std::memory_order_relaxed) >= 0.5f);
        sd1wPedal->setBypassed(sd1wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (ir200Pedal != nullptr)
    {
        const int ampIdx = juce::jlimit(0, BossBD2Sim::DSP::BossIR200::kNumAmpTypes - 1,
                                        juce::roundToInt(ir200AmpTypeParam->load(std::memory_order_relaxed)));
        const int ambIdx = juce::jlimit(0, BossBD2Sim::DSP::BossIR200::kNumAmbienceType - 1,
                                        juce::roundToInt(ir200AmbTypeParam->load(std::memory_order_relaxed)));
        ir200Pedal->setAmpType(static_cast<BossBD2Sim::DSP::BossIR200::AmpType>(ampIdx));
        ir200Pedal->setGain(ir200GainParam->load(std::memory_order_relaxed));
        ir200Pedal->setLevel(ir200LevelParam->load(std::memory_order_relaxed));
        ir200Pedal->setBass(ir200BassParam->load(std::memory_order_relaxed));
        ir200Pedal->setMiddle(ir200MiddleParam->load(std::memory_order_relaxed));
        ir200Pedal->setTreble(ir200TrebleParam->load(std::memory_order_relaxed));
        ir200Pedal->setAmbienceLevel(ir200AmbienceParam->load(std::memory_order_relaxed));
        ir200Pedal->setAmbienceType(static_cast<BossBD2Sim::DSP::BossIR200::AmbienceType>(ambIdx));
        ir200Pedal->setCabAModel(juce::roundToInt(ir200CabAParam->load(std::memory_order_relaxed)));
        ir200Pedal->setCabBModel(juce::roundToInt(ir200CabBParam->load(std::memory_order_relaxed)));
        ir200Pedal->setDualIrMix(ir200IrMixParam->load(std::memory_order_relaxed));
        ir200Pedal->setCabOutModeStereo(ir200OutModeParam->load(std::memory_order_relaxed) >= 0.5f);
        ir200Pedal->setBypassed(ir200BypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    const int routing = juce::jlimit(0,
                                     BossBD2Sim::kNumRoutes - 1,
                                     juce::roundToInt(pedalRoutingParam->load(std::memory_order_relaxed)));
    int activeLatency = 0;

    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> slots {};
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const auto idx = static_cast<std::size_t>(s);
        const auto* p  = slotIdParams[idx];
        const int val  = (p != nullptr)
                             ? juce::jlimit(0, static_cast<int>(BossBD2Sim::PedalID::Count) - 1,
                                            juce::roundToInt(p->load(std::memory_order_relaxed)))
                             : 0;
        slots[idx] = static_cast<BossBD2Sim::PedalID>(val);
    }

    const auto viewedId = BossBD2Sim::routeIndexToPedalID(routing);
    for (std::size_t e = 0; e < extraParams.size(); ++e)
    {
        auto* pedal    = modularBoard.getExtraPedal(static_cast<int>(e));
        const auto id  = BossBD2Sim::kExtraPedals[e].id;
        const auto& ps = extraParams[e];
        for (std::size_t i = 0; i < ps.values.size() && ps.values[i] != nullptr; ++i)
            pedal->setParam(static_cast<int>(i), ps.values[i]->load(std::memory_order_relaxed));
        if (id == BossBD2Sim::PedalID::EX4)
        {
            pedal->setParam(BossBD2Sim::ex4p::Serial, ex4Memories.getSerial());
            pedal->setParam(BossBD2Sim::ex4p::Cut, ex4Memories.getCut());
            pedal->setParam(BossBD2Sim::ex4p::Pdl1, ex4Memories.getFoot(0));
            pedal->setParam(BossBD2Sim::ex4p::Pdl2, ex4Memories.getFoot(1));
        }
        pedal->setBypassed(ps.bypass->load(std::memory_order_relaxed) >= 0.5f);
        pedal->setMounted(id == viewedId || std::find(slots.begin(), slots.end(), id) != slots.end());
    }

    auto processChain = [&](const std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots>& chainSlots)
    {
        modularBoard.setAmpCabSettings(readAmpCabSettings());
        modularBoard.process(buffer, chainSlots);
        activeLatency = modularBoard.getLatencySamples(chainSlots);
    };

    if (routing == static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
    {
        processChain(slots);
    }
    else
    {
        // Viewing one pedal on its own must not cut the sound: the whole board keeps
        // playing, so every pedal that is switched on still sounds. A pedal being
        // previewed from the Library (not on the board) joins the chain in the last
        // free slot, or after the chain when the board is full.
        const auto soloId = BossBD2Sim::routeIndexToPedalID(routing);
        const bool mounted = std::find(slots.begin(), slots.end(), soloId) != slots.end();

        if (mounted || soloId == BossBD2Sim::PedalID::Empty)
        {
            processChain(slots);
        }
        else
        {
            auto withPreview = slots;
            bool placed = false;
            for (int s = BossBD2Sim::kNumModularSlots - 1; s >= 0 && !placed; --s)
            {
                if (withPreview[static_cast<std::size_t>(s)] == BossBD2Sim::PedalID::Empty)
                {
                    withPreview[static_cast<std::size_t>(s)] = soloId;
                    placed = true;
                }
            }

            processChain(withPreview);
            if (!placed)
            {
                if (auto* pedal = modularBoard.getPedal(soloId))
                {
                    pedal->process(buffer);
                    activeLatency += pedal->getLatencySamples();
                }
            }
        }
    }

    if (outputGainParam != nullptr)
    {
        const float outDb = outputGainParam->load(std::memory_order_relaxed);
        outputGainSmooth.setTargetValue(juce::Decibels::decibelsToGain(outDb));
        if (outputGainSmooth.isSmoothing())
        {
            const int n   = buffer.getNumSamples();
            const int nCh = buffer.getNumChannels();
            for (int i = 0; i < n; ++i)
            {
                const float g = outputGainSmooth.getNextValue();
                for (int ch = 0; ch < nCh; ++ch)
                    buffer.setSample(ch, i, buffer.getSample(ch, i) * g);
            }
        }
        else
        {
            const float g = outputGainSmooth.getCurrentValue();
            if (std::abs(g - 1.0f) > 1.0e-5f)
                buffer.applyGain(g);
        }
    }

    if (globalStereoModeParam != nullptr
        && juce::roundToInt(globalStereoModeParam->load(std::memory_order_relaxed)) == 1
        && buffer.getNumChannels() >= 2)
    {
        auto* chL = buffer.getWritePointer(0);
        auto* chR = buffer.getWritePointer(1);
        const int n = buffer.getNumSamples();
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (chL[i] + chR[i]);
            chL[i] = m;
            chR[i] = m;
        }
    }

    outputLimiter.process(buffer);

    float outPeak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        outPeak = std::max(outPeak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
    outputLevelLinear.store(outPeak, std::memory_order_relaxed);
    outputPeakTap.pushBlock(buffer);

    if (activeLatency != lastReportedLatency)
    {
        // setLatencySamples() notifies the host (VST3 restartComponent / AU property change), which many
        // hosts only accept from the message thread. Publish the value and report it asynchronously.
        lastReportedLatency = activeLatency;
        pendingLatency.store(activeLatency, std::memory_order_release);
        triggerAsyncUpdate();
    }
}

void BossBD2SimAudioProcessor::handleAsyncUpdate()
{
    const int latency = pendingLatency.load(std::memory_order_acquire);
    if (latency >= 0 && latency != getLatencySamples())
        setLatencySamples(latency);
}

bool BossBD2SimAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* BossBD2SimAudioProcessor::createEditor()
{
    return new BossBD2AudioProcessorEditor(*this);
}

void BossBD2SimAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (const auto xml = presetManager.createStateXml())
    {
        const auto namPath = modularBoard.getAmpStage().getNam().getModelPath();
        if (namPath.isNotEmpty())
            xml->setAttribute("nam_path", namPath);
        xml->setAttribute("rc5_memory", loopMemories.getCurrent() + 1);
        xml->setAttribute("ex4_memory", ex4Memories.getCurrent() + 1);
        copyXmlToBinary(*xml, destData);
    }
}

void BossBD2SimAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xmlState = getXmlFromBinary(data, sizeInBytes))
    {
        const auto namPath = xmlState->getStringAttribute("nam_path");
        if (namPath.isNotEmpty())
        {
            const juce::File f(namPath);
            if (f.existsAsFile())
                loadNamModel(f);
        }
        presetManager.applyXmlState(*xmlState, false);
        if (xmlState->hasAttribute("rc5_memory"))
            loopMemories.restoreIndex(xmlState->getIntAttribute("rc5_memory") - 1);
        ex4Memories.restoreIndex(xmlState->getIntAttribute("ex4_memory", 1) - 1);

        // In Standalone mode, always start on Solo TU-3W Tuner on app launch
        if (wrapperType == wrapperType_Standalone)
        {
            if (auto* routeParam = apvts.getParameter("pedalRouting"))
                routeParam->setValueNotifyingHost(routeParam->convertTo0to1(static_cast<float>(static_cast<int>(BossBD2Sim::PedalRoute::TU3w))));
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BossBD2SimAudioProcessor();
}
