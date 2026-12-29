#include "SongPresets.h"

#include "../DSP/PedalID.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace BossBD2Sim::Presets
{

namespace
{

using PID    = BossBD2Sim::PedalID;
using Values = std::vector<std::pair<const char*, float>>;

struct Pedal
{
    PID id;
    const char* bypassId;
    Values values;
    bool on = true;
};

// ---- Pedal builders, in musical units ---------------------------------------------------------

float unit(float x) { return std::clamp(x, 0.0f, 1.0f); }

/** Inverse of an LFO curve hz = base + knob^power * span. */
float lfoKnob(float hz, float base, float span, float power)
{
    return unit(std::pow(std::max(0.0f, (hz - base) / span), 1.0f / power));
}

/** Mounted with its settings, but switched off: ready to stomp on for the solo. */
Pedal off(Pedal p) { p.on = false; return p; }

Pedal gate(float thresholdDb)
{
    return { PID::NS1X, "ns1x_bypass", { { "ns1x_threshold", thresholdDb }, { "ns1x_decay", 140.0f }, { "ns1x_damp", -48.0f } } };
}

Pedal comp(float amount, float attack = 0.45f)
{
    return { PID::CP1X, "cp1xBypass", { { "cp1xLevel", 0.55f }, { "cp1xAttack", attack }, { "cp1xRatio", 0.25f + 0.4f * amount }, { "cp1xComp", amount } } };
}

enum Preamp { SpaceEcho = 0, Natural = 1, Ce1Pre = 2 };
Pedal boost(Preamp mode, float gain, float level = 0.62f)
{
    return { PID::BP1W, "bp1wBypass", { { "bp1wMode", static_cast<float>(mode) }, { "bp1wGain", gain }, { "bp1wLevel", level } } };
}

Pedal blues(float gain, float tone, bool custom = false, float level = 0.56f)
{
    return { PID::BD2W, "bypass", { { "gain", gain }, { "tone", tone }, { "level", level }, { "wazaMode", custom ? 1.0f : 0.0f } } };
}

Pedal od1(float drive, float level = 0.62f)
{
    return { PID::OD1, "od1_bypass", { { "od1_drive", drive }, { "od1_level", level } } };
}

Pedal sd1(float drive, float tone, float level = 0.65f)
{
    return { PID::SD1, "sd1_bypass", { { "sd1_drive", drive }, { "sd1_tone", tone }, { "sd1_level", level } } };
}

Pedal sdc(float drive, float tone, float level = 0.62f)
{
    return { PID::SD1W, "sd1w_bypass", { { "sd1w_mode", 1.0f }, { "sd1w_drive", drive }, { "sd1w_tone", tone }, { "sd1w_level", level } } };
}

Pedal px1(int model, float p1, float p2, float p3)
{
    return { PID::PX1, "px1_bypass", { { "px1_model", static_cast<float>(model) }, { "px1_p1", p1 }, { "px1_p2", p2 }, { "px1_p3", p3 } } };
}

Pedal ds1(float dist, float tone, float level = 0.55f)          { return px1(8, tone, level, dist); }
Pedal phaser(float hz, float depth, float res = 0.25f)          { return px1(1, lfoKnob(hz, 0.12f, 6.5f, 1.7f), depth, res); }
Pedal flanger(float hz, float depth, float manual = 0.40f)      { return px1(2, manual, depth, lfoKnob(hz, 0.08f, 5.5f, 1.8f)); }
Pedal tremolo(float hz, float depth)                            { return px1(4, lfoKnob(hz, 0.6f, 11.5f, 1.6f), depth, 0.0f); }
Pedal touchWah(float sens, float peak)                          { return px1(6, sens, peak, 0.0f); }

Pedal chorus(float hz, float depth, int mode = 0)
{
    return { PID::CE2W, "ce2wBypass", { { "ce2wMode", static_cast<float>(mode) }, { "ce2wRate", unit(std::log(hz / 0.15f) / std::log(30.0f)) }, { "ce2wDepth", depth } } };
}

Pedal dimension(int button)
{
    return { PID::DC2W, "dc2w_bypass", { { "dc2w_mode", 1.0f }, { "dc2w_button", static_cast<float>(button - 1) } } };
}

Pedal rotary(bool fast, float drive = 0.15f, float level = 0.58f)
{
    return { PID::RT2, "rt2_bypass", { { "rt2_mode", 1.0f }, { "rt2_speed", fast ? 1.0f : 0.0f }, { "rt2_drive", drive }, { "rt2_level", level }, { "rt2_slow", 0.45f }, { "rt2_fast", 0.45f } } };
}

Pedal echo(float ms, float mix, float feedback)
{
    return { PID::DM2W, "dm2wBypass", { { "dm2wMode", 1.0f }, { "dm2wRepeatRate", unit((ms - 20.0f) / 780.0f) }, { "dm2wEcho", mix }, { "dm2wIntensity", feedback } } };
}

enum Space { Room = 0, Hall = 1, Plate = 2, Spring = 3 };
Pedal reverb(Space mode, float mix, float time)
{
    return { PID::RV6, "rv6_bypass", { { "rv6_mode", static_cast<float>(mode) }, { "rv6_e_level", mix }, { "rv6_time", time }, { "rv6_tone", 0.55f } } };
}

/** Graphic EQ in dB: 100, 200, 400, 800, 1.6k, 3.2k, 6.4k and output. */
Pedal eq(float b100, float b200, float b400, float b800, float b1600, float b3200, float b6400, float level = 0.0f)
{
    const auto k = [](float db) { return unit(0.5f + db / 30.0f); };
    return { PID::GE7, "ge7_bypass", { { "ge7_b100", k(b100) }, { "ge7_b200", k(b200) }, { "ge7_b400", k(b400) }, { "ge7_b800", k(b800) },
                                       { "ge7_b1600", k(b1600) }, { "ge7_b3200", k(b3200) }, { "ge7_b6400", k(b6400) }, { "ge7_level", k(level) } } };
}

/** Wah pedal parked at mid travel: a fixed resonant mid peak. */
Pedal cockedWah() { return eq(-8.0f, -5.0f, 0.0f, 7.0f, 9.0f, 0.0f, -8.0f); }

Pedal octaveDown(float direct, float oct1, float oct2 = 0.0f)
{
    return { PID::OC2, "oc2_bypass", { { "oc2_direct_level", direct }, { "oc2_oct1_level", oct1 }, { "oc2_oct2_level", oct2 } } };
}

/** shiftIndex: 0..6 = 1..7 semitones, 7..9 = 1..3 octaves. */
Pedal pitch(int shiftIndex, bool up, float balance)
{
    return { PID::XS1, "xs1_bypass", { { "xs1_shift", static_cast<float>(shiftIndex) }, { "xs1_direction", up ? 2.0f : 0.0f }, { "xs1_balance", balance } } };
}

enum Amp
{
    // IR-200 amps, each with the cabinet it is usually heard through
    Natural1, Jazz120, Twin, VoxAc30, Bassman, Plexi, PlexiHot, Uber,
    // IR-2 amps
    TweedSmall, Crunch, Jcm800, HighGain, Soldano, BrownSound, ModdedBrit, Rectifier
};

Pedal amp(Amp model, float gain, float bass, float mid, float treble, float ambience = 0.18f)
{
    if (model <= Uber)
    {
        static constexpr float kType[]  = { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 6.0f, 6.0f, 7.0f };
        static constexpr float kCabA[]  = { 8.0f, 18.0f, 34.0f, 146.0f, 58.0f, 151.0f, 149.0f, 153.0f };
        return { PID::IR200, "ir200_bypass", { { "ir200_amp_type", kType[model] }, { "ir200_cab_a", kCabA[model] }, { "ir200_cab_b", kCabA[model] },
                                               { "ir200_gain", gain }, { "ir200_bass", bass }, { "ir200_middle", mid }, { "ir200_treble", treble }, { "ir200_ambience", ambience } } };
    }
    static constexpr float kType[] = { 2.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f };
    return { PID::IR2, "ir2_bypass", { { "ir2_type", kType[model - TweedSmall] }, { "ir2_gain", gain }, { "ir2_bass", bass },
                                       { "ir2_middle", mid }, { "ir2_treble", treble }, { "ir2_ambience", ambience } } };
}

/** Lays the pedals out left to right, with the tuner first when there is a free slot. */
Values rig(std::initializer_list<Pedal> pedals)
{
    Values out;
    int slot = 0, pxSlot = -1, bdSlot = -1;
    const auto place = [&](PID id)
    {
        if (id == PID::PX1)  pxSlot = slot;
        if (id == PID::BD2W) bdSlot = slot;
        out.push_back({ BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(slot++)], static_cast<float>(static_cast<int>(id)) });
    };

    if (pedals.size() < static_cast<std::size_t>(BossBD2Sim::kNumModularSlots))
        place(PID::TU3W);
    for (const auto& p : pedals)
    {
        if (slot >= BossBD2Sim::kNumModularSlots)
            break;
        place(p.id);
        out.insert(out.end(), p.values.begin(), p.values.end());
        out.push_back({ p.bypassId, p.on ? 0.0f : 1.0f });
    }
    while (slot < BossBD2Sim::kNumModularSlots)
        place(PID::Empty);

    if (pxSlot >= 0 && bdSlot >= 0)
        out.push_back({ "px1_position", pxSlot < bdSlot ? 0.0f : 1.0f });
    return out;
}

constexpr const char* kGwTone   = "Guitar World, série sobre os segredos do timbre (ajustes publicados)";
constexpr const char* kGwFx     = "Guitar World, 50 maiores momentos de efeitos";
constexpr const char* kGwRock   = "Guitar World, 25 maiores timbres do rock clássico";
constexpr const char* kGwMetal  = "Guitar World, 25 maiores timbres do metal";
constexpr const char* kMrTones  = "MusicRadar, 25 maiores timbres de guitarra";
constexpr const char* kGilmour  = "Gilmourish.com, ajustes de The Wall";
constexpr const char* kGround   = "GroundGuitar, análise do disco";

} // namespace

const std::vector<SongPreset>& getSongPresets()
{
    static const std::vector<SongPreset> songs {
#include "SongPresetList.inc"
    };
    return songs;
}

} // namespace BossBD2Sim::Presets
