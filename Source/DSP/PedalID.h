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
    // From here on the pedals are table-driven (ExtraPedalSpecs.h). Ids are saved in
    // sessions and presets: never renumber, only append.
    XS100 = 27,
    PW3   = 28,
    DS1   = 29,
    DS2   = 30,
    HM2   = 31,
    MT2   = 32,
    OD3   = 33,
    OD1X  = 34,
    DS1X  = 35,
    CS3   = 36,
    TR2   = 37,
    AC3   = 38,
    AD2   = 39,
    RC5   = 40,
    BF3   = 41,
    PH3   = 42,
    FZ2   = 43,
    DD8   = 44,
    RE2   = 45,
    EX4   = 46,
    Count = 47
};

constexpr int kFirstExtraPedalId = 27;

constexpr int kNumModularSlots = 8;
constexpr int kNumPedalModels  = static_cast<int>(PedalID::Count) - 1;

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
    { PedalID::TU3W, "J-AF", "J-AF Afinador Cromático",  "UTILITY & PITCH",  "Buffer JP Custom e afinador de precisão",
      "Afinador cromático/estroboscópico de alta precisão com buffer discreto JP Custom. Coloque primeiro na cadeia para condicionar a impedância dos captadores e silenciar ao afinar.",
      "tu3wBypass",  0xffd8e0ebu, 0xff2b313bu },
    { PedalID::XS1,  "J-TP",  "J-TP Transpositor Polifônico",      "UTILITY & PITCH",  "Transpositor polifônico e desafinação",
      "Transpositor polifônico (-7 a +7 semitons, oitavas e desafinação) com modo momentâneo ou travado. Coloque cedo, antes dos drives, para rastrear limpo.",
      "xs1_bypass",  0xff4ca1deu, 0xff21598eu },
    { PedalID::MO2,  "J-HM",  "J-HM Multi Harmônicos",    "UTILITY & PITCH",  "Harmônicos MDP e mais riqueza",
      "Gerador de harmônicos MDP que soma brilho de 12 cordas, oitavas de órgão e largura estéreo. Funciona bem antes ou depois da distorção.",
      "mo2_bypass",  0xff6cb4e6u, 0xff2d6b9au },
    { PedalID::CP1X, "J-CP", "J-CP Compressor",       "DYNAMICS",         "Compressão multibanda MDP 18V",
      "Compressor multibanda de 18V que iguala a dinâmica sem esmagar o ataque da palhetada. Ótimo antes do overdrive para sustentação ou depois para acabamento de estúdio.",
      "cp1xBypass",  0xff5595e8u, 0xff194280u },
    { PedalID::BP1W, "J-BT", "J-BT Booster / Pré-amp",   "DRIVE",            "Pré RE-201 / CE-1 / Natural",
      "Três pré-amplificadores analógicos clássicos (RE-201 Space Echo, CE-1 Chorus e Natural). Soma saturação quente, empurrão e peso harmônico antes do amp ou dos drives.",
      "bp1wBypass",  0xffd6ccbau, 0xff706552u },
    { PedalID::BD2W, "J-BL", "J-BL Drive de Blues",     "DRIVE",            "Overdrive discreto classe A JP Custom",
      "Overdrive discreto classe A sensível à palhetada, com voz Standard e Custom (médio-graves JP Custom). Vai do limpo no limite da saturação até o crunch cantado.",
      "bypass",      0xff3e82f7u, 0xff19499eu },
    { PedalID::PX1,  "J-VT",  "J-VT Plugout FX",        "DRIVE",            "9 pedais clássicos vintage",
      "Motor com nove pedais vintage clássicos (overdrive, distorção, fuzz, phaser, wah, oitavador e outros) para preencher qualquer timbre clássico na cadeia.",
      "px1_bypass",  0xff88b6e6u, 0xff3b4c63u },
    { PedalID::CE2W, "J-CH", "J-CH Chorus",           "MODULATION",       "Chorus analógico BBD e vibrato CE-1",
      "Chorus analógico BBD autêntico com CE-2 padrão, chorus estéreo CE-1 e vibrato. Coloque depois da distorção para uma modulação estéreo quente, estilo anos 80.",
      "ce2wBypass",  0xff4cc4e8u, 0xff1f6580u },
    { PedalID::DC2W, "J-DM", "J-DM Dimension C",      "MODULATION",       "Chorus espacial de 4 modos S / SDD-320",
      "Chorus espacial Dimension clássico de 4 botões (modos S e SDD-320) que abre o estéreo sem oscilar a afinação. Ideal depois da distorção ou antes do reverb.",
      "dc2w_bypass", 0xffb38cf5u, 0xff5a3787u },
    { PedalID::RT2,  "J-RT",  "J-RT Caixa Rotativa",   "MODULATION",       "Simulador de caixa rotativa",
      "Simulador de caixa Leslie com corneta e tambor rotativos, rampa de velocidade lenta/rápida e drive. Soma movimento 3D giratório de órgão.",
      "rt2_bypass",  0xffdbd0b4u, 0xff756541u },
    { PedalID::DM2W, "J-DL", "J-DL Delay",     "DELAY & REVERB",   "Eco BBD quente (Std 300 / Cust 800)",
      "Delay analógico BBD quente (300 ms Standard / 800 ms Custom) com agudos que caem naturalmente e ficam atrás do que você toca sem embolar os solos.",
      "dm2wBypass",  0xffe6434au, 0xff851a1fu },
    { PedalID::RV6,  "J-RV",  "J-RV Reverb",    "DELAY & REVERB",   "Reverb de estúdio de 5 modos",
      "Reverb de estúdio de 5 modos (sala, salão, placa, mola e shimmer). Coloque perto do fim da cadeia para dar profundidade, espaço e caudas ambientes.",
      "rv6_bypass",  0xff9099a4u, 0xff454d58u },
    { PedalID::AC2,  "J-VL",  "J-VL Simulador de Violão","ACOUSTIC",         "Simulador de violão de 4 modos",
      "Transforma os captadores da guitarra em vozes de violão Standard, Jumbo, Enhance ou Piezo, modelando a ressonância do corpo e do tampo. Coloque primeiro.",
      "ac2_bypass",  0xffe5a72eu, 0xff8a580bu },
    { PedalID::BC1X, "J-CPB", "J-CPB Compressor de Baixo",        "BASS",             "Compressor multibanda MDP para baixo",
      "Compressor multibanda de estúdio para baixo com medidor de redução de 14 LEDs. Mantém o peso e a clareza dos graves em todas as cordas.",
      "bc1x_bypass", 0xff2bb872u, 0xff125433u },
    { PedalID::BB1X, "J-DRB", "J-DRB Drive de Baixo",      "BASS",             "Pré e drive multibanda MDP para baixo",
      "Pré e overdrive multibanda para baixo com mistura, graves, agudos e drive. Mantém o grave fundamental firme enquanto soma harmônicos sujos em cima.",
      "bb1x_bypass", 0xff8c96a4u, 0xff2e343cu },
    { PedalID::OC2,  "J-OT",  "J-OT Oitavador",            "BASS",             "Oitava abaixo analógica monofônica",
      "Lendário divisor analógico de oitava abaixo (-1 oitava, -2 oitavas e nível direto). Dá peso de sintetizador ao grave; coloque cedo para rastrear melhor.",
      "oc2_bypass",  0xff9e633du, 0xff52311du },
    { PedalID::GEB7, "J-EQB", "J-EQB Equalizador de Baixo",   "BASS",             "Equalizador gráfico de 7 bandas para baixo",
      "Equalizador gráfico de 7 bandas para baixo (50 Hz a 10 kHz, +/-15 dB) com volume. Molda o slap cavado, o rosnado dos médio-graves ou um reforço limpo para solo.",
      "geb7_bypass", 0xff8d949eu, 0xff4a4f56u },
    { PedalID::CEB3, "J-CHB", "J-CHB Chorus de Baixo",      "BASS",             "Chorus estéreo de baixo com crossover",
      "Chorus estéreo de baixo com filtro de graves ajustável, que deixa os graves fundamentais mono e firmes e modula só as frequências de cima.",
      "ceb3_bypass", 0xff7da4c4u, 0xff3b556bu },
    { PedalID::NS1X, "J-NS", "J-NS Supressor de Ruído", "DYNAMICS",         "Gate e supressor de ruído de estúdio",
      "Supressor de ruído MDP com modos gate, redução e mudo, mais entrada de controle 4CM. Silencia o chiado dos captadores e do alto ganho sem perder timbre.",
      "ns1x_bypass", 0xffc9ccd2u, 0xff5b5f66u },
    { PedalID::GE7,  "J-EQ",  "J-EQ Equalizador",         "DYNAMICS",         "Equalizador gráfico de 7 bandas para guitarra",
      "Equalizador gráfico de 7 bandas para guitarra (100 Hz a 6,4 kHz, +/-15 dB) com volume. Ideal como reforço de médios para solo antes do drive ou para moldar o timbre depois.",
      "ge7_bypass",  0xffd0cdc4u, 0xff4a4843u },
    { PedalID::IR2,  "J-AC",  "J-AC Amp e Caixa",     "AMP & CAB",        "11 amps e IRs Celestion",
      "11 conjuntos clássicos de amp e IR Celestion com EQ de 3 bandas, ambiência e canais A/B. Coloque no fim da cadeia para sair direto na DAW ou num FRFR.",
      "ir2_bypass",  0xff8fa3b8u, 0xff1e2229u },
    { PedalID::OD1,  "J-OD",  "J-OD OverDrive",         "DRIVE",            "Overdrive assimétrico de 1977",
      "Overdrive original de 1977, com dois knobs e diodos de silício assimétricos, a famosa elevação em 720 Hz e saturação quente de ordem par, parecida com válvula.",
      "od1_bypass",  0xfff2cf43u, 0xff705a10u },
    { PedalID::SD1,  "J-SD",  "J-SD Super OverDrive",   "DRIVE",            "Drive assimétrico clássico de 3 knobs",
      "Overdrive assimétrico clássico que soma um controle de tom ao circuito do J-OD, para crunch firme de base e sustentação cantada no solo.",
      "sd1_bypass",  0xfff4d44au, 0xff745d12u },
    { PedalID::SD1W,  "J-SDC",  "J-SDC Super OverDrive Custom",  "DRIVE",            "Drive JP Custom, voz Standard e Custom",
      "Super OverDrive JP Custom todo discreto, com voz clássica Standard (S) e Custom (C), que traz mais graves, mais folga e ganho mais rico.",
      "sd1w_bypass",  0xfff7da52u, 0xff7a6314u },
    { PedalID::IR200, "J-IR", "J-IR Amp e IR de Caixa", "AMP & CAB",        "Carregador de IR duplo (8 amps de guitarra + 3 de baixo)",
      "Simulador topo de linha da série 200 com 8 amps de guitarra e 3 de baixo, dois slots de caixa/IR WAV simultâneos, EQ de 3 bandas e ambiência sala/estúdio/salão.",
      "ir200_bypass", 0xff282d35u, 0xff5a6678u },
    { PedalID::NAM,   "J-NAM",  "J-NAM Amp Neural",        "AMP & CAB",        "Neural Amp Modeler (captura .nam)",
      "Pedal dedicado ao Neural Amp Modeler, com troca instantânea de capturas .nam, ganho de entrada e saída, noise gate, EQ de 3 bandas e bypass sem estalos.",
      "nam_enabled",  0xff22d3eeu, 0xff0d3a46u },
    { PedalID::XS100, "J-TPP", "J-TPP Transpositor com Pedal", "UTILITY & PITCH", "Transpositor polifônico com pedal, até 4 oitavas",
      "Transpositor polifônico com pedal de expressão: sobe ou desce até 4 oitavas com o pé, com tempo de subida e descida separados e afinação fixa somada. Coloque cedo, antes dos drives.",
      "xs100_bypass", 0xff3f8fdcu, 0xff1b4f86u },
    { PedalID::PW3, "J-WH", "J-WH Wah de Pé", "MODULATION", "Pedal de wah com voz vintage e encorpada",
      "Wah clássico de pé, com a voz Vintage dos anos 60 e a Encorpada, que mantém os graves. Coloque antes da distorção para o som tradicional.",
      "pw3_bypass", 0xff9aa3aeu, 0xff26292eu },
    { PedalID::DS1, "J-DS", "J-DS Distortion", "DRIVE", "A distorção laranja clássica",
      "Distorção clássica de três knobs, com o tom que afunda os médios no meio do curso. Base de muito rock dos anos 80 e 90.",
      "ds1_bypass", 0xfff28434u, 0xff7a3a0cu },
    { PedalID::DS2, "J-DT", "J-DT Turbo Distortion", "DRIVE", "Distorção com modo Turbo para solo",
      "Duas distorções em uma: a I é quente e plana, a II empurra os médios para o solo aparecer na banda. Funciona muito bem em amp limpo.",
      "ds2_bypass", 0xfff0702au, 0xff74300au },
    { PedalID::HM2, "J-MP", "J-MP Heavy Metal", "DRIVE", "A motosserra do metal sueco",
      "Distorção pesada com graves e agudos separados. Com tudo no máximo dá o famoso som de motosserra do death metal sueco.",
      "hm2_bypass", 0xfff07a22u, 0xff2a2c30u },
    { PedalID::MT2, "J-MZ", "J-MZ Metal Zone", "DRIVE", "Alto ganho com médios paramétricos",
      "Distorção de altíssimo ganho e sustentação longa, com equalizador de três bandas e médios ajustáveis de 240 Hz a 6,3 kHz.",
      "mt2_bypass", 0xffa9b0bau, 0xff33363bu },
    { PedalID::OD3, "J-ODD", "J-ODD OverDrive Duplo", "DRIVE", "Overdrive de dois estágios, cheio e aberto",
      "Overdrive de dois estágios em paralelo, com mais graves e dinâmica do que os clássicos. Vai do limpo quente ao crunch encorpado.",
      "od3_bypass", 0xffeec040u, 0xff6e5510u },
    { PedalID::OD1X, "J-ODX", "J-ODX OverDrive X", "DRIVE", "Overdrive moderno da série X",
      "Overdrive moderno que trata cada faixa em separado: a palhetada continua clara com muito ganho, e graves e agudos têm knobs próprios.",
      "od1x_bypass", 0xfff4d23cu, 0xff6f5a0eu },
    { PedalID::DS1X, "J-DSX", "J-DSX Distortion X", "DRIVE", "Distorção moderna da série X",
      "Distorção moderna de alto ganho com graves firmes e notas separadas nos acordes. Graves e agudos têm knobs próprios.",
      "ds1x_bypass", 0xfff49a48u, 0xff7a420fu },
    { PedalID::CS3, "J-CS", "J-CS Compressor Sustentador", "DYNAMICS", "Compressor clássico com controle de tom",
      "Compressor clássico que alonga a nota e iguala o volume. O controle de tom devolve o brilho. Ótimo para limpo de estúdio e slide.",
      "cs3_bypass", 0xff5db2e6u, 0xff1d4d6eu },
    { PedalID::TR2, "J-TR", "J-TR Tremolo", "MODULATION", "Tremolo com onda ajustável",
      "Tremolo que vai da oscilação suave dos amps antigos até o som picotado, com a forma da onda ajustável. Coloque depois dos drives.",
      "tr2_bypass", 0xff52b985u, 0xff1c5238u },
    { PedalID::AC3, "J-VLR", "J-VLR Simulador de Violão com Reverb", "ACOUSTIC", "Simulador de violão de 4 modos com reverb",
      "Faz a guitarra soar como violão folk, jumbo, realçado ou com captador piezo, já com reverb embutido. Use sem distorção, direto numa saída limpa.",
      "ac3_bypass", 0xffcb8c4fu, 0xff5e3a18u },
    { PedalID::AD2, "J-PV", "J-PV Pré-amp de Violão", "ACOUSTIC", "Pré para violão elétrico, com antimicrofonia",
      "Para ligar um violão de verdade: devolve a ressonância da madeira que o captador perde, soma ambiência e corta microfonia com o filtro notch.",
      "ad2_bypass", 0xffe0cfa9u, 0xff4a2f1du },
    { PedalID::RC5, "J-LP", "J-LP Estação de Loop", "DELAY & REVERB", "Grava e toca em cima, com bateria",
      "Loop station com até 3 minutos em estéreo, camadas ilimitadas, desfazer e refazer, e bateria com 13 levadas. Coloque por último na cadeia.",
      "rc5_bypass", 0xffe0474fu, 0xff6a1418u },
    { PedalID::BF3, "J-FL", "J-FL Flanger", "MODULATION", "Flanger estéreo com modos Ultra e Gate",
      "Do leve movimento ao som de avião a jato. O modo Ultra passa o som duas vezes, e o Gate e pan pica o som de um lado para o outro.",
      "bf3_bypass", 0xff9c8fd0u, 0xff3a3168u },
    { PedalID::PH3, "J-PH", "J-PH Phaser", "MODULATION", "Phaser de 4 a 12 estágios, com giro sem fim",
      "Phaser com 4, 8, 10 ou 12 estágios, mais os modos que sobem ou descem sem fim e o que anda em degraus.",
      "ph3_bypass", 0xff63b56du, 0xff1f4d26u },
    { PedalID::FZ2, "J-FZ", "J-FZ Hiper Fuzz", "DRIVE", "Fuzz com oitava, em dois sons, e reforço limpo",
      "Fuzz pesado com oitava acima. O modo I é cheio, o II tira os médios e vira uma parede de som, e o terceiro é um reforço limpo.",
      "fz2_bypass", 0xffe6c64au, 0xff4d3f0cu },
    { PedalID::DD8, "J-DD", "J-DD Delay Digital", "DELAY & REVERB", "Delay de até 2 segundos, com 8 sons",
      "Delay digital de 20 ms a 2 segundos: limpo, analógico, fita, quente, reverso, com reverb, shimmer e modulado.",
      "dd8_bypass", 0xffd5dbe4u, 0xff1d3f7au },
    { PedalID::RE2, "J-EF", "J-EF Eco de Fita", "DELAY & REVERB", "Eco de fita com três cabeças e reverb de mola",
      "Máquina de eco de fita dos anos 70: três cabeças combinadas em 11 modos, saturação, oscilação da fita e reverb de mola.",
      "re2_bypass", 0xff45a37au, 0xff154a33u },
    { PedalID::EX4, "J-EX", "J-EX Pedaleira de 4 Blocos", "UTILITY & PITCH", "Quatro efeitos à escolha num pedal só",
      "Pedaleira compacta com quatro blocos livres. Cada bloco recebe qualquer efeito da lista, e eles podem tocar em fila ou em dois caminhos paralelos.",
      "ex4_bypass", 0xff59b8ffu, 0xff143a5cu }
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
        { "UTILITY & PITCH", "UTILIT\xC3\x81RIOS E AFINA\xC3\x87\xC3\x83O" },
        { "ACOUSTIC",        "VIOL\xC3\x83O" },
        { "BASS",            "BAIXO" },
        { "DYNAMICS",        "DIN\xC3\x82MICA" },
        { "DRIVE",           "DISTOR\xC3\x87\xC3\x83O" },
        { "MODULATION",      "MODULA\xC3\x87\xC3\x83O" },
        { "DELAY & REVERB",  "DELAY E REVERB" },
        { "AMP & CAB",       "AMP E CAIXA" },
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

// Value of the "pedalRouting" parameter for each pedal's own screen. 26 is the whole board and is
// saved in every session and preset, so pedals 1..26 use id - 1 and the later ones use their id.
constexpr int kRouteAllChain = 26;
constexpr int kNumRoutes     = static_cast<int>(PedalID::Count);

inline constexpr int pedalIdToRouteIndex(PedalID id) noexcept
{
    const int v = static_cast<int>(id);
    if (v <= 0 || v >= static_cast<int>(PedalID::Count))
        return -1;
    return v <= kRouteAllChain ? v - 1 : v;
}

inline constexpr PedalID routeIndexToPedalID(int routeIdx) noexcept
{
    if (routeIdx < 0 || routeIdx >= kNumRoutes || routeIdx == kRouteAllChain)
        return PedalID::Empty;
    return static_cast<PedalID>(routeIdx < kRouteAllChain ? routeIdx + 1 : routeIdx);
}

} // namespace BossBD2Sim
