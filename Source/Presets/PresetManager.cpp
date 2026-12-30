#include "PresetManager.h"
#include "../DSP/ExtraPedalSpecs.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace BossBD2Sim::Presets
{

namespace
{

constexpr int kAllChainIdx = 26;

struct DefaultParamEntry
{
    const char* id;
    float neutralValue;
};

constexpr std::array<DefaultParamEntry, 214> kBaseParamDefaults {{
    // BD-2w + Global (9)
    { "gain",             0.5f },
    { "tone",             0.5f },
    { "level",            0.5f },
    { "inputTrim",        0.0f },
    { "outputGain",       0.0f },
    { "bypass",           1.0f },
    { "wazaMode",         0.0f },
    { "oversamplingMode", 2.0f },
    { "pedalRouting",     static_cast<float>(kAllChainIdx) },

    // XS-1 (5)
    { "xs1_balance",      0.5f },
    { "xs1_shift",        7.0f },
    { "xs1_direction",    0.0f },
    { "xs1_switch_mode",  0.0f },
    { "xs1_bypass",       1.0f },

    // PX-1 (6)
    { "px1_model",        0.0f },
    { "px1_p1",           0.5f },
    { "px1_p2",           0.5f },
    { "px1_p3",           0.5f },
    { "px1_position",     1.0f },
    { "px1_bypass",       1.0f },

    // TU-3W (5)
    { "tu3wBypass",       1.0f },
    { "tu3wDisplayMode",  0.0f },
    { "tu3wTuningMode",   0.0f },
    { "tu3wRefPitch",     440.0f },
    { "tu3wHighBright",   0.0f },

    // BP-1W (4)
    { "bp1wLevel",        0.5f },
    { "bp1wGain",         0.5f },
    { "bp1wMode",         1.0f },
    { "bp1wBypass",       1.0f },

    // CP-1X (5)
    { "cp1xLevel",        0.5f },
    { "cp1xAttack",       0.5f },
    { "cp1xRatio",        0.5f },
    { "cp1xComp",         0.5f },
    { "cp1xBypass",       1.0f },

    // CE-2w (4)
    { "ce2wRate",         0.5f },
    { "ce2wDepth",        0.5f },
    { "ce2wMode",         0.0f },
    { "ce2wBypass",       1.0f },

    // DM-2w (5)
    { "dm2wRepeatRate",   0.5f },
    { "dm2wEcho",         0.5f },
    { "dm2wIntensity",    0.35f },
    { "dm2wMode",         0.0f },
    { "dm2wBypass",       1.0f },

    // DC-2W (3)
    { "dc2w_mode",        0.0f },
    { "dc2w_button",      0.0f },
    { "dc2w_bypass",      1.0f },

    // MO-2 (5)
    { "mo2_balance",      0.5f },
    { "mo2_tone",         0.5f },
    { "mo2_detune",       0.45f },
    { "mo2_mode",         1.0f },
    { "mo2_bypass",       1.0f },

    // RT-2 (7)
    { "rt2_level",        0.5f },
    { "rt2_drive",        0.25f },
    { "rt2_slow",         0.35f },
    { "rt2_fast",         0.65f },
    { "rt2_mode",         0.0f },
    { "rt2_speed",        0.0f },
    { "rt2_bypass",       1.0f },

    // RV-6 (5)
    { "rv6_e_level",      0.38f },
    { "rv6_tone",         0.55f },
    { "rv6_time",         0.48f },
    { "rv6_mode",         1.0f },
    { "rv6_bypass",       1.0f },

    // AC-2 (5)
    { "ac2_level",        0.55f },
    { "ac2_top",          0.55f },
    { "ac2_body",         0.55f },
    { "ac2_mode",         0.0f },
    { "ac2_bypass",       1.0f },

    // BC-1X (5)
    { "bc1x_level",       0.55f },
    { "bc1x_release",     0.45f },
    { "bc1x_ratio",       0.45f },
    { "bc1x_threshold",   0.50f },
    { "bc1x_bypass",      1.0f },

    // BB-1X (6)
    { "bb1x_level",       0.55f },
    { "bb1x_blend",       0.55f },
    { "bb1x_low",         0.50f },
    { "bb1x_high",        0.50f },
    { "bb1x_drive",       0.45f },
    { "bb1x_bypass",      1.0f },

    // OC-2 (4)
    { "oc2_direct_level", 0.70f },
    { "oc2_oct1_level",   0.65f },
    { "oc2_oct2_level",   0.35f },
    { "oc2_bypass",       1.0f },

    // GEB-7 (9)
    { "geb7_b50",         0.50f },
    { "geb7_b120",        0.50f },
    { "geb7_b400",        0.50f },
    { "geb7_b500",        0.50f },
    { "geb7_b800",        0.50f },
    { "geb7_b4500",       0.50f },
    { "geb7_b10000",      0.50f },
    { "geb7_level",       0.50f },
    { "geb7_bypass",      1.0f },

    // NS-1X (6) + GE-7 (9)
    { "ns1x_threshold",   -45.0f },
    { "ns1x_decay",       200.0f },
    { "ns1x_damp",        -30.0f },
    { "ns1x_mode",        0.0f },
    { "ns1x_key_source",  1.0f },
    { "ns1x_bypass",      1.0f },
    { "ge7_b100",         0.50f },
    { "ge7_b200",         0.50f },
    { "ge7_b400",         0.50f },
    { "ge7_b800",         0.50f },
    { "ge7_b1600",        0.50f },
    { "ge7_b3200",        0.50f },
    { "ge7_b6400",        0.50f },
    { "ge7_level",        0.50f },
    { "ge7_bypass",       1.0f },

    // CEB-3 (5)
    { "ceb3_e_level",     0.55f },
    { "ceb3_low_filter",  0.35f },
    { "ceb3_rate",        0.38f },
    { "ceb3_depth",       0.55f },
    { "ceb3_bypass",      1.0f },

    // IR-2 (9)
    { "ir2_type",         5.0f },
    { "ir2_gain",         0.50f },
    { "ir2_level",        0.55f },
    { "ir2_bass",         0.50f },
    { "ir2_middle",       0.50f },
    { "ir2_treble",       0.50f },
    { "ir2_ambience",     0.25f },
    { "ir2_channel",      0.0f },
    { "ir2_bypass",       1.0f },

    // OD-1 (3), SD-1 (4), SD-1W (5)
    { "od1_level",        0.55f },
    { "od1_drive",        0.50f },
    { "od1_bypass",       1.0f },
    { "sd1_level",        0.55f },
    { "sd1_tone",         0.50f },
    { "sd1_drive",        0.50f },
    { "sd1_bypass",       1.0f },
    { "sd1w_level",       0.55f },
    { "sd1w_tone",        0.50f },
    { "sd1w_drive",       0.50f },
    { "sd1w_mode",        0.0f },
    { "sd1w_bypass",      1.0f },

    // IR-200 Amp & Dual IR Cabinet (12)
    { "ir200_amp_type",   4.0f },
    { "ir200_gain",       0.50f },
    { "ir200_level",      0.55f },
    { "ir200_bass",       0.50f },
    { "ir200_middle",     0.50f },
    { "ir200_treble",     0.50f },
    { "ir200_ambience",   0.22f },
    { "ir200_amb_type",   0.0f },
    { "ir200_cab_a",      148.0f },
    { "ir200_cab_b",      0.0f },
    { "ir200_ir_mix",     0.35f },
    { "ir200_out_mode",   0.0f },
    { "ir200_bypass",     1.0f },

    // AMP & CAB + FX LOOP (44) - amp/cab OFF by default so legacy projects keep their sound
    { "amp_enabled",           0.0f },
    { "amp_model",             0.0f },
    { "amp_voicing",           0.0f },
    { "amp_variation",         0.0f },
    { "amp_bloom",             0.0f },
    { "amp_bright",            0.0f },
    { "amp_gain",              0.45f },
    { "amp_volume",            0.70f },
    { "amp_bass",              0.50f },
    { "amp_mid",               0.50f },
    { "amp_treble",            0.55f },
    { "amp_contour",           0.0f },
    { "amp_resonance",         0.50f },
    { "amp_presence",          0.50f },
    { "amp_master",            0.70f },
    { "amp_power_control",     3.0f },
    { "amp_cab_resonance",     0.0f },
    { "amp_fx_booster_on",     0.0f },
    { "amp_fx_booster_val",    0.45f },
    { "amp_fx_mod_on",         0.0f },
    { "amp_fx_mod_val",        0.45f },
    { "amp_fx_fx_on",          0.0f },
    { "amp_fx_fx_val",         0.45f },
    { "amp_fx_delay_on",       0.0f },
    { "amp_fx_delay_val",      0.35f },
    { "amp_fx_tap_ms",         420.0f },
    { "amp_fx_reverb_on",      0.0f },
    { "amp_fx_reverb_val",     0.35f },
    { "amp_solo_on",           0.0f },
    { "amp_solo_level",        0.50f },
    { "amp_solo_delay",        0.30f },
    { "amp_solo_tap_ms",       360.0f },
    { "amp_line_out_on",       0.0f },
    { "amp_line_out_air_feel", 1.0f },
    { "amp_global_eq_on",      0.0f },
    { "amp_tone_setting",      0.0f },
    { "amp_air_feel",          1.0f },
    { "amp_ac_resonance",      0.50f },
    { "amp_anti_feedback",     0.00f },
    { "amp_bass_type",         1.0f },
    { "amp_bass_shape",        0.0f },
    { "amp_bass_blend",        0.25f },
    { "amp_bass_hi_mid",       0.50f },
    { "cab_enabled",           0.0f },
    { "cab_model",             0.0f },
    { "cab_low_cut",           80.0f },
    { "cab_high_cut",          11000.0f },
    { "fx_loop_mode",          0.0f },

    // NAM-1 Neural Amp Modeler (9) + Global Pro Edit (3) — always reset cleanly on preset load
    { "nam_enabled",        0.0f },
    { "nam_input_db",       0.0f },
    { "nam_output_db",      0.0f },
    { "nam_gate_enabled",   0.0f },
    { "nam_gate_threshold", -80.0f },
    { "nam_eq_enabled",     0.0f },
    { "nam_bass",           5.0f },
    { "nam_mid",            5.0f },
    { "nam_treble",         5.0f },
    { "global_stereo_mode", 0.0f },
    { "tempo_sync_enabled", 0.0f },
    { "tempo_sync_subdiv",  0.0f },

    // Modular Board 8 Slots (8) — default: TU3W, CP1X, BP1W, BD2W, PX1, CE2W, RT2, DM2W
    { "slot_0_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[0])) },
    { "slot_1_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[1])) },
    { "slot_2_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[2])) },
    { "slot_3_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[3])) },
    { "slot_4_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[4])) },
    { "slot_5_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[5])) },
    { "slot_6_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[6])) },
    { "slot_7_id", static_cast<float>(static_cast<int>(BossBD2Sim::kDefaultModularSlots[7])) }
}};

/** Every stored parameter with its neutral value: the table above plus the table-driven pedals. */
const std::vector<DefaultParamEntry>& allParamDefaults()
{
    static const std::vector<DefaultParamEntry> all = []
    {
        std::vector<DefaultParamEntry> v(kBaseParamDefaults.begin(), kBaseParamDefaults.end());
        for (const auto& spec : BossBD2Sim::kExtraPedals)
        {
            for (int i = 0; i < spec.numParams; ++i)
            {
                const auto& q = spec.params[static_cast<std::size_t>(i)];
                if (q.kind != BossBD2Sim::ExtraParamKind::Button)
                    v.push_back({ q.id, q.def });
            }
            v.push_back({ spec.bypassId, 1.0f });
        }
        return v;
    }();
    return all;
}

const std::vector<std::pair<const char*, float>>& getFactoryPresetOverrides(int factoryIndex)
{
    using Pair = std::pair<const char*, float>;
    using PID  = BossBD2Sim::PedalID;

    auto slotVal = [](PID id) noexcept -> float { return static_cast<float>(static_cast<int>(id)); };

    static const std::array<std::vector<Pair>, 38> kPresets {{
        // 0: Init (Clean Board) — Classic 8 slots (no XS-1 -> <0.2 ms), all bypassed
        {},

        // 1: Studio Clean Comp (CP-1X + BP-1W NAT + DC-2W Mode 1 + IR-2 Twin at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::BD2W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DC2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.55f }, { "cp1xAttack", 0.45f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.45f },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 1.0f }, { "bp1wLevel", 0.58f }, { "bp1wGain", 0.32f },
            { "dc2w_bypass", 0.0f }, { "dc2w_mode", 0.0f }, { "dc2w_button", 0.0f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 1.0f }, { "ir2_gain", 0.28f }, { "ir2_level", 0.56f },
            { "ir2_bass", 0.52f }, { "ir2_middle", 0.48f }, { "ir2_treble", 0.58f }, { "ir2_ambience", 0.24f }
        },

        // 2: Boutique Edge (BP-1W RE + soft BD-2w; OD-1 & IR-2 mounted ready to stomp; 2 active pedals)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::OD1) },
            { "slot_4_id", slotVal(PID::BD2W) }, { "slot_5_id", slotVal(PID::CE2W) },
            { "slot_6_id", slotVal(PID::DM2W) }, { "slot_7_id", slotVal(PID::IR2) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 0.0f }, { "bp1wLevel", 0.56f }, { "bp1wGain", 0.48f },
            { "bypass", 0.0f }, { "wazaMode", 0.0f }, { "gain", 0.28f }, { "tone", 0.54f }, { "level", 0.56f }
        },

        // 3: Classic Blues (CP-1X + BD-2w + DM-2w + IR-2 Tweed at chain end; OD-1 mounted ready to stack)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::OD1) },  { "slot_3_id", slotVal(PID::BD2W) },
            { "slot_4_id", slotVal(PID::GE7) },  { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.52f }, { "cp1xAttack", 0.50f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.38f },
            { "bypass", 0.0f }, { "wazaMode", 0.0f }, { "gain", 0.48f }, { "tone", 0.52f }, { "level", 0.54f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 0.0f }, { "dm2wRepeatRate", 0.42f }, { "dm2wEcho", 0.35f }, { "dm2wIntensity", 0.32f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 2.0f }, { "ir2_gain", 0.36f }, { "ir2_level", 0.55f },
            { "ir2_bass", 0.52f }, { "ir2_middle", 0.54f }, { "ir2_treble", 0.54f }, { "ir2_ambience", 0.22f }
        },

        // 4: Waza Lead Stack (BP-1W CE + SD-1W Custom + BD-2w Custom + DM-2w + IR-200 Marshall 1959 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::SD1W) },
            { "slot_4_id", slotVal(PID::BD2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 2.0f }, { "bp1wLevel", 0.58f }, { "bp1wGain", 0.50f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.62f }, { "sd1w_tone", 0.56f }, { "sd1w_drive", 0.48f },
            { "bypass", 0.0f }, { "wazaMode", 1.0f }, { "gain", 0.54f }, { "tone", 0.54f }, { "level", 0.52f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.55f }, { "dm2wEcho", 0.40f }, { "dm2wIntensity", 0.38f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 6.0f }, { "ir200_gain", 0.56f }, { "ir200_level", 0.54f },
            { "ir200_bass", 0.48f }, { "ir200_middle", 0.62f }, { "ir200_treble", 0.56f },
            { "ir200_ambience", 0.22f }, { "ir200_cab_a", 151.0f }, { "ir200_cab_b", 151.0f }
        },

        // 5: Vintage '77 OD-1 Crunch (BP-1W RE + OD-1 + DM-2w Custom + IR-2 Brit at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::OD1) },
            { "slot_4_id", slotVal(PID::GE7) },  { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 0.0f }, { "bp1wLevel", 0.58f }, { "bp1wGain", 0.56f },
            { "od1_bypass", 0.0f }, { "od1_level", 0.60f }, { "od1_drive", 0.62f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.48f }, { "dm2wEcho", 0.36f }, { "dm2wIntensity", 0.34f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 5.0f }, { "ir2_gain", 0.48f }, { "ir2_level", 0.55f },
            { "ir2_bass", 0.50f }, { "ir2_middle", 0.58f }, { "ir2_treble", 0.54f }, { "ir2_ambience", 0.20f }
        },

        // 6: 80s Dimension Clean (CP-1X + DC-2W SDD-320 + DM-2w + IR-200 JC-120 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::DC2W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.45f }, { "cp1xRatio", 0.40f }, { "cp1xComp", 0.48f },
            { "dc2w_bypass", 0.0f }, { "dc2w_mode", 1.0f }, { "dc2w_button", 2.0f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.52f }, { "dm2wEcho", 0.36f }, { "dm2wIntensity", 0.34f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 1.0f }, { "ir200_gain", 0.34f }, { "ir200_level", 0.56f },
            { "ir200_bass", 0.50f }, { "ir200_middle", 0.46f }, { "ir200_treble", 0.60f },
            { "ir200_ambience", 0.24f }, { "ir200_cab_a", 18.0f }, { "ir200_cab_b", 18.0f }
        },

        // 7: Classic CE-1 Chorus (CE-2w CE-1 + DM-2w + IR-2 Clean at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::OD1) },  { "slot_3_id", slotVal(PID::CE2W) },
            { "slot_4_id", slotVal(PID::DC2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "ce2wBypass", 0.0f }, { "ce2wMode", 1.0f }, { "ce2wRate", 0.36f }, { "ce2wDepth", 0.64f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 0.0f }, { "dm2wRepeatRate", 0.44f }, { "dm2wEcho", 0.34f }, { "dm2wIntensity", 0.30f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 0.0f }, { "ir2_gain", 0.30f }, { "ir2_level", 0.56f },
            { "ir2_bass", 0.50f }, { "ir2_middle", 0.50f }, { "ir2_treble", 0.56f }, { "ir2_ambience", 0.22f }
        },

        // 8: Leslie Slow Swirl (BP-1W + RT-2 Mode I Slow + IR-2 Tweed at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::OD1) },
            { "slot_4_id", slotVal(PID::RT2) },  { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 1.0f }, { "bp1wLevel", 0.56f }, { "bp1wGain", 0.38f },
            { "rt2_bypass", 0.0f }, { "rt2_mode", 0.0f }, { "rt2_speed", 0.0f }, { "rt2_level", 0.58f }, { "rt2_drive", 0.28f }, { "rt2_slow", 0.38f }, { "rt2_fast", 0.65f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 2.0f }, { "ir2_gain", 0.34f }, { "ir2_level", 0.55f },
            { "ir2_bass", 0.52f }, { "ir2_middle", 0.52f }, { "ir2_treble", 0.54f }, { "ir2_ambience", 0.22f }
        },

        // 9: Rotary Drive Solo (SD-1 + BD-2w + RT-2 Mode II Fast + DM-2w + IR-2 Crunch at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::SD1) },  { "slot_3_id", slotVal(PID::BD2W) },
            { "slot_4_id", slotVal(PID::RT2) },  { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "sd1_bypass", 0.0f }, { "sd1_level", 0.58f }, { "sd1_tone", 0.54f }, { "sd1_drive", 0.44f },
            { "bypass", 0.0f }, { "wazaMode", 1.0f }, { "gain", 0.48f }, { "tone", 0.52f }, { "level", 0.54f },
            { "rt2_bypass", 0.0f }, { "rt2_mode", 1.0f }, { "rt2_speed", 1.0f }, { "rt2_level", 0.56f }, { "rt2_drive", 0.52f }, { "rt2_slow", 0.35f }, { "rt2_fast", 0.68f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.48f }, { "dm2wEcho", 0.34f }, { "dm2wIntensity", 0.32f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 4.0f }, { "ir2_gain", 0.44f }, { "ir2_level", 0.54f },
            { "ir2_bass", 0.50f }, { "ir2_middle", 0.56f }, { "ir2_treble", 0.54f }, { "ir2_ambience", 0.20f }
        },

        // 10: Eb Half-Step Drop (XS-1 Down 1 ST + SD-1W + IR-200 Marshall 1959 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::XS1) },
            { "slot_2_id", slotVal(PID::NS1X) }, { "slot_3_id", slotVal(PID::SD1W) },
            { "slot_4_id", slotVal(PID::BD2W) }, { "slot_5_id", slotVal(PID::GE7) },
            { "slot_6_id", slotVal(PID::DM2W) }, { "slot_7_id", slotVal(PID::IR200) },
            { "xs1_bypass", 0.0f }, { "xs1_balance", 1.0f }, { "xs1_shift", 0.0f }, { "xs1_direction", 0.0f }, { "xs1_switch_mode", 0.0f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.62f }, { "sd1w_tone", 0.56f }, { "sd1w_drive", 0.55f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 6.0f }, { "ir200_gain", 0.58f }, { "ir200_level", 0.54f },
            { "ir200_bass", 0.50f }, { "ir200_middle", 0.58f }, { "ir200_treble", 0.56f },
            { "ir200_ambience", 0.18f }, { "ir200_cab_a", 151.0f }, { "ir200_cab_b", 151.0f }
        },

        // 11: 12-String Shimmer (XS-1 Up 1 OCT + CP-1X + CE-2w + IR-2 Diamond at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::XS1) },
            { "slot_2_id", slotVal(PID::CP1X) }, { "slot_3_id", slotVal(PID::BP1W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "xs1_bypass", 0.0f }, { "xs1_balance", 0.42f }, { "xs1_shift", 7.0f }, { "xs1_direction", 2.0f }, { "xs1_switch_mode", 0.0f },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.42f }, { "cp1xRatio", 0.38f }, { "cp1xComp", 0.45f },
            { "ce2wBypass", 0.0f }, { "ce2wMode", 0.0f }, { "ce2wRate", 0.34f }, { "ce2wDepth", 0.56f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 3.0f }, { "ir2_gain", 0.30f }, { "ir2_level", 0.55f },
            { "ir2_bass", 0.48f }, { "ir2_middle", 0.52f }, { "ir2_treble", 0.62f }, { "ir2_ambience", 0.26f }
        },

        // 12: Sub-Octave Blues (XS-1 Down 1 OCT + BD-2w + DM-2w + IR-2 Tweed at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::XS1) },
            { "slot_2_id", slotVal(PID::CP1X) }, { "slot_3_id", slotVal(PID::OD1) },
            { "slot_4_id", slotVal(PID::BD2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "xs1_bypass", 0.0f }, { "xs1_balance", 0.48f }, { "xs1_shift", 7.0f }, { "xs1_direction", 0.0f }, { "xs1_switch_mode", 0.0f },
            { "bypass", 0.0f }, { "wazaMode", 0.0f }, { "gain", 0.54f }, { "tone", 0.50f }, { "level", 0.54f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 0.0f }, { "dm2wRepeatRate", 0.40f }, { "dm2wEcho", 0.32f }, { "dm2wIntensity", 0.30f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 2.0f }, { "ir2_gain", 0.38f }, { "ir2_level", 0.54f },
            { "ir2_bass", 0.54f }, { "ir2_middle", 0.52f }, { "ir2_treble", 0.52f }, { "ir2_ambience", 0.20f }
        },

        // 13: Organ Overtone Pad (MO-2 Mode 3 + DC-2W + RT-2 + DM-2w + IR-2 Clean at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::MO2) },
            { "slot_2_id", slotVal(PID::CP1X) }, { "slot_3_id", slotVal(PID::BP1W) },
            { "slot_4_id", slotVal(PID::DC2W) }, { "slot_5_id", slotVal(PID::RT2) },
            { "slot_6_id", slotVal(PID::DM2W) }, { "slot_7_id", slotVal(PID::IR2) },
            { "mo2_bypass", 0.0f }, { "mo2_mode", 2.0f }, { "mo2_balance", 0.62f }, { "mo2_tone", 0.56f }, { "mo2_detune", 0.58f },
            { "dc2w_bypass", 0.0f }, { "dc2w_mode", 1.0f }, { "dc2w_button", 3.0f },
            { "rt2_bypass", 0.0f }, { "rt2_mode", 0.0f }, { "rt2_speed", 0.0f }, { "rt2_level", 0.56f }, { "rt2_drive", 0.22f }, { "rt2_slow", 0.42f }, { "rt2_fast", 0.68f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.58f }, { "dm2wEcho", 0.46f }, { "dm2wIntensity", 0.44f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 0.0f }, { "ir2_gain", 0.26f }, { "ir2_level", 0.55f },
            { "ir2_bass", 0.50f }, { "ir2_middle", 0.50f }, { "ir2_treble", 0.54f }, { "ir2_ambience", 0.28f }
        },

        // 14: Studio Room Blues (BP-1W NAT + BD-2w + RV-6 Room + IR-2 Twin at chain end; SD-1 mounted)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::SD1) },
            { "slot_4_id", slotVal(PID::BD2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 1.0f }, { "bp1wLevel", 0.54f }, { "bp1wGain", 0.36f },
            { "bypass", 0.0f }, { "wazaMode", 0.0f }, { "gain", 0.46f }, { "tone", 0.52f }, { "level", 0.54f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 0.0f }, { "rv6_e_level", 0.34f }, { "rv6_tone", 0.58f }, { "rv6_time", 0.36f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 1.0f }, { "ir2_gain", 0.32f }, { "ir2_level", 0.55f },
            { "ir2_bass", 0.52f }, { "ir2_middle", 0.50f }, { "ir2_treble", 0.56f }, { "ir2_ambience", 0.16f }
        },

        // 15: Cathedral Hall Clean (CP-1X + DC-2W + RV-6 Hall, com MO-2 e RT-2 montados no board, sem XS-1)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::MO2) },  { "slot_3_id", slotVal(PID::BP1W) },
            { "slot_4_id", slotVal(PID::DC2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RT2) },  { "slot_7_id", slotVal(PID::RV6) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.45f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.42f },
            { "dc2w_bypass", 0.0f }, { "dc2w_mode", 0.0f }, { "dc2w_button", 0.0f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.46f }, { "rv6_tone", 0.60f }, { "rv6_time", 0.62f }
        },

        // 16: Vintage Spring Surf (BP-1W RE + RV-6 Spring + IR-2 Twin Reverb at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::OD1) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 0.0f }, { "bp1wLevel", 0.56f }, { "bp1wGain", 0.40f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 3.0f }, { "rv6_e_level", 0.48f }, { "rv6_tone", 0.64f }, { "rv6_time", 0.45f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 1.0f }, { "ir2_gain", 0.30f }, { "ir2_level", 0.56f },
            { "ir2_bass", 0.48f }, { "ir2_middle", 0.46f }, { "ir2_treble", 0.64f }, { "ir2_ambience", 0.14f }
        },

        // 17: Celestial Shimmer Pad (CP-1X + DC-2W + DM-2w Custom + RV-6 Shimmer + IR-200 Clean Nat at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::MO2) },  { "slot_3_id", slotVal(PID::DC2W) },
            { "slot_4_id", slotVal(PID::DM2W) }, { "slot_5_id", slotVal(PID::RV6) },
            { "slot_6_id", slotVal(PID::GE7) },  { "slot_7_id", slotVal(PID::IR200) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.46f }, { "cp1xRatio", 0.38f }, { "cp1xComp", 0.46f },
            { "dc2w_bypass", 0.0f }, { "dc2w_mode", 1.0f }, { "dc2w_button", 2.0f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.58f }, { "dm2wEcho", 0.42f }, { "dm2wIntensity", 0.44f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 4.0f }, { "rv6_e_level", 0.52f }, { "rv6_tone", 0.58f }, { "rv6_time", 0.72f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 0.0f }, { "ir200_gain", 0.28f }, { "ir200_level", 0.55f },
            { "ir200_bass", 0.50f }, { "ir200_middle", 0.50f }, { "ir200_treble", 0.58f },
            { "ir200_ambience", 0.20f }, { "ir200_cab_a", 8.0f }, { "ir200_cab_b", 8.0f }
        },

        // 18: Studio Clean Twin (IR-200 Fender Twin + 2x12 Jensen C-12K at chain end + CP-1X + BD-2w leve + RV-6 Room)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::OD1) },  { "slot_3_id", slotVal(PID::BD2W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.52f }, { "cp1xAttack", 0.48f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.40f },
            { "bypass", 0.0f }, { "wazaMode", 0.0f }, { "gain", 0.20f }, { "tone", 0.50f }, { "level", 0.52f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 0.0f }, { "rv6_e_level", 0.28f }, { "rv6_tone", 0.55f }, { "rv6_time", 0.30f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 2.0f }, { "ir200_gain", 0.34f }, { "ir200_level", 0.56f },
            { "ir200_bass", 0.54f }, { "ir200_middle", 0.48f }, { "ir200_treble", 0.58f },
            { "ir200_ambience", 0.22f }, { "ir200_cab_a", 34.0f }, { "ir200_cab_b", 34.0f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }, { "fx_loop_mode", 0.0f }
        },

        // 19: Katana Crunch FX Loop (SD-1W + BP-1W in Row 1; CE-2w + DM-2w + RV-6 in Row 2 FX LOOP; Katana Crunch + BLOOM)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::BP1W) },
            { "slot_2_id", slotVal(PID::SD1W) }, { "slot_3_id", slotVal(PID::GE7) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 1.0f }, { "bp1wLevel", 0.58f }, { "bp1wGain", 0.42f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.58f }, { "sd1w_tone", 0.54f }, { "sd1w_drive", 0.32f },
            { "ce2wBypass", 0.0f }, { "ce2wMode", 0.0f }, { "ce2wRate", 0.30f }, { "ce2wDepth", 0.45f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 0.0f }, { "dm2wRepeatRate", 0.42f }, { "dm2wEcho", 0.30f }, { "dm2wIntensity", 0.30f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.30f }, { "rv6_tone", 0.55f }, { "rv6_time", 0.45f },
            { "amp_enabled", 1.0f }, { "amp_model", 0.0f }, { "amp_voicing", 2.0f },
            { "amp_bloom", 1.0f }, { "amp_variation", 0.0f }, { "amp_volume", 0.72f },
            { "amp_gain", 0.55f }, { "amp_bass", 0.52f }, { "amp_mid", 0.58f }, { "amp_treble", 0.56f },
            { "amp_resonance", 0.54f }, { "amp_presence", 0.50f }, { "amp_master", 0.68f },
            { "amp_power_control", 3.0f }, { "amp_cab_resonance", 0.0f },
            { "cab_enabled", 1.0f }, { "cab_model", 2.0f }, { "fx_loop_mode", 1.0f }
        },

        // 20: Brown Sound Lead (NS-1X + SD-1W Custom + DM-2w + RV-6 Hall + IR-2 Brown at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::SD1W) }, { "slot_3_id", slotVal(PID::GE7) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "ns1x_bypass", 0.0f }, { "ns1x_threshold", -52.0f }, { "ns1x_decay", 140.0f }, { "ns1x_damp", -48.0f },
            { "ns1x_mode", 0.0f }, { "ns1x_key_source", 1.0f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.68f }, { "sd1w_tone", 0.58f }, { "sd1w_drive", 0.28f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.50f }, { "dm2wEcho", 0.35f }, { "dm2wIntensity", 0.38f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.36f }, { "rv6_tone", 0.52f }, { "rv6_time", 0.58f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 8.0f }, { "ir2_gain", 0.64f }, { "ir2_level", 0.54f },
            { "ir2_bass", 0.48f }, { "ir2_middle", 0.62f }, { "ir2_treble", 0.56f }, { "ir2_ambience", 0.22f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }, { "fx_loop_mode", 0.0f }
        },

        // 21: JC-120 80s Dimension (CP-1X + DC-2W + RV-6 Plate + IR-200 JC-120 2x12 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::GE7) },  { "slot_3_id", slotVal(PID::DC2W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.45f }, { "cp1xRatio", 0.40f }, { "cp1xComp", 0.46f },
            { "dc2w_bypass", 0.0f }, { "dc2w_mode", 1.0f }, { "dc2w_button", 2.0f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 2.0f }, { "rv6_e_level", 0.30f }, { "rv6_tone", 0.60f }, { "rv6_time", 0.40f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 1.0f }, { "ir200_gain", 0.38f }, { "ir200_level", 0.56f },
            { "ir200_bass", 0.50f }, { "ir200_middle", 0.45f }, { "ir200_treble", 0.60f },
            { "ir200_ambience", 0.22f }, { "ir200_cab_a", 18.0f }, { "ir200_cab_b", 18.0f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }, { "fx_loop_mode", 0.0f }
        },

        // 22: Guitar-to-Dreadnought (AC-22LX) (TU-3W + AC-2 Standard + CP-1X + GE-7 + RV-6 Room + AC-22LX Air Feel XY)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::AC2) },
            { "slot_2_id", slotVal(PID::CP1X) }, { "slot_3_id", slotVal(PID::GE7) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "ac2_bypass", 0.0f }, { "ac2_mode", 0.0f }, { "ac2_level", 0.58f }, { "ac2_top", 0.58f }, { "ac2_body", 0.60f },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.50f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.42f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 0.0f }, { "rv6_e_level", 0.30f }, { "rv6_tone", 0.58f }, { "rv6_time", 0.36f },
            { "amp_enabled", 1.0f }, { "amp_model", 2.0f }, { "amp_air_feel", 1.0f },
            { "amp_gain", 0.42f }, { "amp_volume", 0.72f }, { "amp_bass", 0.52f }, { "amp_mid", 0.50f }, { "amp_treble", 0.58f }, { "amp_master", 0.68f },
            { "cab_enabled", 1.0f }, { "cab_model", 4.0f }, { "cab_low_cut", 45.0f }, { "cab_high_cut", 15500.0f }, { "fx_loop_mode", 0.0f }
        },

        // 23: Jumbo 12-String Studio (XS-1 +1 OCT + AC-2 Jumbo + CE-2w sutil + RV-6 Hall + AC-22LX Air Feel ORTF)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::XS1) },
            { "slot_2_id", slotVal(PID::AC2) },  { "slot_3_id", slotVal(PID::CP1X) },
            { "slot_4_id", slotVal(PID::GE7) },  { "slot_5_id", slotVal(PID::CE2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "xs1_bypass", 0.0f }, { "xs1_balance", 0.38f }, { "xs1_shift", 7.0f }, { "xs1_direction", 2.0f }, { "xs1_switch_mode", 0.0f },
            { "ac2_bypass", 0.0f }, { "ac2_mode", 1.0f }, { "ac2_level", 0.58f }, { "ac2_top", 0.62f }, { "ac2_body", 0.65f },
            { "ce2wBypass", 0.0f }, { "ce2wMode", 0.0f }, { "ce2wRate", 0.28f }, { "ce2wDepth", 0.36f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.36f }, { "rv6_tone", 0.60f }, { "rv6_time", 0.50f },
            { "amp_enabled", 1.0f }, { "amp_model", 2.0f }, { "amp_air_feel", 3.0f },
            { "amp_gain", 0.42f }, { "amp_volume", 0.72f }, { "amp_bass", 0.54f }, { "amp_mid", 0.48f }, { "amp_treble", 0.60f }, { "amp_master", 0.68f },
            { "cab_enabled", 1.0f }, { "cab_model", 4.0f }, { "cab_low_cut", 45.0f }, { "cab_high_cut", 15500.0f }, { "fx_loop_mode", 0.0f }
        },

        // 24: Live Plugged Acoustic (Singer Pro) (NS-1X + CP-1X + GE-7 + RV-6 Hall + Acoustic Singer Pro)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::AC2) },  { "slot_3_id", slotVal(PID::CP1X) },
            { "slot_4_id", slotVal(PID::GE7) },  { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "ac2_bypass", 1.0f }, { "ac2_mode", 0.0f }, { "ac2_level", 0.55f }, { "ac2_top", 0.55f }, { "ac2_body", 0.55f },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.52f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.40f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.34f }, { "rv6_tone", 0.58f }, { "rv6_time", 0.46f },
            { "amp_enabled", 1.0f }, { "amp_model", 3.0f }, { "amp_ac_resonance", 0.65f }, { "amp_anti_feedback", 0.0f },
            { "amp_gain", 0.44f }, { "amp_volume", 0.72f }, { "amp_bass", 0.52f }, { "amp_mid", 0.50f }, { "amp_treble", 0.56f }, { "amp_master", 0.70f },
            { "cab_enabled", 1.0f }, { "cab_model", 4.0f }, { "cab_low_cut", 45.0f }, { "cab_high_cut", 15500.0f }, { "fx_loop_mode", 0.0f }
        },

        // 25: Ambient Acoustic Shimmer (AC-2 Standard + CE-2w + RV-6 Shimmer + AC-22LX Air Feel Mid-Side)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::AC2) },
            { "slot_2_id", slotVal(PID::CP1X) }, { "slot_3_id", slotVal(PID::DC2W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "ac2_bypass", 0.0f }, { "ac2_mode", 0.0f }, { "ac2_level", 0.58f }, { "ac2_top", 0.60f }, { "ac2_body", 0.60f },
            { "ce2wBypass", 0.0f }, { "ce2wMode", 0.0f }, { "ce2wRate", 0.30f }, { "ce2wDepth", 0.48f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 4.0f }, { "rv6_e_level", 0.52f }, { "rv6_tone", 0.60f }, { "rv6_time", 0.72f },
            { "amp_enabled", 1.0f }, { "amp_model", 2.0f }, { "amp_air_feel", 4.0f },
            { "amp_gain", 0.42f }, { "amp_volume", 0.72f }, { "amp_bass", 0.52f }, { "amp_mid", 0.50f }, { "amp_treble", 0.60f }, { "amp_master", 0.68f },
            { "cab_enabled", 1.0f }, { "cab_model", 4.0f }, { "cab_low_cut", 45.0f }, { "cab_high_cut", 15500.0f }, { "fx_loop_mode", 0.0f }
        },

        // 26: Vintage Motown P-Bass (TU-3W + BC-1X + GEB-7 + IR-200 Clean Nat Bass + 2x15 Wide Bass at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::BC1X) },
            { "slot_2_id", slotVal(PID::GEB7) }, { "slot_3_id", slotVal(PID::OC2) },
            { "slot_4_id", slotVal(PID::BB1X) }, { "slot_5_id", slotVal(PID::CEB3) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "bc1x_bypass", 0.0f }, { "bc1x_level", 0.58f }, { "bc1x_release", 0.55f }, { "bc1x_ratio", 0.45f }, { "bc1x_threshold", 0.52f },
            { "geb7_bypass", 0.0f }, { "geb7_b50", 0.58f }, { "geb7_b120", 0.62f }, { "geb7_b400", 0.54f }, { "geb7_b500", 0.48f },
            { "geb7_b800", 0.44f }, { "geb7_b4500", 0.36f }, { "geb7_b10000", 0.32f }, { "geb7_level", 0.52f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 8.0f }, { "ir200_gain", 0.38f }, { "ir200_level", 0.58f },
            { "ir200_bass", 0.58f }, { "ir200_middle", 0.54f }, { "ir200_treble", 0.42f },
            { "ir200_ambience", 0.14f }, { "ir200_cab_a", 118.0f }, { "ir200_cab_b", 118.0f },
            { "amp_enabled", 0.0f }, { "amp_model", 4.0f }, { "cab_enabled", 0.0f }, { "cab_low_cut", 35.0f }, { "fx_loop_mode", 0.0f }
        },

        // 27: Modern Slap & Punch (TU-3W + NS-1X + BC-1X + GEB-7 + CEB-3 + IR-200 X-Drive Bass at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::BC1X) }, { "slot_3_id", slotVal(PID::GEB7) },
            { "slot_4_id", slotVal(PID::CEB3) }, { "slot_5_id", slotVal(PID::BB1X) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "bc1x_bypass", 0.0f }, { "bc1x_level", 0.56f }, { "bc1x_release", 0.32f }, { "bc1x_ratio", 0.58f }, { "bc1x_threshold", 0.56f },
            { "geb7_bypass", 0.0f }, { "geb7_b50", 0.62f }, { "geb7_b120", 0.56f }, { "geb7_b400", 0.36f }, { "geb7_b500", 0.38f },
            { "geb7_b800", 0.46f }, { "geb7_b4500", 0.66f }, { "geb7_b10000", 0.62f }, { "geb7_level", 0.50f },
            { "ceb3_bypass", 0.0f }, { "ceb3_e_level", 0.42f }, { "ceb3_low_filter", 0.48f }, { "ceb3_rate", 0.32f }, { "ceb3_depth", 0.48f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 9.0f }, { "ir200_gain", 0.42f }, { "ir200_level", 0.58f },
            { "ir200_bass", 0.56f }, { "ir200_middle", 0.44f }, { "ir200_treble", 0.62f },
            { "ir200_ambience", 0.16f }, { "ir200_cab_a", 118.0f }, { "ir200_cab_b", 118.0f },
            { "amp_enabled", 0.0f }, { "amp_model", 4.0f }, { "cab_enabled", 0.0f }, { "cab_low_cut", 35.0f }, { "fx_loop_mode", 0.0f }
        },

        // 28: Analog Sub-Synth (OC-2 + BC-1X + BB-1X + IR-200 Nat Bass at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::OC2) },
            { "slot_2_id", slotVal(PID::BC1X) }, { "slot_3_id", slotVal(PID::BB1X) },
            { "slot_4_id", slotVal(PID::GEB7) }, { "slot_5_id", slotVal(PID::CEB3) },
            { "slot_6_id", slotVal(PID::DM2W) }, { "slot_7_id", slotVal(PID::IR200) },
            { "oc2_bypass", 0.0f }, { "oc2_direct_level", 0.32f }, { "oc2_oct1_level", 0.82f }, { "oc2_oct2_level", 0.25f },
            { "bc1x_bypass", 0.0f }, { "bc1x_level", 0.56f }, { "bc1x_release", 0.45f }, { "bc1x_ratio", 0.50f }, { "bc1x_threshold", 0.52f },
            { "bb1x_bypass", 0.0f }, { "bb1x_level", 0.54f }, { "bb1x_blend", 0.45f }, { "bb1x_low", 0.56f }, { "bb1x_high", 0.46f }, { "bb1x_drive", 0.38f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 8.0f }, { "ir200_gain", 0.36f }, { "ir200_level", 0.56f },
            { "ir200_bass", 0.58f }, { "ir200_middle", 0.50f }, { "ir200_treble", 0.48f },
            { "ir200_ambience", 0.14f }, { "ir200_cab_a", 110.0f }, { "ir200_cab_b", 110.0f },
            { "amp_enabled", 0.0f }, { "amp_model", 4.0f }, { "cab_enabled", 0.0f }, { "cab_low_cut", 35.0f }, { "fx_loop_mode", 0.0f }
        },

        // 29: Rock Grind Bass (TU-3W + NS-1X + BC-1X + BB-1X + GEB-7 + IR-200 Ampeg SVT 8x10 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::BC1X) }, { "slot_3_id", slotVal(PID::BB1X) },
            { "slot_4_id", slotVal(PID::GEB7) }, { "slot_5_id", slotVal(PID::CEB3) },
            { "slot_6_id", slotVal(PID::DM2W) }, { "slot_7_id", slotVal(PID::IR200) },
            { "bc1x_bypass", 0.0f }, { "bc1x_level", 0.55f }, { "bc1x_release", 0.40f }, { "bc1x_ratio", 0.50f }, { "bc1x_threshold", 0.50f },
            { "bb1x_bypass", 0.0f }, { "bb1x_level", 0.56f }, { "bb1x_blend", 0.62f }, { "bb1x_low", 0.56f }, { "bb1x_high", 0.58f }, { "bb1x_drive", 0.68f },
            { "geb7_bypass", 0.0f }, { "geb7_b50", 0.54f }, { "geb7_b120", 0.56f }, { "geb7_b400", 0.52f }, { "geb7_b500", 0.54f },
            { "geb7_b800", 0.62f }, { "geb7_b4500", 0.58f }, { "geb7_b10000", 0.50f }, { "geb7_level", 0.52f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 10.0f }, { "ir200_gain", 0.54f }, { "ir200_level", 0.58f },
            { "ir200_bass", 0.56f }, { "ir200_middle", 0.58f }, { "ir200_treble", 0.56f },
            { "ir200_ambience", 0.14f }, { "ir200_cab_a", 133.0f }, { "ir200_cab_b", 133.0f },
            { "amp_enabled", 0.0f }, { "amp_model", 4.0f }, { "cab_enabled", 0.0f }, { "cab_low_cut", 35.0f }, { "fx_loop_mode", 0.0f }
        },

        // 30: Tight High-Gain (NS-1X Gate + SD-1 Boost + GE-7 + IR-200 Bogner Uberschall 4x12 V30 at chain end)
        {
            { "slot_0_id", slotVal(PID::NS1X) }, { "slot_1_id", slotVal(PID::SD1) },
            { "slot_2_id", slotVal(PID::GE7) },  { "slot_3_id", slotVal(PID::BD2W) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "ns1x_bypass", 0.0f }, { "ns1x_threshold", -48.0f }, { "ns1x_decay", 90.0f }, { "ns1x_damp", -60.0f },
            { "ns1x_mode", 1.0f }, { "ns1x_key_source", 1.0f },
            { "sd1_bypass", 0.0f }, { "sd1_level", 0.72f }, { "sd1_tone", 0.58f }, { "sd1_drive", 0.18f },
            { "ge7_bypass", 0.0f }, { "ge7_b100", 0.40f }, { "ge7_b200", 0.46f }, { "ge7_b400", 0.50f }, { "ge7_b800", 0.58f },
            { "ge7_b1600", 0.56f }, { "ge7_b3200", 0.54f }, { "ge7_b6400", 0.46f }, { "ge7_level", 0.50f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 7.0f }, { "ir200_gain", 0.68f }, { "ir200_level", 0.54f },
            { "ir200_bass", 0.46f }, { "ir200_middle", 0.58f }, { "ir200_treble", 0.56f },
            { "ir200_ambience", 0.16f }, { "ir200_cab_a", 153.0f }, { "ir200_cab_b", 153.0f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }, { "fx_loop_mode", 0.0f }
        },

        // 31: Mid-Boost Lead Solo (GE-7 mid boost + SD-1W Custom + DM-2w + RV-6 Hall + IR-2 SLDN at chain end)
        {
            { "slot_0_id", slotVal(PID::GE7) },  { "slot_1_id", slotVal(PID::SD1W) },
            { "slot_2_id", slotVal(PID::BD2W) }, { "slot_3_id", slotVal(PID::NS1X) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "ge7_bypass", 0.0f }, { "ge7_b100", 0.46f }, { "ge7_b200", 0.50f }, { "ge7_b400", 0.60f }, { "ge7_b800", 0.74f },
            { "ge7_b1600", 0.68f }, { "ge7_b3200", 0.56f }, { "ge7_b6400", 0.50f }, { "ge7_level", 0.52f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.68f }, { "sd1w_tone", 0.56f }, { "sd1w_drive", 0.34f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.48f }, { "dm2wEcho", 0.34f }, { "dm2wIntensity", 0.36f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.34f }, { "rv6_tone", 0.52f }, { "rv6_time", 0.55f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 7.0f }, { "ir2_gain", 0.60f }, { "ir2_level", 0.54f },
            { "ir2_bass", 0.46f }, { "ir2_middle", 0.60f }, { "ir2_treble", 0.54f }, { "ir2_ambience", 0.22f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }, { "fx_loop_mode", 0.0f }
        },

        // 32: Whisper-Quiet Studio Clean (NS-1X Reduction + CP-1X + GE-7 air + RV-6 Room + IR-200 JC-120 at chain end)
        {
            { "slot_0_id", slotVal(PID::NS1X) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::GE7) },  { "slot_3_id", slotVal(PID::BP1W) },
            { "slot_4_id", slotVal(PID::DC2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "ns1x_bypass", 0.0f }, { "ns1x_threshold", -62.0f }, { "ns1x_decay", 320.0f }, { "ns1x_damp", -24.0f },
            { "ns1x_mode", 0.0f }, { "ns1x_key_source", 1.0f },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.52f }, { "cp1xAttack", 0.45f }, { "cp1xRatio", 0.38f }, { "cp1xComp", 0.44f },
            { "ge7_bypass", 0.0f }, { "ge7_b100", 0.48f }, { "ge7_b200", 0.50f }, { "ge7_b400", 0.50f }, { "ge7_b800", 0.50f },
            { "ge7_b1600", 0.52f }, { "ge7_b3200", 0.56f }, { "ge7_b6400", 0.60f }, { "ge7_level", 0.50f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 0.0f }, { "rv6_e_level", 0.28f }, { "rv6_tone", 0.55f }, { "rv6_time", 0.35f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 1.0f }, { "ir200_gain", 0.30f }, { "ir200_level", 0.56f },
            { "ir200_bass", 0.50f }, { "ir200_middle", 0.48f }, { "ir200_treble", 0.58f },
            { "ir200_ambience", 0.20f }, { "ir200_cab_a", 18.0f }, { "ir200_cab_b", 18.0f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }, { "fx_loop_mode", 0.0f }
        },

        // 33: Custom Empty Board (Clean) — All 8 slots empty for user customization
        {
            { "slot_0_id", slotVal(PID::Empty) }, { "slot_1_id", slotVal(PID::Empty) },
            { "slot_2_id", slotVal(PID::Empty) }, { "slot_3_id", slotVal(PID::Empty) },
            { "slot_4_id", slotVal(PID::Empty) }, { "slot_5_id", slotVal(PID::Empty) },
            { "slot_6_id", slotVal(PID::Empty) }, { "slot_7_id", slotVal(PID::Empty) },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }
        },

        // 34: Vintage '77 OD-1 + Bassman (CP-1X + OD-1 + RV-6 Spring + IR-200 Fender Bassman 4x10 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::OD1) },  { "slot_3_id", slotVal(PID::GE7) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.52f }, { "cp1xAttack", 0.48f }, { "cp1xRatio", 0.35f }, { "cp1xComp", 0.38f },
            { "od1_bypass", 0.0f }, { "od1_level", 0.62f }, { "od1_drive", 0.56f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 3.0f }, { "rv6_e_level", 0.30f }, { "rv6_tone", 0.58f }, { "rv6_time", 0.38f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 4.0f }, { "ir200_gain", 0.44f }, { "ir200_level", 0.56f },
            { "ir200_bass", 0.52f }, { "ir200_middle", 0.56f }, { "ir200_treble", 0.54f },
            { "ir200_ambience", 0.20f }, { "ir200_cab_a", 50.0f }, { "ir200_cab_b", 58.0f }, { "ir200_ir_mix", 0.35f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }
        },

        // 35: SD-1W Waza Plexi Stack (NS-1X + SD-1W Custom + DM-2w + IR-200 Marshall 1959 Dual-Cab at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::SD1W) }, { "slot_3_id", slotVal(PID::GE7) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR200) },
            { "ns1x_bypass", 0.0f }, { "ns1x_threshold", -54.0f }, { "ns1x_decay", 150.0f }, { "ns1x_damp", -45.0f },
            { "ns1x_mode", 0.0f }, { "ns1x_key_source", 1.0f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.66f }, { "sd1w_tone", 0.56f }, { "sd1w_drive", 0.46f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.48f }, { "dm2wEcho", 0.34f }, { "dm2wIntensity", 0.34f },
            { "ir200_bypass", 0.0f }, { "ir200_amp_type", 6.0f }, { "ir200_gain", 0.58f }, { "ir200_level", 0.54f },
            { "ir200_bass", 0.48f }, { "ir200_middle", 0.62f }, { "ir200_treble", 0.56f },
            { "ir200_ambience", 0.22f }, { "ir200_cab_a", 151.0f }, { "ir200_cab_b", 149.0f }, { "ir200_ir_mix", 0.40f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }
        },

        // 36: Boutique Vox Chime (CP-1X + BP-1W + DM-2w + RV-6 Plate + IR-2 Diamond AC-30 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::CP1X) },
            { "slot_2_id", slotVal(PID::BP1W) }, { "slot_3_id", slotVal(PID::OD1) },
            { "slot_4_id", slotVal(PID::DC2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::IR2) },
            { "cp1xBypass", 0.0f }, { "cp1xLevel", 0.54f }, { "cp1xAttack", 0.44f }, { "cp1xRatio", 0.38f }, { "cp1xComp", 0.44f },
            { "bp1wBypass", 0.0f }, { "bp1wMode", 2.0f }, { "bp1wLevel", 0.56f }, { "bp1wGain", 0.38f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 0.0f }, { "dm2wRepeatRate", 0.46f }, { "dm2wEcho", 0.34f }, { "dm2wIntensity", 0.34f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 2.0f }, { "rv6_e_level", 0.34f }, { "rv6_tone", 0.62f }, { "rv6_time", 0.48f },
            { "ir2_bypass", 0.0f }, { "ir2_type", 3.0f }, { "ir2_gain", 0.38f }, { "ir2_level", 0.56f },
            { "ir2_bass", 0.48f }, { "ir2_middle", 0.54f }, { "ir2_treble", 0.60f }, { "ir2_ambience", 0.22f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }
        },

        // 37: NAM-1 Neural Amp Studio Rig (NS-1X + SD-1W + GE-7 + DM-2w + RV-6 + NAM-1 at chain end)
        {
            { "slot_0_id", slotVal(PID::TU3W) }, { "slot_1_id", slotVal(PID::NS1X) },
            { "slot_2_id", slotVal(PID::SD1W) }, { "slot_3_id", slotVal(PID::GE7) },
            { "slot_4_id", slotVal(PID::CE2W) }, { "slot_5_id", slotVal(PID::DM2W) },
            { "slot_6_id", slotVal(PID::RV6) },  { "slot_7_id", slotVal(PID::NAM) },
            { "ns1x_bypass", 0.0f }, { "ns1x_threshold", -54.0f }, { "ns1x_decay", 140.0f }, { "ns1x_damp", -48.0f },
            { "ns1x_mode", 0.0f }, { "ns1x_key_source", 1.0f },
            { "sd1w_bypass", 0.0f }, { "sd1w_mode", 1.0f }, { "sd1w_level", 0.62f }, { "sd1w_tone", 0.54f }, { "sd1w_drive", 0.35f },
            { "dm2wBypass", 0.0f }, { "dm2wMode", 1.0f }, { "dm2wRepeatRate", 0.48f }, { "dm2wEcho", 0.32f }, { "dm2wIntensity", 0.32f },
            { "rv6_bypass", 0.0f }, { "rv6_mode", 1.0f }, { "rv6_e_level", 0.30f }, { "rv6_tone", 0.56f }, { "rv6_time", 0.46f },
            { "nam_enabled", 1.0f }, { "nam_input_db", 0.0f }, { "nam_output_db", 0.0f },
            { "nam_gate_enabled", 0.0f }, { "nam_eq_enabled", 1.0f },
            { "nam_bass", 5.0f }, { "nam_mid", 5.5f }, { "nam_treble", 5.5f },
            { "amp_enabled", 0.0f }, { "cab_enabled", 0.0f }
        }
    }};

    const std::size_t idx = static_cast<std::size_t>(juce::jlimit(0, static_cast<int>(kPresets.size()) - 1, factoryIndex));
    return kPresets[idx];
}

/**
 * OUTPUT knob (dB) of each factory preset, by factory index. Measured so that every preset is about as loud
 * as the bare instrument (BS.1770 weighting, -12 dBFS peaks; bass signal for the bass rigs).
 */
constexpr std::array<float, 38> kFactoryOutputGainDb {{
    0.0f, -3.1f, -3.0f, -3.0f, -1.2f, -3.9f, -0.7f, 0.6f,
    -3.4f, -7.1f, 2.0f, -1.1f, -1.4f, 1.2f, -1.0f, -2.6f,
    -0.6f, -2.8f, -0.9f, 0.8f, -2.8f, -0.5f, -3.8f, 1.3f,
    -3.1f, -0.8f, 3.6f, 1.2f, 8.7f, -4.6f, -3.5f, -3.9f,
    -1.4f, 0.0f, -3.0f, -1.6f, -3.1f, -2.9f
}};

} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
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

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "outputGain", 1 },
        "Output Gain",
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

    // "All (Chain)" keeps index 26 because sessions store it; later pedals come after it.
    juce::StringArray routeChoices {
            "TU-3W Only", "XS-1 Only", "CP-1X Only", "MO-2 Only", "BP-1W Only",
            "BD-2w Only", "PX-1 Only", "CE-2w Only", "DC-2W Only", "RT-2 Only",
            "DM-2w Only", "RV-6 Only", "AC-2 Only", "BC-1X Only", "BB-1X Only",
            "OC-2 Only", "GEB-7 Only", "CEB-3 Only", "NS-1X Only", "GE-7 Only", "IR-2 Only",
            "OD-1 Only", "SD-1 Only", "SD-1W Only", "IR-200 Only", "NAM-1 Only", "All (Chain)"
    };
    for (const auto& spec : BossBD2Sim::kExtraPedals)
        routeChoices.add(juce::String(spec.hostPrefix) + " Only");

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "pedalRouting", 1 }, "Pedal Routing", routeChoices, kAllChainIdx));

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

    // PX-1 Plugout FX parameters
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

    // TU-3W parameters
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "tu3wBypass", 1 },
        "TU-3W Bypass",
        true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "tu3wDisplayMode", 1 },
        "TU-3W Display",
        juce::StringArray{ "Cent", "Stream" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "tu3wTuningMode", 1 },
        "TU-3W Mode",
        juce::StringArray{
            "Chromatic", "Chromatic b", "Chromatic 2b",
            "Guitar", "Guitar b", "Guitar 2b", "Guitar 3b", "Guitar 4b", "Guitar 5b", "Guitar 6b",
            "Bass", "Bass b", "Bass 2b", "Bass 3b"
        },
        0));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{ "tu3wRefPitch", 1 },
        "TU-3W Pitch",
        436, 445, 440));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "tu3wHighBright", 1 },
        "TU-3W High Brightness",
        false));

    // BP-1W parameters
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

    // CP-1X parameters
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

    // CE-2w parameters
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

    // DM-2w parameters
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

    // DC-2W parameters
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

    // RT-2 Level
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rt2_level", 1 },
        "RT-2 Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    // MO-2 Multi Overtone parameters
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

    // Remaining RT-2 parameters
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

    // RV-6 Reverb parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rv6_e_level", 1 },
        "RV-6 E.LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.38f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rv6_tone", 1 },
        "RV-6 TONE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "rv6_time", 1 },
        "RV-6 TIME",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.48f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "rv6_mode", 1 },
        "RV-6 MODE",
        juce::StringArray{ "Room", "Hall", "Plate", "Spring", "Shimmer" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "rv6_bypass", 1 },
        "RV-6 Bypass",
        true));

    // AC-2 Acoustic Simulator parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ac2_level", 1 },
        "AC-2 LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ac2_top", 1 },
        "AC-2 TOP",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ac2_body", 1 },
        "AC-2 BODY",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ac2_mode", 1 },
        "AC-2 MODE",
        juce::StringArray{ "Standard", "Jumbo", "Enhance", "Piezo" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ac2_bypass", 1 },
        "AC-2 Bypass",
        true));

    // BC-1X Bass Comp parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bc1x_level", 1 },
        "BC-1X LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bc1x_release", 1 },
        "BC-1X RELEASE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bc1x_ratio", 1 },
        "BC-1X RATIO",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bc1x_threshold", 1 },
        "BC-1X THRESHOLD",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bc1x_bypass", 1 },
        "BC-1X Bypass",
        true));

    // BB-1X Bass Driver parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bb1x_level", 1 },
        "BB-1X LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bb1x_blend", 1 },
        "BB-1X BLEND",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.55f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bb1x_low", 1 },
        "BB-1X LOW",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bb1x_high", 1 },
        "BB-1X HIGH",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "bb1x_drive", 1 },
        "BB-1X DRIVE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f),
        0.45f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bb1x_bypass", 1 },
        "BB-1X Bypass",
        true));

    // OC-2 Octave parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "oc2_direct_level", 1 }, "OC-2 DIRECT LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.70f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "oc2_oct1_level", 1 }, "OC-2 OCT 1",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.65f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "oc2_oct2_level", 1 }, "OC-2 OCT 2",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "oc2_bypass", 1 }, "OC-2 Bypass", true));

    // GEB-7 Bass Equalizer parameters
    static constexpr std::array<const char*, 7> kGeb7ParamIds {{
        "geb7_b50", "geb7_b120", "geb7_b400", "geb7_b500", "geb7_b800", "geb7_b4500", "geb7_b10000"
    }};
    static constexpr std::array<const char*, 7> kGeb7ParamNames {{
        "GEB-7 50 Hz", "GEB-7 120 Hz", "GEB-7 400 Hz", "GEB-7 500 Hz", "GEB-7 800 Hz", "GEB-7 4.5 kHz", "GEB-7 10 kHz"
    }};
    for (std::size_t b = 0; b < 7; ++b)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ kGeb7ParamIds[b], 1 }, kGeb7ParamNames[b],
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    }
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "geb7_level", 1 }, "GEB-7 LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "geb7_bypass", 1 }, "GEB-7 Bypass", true));

    // NS-1X Noise Suppressor parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ns1x_threshold", 1 }, "NS-1X THRESHOLD",
        juce::NormalisableRange<float>(-75.0f, -15.0f, 0.1f), -45.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ns1x_decay", 1 }, "NS-1X DECAY",
        juce::NormalisableRange<float>(20.0f, 800.0f, 1.0f, 0.5f), 200.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ns1x_damp", 1 }, "NS-1X DAMP",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -30.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ns1x_mode", 1 }, "NS-1X MODE",
        juce::StringArray{ "Reduction", "Gate", "Mute" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ns1x_key_source", 1 }, "NS-1X KEY SOURCE",
        juce::StringArray{ "Inline", "Guitar Input 4CM" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ns1x_bypass", 1 }, "NS-1X Bypass", true));

    // GE-7 Guitar Equalizer parameters
    static constexpr std::array<const char*, 7> kGe7ParamIds {{
        "ge7_b100", "ge7_b200", "ge7_b400", "ge7_b800", "ge7_b1600", "ge7_b3200", "ge7_b6400"
    }};
    static constexpr std::array<const char*, 7> kGe7ParamNames {{
        "GE-7 100 Hz", "GE-7 200 Hz", "GE-7 400 Hz", "GE-7 800 Hz", "GE-7 1.6 kHz", "GE-7 3.2 kHz", "GE-7 6.4 kHz"
    }};
    for (std::size_t b = 0; b < 7; ++b)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ kGe7ParamIds[b], 1 }, kGe7ParamNames[b],
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    }
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ge7_level", 1 }, "GE-7 LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ge7_bypass", 1 }, "GE-7 Bypass", true));

    // CEB-3 Bass Chorus parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ceb3_e_level", 1 }, "CEB-3 E.LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ceb3_low_filter", 1 }, "CEB-3 LOW FILTER",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ceb3_rate", 1 }, "CEB-3 RATE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.38f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ceb3_depth", 1 }, "CEB-3 DEPTH",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ceb3_bypass", 1 }, "CEB-3 Bypass", true));

    // IR-2 Amp & Cabinet parameters
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ir2_type", 1 }, "IR-2 TYPE",
        juce::StringArray{ "CLEAN", "TWN", "TWEED", "DIAMOND", "CRUNCH", "BRIT", "HI-GAIN", "SLDN", "BROWN", "MODDED", "RFIER" },
        5));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir2_gain", 1 }, "IR-2 GAIN",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir2_level", 1 }, "IR-2 LEVEL",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir2_bass", 1 }, "IR-2 BASS",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir2_middle", 1 }, "IR-2 MIDDLE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir2_treble", 1 }, "IR-2 TREBLE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir2_ambience", 1 }, "IR-2 AMBIENCE",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ir2_channel", 1 }, "IR-2 Channel B", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ir2_bypass", 1 }, "IR-2 Bypass", true));

    // OD-1 OverDrive parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "od1_level", 1 }, "OD-1 Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "od1_drive", 1 }, "OD-1 Over Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "od1_bypass", 1 }, "OD-1 Bypass", true));

    // SD-1 Super OverDrive parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sd1_level", 1 }, "SD-1 Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sd1_tone", 1 }, "SD-1 Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sd1_drive", 1 }, "SD-1 Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "sd1_bypass", 1 }, "SD-1 Bypass", true));

    // SD-1W Waza Craft Super OverDrive parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sd1w_level", 1 }, "SD-1W Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sd1w_tone", 1 }, "SD-1W Tone",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sd1w_drive", 1 }, "SD-1W Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "sd1w_mode", 1 }, "SD-1W Custom Mode", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "sd1w_bypass", 1 }, "SD-1W Bypass", true));

    // IR-200 Amp & Dual IR Cabinet (12)
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ir200_amp_type", 1 }, "IR-200 Amp Type",
        juce::StringArray{
            "NATURAL", "JC-120", "TWIN COMBO", "DIAMOND AMP",
            "TWEED COMBO", "X-HI GAIN", "BRITISH STACK", "BGR UB METAL",
            "NATURAL BASS", "X-DRIVE BASS", "CONCERT BASS"
        }, 6));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_gain", 1 }, "IR-200 Gain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_level", 1 }, "IR-200 Level",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_bass", 1 }, "IR-200 Bass",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_middle", 1 }, "IR-200 Middle",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_treble", 1 }, "IR-200 Treble",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_ambience", 1 }, "IR-200 Ambience",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.22f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ir200_amb_type", 1 }, "IR-200 Ambience Type",
        juce::StringArray{ "Room", "Studio", "Hall" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{ "ir200_cab_a", 1 }, "IR-200 Cab A", 0, 154, 148));
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{ "ir200_cab_b", 1 }, "IR-200 Cab B", 0, 154, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "ir200_ir_mix", 1 }, "IR-200 Dual IR Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "ir200_out_mode", 1 }, "IR-200 Out Mode",
        juce::StringArray{ "Mono Mix", "Stereo" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "ir200_bypass", 1 }, "IR-200 Bypass", true));

    // AMP & CAB + FX LOOP parameters (Katana Artist Gen 3 + Roland JC-120 + AC-22LX + Acoustic Singer Pro + Katana-Bass)
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_enabled", 1 }, "Amp Enabled", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_model", 1 }, "Amp Model",
        juce::StringArray{ "Boss Katana Artist Gen 3", "Roland JC-120", "Boss AC-22LX", "Boss Acoustic Singer Pro", "Boss Katana-Bass" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_voicing", 1 }, "Amp Voicing",
        juce::StringArray{ "Clean", "Pushed", "Crunch", "Lead", "Brown", "Acoustic" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_variation", 1 }, "Amp Variation", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_bloom", 1 }, "Amp Bloom", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_bright", 1 }, "Amp Bright", false));

    struct AmpFloat { const char* id; const char* name; float def; };
    static constexpr AmpFloat kAmpFloats[] = {
        { "amp_gain",           "Amp Gain",         0.45f },
        { "amp_volume",         "Amp Volume",       0.70f },
        { "amp_bass",           "Amp Bass",         0.50f },
        { "amp_mid",            "Amp Middle",       0.50f },
        { "amp_treble",         "Amp Treble",       0.55f },
        { "amp_resonance",      "Amp Resonance",    0.50f },
        { "amp_presence",       "Amp Presence",     0.50f },
        { "amp_master",         "Amp Master",       0.70f },
        { "amp_fx_booster_val", "Amp Booster Level",0.45f },
        { "amp_fx_mod_val",     "Amp Mod Depth",    0.45f },
        { "amp_fx_fx_val",      "Amp FX Depth",     0.45f },
        { "amp_fx_delay_val",   "Amp Delay Level",  0.35f },
        { "amp_fx_reverb_val",  "Amp Reverb Level", 0.35f },
        { "amp_solo_level",     "Amp Solo Level",   0.50f },
        { "amp_solo_delay",     "Amp Solo Delay",   0.30f }
    };
    for (const auto& f : kAmpFloats)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ f.id, 1 }, f.name,
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), f.def));
    }

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_contour", 1 }, "Amp Contour",
        juce::StringArray{ "Off", "Contour 1", "Contour 2", "Contour 3" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_power_control", 1 }, "Amp Power Control",
        juce::StringArray{ "Standby", "0.5W", "Half", "Max" }, 3));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_cab_resonance", 1 }, "Amp Cab Resonance",
        juce::StringArray{ "Vintage", "Modern", "Deep" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_fx_booster_on", 1 }, "Amp Booster On", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_fx_mod_on", 1 }, "Amp Mod On", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_fx_fx_on", 1 }, "Amp FX On", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_fx_delay_on", 1 }, "Amp Delay On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "amp_fx_tap_ms", 1 }, "Amp Delay Tap Time",
        juce::NormalisableRange<float>(80.0f, 1200.0f, 1.0f), 420.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_fx_reverb_on", 1 }, "Amp Reverb On", false));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_solo_on", 1 }, "Amp Solo On", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "amp_solo_tap_ms", 1 }, "Amp Solo Tap Time",
        juce::NormalisableRange<float>(80.0f, 1000.0f, 1.0f), 360.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_line_out_on", 1 }, "Amp Line Out On", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_line_out_air_feel", 1 }, "Amp Line Out Air Feel",
        juce::StringArray{ "Custom", "Rec", "Blend", "Live" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "amp_global_eq_on", 1 }, "Amp Global EQ On", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_tone_setting", 1 }, "Amp Tone Setting",
        juce::StringArray{ "Panel", "A-CH1", "A-CH2", "A-CH3", "A-CH4", "B-CH1", "B-CH2", "B-CH3", "B-CH4" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_air_feel", 1 }, "AC-22LX Air Feel",
        juce::StringArray{ "Dry", "XY", "AB", "ORTF", "Mid-Side" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "amp_ac_resonance", 1 }, "Acoustic Resonance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "amp_anti_feedback", 1 }, "Anti-Feedback Notch",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.00f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_bass_type", 1 }, "Katana-Bass Type",
        juce::StringArray{ "Vintage", "Flat", "Modern" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "amp_bass_shape", 1 }, "Katana-Bass Shape",
        juce::StringArray{ "Off", "Mid Scoop", "Bright", "Wide" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "amp_bass_blend", 1 }, "Katana-Bass Blend",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "amp_bass_hi_mid", 1 }, "Katana-Bass Hi-Mid",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.50f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "cab_enabled", 1 }, "Cab Enabled", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "cab_model", 1 }, "Cab Model",
        juce::StringArray{
            "1x12 Waza Open-Back",
            "2x12 JC-120 Bright",
            "4x12 Vintage V30",
            "User IR",
            "Acoustic Full-Range (FRFR)",
            "1x15 Vintage Bass",
            "4x10 Modern Bass"
        }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "cab_low_cut", 1 }, "Cab Low Cut",
        juce::NormalisableRange<float>(20.0f, 200.0f, 1.0f, 0.6f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "cab_high_cut", 1 }, "Cab High Cut",
        juce::NormalisableRange<float>(4000.0f, 16000.0f, 10.0f, 0.6f), 11000.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "nam_enabled", 1 }, "NAM Enabled", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "nam_input_db", 1 }, "NAM Input",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "nam_output_db", 1 }, "NAM Output",
        juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "nam_gate_enabled", 1 }, "NAM Noise Gate", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "nam_gate_threshold", 1 }, "NAM Gate Threshold",
        juce::NormalisableRange<float>(-100.0f, -20.0f, 0.5f), -80.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "nam_eq_enabled", 1 }, "NAM EQ", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "nam_bass", 1 }, "NAM Bass",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.1f), 5.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "nam_mid", 1 }, "NAM Middle",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.1f), 5.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "nam_treble", 1 }, "NAM Treble",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.1f), 5.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "global_stereo_mode", 1 }, "Stereo / Mono",
        juce::StringArray{ "Stereo", "Mono" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "tempo_sync_enabled", 1 }, "Tempo Sync", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "tempo_sync_subdiv", 1 }, "Tempo Subdiv",
        juce::StringArray{ "1/4", "1/8", "1/8.", "1/16", "1/4T" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "fx_loop_mode", 1 }, "FX Loop Mode",
        juce::StringArray{ "Off (All Front)", "Row 2 (Send/Return)" }, 0));

    // Modular 8-Slot Routing Parameters (slot_0_id .. slot_7_id)
    juce::StringArray slotChoices {
        "Empty", "TU-3W", "XS-1", "CP-1X", "MO-2", "BP-1W",
        "BD-2w", "PX-1", "CE-2w", "DC-2W", "RT-2", "DM-2w", "RV-6", "AC-2",
        "BC-1X", "BB-1X", "OC-2", "GEB-7", "CEB-3", "NS-1X", "GE-7", "IR-2",
        "OD-1", "SD-1", "SD-1W", "IR-200", "NAM-1"
    };
    for (const auto& spec : BossBD2Sim::kExtraPedals)
        slotChoices.add(spec.hostPrefix);

    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const auto defaultId = static_cast<int>(BossBD2Sim::kDefaultModularSlots[static_cast<std::size_t>(s)]);
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(s)], 1 },
            "Slot " + juce::String(s + 1) + " Pedal",
            slotChoices,
            defaultId));
    }

    // Table-driven pedals. Version hint 2: they were added after the first release.
    for (const auto& spec : BossBD2Sim::kExtraPedals)
    {
        for (int i = 0; i < spec.numParams; ++i)
        {
            const auto& q = spec.params[static_cast<std::size_t>(i)];
            const juce::ParameterID pid { q.id, 2 };
            if (q.kind == BossBD2Sim::ExtraParamKind::Choice)
                params.push_back(std::make_unique<juce::AudioParameterChoice>(
                    pid, q.hostName, juce::StringArray::fromTokens(q.choices, "|", ""), juce::roundToInt(q.def)));
            else if (q.kind == BossBD2Sim::ExtraParamKind::Button)
                params.push_back(std::make_unique<juce::AudioParameterBool>(pid, q.hostName, false));
            else
                params.push_back(std::make_unique<juce::AudioParameterFloat>(
                    pid, q.hostName,
                    juce::NormalisableRange<float>(q.min, q.max, q.max - q.min > 2.0f ? 1.0f : 0.001f), q.def));
        }
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ spec.bypassId, 2 }, juce::String(spec.hostPrefix) + " Bypass", true));
    }

    return { params.begin(), params.end() };
}

juce::File PresetManager::getDefaultUserPresetsDirectory()
{
    auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    return base.getChildFile("Application Support")
        .getChildFile("JuniorAlmeidaAudio")
        .getChildFile("BossWazaPedalboard")
        .getChildFile("Presets");
#else
    return base.getChildFile("JuniorAlmeidaAudio")
        .getChildFile("BossWazaPedalboard")
        .getChildFile("Presets");
#endif
}

const std::vector<juce::String>& PresetManager::getAllMusicalParameterIds()
{
    static const std::vector<juce::String> ids = []
    {
        std::vector<juce::String> v;
        v.reserve(allParamDefaults().size() - 1);
        for (const auto& e : allParamDefaults())
        {
            if (juce::String(e.id) != "pedalRouting")
                v.emplace_back(e.id);
        }
        return v;
    }();
    return ids;
}

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsRef,
                             juce::File customUserDirectory)
    : apvts(apvtsRef),
      userPresetsDir(customUserDirectory != juce::File{} ? std::move(customUserDirectory)
                                                         : getDefaultUserPresetsDirectory())
{
    userPresetsDir.createDirectory();
    buildFactoryPresets();
    refreshUserPresets();
    captureCleanSnapshot();
}

void PresetManager::buildFactoryPresets()
{
    factoryPresets = {
        { "Init (Clean Board)",               "Clean & Dynamics",    true,  0, {} },
        { "Studio Clean Comp (IR-2 Twin)",    "Clean & Dynamics",    true,  1, {} },
        { "Boutique Edge",                    "Clean & Dynamics",    true,  2, {} },
        { "Classic Blues (BD-2w + IR-2)",     "Blues & Drive",       true,  3, {} },
        { "Waza Lead Stack (SD-1W + IR-200)", "Blues & Drive",       true,  4, {} },
        { "Vintage '77 OD-1 Crunch (IR-2)",   "Blues & Drive",       true,  5, {} },
        { "80s Dimension Clean (IR-200)",     "Modulation & Rotary", true,  6, {} },
        { "Classic CE-1 Chorus (IR-2)",       "Modulation & Rotary", true,  7, {} },
        { "Leslie Slow Swirl (IR-2)",         "Modulation & Rotary", true,  8, {} },
        { "Rotary Drive Solo (SD-1 + IR-2)",  "Modulation & Rotary", true,  9, {} },
        { "Eb Half-Step Drop (SD-1W + IR-200)","Pitch & Overtone",   true, 10, {} },
        { "12-String Shimmer (IR-2)",         "Pitch & Overtone",    true, 11, {} },
        { "Sub-Octave Blues (IR-2)",          "Pitch & Overtone",    true, 12, {} },
        { "Organ Overtone Pad (IR-2)",        "Pitch & Overtone",    true, 13, {} },
        { "Studio Room Blues (IR-2)",         "Delay & Reverb",      true, 14, {} },
        { "Cathedral Hall Clean",             "Delay & Reverb",      true, 15, {} },
        { "Vintage Spring Surf (IR-2 Twin)",  "Delay & Reverb",      true, 16, {} },
        { "Celestial Shimmer Pad (IR-200)",   "Delay & Reverb",      true, 17, {} },
        { "Studio Clean Twin (IR-200)",       "Complete Rigs (Amp & IR)", true, 18, {} },
        { "Katana Crunch FX Loop (SD-1W)",    "Complete Rigs (Amp & IR)", true, 19, {} },
        { "Brown Sound Lead (SD-1W + IR-2)",  "Complete Rigs (Amp & IR)", true, 20, {} },
        { "JC-120 80s Dimension (IR-200)",    "Complete Rigs (Amp & IR)", true, 21, {} },
        { "Guitar-to-Dreadnought (AC-22LX)",  "Acoustic Rigs",       true, 22, {} },
        { "Jumbo 12-String Studio",           "Acoustic Rigs",       true, 23, {} },
        { "Live Plugged Acoustic (Singer Pro)","Acoustic Rigs",      true, 24, {} },
        { "Ambient Acoustic Shimmer",         "Acoustic Rigs",       true, 25, {} },
        { "Vintage Motown P-Bass (IR-200)",   "Bass Rigs",           true, 26, {} },
        { "Modern Slap & Punch (IR-200)",     "Bass Rigs",           true, 27, {} },
        { "Analog Sub-Synth (OC-2 + IR-200)", "Bass Rigs",           true, 28, {} },
        { "Rock Grind Bass (IR-200 SVT)",     "Bass Rigs",           true, 29, {} },
        { "Tight High-Gain (NS-1X + SD-1 + IR-200)", "Studio Utilities", true, 30, {} },
        { "Mid-Boost Lead Solo (GE-7 + SD-1W + IR-2)","Studio Utilities", true, 31, {} },
        { "Whisper-Quiet Studio Clean (IR-200)",     "Studio Utilities", true, 32, {} },
        { "Custom Empty Board (Clean)",              "Studio Utilities", true, 33, {} },
        { "Vintage '77 OD-1 + Bassman (IR-200)",     "Complete Rigs (Amp & IR)", true, 34, {} },
        { "SD-1W Waza Plexi Stack (IR-200)",         "Complete Rigs (Amp & IR)", true, 35, {} },
        { "Boutique Vox Chime (IR-2 Diamond)",       "Complete Rigs (Amp & IR)", true, 36, {} },
        { "NAM-1 Neural Amp Studio Rig",             "Complete Rigs (Amp & IR)", true, 37, {} }
    };
    jassert(static_cast<int>(factoryPresets.size()) == kNumCoreFactoryPresets);

    int index = kNumCoreFactoryPresets;
    for (const auto& song : getSongPresets())
        factoryPresets.push_back({ juce::String::fromUTF8(song.song) + " - " + juce::String::fromUTF8(song.artist),
                                   kSongCategory, true, index++, {} });
}

const SongPreset* PresetManager::getSongForFactoryIndex(int factoryIndex)
{
    const auto& songs = getSongPresets();
    const int i       = factoryIndex - kNumCoreFactoryPresets;
    return i >= 0 && i < static_cast<int>(songs.size()) ? &songs[static_cast<std::size_t>(i)] : nullptr;
}

const SongPreset* PresetManager::getCurrentSong() const
{
    return currentIsFactory ? getSongForFactoryIndex(currentFactoryIndex) : nullptr;
}

void PresetManager::setUserIrPath(const juce::String& path, bool notify)
{
    userIrPath = path;
    if (notify && onUserIrPathChanged != nullptr && path.isNotEmpty())
        onUserIrPathChanged(juce::File(path));
}

void PresetManager::refreshUserPresets()
{
    userPresets.clear();
    if (!userPresetsDir.isDirectory())
        userPresetsDir.createDirectory();

    auto files = userPresetsDir.findChildFiles(juce::File::findFiles, false, "*.xml");
    files.sort();

    for (const auto& f : files)
    {
        juce::String pName = f.getFileNameWithoutExtension();
        if (auto xml = juce::XmlDocument::parse(f))
        {
            if (xml->hasAttribute("presetName"))
            {
                const auto parsedName = xml->getStringAttribute("presetName").trim();
                if (parsedName.isNotEmpty())
                    pName = parsedName;
            }
        }
        userPresets.push_back({ pName, "User Presets", false, -1, f });
    }

    std::sort(userPresets.begin(), userPresets.end(),
              [](const PresetInfo& a, const PresetInfo& b)
              {
                  return a.name.compareIgnoreCase(b.name) < 0;
              });
}

int PresetManager::getNumFactoryPresets() const noexcept
{
    return static_cast<int>(factoryPresets.size());
}

std::vector<PresetInfo> PresetManager::getAllPresets() const
{
    std::vector<PresetInfo> combined;
    combined.reserve(userPresets.size() + factoryPresets.size());
    combined.insert(combined.end(), userPresets.begin(), userPresets.end());
    combined.insert(combined.end(), factoryPresets.begin(), factoryPresets.end());
    return combined;
}

void PresetManager::applyPlainValue(const char* paramId, float plainValue)
{
    if (auto* param = apvts.getParameter(paramId))
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
}

void PresetManager::applyParameterSetWithDefaults(const std::vector<ParamPair>& overrides,
                                                  bool preserveRouting)
{
    std::unordered_map<std::string, float> targetValues;
    targetValues.reserve(allParamDefaults().size());
    for (const auto& d : allParamDefaults())
        targetValues[d.id] = d.neutralValue;

    for (const auto& o : overrides)
        targetValues[o.id] = o.plainValue;

    // Enforce single-instance rule if slot overrides contain duplicates
    std::array<bool, static_cast<std::size_t>(BossBD2Sim::PedalID::Count)> seenPedal {};
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const char* slotKey = BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(s)];
        int pidVal          = juce::jlimit(0, static_cast<int>(BossBD2Sim::PedalID::Count) - 1,
                                           juce::roundToInt(targetValues[slotKey]));
        if (pidVal > 0)
        {
            if (seenPedal[static_cast<std::size_t>(pidVal)])
                pidVal = 0;
            else
                seenPedal[static_cast<std::size_t>(pidVal)] = true;
        }
        targetValues[slotKey] = static_cast<float>(pidVal);
    }

    for (const auto& d : allParamDefaults())
    {
        if (preserveRouting && std::string(d.id) == "pedalRouting")
            continue;

        applyPlainValue(d.id, targetValues[d.id]);
    }

    if (onPresetLoaded != nullptr)
        onPresetLoaded();
}

void PresetManager::applySnapshotValues(const std::vector<std::pair<juce::String, float>>& snapshot,
                                          bool preserveRouting)
{
    for (const auto& kv : snapshot)
    {
        if (preserveRouting && kv.first == "pedalRouting")
            continue;
        applyPlainValue(kv.first.toRawUTF8(), kv.second);
    }
}

bool PresetManager::loadFactoryPreset(int factoryIndex, bool preserveRouting)
{
    if (factoryIndex < 0 || factoryIndex >= static_cast<int>(factoryPresets.size()))
        return false;

    const auto* song  = getSongForFactoryIndex(factoryIndex);
    const auto& pairs = song != nullptr ? song->values : getFactoryPresetOverrides(factoryIndex);
    std::vector<ParamPair> overrides;
    overrides.reserve(pairs.size());
    for (const auto& kv : pairs)
        overrides.push_back({ kv.first, kv.second });
    overrides.push_back({ "outputGain", song != nullptr ? song->outputGainDb
                                                         : kFactoryOutputGainDb[static_cast<std::size_t>(factoryIndex)] });

    applyParameterSetWithDefaults(overrides, preserveRouting);

    const auto& info      = factoryPresets[static_cast<std::size_t>(factoryIndex)];
    currentFactoryIndex   = factoryIndex;
    if (song == nullptr)
        hostProgramIndex = factoryIndex;
    currentIsFactory      = true;
    currentPresetName     = info.name;
    currentPresetCategory = info.category;
    currentPresetFile     = juce::File{};

    captureCleanSnapshot();
    return true;
}

bool PresetManager::loadInitPreset(bool preserveRouting)
{
    return loadFactoryPreset(0, preserveRouting);
}

bool PresetManager::loadPresetFromFile(const juce::File& file, bool preserveRouting)
{
    if (!file.existsAsFile())
        return false;

    auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr)
        return false;

    if (!applyXmlState(*xml, preserveRouting))
        return false;

    currentIsFactory  = false;
    currentPresetFile = file;
    if (xml->hasAttribute("presetName") && xml->getStringAttribute("presetName").trim().isNotEmpty())
        currentPresetName = xml->getStringAttribute("presetName").trim();
    else
        currentPresetName = file.getFileNameWithoutExtension();

    currentPresetCategory = xml->hasAttribute("category")
                                ? xml->getStringAttribute("category")
                                : "User Presets";

    captureCleanSnapshot();
    return true;
}

bool PresetManager::loadPreset(const PresetInfo& info, bool preserveRouting)
{
    if (info.isFactory)
        return loadFactoryPreset(info.factoryIndex, preserveRouting);

    return loadPresetFromFile(info.file, preserveRouting);
}

bool PresetManager::loadPresetByCombinedIndex(int combinedIndex, bool preserveRouting)
{
    const auto all = getAllPresets();
    if (combinedIndex < 0 || combinedIndex >= static_cast<int>(all.size()))
        return false;

    return loadPreset(all[static_cast<std::size_t>(combinedIndex)], preserveRouting);
}

bool PresetManager::savePresetToFile(const juce::File& file,
                                     const juce::String& presetName,
                                     const juce::String& category)
{
    file.getParentDirectory().createDirectory();

    const juce::String cleanName = presetName.trim().isNotEmpty()
                                       ? presetName.trim()
                                       : file.getFileNameWithoutExtension();

    const auto state = apvts.copyState();
    auto xml         = state.createXml();
    if (xml == nullptr)
        return false;

    xml->setAttribute("schemaVersion", "4");
    xml->setAttribute("userIrPath", userIrPath);
    xml->setAttribute("presetName", cleanName);
    xml->setAttribute("category", category);
    xml->setAttribute("isFactory", "false");

    if (!xml->writeTo(file))
        return false;

    currentIsFactory      = false;
    currentPresetName     = cleanName;
    currentPresetCategory = category;
    currentPresetFile     = file;

    captureCleanSnapshot();
    return true;
}

bool PresetManager::saveUserPreset(const juce::String& presetName)
{
    const juce::String trimmed = presetName.trim();
    if (trimmed.isEmpty())
        return false;

    userPresetsDir.createDirectory();
    const juce::String legalName = juce::File::createLegalFileName(trimmed);
    const juce::File targetFile  = userPresetsDir.getChildFile(legalName + ".xml");

    if (!savePresetToFile(targetFile, trimmed, "User Presets"))
        return false;

    refreshUserPresets();
    return true;
}

bool PresetManager::saveCurrentUserPreset()
{
    if (currentIsFactory || currentPresetFile == juce::File{})
        return false;

    const bool ok = savePresetToFile(currentPresetFile, currentPresetName, "User Presets");
    if (ok)
        refreshUserPresets();
    return ok;
}

bool PresetManager::deleteCurrentUserPreset()
{
    if (currentIsFactory || !currentPresetFile.existsAsFile())
        return false;

    if (!currentPresetFile.deleteFile())
        return false;

    refreshUserPresets();
    return loadInitPreset(true);
}

bool PresetManager::revertToSaved(bool preserveRouting)
{
    if (!currentIsFactory && currentPresetFile.existsAsFile())
        return loadPresetFromFile(currentPresetFile, preserveRouting);

    if (currentIsFactory && currentFactoryIndex >= 0)
        return loadFactoryPreset(currentFactoryIndex, preserveRouting);

    applySnapshotValues(cleanSnapshot, preserveRouting);
    captureCleanSnapshot();
    return true;
}

bool PresetManager::applyXmlState(const juce::XmlElement& xml, bool preserveRouting)
{
    if (!xml.hasTagName(apvts.state.getType()))
        return false;

    // Legacy v1/v2 XMLs without slot_*_id naturally inherit kDefaultModularSlots from the neutral values
    std::unordered_map<std::string, float> parsedValues;
    for (const auto* child : xml.getChildIterator())
    {
        if (child != nullptr && child->hasTagName("PARAM"))
        {
            const auto idStr = child->getStringAttribute("id");
            if (idStr.isNotEmpty() && child->hasAttribute("value"))
                parsedValues[idStr.toStdString()] = static_cast<float>(child->getDoubleAttribute("value"));
        }
    }

    // Backward-compatible migration:
    // - v2.3 (routingVersion < 2) saved "All (Chain)" as pedalRouting=20
    // - v2.4 (routingVersion == 2) saved "All (Chain)" as pedalRouting=25
    const int routingVer = xml.getIntAttribute("routingVersion", 1);
    if (routingVer < 3)
    {
        const auto itRoute = parsedValues.find("pedalRouting");
        if (itRoute != parsedValues.end())
        {
            const int rVal = juce::roundToInt(itRoute->second);
            const bool hasV24Params = parsedValues.count("ir200_amp_type") > 0
                                   || parsedValues.count("od1_drive") > 0
                                   || parsedValues.count("sd1_drive") > 0
                                   || parsedValues.count("sd1w_drive") > 0;
            if (routingVer < 2 && !hasV24Params && rVal == 20)
                itRoute->second = static_cast<float>(kAllChainIdx);
            else if (routingVer == 2 && rVal == 25)
                itRoute->second = static_cast<float>(kAllChainIdx);
        }
    }

    // The first EX-4 had two more structures where the original's SERIAL2 and PARALLEL2 are now:
    // 1 (2 / 3) 4 and 1-2 (3 / 4). Both are a PARALLEL1 with the blocks in other lanes.
    if (const auto it = parsedValues.find("ex4_structure"); it != parsedValues.end() && parsedValues.count("ex4_order") == 0)
    {
        const int old = juce::roundToInt(it->second);
        if (old == 2 || old == 3)
        {
            it->second = 1.0f;
            parsedValues["ex4_b1_lane"] = 0.0f;
            parsedValues["ex4_b2_lane"] = old == 2 ? 1.0f : 0.0f;
            parsedValues["ex4_b3_lane"] = old == 2 ? 2.0f : 1.0f;
            parsedValues["ex4_b4_lane"] = old == 2 ? 3.0f : 2.0f;
        }
        else if (old == 1) // 1-2 beside 3-4
            for (int b = 0; b < 4; ++b)
                parsedValues["ex4_b" + std::to_string(b + 1) + "_lane"] = b < 2 ? 1.0f : 2.0f;
    }

    std::vector<ParamPair> overrides;
    overrides.reserve(parsedValues.size());
    for (const auto& kv : parsedValues)
        overrides.push_back({ kv.first.c_str(), kv.second });

    applyParameterSetWithDefaults(overrides, preserveRouting);

    // schemaVersion 4: User IR path (older schemas simply lack the attribute)
    if (xml.hasAttribute("userIrPath") && xml.getStringAttribute("userIrPath").isNotEmpty())
        setUserIrPath(xml.getStringAttribute("userIrPath"), true);

    if (xml.hasAttribute("presetName") && xml.getStringAttribute("presetName").trim().isNotEmpty())
        currentPresetName = xml.getStringAttribute("presetName").trim();

    if (xml.hasAttribute("category") && xml.getStringAttribute("category").trim().isNotEmpty())
        currentPresetCategory = xml.getStringAttribute("category").trim();

    if (xml.hasAttribute("isFactory"))
    {
        const bool isFact = xml.getBoolAttribute("isFactory", true);
        currentIsFactory  = isFact;
        if (isFact)
        {
            for (const auto& fp : factoryPresets)
            {
                if (fp.name == currentPresetName)
                {
                    currentFactoryIndex = fp.factoryIndex;
                    if (fp.factoryIndex < kNumCoreFactoryPresets)
                        hostProgramIndex = fp.factoryIndex;
                    break;
                }
            }
        }
        else if (xml.hasAttribute("presetFile"))
        {
            const juce::File f(xml.getStringAttribute("presetFile"));
            if (f.existsAsFile())
                currentPresetFile = f;
        }
    }

    captureCleanSnapshot();
    return true;
}

std::unique_ptr<juce::XmlElement> PresetManager::createStateXml() const
{
    const auto state = apvts.copyState();
    auto xml         = state.createXml();
    if (xml != nullptr)
    {
        xml->setAttribute("schemaVersion", "4");
        xml->setAttribute("routingVersion", "3");
        xml->setAttribute("userIrPath", userIrPath);
        xml->setAttribute("presetName", currentPresetName);
        xml->setAttribute("category", currentPresetCategory);
        xml->setAttribute("isFactory", currentIsFactory ? "true" : "false");
        if (!currentIsFactory && currentPresetFile != juce::File{})
            xml->setAttribute("presetFile", currentPresetFile.getFullPathName());
    }
    return xml;
}

void PresetManager::captureCleanSnapshot()
{
    const auto& ids = getAllMusicalParameterIds();
    cleanSnapshot.clear();
    cleanSnapshot.reserve(ids.size());

    for (const auto& id : ids)
    {
        if (const auto* raw = apvts.getRawParameterValue(id))
            cleanSnapshot.emplace_back(id, raw->load(std::memory_order_relaxed));
    }
}

bool PresetManager::isDirty() const
{
    if (cleanSnapshot.empty())
        return false;

    for (const auto& kv : cleanSnapshot)
    {
        if (const auto* raw = apvts.getRawParameterValue(kv.first))
        {
            const float cur = raw->load(std::memory_order_relaxed);
            if (std::abs(cur - kv.second) > 1e-4f)
                return true;
        }
    }
    return false;
}

std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> PresetManager::getCurrentSlots() const
{
    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> slots {};
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const auto idx = static_cast<std::size_t>(s);
        if (const auto* raw = apvts.getRawParameterValue(BossBD2Sim::kSlotParamIds[idx]))
        {
            const int v = juce::jlimit(0, static_cast<int>(BossBD2Sim::PedalID::Count) - 1,
                                       juce::roundToInt(raw->load(std::memory_order_relaxed)));
            slots[idx] = static_cast<BossBD2Sim::PedalID>(v);
        }
    }
    return slots;
}

int PresetManager::findPedalSlot(BossBD2Sim::PedalID id) const
{
    if (id == BossBD2Sim::PedalID::Empty)
        return -1;

    const auto slots = getCurrentSlots();
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        if (slots[static_cast<std::size_t>(s)] == id)
            return s;
    }
    return -1;
}

int PresetManager::findFirstEmptySlot() const
{
    const auto slots = getCurrentSlots();
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        if (slots[static_cast<std::size_t>(s)] == BossBD2Sim::PedalID::Empty)
            return s;
    }
    return -1;
}

void PresetManager::syncPx1PositionFromSlots()
{
    const int pxSlot  = findPedalSlot(BossBD2Sim::PedalID::PX1);
    const int bd2Slot = findPedalSlot(BossBD2Sim::PedalID::BD2W);
    if (pxSlot >= 0 && bd2Slot >= 0)
    {
        const float wantPos = (pxSlot < bd2Slot) ? 0.0f : 1.0f;
        if (const auto* raw = apvts.getRawParameterValue("px1_position"))
        {
            if (std::abs(raw->load(std::memory_order_relaxed) - wantPos) > 0.25f)
                applyPlainValue("px1_position", wantPos);
        }
    }
}

void PresetManager::assignPedalToSlot(int targetSlot, BossBD2Sim::PedalID pedalId)
{
    if (targetSlot < 0 || targetSlot >= BossBD2Sim::kNumModularSlots)
        return;

    const auto slots       = getCurrentSlots();
    const auto currentAtDst = slots[static_cast<std::size_t>(targetSlot)];
    if (currentAtDst == pedalId)
        return;

    if (pedalId != BossBD2Sim::PedalID::Empty)
    {
        const int existingSlot = findPedalSlot(pedalId);
        if (existingSlot >= 0 && existingSlot != targetSlot)
        {
            // Single-instance rule: clean swap with the slot currently holding pedalId
            applyPlainValue(BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(existingSlot)],
                            static_cast<float>(static_cast<int>(currentAtDst)));
        }
    }

    applyPlainValue(BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(targetSlot)],
                    static_cast<float>(static_cast<int>(pedalId)));
    syncPx1PositionFromSlots();
}

void PresetManager::swapSlots(int slotA, int slotB)
{
    if (slotA < 0 || slotA >= BossBD2Sim::kNumModularSlots
        || slotB < 0 || slotB >= BossBD2Sim::kNumModularSlots
        || slotA == slotB)
        return;

    const auto slots = getCurrentSlots();
    const auto aId   = slots[static_cast<std::size_t>(slotA)];
    const auto bId   = slots[static_cast<std::size_t>(slotB)];

    applyPlainValue(BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(slotA)],
                    static_cast<float>(static_cast<int>(bId)));
    applyPlainValue(BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(slotB)],
                    static_cast<float>(static_cast<int>(aId)));
    syncPx1PositionFromSlots();
}

void PresetManager::removePedalFromSlot(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= BossBD2Sim::kNumModularSlots)
        return;

    applyPlainValue(BossBD2Sim::kSlotParamIds[static_cast<std::size_t>(slotIndex)],
                    static_cast<float>(static_cast<int>(BossBD2Sim::PedalID::Empty)));
}

int PresetManager::getCurrentCombinedIndex() const
{
    const auto all = getAllPresets();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        const auto& p = all[i];
        if (!currentIsFactory && !p.isFactory && p.file == currentPresetFile)
            return static_cast<int>(i);
        if (currentIsFactory && p.isFactory && p.factoryIndex == currentFactoryIndex)
            return static_cast<int>(i);
    }
    return static_cast<int>(userPresets.size()) + currentFactoryIndex;
}

int PresetManager::countActivePedals() const
{
    int count = 0;
    const auto slots = getCurrentSlots();
    std::array<bool, static_cast<std::size_t>(BossBD2Sim::PedalID::Count)> counted {};

    for (const auto id : slots)
    {
        const int idx = static_cast<int>(id);
        if (idx <= 0 || idx >= static_cast<int>(BossBD2Sim::PedalID::Count) || counted[static_cast<std::size_t>(idx)])
            continue;

        counted[static_cast<std::size_t>(idx)] = true;
        if (const auto* meta = BossBD2Sim::getPedalMetadata(id))
        {
            if (const auto* raw = apvts.getRawParameterValue(meta->bypassParamId))
            {
                const float v = raw->load(std::memory_order_relaxed);
                const bool isActive = (id == BossBD2Sim::PedalID::NAM) ? (v >= 0.5f) : (v < 0.5f);
                if (isActive)
                    ++count;
            }
        }
    }
    return count;
}

} // namespace BossBD2Sim::Presets
