#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief Virtual interface for modular guitar pedal effects.
 *
 * Designed to allow future chaining of multiple pedal models
 * with unified lifecycle, audio processing, and latency reporting.
 */
class IPedalEffect
{
public:
    virtual ~IPedalEffect() = default;

    /**
     * @brief Prepares the effect for playback at the given sample rate and block size.
     *        All memory allocations must occur here, never on the audio thread.
     */
    virtual void prepare(double sampleRate, int maxBlockSize, int numChannels) = 0;

    /**
     * @brief Resets all internal filter states, buffers, and parameter smoothers.
     */
    virtual void reset() = 0;

    /**
     * @brief Processes an audio buffer in-place.
     *        Must be real-time safe (no allocations, no locks).
     */
    virtual void process(juce::AudioBuffer<float>& buffer) = 0;

    /**
     * @brief Returns the processing latency introduced by this effect in samples
     *        at the base sample rate.
     */
    [[nodiscard]] virtual int getLatencySamples() const noexcept = 0;
};

} // namespace BossBD2Sim::DSP
