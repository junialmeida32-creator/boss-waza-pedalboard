#include "ExtraPedalParts.h"
#include "FxCatalog.h"
#include "SpliceShifter.h"

namespace BossBD2Sim::DSP
{

using namespace parts;

namespace
{

/** Modulation pedals: one LFO speed law, 0.05 to 12 Hz. */
inline float lfoHz(float knob) noexcept { return 0.05f * std::pow(240.0f, knob); }

/** BF-3: short delay swept in octaves, with regeneration. Ultra adds a second pass; Gate/Pan chops it. */
class BF3Engine final : public ExtraPedal
{
    void prepareEngine() override
    {
        for (auto& row : ring)
            for (auto& r : row)
                r.prepare(sr, 0.026);
        for (auto& f : lowCut)
        {
            f.prepare(sr);
            f.setCutoff(120.0f);
        }
    }
    void resetEngine() override
    {
        for (auto& row : ring)
            for (auto& r : row)
                r.reset();
        for (auto& f : lowCut)
            f.reset();
        fb   = {};
        lfo.phase = 0.0f;
        gate = { 1.0f, 1.0f };
    }
    void update() override
    {
        const int mode = choice(4);
        ultra += ((mode == 1 ? 1.0f : 0.0f) - ultra) * 0.05f;
        chop  += ((mode == 2 ? 1.0f : 0.0f) - chop) * 0.05f;
        inc    = lfoHz(p(0)) / static_cast<float>(sr);
        centre = 0.0004f * std::pow(16.0f, 1.0f - p(2)) * static_cast<float>(sr); // 0.4 .. 6.4 ms
        octaves = 1.7f * p(1);
        res     = (0.9f + 0.05f * ultra) * std::pow(p(3), 0.7f);
        lag     = 1.0f - std::exp(-1.0f / static_cast<float>(0.002 * sr));
        out     = 1.0f / std::sqrt(1.0f + 0.9f / (1.0f - 0.72f * res * res));
    }
    void render(float* const* d, int numCh, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            const float ph = lfo.step(inc);
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c    = static_cast<std::size_t>(ch);
                const float m   = Lfo::tri(ph + 0.12f * static_cast<float>(ch));
                const float del = std::clamp(centre * std::pow(2.0f, octaves * m), 4.0f, static_cast<float>(sr) * 0.022f);
                const float x   = d[ch][i];
                ring[0][c].write(x + std::tanh(res * fb[c]));
                const float a = ring[0][c].read(del);
                fb[c]         = lowCut[c].processHighPass(a);
                ring[1][c].write(a);
                const float b   = ring[1][c].read(del * 0.61f);
                const float wet = a - 0.8f * ultra * b;

                const float side = ch == 0 ? 0.0f : 0.5f;
                const float open = Lfo::sine(ph * 8.0f + side) > 0.0f ? 1.0f : 0.0f;
                gate[c] += (open - gate[c]) * lag;
                const float g = 1.0f + chop * (1.35f * gate[c] - 1.0f);
                d[ch][i]      = out * (x + wet) * g;
            }
        }
    }
    std::array<std::array<DelayRing, 2>, 2> ring;
    std::array<OnePoleTPT, 2> lowCut;
    std::array<float, 2> fb {}, gate {};
    Lfo lfo;
    float ultra = 0.0f, chop = 0.0f, inc = 0.0f, centre = 100.0f, octaves = 1.0f, res = 0.5f, lag = 0.1f, out = 0.7f;
};

/** PH-3: 4 to 12 all-pass stages; Rise and Fall sweep forever in one direction; Step jumps. */
class PH3Engine final : public ExtraPedal
{
    static constexpr int kNotches = 5;
    void prepareEngine() override {}
    void resetEngine() override
    {
        for (auto& row : ap)
            row.fill(0.0f);
        for (auto& row : dips)
            for (auto& f : row)
                f.reset();
        fb = {};
        held = 0.0f;
        lfo.phase = 0.0f;
    }
    void update() override
    {
        const int mode = choice(3);
        static constexpr int kStages[7] = { 4, 8, 10, 12, 4, 4, 8 };
        stages  = kStages[std::clamp(mode, 0, 6)];
        endless = mode == 4 || mode == 5;
        step    = mode == 6;
        const float srF = static_cast<float>(sr);
        inc     = lfoHz(p(0)) * (endless ? 0.35f : step ? 4.0f : 1.0f) / srF;
        res     = 0.88f * p(2);
        out     = 1.0f / std::sqrt(0.5f + 0.5f / (1.0f - 0.75f * res * res)) * 0.76f;
        const float moved = lfo.phase;
        if (endless)
        {
            endlessGain = dbToGain(1.0f + 9.5f * p(1)); // the dips take most of the level away
            // Dips that fade in at one end of the range and out at the other.
            for (int k = 0; k < kNotches; ++k)
            {
                float t = moved + static_cast<float>(k) / kNotches;
                t -= std::floor(t);
                const float pos = mode == 5 ? t : 1.0f - t;
                const double at = std::min(120.0 * std::pow(50.0, static_cast<double>(pos)), sr * 0.42);
                const double w  = std::sin(std::numbers::pi * static_cast<double>(t));
                for (std::size_t c = 0; c < 2; ++c)
                {
                    dips[c][static_cast<std::size_t>(k)].setPeaking(sr, at * (c == 0 ? 1.0 : 1.12), 1.1, -26.0 * p(1) * w * w);
                    peaks[c][static_cast<std::size_t>(k)].setPeaking(sr, std::min(at * 1.45, sr * 0.44), 3.0, 11.0 * p(2) * w * w);
                }
            }
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float pi = std::numbers::pi_v<float>;
        for (int i = 0; i < n; ++i)
        {
            const float before = lfo.phase;
            const float ph     = lfo.step(inc);
            if (ph < before)
                held = random.nextFloat() * 2.0f - 1.0f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c  = static_cast<std::size_t>(ch);
                const float x = d[ch][i];
                if (endless)
                {
                    float y = x;
                    for (std::size_t k = 0; k < kNotches; ++k)
                        y = peaks[c][k].process(dips[c][k].process(y));
                    d[ch][i] = endlessGain * y;
                    continue;
                }
                if ((i & 7) == 0)
                {
                    const float m    = step ? held : Lfo::tri(ph + 0.08f * static_cast<float>(ch));
                    const float goal = 620.0f * std::pow(2.0f, 2.1f * p(1) * m);
                    hz[c] += (goal - hz[c]) * (step ? 0.03f : 0.3f);
                    const float t = std::tan(pi * std::min(hz[c], static_cast<float>(sr) * 0.4f) / static_cast<float>(sr));
                    coef[c]       = (t - 1.0f) / (t + 1.0f);
                }
                float y = x + std::tanh(res * fb[c]);
                for (int s = 0; s < stages; ++s)
                {
                    auto& z       = ap[c][static_cast<std::size_t>(s)];
                    const float o = coef[c] * y + z;
                    z             = y - coef[c] * o;
                    y             = o;
                }
                fb[c]    = y;
                d[ch][i] = out * (x + y);
            }
        }
    }
    std::array<std::array<float, 12>, 2> ap {};
    std::array<std::array<Biquad, kNotches>, 2> dips, peaks;
    std::array<float, 2> fb {}, coef {}, hz { 600.0f, 600.0f };
    juce::Random random { 17 };
    Lfo lfo;
    int stages = 4;
    bool endless = false, step = false;
    float held = 0.0f, inc = 0.0f, res = 0.3f, out = 0.7f, endlessGain = 1.0f;
};

/** FZ-2: full-wave pair (octave up) into diodes; Fuzz II cuts the mids; Boost is clean gain. */
class FZ2Engine final : public DrivePedal
{
public:
    FZ2Engine() : DrivePedal(3, 0, 8) {}

private:
    [[nodiscard]] int curveOffset() const noexcept override { return mode; }
    void prepareCircuit() override
    {
        setPole(osr, 70.0f, inHp);
        setPole(osr, 60.0f, midHp);
        setPole(osr, 6500.0f, clipLp);
        for (std::size_t i = 0; i < 2; ++i)
            scoop[i].setPeaking(sr, 900.0, 0.55, -17.0);
    }
    void resetCircuit() override { resetAll(inHp, midHp, clipLp, scoop, lowS, highS); }
    void update() override
    {
        mode = std::clamp(choice(4), 0, 2);
        gain = mode == 2 ? dbToGain(25.0f * p(3)) : dbToGain(12.0f + 34.0f * p(3));
        for (std::size_t i = 0; i < 2; ++i)
        {
            lowS[i].setLowShelf(sr, 140.0, 0.75, -14.0 + 28.0 * p(1));
            highS[i].setHighShelf(sr, 2400.0, 0.7, -14.0 + 28.0 * p(2));
        }
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i  = static_cast<std::size_t>(c);
        const float x = gain * inHp[i].processHighPass(v);
        if (mode == 2)
            return diode(x, 4.3f);
        const float drv  = diode(x, 1.6f);
        const float full = 0.62f * std::abs(drv) + 0.38f * drv; // the two transistors do not match perfectly
        return clipLp[i].processLowPass(diodeAsym(5.0f * midHp[i].processHighPass(full), 0.42f, 0.36f));
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i  = static_cast<std::size_t>(c);
        const float s = scoop[i].process(v);
        return highS[i].process(lowS[i].process(mode == 1 ? s : v));
    }
    Poles inHp, midHp, clipLp;
    Quads scoop, lowS, highS;
    float gain = 10.0f;
    int mode   = 0;
};

/** DD-8, eight of its modes. TIME runs from 20 ms to 2 s. */
class DD8Engine final : public ExtraPedal
{
    enum Mode { Standard, Analog, Tape, Warm, Reverse, PlusReverb, Shimmer, Modulated };
    void prepareEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            ring[c].prepare(sr, 4.1); // reverse reads up to twice the time
            up[c].prepare(sr);
            lp[c].prepare(sr);
            hp[c].prepare(sr);
            hp[c].setCutoff(70.0f);
        }
        room.prepare(sr);
    }
    void resetEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            ring[c].reset();
            up[c].reset();
            up[c].setRatio(2.0f);
            lp[c].reset();
            hp[c].reset();
        }
        room.reset();
        head = next = goal();
        fade = 0.0f;
        lfo.phase = rev = 0.0f;
    }
    [[nodiscard]] float goal() const noexcept
    {
        return 0.02f * std::pow(100.0f, target[2]) * static_cast<float>(sr);
    }
    void update() override
    {
        mode = std::clamp(choice(3), 0, 7);
        static constexpr float kCut[8] = { 11000.0f, 2600.0f, 3800.0f, 5200.0f, 9000.0f, 8000.0f, 7000.0f, 7000.0f };
        for (auto& f : lp)
            f.setCutoff(std::min(kCut[mode], static_cast<float>(sr) * 0.42f));
        level    = 2.0f * std::pow(p(0), 1.3f) * 0.62f;
        feedback = 1.02f * p(1);
        inc      = (mode == Tape ? 0.9f : 0.55f) / static_cast<float>(sr);
        wobble   = (mode == Modulated ? 0.0016f : mode == Tape ? 0.0005f : mode == Analog ? 0.00015f : 0.0f) * static_cast<float>(sr);
        const float wetRoom = mode == Shimmer ? 0.34f : 0.22f;
        room.set(mode == Shimmer ? 0.88f : 0.72f, 0.35f, wetRoom);
        const float g = goal();
        if (mode == Tape || mode == Analog)
        {
            head += (g - head) * 0.004f; // the pitch bends while the time moves
            next = head;
            fade = 0.0f;
        }
        else if (fade <= 0.0f && std::abs(g - head) > 1.0f)
        {
            next = g;
            fade = 1.0f;
        }
        fadeStep = 1.0f / static_cast<float>(0.03 * sr);
    }
    void render(float* const* d, int numCh, int n) override
    {
        float wetL[kStep], wetR[kStep];
        float* wet[2] = { wetL, wetR };
        for (int i = 0; i < n; ++i)
        {
            const float mod = wobble * (Lfo::sine(lfo.step(inc)) + (mode == Tape ? 0.3f * Lfo::sine(lfo.phase * 7.0f) : 0.0f));
            if (fade > 0.0f)
            {
                fade -= fadeStep;
                if (fade <= 0.0f)
                    head = next;
            }
            rev += 1.0f / std::max(1.0f, head);
            rev -= std::floor(rev);
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                float y;
                if (mode == Reverse)
                {
                    // Two backwards windows, half a length apart.
                    const float ph2 = rev >= 0.5f ? rev - 0.5f : rev + 0.5f;
                    const float w1  = std::sin(std::numbers::pi_v<float> * rev);
                    const float w2  = std::sin(std::numbers::pi_v<float> * ph2);
                    y = w1 * ring[c].read(2.0f * rev * head + 2.0f) + w2 * ring[c].read(2.0f * ph2 * head + 2.0f);
                }
                else
                {
                    const float m = ch == 0 ? mod : -mod * (mode == Modulated ? 1.0f : -1.0f);
                    y = ring[c].read(head + m);
                    if (fade > 0.0f)
                        y = y * fade + (1.0f - fade) * ring[c].read(next + m);
                }
                y = hp[c].processHighPass(lp[c].processLowPass(y));
                if (mode == Analog || mode == Tape)
                    y = 0.7f * std::tanh(y / 0.7f);
                float back = y;
                if (mode == Shimmer)
                {
                    const float oct = up[c].process(y);
                    back = 0.45f * y + 0.6f * oct;
                    y    = 0.6f * y + 0.6f * oct;
                }
                ring[c].write(d[ch][i] + std::tanh(feedback * back));
                wet[ch][i] = y * level;
            }
        }
        if (mode == PlusReverb || mode == Shimmer)
            room.run(wet, numCh, n);
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
                d[ch][i] += wet[ch][i];
    }
    std::array<DelayRing, 2> ring;
    std::array<SpliceShifter, 2> up;
    std::array<OnePoleTPT, 2> lp, hp;
    Ambience room;
    Lfo lfo;
    int mode = 0;
    float head = 1000.0f, next = 1000.0f, fade = 0.0f, fadeStep = 0.001f, rev = 0.0f;
    float level = 0.5f, feedback = 0.3f, inc = 0.0f, wobble = 0.0f;
};

/** RE-2: three playback heads on one tape, wow and flutter, tape saturation and a spring tank. */
class RE2Engine final : public ExtraPedal
{
    void prepareEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            tape[c].prepare(sr, 1.1);
            for (std::size_t s = 0; s < kSprings; ++s)
                coil[c][s].prepare(sr, 0.004);
            lp[c].prepare(sr);
            lp[c].setCutoff(4200.0f);
            hp[c].prepare(sr);
            hp[c].setCutoff(130.0f);
            splitter[c].prepare(sr);
            splitter[c].setCutoff(700.0f);
        }
        tank.prepare(sr);
    }
    void resetEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            tape[c].reset();
            for (auto& s : coil[c])
                s.reset();
            lp[c].reset();
            hp[c].reset();
            splitter[c].reset();
        }
        tank.reset();
        time = goal();
        for (std::size_t h = 0; h < 3; ++h)
            on[h] = heads(static_cast<int>(h)) ? 1.0f : 0.0f;
        wow.phase = drift.phase = flutter.phase = 0.0f;
    }
    [[nodiscard]] float goal() const noexcept // first head: 354 ms down to 138 ms
    {
        return 0.354f * std::pow(0.39f, target[0]) * static_cast<float>(sr);
    }
    [[nodiscard]] bool heads(int h) const noexcept
    {
        // Modes 1-4 echo only, 5-11 with reverb, as on the tape machine.
        static constexpr int kMask[11] = { 1, 2, 4, 6, 1, 2, 4, 3, 6, 5, 7 };
        return (kMask[std::clamp(choice(6), 0, 10)] >> h & 1) != 0;
    }
    void update() override
    {
        time += (goal() - time) * 0.0045f; // the motor takes a moment
        count = 0.0f;
        for (std::size_t h = 0; h < 3; ++h)
        {
            on[h] += ((heads(static_cast<int>(h)) ? 1.0f : 0.0f) - on[h]) * 0.05f;
            count += on[h];
        }
        spring += ((choice(6) >= 4 ? 1.0f : 0.0f) - spring) * 0.05f;
        const float srF = static_cast<float>(sr);
        depth    = p(1) * p(1) * 0.0035f * srF;
        feedback = 1.12f * p(2);
        echo     = 1.25f * std::pow(p(4), 1.2f);
        const float db = -12.0f + 24.0f * p(3);
        gLo = dbToGain(-0.45f * db);
        gHi = dbToGain(0.55f * db);
        tank.set(0.74f, 0.62f, 0.55f * p(5) * spring);
        incW = 0.63f / srF;
        incD = 1.9f / srF;
        incF = 8.3f / srF;
    }
    void render(float* const* d, int numCh, int n) override
    {
        float wetL[kStep], wetR[kStep];
        float* wet[2] = { wetL, wetR };
        for (int i = 0; i < n; ++i)
        {
            const float m = depth * (0.65f * Lfo::sine(wow.step(incW)) + 0.25f * Lfo::sine(drift.step(incD)) + 0.06f * Lfo::sine(flutter.step(incF)));
            const float share = 1.0f / std::sqrt(std::max(1.0f, count));
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                const float t = time + m;
                const float y = share * (on[0] * tape[c].read(t) + on[1] * tape[c].read(1.88f * t) + on[2] * tape[c].read(2.72f * t));
                const float played = hp[c].processHighPass(lp[c].processLowPass(y));
                tape[c].write(0.75f * std::tanh((d[ch][i] + feedback * played) / 0.75f));
                float lo, hi;
                splitter[c].processSplit(played, lo, hi);
                wet[ch][i] = echo * (lo * gLo + hi * gHi);

                // A few short all-passes give the reverb the drip of a spring.
                float s = d[ch][i];
                for (std::size_t k = 0; k < kSprings; ++k)
                {
                    const float z = coil[c][k].read(static_cast<float>(sr) * (0.0007f + 0.00041f * static_cast<float>(k)));
                    const float o = z - 0.62f * s;
                    coil[c][k].write(s + 0.62f * o);
                    s = o;
                }
                springIn[c][static_cast<std::size_t>(i)] = s;
            }
        }
        float* tankIn[2] = { springIn[0].data(), springIn[1].data() };
        std::array<std::array<float, kStep>, 2> before = springIn;
        tank.run(tankIn, numCh, n);
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const auto c = static_cast<std::size_t>(ch);
                const auto s = static_cast<std::size_t>(i);
                d[ch][i] += wet[ch][i] + springIn[c][s] - before[c][s];
            }
    }
    static constexpr std::size_t kSprings = 6;
    std::array<DelayRing, 2> tape;
    std::array<std::array<DelayRing, kSprings>, 2> coil;
    std::array<OnePoleTPT, 2> lp, hp, splitter;
    std::array<std::array<float, kStep>, 2> springIn {};
    Ambience tank;
    Lfo wow, drift, flutter;
    std::array<float, 3> on {};
    float time = 5000.0f, count = 1.0f, spring = 0.0f, depth = 0.0f, feedback = 0.4f, echo = 0.5f;
    float gLo = 1.0f, gHi = 1.0f, incW = 0.0f, incD = 0.0f, incF = 0.0f;
};

} // namespace

std::unique_ptr<ExtraPedal> createTimeModPedal(PedalID id)
{
    if (id == PedalID::BF3) return std::make_unique<BF3Engine>();
    if (id == PedalID::PH3) return std::make_unique<PH3Engine>();
    if (id == PedalID::FZ2) return std::make_unique<FZ2Engine>();
    if (id == PedalID::DD8) return std::make_unique<DD8Engine>();
    if (id == PedalID::RE2) return std::make_unique<RE2Engine>();
    return nullptr;
}

} // namespace BossBD2Sim::DSP
