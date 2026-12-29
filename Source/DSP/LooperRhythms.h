#pragma once

#include <array>
#include <cstdint>
#include <iterator>

/**
 * Drum machine of the J-LP: the pattern families, kits and beats of the RC-5, written and synthesised
 * here (the originals are samples that are not published).
 *
 * Each pattern is one 4/4 bar of sixteenths, or of eighth-note triplets. Longer beats go round it
 * again, shorter ones cut it. Capitals are accents. K kick, N snare, H hat, O open hat, R ride,
 * I rim, L low hand drum, G high hand drum, S shaker, C click.
 */
namespace BossBD2Sim::DSP::rhythm
{

inline constexpr const char* kVoiceLetters = "KNHORILGSC";
enum Voice { Kick, Snare, Hat, Open, Ride, Rim, Low, High, Shaker, Click, NumVoices };
inline constexpr int kParts = 4;

struct Bar { const char* part[kParts]; };
struct Pattern
{
    bool triplet;
    Bar a, b;
};

// Hat, ride and shaker lines that many patterns share
inline constexpr const char* kHat8    = "H.h.H.h.H.h.H.h.";
inline constexpr const char* kHat16   = "HhhhHhhhHhhhHhhh";
inline constexpr const char* kHat4    = "H...H...H...H...";
inline constexpr const char* kHatOpen = "H.h.H.h.H.h.H.O.";
inline constexpr const char* kOff     = "..O...O...O...O.";
inline constexpr const char* kRide8   = "R.r.R.r.R.r.R.r.";
inline constexpr const char* kRide4   = "R...R...R...R...";
inline constexpr const char* kShuf    = "H.hH.hH.hH.h";
inline constexpr const char* kShufR   = "R.rR.rR.rR.r";
inline constexpr const char* kSwing   = "R..R.rR..R.r";
inline constexpr const char* kSwingH  = "H..O.hH..O.h";
inline constexpr const char* kTrip    = "HhhHhhHhhHhh";
inline constexpr const char* kShk16   = "SsSsSsSsSsSsSsSs";
inline constexpr const char* kShk8    = "S.s.S.s.S.s.S.s.";
inline constexpr const char* kShkT    = "S.sS.sS.sS.s";
inline constexpr const char* kTamb    = "....S.......S...";
inline constexpr const char* kTambT   = "...S.....S..";
inline constexpr const char* kNone    = "................";
inline constexpr const char* kNoneT   = "............";

inline constexpr Pattern kPatterns[] = {
    // SimpleBeat 1-4
    { false, { { "K.......K.......", "....N.......N...", kHat8, kShk8 } },    { { "K.......K.k.....", "....N.......N...", kRide8, kShk8 } } },
    { false, { { "K.......K.......", "....N.......N...", kHat4, kTamb } },    { { "K.....k.K.......", "....N.......N...", kHat8, kTamb } } },
    { false, { { "K.....k.K.......", "....N.......N...", kHat8, kShk16 } },   { { "K.....k.K.....k.", "....N.......N...", kHatOpen, kShk16 } } },
    { false, { { "K.......K.K.....", "....N.......N...", kHat16, kTamb } },   { { "K..k....K.K.....", "....N.......N..n", kRide8, kTamb } } },
    // GrooveBeat 1-7
    { false, { { "K..k..k.K.......", "....N.......N...", kHat8, kShk16 } },   { { "K..k..k.K..k....", "....N..n....N...", kHatOpen, kShk16 } } },
    { false, { { "K......kK.k.....", "....N.......N...", kHat16, kTamb } },   { { "K......kK.k....k", "....N..n.n..N...", kHat16, kTamb } } },
    { false, { { "K.k.......k.....", "....N.......N...", kHat8, kShk8 } },    { { "K.k....k..k.....", "....N.......N.n.", kRide8, kShk8 } } },
    { false, { { "K.....K...K.....", "....N.......N...", kHat8, kShk16 } },   { { "K.....K...K..k..", "....N.......N...", kHatOpen, kShk16 } } },
    { false, { { "K..k......k..k..", "....N.......N...", kHat16, kTamb } },   { { "K..k..k...k..k..", "....N..n....N..n", kHat16, kTamb } } },
    { false, { { "K.......k.k.....", "....N..n.n..N...", kHat8, kShk8 } },    { { "K..k....k.k.....", "....N..n.n..N.n.", kRide8, kShk8 } } },
    { false, { { "K...........k...", "........N.......", kHat8, kShk16 } },   { { "K.k.........k.k.", "........N.....n.", kHat16, kShk16 } } },
    // Rock 1-4
    { false, { { "K.......K.......", "....N.......N...", kHatOpen, kTamb } }, { { "K.....k.K.K.....", "....N.......N...", kRide8, kTamb } } },
    { false, { { "K.k.....K.K.....", "....N.......N...", kHat8, kTamb } },    { { "K.k...k.K.K.....", "....N.......N.nn", kRide8, kTamb } } },
    { false, { { "K.k...K...K...k.", "....N.......N...", "O.o.O.o.O.o.O.o.", kTamb } }, { { "K.k.k.k.K.k.k.k.", "....N.......N...", kRide4, kTamb } } },
    { false, { { "KkKkKkKkKkKkKkKk", "....N.......N...", "O...O...O...O...", kTamb } }, { { "K.kkK.kkK.kkK.kk", "....N.......N...", kRide4, kTamb } } },
    // Funk 1-4
    { false, { { "K.k.......k..k..", "....N..n.n..N..n", kHat16, kShk16 } },  { { "K.k...k...k..k..", "....N..n.n..N..n", "HhhhHhhhHhhhHhOh", kShk16 } } },
    { false, { { "K..k......K..k..", "....N..n.n..N..n", "HhhhHhhhHhhhHhO.", kTamb } }, { { "K..k...k..K..k..", "....N..n.n.nN..n", kHat16, kTamb } } },
    { false, { { "K.....k..k.k....", "....N..n....N.n.", kHat8, kShk16 } },   { { "K.k...k..k.k....", "....N..n.n..N.n.", kHatOpen, kShk16 } } },
    { false, { { "K.K...k...K.....", "....N..n.n..n.N.", kHat16, "I..i..i...i..i.." } }, { { "K.K...k...K..k..", "....N..n.n..n.N.", kRide8, "I..i..i...i..i.." } } },
    // Shuffle 1-5
    { true,  { { "K.....K.....", "...N.....N..", kShuf, kTambT } },            { { "K.....K.k...", "...N.....N..", kShufR, kTambT } } },
    { true,  { { "K.k...K.k...", "...N.....N..", kShuf, kShkT } },             { { "K.k..kK.k...", "...N.....N.n", kShufR, kShkT } } },
    { true,  { { "K....kK.....", "...N.....N..", kTrip, kTambT } },            { { "K....kK.k..k", "...N.....N..", kTrip, kTambT } } },
    { true,  { { "K.kK.kK.kK.k", "...N.....N..", kShuf, kTambT } },            { { "K.kK.kK.kK.k", "..nN.n..nN.n", kShufR, kTambT } } },
    { true,  { { "K.......k..k", "......N.....", kTrip, kShkT } },             { { "K....k..k..k", ".n..n.N.n..n", kTrip, kShkT } } },
    // Swing 1-5
    { true,  { { "k..k..k..k..", ".....n.....n", kSwing, "...H.....H.." } },   { { "k..k..k..k.k", "..n..n..n..n", kSwing, "...H.....H.." } } },
    { true,  { { "K.....k.....", "...n.....n..", kSwing, "...H.....H.." } },   { { "K....kk.....", "...n....nn..", kSwingH, "...H.....H.." } } },
    { true,  { { "k.....k....k", "........n..n", kSwingH, "...I.....I.." } },  { { "k....k.....k", "..n.....n..n", kSwing, "...I.....I.." } } },
    { true,  { { "K..k..K..k..", "...N.....N..", kSwing, kTambT } },           { { "K..k..K.kk..", "...N.....N.n", kSwing, kTambT } } },
    { true,  { { "k.......k...", "...n.....n.n", "R.rR.rR.rR.r", "...H.....H.." } }, { { "k....k..k...", ".n.n..n..n.n", kSwing, "...H.....H.." } } },
    // SideStick 1-5
    { false, { { "K.......K.......", "....I.......I...", kHat8, kShk16 } },   { { "K.....k.K.......", "....I.......I...", kRide8, kShk16 } } },
    { false, { { "K..k....K..k....", "....I.......I...", kHat8, kShk8 } },    { { "K..k....K..k..k.", "....I.......I..i", kRide8, kShk8 } } },
    { false, { { "K.....k.K.......", "....I..i....I...", kHat16, kTamb } },   { { "K.....k.K.k.....", "....I..i..i.I...", kHat16, kTamb } } },
    { false, { { "K.......K.......", "............I...", kHat4, kShk8 } },    { { "K.......K.....k.", "....I.......I...", kHat8, kShk8 } } },
    { false, { { "........K.......", "........I.......", kHatOpen, "..i...i...i...i." } }, { { "K.......K.......", "........I..i....", kHatOpen, "..i...i...i...i." } } },
    // PercusBeat 1-4
    { false, { { "K.......K.......", "....L.......L.l.", kShk16, "I.......I......." } }, { { "K.....k.K.......", "....L..g....L.lg", kShk16, "I.......I......." } } },
    { false, { { "K...K...K...K...", "..g...g...g...gg", kShk8, kTamb } },    { { "K...K...K...K...", "..g..lg...g..lgg", kShk16, kTamb } } },
    { false, { { "K..k....K.......", "....G..l..l.G...", kShk16, kHat8 } },   { { "K..k....K..k....", "..g.G..l..l.G.ll", kShk16, kHat8 } } },
    { false, { { "K.....k.....k...", "....S.......S...", "G.ggL.g.G.ggL.g.", kShk8 } }, { { "K.....k.k...k...", "....S.......S..s", "GgggL.g.GgggL.gg", kShk8 } } },
    // LatinBeat 1-4
    { false, { { "K..kK..kK..kK..k", "I..I..I...I.I...", kShk16, "....G.......G.gg" } }, { { "K..kK..kK..kK..k", "I..I...I..I.I...", kRide8, "....G..l....G.gg" } } },
    { false, { { "K......kK......k", "..I..I..I..I..I.", kHat8, "L..g..l.L..g..l." } },  { { "K......kK......k", "..I..I..I..I..I.", kRide8, "L.gg..l.L.gg..l." } } },
    { false, { { "K..k..K.K..k..K.", "...N..N....N..N.", kHat8, kShk16 } },   { { "K..k..K.K..k..K.", "...N..N....N..Nn", kHatOpen, kShk16 } } },
    { false, { { "K..k..k.K..k..k.", "......I.......I.", "H.hhH.hhH.hhH.hh", kOff } }, { { "K..k..k.K..k..k.", "...i..I....i..I.", "H.hhH.hhH.hhH.Oh", kOff } } },
    // Conga 1-3
    { false, { { "......LL......LL", "G.g.G...G.g.G...", kShk16, "I..I..I...I.I..." } }, { { "......LL..L...LL", "G.ggG...G.ggG...", kShk16, "I..I..I...I.I..." } } },
    { false, { { "L.......L.....ll", "..gG..g...gG....", kShk8, kTamb } },    { { "L....l..L.....ll", "..gG..gg..gG.g..", kShk16, kTamb } } },
    { true,  { { "L..l..L..l..", "..gG.g..gG.g", kShkT, kTambT } },            { { "L..l.lL..l.l", ".ggG.g.ggG.g", kShkT, kTambT } } },
    // Bossa 1-2
    { false, { { "K..kK..kK..kK..k", "I..I..I...I..I..", kHat8, kShk16 } },   { { "K..kK..kK..kK..k", "I..I..I...I..I..", kRide8, kShk16 } } },
    { false, { { "K..kK..kK..kK..k", "..I..I..I..I..I.", kShk16, kHat8 } },   { { "K..kK..kK..kK..k", "I..I...I..I..I..", kShk16, kRide8 } } },
    // Samba 1-2
    { false, { { "k..kK..kk..kK..k", "I.I.II.I.I.I.II.", "SssSSssSSssSSssS", "l...L...l...L..." } }, { { "k..kK..kk..kK..k", "I.I.II.I.I.I.II.", "HhhHHhhHHhhHHhhH", "l...L..gl...L.gg" } } },
    { false, { { "l...L...l...L...", "G.gg.gG.G.gg.gG.", kShk16, "I.I.II.I.I.I.II." } }, { { "l..lL...l..lL..l", "G.gg.gG.GggG.gG.", kShk16, "I.I.II.I.I.I.II." } } },
    // DanceBeat 1-4
    { false, { { "K...K...K...K...", "....N.......N...", kOff, kShk16 } },    { { "K...K...K...K.k.", "....N.......N...", "h.O.h.O.h.O.h.O.", kShk16 } } },
    { false, { { "K...K...K...K...", kNone, "hhOhhhOhhhOhhhOh", kTamb } },     { { "K...K...K...K..k", "....N..n....N...", "hhOhhhOhhhOhhhOh", kTamb } } },
    { false, { { "K.....K...K.....", "....N.......N...", kHat16, kShk8 } },   { { "K..k..K...K..k..", "....N.......N..n", "HhHhHhHhHhhhHhhh", kShk8 } } },
    { false, { { "K..k..K.k..k..K.", "....N.......N...", kHat8, kOff } },     { { "K..k..K.k..k..K.", "....N..n....N..n", kHat16, kOff } } },
    // Metronome 1-4: every beat with an accent on the first; without it; eighths; sixteenths
    { false, { { "C...c...c...c...", kNone, kNone, kNone } },   { { "C...c...c...c...", kNone, kShk8, kNone } } },
    { false, { { "c...c...c...c...", kNone, kNone, kNone } },   { { "c...c...c...c...", kNone, kShk8, kNone } } },
    { false, { { "C...c...c...c...", "..i...i...i...i.", kNone, kNone } },   { { "C...c...c...c...", "..i...i...i...i.", kShk16, kNone } } },
    { false, { { "I...i...i...i...", kNone, kNone, kNone } },   { { "I...i...i...i...", kNone, kHat8, kNone } } },
    // Blank
    { false, { { kNone, kNone, kNone, kNone } }, { { kNone, kNone, kNone, kNone } } },
};
inline constexpr int kNumPatterns = static_cast<int>(std::size(kPatterns));
static_assert(kNumPatterns == 58);

/** Fill for the end of a bar; straight and triplet. */
inline constexpr Bar kFill  = { { "K.......K.......", "....N..nN.nnNNNN", "H.h.H.h.........", "............g.l." } };
inline constexpr Bar kFillT = { { "K.....K.....", "...N..NnnNNN", "H.hH.h......", "............" } };

inline constexpr const char* kPatternChoices =
    "SimpleBeat1|SimpleBeat2|SimpleBeat3|SimpleBeat4"
    "|GrooveBeat1|GrooveBeat2|GrooveBeat3|GrooveBeat4|GrooveBeat5|GrooveBeat6|GrooveBeat7"
    "|Rock1|Rock2|Rock3|Rock4|Funk1|Funk2|Funk3|Funk4"
    "|Shuffle1|Shuffle2|Shuffle3|Shuffle4|Shuffle5|Swing1|Swing2|Swing3|Swing4|Swing5"
    "|SideStick1|SideStick2|SideStick3|SideStick4|SideStick5"
    "|PercusBeat1|PercusBeat2|PercusBeat3|PercusBeat4|LatinBeat1|LatinBeat2|LatinBeat3|LatinBeat4"
    "|Conga1|Conga2|Conga3|Bossa1|Bossa2|Samba1|Samba2"
    "|DanceBeat1|DanceBeat2|DanceBeat3|DanceBeat4|Metronome1|Metronome2|Metronome3|Metronome4|Blank";

inline constexpr const char* kKitChoices  = "Studio|Rock|Jazz|Brush|Cajon|R&B|808+909";
enum Kit { Studio, RockKit, Jazz, Brush, Cajon, RnB, Electro, NumKits };

inline constexpr const char* kBeatChoices = "2/4|3/4|4/4|5/4|6/4|7/4|5/8|6/8|7/8|8/8|9/8|10/8|11/8|12/8|13/8|14/8|15/8";
struct Beat { int count, unit; };
constexpr Beat beatAt(int index) noexcept { return index < 6 ? Beat { index + 2, 4 } : Beat { index - 1, 8 }; }

/** Steps in a bar; an eighth in a triplet pattern is one of its three steps (12/8 = four beats). */
constexpr int stepsIn(Beat b, bool triplet) noexcept { return b.count * (triplet ? (b.unit == 8 ? 1 : 3) : (b.unit == 8 ? 2 : 4)); }

inline constexpr const char* kFadeChoices = "1/4|1/2|1|2|4|8|16|32|64";
inline constexpr std::array<double, 9> kFadeBars {{ 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0, 32.0, 64.0 }};

inline constexpr const char* kMeasureChoices =
    "Free|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30|31|32"
    "|33|34|35|36|37|38|39|40|41|42|43|44|45|46|47|48|49|50|51|52|53|54|55|56|57|58|59|60|61|62|63|64";

/** One struck sound: a sine that drops in pitch, a second partial and filtered noise. */
struct Sound
{
    float freq, sweep, sweepTime; // Hz, extra Hz at the hit, seconds
    float tone, toneTime;
    float partial;                // frequency ratio of the second sine, 0 = none
    float noise, noiseTime;
    float noiseHp, noiseLp;       // Hz
    float pan;                    // -1..1
};

constexpr Sound soundFor(int kit, int voice) noexcept
{
    constexpr Sound kBase[NumVoices] = {
        /* Kick   */ { 54.0f, 130.0f, 0.022f, 0.95f, 0.115f, 0.0f, 0.10f, 0.006f, 1200.0f, 6000.0f, 0.0f },
        /* Snare  */ { 188.0f, 60.0f, 0.012f, 0.34f, 0.060f, 1.62f, 0.62f, 0.085f, 1100.0f, 9500.0f, 0.05f },
        /* Hat    */ { 0.0f, 0.0f, 0.01f, 0.0f, 0.01f, 0.0f, 0.44f, 0.022f, 7200.0f, 16000.0f, -0.25f },
        /* Open   */ { 0.0f, 0.0f, 0.01f, 0.0f, 0.01f, 0.0f, 0.42f, 0.150f, 6800.0f, 16000.0f, -0.25f },
        /* Ride   */ { 3150.0f, 0.0f, 0.01f, 0.05f, 0.180f, 1.51f, 0.24f, 0.120f, 6000.0f, 15000.0f, 0.30f },
        /* Rim    */ { 1720.0f, 0.0f, 0.01f, 0.30f, 0.014f, 0.29f, 0.10f, 0.006f, 2500.0f, 9000.0f, 0.10f },
        /* Low    */ { 175.0f, 35.0f, 0.015f, 0.55f, 0.150f, 1.50f, 0.10f, 0.008f, 900.0f, 5000.0f, 0.22f },
        /* High   */ { 285.0f, 50.0f, 0.010f, 0.42f, 0.085f, 1.55f, 0.16f, 0.010f, 1400.0f, 7000.0f, 0.32f },
        /* Shaker */ { 0.0f, 0.0f, 0.01f, 0.0f, 0.01f, 0.0f, 0.26f, 0.032f, 5200.0f, 12000.0f, 0.40f },
        /* Click  */ { 1000.0f, 0.0f, 0.01f, 0.55f, 0.022f, 2.0f, 0.02f, 0.004f, 3000.0f, 9000.0f, 0.0f } };
    Sound s = kBase[voice];
    switch (kit)
    {
        case RockKit:
            if (voice == Kick)  { s.freq = 58.0f; s.sweep = 170.0f; s.noise = 0.22f; s.tone = 1.02f; }
            if (voice == Snare) { s.freq = 205.0f; s.tone = 0.42f; s.noise = 0.74f; s.noiseTime = 0.120f; }
            if (voice == Hat || voice == Open) { s.noise *= 1.15f; s.noiseTime *= 1.25f; }
            break;
        case Jazz:
            if (voice == Kick)  { s.freq = 70.0f; s.sweep = 60.0f; s.tone = 0.70f; s.toneTime = 0.170f; s.noise = 0.03f; }
            if (voice == Snare) { s.freq = 225.0f; s.noise = 0.42f; s.noiseTime = 0.070f; s.tone = 0.28f; }
            if (voice == Ride)  { s.noiseTime = 0.260f; s.toneTime = 0.320f; s.tone = 0.08f; }
            if (voice == Hat)   { s.noise = 0.32f; s.noiseTime = 0.030f; }
            break;
        case Brush:
            if (voice == Kick)  { s.freq = 66.0f; s.sweep = 50.0f; s.tone = 0.62f; s.toneTime = 0.140f; s.noise = 0.02f; }
            if (voice == Snare) { s.tone = 0.06f; s.noise = 0.50f; s.noiseTime = 0.130f; s.noiseHp = 1800.0f; s.noiseLp = 6500.0f; }
            if (voice == Hat || voice == Ride) { s.noise = 0.20f; s.noiseTime = 0.055f; s.noiseHp = 3800.0f; s.noiseLp = 9000.0f; s.tone *= 0.5f; }
            break;
        case Cajon:
            if (voice == Kick)  { s.freq = 82.0f; s.sweep = 45.0f; s.tone = 0.88f; s.toneTime = 0.095f; s.partial = 1.9f; s.noise = 0.08f; s.noiseLp = 2500.0f; s.noiseHp = 300.0f; }
            if (voice == Snare) { s.freq = 310.0f; s.sweep = 40.0f; s.tone = 0.26f; s.toneTime = 0.028f; s.noise = 0.66f; s.noiseTime = 0.036f; s.noiseHp = 1500.0f; }
            if (voice == Hat)   { s = kBase[Shaker]; }
            if (voice == Open || voice == Ride) { s = kBase[Shaker]; s.noiseTime = 0.070f; }
            break;
        case RnB:
            if (voice == Kick)  { s.freq = 47.0f; s.sweep = 95.0f; s.toneTime = 0.190f; }
            if (voice == Snare) { s.freq = 240.0f; s.tone = 0.22f; s.toneTime = 0.030f; s.noise = 0.70f; s.noiseTime = 0.060f; }
            if (voice == Hat)   { s.noiseTime = 0.014f; s.noise = 0.36f; }
            break;
        case Electro:
            if (voice == Kick)  { s.freq = 46.0f; s.sweep = 190.0f; s.sweepTime = 0.030f; s.toneTime = 0.270f; s.tone = 1.0f; s.noise = 0.12f; s.noiseTime = 0.003f; }
            if (voice == Snare) { s.freq = 200.0f; s.sweep = 90.0f; s.tone = 0.30f; s.noise = 0.78f; s.noiseTime = 0.110f; s.noiseHp = 1500.0f; s.noiseLp = 11000.0f; }
            if (voice == Hat)   { s.noiseTime = 0.018f; s.noiseHp = 8500.0f; }
            if (voice == Open)  { s.noiseTime = 0.190f; s.noiseHp = 8000.0f; }
            if (voice == Low || voice == High) { s.sweep *= 0.4f; s.partial = 0.0f; s.noise = 0.0f; s.toneTime *= 1.4f; }
            break;
        default:
            break;
    }
    return s;
}

} // namespace BossBD2Sim::DSP::rhythm
