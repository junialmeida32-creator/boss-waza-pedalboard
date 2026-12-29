#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <atomic>
#include <cmath>

namespace BossBD2Sim::UI
{

/**
 * Audio thread -> UI peak hand-off. Keeps the loudest sample since the UI last looked, so a pluck that
 * falls between two screen refreshes still reaches the meter, whatever the block size.
 */
class PeakTap final
{
public:
    static constexpr float kNoNewAudio = -1.0f;

    /** Audio thread: loudest sample across every channel (the guitar may be on only one of them). */
    void pushBlock(const juce::AudioBuffer<float>& buffer) noexcept
    {
        float blockPeak = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            blockPeak = std::max(blockPeak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));

        float held = peak.load(std::memory_order_relaxed);
        while (blockPeak > held && !peak.compare_exchange_weak(held, blockPeak, std::memory_order_relaxed)) {}
    }

    /** UI thread: peak since the previous call, or kNoNewAudio when no block has run since then. */
    [[nodiscard]] float take() noexcept { return peak.exchange(kNoNewAudio, std::memory_order_relaxed); }

private:
    std::atomic<float> peak { kNoNewAudio };
};

/**
 * Meter needle in dB: jumps up at once and falls at a steady rate. It works in dB rather than in linear
 * gain because a quiet guitar (-50 dBFS) is only 0.003 in linear terms and would look like silence.
 */
class MeterBallistics final
{
public:
    static constexpr float kFloorDb       = -72.0f; // shown as "-inf"
    static constexpr float kBarBottomDb   = -60.0f; // empty bar
    static constexpr float kFallDbPerTick = 0.8f;   // 24 dB/s at the editor's 30 Hz timer
    static constexpr int   kMaxMissedTicks = 8;     // longer than the largest usual audio buffer

    /** Call once per UI tick with PeakTap::take(). Returns true when the meter must be redrawn. */
    bool tick(float peakLinear) noexcept
    {
        if (peakLinear < 0.0f)
        {
            // Large audio buffers can skip a UI tick: hold. When audio stops altogether, fall to silence.
            if (++missedTicks <= kMaxMissedTicks)
                return false;
            peakLinear = 0.0f;
        }
        else
        {
            missedTicks = 0;
        }

        const float target = juce::Decibels::gainToDecibels(peakLinear, kFloorDb);
        const float next   = std::max({ kFloorDb, target, levelDb - kFallDbPerTick });
        levelDb            = next;

        if (std::abs(levelDb - lastDrawnDb) < 0.1f && !(isSilent() && lastDrawnDb > kFloorDb))
            return false;
        lastDrawnDb = levelDb;
        return true;
    }

    [[nodiscard]] float getDb() const noexcept    { return levelDb; }
    [[nodiscard]] bool isSilent() const noexcept  { return levelDb <= kFloorDb; }
    [[nodiscard]] float getBarFraction() const noexcept
    {
        return juce::jlimit(0.0f, 1.0f, (levelDb - kBarBottomDb) / -kBarBottomDb);
    }

private:
    float levelDb     = kFloorDb;
    float lastDrawnDb = kFloorDb;
    int missedTicks   = 0;
};

} // namespace BossBD2Sim::UI
