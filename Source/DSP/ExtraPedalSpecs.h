#pragma once

#include "FxCatalog.h"
#include "LooperRhythms.h"
#include "PedalID.h"

#include <array>
#include <cstdint>
#include <string_view>

/**
 * Table-driven pedals. Every pedal from id 27 on is described here once: its parameters, its look
 * and where each control sits. The parameter layout, presets, processor, board drawing, Library and
 * quick editor all loop over this table, so adding a pedal means one entry here, one engine in
 * ExtraPedals.cpp and one line in kPedalCatalog.
 */
namespace BossBD2Sim
{

enum class ExtraParamKind : int
{
    Knob,     // 0..1, or min..max when the range is given
    Choice,   // stepped selector
    Treadle,  // expression pedal position, 0 = heel, 1 = toe
    Button    // momentary press (never stored in presets)
};

struct ExtraParamSpec
{
    const char* id;
    const char* hostName;          // English, stays as is in DAW automation lists
    const char* label;             // Portuguese, printed on the pedal
    const char* help;              // Portuguese tooltip sentence
    ExtraParamKind kind;
    float def;
    float x, y, size;              // knob box in the 440 x 764 artwork (y without the 22 px offset)
    const char* choices = nullptr; // '|' separated, for Choice
    float min = 0.0f;
    float max = 1.0f;
    const char* unit = "%";        // "%", "ST", "cent", "BPM", "notch", "midhz", "dlytime" (how the value is shown)
};

enum class ExtraBody : int
{
    Compact, // rubber pad
    Treadle, // expression pedal in place of the pad
    Looper,  // compact with a screen
    Multi    // the four-block EX-4, with a view of its own
};

enum class ExtraKnob : int { BlackSilver, FlatSilver, FlatBlackRed };

inline constexpr int kMaxExtraParams = 168;

/** Plate colour that means "mirror-chrome control plate" (the X series). */
inline constexpr std::uint32_t kChromePlate = 0xffd4d7dcu;

struct ExtraPedalSpec
{
    PedalID id;
    const char* bypassId;
    const char* hostPrefix;  // "DS-1": used for the bypass parameter and slot names
    const char* nameLine1;   // printed on the pedal; line 2 may be empty
    const char* nameLine2;
    const char* fullName;    // both lines, for the editor under the board
    std::uint32_t body;
    std::uint32_t plate;     // upper plate colour, 0 = none
    std::uint32_t ink;
    ExtraBody shape;
    ExtraKnob knob;
    bool stereoOut;
    int numParams;
    std::array<ExtraParamSpec, kMaxExtraParams> params;
};

inline constexpr int kNumExtraPedals = static_cast<int>(PedalID::Count) - kFirstExtraPedalId;

// One block of the EX-4. Knob labels depend on the chosen effect (FxCatalog.h).
#define BOSS_EX4_KNOB(n, k, d) \
    { "ex4_b" n "_p" k, "EX-4 FX" n " Knob " k, "KNOB " k, "Ajuste do efeito deste bloco.", ExtraParamKind::Knob, d, 0.0f, 0.0f, 0.0f }
#define BOSS_EX4_BLOCK(n, type, a, b, c, d, e, f) \
    { "ex4_b" n "_on", "EX-4 FX" n " On", "BLOCO " n, "Liga ou desliga este bloco.", ExtraParamKind::Choice, 1.0f, 0.0f, 0.0f, 0.0f, "Off|On" }, \
    { "ex4_b" n "_type", "EX-4 FX" n " Type", "EFEITO " n, "Escolhe o efeito deste bloco.", ExtraParamKind::Choice, type, 0.0f, 0.0f, 0.0f, kFxHostChoices }, \
    BOSS_EX4_KNOB(n, "1", a), BOSS_EX4_KNOB(n, "2", b), BOSS_EX4_KNOB(n, "3", c), \
    BOSS_EX4_KNOB(n, "4", d), BOSS_EX4_KNOB(n, "5", e), BOSS_EX4_KNOB(n, "6", f), \
    BOSS_EX4_KNOB(n, "7", 0.5f), BOSS_EX4_KNOB(n, "8", 0.5f), BOSS_EX4_KNOB(n, "9", 0.5f), \
    BOSS_EX4_KNOB(n, "10", 0.5f), BOSS_EX4_KNOB(n, "11", 0.5f), BOSS_EX4_KNOB(n, "12", 0.5f)
#define BOSS_EX4_SET(id, host, label, help, def) { id, "EX-4 " host, label, help, ExtraParamKind::Knob, def, 0.0f, 0.0f, 0.0f }
#define BOSS_EX4_PICK(id, host, label, help, def, list) { id, "EX-4 " host, label, help, ExtraParamKind::Choice, def, 0.0f, 0.0f, 0.0f, list }
#define BOSS_EX4_LANE(n, def) BOSS_EX4_PICK("ex4_b" n "_lane", "FX" n " Lane", "CAMINHO " n, "Em que caminho este bloco fica quando o som se divide.", def, "Before|A|B|After")

#define BOSS_EX4_ASSIGN(n) \
    BOSS_EX4_PICK("ex4_as" n "_on", "Assign " n " On", "LIGAÇÃO " n, "Liga esta ligação.", 0.0f, "Off|On"), \
    BOSS_EX4_PICK("ex4_as" n "_source", "Assign " n " Source", "FONTE " n, "O pedal que manda.", 4.0f, "PDL 1|PDL 2|CTL 1|CTL 2|EXP|Internal|Wave"), \
    { "ex4_as" n "_target", "EX-4 Assign " n " Target", "ALVO " n, "O que muda.", ExtraParamKind::Knob, 0.0f, 0.0f, 0.0f, 0.0f, nullptr, 0.0f, 200.0f, "" }, \
    BOSS_EX4_PICK("ex4_as" n "_mode", "Assign " n " Mode", "MODO " n, "Alterna a cada pisada ou só enquanto segura.", 1.0f, "Toggle|Moment"), \
    BOSS_EX4_SET("ex4_as" n "_min", "Assign " n " Min", "MÍNIMO " n, "Valor com o pedal em repouso.", 0.0f), \
    BOSS_EX4_SET("ex4_as" n "_max", "Assign " n " Max", "MÁXIMO " n, "Valor com o pedal no fim.", 1.0f)

inline constexpr std::array<ExtraPedalSpec, kNumExtraPedals> kExtraPedals {{
    // ---------------------------------------------------------------- XS-100 Poly Shifter
    { PedalID::XS100, "xs100_bypass", "XS-100", "Transpositor", "com Pedal", "Transpositor com Pedal", 0xff2b2f36u, 0xff1b4f86u, 0xfff2f5f8u,
      ExtraBody::Treadle, ExtraKnob::FlatBlackRed, true, 8, {{
        { "xs100_pedal",   "XS-100 Pedal", "PEDAL", "Posição do pedal. Calcanhar: som normal. Ponta: o alcance escolhido. Arraste para cima ou para baixo.", ExtraParamKind::Treadle, 0.0f, 0.0f, 0.0f, 0.0f },
        { "xs100_range",   "XS-100 Pedal Range", "ALCANCE", "Até onde o pedal leva o som quando a ponta encosta no chão.", ExtraParamKind::Choice, 10.0f, 84.0f, 114.0f, 58.0f,
          "-4 OCT|-3 OCT|-2 OCT|-1 OCT|-7 ST|-5 ST|-2 ST|+2 ST|+5 ST|+7 ST|+1 OCT|+2 OCT|+3 OCT|+4 OCT" },
        { "xs100_shift",   "XS-100 Shift", "AFINAÇÃO", "Transposição fixa em semitons, somada ao pedal. Zero deixa a afinação como está.", ExtraParamKind::Knob, 0.0f, 191.0f, 114.0f, 58.0f, nullptr, -24.0f, 24.0f, "ST" },
        { "xs100_balance", "XS-100 Balance", "EQUILÍBRIO", "Mistura do som original com o transposto. Todo à direita: só o transposto.", ExtraParamKind::Knob, 1.0f, 298.0f, 114.0f, 58.0f },
        { "xs100_rise",    "XS-100 Rise Time", "SUBIDA", "Tempo que o som leva para chegar à nota quando o pedal desce para a ponta.", ExtraParamKind::Knob, 0.0f, 84.0f, 208.0f, 58.0f },
        { "xs100_fall",    "XS-100 Fall Time", "DESCIDA", "Tempo que o som leva para voltar quando o pedal retorna ao calcanhar.", ExtraParamKind::Knob, 0.0f, 191.0f, 208.0f, 58.0f },
        { "xs100_detune",  "XS-100 Detune", "DESAFINAR", "Desafina os dois lados em sentidos opostos, até 50 cents, para engrossar o som.", ExtraParamKind::Knob, 0.0f, 298.0f, 208.0f, 58.0f, nullptr, 0.0f, 50.0f, "cent" },
        { "xs100_jump",    "XS-100 Toe Switch", "SALTO", "Segure para saltar direto até o alcance escolhido, sem mexer no pedal.", ExtraParamKind::Button, 0.0f, 0.0f, 0.0f, 0.0f }
    }} },
    // ---------------------------------------------------------------- PW-3 Wah
    { PedalID::PW3, "pw3_bypass", "PW-3", "Wah", "", "Wah", 0xff3b3e43u, 0xff17181bu, 0xfff2f5f8u,
      ExtraBody::Treadle, ExtraKnob::BlackSilver, false, 3, {{
        { "pw3_pedal", "PW-3 Pedal", "PEDAL", "Posição do wah. Calcanhar: som fechado. Ponta: som aberto. Arraste para cima ou para baixo.", ExtraParamKind::Treadle, 0.5f, 0.0f, 0.0f, 0.0f },
        { "pw3_mode",  "PW-3 Mode", "VOZ", "Vintage: o wah clássico dos anos 60. Encorpado: varre mais e mantém os graves.", ExtraParamKind::Choice, 0.0f, 114.0f, 128.0f, 84.0f, "Vintage|Rich" },
        { "pw3_level", "PW-3 Level", "VOLUME", "Volume do wah ligado.", ExtraParamKind::Knob, 0.5f, 242.0f, 128.0f, 84.0f }
    }} },
    // ---------------------------------------------------------------- DS-1 Distortion
    { PedalID::DS1, "ds1_bypass", "DS-1", "Distortion", "", "Distortion", 0xfff07a22u, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 3, {{
        { "ds1_tone",  "DS-1 Tone", "TOM", "Todo à esquerda: grave e cheio. Todo à direita: agudo e cortante. No meio os médios afundam.", ExtraParamKind::Knob, 0.5f, 84.0f, 102.0f, 94.0f },
        { "ds1_level", "DS-1 Level", "VOLUME", "Volume de saída da distorção.", ExtraParamKind::Knob, 0.5f, 185.0f, 182.0f, 70.0f },
        { "ds1_dist",  "DS-1 Dist", "DISTORÇÃO", "Quantidade de distorção.", ExtraParamKind::Knob, 0.5f, 262.0f, 102.0f, 94.0f }
    }} },
    // ---------------------------------------------------------------- DS-2 Turbo Distortion
    { PedalID::DS2, "ds2_bypass", "DS-2", "Turbo", "Distortion", "Turbo Distortion", 0xffe8641cu, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 4, {{
        { "ds2_level", "DS-2 Level", "VOLUME", "Volume de saída da distorção.", ExtraParamKind::Knob, 0.5f, 67.0f, 138.0f, 68.0f },
        { "ds2_tone",  "DS-2 Tone", "TOM", "Brilho do som. À esquerda mais escuro, à direita mais agudo.", ExtraParamKind::Knob, 0.5f, 144.0f, 138.0f, 68.0f },
        { "ds2_dist",  "DS-2 Dist", "DISTORÇÃO", "Quantidade de distorção.", ExtraParamKind::Knob, 0.5f, 221.0f, 138.0f, 68.0f },
        { "ds2_turbo", "DS-2 Turbo", "TURBO", "I: distorção quente e plana. II: empurra os médios para o solo cortar a banda.", ExtraParamKind::Choice, 0.0f, 298.0f, 138.0f, 68.0f, "I|II" }
    }} },
    // ---------------------------------------------------------------- HM-2 Heavy Metal
    { PedalID::HM2, "hm2_bypass", "HM-2", "Heavy Metal", "", "Heavy Metal", 0xff202225u, 0u, 0xfff07a22u,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 4, {{
        { "hm2_level", "HM-2 Level", "VOLUME", "Volume de saída da distorção.", ExtraParamKind::Knob, 0.5f, 67.0f, 138.0f, 68.0f },
        { "hm2_low",   "HM-2 Color Mix L", "GRAVES", "Reforça ou corta o peso em volta de 90 Hz.", ExtraParamKind::Knob, 0.5f, 144.0f, 138.0f, 68.0f },
        { "hm2_high",  "HM-2 Color Mix H", "AGUDOS", "Reforça ou corta em volta de 1 kHz. No máximo dá o som de motosserra do metal sueco.", ExtraParamKind::Knob, 0.5f, 221.0f, 138.0f, 68.0f },
        { "hm2_dist",  "HM-2 Dist", "DISTORÇÃO", "Quantidade de distorção.", ExtraParamKind::Knob, 0.5f, 298.0f, 138.0f, 68.0f }
    }} },
    // ---------------------------------------------------------------- MT-2 Metal Zone
    { PedalID::MT2, "mt2_bypass", "MT-2", "Metal Zone", "", "Metal Zone", 0xff3a3d42u, 0u, 0xfff2f5f8u,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 6, {{
        { "mt2_level",   "MT-2 Level", "VOLUME", "Volume de saída da distorção.", ExtraParamKind::Knob, 0.5f, 84.0f, 114.0f, 58.0f },
        { "mt2_low",     "MT-2 Low", "GRAVES", "Reforça ou corta os graves em 105 Hz, até 20 dB.", ExtraParamKind::Knob, 0.5f, 191.0f, 114.0f, 58.0f },
        { "mt2_high",    "MT-2 High", "AGUDOS", "Reforça ou corta os agudos, até 20 dB.", ExtraParamKind::Knob, 0.5f, 298.0f, 114.0f, 58.0f },
        { "mt2_mid",     "MT-2 Middle", "MÉDIOS", "Reforça ou corta a faixa de médios escolhida, até 15 dB.", ExtraParamKind::Knob, 0.5f, 84.0f, 208.0f, 58.0f },
        { "mt2_midfreq", "MT-2 Mid Freq", "FREQ. MÉDIOS", "Escolhe a faixa que MÉDIOS mexe, de 240 Hz a 6,3 kHz.", ExtraParamKind::Knob, 0.4f, 191.0f, 208.0f, 58.0f, nullptr, 0.0f, 1.0f, "midhz" },
        { "mt2_dist",    "MT-2 Dist", "DISTORÇÃO", "Quantidade de distorção.", ExtraParamKind::Knob, 0.5f, 298.0f, 208.0f, 58.0f }
    }} },
    // ---------------------------------------------------------------- OD-3 OverDrive
    { PedalID::OD3, "od3_bypass", "OD-3", "OverDrive", "Duplo", "OverDrive Duplo", 0xffe9b824u, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 3, {{
        { "od3_level", "OD-3 Level", "VOLUME", "Volume de saída do overdrive.", ExtraParamKind::Knob, 0.5f, 84.0f, 102.0f, 94.0f },
        { "od3_tone",  "OD-3 Tone", "TOM", "Brilho do som. À esquerda mais escuro, à direita mais agudo.", ExtraParamKind::Knob, 0.5f, 185.0f, 182.0f, 70.0f },
        { "od3_drive", "OD-3 Drive", "DRIVE", "Quantidade de saturação.", ExtraParamKind::Knob, 0.5f, 262.0f, 102.0f, 94.0f }
    }} },
    // ---------------------------------------------------------------- OD-1X OverDrive
    { PedalID::OD1X, "od1x_bypass", "OD-1X", "OverDrive X", "", "OverDrive X", 0xfff3a712u, kChromePlate, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::FlatSilver, false, 4, {{
        { "od1x_level", "OD-1X Level", "VOLUME", "Volume de saída do overdrive.", ExtraParamKind::Knob, 0.5f, 67.0f, 138.0f, 68.0f },
        { "od1x_low",   "OD-1X Low", "GRAVES", "Reforça ou corta os graves.", ExtraParamKind::Knob, 0.5f, 144.0f, 138.0f, 68.0f },
        { "od1x_high",  "OD-1X High", "AGUDOS", "Reforça ou corta os agudos.", ExtraParamKind::Knob, 0.5f, 221.0f, 138.0f, 68.0f },
        { "od1x_drive", "OD-1X Drive", "DRIVE", "Quantidade de saturação. A palhetada continua clara mesmo com muito ganho.", ExtraParamKind::Knob, 0.5f, 298.0f, 138.0f, 68.0f }
    }} },
    // ---------------------------------------------------------------- DS-1X Distortion
    { PedalID::DS1X, "ds1x_bypass", "DS-1X", "Distortion X", "", "Distortion X", 0xffee6a1cu, kChromePlate, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::FlatSilver, false, 4, {{
        { "ds1x_level", "DS-1X Level", "VOLUME", "Volume de saída da distorção.", ExtraParamKind::Knob, 0.5f, 67.0f, 138.0f, 68.0f },
        { "ds1x_low",   "DS-1X Low", "GRAVES", "Reforça ou corta os graves.", ExtraParamKind::Knob, 0.5f, 144.0f, 138.0f, 68.0f },
        { "ds1x_high",  "DS-1X High", "AGUDOS", "Reforça ou corta os agudos.", ExtraParamKind::Knob, 0.5f, 221.0f, 138.0f, 68.0f },
        { "ds1x_dist",  "DS-1X Dist", "DISTORÇÃO", "Quantidade de distorção. Os graves ficam firmes mesmo no máximo.", ExtraParamKind::Knob, 0.5f, 298.0f, 138.0f, 68.0f }
    }} },
    // ---------------------------------------------------------------- CS-3 Compression Sustainer
    { PedalID::CS3, "cs3_bypass", "CS-3", "Compressor", "Sustentador", "Compressor Sustentador", 0xff4ba3dau, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 4, {{
        { "cs3_level",   "CS-3 Level", "VOLUME", "Volume de saída depois da compressão.", ExtraParamKind::Knob, 0.5f, 67.0f, 138.0f, 68.0f },
        { "cs3_tone",    "CS-3 Tone", "TOM", "Brilho do som comprimido.", ExtraParamKind::Knob, 0.5f, 144.0f, 138.0f, 68.0f },
        { "cs3_attack",  "CS-3 Attack", "ATAQUE", "Quanto da palhetada passa antes de o compressor segurar.", ExtraParamKind::Knob, 0.5f, 221.0f, 138.0f, 68.0f },
        { "cs3_sustain", "CS-3 Sustain", "SUSTENTAÇÃO", "Mais à direita: nota mais longa e volume mais igual.", ExtraParamKind::Knob, 0.5f, 298.0f, 138.0f, 68.0f }
    }} },
    // ---------------------------------------------------------------- TR-2 Tremolo
    { PedalID::TR2, "tr2_bypass", "TR-2", "Tremolo", "", "Tremolo", 0xff3f9f6eu, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 3, {{
        { "tr2_rate",  "TR-2 Rate", "VELOCIDADE", "Rapidez da oscilação do volume.", ExtraParamKind::Knob, 0.5f, 84.0f, 102.0f, 94.0f },
        { "tr2_wave",  "TR-2 Wave", "ONDA", "À esquerda onda triangular, suave. À direita onda quadrada, picotada.", ExtraParamKind::Knob, 0.0f, 185.0f, 182.0f, 70.0f },
        { "tr2_depth", "TR-2 Depth", "PROFUNDIDADE", "Quanto o volume cai em cada oscilação.", ExtraParamKind::Knob, 0.6f, 262.0f, 102.0f, 94.0f }
    }} },
    // ---------------------------------------------------------------- AC-3 Acoustic Simulator
    { PedalID::AC3, "ac3_bypass", "AC-3", "Simulador", "de Violão", "Simulador de Violão", 0xffb9793cu, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::FlatSilver, true, 5, {{
        { "ac3_level",  "AC-3 Level", "VOLUME", "Volume do violão simulado.", ExtraParamKind::Knob, 0.55f, 84.0f, 114.0f, 58.0f },
        { "ac3_body",   "AC-3 Body", "CORPO", "Ressonância da caixa do violão. Mais à direita: mais grave e largo.", ExtraParamKind::Knob, 0.55f, 191.0f, 114.0f, 58.0f },
        { "ac3_top",    "AC-3 Top", "BRILHO", "Ataque e brilho das cordas de aço.", ExtraParamKind::Knob, 0.55f, 298.0f, 114.0f, 58.0f },
        { "ac3_reverb", "AC-3 Reverb", "REVERB", "Quanto de reverb se mistura ao violão.", ExtraParamKind::Knob, 0.3f, 137.0f, 208.0f, 58.0f },
        { "ac3_mode",   "AC-3 Mode", "MODO", "Tipo de violão: folk, jumbo, realce para tocar em banda ou piezo.", ExtraParamKind::Choice, 0.0f, 245.0f, 208.0f, 58.0f, "Standard|Jumbo|Enhance|Piezo" }
    }} },
    // ---------------------------------------------------------------- AD-2 Acoustic Preamp
    { PedalID::AD2, "ad2_bypass", "AD-2", "Pré-amp", "de Violão", "Pré-amp de Violão", 0xffd9c7a0u, 0xff4a2f1du, 0xff2a1c12u,
      ExtraBody::Compact, ExtraKnob::BlackSilver, true, 3, {{
        { "ad2_resonance", "AD-2 Acoustic Resonance", "RESSONÂNCIA", "Devolve ao violão elétrico a ressonância da madeira que o captador de rastilho perde.", ExtraParamKind::Knob, 0.5f, 84.0f, 102.0f, 94.0f },
        { "ad2_ambience",  "AD-2 Ambience", "AMBIÊNCIA", "Reverb próprio para violão, da sala pequena ao salão.", ExtraParamKind::Knob, 0.3f, 262.0f, 102.0f, 94.0f },
        { "ad2_notch",     "AD-2 Notch", "NOTCH", "Todo à esquerda: desligado. Se der microfonia, gire até ela sumir.", ExtraParamKind::Knob, 0.0f, 185.0f, 182.0f, 70.0f, nullptr, 0.0f, 1.0f, "notch" }
    }} },
    // ---------------------------------------------------------------- RC-5 Loop Station
    { PedalID::RC5, "rc5_bypass", "RC-5", "Estação", "de Loop", "Estação de Loop", 0xffb8322bu, 0u, 0xfff6f1eeu,
      ExtraBody::Looper, ExtraKnob::FlatSilver, true, 34, {{
        { "rc5_level", "RC-5 Loop Level", "NÍVEL DO LOOP", "Volume do que foi gravado, de 0 a 200. Em 100 volta igual ao que entrou.", ExtraParamKind::Knob, 0.5f, 0.0f, 0.0f, 0.0f, nullptr, 0.0f, 1.0f, "200" },
        { "rc5_rhythm_level", "RC-5 Rhythm Level", "NÍVEL DO RITMO", "Volume da bateria, de 0 a 200.", ExtraParamKind::Knob, 0.5f, 0.0f, 0.0f, 0.0f, nullptr, 0.0f, 1.0f, "200" },
        { "rc5_tempo", "RC-5 Tempo", "TEMPO", "Andamento da bateria, de 40 a 300 batidas por minuto.", ExtraParamKind::Knob, 120.0f, 0.0f, 0.0f, 0.0f, nullptr, 40.0f, 300.0f, "BPM" },
        { "rc5_beat_pattern", "RC-5 Rhythm Pattern", "LEVADA", "Escolhe entre 57 levadas de bateria e o metrônomo.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, DSP::rhythm::kPatternChoices },
        { "rc5_rhythm", "RC-5 Rhythm", "RITMO", "Desligado, ligado ou pronto. Em pronto, a bateria entra e sai junto com o loop.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|On|Ready" },
        { "rc5_switch", "RC-5 Pedal Switch", "GRAVAR / TOCAR", "Pise para gravar, tocar e gravar por cima. Duas pisadas em um segundo param. Segure 2 segundos: tocando, desfaz ou refaz a última camada; parado, apaga.", ExtraParamKind::Button, 0.0f, 0.0f, 0.0f, 0.0f },
        { "rc5_stop", "RC-5 Stop", "PARAR", "Para o loop. Com ele parado, segure 2 segundos para apagar.", ExtraParamKind::Button, 0.0f, 0.0f, 0.0f, 0.0f },
        { "rc5_undo", "RC-5 Undo", "DESFAZER", "Tira a última camada gravada. Aperte de novo para trazê-la de volta.", ExtraParamKind::Button, 0.0f, 0.0f, 0.0f, 0.0f },
        { "rc5_clear", "RC-5 Clear", "APAGAR", "Apaga o loop inteiro.", ExtraParamKind::Button, 0.0f, 0.0f, 0.0f, 0.0f },
        { "rc5_reverse", "RC-5 Reverse", "REVERSO", "Toca o loop de trás para frente. Nesse modo não dá para gravar por cima.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_oneshot", "RC-5 1Shot", "TOCAR UMA VEZ", "O loop toca uma vez e para. Pisar enquanto toca volta ao começo.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_rec_action", "RC-5 Rec Action", "DEPOIS DE GRAVAR", "O que vem depois de gravar: já gravar por cima, como sai de fábrica, ou só tocar.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Rec > Dub|Rec > Play" },
        { "rc5_dub_mode", "RC-5 Dub Mode", "MODO DA CAMADA", "Somar junta o novo ao que existe. Trocar apaga o antigo por onde passa.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Overdub|Replace" },
        { "rc5_auto_rec", "RC-5 Auto Rec", "GRAVAÇÃO AUTOMÁTICA", "Ao pisar, o pedal espera você tocar para começar a gravar.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_start", "RC-5 Start Mode", "INÍCIO", "O loop entra na hora ou aumentando aos poucos.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Immediate|Fade In" },
        { "rc5_stop_mode", "RC-5 Stop Mode", "FINAL", "O loop para na hora, sumindo aos poucos ou quando a frase termina.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Immediate|Fade Out|Loop End" },
        { "rc5_fade", "RC-5 Fade Time", "DURAÇÃO DO FADE", "Quantos compassos dura o aumento do início ou a queda do final.", ExtraParamKind::Choice, 2.0f, 0.0f, 0.0f, 0.0f, DSP::rhythm::kFadeChoices },
        { "rc5_measure", "RC-5 Measure", "COMPASSOS", "Livre: a frase termina quando você pisar. Com um número, ela fecha sozinha depois desses compassos.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, DSP::rhythm::kMeasureChoices },
        { "rc5_reverb", "RC-5 Rhythm Reverb", "REVERB DO RITMO", "Ambiência só da bateria.", ExtraParamKind::Knob, 30.0f, 0.0f, 0.0f, 0.0f, nullptr, 0.0f, 100.0f, "int" },
        { "rc5_variation", "RC-5 Rhythm Variation", "VARIAÇÃO", "Cada levada tem duas partes, A e B.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "A|B" },
        { "rc5_var_change", "RC-5 Variation Change", "TROCA DA VARIAÇÃO", "A variação muda no próximo compasso ou quando o loop recomeça.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Measure|Loop End" },
        { "rc5_kit", "RC-5 Rhythm Kit", "KIT", "Som da bateria.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, DSP::rhythm::kKitChoices },
        { "rc5_beat", "RC-5 Rhythm Beat", "FÓRMULA DE COMPASSO", "De 2/4 a 15/8. Só muda com a memória vazia.", ExtraParamKind::Choice, 2.0f, 0.0f, 0.0f, 0.0f, DSP::rhythm::kBeatChoices },
        { "rc5_rhythm_start", "RC-5 Rhythm Start", "ENTRADA DO RITMO", "Com o ritmo em pronto: a bateria entra com o loop, no fim da gravação ou antes do loop.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Loop Start|Rec End|Before Loop" },
        { "rc5_rhythm_stop", "RC-5 Rhythm Stop", "SAÍDA DO RITMO", "A bateria segue sozinha, para com o loop ou para no fim da gravação.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|Loop Stop|Rec End" },
        { "rc5_rec_count", "RC-5 Rec Count", "CONTAGEM PARA GRAVAR", "Conta um compasso antes de gravar.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|1 Measure" },
        { "rc5_play_count", "RC-5 Play Count", "CONTAGEM PARA TOCAR", "Conta um compasso antes de tocar.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|1 Measure" },
        { "rc5_fill", "RC-5 Rhythm Fill", "VIRADA", "Faz uma virada quando a variação muda.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_part1", "RC-5 Rhythm Part 1", "PARTE 1", "Bumbo, ou o tambor grave nas levadas de percussão.", ExtraParamKind::Choice, 1.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_part2", "RC-5 Rhythm Part 2", "PARTE 2", "Caixa, aro ou tambor agudo.", ExtraParamKind::Choice, 1.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_part3", "RC-5 Rhythm Part 3", "PARTE 3", "Chimbal, condução ou chocalho.", ExtraParamKind::Choice, 1.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_part4", "RC-5 Rhythm Part 4", "PARTE 4", "Percussão extra.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Off|On" },
        { "rc5_tone_low", "RC-5 Rhythm Tone Low", "GRAVES DO RITMO", "Graves da bateria, de -10 a +10.", ExtraParamKind::Knob, 0.0f, 0.0f, 0.0f, 0.0f, nullptr, -10.0f, 10.0f, "int" },
        { "rc5_tone_high", "RC-5 Rhythm Tone High", "AGUDOS DO RITMO", "Agudos da bateria, de -10 a +10.", ExtraParamKind::Knob, 0.0f, 0.0f, 0.0f, 0.0f, nullptr, -10.0f, 10.0f, "int" }
    }} },
    // ---------------------------------------------------------------- BF-3 Flanger
    { PedalID::BF3, "bf3_bypass", "BF-3", "Flanger", "", "Flanger", 0xff8577b8u, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, true, 5, {{
        { "bf3_rate", "BF-3 Rate", "VELOCIDADE", "Rapidez do vaivém do efeito.", ExtraParamKind::Knob, 0.35f, 84.0f, 114.0f, 58.0f },
        { "bf3_depth", "BF-3 Depth", "PROFUNDIDADE", "O quanto o efeito varre de grave a agudo.", ExtraParamKind::Knob, 0.6f, 191.0f, 114.0f, 58.0f },
        { "bf3_manual", "BF-3 Manual", "MANUAL", "Região onde o flanger trabalha: à esquerda mais grave, à direita mais aguda.", ExtraParamKind::Knob, 0.4f, 298.0f, 114.0f, 58.0f },
        { "bf3_res", "BF-3 Resonance", "RESSONÂNCIA", "Realimentação. Mais à direita dá o som de avião a jato.", ExtraParamKind::Knob, 0.5f, 137.0f, 208.0f, 58.0f },
        { "bf3_mode", "BF-3 Mode", "MODO", "Padrão, Ultra com duas passagens, ou Gate e pan, que pica o som de um lado para o outro.", ExtraParamKind::Choice, 0.0f, 245.0f, 208.0f, 58.0f, "Standard|Ultra|Gate/Pan" }
    }} },
    // ---------------------------------------------------------------- PH-3 Phase Shifter
    { PedalID::PH3, "ph3_bypass", "PH-3", "Phaser", "", "Phaser", 0xff4d9b56u, 0u, 0xff17181bu,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 4, {{
        { "ph3_rate", "PH-3 Rate", "VELOCIDADE", "Rapidez do giro do phaser.", ExtraParamKind::Knob, 0.4f, 67.0f, 138.0f, 68.0f },
        { "ph3_depth", "PH-3 Depth", "PROFUND.", "O quanto o phaser varre.", ExtraParamKind::Knob, 0.7f, 144.0f, 138.0f, 68.0f },
        { "ph3_res", "PH-3 Resonance", "RESSON.", "Acentua os picos do efeito, mais vocal e cortante.", ExtraParamKind::Knob, 0.4f, 221.0f, 138.0f, 68.0f },
        { "ph3_stage", "PH-3 Stage", "ESTÁGIOS", "4 é o clássico; 8, 10 e 12 são mais densos. Descida e Subida giram sem fim numa direção; Degraus pula de um ponto a outro.", ExtraParamKind::Choice, 0.0f, 298.0f, 138.0f, 68.0f, "4|8|10|12|Fall|Rise|Step" }
    }} },
    // ---------------------------------------------------------------- FZ-2 Hyper Fuzz
    { PedalID::FZ2, "fz2_bypass", "FZ-2", "Hiper Fuzz", "", "Hiper Fuzz", 0xff26282bu, 0u, 0xffe6c64au,
      ExtraBody::Compact, ExtraKnob::BlackSilver, false, 5, {{
        { "fz2_level", "FZ-2 Level", "VOLUME", "Volume de saída.", ExtraParamKind::Knob, 0.5f, 84.0f, 114.0f, 58.0f },
        { "fz2_bass", "FZ-2 Bass", "GRAVES", "Reforça ou corta os graves.", ExtraParamKind::Knob, 0.5f, 191.0f, 114.0f, 58.0f },
        { "fz2_treble", "FZ-2 Treble", "AGUDOS", "Reforça ou corta os agudos.", ExtraParamKind::Knob, 0.5f, 298.0f, 114.0f, 58.0f },
        { "fz2_gain", "FZ-2 Gain", "GANHO", "Quantidade de fuzz. No modo Reforço, quanto o sinal limpo aumenta, até 25 dB.", ExtraParamKind::Knob, 0.5f, 137.0f, 208.0f, 58.0f },
        { "fz2_mode", "FZ-2 Mode", "MODO", "Fuzz I: cheio, com oitava acima. Fuzz II: sem médios, uma parede de som. Reforço: limpo, para empurrar um amp.", ExtraParamKind::Choice, 0.0f, 245.0f, 208.0f, 58.0f, "Fuzz I|Fuzz II|Boost" }
    }} },
    // ---------------------------------------------------------------- DD-8 Digital Delay
    { PedalID::DD8, "dd8_bypass", "DD-8", "Delay Digital", "", "Delay Digital", 0xffe4e6e8u, 0u, 0xff1d3f7au,
      ExtraBody::Compact, ExtraKnob::BlackSilver, true, 4, {{
        { "dd8_level", "DD-8 E.Level", "VOLUME", "Volume das repetições.", ExtraParamKind::Knob, 0.5f, 67.0f, 138.0f, 68.0f },
        { "dd8_feedback", "DD-8 Feedback", "REPETIÇÕES", "Quantas vezes o eco se repete. No máximo ele não acaba.", ExtraParamKind::Knob, 0.35f, 144.0f, 138.0f, 68.0f },
        { "dd8_time", "DD-8 Time", "TEMPO", "Tempo entre as repetições, de 20 ms a 2 segundos.", ExtraParamKind::Knob, 0.6f, 221.0f, 138.0f, 68.0f, nullptr, 0.0f, 1.0f, "dlytime" },
        { "dd8_mode", "DD-8 Mode", "MODO", "Oito sons de delay, do digital limpo ao reverso e ao shimmer.", ExtraParamKind::Choice, 0.0f, 298.0f, 138.0f, 68.0f, "Standard|Analog|Tape|Warm|Reverse|+Reverb|Shimmer|Modulate" }
    }} },
    // ---------------------------------------------------------------- RE-2 Space Echo
    { PedalID::RE2, "re2_bypass", "RE-2", "Eco de Fita", "", "Eco de Fita", 0xff24282au, 0xff2f7a58u, 0xfff2f5f8u,
      ExtraBody::Compact, ExtraKnob::BlackSilver, true, 7, {{
        { "re2_rate", "RE-2 Repeat Rate", "VELOC.", "Velocidade do motor da fita. Mais à direita, ecos mais curtos.", ExtraParamKind::Knob, 0.5f, 70.0f, 112.0f, 56.0f },
        { "re2_wow", "RE-2 Wow Flutter", "OSCILAÇÃO", "Quanto a fita treme, como uma máquina gasta.", ExtraParamKind::Knob, 0.3f, 147.0f, 112.0f, 56.0f },
        { "re2_intensity", "RE-2 Intensity", "REPETIÇÕES", "Quantas vezes o eco volta. No máximo ele se realimenta sozinho.", ExtraParamKind::Knob, 0.45f, 224.0f, 112.0f, 56.0f },
        { "re2_tone", "RE-2 Tone", "TOM", "Ecos mais graves ou mais agudos.", ExtraParamKind::Knob, 0.5f, 301.0f, 112.0f, 56.0f },
        { "re2_echo", "RE-2 Echo", "ECO", "Volume dos ecos.", ExtraParamKind::Knob, 0.5f, 108.0f, 208.0f, 56.0f },
        { "re2_reverb", "RE-2 Reverb", "REVERB", "Volume do reverb de mola, nos modos 5 a 11.", ExtraParamKind::Knob, 0.4f, 191.0f, 208.0f, 56.0f },
        { "re2_mode", "RE-2 Mode", "MODO", "Escolhe quais das três cabeças tocam. De 1 a 4 só eco; de 5 a 11 com reverb de mola.", ExtraParamKind::Choice, 0.0f, 274.0f, 208.0f, 56.0f, "1|2|3|4|5|6|7|8|9|10|11" }
    }} },
    // ---------------------------------------------------------------- EX-4 Effects Expander
    { PedalID::EX4, "ex4_bypass", "EX-4", "Pedaleira", "de 4 Blocos", "Pedaleira de 4 Blocos", 0xff1f2226u, 0u, 0xfff2f5f8u,
      ExtraBody::Multi, ExtraKnob::BlackSilver, true, ex4p::Count, {{
        { "ex4_level", "EX-4 Level", "VOLUME", "Volume de saída da pedaleira, igual para todas as memórias.", ExtraParamKind::Knob, 0.5f, 0.0f, 0.0f, 0.0f },
        { "ex4_structure", "EX-4 Structure", "LIGAÇÃO", "Como os quatro blocos se ligam: em fila ou com dois caminhos lado a lado.", ExtraParamKind::Choice, 0.0f, 0.0f, 0.0f, 0.0f, "Serial 1|Parallel 1|Serial 2|Parallel 2|Parallel 3" },
        BOSS_EX4_BLOCK("1", 65.0f, 0.50f, 0.50f, 0.50f, 0.50f, 0.50f, 0.50f),
        BOSS_EX4_BLOCK("2", 17.0f, 0.50f, 0.50f, 0.50f, 0.50f, 0.00f, 0.50f),
        BOSS_EX4_BLOCK("3", 61.0f, 0.60f, 0.35f, 0.50f, 0.00f, 0.00f, 0.50f),
        BOSS_EX4_BLOCK("4", 64.0f, 0.50f, 0.50f, 0.40f, 0.00f, 0.50f, 0.50f),
        BOSS_EX4_SET("ex4_mem_level", "Memory Level", "VOL. MEMÓRIA", "Volume desta memória. No meio não muda nada.", 0.444f),
        { "ex4_bpm", "EX-4 BPM", "BPM", "Andamento da memória. Vale para os efeitos com uma nota escolhida em NOTA.", ExtraParamKind::Knob, 120.0f, 0.0f, 0.0f, 0.0f, nullptr, 40.0f, 250.0f, "BPM" },
        BOSS_EX4_PICK("ex4_key", "Key", "TOM", "Tom da música, usado pelo harmonizador e pelas cordas da cítara.", 0.0f, "C (Am)|Db (Bbm)|D (Bm)|Eb (Cm)|E (C#m)|F (Dm)|F# (D#m)|G (Em)|Ab (Fm)|A (F#m)|Bb (Gm)|B (G#m)"),
        BOSS_EX4_PICK("ex4_order", "Order", "ORDEM", "Ordem dos quatro blocos.", 0.0f, "1234|1243|1324|1342|1423|1432|2134|2143|2314|2341|2413|2431|3124|3142|3214|3241|3412|3421|4123|4132|4213|4231|4312|4321"),
        BOSS_EX4_LANE("1", 1.0f), BOSS_EX4_LANE("2", 1.0f), BOSS_EX4_LANE("3", 2.0f), BOSS_EX4_LANE("4", 2.0f),
        BOSS_EX4_SET("ex4_a_level", "Mixer A Level", "VOLUME A", "Volume do caminho A.", 1.0f),
        BOSS_EX4_SET("ex4_b_level", "Mixer B Level", "VOLUME B", "Volume do caminho B.", 1.0f),
        BOSS_EX4_SET("ex4_balance", "Mixer Balance", "EQUILÍBRIO", "Mistura entre os caminhos A e B.", 0.5f),
        BOSS_EX4_SET("ex4_spread", "Mixer Spread", "ABERTURA", "Atrasa um pouco o caminho B para abrir o som.", 0.0f),
        BOSS_EX4_PICK("ex4_ns_on", "NS On", "NS", "Liga o redutor de ruído da pedaleira.", 0.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_ns_place", "NS Place", "NS LUGAR", "Onde o redutor de ruído entra.", 0.0f, "Input|FX1|FX2|FX3|FX4|Output|Send/Return|Divider A|Divider B|Mixer"),
        BOSS_EX4_SET("ex4_ns_threshold", "NS Threshold", "NS LIMIAR", "Abaixo deste volume o som é cortado.", 0.3f),
        BOSS_EX4_SET("ex4_ns_release", "NS Release", "NS SOLTURA", "Tempo que o som leva para sumir.", 0.4f),
        BOSS_EX4_SET("ex4_fv_position", "Foot Volume", "PEDAL VOL.", "Pedal de volume. Todo à direita é o volume normal.", 1.0f),
        BOSS_EX4_PICK("ex4_fv_place", "Foot Volume Place", "PEDAL LUGAR", "Onde o pedal de volume entra.", 5.0f, "Input|FX1|FX2|FX3|FX4|Output|Send/Return|Divider A|Divider B|Mixer"),
        BOSS_EX4_PICK("ex4_eq_on", "Global EQ", "EQ GERAL", "Liga o equalizador da saída, igual para todas as memórias.", 0.0f, "Off|On"),
        BOSS_EX4_SET("ex4_eq_low", "Global EQ Low", "EQ GRAVES", "Graves da saída, 20 dB para cada lado.", 0.5f),
        BOSS_EX4_SET("ex4_eq_mid", "Global EQ Mid", "EQ MÉDIOS", "Médios da saída, 20 dB para cada lado.", 0.5f),
        BOSS_EX4_SET("ex4_eq_mid_hz", "Global EQ Mid Freq", "EQ FREQ. MÉD.", "Frequência dos médios da saída.", 0.5f),
        BOSS_EX4_SET("ex4_eq_high", "Global EQ High", "EQ AGUDOS", "Agudos da saída, 20 dB para cada lado.", 0.5f),
        BOSS_EX4_SET("ex4_eq_low_cut", "Global EQ Low Cut", "CORTE GRAVE", "Tira os graves da saída.", 0.0f),
        BOSS_EX4_SET("ex4_eq_high_cut", "Global EQ High Cut", "CORTE AGUDO", "Tira os agudos da saída.", 1.0f),
        BOSS_EX4_PICK("ex4_fsw_mode", "Footswitch Mode", "MODO PEDAIS", "Memória: os pedais trocam de memória. Manual: ligam e desligam blocos.", 0.0f, "Memory|Manual"),
        BOSS_EX4_PICK("ex4_fsw_function", "Footswitch Function", "FUNÇÃO PEDAIS", "O que os dois pedais fazem no modo memória.", 0.0f, "Mem -/+|FX1/FX2|FX3/FX4|Bypass/Mem +"),
        BOSS_EX4_SET("ex4_seam", "Seam Level", "SOM NA TROCA", "Quanto do som limpo se ouve no instante em que a memória troca.", 0.0f),
        BOSS_EX4_PICK("ex4_carryover", "Carryover", "ECO CONTINUA", "Ligado, o eco e o reverb seguem soando quando você troca de memória.", 1.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_tempo_hold", "Tempo Hold", "PRENDE BPM", "Ligado, esta memória entra com o andamento que já estava.", 0.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_sys_bypass", "All Bypass", "SÓ O LIMPO", "Deixa a guitarra passar sem nenhum efeito.", 0.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_ns_detect", "NS Detect", "NS ESCUTA", "De onde o redutor de ruído mede o volume.", 0.0f, "Input|NS Input"),
        BOSS_EX4_PICK("ex4_ns2_on", "NS2 On", "NS2", "Liga o segundo redutor de ruído. Só com dois caminhos.", 0.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_ns2_place", "NS2 Place", "NS2 LUGAR", "Onde o segundo redutor de ruído entra.", 8.0f, "Input|FX1|FX2|FX3|FX4|Output|Send/Return|Divider A|Divider B|Mixer"),
        BOSS_EX4_SET("ex4_ns2_threshold", "NS2 Threshold", "NS2 LIMIAR", "Abaixo deste volume o som é cortado.", 0.3f),
        BOSS_EX4_SET("ex4_ns2_release", "NS2 Release", "NS2 SOLTURA", "Tempo que o som leva para sumir.", 0.4f),
        BOSS_EX4_PICK("ex4_ns2_detect", "NS2 Detect", "NS2 ESCUTA", "De onde o segundo redutor de ruído mede o volume.", 0.0f, "Input|NS Input"),
        BOSS_EX4_PICK("ex4_fv_curve", "Foot Volume Curve", "PEDAL CURVA", "Como o volume cresce com o pedal.", 2.0f, "Slow 1|Slow 2|Normal|Fast"),
        BOSS_EX4_SET("ex4_fv_min", "Foot Volume Min", "PEDAL MÍNIMO", "Volume com o calcanhar no chão.", 0.0f),
        BOSS_EX4_SET("ex4_fv_max", "Foot Volume Max", "PEDAL MÁXIMO", "Volume com a ponta no chão.", 1.0f),
        BOSS_EX4_PICK("ex4_sr_on", "Send/Return On", "S/R", "Liga o send/return desta memória.", 1.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_sr_place", "Send/Return Place", "S/R LUGAR", "Onde o pedal seguinte da pedaleira entra.", 5.0f, "Input|FX1|FX2|FX3|FX4|Output"),
        BOSS_EX4_PICK("ex4_sr_mode", "Send/Return Mode", "S/R MODO", "Normal: tudo passa pelo pedal de fora. Mistura: soma com o som que não passou.", 0.0f, "Normal|Direct Mix"),
        BOSS_EX4_SET("ex4_sr_send", "Send Level", "ENVIO", "Volume que sai para o pedal de fora.", 0.5f),
        BOSS_EX4_SET("ex4_sr_return", "Return Level", "RETORNO", "Volume que volta do pedal de fora.", 0.5f),
        BOSS_EX4_SET("ex4_sr_adjust", "Send/Return Adjust", "S/R AJUSTE", "Atrasa o som direto, em amostras, para casar com o pedal de fora. Só no modo mistura.", 0.0f),
        BOSS_EX4_PICK("ex4_sr_invert", "Return Invert", "S/R INVERTE", "Inverte a fase do som que volta.", 0.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_sys_sr", "Send/Return Mode Switch", "USA S/R", "Ligado, o pedal seguinte da pedaleira toca dentro da J-EX.", 0.0f, "Off|On"),
        BOSS_EX4_SET("ex4_in_gain", "Input Gain", "ENTRADA", "Volume do instrumento, 10 dB para cada lado.", 0.5f),
        BOSS_EX4_PICK("ex4_in_type", "Input Type", "INSTRUMENTO", "Guitarra ou baixo.", 0.0f, "Guitar|Bass"),
        BOSS_EX4_SET("ex4_exp", "Expression Pedal", "PEDAL EXP", "Pedal de expressão. Escolha em ASSIGN o que ele controla.", 0.0f),
        BOSS_EX4_PICK("ex4_sys_exp_hold", "Expression Hold", "PRENDE EXP", "Ligado, a posição do pedal de expressão vale também na memória seguinte.", 1.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_ctl1", "CTL 1", "CTL 1", "Pedal extra 1. Escolha em ASSIGN o que ele faz.", 0.0f, "Off|On"),
        BOSS_EX4_PICK("ex4_ctl2", "CTL 2", "CTL 2", "Pedal extra 2. Escolha em ASSIGN o que ele faz.", 0.0f, "Off|On"),
        BOSS_EX4_SET("ex4_int_time", "Internal Pedal Time", "TEMPO INT.", "Tempo que o pedal interno leva do mínimo ao máximo depois da troca de memória.", 0.5f),
        BOSS_EX4_SET("ex4_wave_rate", "Wave Pedal Rate", "VELOC. ONDA", "Velocidade do pedal que balança sozinho.", 0.4f),
        BOSS_EX4_PICK("ex4_wave_shape", "Wave Pedal Form", "ONDA", "Desenho do pedal que balança sozinho.", 2.0f, "Saw|Triangle|Sine"),
        BOSS_EX4_ASSIGN("1"),
        BOSS_EX4_ASSIGN("2"),
        BOSS_EX4_ASSIGN("3"),
        BOSS_EX4_ASSIGN("4"),
        BOSS_EX4_ASSIGN("5"),
        BOSS_EX4_ASSIGN("6"),
        BOSS_EX4_ASSIGN("7"),
        BOSS_EX4_ASSIGN("8")
    }} }
}};

#undef BOSS_EX4_BLOCK
#undef BOSS_EX4_KNOB
#undef BOSS_EX4_SET
#undef BOSS_EX4_PICK
#undef BOSS_EX4_LANE
#undef BOSS_EX4_ASSIGN

inline constexpr const ExtraPedalSpec* getExtraPedalSpec(PedalID id) noexcept
{
    const int i = static_cast<int>(id) - kFirstExtraPedalId;
    return (i >= 0 && i < kNumExtraPedals) ? &kExtraPedals[static_cast<std::size_t>(i)] : nullptr;
}

/** Description of a table-driven parameter by its id, or nullptr. */
inline const ExtraParamSpec* findExtraParam(std::string_view paramId, const ExtraPedalSpec** owner = nullptr) noexcept
{
    for (const auto& pedal : kExtraPedals)
        for (int i = 0; i < pedal.numParams; ++i)
            if (const auto& q = pedal.params[static_cast<std::size_t>(i)]; paramId == q.id)
            {
                if (owner != nullptr)
                    *owner = &pedal;
                return &q;
            }
    return nullptr;
}

} // namespace BossBD2Sim
