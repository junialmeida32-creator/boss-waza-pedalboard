#pragma once

#include "IPedalEffect.h"
#include <array>
#include <atomic>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * Boss TU-3W Chromatic Tuner (Waza Craft).
 *
 * Performs real-time pitch detection (YIN autocorrelation) across guitar/bass range
 * (38 Hz - 1400 Hz). When active (not bypassed), mutes the output with a smooth
 * 8 ms clickless fade so the player can tune silently, just like the hardware TU-3W.
 */
class BossTU3w final : public IPedalEffect
{
public:
    enum class DisplayMode : int
    {
        Cent   = 0,
        Stream = 1
    };

    enum class TuningMode : int
    {
        Chromatic = 0,
        ChromaticFlat1,
        ChromaticFlat2,
        Guitar,
        GuitarFlat1,
        GuitarFlat2,
        GuitarFlat3,
        GuitarFlat4,
        GuitarFlat5,
        GuitarFlat6,
        Bass,
        BassFlat1,
        BassFlat2,
        BassFlat3
    };

    BossTU3w() = default;
    ~BossTU3w() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setBypassed(bool shouldBypass) noexcept;
    void setDisplayMode(DisplayMode mode) noexcept { displayMode = mode; }
    void setTuningMode(TuningMode mode) noexcept { tuningMode = mode; }
    void setReferencePitchHz(int hz) noexcept { refPitchHz = juce::jlimit(436, 445, hz); }

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] DisplayMode getDisplayMode() const noexcept { return displayMode; }
    [[nodiscard]] TuningMode getTuningMode() const noexcept { return tuningMode; }
    [[nodiscard]] int getReferencePitchHz() const noexcept { return refPitchHz; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    /** Thread-safe tuner readouts for the 21-segment LED meter & 7-segment note display. */
    [[nodiscard]] int getDetectedNoteIndex() const noexcept { return detectedNoteIndex.load(std::memory_order_relaxed); } // 0=C .. 11=B, -1=none
    [[nodiscard]] int getDetectedMidiNote() const noexcept { return detectedMidiNote.load(std::memory_order_relaxed); }
    [[nodiscard]] float getDetectedCents() const noexcept { return detectedCents.load(std::memory_order_relaxed); }        // -50..+50
    [[nodiscard]] bool hasSignal() const noexcept { return signalPresent.load(std::memory_order_relaxed); }

private:
    void analyzePitch();

    static constexpr int kAnalysisSize = 2048;

    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;
    bool bypassed            = true; // Tuner starts bypassed so guitar passes through until engaged
    DisplayMode displayMode  = DisplayMode::Cent;
    TuningMode tuningMode    = TuningMode::Chromatic;
    int refPitchHz           = 440;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> passGainSmooth;

    std::vector<float> analysisRing;
    std::vector<float> yinBuffer;
    int ringWritePos     = 0;
    int samplesSinceHop  = 0;
    int decimFactor      = 2;
    int decimCounter     = 0;
    float decimAccum     = 0.0f;

    int candidateNote    = -1;
    int candidateCount   = 0;
    int lockedNote       = -1;
    int lockedMidi       = -1;
    float smoothedCents  = 0.0f;
    int holdFrames       = 0;

    std::atomic<int> detectedNoteIndex { -1 };
    std::atomic<int> detectedMidiNote  { -1 };
    std::atomic<float> detectedCents   { 0.0f };
    std::atomic<bool> signalPresent    { false };
};

} // namespace BossBD2Sim::DSP
