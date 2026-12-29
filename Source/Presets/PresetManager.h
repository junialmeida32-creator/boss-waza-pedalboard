#pragma once

#include "../DSP/PedalID.h"
#include "SongPresets.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <functional>
#include <utility>
#include <vector>

namespace BossBD2Sim::Presets
{

struct PresetInfo
{
    juce::String name;
    juce::String category;
    bool isFactory   = true;
    int factoryIndex = -1;
    juce::File file;
};

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

class PresetManager final
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef,
                           juce::File customUserDirectory = {});

    static juce::File getDefaultUserPresetsDirectory();
    const juce::File& getUserPresetsDirectory() const noexcept { return userPresetsDir; }

    void refreshUserPresets();

    /** Built-in presets that are not songs. Song presets follow them in the factory list. */
    static constexpr int kNumCoreFactoryPresets = 38;
    static constexpr const char* kSongCategory  = "Famous Songs";

    int getNumFactoryPresets() const noexcept;

    /** The song behind a factory preset, or nullptr when that preset is not a song. */
    static const SongPreset* getSongForFactoryIndex(int factoryIndex);
    const SongPreset* getCurrentSong() const;
    const std::vector<PresetInfo>& getFactoryPresets() const noexcept { return factoryPresets; }
    const std::vector<PresetInfo>& getUserPresets() const noexcept { return userPresets; }
    std::vector<PresetInfo> getAllPresets() const;

    bool loadFactoryPreset(int factoryIndex, bool preserveRouting = true);
    bool loadInitPreset(bool preserveRouting = true);
    bool loadPresetFromFile(const juce::File& file, bool preserveRouting = true);
    bool loadPreset(const PresetInfo& info, bool preserveRouting = true);
    bool loadPresetByCombinedIndex(int combinedIndex, bool preserveRouting = true);

    bool savePresetToFile(const juce::File& file,
                          const juce::String& presetName,
                          const juce::String& category = "User Presets");
    bool saveUserPreset(const juce::String& presetName);
    bool saveCurrentUserPreset();
    bool deleteCurrentUserPreset();
    bool revertToSaved(bool preserveRouting = true);

    bool applyXmlState(const juce::XmlElement& xml, bool preserveRouting = false);
    std::unique_ptr<juce::XmlElement> createStateXml() const;

    void captureCleanSnapshot();
    bool isDirty() const;

    // Modular 8-slot helpers (single-instance rule + swap)
    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> getCurrentSlots() const;
    int findPedalSlot(BossBD2Sim::PedalID id) const;
    int findFirstEmptySlot() const;
    void assignPedalToSlot(int targetSlot, BossBD2Sim::PedalID pedalId);
    void swapSlots(int slotA, int slotB);
    void removePedalFromSlot(int slotIndex);

    int getCurrentFactoryProgramIndex() const noexcept { return currentFactoryIndex; }
    /** Last non-song factory preset: the only ones the host sees as programs. */
    int getCurrentHostProgramIndex() const noexcept { return hostProgramIndex; }
    int getCurrentCombinedIndex() const;
    const juce::String& getCurrentPresetName() const noexcept { return currentPresetName; }
    const juce::String& getCurrentPresetCategory() const noexcept { return currentPresetCategory; }
    bool isCurrentPresetFactory() const noexcept { return currentIsFactory; }
    const juce::File& getCurrentPresetFile() const noexcept { return currentPresetFile; }

    // User IR (.wav) path persisted in preset metadata (schemaVersion 4)
    const juce::String& getUserIrPath() const noexcept { return userIrPath; }
    void setUserIrPath(const juce::String& path, bool notify = false);
    std::function<void(const juce::File&)> onUserIrPathChanged;
    std::function<void()> onPresetLoaded;

    int countActivePedals() const;
    static const std::vector<juce::String>& getAllMusicalParameterIds();

private:
    struct ParamPair
    {
        const char* id;
        float plainValue;
    };

    void buildFactoryPresets();
    void applyPlainValue(const char* paramId, float plainValue);
    void applyParameterSetWithDefaults(const std::vector<ParamPair>& overrides,
                                       bool preserveRouting);
    void applySnapshotValues(const std::vector<std::pair<juce::String, float>>& snapshot,
                             bool preserveRouting);
    void syncPx1PositionFromSlots();

    juce::AudioProcessorValueTreeState& apvts;
    juce::File userPresetsDir;

    std::vector<PresetInfo> factoryPresets;
    std::vector<PresetInfo> userPresets;

    int currentFactoryIndex = 0;
    int hostProgramIndex    = 0;
    bool currentIsFactory   = true;
    juce::String currentPresetName { "Init (Clean Board)" };
    juce::String currentPresetCategory { "Clean & Dynamics" };
    juce::File currentPresetFile;
    juce::String userIrPath;

    std::vector<std::pair<juce::String, float>> cleanSnapshot;
};

} // namespace BossBD2Sim::Presets
