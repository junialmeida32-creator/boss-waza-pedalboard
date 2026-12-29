#pragma once

#include <array>
#include <cstddef>
#include <memory>

namespace BossBD2Sim
{

/** Groups of the effects that fit in a block of the EX-4; they also pick the block's colour. */
enum class FxGroup : int { Dynamics, Pitch, Acoustic, Drive, EqFilter, Modulation, Time, Count };

inline constexpr std::array<const char*, static_cast<std::size_t>(FxGroup::Count)> kFxGroupNames {{
    "Dinâmica", "Afinação", "Violão", "Drive e fuzz", "Equalizador e filtro", "Modulação", "Delay e reverb"
}};

/** Processors behind the effects. Several effects can share one. */
enum class FxEngine : int
{
    CS3, CP1X, Limiter, SlowGear, Pitch, OC2, AC2, AD2, Drive, DS1, MT2, HM2, OD1X, DS1X, FZ2,
    ParaEq, Enhancer, SweepWah, PedalWah, Humanizer, CE2, DC2, Flanger, Phaser, Vibe, Rotary,
    Vibrato, Tremolo, Pan, Ring, Slicer, Delay, DM2, RE2, RV6, Count
};

struct FxKnob
{
    const char* label  = nullptr; // Portuguese; nullptr = knob not used
    float def          = 0.5f;    // 0..1
    int target         = 0;       // parameter of the engine
    float lo = 0.0f, hi = 1.0f;   // engine value at 0 and 1
    const char* choices = nullptr; // '|' separated, evenly spread over 0..1
    const char* unit    = nullptr; // "ST", "ms" (0..1 on the delay's scale)
};

inline constexpr int kFxKnobs = 6;

struct FxType
{
    const char* host; // English, in the DAW's list
    const char* name; // Portuguese, on the screen
    FxGroup group;
    FxEngine engine;
    int fixedParam;   // engine parameter that tells variants apart, or -1
    float fixedValue;
    std::array<FxKnob, kFxKnobs> knobs;
};

namespace fxdetail
{
constexpr std::array<FxKnob, kFxKnobs> driveKnobs(float drive = 0.5f)
{
    return {{ { "DRIVE", drive, 0 }, { "TOM", 0.5f, 1 }, { "VOLUME", 0.5f, 2 }, { "GRAVES", 0.5f, 3 }, { "DIRETO", 0.0f, 5 }, {} }};
}
constexpr FxType drive(const char* host, const char* name, int variant, float def = 0.5f)
{
    return { host, name, FxGroup::Drive, FxEngine::Drive, 4, static_cast<float>(variant), driveKnobs(def) };
}
} // namespace fxdetail

inline constexpr int kNumFxDriveVariants = 28;

/** The position in this list is saved in sessions and presets: never reorder, only append. */
inline constexpr auto kFxTypes = std::to_array<FxType>({
    { "Compressor", "Compressor", FxGroup::Dynamics, FxEngine::CS3, -1, 0.0f, {{ { "SUSTENT.", 0.5f, 3 }, { "ATAQUE", 0.5f, 2 }, { "VOLUME", 0.5f, 0 }, { "TOM", 0.5f, 1 } }} },
    { "Studio Comp", "Compressor X", FxGroup::Dynamics, FxEngine::CP1X, -1, 0.0f, {{ { "COMPRES.", 0.5f, 3 }, { "ATAQUE", 0.5f, 1 }, { "VOLUME", 0.5f, 0 }, { "TAXA", 0.5f, 2 } }} },
    { "Limiter", "Limitador", FxGroup::Dynamics, FxEngine::Limiter, -1, 0.0f, {{ { "LIMIAR", 0.5f, 0 }, { "SOLTURA", 0.4f, 1 }, { "VOLUME", 0.5f, 2 } }} },
    { "Slow Gear", "Ataque lento", FxGroup::Dynamics, FxEngine::SlowGear, -1, 0.0f, {{ { "SENSIB.", 0.5f, 0 }, { "SUBIDA", 0.4f, 1 }, { "VOLUME", 0.5f, 2 } }} },
    { "Pitch Shift", "Transpositor", FxGroup::Pitch, FxEngine::Pitch, -1, 0.0f, {{ { "VOZ 1", 0.75f, 0, -24.0f, 24.0f, nullptr, "ST" }, { "VOLUME 1", 0.6f, 1 }, { "DIRETO", 0.7f, 2 }, { "VOZ 2", 0.5f, 3, -24.0f, 24.0f, nullptr, "ST" }, { "VOLUME 2", 0.0f, 4 }, { "FINO", 0.5f, 5, -50.0f, 50.0f, nullptr, "cent" } }} },
    { "Tune Down", "Afinação baixa", FxGroup::Pitch, FxEngine::Pitch, 2, 0.0f, {{ { "TOM", 0.8333333f, 0, -12.0f, 0.0f, nullptr, "ST" }, { "VOLUME", 0.7f, 1 } }} },
    { "Octave", "Oitavador", FxGroup::Pitch, FxEngine::OC2, -1, 0.0f, {{ { "OITAVA 2", 0.3f, 2 }, { "OITAVA 1", 0.6f, 1 }, { "DIRETO", 0.7f, 0 } }} },
    { "Acoustic Sim", "Simul. de violão", FxGroup::Acoustic, FxEngine::AC2, 3, 0.0f, {{ { "CORPO", 0.55f, 1 }, { "BRILHO", 0.55f, 2 }, { "VOLUME", 0.55f, 0 }, { "MODO", 0.0f, 3, 0.0f, 3.0f, "Padrão|Jumbo|Realce|Piezo" } }} },
    { "Acoustic Resonance", "Ressonância", FxGroup::Acoustic, FxEngine::AD2, -1, 0.0f, {{ { "RESSON.", 0.5f, 0 }, { "AMBIÊNCIA", 0.0f, 1 }, { "NOTCH", 0.0f, 2 } }} },
    fxdetail::drive("Mid Boost", "Reforço de médios", 0),
    fxdetail::drive("Clean Boost", "Reforço limpo", 1),
    fxdetail::drive("Treble Boost", "Reforço de agudos", 2),
    fxdetail::drive("Natural OD", "Drive natural", 3),
    fxdetail::drive("Warm OD", "Drive quente", 4),
    fxdetail::drive("Blues OD", "Drive de blues", 5),
    fxdetail::drive("Overdrive", "Overdrive", 6),
    fxdetail::drive("Crunch", "Crunch", 7),
    fxdetail::drive("T-Scream", "Screamer", 8),
    fxdetail::drive("Turbo OD", "Drive turbo", 9),
    fxdetail::drive("Centa OD", "Centauro", 10, 0.35f),
    { "X-OD", "OverDrive X", FxGroup::Drive, FxEngine::OD1X, -1, 0.0f, {{ { "DRIVE", 0.5f, 3 }, { "GRAVES", 0.5f, 1 }, { "VOLUME", 0.5f, 0 }, { "AGUDOS", 0.5f, 2 } }} },
    { "Dist", "Distorção", FxGroup::Drive, FxEngine::DS1, -1, 0.0f, {{ { "DISTORÇÃO", 0.5f, 2 }, { "TOM", 0.5f, 0 }, { "VOLUME", 0.5f, 1 } }} },
    fxdetail::drive("Fat DS", "Distorção gorda", 11),
    fxdetail::drive("Lead DS", "Distorção de solo", 12),
    fxdetail::drive("Rat", "Rato", 13),
    fxdetail::drive("Guv DS", "Britânica", 14),
    fxdetail::drive("Dist+", "Distorção mais", 15),
    { "X-Dist", "Distortion X", FxGroup::Drive, FxEngine::DS1X, -1, 0.0f, {{ { "DISTORÇÃO", 0.5f, 3 }, { "GRAVES", 0.5f, 1 }, { "VOLUME", 0.5f, 0 }, { "AGUDOS", 0.5f, 2 } }} },
    fxdetail::drive("Metal DS", "Metal", 16),
    { "Metal Zone", "Metal Zone", FxGroup::Drive, FxEngine::MT2, -1, 0.0f, {{ { "DISTORÇÃO", 0.5f, 5 }, { "MÉDIOS", 0.5f, 3 }, { "VOLUME", 0.5f, 0 }, { "GRAVES", 0.5f, 1 }, { "AGUDOS", 0.5f, 2 }, { "FREQ. MÉD.", 0.4f, 4 } }} },
    { "Heavy Metal", "Heavy Metal", FxGroup::Drive, FxEngine::HM2, -1, 0.0f, {{ { "DISTORÇÃO", 0.5f, 3 }, { "GRAVES", 0.5f, 1 }, { "VOLUME", 0.5f, 0 }, { "AGUDOS", 0.5f, 2 } }} },
    fxdetail::drive("Metal Core", "Metalcore", 17),
    { "Hyper Fuzz", "Hiper fuzz", FxGroup::Drive, FxEngine::FZ2, 4, 0.0f, {{ { "GANHO", 0.5f, 3 }, { "GRAVES", 0.5f, 1 }, { "VOLUME", 0.5f, 0 }, { "AGUDOS", 0.5f, 2 }, { "MODO", 0.0f, 4, 0.0f, 2.0f, "Fuzz I|Fuzz II|Reforço" } }} },
    fxdetail::drive("Oct Fuzz", "Fuzz com oitava", 18, 0.6f),
    fxdetail::drive("60s Fuzz", "Fuzz anos 60", 19, 0.6f),
    fxdetail::drive("Muff Fuzz", "Fuzz muff", 20, 0.6f),
    fxdetail::drive("Bass OD", "Drive de baixo", 21),
    fxdetail::drive("Bass DS", "Distorção de baixo", 22),
    fxdetail::drive("Bass DI", "DI de baixo", 23, 0.35f),
    fxdetail::drive("Bass Driver DI", "Pré de baixo", 24),
    fxdetail::drive("Hi Band Drive", "Drive nos agudos", 25),
    fxdetail::drive("Bass MT", "Metal de baixo", 26),
    fxdetail::drive("Bass Fuzz", "Fuzz de baixo", 27, 0.6f),
    { "Parametric EQ", "Equal. paramétrico", FxGroup::EqFilter, FxEngine::ParaEq, -1, 0.0f, {{ { "GRAVES", 0.5f, 0 }, { "MÉDIOS", 0.5f, 1 }, { "AGUDOS", 0.5f, 2 }, { "FREQ. MÉD.", 0.4f, 3 }, { "LARGURA", 0.5f, 4 }, { "VOLUME", 0.5f, 5 } }} },
    { "Enhancer", "Realçador", FxGroup::EqFilter, FxEngine::Enhancer, -1, 0.0f, {{ { "GRAVES", 0.4f, 0 }, { "AGUDOS", 0.5f, 1 }, { "VOLUME", 0.5f, 2 } }} },
    { "Touch Wah", "Wah de toque", FxGroup::EqFilter, FxEngine::SweepWah, 6, 0.0f, {{ { "SENSIB.", 0.5f, 0 }, { "FREQ.", 0.3f, 1 }, { "RESSON.", 0.5f, 2 }, { "SOLTURA", 0.4f, 3 }, { "VARREDURA", 0.0f, 4, 0.0f, 1.0f, "Sobe|Desce" }, { "DIRETO", 0.0f, 5 } }} },
    { "Auto Wah", "Wah automático", FxGroup::EqFilter, FxEngine::SweepWah, 6, 1.0f, {{ { "VELOC.", 0.4f, 3 }, { "PROFUND.", 0.6f, 0 }, { "FREQ.", 0.3f, 1 }, { "RESSON.", 0.5f, 2 }, { "DIRETO", 0.0f, 5 } }} },
    { "Env Filter", "Filtro de toque", FxGroup::EqFilter, FxEngine::SweepWah, 6, 2.0f, {{ { "SENSIB.", 0.5f, 0 }, { "FREQ.", 0.2f, 1 }, { "RESSON.", 0.5f, 2 }, { "SOLTURA", 0.4f, 3 }, { "VARREDURA", 0.0f, 4, 0.0f, 1.0f, "Sobe|Desce" }, { "DIRETO", 0.0f, 5 } }} },
    { "Wah", "Wah de pé", FxGroup::EqFilter, FxEngine::PedalWah, -1, 0.0f, {{ { "POSIÇÃO", 0.5f, 0 }, { "VOZ", 0.0f, 1, 0.0f, 1.0f, "Vintage|Encorpado" }, { "VOLUME", 0.5f, 2 } }} },
    { "Humanizer", "Vogais", FxGroup::EqFilter, FxEngine::Humanizer, -1, 0.0f, {{ { "VELOC.", 0.35f, 0 }, { "VOGAL 1", 0.0f, 1, 0.0f, 4.0f, "a|e|i|o|u" }, { "VOGAL 2", 0.5f, 2, 0.0f, 4.0f, "a|e|i|o|u" }, { "VOLUME", 0.5f, 3 }, { "MODO", 0.0f, 4, 0.0f, 1.0f, "Automático|Toque" } }} },
    { "Chorus", "Chorus", FxGroup::Modulation, FxEngine::CE2, 2, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.5f, 1 }, { "MODO", 0.0f, 2, 0.0f, 2.0f, "Padrão|Chorus 1|Vibrato" } }} },
    { "Dimension", "Dimensão", FxGroup::Modulation, FxEngine::DC2, 1, 0.0f, {{ { "BOTÃO", 0.3333333f, 0, 0.0f, 3.0f, "1|2|3|4" }, { "VOZ", 0.0f, 1, 0.0f, 1.0f, "Padrão|Estúdio" } }} },
    { "Flanger", "Flanger", FxGroup::Modulation, FxEngine::Flanger, -1, 0.0f, {{ { "VELOC.", 0.35f, 0 }, { "PROFUND.", 0.6f, 1 }, { "RESSON.", 0.5f, 3 }, { "MANUAL", 0.4f, 2 }, { "MODO", 0.0f, 4, 0.0f, 2.0f, "Padrão|Ultra|Gate e pan" } }} },
    { "Phaser", "Phaser", FxGroup::Modulation, FxEngine::Phaser, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.7f, 1 }, { "RESSON.", 0.4f, 2 }, { "ESTÁGIOS", 0.0f, 3, 0.0f, 6.0f, "4|8|10|12|Descida|Subida|Degraus" } }} },
    { "Classic Vibe", "Vibe clássico", FxGroup::Modulation, FxEngine::Vibe, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.6f, 1 }, { "VOLUME", 0.5f, 2 }, { "MODO", 0.0f, 3, 0.0f, 1.0f, "Chorus|Vibrato" } }} },
    { "Rotary", "Caixa rotativa", FxGroup::Modulation, FxEngine::Rotary, 4, 0.0f, {{ { "GIRO", 0.0f, 4, 0.0f, 1.0f, "Lento|Rápido" }, { "DRIVE", 0.2f, 1 }, { "VOLUME", 0.5f, 0 }, { "LENTO", 0.5f, 2 }, { "RÁPIDO", 0.5f, 3 } }} },
    { "Vibrato", "Vibrato", FxGroup::Modulation, FxEngine::Vibrato, -1, 0.0f, {{ { "VELOC.", 0.5f, 0 }, { "PROFUND.", 0.4f, 1 }, { "VOLUME", 0.5f, 2 } }} },
    { "Tremolo", "Tremolo", FxGroup::Modulation, FxEngine::Tremolo, -1, 0.0f, {{ { "VELOC.", 0.5f, 0 }, { "PROFUND.", 0.6f, 2 }, { "ONDA", 0.0f, 1 } }} },
    { "Pan", "Pan", FxGroup::Modulation, FxEngine::Pan, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.7f, 1 }, { "ONDA", 0.0f, 2 } }} },
    { "Ring Mod", "Modul. em anel", FxGroup::Modulation, FxEngine::Ring, -1, 0.0f, {{ { "FREQ.", 0.4f, 0 }, { "EFEITO", 0.6f, 1 }, { "DIRETO", 0.4f, 2 }, { "OSCILAÇÃO", 0.0f, 3 } }} },
    { "Slicer", "Fatiador", FxGroup::Modulation, FxEngine::Slicer, -1, 0.0f, {{ { "PADRÃO", 0.0f, 0, 0.0f, 7.0f, "1|2|3|4|5|6|7|8" }, { "VELOC.", 0.5f, 1 }, { "DURAÇÃO", 0.5f, 2 }, { "ATAQUE", 0.1f, 3 }, { "DIRETO", 0.0f, 4 } }} },
    { "Delay", "Delay", FxGroup::Time, FxEngine::Delay, -1, 0.0f, {{ { "TEMPO", 0.6f, 2, 0.0f, 1.0f, nullptr, "ms" }, { "REPETIÇÕES", 0.35f, 1 }, { "VOLUME", 0.5f, 0 }, { "MODO", 0.0f, 3, 0.0f, 7.0f, "Padrão|Analógico|Fita|Quente|Reverso|Com reverb|Shimmer|Modulado" } }} },
    { "Analog Delay", "Delay analógico", FxGroup::Time, FxEngine::DM2, 3, 0.0f, {{ { "TEMPO", 0.5f, 0 }, { "REPETIÇÕES", 0.4f, 2 }, { "ECO", 0.5f, 1 }, { "MODO", 0.0f, 3, 0.0f, 1.0f, "Padrão|Custom" } }} },
    { "Tape Echo", "Eco de fita", FxGroup::Time, FxEngine::RE2, -1, 0.0f, {{ { "TEMPO", 0.5f, 0 }, { "REPETIÇÕES", 0.45f, 2 }, { "ECO", 0.5f, 4 }, { "REVERB", 0.3f, 5 }, { "OSCILAÇÃO", 0.3f, 1 }, { "MODO", 0.0f, 6, 0.0f, 10.0f, "1|2|3|4|5|6|7|8|9|10|11" } }} },
    { "Reverb", "Reverb", FxGroup::Time, FxEngine::RV6, 3, 0.0f, {{ { "TEMPO", 0.5f, 2 }, { "TOM", 0.5f, 1 }, { "VOLUME", 0.4f, 0 }, { "MODO", 0.0f, 3, 0.0f, 4.0f, "Sala|Salão|Placa|Mola|Shimmer" } }} },
});

/** The same English names, in the same order, for the choice parameters. */
inline constexpr const char* kFxHostChoices =
    "Compressor|Studio Comp|Limiter|Slow Gear|Pitch Shift|Tune Down|Octave|Acoustic Sim|Acoustic Resonance"
    "|Mid Boost|Clean Boost|Treble Boost|Natural OD|Warm OD|Blues OD|Overdrive|Crunch|T-Scream|Turbo OD"
    "|Centa OD|X-OD|Dist|Fat DS|Lead DS|Rat|Guv DS|Dist+|X-Dist|Metal DS|Metal Zone|Heavy Metal|Metal Core"
    "|Hyper Fuzz|Oct Fuzz|60s Fuzz|Muff Fuzz|Bass OD|Bass DS|Bass DI|Bass Driver DI|Hi Band Drive|Bass MT"
    "|Bass Fuzz|Parametric EQ|Enhancer|Touch Wah|Auto Wah|Env Filter|Wah|Humanizer|Chorus|Dimension|Flanger"
    "|Phaser|Classic Vibe|Rotary|Vibrato|Tremolo|Pan|Ring Mod|Slicer|Delay|Analog Delay|Tape Echo|Reverb"
    "";

inline constexpr int kNumFxTypes = static_cast<int>(kFxTypes.size());
inline constexpr int kNumFxBlocks = 4;

/** Parameters of the EX-4: output level, structure, then per block: on, type, six knobs. */
inline constexpr int kEx4FirstBlockParam = 2, kEx4ParamsPerBlock = 2 + kFxKnobs;

enum class PedalID : int;

namespace DSP
{
class ExtraPedal;
[[nodiscard]] std::unique_ptr<ExtraPedal> createTimeModPedal(PedalID id); // BF-3, PH-3, FZ-2, DD-8, RE-2
[[nodiscard]] std::unique_ptr<ExtraPedal> createEX4();
} // namespace DSP

} // namespace BossBD2Sim
