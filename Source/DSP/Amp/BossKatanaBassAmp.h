#pragma once

#include "AmpDsp.h"
#include "IAmpModel.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/**
 * @brief BOSS Katana-Bass Amplifier (160W Class-AB Bass Amp).
 *
 * - 3 Preamp Voicings (`params.bassType`: 0..2):
 *     * 0 = Vintage : Tube-style warm roundness, rich 2nd-harmonic saturation, classic low-mid punch.
 *     * 1 = Flat    : High-headroom linear studio preamp with balanced articulation.
 *     * 2 = Modern  : Wide dynamic response, fast transient snap, extended low-end & hi-fi top.
 * - 4 Shape Voicings (`params.bassShape`: 0..3):
 *     * 0 = Off       : Bypass shape contour.
 *     * 1 = Mid Scoop : Deep slap/finger contour (-5.5 dB @ 420 Hz, +2.5 dB @ 65 Hz & 3.8 kHz).
 *     * 2 = Bright    : Upper-mid & treble presence lift (+4.2 dB shelf > 2.2 kHz).
 *     * 3 = Wide      : Extended sub weight (+3.0 dB @ 55 Hz) & airy top (+3.0 dB @ 4.5 kHz) with gentle 350 Hz dip.
 * - 4-Band Active Bass EQ:
 *     * BASS    (`params.bass`)      : 60 Hz (+/- 12 dB)
 *     * LOW MID (`params.mid`)       : 250 Hz (+/- 12 dB)
 *     * HI MID  (`params.bassHiMid`) : 1.2 kHz (+/- 12 dB)
 *     * TREBLE  (`params.treble`)    : 4.5 kHz (+/- 12 dB)
 * - Phase-Coherent Dry BLEND (`params.bassBlend`: 0..1):
 *     * Mixes studio-clean direct bass (sub-filtered & level-matched) in parallel with the shaped
 *       preamp signal so fundamental 40-90 Hz notes stay rock-solid even at high GAIN.
 * - Power Amp stage: Volume, Master, Power Control headroom & low-end cabinet resonance.
 * - Latency: 0 samples, zero audio-thread allocations.
 */
class BossKatanaBassAmp final : public IAmpModel
{
public:
    static constexpr int kNumBassTypes  = 3;
    static constexpr int kNumBassShapes = 4;

    BossKatanaBassAmp() = default;
    ~BossKatanaBassAmp() override = default;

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
    void updateTypeAndShapeFilters() noexcept;

    double sampleRate = 48000.0;
    int numCh         = 2;
    AmpParams params;
    int activeType    = -1;
    int activeShape   = -1;

    std::array<Biquad, 2> dcBlock, subHp;
    std::array<Biquad, 2> typePreFilter, typePostFilter;
    std::array<Biquad, 2> shapeFilter1, shapeFilter2;
    std::array<Biquad, 2> eq60Hz, eq250Hz, eq1200Hz, eq4500Hz;
    std::array<Biquad, 2> directLowWarmth;
    std::array<Biquad, 2> powerSubBump, powerPresence;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSm, volumeSm, masterSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bassSm, lowMidSm, hiMidSm, trebleSm, blendSm;
};

} // namespace BossBD2Sim::DSP
