#pragma once

#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>
#include <vector>

namespace nam
{
class DSP;
}

namespace BossBD2Sim::DSP
{

/**
 * @brief Lock-free Neural Amp Modeler (NAM) processor stage.
 *
 * Loads .nam neural network capture files on the message thread and swaps them into the
 * audio thread without locks or allocations. Runs alongside existing pedals and CabProcessor.
 */
class NamProcessor final
{
public:
    NamProcessor();
    ~NamProcessor();

    NamProcessor(const NamProcessor&) = delete;
    NamProcessor& operator=(const NamProcessor&) = delete;

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void setBypassed(bool shouldBypass) noexcept;
    void setInputGainDb(float db) noexcept;
    void setOutputGainDb(float db) noexcept;
    void setGateEnabled(bool enabled) noexcept { gateEnabled = enabled; }
    void setGateThresholdDb(float db) noexcept { gateThresholdDb = juce::jlimit(-100.0f, -20.0f, db); }
    void setEqEnabled(bool enabled) noexcept { eqEnabled = enabled; }
    void setEqBands(float bass0to10, float mid0to10, float treble0to10) noexcept;

    [[nodiscard]] float getInputLevelLinear() const noexcept { return inMeterLinear.load(std::memory_order_relaxed); }
    [[nodiscard]] float getOutputLevelLinear() const noexcept { return outMeterLinear.load(std::memory_order_relaxed); }

    /** Message-thread only: loads a .nam file and swaps it lock-free to the audio thread. */
    bool loadModel(const juce::File& namFile);
    void clearModel();

    [[nodiscard]] bool hasModel() const noexcept { return modelLoaded.load(std::memory_order_acquire); }
    [[nodiscard]] juce::String getModelName() const { return loadedName; }
    [[nodiscard]] juce::String getModelPath() const { return loadedPath; }
    [[nodiscard]] double getExpectedSampleRate() const noexcept { return expectedSampleRate.load(std::memory_order_relaxed); }

    void process(juce::AudioBuffer<float>& buffer);

private:
    struct LoadedModel
    {
        std::unique_ptr<nam::DSP> dsp;
        LoadedModel* nextRetired = nullptr;
    };

    void pushRetired(LoadedModel* model) noexcept;
    void reclaimRetired() noexcept;

    double sampleRate = 48000.0;
    int maxBlock      = 512;
    int numCh         = 2;

    bool targetBypassed  = true;
    float inputGainDb    = 0.0f;
    float outputGainDb   = 0.0f;
    bool gateEnabled     = false;
    float gateThresholdDb = -80.0f;
    float gateEnv        = 0.0f;
    float gateGain       = 1.0f;

    bool eqEnabled       = false;
    float eqBass         = 5.0f;
    float eqMid          = 5.0f;
    float eqTreble       = 5.0f;
    bool eqCoeffsDirty   = true;

    struct SimpleBiquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
        void reset() noexcept { z1 = z2 = 0.0f; }
        float process(float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };
    SimpleBiquad bassFilter, midFilter, trebleFilter;
    void updateEqCoeffs() noexcept;

    std::atomic<float> inMeterLinear  { 0.0f };
    std::atomic<float> outMeterLinear { 0.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inGainSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outGainSm;

    std::vector<float> inScratch;
    std::vector<float> outScratch;
    std::vector<float> dryScratchL;
    std::vector<float> dryScratchR;

    LoadedModel* activeModel = nullptr;
    std::atomic<LoadedModel*> pendingModel { nullptr };
    std::atomic<LoadedModel*> retiredHead { nullptr };
    std::atomic<bool> clearRequested { false };
    std::atomic<bool> modelLoaded { false };
    std::atomic<double> expectedSampleRate { -1.0 };

    juce::String loadedName;
    juce::String loadedPath;
};

} // namespace BossBD2Sim::DSP
