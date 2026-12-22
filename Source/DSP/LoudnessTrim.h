#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace BossBD2Sim::DSP
{

/** Output trim in dB at drive/gain knob positions 0, 0.25, 0.5, 0.75 and 1. */
using LoudnessCurve = std::array<float, 5>;

inline float loudnessCurveDb(const LoudnessCurve& curve, float knob) noexcept
{
    const float pos = std::clamp(knob, 0.0f, 1.0f) * 4.0f;
    const int i     = std::min(3, static_cast<int>(pos));
    const float f   = pos - static_cast<float>(i);
    const auto idx  = static_cast<std::size_t>(i);
    return curve[idx] + f * (curve[idx + 1] - curve[idx]);
}

/**
 * Click-free make-up gain that keeps a drive or amp about as loud as its input whatever its gain knob.
 * It sits after the saturation, so the pedal's own tone and distortion do not change.
 */
class LoudnessTrim final
{
public:
    void reset() noexcept { current = -1.0f; } // next block starts at its target, without a ramp

    void beginBlock(const LoudnessCurve& curve, float knob, int numSamples) noexcept
    {
        beginBlockDb(loudnessCurveDb(curve, knob), numSamples);
    }

    void beginBlockDb(float db, int numSamples) noexcept
    {
        if (db != lastDb)
        {
            lastDb = db;
            target = std::pow(10.0f, db * 0.05f);
        }
        if (current < 0.0f)
            current = target;
        step = (target - current) / static_cast<float>(std::max(1, numSamples));
    }

    [[nodiscard]] float next() noexcept
    {
        current += step;
        return current;
    }

private:
    float lastDb  = 0.0f;
    float target  = 1.0f;
    float current = -1.0f;
    float step    = 0.0f;
};

} // namespace BossBD2Sim::DSP
