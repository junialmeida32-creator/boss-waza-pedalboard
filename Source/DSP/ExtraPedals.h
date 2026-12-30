#pragma once

#include "ExtraPedalSpecs.h"
#include "IPedalEffect.h"
#include "LoudnessTrim.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <memory>

namespace BossBD2Sim::DSP
{

/**
 * Base of the table-driven pedals (ExtraPedalSpecs.h). It owns what every pedal needs: plain
 * parameter values by index, smoothing in 32-sample steps, and the 8 ms click-free bypass.
 * An engine only implements update() (coefficients from the smoothed values) and render().
 */
class ExtraPedal;

/** A pedal with a send and a return: another one of the board plays inside it. */
class SendReturnHost
{
public:
    using Fn = void (*)(void* context, juce::AudioBuffer<float>& audio);
    virtual ~SendReturnHost() = default;
    /** The next pedal of the board belongs to the loop, even while this pedal is off (it is plugged into it). */
    [[nodiscard]] virtual bool ownsNextPedal() const noexcept = 0;
    void setLoop(Fn f, void* c) noexcept
    {
        loop    = f;
        context = c;
    }

protected:
    Fn loop       = nullptr;
    void* context = nullptr;
};

class ExtraPedal : public IPedalEffect
{
public:
    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override { return 0; }

    void setParam(int index, float plainValue) noexcept
    {
        if (index >= 0 && index < kMaxExtraParams)
        {
            target[static_cast<std::size_t>(index)] = plainValue;
            used = std::max(used, static_cast<std::size_t>(index) + 1);
        }
    }
    virtual void setBypassed(bool shouldBypass) noexcept
    {
        bypassed = shouldBypass;
        mix.setTargetValue(bypassed ? 0.0f : 1.0f);
    }
    [[nodiscard]] bool isBypassed() const noexcept { return bypassed; }

    /** Off and done fading. */
    [[nodiscard]] bool isSilent() const noexcept { return bypassed && !mix.isSmoothing(); }

    [[nodiscard]] const std::array<float, kMaxExtraParams>& values() const noexcept { return target; }

    /** Told once per block whether the pedal is on the board (or on its own screen). */
    virtual void setMounted(bool) noexcept {}

protected:
    static constexpr int kStep = 32;

    virtual void prepareEngine() = 0;
    virtual void resetEngine()   = 0;
    virtual void update()        = 0;                                      // once per step
    virtual void render(float* const* channels, int numCh, int n) = 0;    // n <= kStep

    /** The pedal is off (or not on the board): called once per block instead of render(). */
    virtual void whileOff() noexcept {}

    [[nodiscard]] float p(int i) const noexcept { return smooth[static_cast<std::size_t>(i)]; }
    [[nodiscard]] int choice(int i) const noexcept { return juce::roundToInt(target[static_cast<std::size_t>(i)]); }

    /** LEVEL pot shared by the new pedals: noon is unity, full is about +10 dB. */
    [[nodiscard]] static float levelGain(float knob) noexcept;

    double sr    = 48000.0;
    int channels = 2;
    std::array<float, kMaxExtraParams> target {};
    std::array<float, kMaxExtraParams> smooth {};
    std::size_t used = 0; // parameters ever set: only those need smoothing
    bool bypassed = true;

private:
    void snap() noexcept { smooth = target; }

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mix;
    float smoothCoeff = 0.1f;
    bool idle         = true;
};

/** Creates the engine for a table-driven pedal, or nullptr for an id that is not one. */
[[nodiscard]] std::unique_ptr<ExtraPedal> createExtraPedal(PedalID id);

} // namespace BossBD2Sim::DSP
