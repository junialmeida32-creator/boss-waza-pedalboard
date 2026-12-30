#pragma once
#include "../DSP/FxCatalog.h"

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
        { "Rich", "Encorpado" },              { "On", "Ligado" },
        { "Metronome", "Metrônomo" },         { "Baiao", "Baião" },
        { "Waltz 3/4", "Valsa 3/4" },         { "Ballad 6/8", "Balada 6/8" },
        { "Blues Shuffle", "Blues shuffle" },
        { "Analog", "Analógico" },            { "Tape", "Fita" },         { "Warm", "Quente" },
        { "Reverse", "Reverso" },             { "+Reverb", "Com reverb" }, { "Modulate", "Modulado" },
        { "Gate/Pan", "Gate e pan" },         { "Fall", "Descida" },      { "Rise", "Subida" },
        { "Step", "Degraus" },                { "Boost", "Reforço" },     { "Series", "Em fila" },
    };
    for (const auto& [from, to] : table)
        if (en == from)
            return juce::String::fromUTF8 (to);

    // "1 ST" / "2 OCT" style intervals
    if (en.endsWith (" ST"))
        return en.upToLastOccurrenceOf (" ST", false, false) + " semitom" + (en.trimCharactersAtStart ("+-").startsWith ("1 ") ? "" : "s");
    if (en.endsWith (" OCT"))
        return en.upToLastOccurrenceOf (" OCT", false, false) + juce::String::fromUTF8 (" oitava") + (en.trimCharactersAtStart ("+-").startsWith ("1 ") ? "" : "s");
    return en;
}

/** Options of the loop station. Its words are short and depend on the control, so they have their own list. */
inline juce::String looperChoice (const juce::String& paramId, const juce::String& en)
{
    if (paramId == "rc5_beat_pattern")
    {
        static const std::pair<const char*, const char*> families[] = {
            { "SimpleBeat", "Básico" }, { "GrooveBeat", "Groove" }, { "SideStick", "Aro" }, { "PercusBeat", "Percussão" },
            { "LatinBeat", "Latino" },  { "DanceBeat", "Dance" },   { "Metronome", "Metrônomo" }, { "Blank", "Silêncio" } };
        const auto family = en.trimCharactersAtEnd ("0123456789");
        const auto number = en.substring (family.length());
        juce::String name = family;
        for (const auto& [from, to] : families)
            if (family == from)
                name = juce::String::fromUTF8 (to);
        return number.isEmpty() ? name : name + " " + number;
    }
    if (paramId == "rc5_measure" && en != "Free")
        return en;
    static const std::pair<const char*, const char*> table[] = {
        { "Rec > Dub", "Gravar camada" }, { "Rec > Play", "Só tocar" },   { "Overdub", "Somar" },          { "Replace", "Trocar" },
        { "Immediate", "Na hora" },       { "Fade In", "Aos poucos" },    { "Fade Out", "Sumindo" },       { "Free", "Livre" },
        { "Measure", "No compasso" },     { "Loop Start", "Com o loop" }, { "Rec End", "Fim da gravação" }, { "Before Loop", "Antes do loop" },
        { "Loop Stop", "Com o loop" },    { "Loop End", "No fim do loop" }, { "Ready", "Pronto" },         { "1 Measure", "1 compasso" },
        { "Brush", "Vassourinha" },       { "Cajon", "Cajón" } };
    for (const auto& [from, to] : table)
        if (en == from)
            return juce::String::fromUTF8 (to);
    return choice (en);
}

inline juce::String choiceFor (const juce::String& paramId, const juce::String& en)
{
    if (paramId.startsWith ("ex4_"))
    {
        if (paramId.endsWith ("_type"))
            for (const auto& t : BossBD2Sim::kFxTypes)
                if (en == t.host)
                    return juce::String::fromUTF8 (t.name);
        static const std::pair<const char*, const char*> table[] = {
            { "Serial 1", "Série 1" },   { "Parallel 1", "Paralelo 1" }, { "Serial 2", "Série 2" }, { "Parallel 2", "Paralelo 2" }, { "Parallel 3", "Paralelo 3" },
            { "Before", "Antes" },       { "After", "Depois" },          { "Input", "Entrada" },    { "Output", "Saída" },
            { "Memory", "Memória" },     { "Manual", "Manual" },         { "Mem -/+", "Memória -/+" }, { "Bypass/Mem +", "Deslig./Mem. +" },
            { "Send/Return", "Send/return" }, { "Divider A", "Caminho A" }, { "Divider B", "Caminho B" }, { "Mixer", "Mixer" }, { "NS Input", "No lugar dele" },
            { "Slow 1", "Lenta 1" },     { "Slow 2", "Lenta 2" },        { "Normal", "Normal" },    { "Fast", "Rápida" },       { "Direct Mix", "Mistura" },
            { "Guitar", "Guitarra" },    { "Bass", "Baixo" },            { "PDL 1", "Pedal ▼" },    { "PDL 2", "Pedal ▲" },     { "EXP", "Expressão" },
            { "Internal", "Interno" },   { "Wave", "Onda" },             { "Saw", "Serra" },        { "Triangle", "Triângulo" }, { "Sine", "Seno" },
            { "Toggle", "Alterna" },     { "Moment", "Segura" } };
        for (const auto& [from, to] : table)
            if (en == from)
                return juce::String::fromUTF8 (to);
    }
    return paramId.startsWith ("rc5_") ? looperChoice (paramId, en) : choice (en);
}

// Factory preset names are stored in sessions in English (and matched on load),
// so they are translated only for display.
inline juce::String presetName (const juce::String& en)
{
    static const std::pair<const char*, const char*> table[] = {
        { "Init (Clean Board)", "Início (pedaleira limpa)" },
        { "Studio Clean Comp (IR-2 Twin)", "Limpo de estúdio com compressor (J-AC Twin)" },
        { "Boutique Edge", "Boutique no limite" },
        { "Classic Blues (BD-2w + IR-2)", "Blues clássico (J-BL + J-AC)" },
        { "Waza Lead Stack (SD-1W + IR-200)", "Solo JP Custom com stack (J-SDC + J-IR)" },
        { "Vintage '77 OD-1 Crunch (IR-2)", "Crunch J-OD vintage de 77 (J-AC)" },
        { "80s Dimension Clean (IR-200)", "Limpo Dimension anos 80 (J-IR)" },
        { "Classic CE-1 Chorus (IR-2)", "Chorus CE-1 clássico (J-AC)" },
        { "Leslie Slow Swirl (IR-2)", "Leslie girando lento (J-AC)" },
        { "Rotary Drive Solo (SD-1 + IR-2)", "Solo com rotativo e drive (J-SD + J-AC)" },
        { "Eb Half-Step Drop (SD-1W + IR-200)", "Afinação meio tom abaixo, Mi bemol (J-SDC + J-IR)" },
        { "12-String Shimmer (IR-2)", "Brilho de 12 cordas (J-AC)" },
        { "Sub-Octave Blues (IR-2)", "Blues com oitava abaixo (J-AC)" },
        { "Organ Overtone Pad (IR-2)", "Pad de órgão com harmônicos (J-AC)" },
        { "Studio Room Blues (IR-2)", "Blues na sala de estúdio (J-AC)" },
        { "Cathedral Hall Clean", "Limpo em salão de catedral" },
        { "Vintage Spring Surf (IR-2 Twin)", "Surf com reverb de mola vintage (J-AC Twin)" },
        { "Celestial Shimmer Pad (IR-200)", "Pad celestial com shimmer (J-IR)" },
        { "Studio Clean Twin (IR-200)", "Twin limpo de estúdio (J-IR)" },
        { "Katana Crunch FX Loop (SD-1W)", "Crunch no Katana com loop de efeitos (J-SDC)" },
        { "Brown Sound Lead (SD-1W + IR-2)", "Solo Brown Sound (J-SDC + J-AC)" },
        { "JC-120 80s Dimension (IR-200)", "JC-120 com Dimension anos 80 (J-IR)" },
        { "Guitar-to-Dreadnought (AC-22LX)", "Guitarra vira violão folk (AC-22LX)" },
        { "Jumbo 12-String Studio", "Violão jumbo de 12 cordas no estúdio" },
        { "Live Plugged Acoustic (Singer Pro)", "Violão plugado ao vivo (Singer Pro)" },
        { "Ambient Acoustic Shimmer", "Violão ambiente com shimmer" },
        { "Vintage Motown P-Bass (IR-200)", "P-Bass Motown vintage (J-IR)" },
        { "Modern Slap & Punch (IR-200)", "Slap moderno com pegada (J-IR)" },
        { "Analog Sub-Synth (OC-2 + IR-200)", "Sub-sintetizador analógico (J-OT + J-IR)" },
        { "Rock Grind Bass (IR-200 SVT)", "Baixo rock sujo (J-IR SVT)" },
        { "Tight High-Gain (NS-1X + SD-1 + IR-200)", "Alto ganho firme (J-NS + J-SD + J-IR)" },
        { "Mid-Boost Lead Solo (GE-7 + SD-1W + IR-2)", "Solo com reforço de médios (J-EQ + J-SDC + J-AC)" },
        { "Whisper-Quiet Studio Clean (IR-200)", "Limpo de estúdio silencioso (J-IR)" },
        { "Custom Empty Board (Clean)", "Pedaleira vazia (limpo)" },
        { "Vintage '77 OD-1 + Bassman (IR-200)", "J-OD vintage de 77 + Bassman (J-IR)" },
        { "SD-1W Waza Plexi Stack (IR-200)", "J-SDC com stack Plexi (J-IR)" },
        { "Boutique Vox Chime (IR-2 Diamond)", "Brilho Vox boutique (J-AC Diamond)" },
        { "NAM-1 Neural Amp Studio Rig", "J-NAM amp neural de estúdio" },
    };
    for (const auto& [from, to] : table)
        if (en == from)
            return juce::String::fromUTF8 (to);
    return en;
}
} // namespace BossBD2Sim::ptbr
