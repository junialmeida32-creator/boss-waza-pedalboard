#include "BossRC5.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <numbers>

namespace BossBD2Sim::DSP
{

namespace
{
enum Param { pLevel, pRhythmLevel, pTempo, pPattern, pRhythm, pSwitch, pStop, pUndo, pClear };

/** One bar per pattern. X = accent, x = soft; order: kick, snare, closed hat, open hat, rim, low drum. */
struct Pattern
{
    int beats;
    int steps;
    std::array<const char*, 6> rows;
};

constexpr std::array<Pattern, 13> kPatterns {{
    /* Metronome     */ { 4, 4,  { "....", "....", "....", "....", "Xxxx", "...." } },
    /* Rock 1        */ { 4, 16, { "X.......X.......", "....X.......X...", "X.x.X.x.X.x.X.x.", "................", "................", "................" } },
    /* Rock 2        */ { 4, 16, { "X.....x.X.X.....", "....X.......X...", "X.x.X.x.X.x.X...", "..............X.", "................", "................" } },
    /* Pop           */ { 4, 16, { "X...X...X...X...", "....X.......X...", "x.......x.......", "..x...x...x...x.", "................", "................" } },
    /* Funk          */ { 4, 16, { "X..x......X..x..", "....X..x.x..X..x", "XxxxXxxxXxxxXxx.", "...............x", "................", "................" } },
    /* Blues Shuffle */ { 4, 12, { "X.....X.x...", "...X.....X..", "X.xX.xX.xX.x", "............", "............", "............" } },
    /* Ballad 6/8    */ { 2, 12, { "X.........x.", "......X.....", "X.x.x.X.x.x.", "............", "............", "............" } },
    /* Bossa Nova    */ { 4, 16, { "X..xX..xX..xX..x", "................", "x.x.x.x.x.x.x.x.", "................", "X..X..X...X..X..", "................" } },
    /* Samba         */ { 4, 16, { "x..xx..xx..xx..x", "................", "XxxXXxxXXxxXXxxX", "................", "X.X.XX.X.X.X.XX.", "x...X...x...X..." } },
    /* Baiao         */ { 4, 16, { "................", "......x.......x.", "XxXxXxXxXxXxXxXx", "..x...x...x...x.", "................", "X..X....X..X...." } },
    /* Reggae        */ { 4, 16, { "........X.......", "................", "X.x.X.x.X.x.X.x.", "..............x.", "........X.......", "................" } },
    /* Metal         */ { 4, 16, { "XxXxXxXxXxXxXxXx", "....X.......X...", "................", "X...X...X...X...", "................", "................" } },
    /* Waltz 3/4     */ { 3, 12, { "X...........", "....x...x...", "X.x.x.x.x.x.", "............", "............", "............" } }
}};
} // namespace

void BossRC5::prepareEngine()
{
    ramp = 1.0f / static_cast<float>(0.005 * sr);
    seam = std::max(16, juce::roundToInt(0.005 * sr));

    if (memory != nullptr && std::abs(memoryRate - sr) < 0.5)
        return; // same rate: the recorded phrase stays

    memoryRate = sr;
    // Above 96 kHz the time gets shorter rather than the memory larger. The pages are left untouched
    // here, so the system only hands over real memory as the phrase is recorded.
    const int chunks = static_cast<int>(kMaxSeconds * std::min(sr, 96000.0)) / kChunk;
    memory.reset(new (std::nothrow) float[static_cast<std::size_t>(chunks) * kChunk * 2 * kCopies]);
    maxLen = memory != nullptr ? chunks * kChunk : 0;
    cur.assign(static_cast<std::size_t>(chunks), 0);
    alt.assign(static_cast<std::size_t>(chunks), kNone);
    base.assign(static_cast<std::size_t>(chunks), kNone);
    clearAll();
    len = 0;
}

void BossRC5::resetEngine()
{
    if (state == State::Recording || state == State::Closing)
    {
        len   = pos;
        state = len > seam * 4 ? State::Stopped : State::Empty;
    }
    else if (state != State::Empty)
    {
        state = State::Stopped;
    }
    confirmDub();
    if (flipPending)
        applyFlip();
    playGain = dubGain = 0.0f;
    duck       = 1.0f;
    tailLeft   = 0;
    pos        = 0;
    barPos     = 0.0;
    lastStep   = -1;
    drumsOn    = false;
    switchDown = stopDown = false;
    switchHeldDone = stopHeldDone = true;
    for (auto& v : voices)
        v = {};
    publish();
}

void BossRC5::setMounted(bool isMounted) noexcept
{
    if (!isMounted)
        whileOff();
}

void BossRC5::whileOff() noexcept
{
    if (state != State::Empty && state != State::Stopped)
        resetEngine();
    // Presses made while the pedal is off are not replayed later.
    for (std::size_t b = 0; b < seenDowns.size(); ++b)
        seenDowns[b] = uiDowns[b].load();
    shownBeat.store(-1);
}

// ------------------------------------------------------------------------------- transport

double BossRC5::samplesPerBar() const noexcept
{
    const auto& pat = kPatterns[static_cast<std::size_t>(std::clamp(choice(pPattern), 0, 12))];
    return pat.beats * 60.0 / std::clamp(static_cast<double>(target[pTempo]), 40.0, 300.0) * sr;
}

void BossRC5::startRecording() noexcept
{
    if (maxLen <= 0)
        return;
    std::fill(alt.begin(), alt.end(), kNone);
    std::fill(base.begin(), base.end(), kNone);
    dubUnconfirmed = dubSession = undone = hasAlt = flipPending = false;
    len = pos = closeTarget = tailLeft = 0;
    playGain = dubGain = 0.0f;
    duck      = 1.0f;
    barLocked = false;
    state     = State::Recording;
    barPos    = 0.0; // the drums restart on the first beat together with the phrase
    lastStep  = -1;
}

void BossRC5::closeAt(int length, int playFrom) noexcept
{
    len      = length;
    pos      = len > 0 ? playFrom % len : 0;
    state    = State::Playing;
    playGain = 1.0f;
}

void BossRC5::finishRecording() noexcept
{
    if (choice(pRhythm) == 1)
    {
        const double bar = samplesPerBar();
        const int bars   = std::max(1, juce::roundToInt(pos / bar));
        const int goal   = juce::roundToInt(bars * bar);
        if (goal <= maxLen)
        {
            barLocked = true;
            if (goal > pos)
            {
                closeTarget = goal; // pressed a little early: keep recording to the bar line
                state       = State::Closing;
                return;
            }
            // Pressed a little late: the extra part becomes the blend over the loop point.
            const int extra = pos - goal;
            for (int i = 0; i < std::min(extra, seam); ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(seam);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const int from = goal + i;
                    float& head = *at(cur[static_cast<std::size_t>(i >> kChunkBits)], ch, i);
                    head = head * t + (1.0f - t) * *at(cur[static_cast<std::size_t>(from >> kChunkBits)], ch, from);
                }
            }
            closeAt(goal, extra);
            return;
        }
    }
    if (pos < seam * 4) // an accidental tap is not a phrase
    {
        clearAll();
        return;
    }
    tailLeft = seam;
    closeAt(pos, 0);
}

void BossRC5::startPlaying() noexcept
{
    pos      = 0;
    playGain = 0.0f;
    state    = State::Playing;
    if (barLocked)
    {
        barPos   = 0.0;
        lastStep = -1;
    }
}

void BossRC5::stopPlaying() noexcept
{
    if (state == State::Recording || state == State::Closing)
    {
        barLocked = false;
        tailLeft  = 0;
        if (pos < seam * 4)
        {
            clearAll();
            return;
        }
        len = pos;
        pos = 0;
    }
    if (state != State::Empty)
        state = State::Stopped; // render() fades out from here
}

void BossRC5::startDub() noexcept
{
    if (!dubSession || dubGain <= 0.0f)
    {
        confirmDub();
        std::fill(base.begin(), base.end(), kNone);
        dubUnconfirmed = true;
        dubSession     = true;
    }
    state = State::Overdubbing;
}

/** The dub is really wanted: the layer before it becomes the one that undo brings back. */
void BossRC5::confirmDub() noexcept
{
    if (!dubUnconfirmed)
        return;
    dubUnconfirmed = false;
    undone = hasAlt = false;
    for (std::size_t c = 0; c < cur.size(); ++c)
    {
        alt[c]  = base[c];
        hasAlt |= alt[c] != kNone;
    }
}

/** The press turned out to be a stop or an undo: drop what was dubbed since it went down. */
void BossRC5::revertDub() noexcept
{
    if (!dubUnconfirmed)
        return;
    dubUnconfirmed = dubSession = false;
    dubGain = 0.0f;
    for (std::size_t c = 0; c < cur.size(); ++c)
        if (base[c] != kNone)
            cur[c] = base[c];
}

void BossRC5::touchChunk(std::size_t c) noexcept
{
    const bool already = dubUnconfirmed ? base[c] != kNone : alt[c] != kNone;
    if (already)
        return;
    const auto from   = cur[c];
    std::uint8_t to   = 0;
    while (to == from || to == alt[c])
        ++to;
    const int start = static_cast<int>(c) << kChunkBits;
    for (int ch = 0; ch < 2; ++ch)
        std::copy_n(at(from, ch, start), kChunk, at(to, ch, start));
    cur[c] = to;
    if (dubUnconfirmed)
        base[c] = from;
    else
    {
        alt[c] = from;
        hasAlt = true;
    }
}

void BossRC5::applyFlip() noexcept
{
    flipPending = false;
    undone      = !undone;
    for (std::size_t c = 0; c < cur.size(); ++c)
        if (alt[c] != kNone)
            std::swap(cur[c], alt[c]);
}

void BossRC5::undoRedo() noexcept
{
    if (state == State::Overdubbing)
        state = State::Playing;
    dubGain    = 0.0f;
    dubSession = false;
    if (!hasAlt)
        return;
    if (state == State::Playing)
        flipPending = !flipPending; // done at the bottom of a short dip, without a click
    else if (state == State::Stopped)
        applyFlip();
}

void BossRC5::clearAll() noexcept
{
    state = State::Empty;
    dubUnconfirmed = dubSession = undone = hasAlt = flipPending = barLocked = false;
    dubGain  = 0.0f;
    tailLeft = 0;
    std::fill(alt.begin(), alt.end(), kNone);
    std::fill(base.begin(), base.end(), kNone);
}

void BossRC5::pressSwitch() noexcept
{
    const bool quick = !lastWasRecordStart
                       && static_cast<double>(clock - switchTime) < kDoubleTapSec * sr;
    stateBeforePress   = state;
    switchTime         = clock;
    lastWasRecordStart = false;

    if (quick && state != State::Empty && state != State::Stopped)
    {
        revertDub();
        stopPlaying();
        switchTime = clock - static_cast<std::int64_t>(sr * 10.0); // a third tap starts afresh
        stateBeforePress = State::Playing;
        switchHeldDone   = true;
        return;
    }
    switch (state)
    {
        case State::Empty:       startRecording(); lastWasRecordStart = true; break;
        case State::Recording:   finishRecording(); break;
        case State::Closing:     break;
        case State::Playing:     startDub(); break;
        case State::Overdubbing: state = State::Playing; break;
        case State::Stopped:     startPlaying(); break;
    }
}

void BossRC5::holdSwitch() noexcept
{
    if (stateBeforePress == State::Stopped)
        clearAll();
    else if (stateBeforePress == State::Playing)
    {
        revertDub();
        state = State::Playing;
        undoRedo();
    }
    else if (stateBeforePress == State::Overdubbing)
    {
        confirmDub();
        undoRedo();
    }
}

void BossRC5::update()
{
    std::array<bool, NumButtons> down {};
    std::array<int, NumButtons> presses {};
    for (std::size_t b = 0; b < down.size(); ++b)
    {
        const bool host = target[static_cast<std::size_t>(pSwitch) + b] >= 0.5f;
        const int count = uiDowns[b].load();
        presses[b]      = std::min(2, count - seenDowns[b]) + (host && !hostDown[b] ? 1 : 0);
        seenDowns[b]    = count;
        hostDown[b]     = host;
        down[b]         = host || uiHeld[b].load();
    }

    for (int i = 0; i < presses[Switch]; ++i)
    {
        switchHeldDone = false;
        pressSwitch();
    }
    switchDown = down[Switch];
    if (!switchDown)
        switchHeldDone = true;
    const double since = static_cast<double>(clock - switchTime);
    if (!switchHeldDone && since >= kHoldSeconds * sr)
    {
        switchHeldDone = true;
        holdSwitch();
    }
    if (dubUnconfirmed && !switchDown && since >= kDoubleTapSec * sr)
        confirmDub();

    if (presses[Stop] > 0)
    {
        stopTime     = clock;
        stopHeldDone = false;
        confirmDub();
        stopPlaying();
    }
    stopDown = down[Stop];
    if (!stopDown)
        stopHeldDone = true;
    if (!stopHeldDone && static_cast<double>(clock - stopTime) >= kHoldSeconds * sr)
    {
        stopHeldDone = true;
        clearAll();
    }
    if (presses[Undo] > 0)
    {
        confirmDub();
        undoRedo();
    }
    if (presses[Clear] > 0)
        clearAll();

    // Drums: a new tempo or pattern no longer matches the bars that the phrase was cut to.
    const bool wantDrums = choice(pRhythm) == 1;
    if (wantDrums && !drumsOn && state != State::Playing && state != State::Overdubbing)
    {
        barPos   = 0.0;
        lastStep = -1;
    }
    drumsOn = wantDrums;
    if (std::abs(target[pTempo] - lastTempo) > 1.0e-3f || choice(pPattern) != lastPattern)
    {
        if (lastPattern >= 0)
            barLocked = false;
        lastTempo   = target[pTempo];
        lastPattern = choice(pPattern);
        lastStep    = -1;
    }
}

// ------------------------------------------------------------------------------- audio

void BossRC5::render(float* const* d, int numCh, int n)
{
    const float level  = levelGain(p(pLevel)) * 0.4605f; // knob at 0.8 (the default) plays back at unity
    const float rhythm = 0.55f * p(pRhythmLevel) * p(pRhythmLevel) * 2.0f;
    const auto& pat    = kPatterns[static_cast<std::size_t>(std::clamp(choice(pPattern), 0, 12))];
    const double bar   = samplesPerBar();
    const double step  = bar / pat.steps;

    for (int i = 0; i < n; ++i)
    {
        float in[2] = { d[0][i], numCh > 1 ? d[1][i] : d[0][i] };
        for (auto& x : in)
            if (!std::isfinite(x))
                x = 0.0f;
        float loop[2] = { 0.0f, 0.0f };

        if (state == State::Recording || state == State::Closing)
        {
            const auto copy = cur[static_cast<std::size_t>(pos >> kChunkBits)];
            *at(copy, 0, pos) = in[0];
            *at(copy, 1, pos) = in[1];
            ++pos;
            if (state == State::Closing && pos >= closeTarget)
            {
                tailLeft = seam;
                closeAt(closeTarget, 0);
            }
            else if (pos >= maxLen)
            {
                tailLeft = 0;
                closeAt(maxLen, 0);
            }
        }
        else
        {
            const bool running = state == State::Playing || state == State::Overdubbing;
            playGain = std::clamp(playGain + (running ? ramp : -ramp), 0.0f, 1.0f);
            dubGain  = std::clamp(dubGain + (state == State::Overdubbing ? ramp : -ramp), 0.0f, 1.0f);
            duck     = std::clamp(duck + (flipPending ? -ramp : ramp), 0.0f, 1.0f);
            if (flipPending && duck <= 0.0f)
                applyFlip();
            if (dubGain <= 0.0f && state != State::Overdubbing)
                dubSession = false;

            if (len > 0 && (running || playGain > 0.0f))
            {
                const auto c = static_cast<std::size_t>(pos >> kChunkBits);
                if (dubGain > 0.0f)
                    touchChunk(c);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float& cell = *at(cur[c], ch, pos);
                    loop[ch]    = cell * playGain * duck;
                    if (tailLeft > 0) // what was still ringing at the end fades out over the start
                    {
                        const float t = static_cast<float>(tailLeft) / static_cast<float>(seam);
                        cell     = cell * (1.0f - t) + in[ch] * t;
                        loop[ch] *= 1.0f - t;
                    }
                    else if (dubGain > 0.0f)
                        cell += in[ch] * dubGain;
                }
                if (tailLeft > 0)
                    --tailLeft;
                if (++pos >= len)
                {
                    pos = 0;
                    if (barLocked)
                    {
                        barPos   = 0.0;
                        lastStep = -1;
                    }
                }
            }
        }

        float drums = 0.0f;
        if (drumsOn)
        {
            const int s = std::min(pat.steps - 1, static_cast<int>(barPos / step));
            if (s != lastStep)
            {
                lastStep = s;
                for (int v = 0; v < NumVoices; ++v)
                {
                    const char hit = pat.rows[static_cast<std::size_t>(v)][s];
                    if (hit != '.')
                        trigger(v, hit == 'X' ? 1.0f : 0.55f);
                }
            }
            barPos += 1.0;
            if (barPos >= bar)
                barPos = std::fmod(barPos, bar);
        }
        drums = drumSample() * rhythm;

        for (int ch = 0; ch < numCh; ++ch)
            d[ch][i] = in[ch] + (numCh > 1 ? loop[ch] : 0.5f * (loop[0] + loop[1])) * level + drums;
    }
    clock += n;
    publish();
    shownBeat.store(drumsOn ? static_cast<int>(barPos * pat.beats / bar) : -1);
}

void BossRC5::publish() noexcept
{
    shownState.store(static_cast<int>(state));
    const bool recording = state == State::Recording || state == State::Closing;
    const int total      = state == State::Empty ? 0 : recording ? pos : len;
    shownSeconds.store(static_cast<float>(total / sr));
    shownPos.store(recording || total <= 0 ? 0.0f : static_cast<float>(pos) / static_cast<float>(total));
    shownCanUndo.store(hasAlt && state != State::Empty);
    shownUndone.store(undone);
}

void BossRC5::trigger(int v, float velocity) noexcept
{
    auto& x = voices[static_cast<std::size_t>(v)];
    //                                          Kick    Snare   Hat     Open    Rim      Low
    static constexpr float kFreq[NumVoices]  { 52.0f,  185.0f, 0.0f,   0.0f,   1150.0f, 70.0f };
    static constexpr float kSweep[NumVoices] { 150.0f, 70.0f,  0.0f,   0.0f,   0.0f,    35.0f };
    static constexpr float kTime[NumVoices]  { 0.11f,  0.065f, 0.018f, 0.11f,  0.016f,  0.20f };
    static constexpr float kTone[NumVoices]  { 0.95f,  0.35f,  0.0f,   0.0f,   0.40f,   0.75f };
    static constexpr float kNoise[NumVoices] { 0.02f,  0.45f,  0.20f,  0.20f,  0.05f,   0.0f };
    x.env   = velocity;
    x.phase = 0.0f;
    x.freq  = kFreq[v];
    x.sweep = kSweep[v];
    x.tone  = kTone[v];
    x.noise = kNoise[v];
    x.decay = std::exp(-1.0f / (kTime[v] * static_cast<float>(sr)));
    if (v == Rim && choice(pPattern) == 0 && velocity < 1.0f)
        x.freq = 860.0f; // metronome: the first beat rings higher
    if (v == Hat)
        voices[Open].env *= 0.1f; // closing the hat chokes the open one
}

float BossRC5::drumSample() noexcept
{
    float out = 0.0f;
    for (auto& x : voices)
    {
        if (x.env < 1.0e-4f)
            continue;
        seed = seed * 1664525u + 1013904223u;
        const float white = static_cast<float>(static_cast<std::int32_t>(seed)) * 4.6566e-10f;
        const float bright = white - x.hp; // first difference: a hiss without lows
        x.hp = white;
        const float env2 = x.env * x.env;
        x.phase += (x.freq + x.sweep * env2 * x.env) / static_cast<float>(sr);
        if (x.phase >= 1.0f)
            x.phase -= 1.0f;
        out += x.env * (x.tone * std::sin(2.0f * std::numbers::pi_v<float> * x.phase) + x.noise * bright);
        x.env *= x.decay;
    }
    return out * 0.6f;
}

} // namespace BossBD2Sim::DSP
