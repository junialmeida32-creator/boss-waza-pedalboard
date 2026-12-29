#pragma once

#include <utility>
#include <vector>

namespace BossBD2Sim::Presets
{

/** One factory preset built for a specific song. Texts are UTF-8 (read with juce::String::fromUTF8). */
struct SongPreset
{
    float outputGainDb;  // measured, same target loudness as kFactoryOutputGainDb
    const char* artist;  // guitarist or bassist (preset menu submenu)
    const char* song;
    const char* band;
    const char* gear;    // what was used on the record, and how the board imitates it
    const char* tip;     // pickup / tuning / how to play it
    const char* source;  // where the gear information comes from; nullptr = approximation
    std::vector<std::pair<const char*, float>> values;
    bool bass = false;   // from the bassist list, made to be played on a bass
};

/** Guitarists first, then bassists, each sorted by artist. New songs can go anywhere: saved sessions refer to parameters, never to this index. */
const std::vector<SongPreset>& getSongPresets();

} // namespace BossBD2Sim::Presets
