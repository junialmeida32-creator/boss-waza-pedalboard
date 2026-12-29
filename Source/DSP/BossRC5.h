#pragma once

#include "ExtraPedals.h"
#include "LooperRhythms.h"

#include <atomic>
#include <cstdint>
#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>
#include <mutex>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * J-LP loop station, after the RC-5: one stereo phrase, unlimited overdubs, undo/redo of the last
 * layer, reverse, one-shot, fades, count-ins and a drum machine with 57 patterns and 7 kits.
 *
 * The phrase is stored three times in 4096-sample chunks. Each chunk knows which copy is current and
 * which one is the previous layer, so a dub copies one chunk at a time and undo is only a swap of
 * indices: nothing on the audio thread ever has to copy the whole loop.
 */
class BossRC5 final : public ExtraPedal
{
public:
    enum class State : int { Empty, Recording, Closing, Playing, Overdubbing, Stopped, Standby, CountIn };
    enum Button : int { Switch, Stop, Undo, Clear, NumButtons };

#if JUCE_WINDOWS
    static constexpr double kMaxSeconds = 180.0; // Windows charges for memory that is not touched yet
#else
    static constexpr double kMaxSeconds = 600.0;
#endif
    static constexpr double kHoldSeconds  = 2.0;
    static constexpr double kDoubleTapSec = 1.0;

    /** From the screen: counts every press, so clicks shorter than an audio block are not lost. */
    void setButton(Button b, bool isDown) noexcept
    {
        if (isDown)
            uiDowns[static_cast<std::size_t>(b)].fetch_add(1);
        uiHeld[static_cast<std::size_t>(b)].store(isDown);
    }

    [[nodiscard]] State getState() const noexcept { return static_cast<State>(shownState.load()); }
    [[nodiscard]] float getPosition() const noexcept { return shownPos.load(); }           // 0..1
    [[nodiscard]] float getLoopSeconds() const noexcept { return shownSeconds.load(); }
    [[nodiscard]] bool canUndo() const noexcept { return shownCanUndo.load(); }
    [[nodiscard]] bool isUndone() const noexcept { return shownUndone.load(); }
    [[nodiscard]] int getBeat() const noexcept { return shownBeat.load(); }                // -1 = drums off

    [[nodiscard]] bool isRhythmPlaying() const noexcept { return shownBeat.load() >= 0; }
    [[nodiscard]] bool isEnding() const noexcept { return shownEnding.load(); }            // fading out or finishing
    [[nodiscard]] bool isOnBoard() const noexcept { return mounted.load(); }

    /** Counts every change of the recorded phrase, so the screen knows what is not saved yet. */
    [[nodiscard]] int getPhraseVersion() const noexcept { return version.load(); }

    void setMounted(bool isMounted) noexcept override;

    // For saving and loading phrases from the message thread. audioLock is the processor's callback
    // lock: it is held only to stop the transport; the copying itself does not hold up the audio.
    [[nodiscard]] juce::AudioBuffer<float> copyPhrase(const juce::CriticalSection& audioLock);
    void replacePhrase(const juce::CriticalSection& audioLock, const juce::AudioBuffer<float>& phrase);
    [[nodiscard]] double getPhraseRate() const noexcept { return memoryRate; }

private:
    static constexpr int kChunkBits = 12;
    static constexpr int kChunk     = 1 << kChunkBits;
    static constexpr int kCopies    = 3;
    static constexpr std::uint8_t kNone = 255;

    void prepareEngine() override;
    void resetEngine() override;
    void update() override;
    void render(float* const* channels, int numCh, int n) override;
    void whileOff() noexcept override;

    void requestRecording() noexcept;
    void requestPlaying() noexcept;
    void countThen(State next, bool audible) noexcept;
    void afterRecording() noexcept;
    void loopStarted(bool recording) noexcept;
    void loopStopped() noexcept;
    void startDrums() noexcept;
    void pressSwitch() noexcept;
    void holdSwitch() noexcept;
    void startRecording() noexcept;
    void finishRecording() noexcept;
    void closeAt(int length, int playFrom) noexcept;
    void startPlaying() noexcept;
    void stopPlaying(bool atOnce = false) noexcept;
    void startDub() noexcept;
    void confirmDub() noexcept;
    void revertDub() noexcept;
    void undoRedo() noexcept;
    void clearAll() noexcept;
    void applyFlip() noexcept;
    void touchChunk(std::size_t c) noexcept;
    void publish() noexcept;

    [[nodiscard]] float* at(int copy, int ch, int index) noexcept
    {
        return memory.get() + (static_cast<std::size_t>(copy * 2 + ch) * static_cast<std::size_t>(maxLen)) + index;
    }

    // Phrase
    std::mutex memoryMutex; // prepare() against saving and loading; never taken by the audio thread
    bool takeBeat = false;  // a loaded phrase brings its own beat
    bool external = false;  // the message thread is working on the phrase
    std::unique_ptr<float[]> memory;
    double memoryRate = 0.0;
    int maxLen = 0;
    int len = 0, pos = 0, closeTarget = 0, seam = 240;
    int tailLeft = 0;                          // samples of input still blended into the start
    std::vector<std::uint8_t> cur, alt, base;  // per chunk; base = copy before the unconfirmed dub
    bool dubUnconfirmed = false, dubSession = false, undone = false, hasAlt = false, flipPending = false;
    State state = State::Empty;
    float playGain = 0.0f, dubGain = 0.0f, duck = 1.0f, ramp = 0.005f;
    bool barLocked = false;
    int autoClose = 0;                          // length asked for by MEASURE, or 0
    bool reversed = false, restart = false;     // reverse in use; one-shot pressed again
    bool ending = false;                        // LOOP END: stops when the phrase is over
    float fade = 1.0f, fadeStep = 0.0f;         // FADE IN and FADE OUT
    State countNext = State::Empty;
    double countLeft = 0.0, countPos = 0.0;
    int countBeat = -1;
    bool countAudible = false;

    // Buttons
    std::array<std::atomic<int>, NumButtons> uiDowns {};
    std::array<std::atomic<bool>, NumButtons> uiHeld {};
    std::array<int, NumButtons> seenDowns {};
    std::array<bool, NumButtons> hostDown {};
    std::int64_t clock = 0, switchTime = -1000000000, stopTime = 0;
    bool switchDown = false, switchHeldDone = true, stopDown = false, stopHeldDone = true, lastWasRecordStart = false;
    State stateBeforePress = State::Empty;

    // Drums
    struct Voice
    {
        rhythm::Sound sound {};
        float level = 0.0f, tone = 0.0f, noise = 0.0f, sweep = 0.0f;       // envelopes
        float toneDecay = 0.0f, noiseDecay = 0.0f, sweepDecay = 0.0f;
        float phase = 0.0f, phase2 = 0.0f, hp = 0.0f, lp = 0.0f, hpCoeff = 0.0f, lpCoeff = 0.0f;
    };
    void trigger(int voice, float velocity) noexcept;
    void strike(int step) noexcept;
    void drumFrame(float& left, float& right) noexcept;
    [[nodiscard]] const rhythm::Pattern& pattern() const noexcept;
    [[nodiscard]] double samplesPerBar() const noexcept;
    std::array<Voice, rhythm::NumVoices> voices {};
    rhythm::Beat beat { 4, 4 };
    double barPos = 0.0;                       // in samples
    int lastStep = -1, lastPattern = -1, lastMode = 0, variation = 0;
    float lastTempo = 0.0f;
    bool drumsOn = false, fillNow = false;
    std::uint32_t seed = 0x1234567u;
    juce::Reverb reverb;
    float lowState[2] {}, highState[2] {}, lowCoeff = 0.02f, highCoeff = 0.3f, lastReverb = -1.0f;
    int reverbTail = 0;

    std::atomic<bool> mounted { false }, shownEnding { false };
    std::atomic<int> version { 0 };
    std::atomic<int> shownState { 0 }, shownBeat { -1 };
    std::atomic<float> shownPos { 0.0f }, shownSeconds { 0.0f };
    std::atomic<bool> shownCanUndo { false }, shownUndone { false };
};

} // namespace BossBD2Sim::DSP
