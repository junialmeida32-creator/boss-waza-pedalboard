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
    IR2   = 21,
    OD1   = 22,
    SD1   = 23,
    SD1W  = 24,
    IR200 = 25,
    NAM   = 26,
    Count = 27
};

constexpr int kNumModularSlots = 8;
constexpr int kNumPedalModels  = 26;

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
    const char* chainRole;
    const char* bypassParamId;
    std::uint32_t accentArgb;
    std::uint32_t badgeBgArgb;
};

constexpr std::array<PedalMetadata, kNumPedalModels> kPedalCatalog {{
    { PedalID::TU3W, "TU-3W", "TU-3W Chromatic Tuner",  "UTILITY & PITCH",  "Waza Buffer & Precision Tuner",
      "High-precision chromatic/strobe tuner with Waza Craft discrete buffer. Place first in chain to condition pickup impedance and mute silently.",
      "tu3wBypass",  0xffd8e0ebu, 0xff2b313bu },
    { PedalID::XS1,  "XS-1",  "XS-1 Poly Shifter",      "UTILITY & PITCH",  "Polyphonic Pitch Shift & Detune",
      "Polyphonic pitch shifter (-7 to +7 semitones, octave & detune) with momentary/latch modes. Place early before drives for clean tracking.",
      "xs1_bypass",  0xff4ca1deu, 0xff21598eu },
    { PedalID::MO2,  "MO-2",  "MO-2 Multi Overtone",    "UTILITY & PITCH",  "MDP Harmonic Overtones & Richness",
      "MDP harmonic generator adding 12-string shimmer, organ-like octaves, and stereo width. Works cleanly before or after drive.",
      "mo2_bypass",  0xff6cb4e6u, 0xff2d6b9au },
    { PedalID::CP1X, "CP-1X", "CP-1X Compressor",       "DYNAMICS",         "18V MDP Multiband Compression",
      "18V multiband compressor that evens out dynamics without squashing pick attack. Great before overdrive for sustain or after for studio polish.",
      "cp1xBypass",  0xff5595e8u, 0xff194280u },
    { PedalID::BP1W, "BP-1W", "BP-1W Booster/Preamp",   "DRIVE",            "RE-201 / CE-1 / Natural Preamp",
      "Three iconic analog preamps (RE-201 Space Echo, CE-1 Chorus, Natural). Adds warm saturation, push, and harmonic weight into amps or drives.",
      "bp1wBypass",  0xffd6ccbau, 0xff706552u },
    { PedalID::BD2W, "BD-2w", "BD-2w Blues Driver",     "DRIVE",            "Waza Discrete Class-A Overdrive",
      "Touch-sensitive discrete Class-A overdrive with Standard & Custom Waza low-mid voicing. Covers edge-of-breakup clean boost to singing crunch.",
      "bypass",      0xff3e82f7u, 0xff19499eu },
    { PedalID::PX1,  "PX-1",  "PX-1 Plugout FX",        "DRIVE",            "9 Vintage Classic Stompbox FX",
      "Multi-model vintage BOSS stompbox engine (OD-1, DS-1, SD-1, SP-1, PH-1, SG-1, TW-1, PN-2, OC-2) to fill any classic tone gap in the chain.",
      "px1_bypass",  0xff88b6e6u, 0xff3b4c63u },
    { PedalID::CE2W, "CE-2w", "CE-2w Chorus",           "MODULATION",       "BBD Analog Chorus & CE-1 Vibrato",
      "Authentic BBD analog chorus with Standard CE-2, CE-1 stereo chorus, and vibrato. Place post-drive for lush, warm 80s stereo modulation.",
      "ce2wBypass",  0xff4cc4e8u, 0xff1f6580u },
    { PedalID::DC2W, "DC-2W", "DC-2W Dimension C",      "MODULATION",       "4-Mode Spatial S / SDD-320 Chorus",
      "Classic 4-button spatial Dimension chorus (S & SDD-320 modes) that widens stereo image without pitch wobble. Ideal after drive or before reverb.",
      "dc2w_bypass", 0xffb38cf5u, 0xff5a3787u },
    { PedalID::RT2,  "RT-2",  "RT-2 Rotary Ensemble",   "MODULATION",       "Rotary Horn/Drum Cabinet Sim",
      "Dual-rotor horn & bass drum Leslie speaker simulator with Slow/Fast speed ramp and Drive. Adds swirling 3D organ-like movement.",
      "rt2_bypass",  0xffdbd0b4u, 0xff756541u },
    { PedalID::DM2W, "DM-2w", "DM-2w Analog Delay",     "DELAY & REVERB",   "BBD Warm Echo (Std 300 / Cust 800)",
      "Warm BBD analog delay (300 ms Standard / 800 ms Custom) with natural high-end rolloff that sits behind your playing without muddying leads.",
      "dm2wBypass",  0xffe6434au, 0xff851a1fu },
    { PedalID::RV6,  "RV-6",  "RV-6 Digital Reverb",    "DELAY & REVERB",   "5-Mode Studio Hall/Plate/Spring",
      "5-mode studio reverb (Room, Hall, Plate, Spring, Shimmer). Place near the end of the chain to add depth, space, and ambient tails.",
      "rv6_bypass",  0xff9099a4u, 0xff454d58u },
    { PedalID::AC2,  "AC-2",  "AC-2 Acoustic Simulator","ACOUSTIC",         "4-Mode Acoustic Guitar Simulator",
      "Transforms electric guitar pickups into Standard, Jumbo, Enhance, or Piezo acoustic voices using body/top resonance modeling. Place first.",
      "ac2_bypass",  0xffe5a72eu, 0xff8a580bu },
    { PedalID::BC1X, "BC-1X", "BC-1X Bass Comp",        "BASS",             "MDP Multiband Bass Compressor",
      "Studio-grade multiband bass compressor with 14-LED gain reduction meter. Preserves low-end punch and clarity across every string.",
      "bc1x_bypass", 0xff2bb872u, 0xff125433u },
    { PedalID::BB1X, "BB-1X", "BB-1X Bass Driver",      "BASS",             "MDP Multiband Bass Preamp/Driver",
      "Multiband bass preamp & overdrive with Blend, Low, High, and Drive. Retains tight sub-bass fundamental while adding gritty upper harmonics.",
      "bb1x_bypass", 0xff8c96a4u, 0xff2e343cu },
    { PedalID::OC2,  "OC-2",  "OC-2 Octave",            "BASS",             "Analog Monophonic Sub-Octave",
      "Legendary analog sub-octave divider (-1 Oct, -2 Oct, Direct Level). Delivers fat synth-like bass weight; place early for best tracking.",
      "oc2_bypass",  0xff9e633du, 0xff52311du },
    { PedalID::GEB7, "GEB-7", "GEB-7 Bass Equalizer",   "BASS",             "7-Band Bass Graphic Equalizer",
      "7-band bass graphic EQ (50 Hz to 10 kHz, +/-15 dB) + Level. Shapes slap scoops, low-mid growl, or clean solo boosts anywhere in the chain.",
      "geb7_bypass", 0xff8d949eu, 0xff4a4f56u },
    { PedalID::CEB3, "CEB-3", "CEB-3 Bass Chorus",      "BASS",             "Crossover Stereo Bass Chorus",
      "Variable low-filter crossover stereo bass chorus that keeps low fundamentals mono and tight while modulating upper frequencies.",
      "ceb3_bypass", 0xff7da4c4u, 0xff3b556bu },
    { PedalID::NS1X, "NS-1X", "NS-1X Noise Suppressor", "DYNAMICS",         "Studio Noise Gate & Suppressor",
      "MDP noise suppressor with Gate, Reduction, and Mute modes plus 4CM key input. Silences pickup hum and high-gain hiss with zero tone loss.",
      "ns1x_bypass", 0xffc9ccd2u, 0xff5b5f66u },
    { PedalID::GE7,  "GE-7",  "GE-7 Equalizer",         "DYNAMICS",         "7-Band Guitar Graphic Equalizer",
      "7-band guitar graphic EQ (100 Hz to 6.4 kHz, +/-15 dB) + Level. Ideal as a mid-focused lead boost before drive or post-drive tone shaper.",
      "ge7_bypass",  0xffd0cdc4u, 0xff4a4843u },
    { PedalID::IR2,  "IR-2",  "IR-2 Amp & Cabinet",     "AMP & CAB",        "11-Model Amp & Celestion IR Sim",
      "11 classic amp & Celestion IR rigs with 3-band EQ, Ambience, and Ch A/B switching. Place at end of chain for direct DAW or FRFR output.",
      "ir2_bypass",  0xff8fa3b8u, 0xff1e2229u },
    { PedalID::OD1,  "OD-1",  "OD-1 OverDrive",         "DRIVE",            "1977 Asymmetric Op-Amp Overdrive",
      "Original 1977 two-knob asymmetric silicon diode overdrive with signature 720 Hz mid-hump and warm even-order tube-like saturation.",
      "od1_bypass",  0xfff2cf43u, 0xff705a10u },
    { PedalID::SD1,  "SD-1",  "SD-1 Super OverDrive",   "DRIVE",            "Classic 3-Knob Asymmetric Drive",
      "Classic BOSS asymmetric overdrive adding an active Tone control to the OD-1 circuit for tight rhythm crunch and singing lead sustain.",
      "sd1_bypass",  0xfff4d44au, 0xff745d12u },
    { PedalID::SD1W,  "SD-1W",  "SD-1W Super OverDrive",  "DRIVE",            "Waza Craft Standard & Custom Drive",
      "All-discrete Waza Craft Super OverDrive with Standard (S) classic voicing and Custom (C) extended low-end, headroom, and rich gain.",
      "sd1w_bypass",  0xfff7da52u, 0xff7a6314u },
    { PedalID::IR200, "IR-200", "IR-200 Amp & IR Cabinet", "AMP & CAB",        "Dual IR Loader (8 Guitar + 3 Bass Amps)",
      "200-Series flagship Amp & Dual IR Cabinet simulator with 8 Guitar + 3 Bass amps, dual simultaneous Cab/WAV IR slots, 3-band EQ, and Room/Studio/Hall Ambience.",
      "ir200_bypass", 0xff282d35u, 0xff5a6678u },
    { PedalID::NAM,   "NAM-1",  "NAM-1 Neural Amp",        "AMP & CAB",        "Neural Amp Modeler (.nam Capture)",
      "Dedicated Neural Amp Modeler pedal with instant .nam capture switching, Input/Output gain, Noise Gate, 3-band EQ, and clickless bypass.",
      "nam_enabled",  0xff22d3eeu, 0xff0d3a46u }
}};

inline constexpr const PedalMetadata* getPedalMetadata(PedalID id) noexcept
{
    for (const auto& m : kPedalCatalog)
    {
        if (m.id == id)
            return &m;
    }
    return nullptr;
}

// Portuguese display label (UTF-8) for a catalog category. The catalog keeps the
// English keys because presets and layout code match on them.
inline constexpr const char* categoryDisplayName(const char* category) noexcept
{
    constexpr struct { const char* key; const char* label; } kMap[] = {
        { "UTILITY & PITCH", "UTILIT\xC3\x81RIOS E PITCH" },
        { "ACOUSTIC",        "VIOL\xC3\x83O" },
        { "BASS",            "BAIXO" },
        { "DYNAMICS",        "DIN\xC3\x82MICA" },
        { "DRIVE",           "DRIVE" },
        { "MODULATION",      "MODULA\xC3\x87\xC3\x83O" },
        { "DELAY & REVERB",  "DELAY E REVERB" },
        { "AMP & CAB",       "AMP E GABINETE" },
    };
    for (const auto& e : kMap)
    {
        const char* a = e.key;
        const char* b = category;
        while (*a != 0 && *a == *b) { ++a; ++b; }
        if (*a == 0 && *b == 0)
            return e.label;
    }
    return category;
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
