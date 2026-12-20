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
    { PedalID::TU3W, "TU-3W", "TU-3W Afinador cromático",  "UTILITY & PITCH",  "Buffer Waza e afinador de precisão",
      "Afinador cromático/estroboscópico de alta precisão com buffer discreto Waza Craft. Coloque primeiro na cadeia para condicionar a impedância dos captadores e silenciar ao afinar.",
      "tu3wBypass",  0xffd8e0ebu, 0xff2b313bu },
    { PedalID::XS1,  "XS-1",  "XS-1 Poly Shifter",      "UTILITY & PITCH",  "Transpositor polifônico e desafinação",
      "Transpositor polifônico (-7 a +7 semitons, oitavas e desafinação) com modo momentâneo ou travado. Coloque cedo, antes dos drives, para rastrear limpo.",
      "xs1_bypass",  0xff4ca1deu, 0xff21598eu },
    { PedalID::MO2,  "MO-2",  "MO-2 Multi Overtone",    "UTILITY & PITCH",  "Harmônicos MDP e mais riqueza",
      "Gerador de harmônicos MDP que soma brilho de 12 cordas, oitavas de órgão e largura estéreo. Funciona bem antes ou depois da distorção.",
      "mo2_bypass",  0xff6cb4e6u, 0xff2d6b9au },
    { PedalID::CP1X, "CP-1X", "CP-1X Compressor",       "DYNAMICS",         "Compressão multibanda MDP 18V",
      "Compressor multibanda de 18V que iguala a dinâmica sem esmagar o ataque da palhetada. Ótimo antes do overdrive para sustentação ou depois para acabamento de estúdio.",
      "cp1xBypass",  0xff5595e8u, 0xff194280u },
    { PedalID::BP1W, "BP-1W", "BP-1W Booster/Pré",   "DRIVE",            "Pré RE-201 / CE-1 / Natural",
      "Três pré-amplificadores analógicos clássicos (RE-201 Space Echo, CE-1 Chorus e Natural). Soma saturação quente, empurrão e peso harmônico antes do amp ou dos drives.",
      "bp1wBypass",  0xffd6ccbau, 0xff706552u },
    { PedalID::BD2W, "BD-2w", "BD-2w Blues Driver",     "DRIVE",            "Overdrive discreto classe A Waza",
      "Overdrive discreto classe A sensível à palhetada, com voz Standard e Custom (médio-graves Waza). Vai do limpo no limite da saturação até o crunch cantado.",
      "bypass",      0xff3e82f7u, 0xff19499eu },
    { PedalID::PX1,  "PX-1",  "PX-1 Plugout FX",        "DRIVE",            "9 pedais clássicos vintage",
      "Motor com vários pedais BOSS vintage (OD-1, DS-1, SD-1, SP-1, PH-1, SG-1, TW-1, PN-2, OC-2) para preencher qualquer timbre clássico na cadeia.",
      "px1_bypass",  0xff88b6e6u, 0xff3b4c63u },
    { PedalID::CE2W, "CE-2w", "CE-2w Chorus",           "MODULATION",       "Chorus analógico BBD e vibrato CE-1",
      "Chorus analógico BBD autêntico com CE-2 padrão, chorus estéreo CE-1 e vibrato. Coloque depois da distorção para uma modulação estéreo quente, estilo anos 80.",
      "ce2wBypass",  0xff4cc4e8u, 0xff1f6580u },
    { PedalID::DC2W, "DC-2W", "DC-2W Dimension C",      "MODULATION",       "Chorus espacial de 4 modos S / SDD-320",
      "Chorus espacial Dimension clássico de 4 botões (modos S e SDD-320) que abre o estéreo sem oscilar a afinação. Ideal depois da distorção ou antes do reverb.",
      "dc2w_bypass", 0xffb38cf5u, 0xff5a3787u },
    { PedalID::RT2,  "RT-2",  "RT-2 Rotary Ensemble",   "MODULATION",       "Simulador de caixa rotativa",
      "Simulador de caixa Leslie com corneta e tambor rotativos, rampa de velocidade lenta/rápida e drive. Soma movimento 3D giratório de órgão.",
      "rt2_bypass",  0xffdbd0b4u, 0xff756541u },
    { PedalID::DM2W, "DM-2w", "DM-2w Delay analógico",     "DELAY & REVERB",   "Eco BBD quente (Std 300 / Cust 800)",
      "Delay analógico BBD quente (300 ms Standard / 800 ms Custom) com agudos que caem naturalmente e ficam atrás do que você toca sem embolar os solos.",
      "dm2wBypass",  0xffe6434au, 0xff851a1fu },
    { PedalID::RV6,  "RV-6",  "RV-6 Reverb digital",    "DELAY & REVERB",   "Reverb de estúdio de 5 modos",
      "Reverb de estúdio de 5 modos (sala, salão, placa, mola e shimmer). Coloque perto do fim da cadeia para dar profundidade, espaço e caudas ambientes.",
      "rv6_bypass",  0xff9099a4u, 0xff454d58u },
    { PedalID::AC2,  "AC-2",  "AC-2 Simulador de violão","ACOUSTIC",         "Simulador de violão de 4 modos",
      "Transforma os captadores da guitarra em vozes de violão Standard, Jumbo, Enhance ou Piezo, modelando a ressonância do corpo e do tampo. Coloque primeiro.",
      "ac2_bypass",  0xffe5a72eu, 0xff8a580bu },
    { PedalID::BC1X, "BC-1X", "BC-1X Compressor de baixo",        "BASS",             "Compressor multibanda MDP para baixo",
      "Compressor multibanda de estúdio para baixo com medidor de redução de 14 LEDs. Mantém o peso e a clareza dos graves em todas as cordas.",
      "bc1x_bypass", 0xff2bb872u, 0xff125433u },
    { PedalID::BB1X, "BB-1X", "BB-1X Bass Driver",      "BASS",             "Pré e drive multibanda MDP para baixo",
      "Pré e overdrive multibanda para baixo com mistura, graves, agudos e drive. Mantém o grave fundamental firme enquanto soma harmônicos sujos em cima.",
      "bb1x_bypass", 0xff8c96a4u, 0xff2e343cu },
    { PedalID::OC2,  "OC-2",  "OC-2 Oitavador",            "BASS",             "Oitava abaixo analógica monofônica",
      "Lendário divisor analógico de oitava abaixo (-1 oitava, -2 oitavas e nível direto). Dá peso de sintetizador ao grave; coloque cedo para rastrear melhor.",
      "oc2_bypass",  0xff9e633du, 0xff52311du },
    { PedalID::GEB7, "GEB-7", "GEB-7 Equalizador de baixo",   "BASS",             "Equalizador gráfico de 7 bandas para baixo",
      "Equalizador gráfico de 7 bandas para baixo (50 Hz a 10 kHz, +/-15 dB) com volume. Molda o slap cavado, o rosnado dos médio-graves ou um reforço limpo para solo.",
      "geb7_bypass", 0xff8d949eu, 0xff4a4f56u },
    { PedalID::CEB3, "CEB-3", "CEB-3 Chorus de baixo",      "BASS",             "Chorus estéreo de baixo com crossover",
      "Chorus estéreo de baixo com filtro de graves ajustável, que deixa os graves fundamentais mono e firmes e modula só as frequências de cima.",
      "ceb3_bypass", 0xff7da4c4u, 0xff3b556bu },
    { PedalID::NS1X, "NS-1X", "NS-1X Supressor de ruído", "DYNAMICS",         "Gate e supressor de ruído de estúdio",
      "Supressor de ruído MDP com modos gate, redução e mudo, mais entrada de controle 4CM. Silencia o chiado dos captadores e do alto ganho sem perder timbre.",
      "ns1x_bypass", 0xffc9ccd2u, 0xff5b5f66u },
    { PedalID::GE7,  "GE-7",  "GE-7 Equalizador",         "DYNAMICS",         "Equalizador gráfico de 7 bandas para guitarra",
      "Equalizador gráfico de 7 bandas para guitarra (100 Hz a 6,4 kHz, +/-15 dB) com volume. Ideal como reforço de médios para solo antes do drive ou para moldar o timbre depois.",
      "ge7_bypass",  0xffd0cdc4u, 0xff4a4843u },
    { PedalID::IR2,  "IR-2",  "IR-2 Amp e caixa",     "AMP & CAB",        "11 amps e IRs Celestion",
      "11 conjuntos clássicos de amp e IR Celestion com EQ de 3 bandas, ambiência e canais A/B. Coloque no fim da cadeia para sair direto na DAW ou num FRFR.",
      "ir2_bypass",  0xff8fa3b8u, 0xff1e2229u },
    { PedalID::OD1,  "OD-1",  "OD-1 OverDrive",         "DRIVE",            "Overdrive assimétrico de 1977",
      "Overdrive original de 1977, com dois knobs e diodos de silício assimétricos, a famosa elevação em 720 Hz e saturação quente de ordem par, parecida com válvula.",
      "od1_bypass",  0xfff2cf43u, 0xff705a10u },
    { PedalID::SD1,  "SD-1",  "SD-1 Super OverDrive",   "DRIVE",            "Drive assimétrico clássico de 3 knobs",
      "Overdrive assimétrico clássico da BOSS que soma um controle de tom ao circuito do OD-1, para crunch firme de base e sustentação cantada no solo.",
      "sd1_bypass",  0xfff4d44au, 0xff745d12u },
    { PedalID::SD1W,  "SD-1W",  "SD-1W Super OverDrive",  "DRIVE",            "Drive Waza Craft Standard e Custom",
      "Super OverDrive Waza Craft todo discreto, com voz clássica Standard (S) e Custom (C), que traz mais graves, mais folga e ganho mais rico.",
      "sd1w_bypass",  0xfff7da52u, 0xff7a6314u },
    { PedalID::IR200, "IR-200", "IR-200 Amp e IR de caixa", "AMP & CAB",        "Carregador de IR duplo (8 amps de guitarra + 3 de baixo)",
      "Simulador topo de linha da série 200 com 8 amps de guitarra e 3 de baixo, dois slots de caixa/IR WAV simultâneos, EQ de 3 bandas e ambiência sala/estúdio/salão.",
      "ir200_bypass", 0xff282d35u, 0xff5a6678u },
    { PedalID::NAM,   "NAM-1",  "NAM-1 Amp neural",        "AMP & CAB",        "Neural Amp Modeler (captura .nam)",
      "Pedal dedicado ao Neural Amp Modeler, com troca instantânea de capturas .nam, ganho de entrada e saída, noise gate, EQ de 3 bandas e bypass sem estalos.",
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
