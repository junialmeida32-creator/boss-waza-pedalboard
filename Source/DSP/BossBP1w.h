#pragma once

#include "IPedalEffect.h"
#include "LoudnessTrim.h"
#include <juce_dsp/juce_dsp.h>
#include <array>

namespace BossBD2Sim::DSP
{

/**
 * Boss BP-1W Booster / Preamp (Waza Craft).
 *
 * Models the three classic analog preamp voicings:
 *  - RE  (0): Roland RE-201 Space Echo warm preamp (low-mid girth + soft tape-preamp rolloff)
 *  - NAT (1): Natural clean boost (flat frequency response, high-headroom transparent boost)
 *  - CE  (2): Boss CE-1 Chorus Ensemble preamp (tight lows, crisp upper-mid bite + JFET grit)
 */
class BossBP1w final : public IPedalEffect
{
public:
    enum class Mode : int
    {
        RE  = 0,
        NAT = 1,
        CE  = 2
    };

    BossBP1w() = default;
    ~BossBP1w() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setLevel(float normalizedLevel) noexcept;
    void setGain(float normalizedGain) noexcept;
    void setMode(Mode newMode) noexcept;
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] Mode getMode() const noexcept { return mode; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

private:
    void updateFilters();

    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float levelNorm = 0.50f;
    float gainNorm  = 0.45f;
    Mode mode       = Mode::NAT;
    bool bypassed   = false;

    std::array<juce::dsp::IIR::Filter<float>, 2> inputShapeFilter;
    std::array<juce::dsp::IIR::Filter<float>, 2> highShapeFilter;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveGainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelGainSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> wetMixSmooth;
    LoudnessTrim loudnessTrim;

    juce::AudioBuffer<float> dryBuffer;
};

} // namespace BossBD2Sim::DSP
