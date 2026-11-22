#include "PluginProcessor.h"
#include "PluginEditor.h"

BossBD2SimAudioProcessor::BossBD2SimAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    gainParam             = apvts.getRawParameterValue("gain");
    toneParam             = apvts.getRawParameterValue("tone");
    levelParam            = apvts.getRawParameterValue("level");
    inputTrimParam        = apvts.getRawParameterValue("inputTrim");
    bypassParam           = apvts.getRawParameterValue("bypass");
    wazaModeParam         = apvts.getRawParameterValue("wazaMode");
    oversamplingModeParam = apvts.getRawParameterValue("oversamplingMode");

    tu3wBypassParam      = apvts.getRawParameterValue("tu3wBypass");
    tu3wDisplayModeParam = apvts.getRawParameterValue("tu3wDisplayMode");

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

    tu3wPedal = pedalChain.addPedal<BossBD2Sim::DSP::BossTU3w>(); // Index 0
    xs1Pedal  = pedalChain.addPedal<BossBD2Sim::DSP::BossXS1>();  // Index 1
    cp1xPedal = pedalChain.addPedal<BossBD2Sim::DSP::BossCP1X>(); // Index 2
    mo2Pedal  = pedalChain.addPedal<BossBD2Sim::DSP::BossMO2>();  // Index 3
    bp1wPedal = pedalChain.addPedal<BossBD2Sim::DSP::BossBP1w>(); // Index 4
    bd2Pedal  = pedalChain.addPedal<BossBD2Sim::DSP::BossBD2>();  // Index 5
    px1Pedal  = pedalChain.addPedal<BossBD2Sim::DSP::BossPX1>();  // Index 6 (Post-Drive default)
    ce2wPedal = pedalChain.addPedal<BossBD2Sim::DSP::BossCE2w>(); // Index 7
    dc2wPedal = pedalChain.addPedal<BossBD2Sim::DSP::BossDC2w>(); // Index 8
    rt2Pedal  = pedalChain.addPedal<BossBD2Sim::DSP::BossRT2>();  // Index 9
    dm2wPedal = pedalChain.addPedal<BossBD2Sim::DSP::BossDM2w>(); // Index 10
}

juce::AudioProcessorValueTreeState::ParameterLayout BossBD2SimAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "gain", 1 },
        "Gain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "tone", 1 },
        "Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "level", 1 },
        "Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "inputTrim", 1 },
        "Input Trim",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bypass", 1 },
        "Bypass",
        false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "wazaMode", 1 },
        "Waza Mode",
        juce::StringArray{ "Standard (S)", "Custom (C)" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "oversamplingMode", 1 },
        "Oversampling",
        juce::StringArray{ "1x (Off)", "2x", "4x" },
        2));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "pedalRouting", 1 },
        "Pedal Routing",
        juce::StringArray{
            "TU-3W Only", "XS-1 Only", "CP-1X Only", "MO-2 Only", "BP-1W Only",
            "BD-2w Only", "PX-1 Only", "CE-2w Only", "DC-2W Only", "RT-2 Only",
            "DM-2w Only", "All (Chain)"
        },
        static_cast<int>(BossBD2Sim::PedalRoute::AllChain)));

    // XS-1 Poly Shifter parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "xs1_balance", 1 },
        "XS-1 Balance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.5f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "xs1_shift", 1 },
        "XS-1 Shift",
        juce::StringArray{ "1 ST", "2 ST", "3 ST", "4 ST", "5 ST", "6 ST", "7 ST", "1 OCT", "2 OCT", "3 OCT" },
        7));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "xs1_direction", 1 },
        "XS-1 Direction",
        juce::StringArray{ "Down", "Detune", "Up" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "xs1_switch_mode", 1 },
        "XS-1 Switch Mode",
        juce::StringArray{ "Toggle", "Moment" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "xs1_bypass", 1 },
        "XS-1 Bypass",
        true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "px1_model", 1 },
        "PX-1 Model",
        juce::StringArray{
            "OD-1 OverDrive", "PH-1 Phaser", "BF-2 Flanger", "VB-2 Vibrato",
            "PN-2 Tremolo/Pan", "SG-1 Slow Gear", "TW-1 T-Wah", "OC-2 Octave", "DS-1 Distortion"
        },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "px1_p1", 1 },
        "PX-1 Param 1",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "px1_p2", 1 },
        "PX-1 Param 2",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "px1_p3", 1 },
        "PX-1 Param 3",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.40f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "px1_position", 1 },
        "PX-1 Position",
        juce::StringArray{ "Pre-Drive", "Post-Drive" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "px1_bypass", 1 },
        "PX-1 Bypass",
        true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "tu3wBypass", 1 },
        "TU-3W Bypass",
        true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "tu3wDisplayMode", 1 },
        "TU-3W Display",
        juce::StringArray{ "Cent", "Stream" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bp1wLevel", 1 },
        "BP-1W Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bp1wGain", 1 },
        "BP-1W Gain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "bp1wMode", 1 },
        "BP-1W Mode",
        juce::StringArray{ "RE (RE-201)", "NAT (Natural)", "CE (CE-1)" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bp1wBypass", 1 },
        "BP-1W Bypass",
        false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "cp1xLevel", 1 },
        "CP-1X Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "cp1xAttack", 1 },
        "CP-1X Attack",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "cp1xRatio", 1 },
        "CP-1X Ratio",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.40f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "cp1xComp", 1 },
        "CP-1X Comp",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "cp1xBypass", 1 },
        "CP-1X Bypass",
        false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ce2wRate", 1 },
        "CE-2w Rate",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.38f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ce2wDepth", 1 },
        "CE-2w Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ce2wMode", 1 },
        "CE-2w Mode",
        juce::StringArray{ "Standard (S)", "CE-1 Chorus", "CE-1 Vibrato" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ce2wBypass", 1 },
        "CE-2w Bypass",
        false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dm2wRepeatRate", 1 },
        "DM-2w Repeat Rate",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dm2wEcho", 1 },
        "DM-2w Echo",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "dm2wIntensity", 1 },
        "DM-2w Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.38f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "dm2wMode", 1 },
        "DM-2w Mode",
        juce::StringArray{ "Standard (S)", "Custom (C)" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "dm2wBypass", 1 },
        "DM-2w Bypass",
        false));

    // BOSS DC-2W Dimension C parameters
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "dc2w_mode", 1 },
        "DC-2W Voicing",
        juce::StringArray{ "Standard (S)", "SDD-320" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "dc2w_button", 1 },
        "DC-2W Mode Button",
        juce::StringArray{ "1", "2", "3", "4" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "dc2w_bypass", 1 },
        "DC-2W Bypass",
        true));

    // BOSS RT-2 Rotary Ensemble parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rt2_level", 1 },
        "RT-2 Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    // BOSS MO-2 Multi Overtone parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mo2_balance", 1 },
        "MO-2 Balance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mo2_tone", 1 },
        "MO-2 Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mo2_detune", 1 },
        "MO-2 Detune",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "mo2_mode", 1 },
        "MO-2 Mode",
        juce::StringArray{ "Mode 1", "Mode 2", "Mode 3" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "mo2_bypass", 1 },
        "MO-2 Bypass",
        true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rt2_drive", 1 },
        "RT-2 Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.30f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rt2_slow", 1 },
        "RT-2 Slow Speed",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.35f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rt2_fast", 1 },
        "RT-2 Fast Speed",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.65f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "rt2_mode", 1 },
        "RT-2 Mode",
        juce::StringArray{ "Mode I", "Mode II", "Mode III" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "rt2_speed", 1 },
        "RT-2 Speed (Slow/Fast)",
        false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "rt2_bypass", 1 },
        "RT-2 Bypass",
        true));

    return { params.begin(), params.end() };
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
    return static_cast<int>(kFactoryPresets.size());
}

int BossBD2SimAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void BossBD2SimAudioProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= static_cast<int>(kFactoryPresets.size()))
        return;

    currentProgramIndex = index;
    const auto& preset  = kFactoryPresets[static_cast<std::size_t>(index)];

    auto applyParam = [this](const char* paramId, float plainValue)
    {
        if (auto* param = apvts.getParameter(paramId))
            param->setValueNotifyingHost(param->convertTo0to1(plainValue));
    };

    applyParam("gain", preset.gain);
    applyParam("tone", preset.tone);
    applyParam("level", preset.level);
    applyParam("px1_model", static_cast<float>(preset.px1Model));
    applyParam("px1_p1", preset.px1P1);
    applyParam("px1_p2", preset.px1P2);
    applyParam("px1_p3", preset.px1P3);
    applyParam("px1_position", static_cast<float>(preset.px1Position));
    applyParam("px1_bypass", preset.px1Bypass ? 1.0f : 0.0f);
    applyParam("xs1_balance", preset.xs1Balance);
    applyParam("xs1_shift", static_cast<float>(preset.xs1Shift));
    applyParam("xs1_direction", static_cast<float>(preset.xs1Direction));
    applyParam("xs1_bypass", preset.xs1Bypass ? 1.0f : 0.0f);
}

const juce::String BossBD2SimAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < static_cast<int>(kFactoryPresets.size()))
        return kFactoryPresets[static_cast<std::size_t>(index)].name;

    return {};
}

void BossBD2SimAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void BossBD2SimAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int numChannels = std::max(getTotalNumInputChannels(), getTotalNumOutputChannels());
    pedalChain.prepare(sampleRate, samplesPerBlock, std::max(1, numChannels));

    if (bd2Pedal != nullptr && oversamplingModeParam != nullptr)
    {
        const int osIdx = juce::jlimit(0, 2, juce::roundToInt(oversamplingModeParam->load(std::memory_order_relaxed)));
        bd2Pedal->setOversamplingMode(static_cast<BossBD2Sim::DSP::BossBD2::OversamplingMode>(osIdx));
    }

    lastReportedLatency = pedalChain.getLatencySamples();
    setLatencySamples(lastReportedLatency);
}

void BossBD2SimAudioProcessor::releaseResources()
{
    pedalChain.reset();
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

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    if (totalNumInputChannels == 1 && totalNumOutputChannels == 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, buffer.getNumSamples());

    if (tu3wPedal != nullptr)
    {
        tu3wPedal->setBypassed(tu3wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
        const int dispIdx = juce::jlimit(0, 1, juce::roundToInt(tu3wDisplayModeParam->load(std::memory_order_relaxed)));
        tu3wPedal->setDisplayMode(static_cast<BossBD2Sim::DSP::BossTU3w::DisplayMode>(dispIdx));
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

    if (ce2wPedal != nullptr)
    {
        ce2wPedal->setRate(ce2wRateParam->load(std::memory_order_relaxed));
        ce2wPedal->setDepth(ce2wDepthParam->load(std::memory_order_relaxed));
        const int ceModeIdx = juce::jlimit(0, 2, juce::roundToInt(ce2wModeParam->load(std::memory_order_relaxed)));
        ce2wPedal->setMode(static_cast<BossBD2Sim::DSP::BossCE2w::Mode>(ceModeIdx));
        ce2wPedal->setBypassed(ce2wBypassParam->load(std::memory_order_relaxed) >= 0.5f);
    }

    if (dm2wPedal != nullptr)
    {
        const int dmModeIdx = juce::jlimit(0, 1, juce::roundToInt(dm2wModeParam->load(std::memory_order_relaxed)));
        dm2wPedal->setMode(static_cast<BossBD2Sim::DSP::BossDM2w::Mode>(dmModeIdx));
        dm2wPedal->setRepeatRate(dm2wRepeatRateParam->load(std::memory_order_relaxed));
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

        const bool wantPostDrive = (juce::roundToInt(px1PositionParam->load(std::memory_order_relaxed)) == 1);
        if (wantPostDrive != currentPx1PostDrive)
        {
            currentPx1PostDrive = wantPostDrive;
            pedalChain.swapPedals(static_cast<std::size_t>(BossBD2Sim::PedalRoute::BD2w),
                                  static_cast<std::size_t>(BossBD2Sim::PedalRoute::PX1)); // Zero-allocation swap between BD-2w and PX-1
        }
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

    const int routing = juce::jlimit(0,
                                     static_cast<int>(BossBD2Sim::PedalRoute::AllChain),
                                     juce::roundToInt(pedalRoutingParam->load(std::memory_order_relaxed)));
    int activeLatency = 0;

    auto processSolo = [&](BossBD2Sim::DSP::IPedalEffect* pedal)
    {
        if (pedal != nullptr)
        {
            pedal->process(buffer);
            activeLatency = pedal->getLatencySamples();
        }
    };

    switch (static_cast<BossBD2Sim::PedalRoute>(routing))
    {
        case BossBD2Sim::PedalRoute::TU3w: processSolo(tu3wPedal); break;
        case BossBD2Sim::PedalRoute::XS1:  processSolo(xs1Pedal);  break;
        case BossBD2Sim::PedalRoute::CP1X: processSolo(cp1xPedal); break;
        case BossBD2Sim::PedalRoute::MO2:  processSolo(mo2Pedal);  break;
        case BossBD2Sim::PedalRoute::BP1w: processSolo(bp1wPedal); break;
        case BossBD2Sim::PedalRoute::BD2w: processSolo(bd2Pedal);  break;
        case BossBD2Sim::PedalRoute::PX1:  processSolo(px1Pedal);  break;
        case BossBD2Sim::PedalRoute::CE2w: processSolo(ce2wPedal); break;
        case BossBD2Sim::PedalRoute::DC2w: processSolo(dc2wPedal); break;
        case BossBD2Sim::PedalRoute::RT2:  processSolo(rt2Pedal);  break;
        case BossBD2Sim::PedalRoute::DM2w:     processSolo(dm2wPedal); break;
        case BossBD2Sim::PedalRoute::AllChain:
        default:
            pedalChain.process(buffer);
            activeLatency = pedalChain.getLatencySamples();
            break;
    }

    if (activeLatency != lastReportedLatency)
    {
        lastReportedLatency = activeLatency;
        setLatencySamples(activeLatency);
    }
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
    const auto state = apvts.copyState();
    if (const auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void BossBD2SimAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xmlState = getXmlFromBinary(data, sizeInBytes))
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BossBD2SimAudioProcessor();
}
