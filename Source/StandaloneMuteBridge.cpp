#include "StandaloneMuteBridge.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace
{
bool standaloneGetMuted()
{
    if (auto* holder = juce::StandalonePluginHolder::getInstance())
        return static_cast<bool>(holder->getMuteInputValue().getValue());
    return false;
}

void standaloneSetMuted(bool shouldMute)
{
    if (auto* holder = juce::StandalonePluginHolder::getInstance())
        holder->getMuteInputValue().setValue(shouldMute);
}

bool isBuiltInOrVirtualDevice(const juce::String& name)
{
    return name.containsIgnoreCase("MacBook")
        || name.containsIgnoreCase("Built-in")
        || name.containsIgnoreCase("Internal")
        || name.containsIgnoreCase("External Headphones")
        || name.containsIgnoreCase("External Microphone")
        || name.containsIgnoreCase("AirPods")
        || name.containsIgnoreCase("Bluetooth")
        || name.containsIgnoreCase("iPhone")
        || name.containsIgnoreCase("iPad")
        || name.containsIgnoreCase("HDMI")
        || name.containsIgnoreCase("DisplayPort")
        || name.containsIgnoreCase("Display Audio")
        || name.containsIgnoreCase("Monitor")
        || name.containsIgnoreCase("Realtek")
        || name.containsIgnoreCase("Microsoft Sound Mapper")
        || name.containsIgnoreCase("Primary Sound")
        || name.containsIgnoreCase("BlackHole")
        || name.containsIgnoreCase("Loopback")
        || name.containsIgnoreCase("Soundflower")
        || name.containsIgnoreCase("VB-Cable")
        || name.containsIgnoreCase("Zoom")
        || name.containsIgnoreCase("Teams")
        || name.containsIgnoreCase("Discord")
        || name.containsIgnoreCase("OBS")
        || name.containsIgnoreCase("Krisp")
        || name.containsIgnoreCase("Aggregate")
        || name.containsIgnoreCase("Multi-Output")
        || name.containsIgnoreCase("Audio Bridge");
}

int scoreAudioInterface(const juce::String& name, bool isFullDuplex)
{
    if (name.isEmpty() || isBuiltInOrVirtualDevice(name))
        return -1;

    int score = 50; // Any real external hardware audio device

    // Tier 1: Yamaha & Steinberg (Yamaha's audio interface family) — highest priority
    if (name.containsIgnoreCase("Yamaha")
        || name.containsIgnoreCase("Steinberg")
        || name.containsIgnoreCase("UR22")
        || name.containsIgnoreCase("UR44")
        || name.containsIgnoreCase("UR242")
        || name.containsIgnoreCase("UR-RT")
        || name.containsIgnoreCase("AG03")
        || name.containsIgnoreCase("AG06")
        || name.containsIgnoreCase("MG-XU")
        || name.containsIgnoreCase("THR"))
    {
        score = 120;
    }
    // Tier 2: Dedicated pro USB/Thunderbolt audio interfaces & guitar processors
    else if (name.containsIgnoreCase("Focusrite")
          || name.containsIgnoreCase("Scarlett")
          || name.containsIgnoreCase("Clarett")
          || name.containsIgnoreCase("Universal Audio")
          || name.containsIgnoreCase("Apollo")
          || name.containsIgnoreCase("Volt")
          || name.containsIgnoreCase("Audient")
          || name.containsIgnoreCase("MOTU")
          || name.containsIgnoreCase("RME")
          || name.containsIgnoreCase("Roland")
          || name.containsIgnoreCase("BOSS")
          || name.containsIgnoreCase("PreSonus")
          || name.containsIgnoreCase("SSL")
          || name.containsIgnoreCase("Behringer")
          || name.containsIgnoreCase("UMC")
          || name.containsIgnoreCase("M-Audio")
          || name.containsIgnoreCase("Arturia")
          || name.containsIgnoreCase("MiniFuse")
          || name.containsIgnoreCase("Tascam")
          || name.containsIgnoreCase("AXE I/O")
          || name.containsIgnoreCase("Line 6")
          || name.containsIgnoreCase("Helix")
          || name.containsIgnoreCase("Quad Cortex")
          || name.containsIgnoreCase("Kemper")
          || name.containsIgnoreCase("Fractal")
          || name.containsIgnoreCase("Apogee")
          || name.containsIgnoreCase("Antelope")
          || name.containsIgnoreCase("Komplete")
          || name.containsIgnoreCase("USB Audio")
          || name.containsIgnoreCase("Audio Interface"))
    {
        score = 90;
    }

    // Prefer full-duplex interfaces present in both Input and Output lists
    if (isFullDuplex)
        score += 15;

    return score;
}

class ExternalInterfaceAutoSelector final : private juce::AudioIODeviceType::Listener
{
public:
    void attachAndSelectNow()
    {
        auto* holder = juce::StandalonePluginHolder::getInstance();
        if (holder == nullptr)
            return;

        auto* devType = holder->deviceManager.getCurrentDeviceTypeObject();
        if (devType != nullptr && attachedDevType != devType)
        {
            if (attachedDevType != nullptr)
                attachedDevType->removeListener(this);
            attachedDevType = devType;
            attachedDevType->addListener(this);
        }

        selectBestExternalInterface();
    }

    void selectBestExternalInterface()
    {
        auto* holder = juce::StandalonePluginHolder::getInstance();
        if (holder == nullptr)
            return;

        auto& dm = holder->deviceManager;
        auto* devType = dm.getCurrentDeviceTypeObject();
        if (devType == nullptr)
            return;

        devType->scanForDevices();
        const auto inputs  = devType->getDeviceNames(true);
        const auto outputs = devType->getDeviceNames(false);

        juce::String bestIn, bestOut;
        int bestInScore  = -1;
        int bestOutScore = -1;

        for (const auto& name : inputs)
        {
            const bool duplex = outputs.contains(name);
            const int sc      = scoreAudioInterface(name, duplex);
            if (sc > bestInScore)
            {
                bestInScore = sc;
                bestIn      = name;
            }
        }

        for (const auto& name : outputs)
        {
            const bool duplex = inputs.contains(name);
            const int sc      = scoreAudioInterface(name, duplex);
            if (sc > bestOutScore)
            {
                bestOutScore = sc;
                bestOut      = name;
            }
        }

        // If bestIn is also a valid output device and has top score, pair them full-duplex
        if (bestIn.isNotEmpty() && outputs.contains(bestIn) && bestInScore >= bestOutScore)
            bestOut = bestIn;

        if (bestIn.isEmpty() && bestOut.isEmpty())
            return;

        auto setup   = dm.getAudioDeviceSetup();
        bool changed = false;

        if (bestIn.isNotEmpty() && setup.inputDeviceName != bestIn)
        {
            setup.inputDeviceName         = bestIn;
            setup.useDefaultInputChannels = true;
            changed                       = true;
        }
        if (bestOut.isNotEmpty() && setup.outputDeviceName != bestOut)
        {
            setup.outputDeviceName         = bestOut;
            setup.useDefaultOutputChannels = true;
            changed                        = true;
        }

        if (changed)
            dm.setAudioDeviceSetup(setup, true);
    }

    ~ExternalInterfaceAutoSelector() override
    {
        if (auto* holder = juce::StandalonePluginHolder::getInstance())
        {
            if (attachedDevType != nullptr && holder->deviceManager.getCurrentDeviceTypeObject() == attachedDevType)
                attachedDevType->removeListener(this);
        }
    }

private:
    void audioDeviceListChanged() override
    {
        // Debounce CoreAudio hot-plug notifications so both IN & OUT ports finish enumerating
        juce::Timer::callAfterDelay(450, [this]
        {
            selectBestExternalInterface();
        });
    }

    juce::AudioIODeviceType* attachedDevType = nullptr;
};

ExternalInterfaceAutoSelector& getAutoSelector()
{
    static ExternalInterfaceAutoSelector selector;
    return selector;
}

void autoSelectExternalAudioInterface()
{
    getAutoSelector().attachAndSelectNow();
}

struct StandaloneMuteRegistrar
{
    StandaloneMuteRegistrar()
    {
        BossBD2Sim::StandaloneMuteBridge::getMuted                    = &standaloneGetMuted;
        BossBD2Sim::StandaloneMuteBridge::setMuted                    = &standaloneSetMuted;
        BossBD2Sim::StandaloneMuteBridge::autoSelectExternalInterface = &autoSelectExternalAudioInterface;
    }
};

static StandaloneMuteRegistrar sStandaloneMuteRegistrar;
} // namespace
