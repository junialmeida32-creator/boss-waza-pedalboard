#pragma once

#include "../DSP/ExtraPedalSpecs.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Hover help for the pedals' own controls. Each entry names the control the way it is printed
// on the pedal and says in one short sentence what turning it does. The tooltip shows it as
// a title line ("J-CH · VELOCIDADE"), this sentence, and the current value.
//
// Tooltip text format used across the app: "TITLE\nBody". The look-and-feel draws the first
// line as a heading when the text has more than one line.
namespace BossBD2Sim::UI::ControlHelp
{
struct Entry
{
    const char* paramId;
    const char* pedal; // code shown on the pedal
    const char* label; // name printed next to the control
    const char* text;  // what it does
};

inline const Entry* find(const juce::String& paramId)
{
    static const Entry kTable[] = {
        // J-AF afinador
        { "tu3wBypass", "J-AF", "PEDAL", "Liga o afinador. Ligado, o som fica mudo para afinar em silêncio." },
        // J-TP transpositor
        { "xs1_balance", "J-TP", "EQUILÍBRIO", "Mistura do som original com o transposto. Todo à direita: só o transposto." },
        { "xs1_shift", "J-TP", "INTERVALO", "Quantos semitons ou oitavas o som sobe ou desce." },
        { "xs1_switch_mode", "J-TP", "PEDAL", "Liga/desliga: aperta uma vez. Momentâneo: só transpõe enquanto o pedal está apertado." },
        // J-CP compressor
        { "cp1xLevel", "J-CP", "VOLUME", "Volume de saída depois da compressão." },
        { "cp1xAttack", "J-CP", "ATAQUE", "Rapidez com que o compressor segura a palhetada. Mais à direita deixa passar mais ataque." },
        { "cp1xRatio", "J-CP", "TAXA", "Força da compressão. Mais à direita achata mais as diferenças de volume." },
        { "cp1xComp", "J-CP", "COMPRESSÃO", "Quanto do sinal é comprimido. Mais à direita: mais sustentação e menos dinâmica." },
        // J-BT booster
        { "bp1wLevel", "J-BT", "VOLUME", "Quanto o booster aumenta o volume." },
        { "bp1wGain", "J-BT", "GANHO", "Quanto o pré-amplificador satura. Mais à direita: mais quente e sujo." },
        // J-BL drive de blues
        { "level", "J-BL", "VOLUME", "Volume de saída do drive." },
        { "gain", "J-BL", "GANHO", "Quantidade de distorção, do quase limpo ao crunch." },
        { "tone", "J-BL", "TOM", "Brilho do som. À esquerda mais escuro, à direita mais agudo." },
        { "wazaMode", "J-BL", "MODO", "S: voz clássica. C: mais graves e médios, com mais folga." },
        // J-VT vintage
        { "px1_p1", "J-VT", "P1", "Primeiro controle do pedal vintage escolhido (o nome aparece na tela)." },
        { "px1_p2", "J-VT", "P2", "Segundo controle do pedal vintage escolhido (o nome aparece na tela)." },
        { "px1_p3", "J-VT", "P3", "Terceiro controle do pedal vintage escolhido, quando ele tem." },
        // J-CH chorus
        { "ce2wRate", "J-CH", "VELOCIDADE", "Rapidez da ondulação do chorus." },
        { "ce2wDepth", "J-CH", "PROFUNDIDADE", "Intensidade da ondulação. Mais à direita: mais desafinado e largo." },
        // J-DL delay
        { "dm2wRepeatRate", "J-DL", "TEMPO", "Tempo entre as repetições. Mais à direita: ecos mais espaçados." },
        { "dm2wIntensity", "J-DL", "REPETIÇÕES", "Quantas vezes o eco se repete antes de sumir." },
        { "dm2wEcho", "J-DL", "ECO", "Volume dos ecos em relação ao som direto." },
        { "dm2wMode", "J-DL", "MODO", "Padrão, personalizado (mais limpo e longo) ou modulado." },
        // J-DM dimension
        { "dc2w_mode", "J-DM", "TIMBRE", "Escolhe um dos quatro espaços do efeito, do mais sutil ao mais largo." },
        // J-RT rotativo
        { "rt2_level", "J-RT", "VOLUME", "Volume de saída do rotativo." },
        { "rt2_drive", "J-RT", "DISTORÇÃO", "Saturação da caixa rotativa, como um órgão no talo." },
        { "rt2_slow", "J-RT", "LENTO", "Velocidade do giro na posição lenta." },
        { "rt2_fast", "J-RT", "RÁPIDO", "Velocidade do giro na posição rápida." },
        // J-HM harmônicos
        { "mo2_balance", "J-HM", "EQUILÍBRIO", "Mistura do som original com os harmônicos criados." },
        { "mo2_tone", "J-HM", "TOM", "Brilho dos harmônicos." },
        { "mo2_detune", "J-HM", "DESAFINAÇÃO", "Desafina os harmônicos de leve para engrossar o som." },
        { "mo2_mode", "J-HM", "MODO", "Escolhe qual combinação de harmônicos é criada." },
        // J-RV reverb
        { "rv6_e_level", "J-RV", "MISTURA", "Quanto de reverb se mistura ao som direto." },
        { "rv6_tone", "J-RV", "TOM", "Brilho do reverb. À esquerda mais escuro." },
        { "rv6_time", "J-RV", "DURAÇÃO", "Quanto tempo o reverb leva para sumir." },
        { "rv6_mode", "J-RV", "MODO", "Tipo de ambiente: sala, salão, placa, mola, shimmer e outros." },
        // J-VL violão
        { "ac2_level", "J-VL", "VOLUME", "Volume do violão simulado." },
        { "ac2_top", "J-VL", "BRILHO", "Brilho das cordas, o 'chiado' do violão." },
        { "ac2_body", "J-VL", "CORPO", "Ressonância do corpo do violão. Mais à direita: mais grave e encorpado." },
        { "ac2_mode", "J-VL", "MODO", "Tipo de violão: padrão, jumbo, realce ou piezo." },
        // J-CPB compressor de baixo
        { "bc1x_level", "J-CPB", "VOLUME", "Volume de saída depois da compressão." },
        { "bc1x_release", "J-CPB", "SOLTURA", "Rapidez com que a compressão solta depois da nota." },
        { "bc1x_ratio", "J-CPB", "TAXA", "Força da compressão acima do limiar." },
        { "bc1x_threshold", "J-CPB", "LIMIAR", "A partir de que volume o compressor começa a agir. Mais à esquerda comprime mais." },
        // J-DRB drive de baixo
        { "bb1x_level", "J-DRB", "VOLUME", "Volume de saída do drive." },
        { "bb1x_blend", "J-DRB", "MISTURA", "Mistura do baixo limpo com o distorcido. Mantém o grave firme." },
        { "bb1x_low", "J-DRB", "GRAVES", "Reforça ou corta os graves." },
        { "bb1x_high", "J-DRB", "AGUDOS", "Reforça ou corta os agudos." },
        { "bb1x_drive", "J-DRB", "DISTORÇÃO", "Quantidade de distorção." },
        // J-OT oitavador
        { "oc2_direct_level", "J-OT", "DIRETO", "Volume da nota que você toca." },
        { "oc2_oct1_level", "J-OT", "OITAVA 1", "Volume da nota uma oitava abaixo." },
        { "oc2_oct2_level", "J-OT", "OITAVA 2", "Volume da nota duas oitavas abaixo." },
        // J-CHB chorus de baixo
        { "ceb3_e_level", "J-CHB", "MISTURA", "Quanto de chorus se mistura ao som direto." },
        { "ceb3_low_filter", "J-CHB", "FILTRO GRAVE", "Tira o chorus dos graves para o baixo não perder firmeza." },
        { "ceb3_rate", "J-CHB", "VELOCIDADE", "Rapidez da ondulação." },
        { "ceb3_depth", "J-CHB", "PROFUNDIDADE", "Intensidade da ondulação." },
        // J-NS supressor
        { "ns1x_threshold", "J-NS", "LIMIAR", "Abaixo de que volume o ruído é cortado. Mais à direita corta mais." },
        { "ns1x_decay", "J-NS", "DECAIMENTO", "Rapidez com que o som se fecha quando você para de tocar." },
        { "ns1x_damp", "J-NS", "AMORTECER", "Quanto o ruído é abaixado quando o supressor fecha." },
        { "ns1x_mode", "J-NS", "MODO", "Redução (suave), porta (corte seco) ou mudo." },
        { "ns1x_key_source", "J-NS", "DETECÇÃO", "De onde o supressor escuta: da guitarra (antes dos drives) ou do próprio ponto." },
        // J-AC amp e caixa
        { "ir2_type", "J-AC", "AMP/CAIXA", "Escolhe o amplificador e a caixa (clique para ver a lista)." },
        { "ir2_gain", "J-AC", "GANHO", "Saturação do amplificador." },
        { "ir2_level", "J-AC", "VOLUME", "Volume de saída." },
        { "ir2_bass", "J-AC", "GRAVES", "Graves do amplificador." },
        { "ir2_middle", "J-AC", "MÉDIOS", "Médios do amplificador." },
        { "ir2_treble", "J-AC", "AGUDOS", "Agudos do amplificador." },
        { "ir2_ambience", "J-AC", "AMBIÊNCIA", "Quanto de sala se mistura, como um microfone mais afastado." },
        { "ir2_channel", "J-AC", "CANAL", "Alterna entre os dois canais do amplificador." },
        // J-OD / J-SD / J-SDC
        { "od1_level", "J-OD", "VOLUME", "Volume de saída do overdrive." },
        { "od1_drive", "J-OD", "DISTORÇÃO", "Quantidade de distorção." },
        { "sd1_level", "J-SD", "VOLUME", "Volume de saída do overdrive." },
        { "sd1_tone", "J-SD", "TOM", "Brilho do som." },
        { "sd1_drive", "J-SD", "DISTORÇÃO", "Quantidade de distorção." },
        { "sd1w_level", "J-SDC", "VOLUME", "Volume de saída do overdrive." },
        { "sd1w_tone", "J-SDC", "TOM", "Brilho do som." },
        { "sd1w_drive", "J-SDC", "DISTORÇÃO", "Quantidade de distorção." },
        { "sd1w_mode", "J-SDC", "MODO", "S: voz clássica. C: mais graves e mais ganho." },
        // J-IR amp e IR
        { "ir200_amp_type", "J-IR", "AMP", "Escolhe o amplificador (clique para ver a lista numerada)." },
        { "ir200_cab_a", "J-IR", "CAIXA", "Escolhe a caixa e o microfone (clique para ver a lista)." },
        { "ir200_gain", "J-IR", "GANHO", "Saturação do amplificador." },
        { "ir200_level", "J-IR", "VOLUME", "Volume de saída." },
        { "ir200_bass", "J-IR", "GRAVES", "Graves do amplificador." },
        { "ir200_middle", "J-IR", "MÉDIOS", "Médios do amplificador." },
        { "ir200_treble", "J-IR", "AGUDOS", "Agudos do amplificador." },
        { "ir200_ambience", "J-IR", "AMBIÊNCIA", "Quanto da sala escolhida se mistura ao som." },
        { "ir200_ir_mix", "J-IR", "MISTURA IR", "Mistura das duas caixas (A e B). Clique para abrir as 32 memórias." },
        // J-NAM
        { "nam_input_db", "J-NAM", "ENTRADA", "Quanto sinal entra na captura. Mais alto satura mais o amp capturado." },
        { "nam_output_db", "J-NAM", "SAÍDA", "Volume de saída do J-NAM." },
        { "nam_bass", "J-NAM", "GRAVES", "Graves depois da captura." },
        { "nam_mid", "J-NAM", "MÉDIOS", "Médios depois da captura." },
        { "nam_treble", "J-NAM", "AGUDOS", "Agudos depois da captura." },
        { "nam_gate_enabled", "J-NAM", "GATE", "Corta o chiado quando você não está tocando." },
        { "nam_eq_enabled", "J-NAM", "EQ", "Liga o equalizador de 3 bandas depois da captura." },
        // Global
        { "inputTrim", "ENTRADA", "GANHO", "Nível da guitarra antes do primeiro pedal." },
        { "outputGain", "SAÍDA", "VOLUME", "Volume final da pedaleira." },
        // EQs
        { "ge7_level", "J-EQ", "VOLUME", "Volume de saída do equalizador." },
        { "geb7_level", "J-EQB", "VOLUME", "Volume de saída do equalizador." },
    };

    for (const auto& e : kTable)
        if (paramId == e.paramId)
            return &e;
    return nullptr;
}

// "TITLE\nBody" for a pedal control, or empty when there is nothing specific to say.
inline juce::String tipFor(const juce::String& paramId)
{
    if (const auto* e = find(paramId))
        return juce::String::fromUTF8(e->pedal) + juce::String::fromUTF8(" \xc2\xb7 ") + juce::String::fromUTF8(e->label)
               + "\n" + juce::String::fromUTF8(e->text);

    // Graphic EQ bands: ge7_b100 / geb7_b4500 ...
    if (paramId.startsWith("ge7_b") || paramId.startsWith("geb7_b"))
    {
        const auto hz = paramId.fromFirstOccurrenceOf("_b", false, false).getIntValue();
        const auto band = hz >= 1000 ? juce::String(hz / 1000.0, hz % 1000 == 0 ? 0 : 1) + " kHz" : juce::String(hz) + " Hz";
        return juce::String(paramId.startsWith("geb7") ? "J-EQB" : "J-EQ") + juce::String::fromUTF8(" \xc2\xb7 ") + band
               + "\n" + juce::String::fromUTF8("Para cima reforça, para baixo corta essa faixa (até 15 dB).");
    }

    // Table-driven pedals carry their own help.
    const BossBD2Sim::ExtraPedalSpec* owner = nullptr;
    if (const auto* q = BossBD2Sim::findExtraParam(paramId.toRawUTF8(), &owner))
        return juce::String(BossBD2Sim::getPedalMetadata(owner->id)->shortName) + juce::String::fromUTF8(" \xc2\xb7 ")
               + juce::String::fromUTF8(q->label) + "\n" + juce::String::fromUTF8(q->help);

    // Footswitches of every pedal.
    if (paramId.endsWithIgnoreCase("bypass") || paramId == "nam_enabled")
        return juce::String::fromUTF8("PEDAL\nLiga ou desliga o pedal. O LED aceso mostra que ele está soando.");

    return {};
}
} // namespace BossBD2Sim::UI::ControlHelp
