#pragma once

#include "IPedalEffect.h"
#include "LoudnessTrim.h"
#include <array>

namespace BossBD2Sim::DSP
{

/**
 * @brief Circuit-modeled BOSS Overdrive family:
 *  - OD-1  (1977 2-knob Over Drive: Level, Over Drive; asymmetric 2-vs-1 diode clipping, ~720 Hz mid-hump)
 *  - SD-1  (Super OverDrive: Level, Tone, Drive; asymmetric clipping + active/passive Tone stack)
 *  - SD-1W (Waza Craft Super OverDrive: Standard 'S' & Custom 'C' discrete voicing)
 */
class BossOverdrive : public IPedalEffect
{
public:
    enum class Variant : int
    {
        OD1  = 0,
        SD1  = 1,
        SD1W = 2
    };

    explicit BossOverdrive(Variant v) noexcept;
    ~BossOverdrive() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;

    void setLevel(float norm) noexcept;
    void setTone(float norm) noexcept;
    void setDrive(float norm) noexcept;
    void setCustomMode(bool isCustom) noexcept; // SD-1W 'S' (false) / 'C' (true)
    void setBypassed(bool shouldBypass) noexcept;

    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

private:
    struct OnePole
    {
        float a0 = 1.0f, b1 = 0.0f, z1 = 0.0f;
        void reset() noexcept { z1 = 0.0f; }
        void setLowPass(double sr, double cutoffHz) noexcept;
        float processLP(float x) noexcept
        {
            z1 = a0 * x + b1 * z1;
            return z1;
        }
        float processHP(float x) noexcept
        {
            return x - processLP(x);
        }
    };

    float processSample(int ch, float x, float drv, float ton, float lvl) noexcept;

    const Variant variant;
    double currentSampleRate = 48000.0;
    int currentNumChannels   = 2;

    float levelNorm = 0.55f;
    float toneNorm  = 0.50f;
    float driveNorm = 0.50f;
    bool customMode = false;
    bool bypassed   = true;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> driveSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> toneSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSmooth;
    LoudnessTrim loudnessTrim;

    std::array<OnePole, 2> inHpf;
    std::array<OnePole, 2> fbHpf;
    std::array<OnePole, 2> toneLpf;
    std::array<OnePole, 2> postLpf;
    std::array<OnePole, 2> dcBlock;
    std::array<OnePole, 2> osDownLpf;
    std::array<float, 2> prevSample { 0.0f, 0.0f };
};

class BossOD1 final : public BossOverdrive
{
public:
    BossOD1() noexcept : BossOverdrive(Variant::OD1) {}
};

class BossSD1 final : public BossOverdrive
{
public:
    BossSD1() noexcept : BossOverdrive(Variant::SD1) {}
};

class BossSD1w final : public BossOverdrive
{
public:
    BossSD1w() noexcept : BossOverdrive(Variant::SD1W) {}
};

} // namespace BossBD2Sim::DSP
