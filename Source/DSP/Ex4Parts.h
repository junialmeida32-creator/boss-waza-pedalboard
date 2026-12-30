#pragma once

#include "ExtraPedalParts.h"
#include "FxCatalog.h"
#include "SpliceShifter.h"

#include <initializer_list>

/** What the effects of the EX-4's blocks have in common. */
namespace BossBD2Sim::DSP::ex4
{

using namespace parts;

/** The key and the tempo of the memory reach every engine in these two parameters. */
inline constexpr int kKeyParam = 20, kBpmParam = 21;

/** An effect of a block: an ExtraPedal that starts from known neutral values. */
class MiniFx : public ExtraPedal
{
protected:
    explicit MiniFx(std::initializer_list<float> neutral)
    {
        int i = 0;
        for (const float v : neutral)
            setParam(i++, v);
        setParam(kBpmParam, 120.0f);
    }
    /** VOLUME of the small effects: noon is unity. */
    [[nodiscard]] float level(int i) const noexcept { return levelGain(p(i)); }
    /** DIRECT mixes the untouched signal in: noon is unity. */
    [[nodiscard]] float direct(int i) const noexcept { return 2.0f * p(i); }
    [[nodiscard]] float srF() const noexcept { return static_cast<float>(sr); }
    /** One-pole coefficient for a time constant in seconds. */
    [[nodiscard]] float pole(float seconds) const noexcept { return 1.0f - std::exp(-1.0f / (std::max(1.0e-5f, seconds) * srF())); }
};

/** Zero-delay state variable filter, one channel. */
struct Svf
{
    void set(double rate, float hz, float q) noexcept
    {
        const float g = std::tan(std::numbers::pi_v<float> * std::min(hz, static_cast<float>(rate) * 0.42f) / static_cast<float>(rate));
        k  = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void process(float x, float& bp, float& lp) noexcept
    {
        const float v3 = x - s2;
        bp = a1 * s1 + a2 * v3;
        lp = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * bp - s1;
        s2 = 2.0f * lp - s2;
    }
    void reset() noexcept { s1 = s2 = 0.0f; }
    float k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f, s1 = 0.0f, s2 = 0.0f;
};

/** Finds the note of a single string: normalised autocorrelation of a low-passed copy at about 12 kHz. */
class PitchTracker
{
public:
    void prepare(double rate)
    {
        step = std::max(1, static_cast<int>(rate / 11000.0));
        low  = static_cast<float>(rate) / static_cast<float>(step);
        lp[0].setLowPass(rate, 1100.0, 0.541);
        lp[1].setLowPass(rate, 1100.0, 1.307);
        hop    = std::max(16, static_cast<int>(low * 0.006f));
        window = static_cast<int>(low * 0.026f);
        maxLag = std::min(kSize - window - 2, static_cast<int>(low / 38.0f));
        minLag = std::max(4, static_cast<int>(low / 1250.0f));
        reset();
    }
    void reset() noexcept
    {
        for (auto& f : lp)
            f.reset();
        ring.fill(0.0f);
        write = count = since = 0;
        env = hz = clarity = 0.0f;
    }
    /** Feed one sample; true when a new estimate is ready. */
    bool push(float x) noexcept
    {
        x = lp[1].process(lp[0].process(x));
        env += (std::abs(x) - env) * (std::abs(x) > env ? 0.02f : 0.0004f);
        if (++count < step)
            return false;
        count = 0;
        write = (write + 1) & (kSize - 1);
        ring[static_cast<std::size_t>(write)] = x;
        if (++since < hop)
            return false;
        since = 0;
        find();
        return true;
    }
    [[nodiscard]] float frequency() const noexcept { return hz; }   // 0 = no clear note
    [[nodiscard]] float level() const noexcept { return env; }

private:
    static constexpr int kSize = 1024;
    [[nodiscard]] float at(int back) const noexcept { return ring[static_cast<std::size_t>((write - back) & (kSize - 1))]; }
    void find() noexcept
    {
        if (env < 0.0012f)
        {
            hz = 0.0f;
            return;
        }
        float energy = 1.0e-9f, other = 0.0f;
        for (int k = 0; k < window; ++k)
            energy += at(k) * at(k);
        for (int k = 0; k < window; ++k)
            other += at(k + minLag - 1) * at(k + minLag - 1);
        float best = 0.0f;
        for (int lag = minLag - 1; lag <= maxLag + 1; ++lag)
        {
            float sum = 0.0f;
            for (int k = 0; k < window; ++k)
                sum += at(k) * at(k + lag);
            const float n = 2.0f * sum / (energy + other + 1.0e-9f);
            score[static_cast<std::size_t>(lag)] = n;
            best = std::max(best, n);
            const float in = at(window + lag), out = at(lag);
            other += in * in - out * out;
        }
        // The shortest period that is nearly as good as the best one
        int pick = 0;
        for (int lag = minLag; lag <= maxLag && pick == 0; ++lag)
        {
            const auto i = static_cast<std::size_t>(lag);
            if (score[i] > 0.90f * best && score[i] >= score[i - 1] && score[i] > score[i + 1])
                pick = lag;
        }
        clarity = best;
        if (pick == 0 || best < 0.72f)
        {
            hz = 0.0f;
            return;
        }
        const auto i  = static_cast<std::size_t>(pick);
        const float a = score[i - 1], b = score[i], c = score[i + 1], d = a - 2.0f * b + c;
        hz = low / (static_cast<float>(pick) + (std::abs(d) > 1.0e-6f ? std::clamp(0.5f * (a - c) / d, -0.5f, 0.5f) : 0.0f));
    }
    std::array<Biquad, 2> lp;
    std::array<float, kSize> ring {}, score {};
    int step = 4, hop = 72, window = 312, maxLag = 315, minLag = 9, write = 0, count = 0, since = 0;
    float low = 12000.0f, env = 0.0f, hz = 0.0f, clarity = 0.0f;
};

/** Tells a new note from the one that is ringing. */
struct PickDetector
{
    void prepare(float rate) noexcept
    {
        a = 1.0f - std::exp(-1.0f / (0.002f * rate));
        b = 1.0f - std::exp(-1.0f / (0.045f * rate));
    }
    void reset() noexcept { fast = slow = 0.0f; open = false; }
    /** true once, on the sample where the note is recognised */
    bool process(float x, float threshold) noexcept
    {
        x = std::abs(x);
        fast += (x - fast) * a;
        slow += (x - slow) * b;
        const bool now = fast > threshold && fast > 1.8f * slow, fresh = now && !open;
        open = now || (open && fast > slow);
        return fresh;
    }
    float a = 0.01f, b = 0.001f, fast = 0.0f, slow = 0.0f;
    bool open = false;
};

/** The effects added to complete the original's list (EX4Extra.cpp), or nullptr for the others. */
[[nodiscard]] std::unique_ptr<ExtraPedal> createExtraFx(FxEngine e);

} // namespace BossBD2Sim::DSP::ex4
