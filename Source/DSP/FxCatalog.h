#pragma once

#include <algorithm>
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
    Vibrato, Tremolo, Pan, Ring, Slicer, Delay, DM2, RE2, RV6,
    // The rest of the original's list
    Comp, BC1X, BB1X, Harmonist, PolyOctave, Bend, Defretter, Body, Sitar, Synth, GraphicEq, FullEq, WahTypes,
    Feedbacker, Chorus, BassFlanger, VintagePhaser, SmartRing, DelayTypes, StudioVerb, Count
};

struct FxKnob
{
    const char* label  = nullptr; // Portuguese; nullptr = knob not used
    float def          = 0.5f;    // 0..1
    int target         = 0;       // parameter of the engine
    float lo = 0.0f, hi = 1.0f;   // engine value at 0 and 1
    const char* choices = nullptr; // '|' separated, evenly spread over 0..1
    const char* unit    = nullptr; // "ST", "ms" (0..1 on the delay's scale), "dB" (20 each way), "deg" (scale steps),
                                   // or for a knob that takes the tempo over: "tempoT" / "tempoHz"
};

inline constexpr int kFxKnobs = 12; // shown three at a time, as on the original

/** Notes for the knobs that follow the tempo, and their length in beats. The first one leaves the time free. */
inline constexpr const char* kFxNotes = "Livre|1/1|1/2|1/4 P|1/4|1/8 P|1/4 T|1/8|1/8 T|1/16";
inline constexpr std::array<float, 10> kFxNoteBeats {{ 0.0f, 4.0f, 2.0f, 1.5f, 1.0f, 0.75f, 0.6666667f, 0.5f, 0.3333333f, 0.25f }};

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
/** NOTA: replaces the engine's time (lo * hi^x seconds) or speed (lo * hi^x Hz) by a note of the memory's tempo. */
constexpr FxKnob noteTime(int target, float lo, float hi) { return { "NOTA", 0.0f, target, lo, hi, kFxNotes, "tempoT" }; }
constexpr FxKnob noteHz(int target, float lo, float hi) { return { "NOTA", 0.0f, target, lo, hi, kFxNotes, "tempoHz" }; }
constexpr FxKnob shift(const char* label, float def, int target) { return { label, def, target, -14.0f, 14.0f, nullptr, "deg" }; }
constexpr FxKnob gain(const char* label, int target) { return { label, 0.5f, target, 0.0f, 1.0f, nullptr, "dB" }; }

constexpr FxType comp(const char* host, const char* name, int variant)
{
    return { host, name, FxGroup::Dynamics, FxEngine::Comp, 4, static_cast<float>(variant),
             {{ { variant < 4 ? "SUSTENT." : "LIMIAR", 0.5f, 0 }, { "ATAQUE", 0.5f, 1 }, { "VOLUME", 0.5f, 2 }, { "TOM", 0.5f, 3 }, { "SOLTURA", 0.5f, 5 }, { "TAXA", 0.5f, 6 } }} };
}
constexpr FxType delay(const char* host, const char* name, int variant, const char* fourth, float def = 0.5f, const char* hold = nullptr)
{
    return { host, name, FxGroup::Time, FxEngine::DelayTypes, 3, static_cast<float>(variant),
             {{ { "TEMPO", 0.6f, 2, 0.0f, 1.0f, nullptr, "ms" }, { "REPETIÇÕES", 0.35f, 1 }, { "VOLUME", 0.5f, 0 }, { fourth, def, 4 }, { "DIRETO", 0.5f, 6 },
                noteTime(2, 0.02f, 100.0f), { hold, 0.0f, 5, 0.0f, 1.0f, "Desl.|Ligado" } }} };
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
    { "Auto Wah", "Wah automático", FxGroup::EqFilter, FxEngine::SweepWah, 6, 1.0f, {{ { "VELOC.", 0.4f, 3 }, { "PROFUND.", 0.6f, 0 }, { "FREQ.", 0.3f, 1 }, { "RESSON.", 0.5f, 2 }, { "DIRETO", 0.0f, 5 }, fxdetail::noteHz(3, 0.15f, 60.0f) }} },
    { "Env Filter", "Filtro de toque", FxGroup::EqFilter, FxEngine::SweepWah, 6, 2.0f, {{ { "SENSIB.", 0.5f, 0 }, { "FREQ.", 0.2f, 1 }, { "RESSON.", 0.5f, 2 }, { "SOLTURA", 0.4f, 3 }, { "VARREDURA", 0.0f, 4, 0.0f, 1.0f, "Sobe|Desce" }, { "DIRETO", 0.0f, 5 } }} },
    { "Wah", "Wah de pé", FxGroup::EqFilter, FxEngine::PedalWah, -1, 0.0f, {{ { "POSIÇÃO", 0.5f, 0 }, { "VOZ", 0.0f, 1, 0.0f, 1.0f, "Vintage|Encorpado" }, { "VOLUME", 0.5f, 2 } }} },
    { "Humanizer", "Vogais", FxGroup::EqFilter, FxEngine::Humanizer, -1, 0.0f, {{ { "VELOC.", 0.35f, 0 }, { "VOGAL 1", 0.0f, 1, 0.0f, 4.0f, "a|e|i|o|u" }, { "VOGAL 2", 0.5f, 2, 0.0f, 4.0f, "a|e|i|o|u" }, { "VOLUME", 0.5f, 3 }, { "MODO", 0.0f, 4, 0.0f, 1.0f, "Automático|Toque" } }} },
    { "Chorus", "Chorus", FxGroup::Modulation, FxEngine::CE2, 2, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.5f, 1 }, { "MODO", 0.0f, 2, 0.0f, 2.0f, "Padrão|Chorus 1|Vibrato" }, fxdetail::noteHz(0, 0.15f, 30.0f) }} },
    { "Dimension", "Dimensão", FxGroup::Modulation, FxEngine::DC2, 1, 0.0f, {{ { "BOTÃO", 0.3333333f, 0, 0.0f, 3.0f, "1|2|3|4" }, { "VOZ", 0.0f, 1, 0.0f, 1.0f, "Padrão|Estúdio" } }} },
    { "Flanger", "Flanger", FxGroup::Modulation, FxEngine::Flanger, -1, 0.0f, {{ { "VELOC.", 0.35f, 0 }, { "PROFUND.", 0.6f, 1 }, { "RESSON.", 0.5f, 3 }, { "MANUAL", 0.4f, 2 }, { "MODO", 0.0f, 4, 0.0f, 2.0f, "Padrão|Ultra|Gate e pan" }, fxdetail::noteHz(0, 0.05f, 240.0f) }} },
    { "Phaser", "Phaser", FxGroup::Modulation, FxEngine::Phaser, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.7f, 1 }, { "RESSON.", 0.4f, 2 }, { "ESTÁGIOS", 0.0f, 3, 0.0f, 6.0f, "4|8|10|12|Descida|Subida|Degraus" }, fxdetail::noteHz(0, 0.05f, 240.0f) }} },
    { "Classic Vibe", "Vibe clássico", FxGroup::Modulation, FxEngine::Vibe, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.6f, 1 }, { "VOLUME", 0.5f, 2 }, { "MODO", 0.0f, 3, 0.0f, 1.0f, "Chorus|Vibrato" }, fxdetail::noteHz(0, 0.3f, 30.0f) }} },
    { "Rotary", "Caixa rotativa", FxGroup::Modulation, FxEngine::Rotary, 4, 0.0f, {{ { "GIRO", 0.0f, 4, 0.0f, 1.0f, "Lento|Rápido" }, { "DRIVE", 0.2f, 1 }, { "VOLUME", 0.5f, 0 }, { "LENTO", 0.5f, 2 }, { "RÁPIDO", 0.5f, 3 } }} },
    { "Vibrato", "Vibrato", FxGroup::Modulation, FxEngine::Vibrato, -1, 0.0f, {{ { "VELOC.", 0.5f, 0 }, { "PROFUND.", 0.4f, 1 }, { "VOLUME", 0.5f, 2 }, fxdetail::noteHz(0, 0.8f, 12.0f) }} },
    { "Tremolo", "Tremolo", FxGroup::Modulation, FxEngine::Tremolo, -1, 0.0f, {{ { "VELOC.", 0.5f, 0 }, { "PROFUND.", 0.6f, 2 }, { "ONDA", 0.0f, 1 }, fxdetail::noteHz(0, 0.9f, 13.0f) }} },
    { "Pan", "Pan", FxGroup::Modulation, FxEngine::Pan, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.7f, 1 }, { "ONDA", 0.0f, 2 }, fxdetail::noteHz(0, 0.15f, 60.0f) }} },
    { "Ring Mod", "Modul. em anel", FxGroup::Modulation, FxEngine::Ring, -1, 0.0f, {{ { "FREQ.", 0.4f, 0 }, { "EFEITO", 0.6f, 1 }, { "DIRETO", 0.4f, 2 }, { "OSCILAÇÃO", 0.0f, 3 } }} },
    { "Slicer", "Fatiador", FxGroup::Modulation, FxEngine::Slicer, -1, 0.0f, {{ { "PADRÃO", 0.0f, 0, 0.0f, 19.0f, "1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20" }, { "VELOC.", 0.5f, 1 }, { "DURAÇÃO", 0.5f, 2 }, { "ATAQUE", 0.1f, 3 }, { "DIRETO", 0.0f, 4 }, { "ANDAMENTO", 0.0f, 5, 0.0f, 1.0f, "Livre|BPM" } }} },
    { "Delay", "Delay", FxGroup::Time, FxEngine::Delay, -1, 0.0f, {{ { "TEMPO", 0.6f, 2, 0.0f, 1.0f, nullptr, "ms" }, { "REPETIÇÕES", 0.35f, 1 }, { "VOLUME", 0.5f, 0 }, { "MODO", 0.0f, 3, 0.0f, 7.0f, "Padrão|Analógico|Fita|Quente|Reverso|Com reverb|Shimmer|Modulado" }, fxdetail::noteTime(2, 0.02f, 100.0f) }} },
    { "Analog Delay", "Delay analógico", FxGroup::Time, FxEngine::DM2, 3, 0.0f, {{ { "TEMPO", 0.5f, 0 }, { "REPETIÇÕES", 0.4f, 2 }, { "ECO", 0.5f, 1 }, { "MODO", 0.0f, 3, 0.0f, 1.0f, "Padrão|Custom" } }} },
    { "Tape Echo", "Eco de fita", FxGroup::Time, FxEngine::RE2, -1, 0.0f, {{ { "TEMPO", 0.5f, 0 }, { "REPETIÇÕES", 0.45f, 2 }, { "ECO", 0.5f, 4 }, { "REVERB", 0.3f, 5 }, { "OSCILAÇÃO", 0.3f, 1 }, { "MODO", 0.0f, 6, 0.0f, 10.0f, "1|2|3|4|5|6|7|8|9|10|11" }, fxdetail::noteTime(0, 0.354f, 0.39f) }} },
    { "Reverb", "Reverb", FxGroup::Time, FxEngine::RV6, 3, 0.0f, {{ { "TEMPO", 0.5f, 2 }, { "TOM", 0.5f, 1 }, { "VOLUME", 0.4f, 0 }, { "MODO", 0.0f, 3, 0.0f, 4.0f, "Sala|Salão|Placa|Mola|Shimmer" } }} },
    // The rest of the original's list
    fxdetail::comp("Boss Comp", "Compressor clássico", 0),
    fxdetail::comp("D-Comp", "Compressor D", 1),
    fxdetail::comp("Orange Comp", "Compressor laranja", 2),
    fxdetail::comp("Stereo Comp", "Compressor estéreo", 3),
    { "X-Bass Comp", "Compressor X baixo", FxGroup::Dynamics, FxEngine::BC1X, -1, 0.0f, {{ { "LIMIAR", 0.5f, 3 }, { "TAXA", 0.45f, 2 }, { "VOLUME", 0.55f, 0 }, { "SOLTURA", 0.45f, 1 } }} },
    fxdetail::comp("Rack 160D", "Limitador rack 160", 4),
    fxdetail::comp("Vintage Rack U", "Limitador valvulado", 5),
    { "Bass Slow Gear", "Ataque lento baixo", FxGroup::Dynamics, FxEngine::SlowGear, 3, 1.0f, {{ { "SENSIB.", 0.5f, 0 }, { "SUBIDA", 0.4f, 1 }, { "VOLUME", 0.5f, 2 } }} },
    { "Harmonist", "Harmonizador", FxGroup::Pitch, FxEngine::Harmonist, -1, 0.0f, {{ fxdetail::shift("VOZ 1", 0.5714286f, 0), { "VOLUME 1", 0.55f, 1 }, { "DIRETO", 0.6f, 2 },
        fxdetail::shift("VOZ 2", 0.6428571f, 3), { "VOLUME 2", 0.0f, 4 }, { "SAÍDA", 0.0f, 7, 0.0f, 1.0f, "Mono|Estéreo" }, { "ATRASO", 0.0f, 6 }, { "REPETIÇÕES", 0.0f, 5 } }} },
    { "Bass Octave", "Oitavador de baixo", FxGroup::Pitch, FxEngine::PolyOctave, 3, 0.0f, {{ { "OITAVA 1", 0.6f, 0 }, { "OITAVA 2", 0.0f, 1 }, { "DIRETO", 0.6f, 2 }, { "TOM", 0.5f, 4 } }} },
    { "Heavy Octave", "Oitavador pesado", FxGroup::Pitch, FxEngine::PolyOctave, 3, 1.0f, {{ { "OITAVA 1", 0.7f, 0 }, { "OITAVA 2", 0.3f, 1 }, { "DIRETO", 0.6f, 2 }, { "TOM", 0.5f, 4 } }} },
    { "S-Bend", "Salto de nota", FxGroup::Pitch, FxEngine::Bend, 6, 0.0f, {{ { "DISPARO", 0.0f, 0, 0.0f, 1.0f, "Desl.|Ligado" }, { "ALCANCE", 0.5f, 1, 0.0f, 6.0f, "-3 OIT|-2 OIT|-1 OIT|+1 OIT|+2 OIT|+3 OIT|+4 OIT" },
        { "VOLUME", 0.5f, 4 }, { "SUBIDA", 0.4f, 2 }, { "DESCIDA", 0.3f, 3 }, { "DIRETO", 0.0f, 5 } }} },
    { "Pedal Bend", "Pedal de nota", FxGroup::Pitch, FxEngine::Bend, 6, 1.0f, {{ { "PEDAL", 0.0f, 0 }, { "CALCANHAR", 0.5f, 2, -24.0f, 24.0f, nullptr, "ST" }, { "PONTA", 0.75f, 1, -24.0f, 24.0f, nullptr, "ST" },
        { "VOLUME", 0.5f, 4 }, { "DIRETO", 0.0f, 5 } }} },
    { "Defretter", "Sem trastes", FxGroup::Acoustic, FxEngine::Defretter, 7, 0.0f, {{ { "SENSIB.", 0.5f, 0 }, { "PROFUND.", 0.5f, 4 }, { "VOLUME", 0.5f, 2 }, { "TOM", 0.5f, 1 }, { "ATAQUE", 0.4f, 3 }, { "RESSON.", 0.5f, 5 }, { "DIRETO", 0.0f, 6 } }} },
    { "Bass Defretter", "Baixo sem trastes", FxGroup::Acoustic, FxEngine::Defretter, 7, 1.0f, {{ { "SENSIB.", 0.5f, 0 }, { "PROFUND.", 0.5f, 4 }, { "VOLUME", 0.5f, 2 }, { "TOM", 0.5f, 1 }, { "ATAQUE", 0.4f, 3 }, { "RESSON.", 0.5f, 5 }, { "DIRETO", 0.0f, 6 } }} },
    { "Acoustic Bass", "Baixo acústico", FxGroup::Acoustic, FxEngine::Body, 4, 0.0f, {{ { "GRAVES", 0.5f, 0 }, { "AGUDOS", 0.5f, 1 }, { "VOLUME", 0.5f, 2 }, { "CORPO", 0.5f, 3 } }} },
    { "Body Resonance", "Corpo de violão", FxGroup::Acoustic, FxEngine::Body, -1, 0.0f, {{ { "TIPO", 0.0f, 4, 1.0f, 3.0f, "Natural|Amplo|Brilhante" }, { "CORPO", 0.5f, 3 }, { "VOLUME", 0.5f, 2 }, { "GRAVES", 0.5f, 0 }, { "AGUDOS", 0.5f, 1 } }} },
    { "Sitar Sim", "Cítara", FxGroup::Acoustic, FxEngine::Sitar, -1, 0.0f, {{ { "SENSIB.", 0.5f, 0 }, { "PROFUND.", 0.6f, 1 }, { "VOLUME", 0.5f, 5 }, { "TOM", 0.5f, 2 }, { "RESSON.", 0.5f, 3 }, { "ZUMBIDO", 0.5f, 4 }, { "DIRETO", 0.0f, 6 } }} },
    { "Guitar Synth", "Sintetizador", FxGroup::Acoustic, FxEngine::Synth, 8, 0.0f, {{ { "ONDA", 0.0f, 0, 0.0f, 1.0f, "Serra|Quadrada" }, { "FREQ.", 0.4f, 1 }, { "VOLUME", 0.5f, 6 }, { "RESSON.", 0.4f, 2 }, { "SENSIB.", 0.5f, 3 }, { "DECAIM.", 0.5f, 4 }, { "PROFUND.", 0.6f, 5 }, { "DIRETO", 0.0f, 7 } }} },
    { "Bass Synth", "Sintet. de baixo", FxGroup::Acoustic, FxEngine::Synth, 8, 1.0f, {{ { "ONDA", 0.0f, 0, 0.0f, 1.0f, "Serra|Quadrada" }, { "FREQ.", 0.4f, 1 }, { "VOLUME", 0.5f, 6 }, { "RESSON.", 0.4f, 2 }, { "SENSIB.", 0.5f, 3 }, { "DECAIM.", 0.5f, 4 }, { "PROFUND.", 0.6f, 5 }, { "DIRETO", 0.0f, 7 } }} },
    { "X-Bass OD", "Drive X de baixo", FxGroup::Drive, FxEngine::BB1X, -1, 0.0f, {{ { "DRIVE", 0.45f, 4 }, { "MISTURA", 0.6f, 1 }, { "VOLUME", 0.5f, 0 }, { "GRAVES", 0.5f, 2 }, { "AGUDOS", 0.5f, 3 } }} },
    { "Graphic EQ", "Equal. gráfico", FxGroup::EqFilter, FxEngine::GraphicEq, -1, 0.0f, {{ fxdetail::gain("31,5 Hz", 0), fxdetail::gain("63 Hz", 1), fxdetail::gain("125 Hz", 2), fxdetail::gain("250 Hz", 3), fxdetail::gain("500 Hz", 4),
        fxdetail::gain("1 kHz", 5), fxdetail::gain("2 kHz", 6), fxdetail::gain("4 kHz", 7), fxdetail::gain("8 kHz", 8), fxdetail::gain("16 kHz", 9), fxdetail::gain("VOLUME", 10) }} },
    { "Full Param EQ", "Paramétrico completo", FxGroup::EqFilter, FxEngine::FullEq, -1, 0.0f, {{ fxdetail::gain("GRAVES", 1), fxdetail::gain("AGUDOS", 8), fxdetail::gain("VOLUME", 10),
        { "MÉD. 1 FREQ", 0.35f, 2, 0.0f, 1.0f, nullptr, "eqHz" }, { "MÉD. 1 Q", 0.3f, 3 }, fxdetail::gain("MÉD. 1", 4), { "MÉD. 2 FREQ", 0.65f, 5, 0.0f, 1.0f, nullptr, "eqHz" }, { "MÉD. 2 Q", 0.3f, 6 }, fxdetail::gain("MÉD. 2", 7),
        { "CORTE GRAVE", 0.0f, 0, 0.0f, 1.0f, nullptr, "loCut" }, { "CORTE AGUDO", 1.0f, 9, 0.0f, 1.0f, nullptr, "hiCut" } }} },
    { "Bass Touch Wah", "Wah de toque baixo", FxGroup::EqFilter, FxEngine::SweepWah, 6, 3.0f, {{ { "SENSIB.", 0.5f, 0 }, { "FREQ.", 0.3f, 1 }, { "RESSON.", 0.5f, 2 }, { "SOLTURA", 0.4f, 3 }, { "VARREDURA", 0.0f, 4, 0.0f, 1.0f, "Sobe|Desce" }, { "DIRETO", 0.2f, 5 } }} },
    { "Wah Types", "Wahs clássicos", FxGroup::EqFilter, FxEngine::WahTypes, -1, 0.0f, {{ { "POSIÇÃO", 0.5f, 0 }, { "TIPO", 0.0f, 1, 0.0f, 6.0f, "Cry|Vo|Gordo|Leve|7 cordas|Resson.|Baixo" }, { "VOLUME", 0.5f, 2 }, { "DIRETO", 0.0f, 3 } }} },
    { "Feedbacker", "Microfonia", FxGroup::EqFilter, FxEngine::Feedbacker, -1, 0.0f, {{ { "MODO", 0.0f, 0, 0.0f, 1.0f, "Normal|Oscilador" }, { "PROFUND.", 0.5f, 1 }, { "DISPARO", 1.0f, 3, 0.0f, 1.0f, "Desl.|Ligado" }, { "SUBIDA", 0.4f, 2 },
        { "MICROF.", 0.5f, 4 }, { "MIC. OITAVA", 0.3f, 5 }, { "VEL. VIBR.", 0.5f, 6 }, { "PROF. VIBR.", 0.2f, 7 } }} },
    { "Stereo Chorus", "Chorus estéreo", FxGroup::Modulation, FxEngine::Chorus, -1, 0.0f, {{ { "VELOC.", 0.4f, 0 }, { "PROFUND.", 0.5f, 1 }, { "EFEITO", 0.5f, 2 }, { "TIPO", 1.0f, 3, 0.0f, 2.0f, "Mono|Dir. e efeito|Estéreo" }, { "ATRASO", 0.3f, 4 }, { "TOM", 0.6f, 5 }, { "DIRETO", 0.5f, 6 },
        fxdetail::noteHz(0, 0.1f, 80.0f) }} },
    { "Bass Flanger", "Flanger de baixo", FxGroup::Modulation, FxEngine::BassFlanger, -1, 0.0f, {{ { "VELOC.", 0.35f, 0 }, { "PROFUND.", 0.6f, 1 }, { "RESSON.", 0.4f, 2 }, { "MANUAL", 0.4f, 3 }, { "VOLUME", 0.5f, 4 }, { "CORTE", 0.35f, 5 }, { "DIRETO", 0.5f, 6 },
        fxdetail::noteHz(0, 0.05f, 200.0f) }} },
    { "Bass Phaser", "Phaser de baixo", FxGroup::Modulation, FxEngine::VintagePhaser, 5, 1.0f, {{ { "VELOC.", 0.35f, 0 }, { "PROFUND.", 0.7f, 1 }, { "RESSON.", 0.3f, 3 }, { "MANUAL", 0.5f, 4 }, { "VOLUME", 0.5f, 2 }, fxdetail::noteHz(0, 0.06f, 130.0f) }} },
    { "Script Phaser", "Phaser vintage", FxGroup::Modulation, FxEngine::VintagePhaser, 5, 0.0f, {{ { "VELOC.", 0.35f, 0 }, { "PROFUND.", 0.7f, 1 }, { "VOLUME", 0.5f, 2 }, fxdetail::noteHz(0, 0.06f, 130.0f) }} },
    { "Smart Ring Mod", "Anel inteligente", FxGroup::Modulation, FxEngine::SmartRing, -1, 0.0f, {{ { "INTERVALO", 0.5f, 0 }, { "EFEITO", 0.6f, 1 }, { "DIRETO", 0.4f, 2 }, { "TOM", 0.7f, 3 } }} },
    fxdetail::delay("Pan Delay", "Delay de lado a lado", 0, "TOM"),
    fxdetail::delay("Bin Echo", "Eco de tambor", 1, "TOM"),
    fxdetail::delay("Giga Delay", "Delay longo", 2, "TOM", 0.8f),
    fxdetail::delay("Vintage Digital", "Digital vintage", 3, "TOM"),
    fxdetail::delay("Slow Attack Delay", "Delay ataque lento", 4, "ATAQUE", 0.4f),
    fxdetail::delay("Warp Delay", "Delay Warp", 5, "OSCILAÇÃO", 0.3f, "WARP"),
    fxdetail::delay("Twist Delay", "Delay Twist", 6, "FORÇA", 0.5f, "TWIST"),
    fxdetail::delay("Glitch Delay", "Delay Glitch", 7, "FATIAS", 0.5f, "TRAVAR"),
    { "Studio Reverb", "Reverb de estúdio", FxGroup::Time, FxEngine::StudioVerb, -1, 0.0f, {{ { "TEMPO", 0.5f, 1 }, { "TIPO", 0.5f, 5, 0.0f, 4.0f, "Sala P|Sala G|Salão P|Salão M|Ambiência" }, { "VOLUME", 0.4f, 0 }, { "ATRASO", 0.1f, 2 }, { "CORTE GRAVE", 0.2f, 3 }, { "CORTE AGUDO", 0.7f, 4 }, { "DIRETO", 0.5f, 6 } }} },
});

/** The same English names, in the same order, for the choice parameters. */
inline constexpr const char* kFxHostChoices =
    "Compressor|Studio Comp|Limiter|Slow Gear|Pitch Shift|Tune Down|Octave|Acoustic Sim|Acoustic Resonance"
    "|Mid Boost|Clean Boost|Treble Boost|Natural OD|Warm OD|Blues OD|Overdrive|Crunch|T-Scream|Turbo OD"
    "|Centa OD|X-OD|Dist|Fat DS|Lead DS|Rat|Guv DS|Dist+|X-Dist|Metal DS|Metal Zone|Heavy Metal|Metal Core"
    "|Hyper Fuzz|Oct Fuzz|60s Fuzz|Muff Fuzz|Bass OD|Bass DS|Bass DI|Bass Driver DI|Hi Band Drive|Bass MT"
    "|Bass Fuzz|Parametric EQ|Enhancer|Touch Wah|Auto Wah|Env Filter|Wah|Humanizer|Chorus|Dimension|Flanger"
    "|Phaser|Classic Vibe|Rotary|Vibrato|Tremolo|Pan|Ring Mod|Slicer|Delay|Analog Delay|Tape Echo|Reverb"
    "|Boss Comp|D-Comp|Orange Comp|Stereo Comp|X-Bass Comp|Rack 160D|Vintage Rack U"
    "|Bass Slow Gear|Harmonist|Bass Octave|Heavy Octave|S-Bend|Pedal Bend|Defretter"
    "|Bass Defretter|Acoustic Bass|Body Resonance|Sitar Sim|Guitar Synth|Bass Synth|X-Bass OD"
    "|Graphic EQ|Full Param EQ|Bass Touch Wah|Wah Types|Feedbacker|Stereo Chorus|Bass Flanger"
    "|Bass Phaser|Script Phaser|Smart Ring Mod|Pan Delay|Bin Echo|Giga Delay|Vintage Digital"
    "|Slow Attack Delay|Warp Delay|Twist Delay|Glitch Delay|Studio Reverb";

inline constexpr int kNumFxTypes = static_cast<int>(kFxTypes.size());
inline constexpr int kNumFxBlocks = 4;

/** Parameters of the EX-4: output level, structure, then per block: on, type and knobs, then the rest. */
inline constexpr int kEx4FirstBlockParam = 2, kEx4ParamsPerBlock = 2 + kFxKnobs;
namespace ex4p
{
enum : int
{
    OutLevel = 0, Structure = 1,
    MemLevel = kEx4FirstBlockParam + kNumFxBlocks * kEx4ParamsPerBlock, Bpm, Key, Order, Lane1, Lane2, Lane3, Lane4,
    ALevel, BLevel, Balance, Spread, NsOn, NsPlace, NsThreshold, NsRelease, FvPosition, FvPlace,
    EqOn, EqLow, EqMid, EqMidHz, EqHigh, EqLowCut, EqHighCut, FswMode, FswFunction,
    // Master block, second suppressor and curve of the foot volume
    SeamLevel, Carryover, TempoHold, AllBypass, NsDetect, Ns2On, Ns2Place, Ns2Threshold, Ns2Release, Ns2Detect, FvCurve, FvMin, FvMax,
    // Send/return, input and the pedals that can be plugged in
    SrOn, SrPlace, SrMode, SrSend, SrReturn, SrAdjust, SrInvert, SrEnabled, InGain, InType, Exp, ExpHold, Ctl1, Ctl2, IntTime, WaveRate, WaveShape,
    FirstAssign, Count = FirstAssign + 8 * 6,
    // Not parameters: told by the processor. Serial counts the memories read, Cut those that must not carry sound over.
    Serial = Count, Cut, Pdl1, Pdl2, CountWithState
};
}

/** ASSIGN: eight links from a pedal to a setting. */
inline constexpr int kEx4Assigns = 8;
enum class Ex4AssignField : int { On, Source, Target, Mode, Min, Max, Count };
enum class Ex4Source : int { Down, Up, Ctl1, Ctl2, Exp, Internal, Wave };
constexpr int ex4AssignParam(int assign, Ex4AssignField f) noexcept { return ex4p::FirstAssign + assign * static_cast<int>(Ex4AssignField::Count) + static_cast<int>(f); }
/** A target below kEx4FirstParamTarget is something the pedal does; from there on it is a parameter. */
enum class Ex4Function : int { None, MemoryUp, MemoryDown, Manual, Tap, Count };
inline constexpr int kEx4FirstParamTarget = 10;

/** How the original names its five ways of wiring the blocks. The position is saved: only append. */
enum class Ex4Wiring : int { Serial1, Parallel1, Serial2, Parallel2, Parallel3 };
/** Where a block sits when the path splits. */
enum class Ex4Lane : int { Before, A, B, After };

/** The block that plays in each place, for one of the 24 orders (the orders count up: 1234, 1243, 1324...). */
constexpr std::array<int, 4> ex4Order(int index) noexcept
{
    std::array<int, 4> left {{ 0, 1, 2, 3 }}, out {{ 0, 1, 2, 3 }};
    int rest = index < 0 ? 0 : index > 23 ? 23 : index, size = 6;
    for (int k = 0; k < 4; ++k)
    {
        const int pick = rest / size;
        rest %= size;
        out[static_cast<std::size_t>(k)] = left[static_cast<std::size_t>(pick)];
        for (int j = pick; j < 3; ++j)
            left[static_cast<std::size_t>(j)] = left[static_cast<std::size_t>(j + 1)];
        size = k < 2 ? size / (3 - k) : 1;
    }
    return out;
}
constexpr int ex4OrderIndex(const std::array<int, 4>& order) noexcept
{
    for (int i = 0; i < 24; ++i)
        if (ex4Order(i) == order)
            return i;
    return 0;
}

/** The lanes a structure has: without a split before it or a mixer after it those places do not exist. */
constexpr Ex4Lane ex4LaneFor(Ex4Wiring w, Ex4Lane lane) noexcept
{
    const bool split = w == Ex4Wiring::Parallel1 || w == Ex4Wiring::Parallel2, mixer = w == Ex4Wiring::Parallel1 || w == Ex4Wiring::Parallel3;
    if (w == Ex4Wiring::Serial1)
        return Ex4Lane::Before;
    if ((lane == Ex4Lane::Before && !split) || (lane == Ex4Lane::After && !mixer))
        return Ex4Lane::A;
    return lane;
}

enum class PedalID : int;

namespace DSP
{
class ExtraPedal;
[[nodiscard]] std::unique_ptr<ExtraPedal> createTimeModPedal(PedalID id); // BF-3, PH-3, FZ-2, DD-8, RE-2
[[nodiscard]] std::unique_ptr<ExtraPedal> createEX4();
} // namespace DSP

} // namespace BossBD2Sim
