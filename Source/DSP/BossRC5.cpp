#include "BossRC5.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <numbers>
#include <utility>

namespace BossBD2Sim::DSP
{

namespace
{
enum Param
{
    pLevel, pRhythmLevel, pTempo, pPattern, pRhythm, pSwitch, pStop, pUndo, pClear,
    pReverse, pOneShot, pRecAction, pDubMode, pAutoRec, pStart, pStopMode, pFade, pMeasure,
    pReverb, pVariation, pVarChange, pKit, pBeat, pRhythmStart, pRhythmStop, pRecCount, pPlayCount,
    pFill, pPart1, pPart2, pPart3, pPart4, pToneLow, pToneHigh
};
constexpr float kAutoRecLevel = 0.008f; // about -42 dBFS: a soft note, not the pickup's hiss
} // namespace

void BossRC5::prepareEngine()
{
    const std::lock_guard<std::mutex> guard(memoryMutex);
    reverb.setSampleRate(sr);
    reverb.reset();
    lastReverb = -1.0f;
    lowCoeff   = 1.0f - std::exp(-2.0f * std::numbers::pi_v<float> * 180.0f / static_cast<float>(sr));
    highCoeff  = 1.0f - std::exp(-2.0f * std::numbers::pi_v<float> * 3500.0f / static_cast<float>(sr));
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
    const int before = version.load(); // not an edit: a saved phrase is read again at the new rate
    clearAll();
    version.store(before);
    len = 0;
}

void BossRC5::resetEngine()
{
    if (state == State::Recording || state == State::Closing)
    {
        len   = pos;
        state = len > seam * 4 ? State::Stopped : State::Empty;
    }
    else if (state == State::Standby || state == State::CountIn)
        state = state == State::CountIn && countNext == State::Playing ? State::Stopped : State::Empty;
    else if (state != State::Empty)
        state = State::Stopped;
    ending = restart = false;
    fade      = 1.0f;
    fadeStep  = 0.0f;
    autoClose = 0;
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
    lastMode   = 0; // a rhythm that is on starts again from the first beat
    reverbTail = 0;
    reverb.reset();
    switchDown = stopDown = false;
    switchHeldDone = stopHeldDone = true;
    for (auto& v : voices)
        v = {};
    publish();
}

void BossRC5::setMounted(bool isMounted) noexcept
{
    mounted.store(isMounted);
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

const rhythm::Pattern& BossRC5::pattern() const noexcept
{
    return rhythm::kPatterns[static_cast<std::size_t>(std::clamp(choice(pPattern), 0, rhythm::kNumPatterns - 1))];
}

double BossRC5::samplesPerBar() const noexcept
{
    const bool triplet = pattern().triplet;
    return rhythm::stepsIn(beat, triplet) * 60.0 / (triplet ? 3.0 : 4.0) / std::clamp(static_cast<double>(target[pTempo]), 40.0, 300.0) * sr;
}

void BossRC5::startDrums() noexcept
{
    drumsOn  = true;
    barPos   = 0.0;
    lastStep = -1;
}

/** The loop begins, recording or playing: a rhythm that waits for it comes in. */
void BossRC5::loopStarted(bool recording) noexcept
{
    const int mode = choice(pRhythm);
    if (mode != 0 && !drumsOn && (!recording || choice(pRhythmStart) != 1))
        startDrums();
    else if (drumsOn && (recording || barLocked))
        startDrums();
}

void BossRC5::loopStopped() noexcept
{
    if (choice(pRhythmStop) == 1)
        drumsOn = false;
}

/** One bar of clicks, or silence up to the next bar line, before the loop begins. */
void BossRC5::countThen(State next, bool audible) noexcept
{
    const double bar = samplesPerBar();
    countNext    = next;
    countAudible = audible;
    countLeft    = audible ? bar : std::max(1.0, bar - barPos);
    countPos     = 0.0;
    countBeat    = -1;
    state        = State::CountIn;
}

void BossRC5::requestRecording() noexcept
{
    if (choice(pRhythmStart) == 2 && choice(pRhythm) != 0) // the rhythm leads, the loop joins on the bar
    {
        if (drumsOn)
            countThen(State::Recording, false);
        else
            startDrums();
    }
    else if (choice(pRecCount) == 1)
        countThen(State::Recording, true);
    else if (choice(pAutoRec) == 1)
        state = State::Standby;
    else
        startRecording();
}

void BossRC5::requestPlaying() noexcept
{
    if (choice(pRhythmStart) == 2 && choice(pRhythm) != 0)
    {
        if (drumsOn)
            countThen(State::Playing, false);
        else
            startDrums();
    }
    else if (choice(pPlayCount) == 1)
        countThen(State::Playing, true);
    else
        startPlaying();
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
    reversed  = ending = restart = false;
    fade      = 1.0f;
    fadeStep  = 0.0f;
    const int bars = choice(pMeasure);
    autoClose      = 0;
    if (bars > 0)
    {
        const double wanted = bars * samplesPerBar();
        autoClose           = wanted < maxLen ? juce::roundToInt(wanted) : maxLen;
    }
    version.fetch_add(1);
    loopStarted(true); // the drums restart on the first beat together with the phrase
}

void BossRC5::closeAt(int length, int playFrom) noexcept
{
    len      = length;
    takeBeat = true;
    pos      = len > 0 ? playFrom % len : 0;
    state    = State::Playing;
    playGain = 1.0f;
    afterRecording();
}

/** The phrase has its length: go on dubbing or only play, and move the rhythm along. */
void BossRC5::afterRecording() noexcept
{
    autoClose = 0;
    reversed  = choice(pReverse) == 1;
    if (choice(pRhythmStop) == 2)
        drumsOn = false;
    else if (choice(pRhythm) != 0 && !drumsOn)
        startDrums();
    if (choice(pRecAction) == 0 && !reversed && choice(pOneShot) == 0)
        startDub();
}

void BossRC5::finishRecording() noexcept
{
    if (drumsOn || choice(pMeasure) > 0)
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
    reversed = choice(pReverse) == 1;
    ending   = restart = false;
    const double bar = samplesPerBar();
    barLocked        = std::abs(std::round(len / bar) * bar - len) < 64.0 && len > bar * 0.5;
    if (choice(pStart) == 1)
    {
        fade     = 0.0f;
        fadeStep = static_cast<float>(1.0 / (rhythm::kFadeBars[static_cast<std::size_t>(std::clamp(choice(pFade), 0, 8))] * bar));
    }
    else
    {
        fade     = 1.0f;
        fadeStep = 0.0f;
    }
    loopStarted(false);
}

void BossRC5::stopPlaying(bool atOnce) noexcept
{
    if (state == State::Standby || state == State::CountIn)
    {
        state = state == State::CountIn && countNext == State::Playing ? State::Stopped : State::Empty;
        loopStopped();
        return;
    }
    if ((state == State::Playing || state == State::Overdubbing) && !atOnce && choice(pStopMode) != 0 && !ending && fadeStep >= 0.0f)
    {
        state = State::Playing;
        if (choice(pStopMode) == 1)
            fadeStep = -static_cast<float>(1.0 / (rhythm::kFadeBars[static_cast<std::size_t>(std::clamp(choice(pFade), 0, 8))] * samplesPerBar()));
        else
            ending = true;
        return;
    }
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
    ending    = false;
    autoClose = 0;
    loopStopped();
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
    version.fetch_add(1);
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
    version.fetch_add(1);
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
    if (state != State::Empty)
        loopStopped();
    state = State::Empty;
    ending = restart = false;
    autoClose = 0;
    version.fetch_add(1);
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
        stopPlaying(ending || fadeStep < 0.0f);
        switchTime = clock - static_cast<std::int64_t>(sr * 10.0); // a third tap starts afresh
        stateBeforePress = State::Playing;
        switchHeldDone   = true;
        return;
    }
    switch (state)
    {
        case State::Empty:       requestRecording(); lastWasRecordStart = true; break;
        case State::Recording:   finishRecording(); break;
        case State::Closing:     break;
        case State::Playing:
            if (ending || fadeStep < 0.0f) // pressed again while it was stopping: carry on
            {
                ending   = false;
                fadeStep = fadeStep < 0.0f ? ramp : fadeStep;
            }
            else if (choice(pOneShot) == 1)
                restart = true;
            else if (!reversed)
                startDub();
            break;
        case State::Overdubbing: state = State::Playing; break;
        case State::Stopped:     requestPlaying(); break;
        case State::Standby:
        case State::CountIn:     stopPlaying(true); break;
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
    if (external)
        whileOff(); // no presses while the phrase is being saved or loaded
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
        stopPlaying(ending || fadeStep < 0.0f);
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

    // The beat belongs to the phrase: it can only change while there is none.
    if (state == State::Empty || std::exchange(takeBeat, false))
        beat = rhythm::beatAt(std::clamp(choice(pBeat), 0, 16));

    if (const int mode = choice(pRhythm); mode != lastMode)
    {
        const bool running = state == State::Playing || state == State::Overdubbing;
        lastMode           = mode;
        if (mode == 1 && !drumsOn)
        {
            startDrums();
            if (running && barLocked) // join the loop where it is
                barPos = std::fmod(static_cast<double>(pos), samplesPerBar());
        }
        else if (mode == 0 || (mode == 2 && (state == State::Empty || state == State::Stopped)))
            drumsOn = false;
    }
    // A new tempo or pattern may no longer match the bars that the phrase was cut to.
    if (std::abs(target[pTempo] - lastTempo) > 1.0e-3f || choice(pPattern) != lastPattern)
    {
        const double bar = samplesPerBar();
        if (len > 0 && state != State::Recording && state != State::Closing)
            barLocked = std::abs(std::round(len / bar) * bar - len) < 64.0 && len > bar * 0.5;
        barPos      = std::fmod(barPos, bar);
        lastTempo   = target[pTempo];
        lastPattern = choice(pPattern);
        lastStep    = -1;
    }
    if (std::abs(p(pReverb) - lastReverb) > 0.5f)
    {
        lastReverb = p(pReverb);
        juce::Reverb::Parameters r;
        r.roomSize = 0.55f;
        r.damping  = 0.45f;
        r.width    = 1.0f;
        r.dryLevel = 0.0f;
        r.wetLevel = 0.0055f * lastReverb;
        reverb.setParameters(r);
    }
}

// ------------------------------------------------------------------------------- audio

void BossRC5::render(float* const* d, int numCh, int n)
{
    const float level  = 2.0f * p(pLevel); // knob at the centre, 100 on the screen: as it was recorded
    const float rhythm = 0.62f * p(pRhythmLevel);
    const bool triplet = pattern().triplet;
    const double bar   = samplesPerBar();
    const double step  = bar / rhythm::stepsIn(beat, triplet);
    const float low    = std::pow(10.0f, 0.05f * p(pToneLow)) - 1.0f, high = std::pow(10.0f, 0.05f * p(pToneHigh)) - 1.0f;
    const bool replace = choice(pDubMode) == 1, wantReverse = choice(pReverse) == 1;
    std::array<float, kStep> drumL {}, drumR {};

    for (int i = 0; i < n; ++i)
    {
        float in[2] = { d[0][i], numCh > 1 ? d[1][i] : d[0][i] };
        for (auto& x : in)
            if (!std::isfinite(x))
                x = 0.0f;
        float loop[2] = { 0.0f, 0.0f };

        if (state == State::Standby && std::max(std::abs(in[0]), std::abs(in[1])) > kAutoRecLevel)
            startRecording();
        if (state == State::CountIn)
        {
            if (const int now = static_cast<int>(countPos * beat.count / bar); countAudible && now != countBeat && now < beat.count)
            {
                countBeat = now;
                trigger(rhythm::Click, now == 0 ? 1.0f : 0.6f);
            }
            countPos += 1.0;
            countLeft -= 1.0;
            if (countLeft <= 0.0)
            {
                if (countNext == State::Playing)
                    startPlaying();
                else if (choice(pAutoRec) == 1)
                    state = State::Standby;
                else
                    startRecording();
            }
        }

        if (external)
        {
            // the phrase is being saved or loaded
        }
        else if (state == State::Recording || state == State::Closing)
        {
            const auto copy = cur[static_cast<std::size_t>(pos >> kChunkBits)];
            *at(copy, 0, pos) = in[0];
            *at(copy, 1, pos) = in[1];
            ++pos;
            const int goal = state == State::Closing ? closeTarget : autoClose;
            if (goal > 0 && pos >= goal)
            {
                tailLeft  = goal < maxLen ? seam : 0;
                barLocked = true;
                closeAt(goal, 0);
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
            const bool dip     = flipPending || restart || (running && reversed != wantReverse);
            playGain = std::clamp(playGain + (running ? ramp : -ramp), 0.0f, 1.0f);
            dubGain  = std::clamp(dubGain + (state == State::Overdubbing && tailLeft == 0 ? ramp : -ramp), 0.0f, 1.0f);
            duck     = std::clamp(duck + (dip ? -ramp : ramp), 0.0f, 1.0f);
            fade     = std::clamp(fade + fadeStep, 0.0f, 1.0f);
            if (fadeStep < 0.0f && fade <= 0.0f)
            {
                stopPlaying(true);
                fadeStep = 0.0f;
                playGain = 0.0f;
            }
            if (dip && duck <= 0.0f)
            {
                if (flipPending)
                    applyFlip();
                if (std::exchange(restart, false))
                {
                    pos = 0;
                    if (barLocked && drumsOn)
                        startDrums();
                }
                if (reversed != wantReverse)
                {
                    reversed = wantReverse;
                    pos      = std::max(0, len - 1 - pos);
                    if (state == State::Overdubbing)
                        state = State::Playing;
                    dubGain = 0.0f;
                }
            }
            if (dubGain <= 0.0f && state != State::Overdubbing)
                dubSession = false;

            if (len > 0 && (running || playGain > 0.0f))
            {
                const int where = reversed ? len - 1 - pos : pos;
                const auto c    = static_cast<std::size_t>(where >> kChunkBits);
                if (dubGain > 0.0f)
                    touchChunk(c);
                for (int ch = 0; ch < 2; ++ch)
                {
                    float& cell = *at(cur[c], ch, where);
                    loop[ch]    = cell * playGain * duck * fade;
                    if (tailLeft > 0 && !reversed) // what was still ringing at the end fades out over the start
                    {
                        const float t = static_cast<float>(tailLeft) / static_cast<float>(seam);
                        cell     = cell * (1.0f - t) + in[ch] * t;
                        loop[ch] *= 1.0f - t;
                    }
                    else if (dubGain > 0.0f)
                        cell = cell * (replace ? 1.0f - dubGain : 1.0f) + in[ch] * dubGain;
                }
                if (tailLeft > 0)
                    --tailLeft;
                if (++pos >= len)
                {
                    pos = 0;
                    if (running && (ending || choice(pOneShot) == 1))
                        stopPlaying(true);
                    if (choice(pVarChange) == 1)
                    {
                        variation = choice(pVariation);
                        fillNow   = false;
                    }
                    if (barLocked && drumsOn)
                    {
                        barPos   = 0.0;
                        lastStep = -1;
                    }
                }
            }
        }

        if (drumsOn)
        {
            if (barPos < 0.5 && (choice(pVarChange) == 0 || len == 0 || state == State::Stopped))
            {
                variation = choice(pVariation);
                fillNow   = false;
            }
            if (variation != choice(pVariation) && choice(pFill) == 1)
            {
                // The fill takes the bar that leads into the change.
                const bool phraseOver = choice(pVarChange) == 0 || len == 0 || len - pos <= static_cast<int>(bar) + 1;
                fillNow               = phraseOver;
            }
            if (const int s = static_cast<int>(barPos / step); s != lastStep)
            {
                lastStep = s;
                strike(s);
            }
            barPos += 1.0;
            if (barPos >= bar)
                barPos = 0.0;
        }
        drumFrame(drumL[static_cast<std::size_t>(i)], drumR[static_cast<std::size_t>(i)]);

        for (int ch = 0; ch < numCh; ++ch)
            d[ch][i] = in[ch] + (numCh > 1 ? loop[ch] : 0.5f * (loop[0] + loop[1])) * level;
    }

    // The rhythm has its own tone controls and reverb, and never goes into the phrase.
    if (reverbTail > 0)
    {
        std::array<float, kStep> wetL = drumL, wetR = drumR;
        if (lastReverb > 0.5f)
            reverb.processStereo(wetL.data(), wetR.data(), n);
        else
        {
            wetL.fill(0.0f);
            wetR.fill(0.0f);
        }
        for (int i = 0; i < n; ++i)
        {
            const auto k = static_cast<std::size_t>(i);
            float out[2] = { drumL[k] + wetL[k], drumR[k] + wetR[k] };
            for (int side = 0; side < 2; ++side)
            {
                auto& x = out[side];
                lowState[side] += lowCoeff * (x - lowState[side]);
                highState[side] += highCoeff * (x - highState[side]);
                x = (x + low * lowState[side] + high * (x - highState[side])) * rhythm;
            }
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] += numCh > 1 ? out[ch] : 0.5f * (out[0] + out[1]);
        }
        reverbTail -= n;
    }
    clock += n;
    publish();
    shownBeat.store(drumsOn ? static_cast<int>(barPos * beat.count / bar) : state == State::CountIn && countAudible ? countBeat : -1);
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
    shownEnding.store(state == State::Playing && (ending || fadeStep < 0.0f));
}

void BossRC5::strike(int step) noexcept
{
    const auto& pat  = pattern();
    const auto& bar  = fillNow ? (pat.triplet ? rhythm::kFillT : rhythm::kFill) : variation == 1 ? pat.b : pat.a;
    const int length = pat.triplet ? 12 : 16;
    for (int part = 0; part < rhythm::kParts; ++part)
    {
        if (choice(pPart1 + part) == 0)
            continue;
        const char hit = bar.part[part][step % length];
        if (hit == '.')
            continue;
        const bool capital = hit < 'a';
        const char name    = capital ? hit : static_cast<char>(hit - 'a' + 'A');
        for (int v = 0; v < rhythm::NumVoices; ++v)
            if (rhythm::kVoiceLetters[v] == name)
                trigger(v, capital && !(v == rhythm::Click && step >= length) ? 1.0f : 0.5f); // only the first beat is accented
    }
}

void BossRC5::trigger(int v, float velocity) noexcept
{
    auto& x      = voices[static_cast<std::size_t>(v)];
    const auto s = rhythm::soundFor(std::clamp(choice(pKit), 0, rhythm::NumKits - 1), v);
    const float srF = static_cast<float>(sr);
    auto decay   = [srF](float seconds) { return std::exp(-1.0f / (seconds * srF)); };
    auto coeff   = [srF](float hz) { return 1.0f - std::exp(-2.0f * std::numbers::pi_v<float> * std::min(hz, 0.45f * srF) / srF); };
    x.sound      = s;
    x.level      = velocity;
    x.tone = x.noise = x.sweep = 1.0f;
    x.toneDecay  = decay(s.toneTime);
    x.noiseDecay = decay(s.noiseTime);
    x.sweepDecay = decay(s.sweepTime);
    x.phase = x.phase2 = 0.0f;
    x.hpCoeff    = coeff(s.noiseHp);
    x.lpCoeff    = coeff(s.noiseLp);
    if (v == rhythm::Click && velocity >= 1.0f)
        x.sound.freq = 1500.0f; // the first beat rings higher
    if (v == rhythm::Hat)
        voices[rhythm::Open].noise *= 0.08f; // closing the hat chokes the open one
    reverbTail = static_cast<int>(sr * 4.0);
}

void BossRC5::drumFrame(float& left, float& right) noexcept
{
    const float inc = 1.0f / static_cast<float>(sr);
    left = right = 0.0f;
    for (auto& x : voices)
    {
        const float loudest = x.sound.tone * x.tone + x.sound.noise * x.noise;
        if (x.level * loudest < 2.0e-5f)
            continue;
        float out = 0.0f;
        if (x.sound.tone > 0.0f)
        {
            const float hz = x.sound.freq + x.sound.sweep * x.sweep;
            x.phase += hz * inc;
            x.phase -= std::floor(x.phase);
            out = std::sin(2.0f * std::numbers::pi_v<float> * x.phase);
            if (x.sound.partial > 0.0f)
            {
                x.phase2 += hz * x.sound.partial * inc;
                x.phase2 -= std::floor(x.phase2);
                out = 0.7f * out + 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * x.phase2);
            }
            out *= x.sound.tone * x.tone;
            x.sweep *= x.sweepDecay;
            x.tone *= x.toneDecay;
        }
        if (x.sound.noise > 0.0f)
        {
            seed = seed * 1664525u + 1013904223u;
            const float white = static_cast<float>(static_cast<std::int32_t>(seed)) * 4.6566e-10f;
            x.lp += x.lpCoeff * (white - x.lp);
            x.hp += x.hpCoeff * (x.lp - x.hp);
            out += 1.7f * (x.lp - x.hp) * x.sound.noise * x.noise;
            x.noise *= x.noiseDecay;
        }
        out *= x.level;
        left += out * (1.0f - 0.6f * std::max(0.0f, x.sound.pan));
        right += out * (1.0f + 0.6f * std::min(0.0f, x.sound.pan));
    }
}

// ------------------------------------------------------------------------------- saving and loading

juce::AudioBuffer<float> BossRC5::copyPhrase(const juce::CriticalSection& audioLock)
{
    const std::lock_guard<std::mutex> guard(memoryMutex);
    {
        const juce::ScopedLock sl(audioLock);
        resetEngine();
        external = true;
    }
    juce::AudioBuffer<float> phrase(2, state == State::Empty ? 0 : len);
    for (int start = 0; start < phrase.getNumSamples(); start += kChunk)
        for (int ch = 0; ch < 2; ++ch)
            phrase.copyFrom(ch, start, at(cur[static_cast<std::size_t>(start >> kChunkBits)], ch, start), std::min(kChunk, phrase.getNumSamples() - start));
    const juce::ScopedLock sl(audioLock);
    external = false;
    return phrase;
}

void BossRC5::replacePhrase(const juce::CriticalSection& audioLock, const juce::AudioBuffer<float>& phrase)
{
    const std::lock_guard<std::mutex> guard(memoryMutex);
    const int length = std::min(maxLen, phrase.getNumSamples());
    {
        const juce::ScopedLock sl(audioLock);
        resetEngine();
        clearAll();
        len      = 0;
        external = true;
    }
    if (length > 0)
        for (int ch = 0; ch < 2; ++ch)
            std::copy_n(phrase.getReadPointer(std::min(ch, phrase.getNumChannels() - 1)), length, at(0, ch, 0));
    const juce::ScopedLock sl(audioLock);
    std::fill(cur.begin(), cur.end(), std::uint8_t { 0 });
    len      = length;
    state    = length > 0 ? State::Stopped : State::Empty;
    external = false;
    publish();
}

} // namespace BossBD2Sim::DSP
