#pragma once

#include "AmpDsp.h"
#include "IAmpModel.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief Roland JC-120 style solid-state clean amplifier.
 *
 * Very high headroom linear preamp (soft clip only far above nominal level), switchable BRIGHT
 * (musical lift above ~3.2 kHz), classic 3-band tone stack and a clean controlled power stage.
 * Latency: 0 samples (no oversampling needed given the headroom).
 */
class RolandJC120Amp final : public IAmpModel
{
public:
    RolandJC120Amp() = default;
    ~RolandJC120Amp() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void setParams(const AmpParams& newParams) noexcept override;
    void processPreamp(juce::AudioBuffer<float>& buffer) override;
    void processPowerAmp(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

private:
    static constexpr int kChunk = 64;

    void preChunk(juce::AudioBuffer<float>& sub) noexcept;
    void powerChunk(juce::AudioBuffer<float>& sub) noexcept;

    double sampleRate = 48000.0;
    int numCh         = 2;
    AmpParams params;

    std::array<Biquad, 2> brightEq, dcBlock, bassEq, midEq, trebleEq;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSm, bassSm, midSm, trebleSm, masterSm, brightSm;
};

} // namespace BossBD2Sim::DSP
