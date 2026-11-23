#pragma once

#include "AmpDsp.h"

#include <array>
#include <atomic>
#include <juce_dsp/juce_dsp.h>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Guitar cabinet / IR stage with zero latency.
 *
 * Built-in cabinets are rendered as minimum-phase impulse responses embedded in code: each one is a
 * cascade of minimum-phase biquads (HP, resonances, presence peaks, 4th-order low-pass), so the "IR"
 * costs zero latency and zero allocations at runtime. renderBuiltInIR() exposes the exact impulse
 * response of every cabinet (useful for tests / future IR export).
 *
 * Model 3 (User IR) uses juce::dsp::Convolution in zero-latency mode; the .wav is loaded off the audio
 * thread through loadUserIR().
 *
 * Post-cab: Low Cut / High Cut (12 dB/oct), per-cabinet loudness normalisation, 8 ms clickless bypass.
 */
class CabProcessor final
{
public:
    static constexpr int kNumBuiltIn    = 6;
    static constexpr int kMaxStages     = 7;
    static constexpr int kUserIrModel   = 3;
    static constexpr int kFrfrModel     = 4;
    static constexpr int kBass1x15Model = 5;
    static constexpr int kBass4x10Model = 6;
    static constexpr int kMaxModelIdx   = 6;

    CabProcessor();
    ~CabProcessor() = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void setModel(int newModel) noexcept { model = std::clamp(newModel, 0, kMaxModelIdx); }
    void setLowCut(float hz) noexcept;
    void setHighCut(float hz) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    void process(juce::AudioBuffer<float>& buffer);
    [[nodiscard]] int getLatencySamples() const noexcept { return 0; }

    /** Message-thread only. Returns true when the file could be opened. */
    bool loadUserIR(const juce::File& file);
    void clearUserIR();
    [[nodiscard]] bool hasUserIR() const noexcept { return userIrLoaded.load(std::memory_order_acquire); }
    [[nodiscard]] juce::String getUserIRName() const { return userIrName; }

    /** Allocates; for tests / tooling only. Includes loudness normalisation. */
    static std::vector<float> renderBuiltInIR(int builtInModel, double sampleRate, int length);

private:
    using Cascade = std::array<Biquad, kMaxStages>;

    static void designModel(int builtInModel, double sr, Cascade& out, int& count) noexcept;
    static float measureNormalisation(int builtInModel, double sr) noexcept;
    void processChunk(juce::AudioBuffer<float>& sub) noexcept;

    double sampleRate = 48000.0;
    int maxBlock      = 512;
    int numCh         = 2;
    int model         = 0;
    float targetLowCutHz  = 80.0f;
    float targetHighCutHz = 11000.0f;
    bool targetBypassed   = false;
    bool wasIdle      = true;

    std::array<std::array<Cascade, kNumBuiltIn>, 2> chan;
    std::array<int, kNumBuiltIn> counts {};
    std::array<float, kNumBuiltIn> norm { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

    std::array<Biquad, 2> lowCutF, highCutF;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> lowSm, highSm, mixSm;

    juce::dsp::Convolution userConv { juce::dsp::Convolution::Latency { 0 } };
    juce::AudioBuffer<float> wetScratch;
    std::atomic<bool> userIrLoaded { false };
    juce::String userIrName;
};

} // namespace BossBD2Sim::DSP
