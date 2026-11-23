#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

/**
 * @brief Allocation-free RBJ biquad (transposed direct form II).
 *
 * All designs used here (peaking, shelving, 2nd-order LP/HP) are minimum-phase,
 * so cascades of these sections form true minimum-phase magnitude shapers.
 */
struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    [[nodiscard]] inline float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1            = b1 * x - a1 * y + z2;
        z2            = b2 * x - a2 * y;
        return y;
    }

    void setIdentity() noexcept
    {
        b0 = 1.0f;
        b1 = b2 = a1 = a2 = 0.0f;
    }

    void setLowPass(double sr, double f, double q) noexcept
    {
        const auto w = prep(sr, f, q);
        set((1.0 - w.cs) * 0.5, 1.0 - w.cs, (1.0 - w.cs) * 0.5, 1.0 + w.alpha, -2.0 * w.cs, 1.0 - w.alpha);
    }

    void setHighPass(double sr, double f, double q) noexcept
    {
        const auto w = prep(sr, f, q);
        set((1.0 + w.cs) * 0.5, -(1.0 + w.cs), (1.0 + w.cs) * 0.5, 1.0 + w.alpha, -2.0 * w.cs, 1.0 - w.alpha);
    }

    void setPeaking(double sr, double f, double q, double gainDb) noexcept
    {
        const auto w   = prep(sr, f, q);
        const double A = std::pow(10.0, gainDb / 40.0);
        set(1.0 + w.alpha * A, -2.0 * w.cs, 1.0 - w.alpha * A, 1.0 + w.alpha / A, -2.0 * w.cs, 1.0 - w.alpha / A);
    }

    void setNotch(double sr, double f, double q) noexcept
    {
        const auto w = prep(sr, f, q);
        set(1.0, -2.0 * w.cs, 1.0, 1.0 + w.alpha, -2.0 * w.cs, 1.0 - w.alpha);
    }

    void setBandPass(double sr, double f, double q) noexcept
    {
        const auto w = prep(sr, f, q);
        set(w.alpha, 0.0, -w.alpha, 1.0 + w.alpha, -2.0 * w.cs, 1.0 - w.alpha);
    }

    void setLowShelf(double sr, double f, double q, double gainDb) noexcept
    {
        const auto w   = prep(sr, f, q);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double t = 2.0 * std::sqrt(A) * w.alpha;
        set(A * ((A + 1.0) - (A - 1.0) * w.cs + t),
            2.0 * A * ((A - 1.0) - (A + 1.0) * w.cs),
            A * ((A + 1.0) - (A - 1.0) * w.cs - t),
            (A + 1.0) + (A - 1.0) * w.cs + t,
            -2.0 * ((A - 1.0) + (A + 1.0) * w.cs),
            (A + 1.0) + (A - 1.0) * w.cs - t);
    }

    void setHighShelf(double sr, double f, double q, double gainDb) noexcept
    {
        const auto w   = prep(sr, f, q);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double t = 2.0 * std::sqrt(A) * w.alpha;
        set(A * ((A + 1.0) + (A - 1.0) * w.cs + t),
            -2.0 * A * ((A - 1.0) + (A + 1.0) * w.cs),
            A * ((A + 1.0) + (A - 1.0) * w.cs - t),
            (A + 1.0) - (A - 1.0) * w.cs + t,
            2.0 * ((A - 1.0) - (A + 1.0) * w.cs),
            (A + 1.0) - (A - 1.0) * w.cs - t);
    }

private:
    struct W
    {
        double cs;
        double alpha;
    };

    static W prep(double sr, double f, double q) noexcept
    {
        const double fc = std::clamp(f, 5.0, sr * 0.45);
        const double w0 = 2.0 * std::numbers::pi * fc / sr;
        return { std::cos(w0), std::sin(w0) / (2.0 * std::max(0.05, q)) };
    }

    void set(double nb0, double nb1, double nb2, double a0, double na1, double na2) noexcept
    {
        const double inv = 1.0 / a0;
        b0               = static_cast<float>(nb0 * inv);
        b1               = static_cast<float>(nb1 * inv);
        b2               = static_cast<float>(nb2 * inv);
        a1               = static_cast<float>(na1 * inv);
        a2               = static_cast<float>(na2 * inv);
    }
};

} // namespace BossBD2Sim::DSP
