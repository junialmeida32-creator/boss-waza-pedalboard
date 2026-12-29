#pragma once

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
    const char* unit = "%";        // "%", "ST", "cent", "BPM", "notch", "midhz" (how the value is shown)
};

enum class ExtraBody : int
{
    Compact, // rubber pad
    Treadle, // expression pedal in place of the pad
    Looper   // compact with a screen
};

enum class ExtraKnob : int { BlackSilver, FlatSilver, FlatBlackRed };

inline constexpr int kMaxExtraParams = 36;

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
    }} }
}};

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
