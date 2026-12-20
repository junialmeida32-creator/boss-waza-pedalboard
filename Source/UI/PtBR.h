#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Portuguese display text for parameter choices. Parameter values themselves stay
// in English so presets and DAW automation keep working; only what is shown changes.
namespace BossBD2Sim::ptbr
{
inline juce::String choice (const juce::String& en)
{
    static const std::pair<const char*, const char*> table[] = {
        { "Standard (S)", "Padrão (S)" },     { "Custom (C)", "Personalizado (C)" },
        { "Standard", "Padrão" },             { "Custom", "Personalizado" },
        { "1x (Off)", "1x (desligado)" },
        { "Down", "Para baixo" },             { "Detune", "Desafinar" },  { "Up", "Para cima" },
        { "Toggle", "Liga/desliga" },         { "Moment", "Momentâneo" },
        { "Pre-Drive", "Antes da distorção" }, { "Post-Drive", "Depois da distorção" },
        { "Cent", "Cents" },                  { "Stream", "Fluxo" },
        { "Chromatic", "Cromático" },         { "Chromatic b", "Cromático b" },
        { "Chromatic 2b", "Cromático 2b" },   { "Chromatic 3b", "Cromático 3b" },
        { "NAT (Natural)", "NAT (natural)" },
        { "CE-1 Chorus", "CE-1 chorus" },     { "CE-1 Vibrato", "CE-1 vibrato" },
        { "Mode 1", "Modo 1" },               { "Mode 2", "Modo 2" },     { "Mode 3", "Modo 3" },
        { "Mode I", "Modo I" },               { "Mode II", "Modo II" },   { "Mode III", "Modo III" },
        { "Room", "Sala" },                   { "Hall", "Salão" },        { "Plate", "Placa" },
        { "Spring", "Mola" },                 { "Shimmer", "Shimmer" },   { "Studio", "Estúdio" },
        { "Jumbo", "Jumbo" },                 { "Enhance", "Realce" },    { "Piezo", "Piezo" },
        { "Reduction", "Redução" },           { "Gate", "Porta (gate)" }, { "Mute", "Mudo" },
        { "Inline", "Em linha" },             { "Guitar Input 4CM", "Entrada da guitarra (4CM)" },
        { "CLEAN", "LIMPO" },                 { "NATURAL", "NATURAL" },
        { "Mono Mix", "Mono (mistura)" },     { "Stereo", "Estéreo" },    { "Mono", "Mono" },
        { "Clean", "Limpo" },                 { "Pushed", "Empurrado" },  { "Crunch", "Crunch" },
        { "Lead", "Solo" },                   { "Brown", "Brown" },       { "Acoustic", "Acústico" },
        { "Off", "Desligado" },               { "Half", "Metade" },       { "Max", "Máximo" },
        { "Standby", "Espera" },
        { "Vintage", "Vintage" },             { "Modern", "Moderno" },    { "Deep", "Profundo" },
        { "Rec", "Gravação" },                { "Blend", "Mistura" },     { "Live", "Ao vivo" },
        { "Panel", "Painel" },                { "Dry", "Seco" },          { "Flat", "Plano" },
        { "Mid Scoop", "Médios cavados" },    { "Bright", "Brilhante" },  { "Wide", "Amplo" },
        { "Off (All Front)", "Desligado (tudo na frente)" },
        { "Row 2 (Send/Return)", "Fileira 2 (envio/retorno)" },
        { "Empty", "Vazio" },
    };
    for (const auto& [from, to] : table)
        if (en == from)
            return juce::String::fromUTF8 (to);

    // "1 ST" / "2 OCT" style intervals
    if (en.endsWith (" ST"))
        return en.upToLastOccurrenceOf (" ST", false, false) + " semitom" + (en.startsWith ("1 ") ? "" : "s");
    if (en.endsWith (" OCT"))
        return en.upToLastOccurrenceOf (" OCT", false, false) + juce::String::fromUTF8 (" oitava") + (en.startsWith ("1 ") ? "" : "s");
    return en;
}

// Factory preset names are stored in sessions in English (and matched on load),
// so they are translated only for display.
inline juce::String presetName (const juce::String& en)
{
    static const std::pair<const char*, const char*> table[] = {
        { "Init (Clean Board)", "Início (pedaleira limpa)" },
        { "Studio Clean Comp (IR-2 Twin)", "Limpo de estúdio com compressor (IR-2 Twin)" },
        { "Boutique Edge", "Boutique no limite" },
        { "Classic Blues (BD-2w + IR-2)", "Blues clássico (BD-2w + IR-2)" },
        { "Waza Lead Stack (SD-1W + IR-200)", "Solo Waza com stack (SD-1W + IR-200)" },
        { "Vintage '77 OD-1 Crunch (IR-2)", "Crunch OD-1 vintage de 77 (IR-2)" },
        { "80s Dimension Clean (IR-200)", "Limpo Dimension anos 80 (IR-200)" },
        { "Classic CE-1 Chorus (IR-2)", "Chorus CE-1 clássico (IR-2)" },
        { "Leslie Slow Swirl (IR-2)", "Leslie girando lento (IR-2)" },
        { "Rotary Drive Solo (SD-1 + IR-2)", "Solo com rotativo e drive (SD-1 + IR-2)" },
        { "Eb Half-Step Drop (SD-1W + IR-200)", "Afinação meio tom abaixo, Mi bemol (SD-1W + IR-200)" },
        { "12-String Shimmer (IR-2)", "Brilho de 12 cordas (IR-2)" },
        { "Sub-Octave Blues (IR-2)", "Blues com oitava abaixo (IR-2)" },
        { "Organ Overtone Pad (IR-2)", "Pad de órgão com harmônicos (IR-2)" },
        { "Studio Room Blues (IR-2)", "Blues na sala de estúdio (IR-2)" },
        { "Cathedral Hall Clean", "Limpo em salão de catedral" },
        { "Vintage Spring Surf (IR-2 Twin)", "Surf com reverb de mola vintage (IR-2 Twin)" },
        { "Celestial Shimmer Pad (IR-200)", "Pad celestial com shimmer (IR-200)" },
        { "Studio Clean Twin (IR-200)", "Twin limpo de estúdio (IR-200)" },
        { "Katana Crunch FX Loop (SD-1W)", "Crunch no Katana com loop de efeitos (SD-1W)" },
        { "Brown Sound Lead (SD-1W + IR-2)", "Solo Brown Sound (SD-1W + IR-2)" },
        { "JC-120 80s Dimension (IR-200)", "JC-120 com Dimension anos 80 (IR-200)" },
        { "Guitar-to-Dreadnought (AC-22LX)", "Guitarra vira violão folk (AC-22LX)" },
        { "Jumbo 12-String Studio", "Violão jumbo de 12 cordas no estúdio" },
        { "Live Plugged Acoustic (Singer Pro)", "Violão plugado ao vivo (Singer Pro)" },
        { "Ambient Acoustic Shimmer", "Violão ambiente com shimmer" },
        { "Vintage Motown P-Bass (IR-200)", "P-Bass Motown vintage (IR-200)" },
        { "Modern Slap & Punch (IR-200)", "Slap moderno com pegada (IR-200)" },
        { "Analog Sub-Synth (OC-2 + IR-200)", "Sub-sintetizador analógico (OC-2 + IR-200)" },
        { "Rock Grind Bass (IR-200 SVT)", "Baixo rock sujo (IR-200 SVT)" },
        { "Tight High-Gain (NS-1X + SD-1 + IR-200)", "Alto ganho firme (NS-1X + SD-1 + IR-200)" },
        { "Mid-Boost Lead Solo (GE-7 + SD-1W + IR-2)", "Solo com reforço de médios (GE-7 + SD-1W + IR-2)" },
        { "Whisper-Quiet Studio Clean (IR-200)", "Limpo de estúdio silencioso (IR-200)" },
        { "Custom Empty Board (Clean)", "Pedaleira vazia (limpo)" },
        { "Vintage '77 OD-1 + Bassman (IR-200)", "OD-1 vintage de 77 + Bassman (IR-200)" },
        { "SD-1W Waza Plexi Stack (IR-200)", "SD-1W Waza com stack Plexi (IR-200)" },
        { "Boutique Vox Chime (IR-2 Diamond)", "Brilho Vox boutique (IR-2 Diamond)" },
        { "NAM-1 Neural Amp Studio Rig", "NAM-1 amp neural de estúdio" },
    };
    for (const auto& [from, to] : table)
        if (en == from)
            return juce::String::fromUTF8 (to);
    return en;
}
} // namespace BossBD2Sim::ptbr
