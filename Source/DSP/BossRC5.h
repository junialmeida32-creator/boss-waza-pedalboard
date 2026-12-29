#pragma once

#include "ExtraPedals.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * J-LP loop station: one phrase of up to three minutes, unlimited overdubs, undo/redo of the last
 * layer and a small synthesised drum machine.
 *
 * The phrase is stored three times in 4096-sample chunks. Each chunk knows which copy is current and
 * which one is the previous layer, so a dub copies one chunk at a time and undo is only a swap of
 * indices: nothing on the audio thread ever has to copy the whole loop.
 */
class BossRC5 final : public ExtraPedal
{
public:
    enum class State : int { Empty, Recording, Closing, Playing, Overdubbing, Stopped };
    enum Button : int { Switch, Stop, Undo, Clear, NumButtons };

    static constexpr double kMaxSeconds   = 180.0;
    static constexpr double kHoldSeconds  = 2.0;
    static constexpr double kDoubleTapSec = 0.6;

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

    void setMounted(bool isMounted) noexcept override;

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

    void pressSwitch() noexcept;
    void holdSwitch() noexcept;
    void startRecording() noexcept;
    void finishRecording() noexcept;
    void closeAt(int length, int playFrom) noexcept;
    void startPlaying() noexcept;
    void stopPlaying() noexcept;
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

    // Buttons
    std::array<std::atomic<int>, NumButtons> uiDowns {};
    std::array<std::atomic<bool>, NumButtons> uiHeld {};
    std::array<int, NumButtons> seenDowns {};
    std::array<bool, NumButtons> hostDown {};
    std::int64_t clock = 0, switchTime = -1000000000, stopTime = 0;
    bool switchDown = false, switchHeldDone = true, stopDown = false, stopHeldDone = true, lastWasRecordStart = false;
    State stateBeforePress = State::Empty;

    // Drums
    struct Voice { float env = 0.0f, decay = 0.999f, phase = 0.0f, freq = 0.0f, sweep = 0.0f, tone = 0.0f, noise = 0.0f, hp = 0.0f; };
    enum { Kick, Snare, Hat, Open, Rim, Low, NumVoices };
    void trigger(int voice, float velocity) noexcept;
    [[nodiscard]] float drumSample() noexcept;
    [[nodiscard]] double samplesPerBar() const noexcept;
    std::array<Voice, NumVoices> voices {};
    double barPos = 0.0;                       // in samples
    int lastStep = -1, lastPattern = -1;
    float lastTempo = 0.0f;
    bool drumsOn = false;
    std::uint32_t seed = 0x1234567u;

    std::atomic<int> shownState { 0 }, shownBeat { -1 };
    std::atomic<float> shownPos { 0.0f }, shownSeconds { 0.0f };
    std::atomic<bool> shownCanUndo { false }, shownUndone { false };
};

} // namespace BossBD2Sim::DSP
