#include "PluginProcessor.h"
#include "PluginEditor.h"

BossBD2SimAudioProcessor::BossBD2SimAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()),
      presetManager(apvts)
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

    rv6ELevelParam = apvts.getRawParameterValue("rv6_e_level");
    rv6ToneParam   = apvts.getRawParameterValue("rv6_tone");
    rv6TimeParam   = apvts.getRawParameterValue("rv6_time");
    rv6ModeParam   = apvts.getRawParameterValue("rv6_mode");
    rv6BypassParam = apvts.getRawParameterValue("rv6_bypass");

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

    presetManager.loadFactoryPreset(15, false); // Cathedral Hall Clean (8 slots com RV-6, DC-2W, MO-2 e RT-2)
    modularBoard.setInitialSlots(presetManager.getCurrentSlots());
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
    return presetManager.getNumFactoryPresets();
}

int BossBD2SimAudioProcessor::getCurrentProgram()
{
    return presetManager.getCurrentFactoryProgramIndex();
}

void BossBD2SimAudioProcessor::setCurrentProgram(int index)
{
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
    modularBoard.prepare(sampleRate, samplesPerBlock, std::max(1, numChannels));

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

    modularBoard.setInitialSlots(slots);
    lastReportedLatency = modularBoard.getLatencySamples(slots);
    setLatencySamples(lastReportedLatency);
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
        case BossBD2Sim::PedalRoute::DM2w: processSolo(dm2wPedal); break;
        case BossBD2Sim::PedalRoute::RV6:  processSolo(rv6Pedal);  break;
        case BossBD2Sim::PedalRoute::AllChain:
        default:
        {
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

            modularBoard.process(buffer, slots);
            activeLatency = modularBoard.getLatencySamples(slots);
            break;
        }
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
    if (const auto xml = presetManager.createStateXml())
        copyXmlToBinary(*xml, destData);
}

void BossBD2SimAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (const auto xmlState = getXmlFromBinary(data, sizeInBytes))
        presetManager.applyXmlState(*xmlState, false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BossBD2SimAudioProcessor();
}
