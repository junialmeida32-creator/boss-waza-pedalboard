#pragma once

#include "Amp/AmpDsp.h"
#include "AnalogModels.h"
#include "ExtraPedals.h"
#include "LoudnessTables.h"

#include <algorithm>
#include <cmath>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <numbers>
#include <vector>

/** Building blocks shared by the engines of the table-driven pedals. */
namespace BossBD2Sim::DSP::parts
{

inline constexpr float kVolts = VoltageCalibration::kDigitalToVolts;

/** Soft-kneed diode pair: follows the input up to about half the forward voltage, then flattens. */
inline float diode(float v, float vf) noexcept
{
    const float a = std::abs(v) / vf;
    return v / std::pow(1.0f + std::pow(a, 2.4f), 1.0f / 2.4f);
}

inline float diodeAsym(float v, float vPos, float vNeg) noexcept { return diode(v, v >= 0.0f ? vPos : vNeg); }

inline float dbToGain(float db) noexcept { return std::pow(10.0f, db * 0.05f); }

// ---------------------------------------------------------------------------------------------
// Drives: 4x oversampled clipping, tone at the base rate, loudness trim by the drive knob.

class DrivePedal : public ExtraPedal
{
public:
    DrivePedal(int driveIndex, int levelIndex, int firstCurve)
        : driveIdx(driveIndex), levelIdx(levelIndex), curveBase(firstCurve) {}

protected:
    void prepareEngine() override
    {
        os = std::make_unique<juce::dsp::Oversampling<float>>(
            static_cast<std::size_t>(channels), 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false);
        os->initProcessing(static_cast<std::size_t>(kStep));
        osr = sr * 4.0;
        for (auto& f : dc)
        {
            f.prepare(sr);
            f.setCutoff(12.0f);
        }
        prepareCircuit();
    }
    void resetEngine() override
    {
        os->reset();
        trim.reset();
        for (auto& f : dc)
            f.reset();
        resetCircuit();
    }
    void render(float* const* data, int numCh, int n) override
    {
        juce::dsp::AudioBlock<float> block(data, static_cast<std::size_t>(numCh), static_cast<std::size_t>(n));
        auto up = os->processSamplesUp(block);
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* x = up.getChannelPointer(static_cast<std::size_t>(ch));
            for (std::size_t i = 0; i < up.getNumSamples(); ++i)
                x[i] = clipStage(ch, x[i] * kVolts);
        }
        os->processSamplesDown(block);

        const float lvl = levelGain(p(levelIdx)) / kVolts;
        trim.beginBlock(curve(), p(driveIdx), n);
        for (int i = 0; i < n; ++i)
        {
            const float g = trim.next() * lvl;
            for (int ch = 0; ch < numCh; ++ch)
                data[ch][i] = g * toneStage(ch, dc[static_cast<std::size_t>(ch)].processHighPass(data[ch][i]));
        }
    }

    virtual void prepareCircuit() = 0;
    virtual void resetCircuit()   = 0;
    virtual float clipStage(int ch, float volts) noexcept = 0; // at 4x
    virtual float toneStage(int ch, float volts) noexcept = 0; // at 1x
    [[nodiscard]] virtual int curveOffset() const noexcept { return 0; }
    [[nodiscard]] virtual const LoudnessCurve& curve() const noexcept
    {
        return LoudnessTables::kExtraDrive[static_cast<std::size_t>(curveBase + curveOffset())];
    }

    template <typename... F>
    static void resetAll(F&... filters) noexcept
    {
        auto one = [](auto& pair) { for (auto& f : pair) f.reset(); };
        (one(filters), ...);
    }
    template <typename... F>
    static void setPole(double rate, float hz, F&... filters)
    {
        auto one = [&](auto& pair) { for (auto& f : pair) { f.prepare(rate); f.setCutoff(hz); } };
        (one(filters), ...);
    }

    using Poles = std::array<OnePoleTPT, 2>;
    using Quads = std::array<Biquad, 2>;
    double osr = 192000.0;

private:
    const int driveIdx, levelIdx, curveBase;
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    LoudnessTrim trim;
    Poles dc;
};

/** Small wrapper so a stereo reverb also works on a mono bus. */
struct Ambience
{
    void prepare(double rate) { rv.setSampleRate(rate); }
    void reset() { rv.reset(); }
    void set(float room, float damp, float wet)
    {
        juce::Reverb::Parameters q;
        q.roomSize = room;
        q.damping  = damp;
        q.wetLevel = wet;
        q.dryLevel = 0.5f; // the class doubles it, so this is unity
        q.width    = 1.0f;
        rv.setParameters(q);
    }
    void run(float* const* d, int numCh, int n)
    {
        if (numCh > 1)
            rv.processStereo(d[0], d[1], n);
        else
            rv.processMono(d[0], n);
    }
    juce::Reverb rv;
};

/** Power-of-two ring with interpolated reads, one channel. */
struct DelayRing
{
    void prepare(double rate, double seconds)
    {
        int size = 16;
        while (size < static_cast<int>(rate * seconds) + 8)
            size *= 2;
        data.assign(static_cast<std::size_t>(size), 0.0f);
        mask = size - 1;
        w    = 0;
    }
    void reset() noexcept { std::fill(data.begin(), data.end(), 0.0f); }
    void write(float x) noexcept
    {
        w = (w + 1) & mask;
        data[static_cast<std::size_t>(w)] = x;
    }
    /** delay in samples behind the last one written */
    [[nodiscard]] float read(float delay) const noexcept
    {
        const float d = std::clamp(delay, 0.0f, static_cast<float>(mask - 3));
        const int i   = static_cast<int>(d);
        const float f = d - static_cast<float>(i);
        const float a = data[static_cast<std::size_t>((w - i) & mask)];
        const float b = data[static_cast<std::size_t>((w - i - 1) & mask)];
        return a + f * (b - a);
    }
    std::vector<float> data;
    int mask = 0, w = 0;
};

/** Phase accumulator, 0..1. */
struct Lfo
{
    float step(float inc) noexcept
    {
        phase += inc;
        phase -= std::floor(phase);
        return phase;
    }
    [[nodiscard]] static float tri(float ph) noexcept { return 1.0f - 4.0f * std::abs(ph - std::floor(ph) - 0.5f); }
    [[nodiscard]] static float sine(float ph) noexcept { return std::sin(2.0f * std::numbers::pi_v<float> * ph); }
    float phase = 0.0f;
};

} // namespace BossBD2Sim::DSP::parts
