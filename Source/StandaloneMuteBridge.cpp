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

struct StandaloneMuteRegistrar
{
    StandaloneMuteRegistrar()
    {
        BossBD2Sim::StandaloneMuteBridge::getMuted = &standaloneGetMuted;
        BossBD2Sim::StandaloneMuteBridge::setMuted = &standaloneSetMuted;
    }
};

static StandaloneMuteRegistrar sStandaloneMuteRegistrar;
} // namespace
