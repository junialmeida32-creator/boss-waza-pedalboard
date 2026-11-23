#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace BossBD2Sim
{

enum class PedalID : int
{
    Empty = 0,
    TU3W  = 1,
    XS1   = 2,
    CP1X  = 3,
    MO2   = 4,
    BP1W  = 5,
    BD2W  = 6,
    PX1   = 7,
    CE2W  = 8,
    DC2W  = 9,
    RT2   = 10,
    DM2W  = 11,
    RV6   = 12,
    AC2   = 13,
    BC1X  = 14,
    BB1X  = 15,
    OC2   = 16,
    GEB7  = 17,
    CEB3  = 18,
    NS1X  = 19,
    GE7   = 20,
    Count = 21
};

constexpr int kNumModularSlots = 8;
constexpr int kNumPedalModels  = 20;

constexpr std::array<const char*, kNumModularSlots> kSlotParamIds {{
    "slot_0_id",
    "slot_1_id",
    "slot_2_id",
    "slot_3_id",
    "slot_4_id",
    "slot_5_id",
    "slot_6_id",
    "slot_7_id"
}};

// Classic 8-pedal signal chain (no XS-1 on boot for <0.2 ms latency)
constexpr std::array<PedalID, kNumModularSlots> kDefaultModularSlots {{
    PedalID::TU3W,
    PedalID::CP1X,
    PedalID::BP1W,
    PedalID::BD2W,
    PedalID::PX1,
    PedalID::CE2W,
    PedalID::RT2,
    PedalID::DM2W
}};

struct PedalMetadata
{
    PedalID id;
    const char* shortName;
    const char* fullName;
    const char* category;
    const char* subtitle;
    const char* bypassParamId;
    std::uint32_t accentArgb;
    std::uint32_t badgeBgArgb;
};

constexpr std::array<PedalMetadata, kNumPedalModels> kPedalCatalog {{
    { PedalID::TU3W, "TU-3W", "TU-3W Chromatic Tuner",  "UTILITY & PITCH",  "Waza Buffer & Precision Tuner",     "tu3wBypass",  0xffd8e0ebu, 0xff2b313bu },
    { PedalID::XS1,  "XS-1",  "XS-1 Poly Shifter",      "UTILITY & PITCH",  "Polyphonic Pitch Shift & Detune",   "xs1_bypass",  0xff4ca1deu, 0xff21598eu },
    { PedalID::MO2,  "MO-2",  "MO-2 Multi Overtone",    "UTILITY & PITCH",  "MDP Harmonic Overtones & Richness", "mo2_bypass",  0xff6cb4e6u, 0xff2d6b9au },
    { PedalID::CP1X, "CP-1X", "CP-1X Compressor",       "DYNAMICS",         "18V MDP Multiband Compression",     "cp1xBypass",  0xff5595e8u, 0xff194280u },
    { PedalID::BP1W, "BP-1W", "BP-1W Booster/Preamp",   "DRIVE",            "RE-201 / CE-1 / Natural Preamp",    "bp1wBypass",  0xffd6ccbau, 0xff706552u },
    { PedalID::BD2W, "BD-2w", "BD-2w Blues Driver",     "DRIVE",            "Waza Discrete Class-A Overdrive",   "bypass",      0xff3e82f7u, 0xff19499eu },
    { PedalID::PX1,  "PX-1",  "PX-1 Plugout FX",        "DRIVE",            "9 Vintage Classic Stompbox FX",     "px1_bypass",  0xff88b6e6u, 0xff3b4c63u },
    { PedalID::CE2W, "CE-2w", "CE-2w Chorus",           "MODULATION",       "BBD Analog Chorus & CE-1 Vibrato",  "ce2wBypass",  0xff4cc4e8u, 0xff1f6580u },
    { PedalID::DC2W, "DC-2W", "DC-2W Dimension C",      "MODULATION",       "4-Mode Spatial S / SDD-320 Chorus", "dc2w_bypass", 0xffb38cf5u, 0xff5a3787u },
    { PedalID::RT2,  "RT-2",  "RT-2 Rotary Ensemble",   "MODULATION",       "Rotary Horn/Drum Cabinet Sim",      "rt2_bypass",  0xffdbd0b4u, 0xff756541u },
    { PedalID::DM2W, "DM-2w", "DM-2w Analog Delay",     "DELAY & REVERB",   "BBD Warm Echo (Std 300 / Cust 800)","dm2wBypass",  0xffe6434au, 0xff851a1fu },
    { PedalID::RV6,  "RV-6",  "RV-6 Digital Reverb",    "DELAY & REVERB",   "5-Mode Studio Hall/Plate/Spring",   "rv6_bypass",  0xff9099a4u, 0xff454d58u },
    { PedalID::AC2,  "AC-2",  "AC-2 Acoustic Simulator","ACOUSTIC",         "4-Mode Acoustic Guitar Simulator",  "ac2_bypass",  0xffe5a72eu, 0xff8a580bu },
    { PedalID::BC1X, "BC-1X", "BC-1X Bass Comp",        "BASS",             "MDP Multiband Bass Compressor",     "bc1x_bypass", 0xff2bb872u, 0xff125433u },
    { PedalID::BB1X, "BB-1X", "BB-1X Bass Driver",      "BASS",             "MDP Multiband Bass Preamp/Driver",  "bb1x_bypass", 0xff8c96a4u, 0xff2e343cu },
    { PedalID::OC2,  "OC-2",  "OC-2 Octave",            "BASS",             "Analog Monophonic Sub-Octave",      "oc2_bypass",  0xff9e633du, 0xff52311du },
    { PedalID::GEB7, "GEB-7", "GEB-7 Bass Equalizer",   "BASS",             "7-Band Bass Graphic Equalizer",     "geb7_bypass", 0xff8d949eu, 0xff4a4f56u },
    { PedalID::CEB3, "CEB-3", "CEB-3 Bass Chorus",      "BASS",             "Crossover Stereo Bass Chorus",      "ceb3_bypass", 0xff7da4c4u, 0xff3b556bu },
    { PedalID::NS1X, "NS-1X", "NS-1X Noise Suppressor", "DYNAMICS",         "Studio Noise Gate & Suppressor",    "ns1x_bypass", 0xffc9ccd2u, 0xff5b5f66u },
    { PedalID::GE7,  "GE-7",  "GE-7 Equalizer",         "DYNAMICS",         "7-Band Guitar Graphic Equalizer",   "ge7_bypass",  0xffd0cdc4u, 0xff4a4843u }
}};

inline constexpr const PedalMetadata* getPedalMetadata(PedalID id) noexcept
{
    const int idx = static_cast<int>(id) - 1;
    if (idx < 0 || idx >= kNumPedalModels)
        return nullptr;
    return &kPedalCatalog[static_cast<std::size_t>(idx)];
}

inline constexpr int pedalIdToRouteIndex(PedalID id) noexcept
{
    const int idx = static_cast<int>(id) - 1;
    return (idx >= 0 && idx < kNumPedalModels) ? idx : -1;
}

inline constexpr PedalID routeIndexToPedalID(int routeIdx) noexcept
{
    if (routeIdx < 0 || routeIdx >= kNumPedalModels)
        return PedalID::Empty;
    return static_cast<PedalID>(routeIdx + 1);
}

} // namespace BossBD2Sim
