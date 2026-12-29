#include "BossAC2.h"
#include "BossCE2w.h"
#include "BossCP1X.h"
#include "BossDC2w.h"
#include "BossDM2w.h"
#include "BossOC2.h"
#include "BossRT2.h"
#include "BossRV6.h"
#include "ExtraPedalParts.h"
#include "FxCatalog.h"
#include "SpliceShifter.h"

/**
 * EX-4: four free blocks. Each block owns one instance of every processor, made in prepare(), so
 * picking an effect on the audio thread only fades from one to the other.
 */
namespace BossBD2Sim::DSP
{

using namespace parts;

namespace
{

/** An effect of a block: an ExtraPedal that starts from known neutral values. */
class MiniFx : public ExtraPedal
{
protected:
    explicit MiniFx(std::initializer_list<float> neutral)
    {
        int i = 0;
        for (const float v : neutral)
            setParam(i++, v);
    }
    /** VOLUME of the small effects: noon is unity. */
    [[nodiscard]] float level(int i) const noexcept { return levelGain(p(i)); }
};

/** One of the older pedals inside a block. */
template <typename Pedal, typename Push>
class Wrapped final : public MiniFx
{
public:
    Wrapped(std::initializer_list<float> neutral, Push fn) : MiniFx(neutral), push(fn) {}

private:
    void prepareEngine() override
    {
        fx.setBypassed(false);
        fx.prepare(sr, kStep, channels);
    }
    void resetEngine() override
    {
        push(fx, target);
        fx.reset();
    }
    void update() override { push(fx, target); }
    void render(float* const* d, int numCh, int n) override
    {
        juce::AudioBuffer<float> b(d, numCh, n);
        fx.process(b);
    }
    Pedal fx;
    Push push;
};

template <typename Pedal, typename Push>
std::unique_ptr<ExtraPedal> wrap(std::initializer_list<float> neutral, Push push)
{
    return std::make_unique<Wrapped<Pedal, Push>>(neutral, push);
}

// ---------------------------------------------------------------------------------------------
/** The drives that have no pedal of their own: one circuit, different corners. */
struct DriveVoice
{
    float inHz, preHz, preQ, preDb; // before the clipper
    float gLoDb, gHiDb;             // DRIVE from 0 to 10
    float vPos, vNeg;               // clipping points in volts
    float second;                   // gain into a second clipper, 0 = none
    float clean;                    // clean signal mixed in
    float octave;                   // amount of full-wave rectification
    float toneLo, toneHi;           // TONE's low-pass range
    float postHz, postQ, postDb;    // after the clipper
    float splitHz;                  // lows under this stay clean, 0 = off
};

constexpr std::array<DriveVoice, kNumFxDriveVariants> kVoices {{
    { 60, 800, 0.7f, 6, 0, 22, 3.0f, 3.0f, 0, 0.3f, 0, 1500, 9000, 800, 0.7f, 4, 0 },          // mid boost
    { 25, 1000, 0.7f, 0, 0, 20, 4.2f, 4.2f, 0, 0, 0, 2500, 14000, 1000, 0.7f, 0, 0 },          // clean boost
    { 420, 2600, 0.6f, 5, 3, 28, 1.2f, 0.7f, 0, 0, 0, 2500, 12000, 2600, 0.7f, 2, 0 },         // treble boost
    { 50, 700, 0.6f, 2, 4, 32, 0.95f, 0.8f, 0, 0.35f, 0, 1200, 8000, 700, 0.7f, 0, 0 },        // natural
    { 60, 400, 0.6f, 3, 6, 36, 0.8f, 0.65f, 0, 0.25f, 0, 900, 5000, 350, 0.7f, 2, 0 },         // warm
    { 60, 1500, 0.6f, 3, 6, 42, 0.75f, 0.6f, 1.6f, 0.15f, 0, 1300, 9000, 500, 0.8f, -2, 0 },   // blues
    { 160, 900, 0.6f, 3, 8, 38, 0.62f, 1.1f, 0, 0.12f, 0, 1100, 5500, 800, 0.7f, 2, 0 },       // overdrive
    { 90, 1400, 0.6f, 2, 8, 34, 1.2f, 0.9f, 1.3f, 0.1f, 0, 1500, 7500, 2300, 0.8f, 2, 0 },     // crunch
    { 330, 720, 0.6f, 4, 12, 42, 0.62f, 0.62f, 0, 0.3f, 0, 800, 5200, 720, 0.7f, 3, 0 },       // screamer
    { 110, 900, 0.7f, 5, 14, 50, 0.7f, 0.55f, 2.0f, 0, 0, 1100, 6500, 900, 0.8f, 3, 0 },       // turbo
    { 95, 1000, 0.6f, 5, 4, 40, 0.42f, 0.42f, 0, 0.75f, 0, 1500, 9000, 1000, 0.6f, 2, 0 },     // centauro
    { 45, 350, 0.6f, 4, 14, 52, 0.65f, 0.6f, 2.0f, 0, 0, 900, 5500, 180, 0.8f, 3, 0 },         // fat
    { 120, 1100, 0.7f, 7, 16, 54, 0.7f, 0.55f, 2.4f, 0, 0, 1300, 7000, 1200, 0.8f, 3, 0 },     // lead
    { 60, 1100, 0.6f, 5, 16, 60, 0.6f, 0.6f, 0, 0, 0, 500, 9000, 1000, 0.7f, 0, 0 },           // rat
    { 100, 800, 0.6f, 3, 14, 50, 1.6f, 1.6f, 1.6f, 0, 0, 1300, 7500, 650, 0.7f, -4, 0 },       // guv
    { 80, 700, 0.6f, 2, 12, 46, 0.32f, 0.32f, 0, 0, 0, 1200, 7000, 700, 0.7f, 0, 0 },          // dist+
    { 100, 1600, 0.7f, 6, 18, 56, 0.65f, 0.6f, 3.0f, 0, 0, 1500, 8500, 650, 0.7f, -6, 0 },     // metal
    { 130, 1300, 0.8f, 8, 22, 60, 0.6f, 0.6f, 4.0f, 0, 0, 1800, 8500, 480, 0.8f, -9, 0 },      // metalcore
    { 80, 900, 0.6f, 3, 16, 50, 0.45f, 0.4f, 2.5f, 0, 0.7f, 900, 7000, 900, 0.6f, -5, 0 },     // octave fuzz
    { 40, 500, 0.6f, 0, 14, 50, 1.1f, 0.35f, 0, 0, 0, 900, 7000, 400, 0.7f, 2, 0 },            // 60s fuzz
    { 60, 1000, 0.6f, 2, 18, 54, 0.5f, 0.5f, 4.0f, 0, 0, 700, 5500, 1000, 0.6f, -9, 0 },       // muff
    { 30, 600, 0.6f, 3, 6, 40, 0.8f, 0.65f, 0, 0.45f, 0, 800, 5000, 90, 0.7f, 3, 0 },          // bass od
    { 30, 900, 0.7f, 5, 12, 50, 0.65f, 0.6f, 2.0f, 0.3f, 0, 900, 5500, 90, 0.7f, 3, 0 },       // bass ds
    { 25, 900, 0.6f, 2, 0, 34, 1.0f, 0.9f, 0, 0.7f, 0, 1200, 7000, 600, 0.6f, -5, 0 },         // bass di
    { 28, 1800, 0.6f, 5, 2, 42, 0.8f, 0.55f, 0, 0.3f, 0, 1300, 6500, 550, 0.6f, -7, 0 },       // bass driver
    { 30, 1500, 0.6f, 3, 10, 48, 0.6f, 0.55f, 0, 0, 0, 1500, 8000, 1500, 0.7f, 0, 420 },       // hi band
    { 30, 1200, 0.8f, 9, 20, 58, 0.6f, 0.6f, 3.0f, 0, 0, 1300, 7500, 600, 0.7f, -8, 110 },     // bass metal
    { 30, 600, 0.6f, 0, 16, 50, 0.7f, 0.35f, 2.0f, 0.15f, 0.25f, 800, 5000, 80, 0.7f, 4, 0 }   // bass fuzz
}};

/** 0 drive, 1 tone, 2 volume, 3 lows, 4 voice, 5 direct */
class DriveFx final : public DrivePedal
{
public:
    DriveFx() : DrivePedal(0, 2, 0)
    {
        for (int i = 0; i < 4; ++i)
            setParam(i, 0.5f);
    }

private:
    [[nodiscard]] const LoudnessCurve& curve() const noexcept override
    {
        return LoudnessTables::kFxDrive[static_cast<std::size_t>(voice)];
    }
    void prepareCircuit() override
    {
        setPole(osr, 8500.0f, clipLp);
        setPole(osr, 90.0f, midHp);
        setPole(osr, 40.0f, inHp, split);
        setPole(sr, 4000.0f, toneLp);
        tuned = -1;
    }
    void resetCircuit() override
    {
        resetAll(clipLp, midHp, inHp, split, toneLp, pre, post, lows);
        voice = std::clamp(choice(4), 0, kNumFxDriveVariants - 1);
    }
    void update() override
    {
        voice = std::clamp(choice(4), 0, kNumFxDriveVariants - 1);
        v     = kVoices[static_cast<std::size_t>(voice)];
        if (voice != tuned)
        {
            tuned = voice;
            for (std::size_t i = 0; i < 2; ++i)
            {
                inHp[i].setCutoff(v.inHz);
                split[i].setCutoff(std::max(1.0f, v.splitHz));
                pre[i].setPeaking(osr, v.preHz, v.preQ, v.preDb);
                post[i].setPeaking(sr, v.postHz, v.postQ, v.postDb);
            }
        }
        gain = dbToGain(v.gLoDb + (v.gHiDb - v.gLoDb) * p(0));
        for (std::size_t i = 0; i < 2; ++i)
        {
            toneLp[i].setCutoff(v.toneLo * std::pow(v.toneHi / v.toneLo, p(1)));
            lows[i].setLowShelf(sr, 130.0, 0.75, -12.0 + 24.0 * p(3));
        }
        bright = 0.35f * p(1);
        direct = 2.0f * p(5);
    }
    void render(float* const* d, int numCh, int n) override
    {
        float dry[2][kStep];
        for (int ch = 0; ch < numCh; ++ch)
            std::copy_n(d[ch], n, dry[ch]);
        DrivePedal::render(d, numCh, n);
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
                d[ch][i] += direct * dry[ch][i];
    }
    float clipStage(int c, float x) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        float in = inHp[i].processHighPass(x), low = 0.0f;
        if (v.splitHz > 0.0f)
        {
            float hi;
            split[i].processSplit(in, low, hi);
            in = hi;
        }
        float y = gain * pre[i].process(in);
        if (v.octave > 0.0f)
        {
            const float soft = diode(y, 1.6f);
            y = (1.0f - v.octave) * soft + v.octave * std::abs(soft);
            y = midHp[i].processHighPass(y) * 2.0f;
        }
        y = diodeAsym(y, v.vPos, v.vNeg);
        if (v.second > 0.0f)
            y = diode(v.second * (v.octave > 0.0f ? y : midHp[i].processHighPass(y)), v.vPos);
        return clipLp[i].processLowPass(y) + v.clean * in + 1.6f * low;
    }
    float toneStage(int c, float x) noexcept override
    {
        const auto i   = static_cast<std::size_t>(c);
        const float a  = lows[i].process(post[i].process(x));
        const float lp = toneLp[i].processLowPass(a);
        return lp + bright * (a - lp);
    }
    Poles clipLp, midHp, inHp, split, toneLp;
    Quads pre, post, lows;
    DriveVoice v = kVoices[0];
    int voice = 0, tuned = -1;
    float gain = 1.0f, bright = 0.2f, direct = 0.0f;
};

// ---------------------------------------------------------------------------------------------
class LimiterFx final : public MiniFx
{
public:
    LimiterFx() : MiniFx({ 0.5f, 0.4f, 0.5f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { env = 0.0f; }
    void update() override
    {
        thr    = dbToGain(-6.0f - 30.0f * p(0));
        rel    = std::exp(-1.0f / (0.03f * std::pow(20.0f, p(1)) * static_cast<float>(sr)));
        atk    = std::exp(-1.0f / (0.0008f * static_cast<float>(sr)));
        makeUp = dbToGain(12.0f * p(0) * p(0) - 2.0f) * level(2);
    }
    void render(float* const* d, int numCh, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            float a = std::abs(d[0][i]);
            if (numCh > 1)
                a = std::max(a, std::abs(d[1][i]));
            env = a + (env - a) * (a > env ? atk : rel);
            const float g = env > thr ? std::pow(thr / env, 0.95f) : 1.0f;
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= g * makeUp;
        }
    }
    float env = 0.0f, thr = 0.1f, rel = 0.999f, atk = 0.9f, makeUp = 1.0f;
};

class SlowGearFx final : public MiniFx
{
public:
    SlowGearFx() : MiniFx({ 0.5f, 0.4f, 0.5f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { fast = slow = gain = 0.0f; open = false; }
    void update() override
    {
        thr  = dbToGain(-24.0f - 32.0f * p(0));
        rise = 1.0f / (0.03f * std::pow(40.0f, p(1)) * static_cast<float>(sr));
        a    = 1.0f - std::exp(-1.0f / (0.002f * static_cast<float>(sr)));
        b    = 1.0f - std::exp(-1.0f / (0.045f * static_cast<float>(sr)));
        out  = 1.15f * level(2);
    }
    void render(float* const* d, int numCh, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            float x = std::abs(d[0][i]);
            if (numCh > 1)
                x = std::max(x, std::abs(d[1][i]));
            fast += (x - fast) * a;
            slow += (x - slow) * b;
            const bool picked = fast > thr && fast > 1.8f * slow;
            if (picked && !open)
                dip = true; // a new note starts from silence again
            open = picked || (open && fast > slow);
            if (dip)
            {
                gain -= gain * 0.004f + 0.0005f;
                if (gain <= 0.02f)
                    dip = false;
            }
            else
            {
                gain = std::min(1.0f, gain + rise);
            }
            const float g = std::max(0.0f, gain) * std::max(0.0f, gain) * out;
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= g;
        }
    }
    float fast = 0.0f, slow = 0.0f, gain = 0.0f, thr = 0.01f, rise = 0.0f, a = 0.0f, b = 0.0f, out = 1.0f;
    bool open = false, dip = false;
};

/** 0 voice 1 in semitones, 1 its volume, 2 direct, 3 voice 2, 4 its volume, 5 fine in cents */
class PitchFx final : public MiniFx
{
public:
    PitchFx() : MiniFx({ 0.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        for (auto& row : voice)
            for (auto& v : row)
                v.prepare(sr);
    }
    void resetEngine() override
    {
        for (auto& row : voice)
            for (auto& v : row)
                v.reset();
        tune();
    }
    void tune() noexcept
    {
        const float fine = target[5] * 0.01f;
        for (std::size_t c = 0; c < 2; ++c)
        {
            const float side = c == 0 ? fine : -fine;
            voice[0][c].setRatio(std::pow(2.0f, (std::round(target[0]) + side) / 12.0f));
            voice[1][c].setRatio(std::pow(2.0f, (std::round(target[3]) - side) / 12.0f));
        }
    }
    void update() override { tune(); }
    void render(float* const* d, int numCh, int n) override
    {
        const float g1 = 1.43f * p(1), g2 = 1.43f * p(4), dry = 1.43f * p(2);
        const float out = 1.0f / std::sqrt(std::max(1.0f, g1 * g1 + g2 * g2 + dry * dry));
        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[ch][i];
                d[ch][i] = out * (dry * x + g1 * voice[0][c].process(x) + g2 * voice[1][c].process(x));
            }
        }
    }
    std::array<std::array<SpliceShifter, 2>, 2> voice;
};

class ParaEqFx final : public MiniFx
{
public:
    ParaEqFx() : MiniFx({ 0.5f, 0.5f, 0.5f, 0.4f, 0.5f, 0.5f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override
    {
        for (auto& row : f)
            for (auto& q : row)
                q.reset();
    }
    void update() override
    {
        const double hz = 200.0 * std::pow(25.0, static_cast<double>(p(3)));
        const double q  = 3.5 * std::pow(0.12, static_cast<double>(p(4)));
        for (auto& row : f)
        {
            row[0].setLowShelf(sr, 110.0, 0.75, -18.0 + 36.0 * p(0));
            row[1].setPeaking(sr, hz, q, -18.0 + 36.0 * p(1));
            row[2].setHighShelf(sr, 3600.0, 0.7, -18.0 + 36.0 * p(2));
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float g = level(5);
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
            {
                auto& row = f[static_cast<std::size_t>(ch)];
                d[ch][i] = g * row[2].process(row[1].process(row[0].process(d[ch][i])));
            }
    }
    std::array<std::array<Biquad, 3>, 2> f;
};

class EnhancerFx final : public MiniFx
{
public:
    EnhancerFx() : MiniFx({ 0.4f, 0.5f, 0.5f }) {}

private:
    void prepareEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            lo[c].prepare(sr);
            lo[c].setCutoff(110.0f);
            hi[c].prepare(sr);
            hi[c].setCutoff(3200.0f);
            air[c].prepare(sr);
            air[c].setCutoff(4200.0f);
        }
    }
    void resetEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            lo[c].reset();
            hi[c].reset();
            air[c].reset();
        }
    }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        const float g = level(2) / (1.0f + 0.35f * p(0)), low = 0.9f * p(0), high = 1.6f * p(1);
        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[ch][i];
                const float h = hi[c].processHighPass(x);
                const float harm = air[c].processHighPass(std::tanh(6.0f * h + 0.6f) - 0.537f);
                d[ch][i] = g * (x + low * lo[c].processLowPass(x) + high * (0.5f * h + 0.12f * harm));
            }
        }
    }
    std::array<OnePoleTPT, 2> lo, hi, air;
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

/** 0 sens/depth, 1 frequency, 2 resonance, 3 release or speed, 4 down, 5 direct, 6 touch/auto/low-pass */
class SweepWahFx final : public MiniFx
{
public:
    SweepWahFx() : MiniFx({ 0.5f, 0.3f, 0.5f, 0.4f, 0.0f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override
    {
        env = 0.0f;
        lfo.phase = 0.0f;
        for (auto& f : svf)
            f.reset();
    }
    void update() override
    {
        kind = choice(6);
        down = choice(4) == 1;
        q    = 1.2f * std::pow(9.0f, p(2));
        base = 180.0f * std::pow(9.0f, p(1));
        atk  = 1.0f - std::exp(-1.0f / (0.006f * static_cast<float>(sr)));
        rel  = 1.0f - std::exp(-1.0f / (0.05f * std::pow(16.0f, p(3)) * static_cast<float>(sr)));
        inc  = 0.15f * std::pow(60.0f, p(3)) / static_cast<float>(sr);
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float sens = 2.0f * std::pow(18.0f, p(0));
        const float direct = 2.0f * p(5);
        for (int i = 0; i < n; ++i)
        {
            float a = std::abs(d[0][i]);
            if (numCh > 1)
                a = std::max(a, std::abs(d[1][i]));
            env += (a - env) * (a > env ? atk : rel);
            const float ph = lfo.step(inc);
            if ((i & 7) == 0)
            {
                float m = kind == 1 ? p(0) * (0.5f + 0.5f * Lfo::sine(ph)) : 1.0f - std::exp(-sens * env);
                if (down)
                    m = 0.8f - m;
                const float hz = std::clamp(base * std::pow(2.0f, 3.2f * m), 90.0f, 7000.0f);
                for (auto& f : svf)
                    f.set(sr, hz, q);
            }
            for (int ch = 0; ch < numCh; ++ch)
            {
                float bp, lp;
                const float x = d[ch][i];
                auto& f = svf[static_cast<std::size_t>(ch)];
                f.process(x, bp, lp);
                const float y = kind == 2 ? 1.5f * std::tanh((lp + 0.5f * f.k * bp) / 1.5f) : 1.65f * bp * std::sqrt(f.k);
                d[ch][i] = 1.5f * std::tanh(y / 1.5f) + direct * x;
            }
        }
    }
    std::array<Svf, 2> svf;
    Lfo lfo;
    int kind = 0;
    bool down = false;
    float env = 0.0f, q = 3.0f, base = 400.0f, atk = 0.1f, rel = 0.01f, inc = 0.0f;
};

/** 0 speed, 1 and 2 vowels, 3 volume, 4 auto or picked */
class HumanizerFx final : public MiniFx
{
public:
    HumanizerFx() : MiniFx({ 0.35f, 0.0f, 2.0f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override
    {
        env = morph = 0.0f;
        lfo.phase = 0.0f;
        for (auto& row : svf)
            for (auto& f : row)
                f.reset();
    }
    void update() override
    {
        inc = 0.2f * std::pow(40.0f, p(0));
        const float dt = static_cast<float>(kStep) / static_cast<float>(sr);
        lfo.step(inc * dt);
        const float goal = choice(4) == 1 ? 1.0f - std::exp(-14.0f * env) : 0.5f - 0.5f * std::cos(2.0f * std::numbers::pi_v<float> * lfo.phase);
        morph += (goal - morph) * 0.2f;
        // First three formants of a, e, i, o, u
        static constexpr float kF[5][3] = { { 750, 1250, 2500 }, { 480, 1850, 2550 }, { 300, 2250, 2950 }, { 480, 880, 2450 }, { 330, 720, 2350 } };
        const auto& a = kF[std::clamp(choice(1), 0, 4)];
        const auto& b = kF[std::clamp(choice(2), 0, 4)];
        for (auto& row : svf)
            for (std::size_t k = 0; k < 3; ++k)
                row[k].set(sr, a[k] * std::pow(b[k] / a[k], morph), 7.0f);
    }
    void render(float* const* d, int numCh, int n) override
    {
        static constexpr float kMix[3] = { 1.0f, 0.75f, 0.45f };
        const float g = 0.87f * level(3);
        for (int i = 0; i < n; ++i)
        {
            env += (std::abs(d[0][i]) - env) * 0.001f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                float y = 0.0f;
                for (std::size_t k = 0; k < 3; ++k)
                {
                    float bp, lp;
                    svf[static_cast<std::size_t>(ch)][k].process(d[ch][i], bp, lp);
                    y += kMix[k] * bp * 0.5f;
                }
                d[ch][i] = g * (y + 0.1f * d[ch][i]);
            }
        }
    }
    std::array<std::array<Svf, 3>, 2> svf;
    Lfo lfo;
    float env = 0.0f, morph = 0.0f, inc = 1.0f;
};

/** Four unequal all-pass stages moved by a lamp: 0 speed, 1 depth, 2 volume, 3 chorus or vibrato */
class VibeFx final : public MiniFx
{
public:
    VibeFx() : MiniFx({ 0.4f, 0.6f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override
    {
        lamp = 0.5f;
        lfo.phase = 0.0f;
        for (auto& r : z)
            r.fill(0.0f);
    }
    void update() override
    {
        vib += ((choice(3) == 1 ? 1.0f : 0.0f) - vib) * 0.05f;
        const float dt = static_cast<float>(kStep) / static_cast<float>(sr);
        const float s  = 0.5f + 0.5f * Lfo::sine(lfo.step(0.3f * std::pow(30.0f, p(0)) * dt));
        // The lamp heats faster than it cools
        lamp += (s * s - lamp) * std::min(1.0f, dt / (s * s > lamp ? 0.012f : 0.035f));
        static constexpr float kBase[4] = { 95.0f, 640.0f, 300.0f, 1900.0f };
        for (std::size_t k = 0; k < 4; ++k)
        {
            const float hz = std::min(kBase[k] * std::pow(2.0f, 3.0f * p(1) * lamp), static_cast<float>(sr) * 0.4f);
            const float t  = std::tan(std::numbers::pi_v<float> * hz / static_cast<float>(sr));
            goal[k]        = (t - 1.0f) / (t + 1.0f);
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float g = 1.28f * level(2);
        for (int i = 0; i < n; ++i)
        {
            for (std::size_t k = 0; k < 4; ++k)
                coef[k] += (goal[k] - coef[k]) * 0.06f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const float x = d[ch][i];
                float y = x;
                for (std::size_t k = 0; k < 4; ++k)
                {
                    auto& s       = z[static_cast<std::size_t>(ch)][k];
                    const float o = coef[k] * y + s;
                    s             = y - coef[k] * o;
                    y             = o;
                }
                d[ch][i] = g * ((1.0f - vib) * 0.55f * (x + y) + vib * 0.78f * y);
            }
        }
    }
    std::array<std::array<float, 4>, 2> z {};
    std::array<float, 4> coef {}, goal {};
    Lfo lfo;
    float lamp = 0.5f, vib = 0.0f;
};

class VibratoFx final : public MiniFx
{
public:
    VibratoFx() : MiniFx({ 0.5f, 0.4f, 0.5f }) {}

private:
    void prepareEngine() override { for (auto& r : ring) r.prepare(sr, 0.02); }
    void resetEngine() override
    {
        for (auto& r : ring)
            r.reset();
        lfo.phase = 0.0f;
        depth = 0.0f;
    }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        const float hz  = 0.8f * std::pow(12.0f, p(0));
        const float srF = static_cast<float>(sr), g = level(2);
        for (int i = 0; i < n; ++i)
        {
            // The same bend in cents at any speed
            depth += (std::min(0.0065f, 0.02f * p(1) / (2.0f * std::numbers::pi_v<float> * hz)) * srF - depth) * 0.002f;
            const float t = 0.0072f * srF + depth * Lfo::sine(lfo.step(hz / srF));
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto& r = ring[static_cast<std::size_t>(ch)];
                r.write(d[ch][i]);
                d[ch][i] = g * r.read(t);
            }
        }
    }
    std::array<DelayRing, 2> ring;
    Lfo lfo;
    float depth = 0.0f;
};

class PanFx final : public MiniFx
{
public:
    PanFx() : MiniFx({ 0.4f, 0.7f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { lfo.phase = 0.0f; pos = 0.0f; }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        const float inc  = 0.15f * std::pow(60.0f, p(0)) / static_cast<float>(sr);
        const float edge = 1.0f + 24.0f * p(2) * p(2);
        for (int i = 0; i < n; ++i)
        {
            const float w = std::clamp(edge * Lfo::tri(lfo.step(inc)), -1.0f, 1.0f) * p(1);
            pos += (w - pos) * 0.02f;
            const float a = 0.25f * std::numbers::pi_v<float> * (1.0f + pos);
            if (numCh > 1)
            {
                d[0][i] *= 1.4142f * std::cos(a);
                d[1][i] *= 1.4142f * std::sin(a);
            }
        }
    }
    Lfo lfo;
    float pos = 0.0f;
};

class RingFx final : public MiniFx
{
public:
    RingFx() : MiniFx({ 0.4f, 0.6f, 0.4f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { osc.phase = lfo.phase = 0.0f; }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        const float srF = static_cast<float>(sr);
        const float hz  = 30.0f * std::pow(80.0f, p(0));
        for (int i = 0; i < n; ++i)
        {
            const float m = std::pow(2.0f, 0.8f * p(3) * Lfo::sine(lfo.step(4.0f / srF)));
            const float o = 1.4142f * Lfo::sine(osc.step(hz * m / srF));
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] = d[ch][i] * (1.4f * p(1) * o + 1.4f * p(2));
        }
    }
    Lfo osc, lfo;
};

/** 0 pattern, 1 speed, 2 note length, 3 attack, 4 direct */
class SlicerFx final : public MiniFx
{
public:
    SlicerFx() : MiniFx({ 0.0f, 0.5f, 0.5f, 0.1f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { lfo.phase = 0.0f; gain = 0.0f; }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        // Sixteen steps, first step in the lowest bit
        static constexpr std::array<unsigned, 8> kPattern {{ 0x5555, 0x1111, 0xffff, 0x7777, 0x9249, 0x5b5b, 0x2d2d, 0xb6db }};
        const unsigned pattern = kPattern[static_cast<std::size_t>(std::clamp(choice(0), 0, 7))];
        const float bpm = 60.0f * std::pow(4.0f, p(1));
        const float inc = bpm / 60.0f / 4.0f / static_cast<float>(sr); // one bar per turn
        const float up  = 1.0f - std::exp(-1.0f / ((0.0008f + 0.05f * p(3) * p(3)) * static_cast<float>(sr)));
        const float dn  = 1.0f - std::exp(-1.0f / (0.0025f * static_cast<float>(sr)));
        for (int i = 0; i < n; ++i)
        {
            const float pos = 16.0f * lfo.step(inc);
            const int s     = std::min(15, static_cast<int>(pos));
            const bool open = (pattern >> s & 1u) != 0u && pos - static_cast<float>(s) < 0.15f + 0.85f * p(2);
            const float g   = open ? 1.3f : 0.0f;
            gain += (g - gain) * (g > gain ? up : dn);
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= gain + p(4);
        }
    }
    Lfo lfo;
    float gain = 0.0f;
};

// ---------------------------------------------------------------------------------------------
std::unique_ptr<ExtraPedal> createFx(FxEngine e)
{
    using V = std::array<float, kMaxExtraParams>;
    auto on = [](float v) { return juce::roundToInt(v); };
    if (e == FxEngine::CS3)       return createExtraPedal(PedalID::CS3);
    if (e == FxEngine::AD2)       return createExtraPedal(PedalID::AD2);
    if (e == FxEngine::DS1)       return createExtraPedal(PedalID::DS1);
    if (e == FxEngine::MT2)       return createExtraPedal(PedalID::MT2);
    if (e == FxEngine::HM2)       return createExtraPedal(PedalID::HM2);
    if (e == FxEngine::OD1X)      return createExtraPedal(PedalID::OD1X);
    if (e == FxEngine::DS1X)      return createExtraPedal(PedalID::DS1X);
    if (e == FxEngine::FZ2)       return createExtraPedal(PedalID::FZ2);
    if (e == FxEngine::PedalWah)  return createExtraPedal(PedalID::PW3);
    if (e == FxEngine::Tremolo)   return createExtraPedal(PedalID::TR2);
    if (e == FxEngine::Flanger)   return createExtraPedal(PedalID::BF3);
    if (e == FxEngine::Phaser)    return createExtraPedal(PedalID::PH3);
    if (e == FxEngine::Delay)     return createExtraPedal(PedalID::DD8);
    if (e == FxEngine::RE2)       return createExtraPedal(PedalID::RE2);
    if (e == FxEngine::Limiter)   return std::make_unique<LimiterFx>();
    if (e == FxEngine::SlowGear)  return std::make_unique<SlowGearFx>();
    if (e == FxEngine::Pitch)     return std::make_unique<PitchFx>();
    if (e == FxEngine::Drive)     return std::make_unique<DriveFx>();
    if (e == FxEngine::ParaEq)    return std::make_unique<ParaEqFx>();
    if (e == FxEngine::Enhancer)  return std::make_unique<EnhancerFx>();
    if (e == FxEngine::SweepWah)  return std::make_unique<SweepWahFx>();
    if (e == FxEngine::Humanizer) return std::make_unique<HumanizerFx>();
    if (e == FxEngine::Vibe)      return std::make_unique<VibeFx>();
    if (e == FxEngine::Vibrato)   return std::make_unique<VibratoFx>();
    if (e == FxEngine::Pan)       return std::make_unique<PanFx>();
    if (e == FxEngine::Ring)      return std::make_unique<RingFx>();
    if (e == FxEngine::Slicer)    return std::make_unique<SlicerFx>();
    if (e == FxEngine::CP1X)
        return wrap<BossCP1X>({ 0.5f, 0.5f, 0.5f, 0.5f }, [](BossCP1X& f, const V& v) { f.setLevel(v[0]); f.setAttack(v[1]); f.setRatio(v[2]); f.setComp(v[3]); });
    if (e == FxEngine::OC2)
        return wrap<BossOC2>({ 0.7f, 0.6f, 0.3f }, [](BossOC2& f, const V& v) { f.setDirectLevel(v[0]); f.setOct1Level(v[1]); f.setOct2Level(v[2]); });
    if (e == FxEngine::AC2)
        return wrap<BossAC2>({ 0.55f, 0.55f, 0.55f, 0.0f }, [on](BossAC2& f, const V& v) { f.setLevel(v[0]); f.setBody(v[1]); f.setTop(v[2]); f.setMode(static_cast<BossAC2::Mode>(on(v[3]))); });
    if (e == FxEngine::CE2)
        return wrap<BossCE2w>({ 0.4f, 0.5f, 0.0f }, [on](BossCE2w& f, const V& v) { f.setRate(v[0]); f.setDepth(v[1]); f.setMode(static_cast<BossCE2w::Mode>(on(v[2]))); });
    if (e == FxEngine::DC2)
        return wrap<BossDC2w>({ 1.0f, 0.0f }, [on](BossDC2w& f, const V& v) { f.setButtonIndex(on(v[0])); f.setVoicing(static_cast<BossDC2w::Voicing>(on(v[1]))); });
    if (e == FxEngine::Rotary)
        return wrap<BossRT2>({ 0.5f, 0.2f, 0.5f, 0.5f, 0.0f }, [on](BossRT2& f, const V& v) { f.setLevel(v[0]); f.setDrive(v[1]); f.setSlowSpeed(v[2]); f.setFastSpeed(v[3]); f.setFastActive(on(v[4]) == 1); });
    if (e == FxEngine::DM2)
        return wrap<BossDM2w>({ 0.5f, 0.5f, 0.4f, 0.0f }, [on](BossDM2w& f, const V& v) { f.setRepeatRate(v[0]); f.setEcho(v[1]); f.setIntensity(v[2]); f.setMode(static_cast<BossDM2w::Mode>(on(v[3]))); });
    if (e == FxEngine::RV6)
        return wrap<BossRV6>({ 0.4f, 0.5f, 0.5f, 0.0f }, [on](BossRV6& f, const V& v) { f.setELevel(v[0]); f.setTone(v[1]); f.setTime(v[2]); f.setMode(static_cast<BossRV6::Mode>(on(v[3]))); });
    return nullptr;
}

/** One of the four blocks. */
class FxBlock
{
public:
    void prepare(double rate, int numCh)
    {
        for (std::size_t e = 0; e < engines.size(); ++e)
        {
            if (engines[e] == nullptr)
            {
                engines[e] = createFx(static_cast<FxEngine>(e));
                jassert(engines[e] != nullptr);
                neutral[e] = engines[e]->values();
            }
            engines[e]->setBypassed(true);
            engines[e]->prepare(rate, 32, numCh);
        }
        type = -1;
    }
    void reset() noexcept { type = -1; }

    /** on, type and the six knobs, straight from the parameters */
    void process(const float* v, juce::AudioBuffer<float>& b)
    {
        const bool on    = v[0] >= 0.5f;
        const int wanted = std::clamp(juce::roundToInt(v[1]), 0, kNumFxTypes - 1);
        if (wanted != type)
        {
            // The old effect fades out first; the new one starts clean after it.
            if (type >= 0 && !engine().isSilent())
            {
                engine().setBypassed(true);
                engine().process(b);
                return;
            }
            type = wanted;
            push(v);
            engine().setBypassed(true);
            engine().reset();
        }
        push(v);
        engine().setBypassed(!on);
        engine().process(b);
    }

private:
    [[nodiscard]] ExtraPedal& engine() noexcept
    {
        return *engines[static_cast<std::size_t>(kFxTypes[static_cast<std::size_t>(type)].engine)];
    }
    void push(const float* v) noexcept
    {
        const auto& t = kFxTypes[static_cast<std::size_t>(type)];
        auto values   = neutral[static_cast<std::size_t>(t.engine)];
        if (t.fixedParam >= 0)
            values[static_cast<std::size_t>(t.fixedParam)] = t.fixedValue;
        for (std::size_t k = 0; k < kFxKnobs; ++k)
            if (const auto& q = t.knobs[k]; q.label != nullptr)
            {
                const float x = q.lo + std::clamp(v[2 + k], 0.0f, 1.0f) * (q.hi - q.lo);
                values[static_cast<std::size_t>(q.target)] = q.choices != nullptr ? std::round(x) : x;
            }
        for (int i = 0; i < kFxEngineParams; ++i)
            engine().setParam(i, values[static_cast<std::size_t>(i)]);
    }
    static constexpr int kFxEngineParams = 8;
    std::array<std::unique_ptr<ExtraPedal>, static_cast<std::size_t>(FxEngine::Count)> engines;
    std::array<std::array<float, kMaxExtraParams>, static_cast<std::size_t>(FxEngine::Count)> neutral {};
    int type = -1;
};

class EX4Engine final : public ExtraPedal
{
    void prepareEngine() override
    {
        for (auto& b : blocks)
            b.prepare(sr, channels);
        for (auto& s : store)
            s.setSize(2, kStep, false, true, false);
    }
    void resetEngine() override
    {
        for (auto& b : blocks)
            b.reset();
        structure = choice(1);
        swap      = 1.0f;
    }
    void update() override {}
    void run(int block, float* const* d, int numCh, int n)
    {
        juce::AudioBuffer<float> view(d, numCh, n);
        blocks[static_cast<std::size_t>(block)].process(&target[static_cast<std::size_t>(kEx4FirstBlockParam + block * kEx4ParamsPerBlock)], view);
    }
    /** Runs one side of a split on a copy of the input. */
    float* const* copy(int which, float* const* d, int numCh, int n)
    {
        auto& s = store[static_cast<std::size_t>(which)];
        for (int ch = 0; ch < numCh; ++ch)
            s.copyFrom(ch, 0, d[ch], n);
        return s.getArrayOfWritePointers();
    }
    static void join(float* const* d, float* const* other, int numCh, int n)
    {
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
                d[ch][i] = 0.5f * (d[ch][i] + other[ch][i]);
    }
    void render(float* const* d, int numCh, int n) override
    {
        // A new structure comes in through a short dip in volume.
        const bool changing = structure != choice(1);
        const float step    = 1.0f / static_cast<float>(0.006 * sr);

        if (structure == 1) // (1 > 2) + (3 > 4)
        {
            auto* const* b = copy(0, d, numCh, n);
            run(0, d, numCh, n);
            run(1, d, numCh, n);
            run(2, b, numCh, n);
            run(3, b, numCh, n);
            join(d, b, numCh, n);
        }
        else if (structure == 2) // 1 > (2 + 3) > 4
        {
            run(0, d, numCh, n);
            auto* const* b = copy(0, d, numCh, n);
            run(1, d, numCh, n);
            run(2, b, numCh, n);
            join(d, b, numCh, n);
            run(3, d, numCh, n);
        }
        else if (structure == 3) // 1 > 2 > (3 + 4)
        {
            run(0, d, numCh, n);
            run(1, d, numCh, n);
            auto* const* b = copy(0, d, numCh, n);
            run(2, d, numCh, n);
            run(3, b, numCh, n);
            join(d, b, numCh, n);
        }
        else
        {
            for (int b = 0; b < kNumFxBlocks; ++b)
                run(b, d, numCh, n);
        }

        const float g = levelGain(p(0));
        for (int i = 0; i < n; ++i)
        {
            swap = std::clamp(swap + (changing ? -step : step), 0.0f, 1.0f);
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= g * swap;
        }
        if (changing && swap <= 0.0f)
            structure = std::clamp(choice(1), 0, 3);
    }
    std::array<FxBlock, kNumFxBlocks> blocks;
    std::array<juce::AudioBuffer<float>, 1> store;
    int structure = 0;
    float swap    = 1.0f;
};

} // namespace

std::unique_ptr<ExtraPedal> createEX4() { return std::make_unique<EX4Engine>(); }

} // namespace BossBD2Sim::DSP
