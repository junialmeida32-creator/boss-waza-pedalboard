#pragma once

#include "Amp/AmpDsp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * One-channel pitch shifter for a ratio that never stops moving (expression pedal).
 *
 * A single read head follows the input at the wanted speed. Only when it is about to run out of
 * signal does it jump, to the place 3 to 22 ms away where the waveform looks most like the one being
 * played, with a short crossfade. Notes and chords therefore keep their phase, without the constant
 * tremble of overlapping fixed grains.
 */
class SpliceShifter
{
public:
    void prepare(double sampleRate)
    {
        sr     = sampleRate;
        size   = 1;
        while (size < static_cast<int>(sr * 0.12))
            size *= 2;
        mask   = size - 1;
        stride = std::max(1, static_cast<int>(sr / 12000.0));
        jMin   = static_cast<int>(sr * 0.003);
        jMax   = static_cast<int>(sr * 0.022);
        window = static_cast<int>(sr * 0.010);
        maxFade = static_cast<float>(sr * 0.006);
        guide.setLowPass(sr, 2200.0, 0.6);
        ring.assign(static_cast<std::size_t>(size), 0.0f);
        low.assign(static_cast<std::size_t>(size), 0.0f);
        lastRatio = -1.0f;
        reset();
    }

    void reset() noexcept
    {
        std::fill(ring.begin(), ring.end(), 0.0f);
        std::fill(low.begin(), low.end(), 0.0f);
        write = 0;
        delay = oldDelay = static_cast<float>(jMax) * 0.5f;
        fadeLeft = 0.0f;
        guide.reset();
        for (auto& f : aa)
            f.reset();
    }

    /** Coefficients that follow the ratio; call every few samples. */
    void setRatio(float r) noexcept
    {
        ratio = r;
        if (std::abs(r - lastRatio) < 1.0e-4f)
            return;
        lastRatio = r;
        const double hz = std::min(0.45 * sr, 0.46 * sr / std::max(1.0f, r));
        aa[0].setLowPass(sr, hz, 0.541);
        aa[1].setLowPass(sr, hz, 1.307);
    }

    [[nodiscard]] float process(float x) noexcept
    {
        if (ratio > 1.02f)
            x = aa[1].process(aa[0].process(x));
        write = (write + 1) & mask;
        ring[static_cast<std::size_t>(write)] = x;
        low[static_cast<std::size_t>(write)]  = guide.process(x);

        const float drift = 1.0f - ratio;
        delay += drift;
        const float speed = std::abs(drift);
        if (fadeLeft <= 0.0f && speed > 1.0e-5f)
        {
            const float fade = std::clamp(static_cast<float>(jMax) * 0.35f / speed, 24.0f, maxFade);
            if (drift < 0.0f && delay < kGuard + fade * speed)
                splice(1, fade, speed);
            else if (drift > 0.0f && delay > kGuard + static_cast<float>(jMax))
                splice(-1, fade, speed);
        }
        delay = std::clamp(delay, kGuard, static_cast<float>(size) * 0.5f);

        float y = read(delay);
        if (fadeLeft > 0.0f)
        {
            oldDelay = std::clamp(oldDelay + drift, kGuard, static_cast<float>(size) * 0.5f);
            const float a = fadeLeft / fadeTotal; // old head
            const float b = 1.0f - a;
            y = (a * read(oldDelay) + b * y) / std::sqrt(a * a + b * b + 2.0f * a * b * likeness);
            fadeLeft -= 1.0f;
        }
        return y;
    }

private:
    static constexpr float kGuard = 4.0f;

    [[nodiscard]] float read(float d) const noexcept
    {
        const int whole = static_cast<int>(d);
        const float f   = 1.0f - (d - static_cast<float>(whole)); // towards the newer sample
        const int i     = write - whole - 1;
        const float y0 = tap(i - 1), y1 = tap(i), y2 = tap(i + 1), y3 = tap(i + 2);
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }
    [[nodiscard]] float tap(int i) const noexcept { return ring[static_cast<std::size_t>(i & mask)]; }

    /** direction +1: jump back in time (pitch up); -1: jump forward (pitch down). */
    void splice(int direction, float fade, float speed) noexcept
    {
        const int here = write - static_cast<int>(delay);
        const int end  = here + (direction > 0 ? std::min(static_cast<int>(delay) - 2, window / 2) : 0);
        const int low0 = std::max(jMin, static_cast<int>(fade * speed * 1.3f));
        const int top  = direction > 0 ? jMax : std::min(jMax, static_cast<int>(delay - kGuard));

        auto score = [&](int jump) noexcept
        {
            float xy = 0.0f, yy = 1.0e-9f;
            for (int k = 0; k < window; k += stride)
            {
                const float a = low[static_cast<std::size_t>((end - k) & mask)];
                const float b = low[static_cast<std::size_t>((end - k - direction * jump) & mask)];
                xy += a * b;
                yy += b * b;
            }
            return xy / std::sqrt(yy);
        };
        int best = std::min(low0, top);
        float bestScore = -1.0e9f;
        for (int j = best; j <= top; j += stride)
            if (const float s = score(j); s > bestScore)
            {
                bestScore = s;
                best      = j;
            }
        const int centre = best;
        for (int j = std::max(1, centre - stride + 1); j < std::min(top, centre + stride); ++j)
            if (const float s = score(j); s > bestScore)
            {
                bestScore = s;
                best      = j;
            }

        float xx = 1.0e-9f;
        for (int k = 0; k < window; k += stride)
        {
            const float a = low[static_cast<std::size_t>((end - k) & mask)];
            xx += a * a;
        }
        likeness  = std::clamp(bestScore / std::sqrt(xx), 0.0f, 1.0f);
        oldDelay  = delay;
        delay    += static_cast<float>(direction * best);
        fadeTotal = fadeLeft = fade;
    }

    double sr = 48000.0;
    int size = 0, mask = 0, stride = 4, jMin = 144, jMax = 1056, window = 480, write = 0;
    float ratio = 1.0f, lastRatio = -1.0f, delay = 0.0f, oldDelay = 0.0f;
    float fadeLeft = 0.0f, fadeTotal = 1.0f, maxFade = 288.0f, likeness = 0.0f;
    std::vector<float> ring, low;
    Biquad guide;
    std::array<Biquad, 2> aa;
};

} // namespace BossBD2Sim::DSP
