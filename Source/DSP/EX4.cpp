#include "BossAC2.h"
#include "BossBassDynamics.h"
#include "BossCE2w.h"
#include "BossCP1X.h"
#include "BossDC2w.h"
#include "BossDM2w.h"
#include "BossOC2.h"
#include "BossRT2.h"
#include "BossRV6.h"
#include "Ex4Parts.h"

/**
 * EX-4: four free blocks. Each block owns one instance of every processor, made in prepare(), so
 * picking an effect on the audio thread only fades from one to the other.
 */
namespace BossBD2Sim::DSP
{

using namespace ex4;

namespace
{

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
    SlowGearFx() : MiniFx({ 0.5f, 0.4f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { fast = slow = gain = 0.0f; open = false; }
    void update() override
    {
        thr  = dbToGain(-24.0f - 32.0f * p(0));
        rise = 1.0f / (0.03f * std::pow(40.0f, p(1)) * static_cast<float>(sr));
        const bool bass = choice(3) == 1; // long waves need a slower detector
        a    = pole(bass ? 0.006f : 0.002f);
        b    = pole(bass ? 0.090f : 0.045f);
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
        base = (kind == 3 ? 75.0f : 180.0f) * std::pow(9.0f, p(1)); // 3 = touch wah for bass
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

/** 0 pattern, 1 speed, 2 note length, 3 attack, 4 direct, 5 speed from the memory's tempo */
class SlicerFx final : public MiniFx
{
public:
    SlicerFx() : MiniFx({ 0.0f, 0.5f, 0.5f, 0.1f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override { lfo.phase = 0.0f; gain = 0.0f; }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        // Sixteen steps, first step in the lowest bit
        static constexpr std::array<unsigned, 20> kPattern {{
            0x5555, 0x1111, 0xffff, 0x7777, 0x9249, 0x5b5b, 0x2d2d, 0xb6db, 0x0101, 0x3333,
            0x1551, 0x4949, 0x7575, 0x0f0f, 0x1249, 0xd5d5, 0x2525, 0xf731, 0x8421, 0x57d5 }};
        const unsigned pattern = kPattern[static_cast<std::size_t>(std::clamp(choice(0), 0, 19))];
        const float bpm = choice(5) == 1 ? target[kBpmParam] : 60.0f * std::pow(4.0f, p(1));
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
    if (e == FxEngine::BC1X)
        return wrap<BossBC1X>({ 0.55f, 0.45f, 0.45f, 0.5f }, [](BossBC1X& f, const V& v) { f.setLevel(v[0]); f.setRelease(v[1]); f.setRatio(v[2]); f.setThreshold(v[3]); });
    if (e == FxEngine::BB1X)
        return wrap<BossBB1X>({ 0.5f, 0.6f, 0.5f, 0.5f, 0.45f }, [](BossBB1X& f, const V& v) { f.setLevel(v[0]); f.setBlend(v[1]); f.setLow(v[2]); f.setHigh(v[3]); f.setDrive(v[4]); });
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
    return createExtraFx(e);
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

    /** on, type and the knobs, straight from the parameters */
    void process(const float* v, float key, float bpm, juce::AudioBuffer<float>& b)
    {
        keyNow = key;
        bpmNow = bpm;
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
                if (q.unit != nullptr && q.unit[0] == 't') // NOTA: a note of the memory's tempo takes the place of the time knob
                {
                    const int note = juce::roundToInt(std::clamp(v[2 + k], 0.0f, 1.0f) * static_cast<float>(kFxNoteBeats.size() - 1));
                    if (note > 0)
                    {
                        const float seconds = kFxNoteBeats[static_cast<std::size_t>(note)] * 60.0f / std::max(20.0f, bpmNow);
                        const float wanted  = q.unit[5] == 'T' ? seconds : 1.0f / seconds;
                        values[static_cast<std::size_t>(q.target)] = std::clamp(std::log(wanted / q.lo) / std::log(q.hi), 0.0f, 1.0f);
                    }
                    continue;
                }
                const float x = q.lo + std::clamp(v[2 + k], 0.0f, 1.0f) * (q.hi - q.lo);
                values[static_cast<std::size_t>(q.target)] = q.choices != nullptr ? std::round(x) : x;
            }
        for (int i = 0; i < kFxEngineParams; ++i)
            engine().setParam(i, values[static_cast<std::size_t>(i)]);
        engine().setParam(kKeyParam, keyNow);
        engine().setParam(kBpmParam, bpmNow);
    }
    static constexpr int kFxEngineParams = 12;
    float keyNow = 0.0f, bpmNow = 120.0f;
    std::array<std::unique_ptr<ExtraPedal>, static_cast<std::size_t>(FxEngine::Count)> engines;
    std::array<std::array<float, kMaxExtraParams>, static_cast<std::size_t>(FxEngine::Count)> neutral {};
    int type = -1;
};

/** Noise suppressor: listens to one place and works on another. */
struct Suppressor
{
    void reset() noexcept
    {
        env  = 0.0f;
        gain = 1.0f;
    }
    void process(float* const* d, int numCh, int n, const float* key, bool on, float threshold, float release, bool bass, float sr) noexcept
    {
        const float thr  = dbToGain(-75.0f + 50.0f * threshold), up = 1.0f - std::exp(-1.0f / (0.001f * sr));
        const float down = 1.0f - std::exp(-1.0f / (0.02f * std::pow(50.0f, release) * sr));
        const float fall = 1.0f - std::exp(-1.0f / ((bass ? 0.06f : 0.03f) * sr)); // low notes leave longer gaps between their peaks
        for (int i = 0; i < n; ++i)
        {
            const float a = key != nullptr ? key[i] : numCh > 1 ? std::max(std::abs(d[0][i]), std::abs(d[1][i])) : std::abs(d[0][i]);
            env += (a - env) * (a > env ? 1.0f : fall);
            const float want = !on || env > thr ? 1.0f : 0.0f;
            gain += (want - gain) * (want > gain ? up : down);
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= gain;
        }
    }
    float env = 0.0f, gain = 1.0f;
};

class EX4Engine final : public ExtraPedal, public SendReturnHost
{
public:
    [[nodiscard]] bool ownsNextPedal() const noexcept override { return choice(ex4p::SrEnabled) == 1; }
    void process(juce::AudioBuffer<float>& buffer) override
    {
        follow(buffer.getNumSamples());
        ExtraPedal::process(buffer);
    }

private:
    /** Places of the suppressors and the foot volume, as the parameters count them. */
    enum Spot : int { AtInput = 0, AtOutput = 5, AtLoop = 6, AtDividerA = 7, AtDividerB = 8, AtMixer = 9 };

    /** ASSIGN: pedals that move a setting while they are held or travel. Toggles belong to the panel, which turns the knob itself. */
    void follow(int n) noexcept
    {
        const float expNow = target[ex4p::Exp];
        if (choice(ex4p::Serial) != serial)
        {
            serial   = choice(ex4p::Serial);
            internal = 0.0f;
            if (choice(ex4p::ExpHold) == 0)
                expParked = expNow;
        }
        if (expParked >= 0.0f && std::abs(expNow - expParked) > 0.01f)
            expParked = -1.0f;
        const float seconds = static_cast<float>(n) / static_cast<float>(sr);
        internal = std::min(1.0f, internal + seconds / (0.1f * std::pow(100.0f, target[ex4p::IntTime])));
        wave     = std::fmod(wave + seconds * 0.05f * std::pow(200.0f, target[ex4p::WaveRate]), 1.0f);
        const int shape   = choice(ex4p::WaveShape);
        const float swing = shape == 0 ? wave : shape == 1 ? 1.0f - std::abs(2.0f * wave - 1.0f) : 0.5f - 0.5f * std::cos(2.0f * std::numbers::pi_v<float> * wave);

        const auto& spec = *getExtraPedalSpec(PedalID::EX4);
        for (int a = 0; a < kEx4Assigns; ++a)
        {
            using F = Ex4AssignField;
            const int to = choice(ex4AssignParam(a, F::Target)) - kEx4FirstParamTarget;
            if (choice(ex4AssignParam(a, F::On)) == 0 || choice(ex4AssignParam(a, F::Mode)) == 0 || to < 0 || to >= ex4p::FirstAssign)
                continue;
            float x = 0.0f;
            switch (static_cast<Ex4Source>(choice(ex4AssignParam(a, F::Source))))
            {
                case Ex4Source::Down:     x = target[ex4p::Pdl1]; break;
                case Ex4Source::Up:       x = target[ex4p::Pdl2]; break;
                case Ex4Source::Ctl1:     x = target[ex4p::Ctl1]; break;
                case Ex4Source::Ctl2:     x = target[ex4p::Ctl2]; break;
                case Ex4Source::Internal: x = internal; break;
                case Ex4Source::Wave:     x = swing; break;
                case Ex4Source::Exp:
                    if (expParked >= 0.0f)
                        continue;
                    x = expNow;
                    break;
            }
            const float lo = target[static_cast<std::size_t>(ex4AssignParam(a, F::Min))], hi = target[static_cast<std::size_t>(ex4AssignParam(a, F::Max))];
            const auto& q  = spec.params[static_cast<std::size_t>(to)];
            const float v  = std::clamp(lo + (hi - lo) * x, 0.0f, 1.0f);
            target[static_cast<std::size_t>(to)] = q.kind == ExtraParamKind::Choice ? std::round(v * static_cast<float>(options[static_cast<std::size_t>(to)] - 1))
                                                                                    : q.min + v * (q.max - q.min);
        }
    }

    /** Which block plays where. It changes as a whole, during a short dip in volume. */
    struct Wiring
    {
        Ex4Wiring structure = Ex4Wiring::Serial1;
        std::array<int, 4> order {{ 0, 1, 2, 3 }};
        std::array<Ex4Lane, 4> lane {};
        int nsPlace = 0, fvPlace = 5, ns2Place = 8, srPlace = 5;
        bool looped = false;
        bool operator==(const Wiring&) const = default;
    };
    [[nodiscard]] Wiring wanted() const noexcept
    {
        Wiring w;
        w.structure = static_cast<Ex4Wiring>(std::clamp(choice(ex4p::Structure), 0, 4));
        w.order     = ex4Order(choice(ex4p::Order));
        for (int b = 0; b < kNumFxBlocks; ++b)
            w.lane[static_cast<std::size_t>(b)] = ex4LaneFor(w.structure, static_cast<Ex4Lane>(std::clamp(choice(ex4p::Lane1 + b), 0, 3)));
        w.looped        = loop != nullptr && ownsNextPedal();
        const auto spot = [&w](int s, int otherwise) // a place this wiring does not have falls back on one that is always there
        {
            const bool missing = s < 0 || s > AtMixer || (s == AtLoop && !w.looped) || (s > AtLoop && w.structure == Ex4Wiring::Serial1);
            return missing ? otherwise : s;
        };
        w.nsPlace  = spot(choice(ex4p::NsPlace), AtInput);
        w.ns2Place = spot(choice(ex4p::Ns2Place), AtInput);
        w.fvPlace  = spot(choice(ex4p::FvPlace), AtOutput);
        w.srPlace  = std::clamp(choice(ex4p::SrPlace), 0, 5);
        return w;
    }

    void prepareEngine() override
    {
        for (auto& b : blocks)
            b.prepare(sr, channels);
        for (auto& r : late)
            r.prepare(sr, 0.04);
        for (auto& r : direct)
            r.prepare(sr, 0.01);
        const auto& spec = *getExtraPedalSpec(PedalID::EX4);
        for (std::size_t i = 0; i < options.size(); ++i)
            options[i] = i < static_cast<std::size_t>(spec.numParams) && spec.params[i].choices != nullptr
                             ? 1 + static_cast<int>(std::count(spec.params[i].choices, spec.params[i].choices + std::strlen(spec.params[i].choices), '|')) : 0;
    }
    void resetEngine() override
    {
        for (auto& b : blocks)
            b.reset();
        for (auto& r : late)
            r.reset();
        for (auto& row : eq)
            for (auto& f : row)
                f.reset();
        now    = wanted();
        swap   = 1.0f;
        for (auto& s : ns)
            s.reset();
        for (auto& r : direct)
            r.reset();
        cut     = choice(ex4p::Cut);
        cutting = false;
        clean   = choice(ex4p::AllBypass) == 1 ? 1.0f : 0.0f;
        srMix   = choice(ex4p::SrOn) == 1 ? 1.0f : 0.0f;
        fv     = pedalGain();
        eqMix  = choice(ex4p::EqOn) == 1 ? 1.0f : 0.0f;
    }
    [[nodiscard]] float pedalGain() const noexcept {
        static constexpr std::array<float, 4> kCurves {{ 5.0f, 3.0f, 2.0f, 0.8f }};
        const float lo = p(ex4p::FvMin), x = std::clamp(p(ex4p::FvPosition), 0.0f, 1.0f);
        const float v  = lo + (p(ex4p::FvMax) - lo) * std::pow(x, 0.5f * kCurves[static_cast<std::size_t>(std::clamp(choice(ex4p::FvCurve), 0, 3))]);
        return v * v;
    }
    void update() override
    {
        auto db = [this](int i) { return -20.0 + 40.0 * p(i); };
        for (auto& row : eq)
        {
            row[0].setLowShelf(sr, 110.0, 0.75, db(ex4p::EqLow));
            row[1].setPeaking(sr, 100.0 * std::pow(50.0, static_cast<double>(p(ex4p::EqMidHz))), 0.8, db(ex4p::EqMid));
            row[2].setHighShelf(sr, 3600.0, 0.7, db(ex4p::EqHigh));
            row[3].setHighPass(sr, 10.0 * std::pow(80.0, static_cast<double>(p(ex4p::EqLowCut))), 0.707);
            row[4].setLowPass(sr, std::min(630.0 * std::pow(32.0, static_cast<double>(p(ex4p::EqHighCut))), sr * 0.45), 0.707);
        }
    }

    /** What sits between the blocks: suppressors, foot volume and the send/return. */
    void insert(int place, float* const* d, int numCh, int n)
    {
        const bool bass = choice(ex4p::InType) == 1;
        if (now.nsPlace == place)
            ns[0].process(d, numCh, n, choice(ex4p::NsDetect) == 0 ? key : nullptr, choice(ex4p::NsOn) == 1, p(ex4p::NsThreshold), p(ex4p::NsRelease), bass, static_cast<float>(sr));
        if (now.ns2Place == place && now.structure != Ex4Wiring::Serial1)
            ns[1].process(d, numCh, n, choice(ex4p::Ns2Detect) == 0 ? key : nullptr, choice(ex4p::Ns2On) == 1, p(ex4p::Ns2Threshold), p(ex4p::Ns2Release), bass, static_cast<float>(sr));
        if (now.fvPlace == place)
            for (int ch = 0; ch < numCh; ++ch)
                for (int i = 0; i < n; ++i)
                    d[ch][i] *= pedal[i];
        if (now.looped && now.srPlace == place)
        {
            sendReturn(d, numCh, n);
            insert(AtLoop, d, numCh, n);
        }
    }
    void sendReturn(float* const* d, int numCh, int n)
    {
        const bool on = choice(ex4p::SrOn) == 1;
        if (loop == nullptr || (!on && srMix <= 0.0f))
            return;
        float* outside[2] = { out[0], out[1] };
        const float send = levelGain(p(ex4p::SrSend)), back = levelGain(p(ex4p::SrReturn)) * (choice(ex4p::SrInvert) == 1 ? -1.0f : 1.0f);
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
                outside[ch][i] = send * d[ch][i];
        juce::AudioBuffer<float> view(outside, numCh, n);
        loop(context, view);
        const bool mixed = choice(ex4p::SrMode) == 1;
        const float wait = 100.0f * p(ex4p::SrAdjust), step = 1.0f / static_cast<float>(0.008 * sr);
        for (int i = 0; i < n; ++i)
        {
            srMix = std::clamp(srMix + (on ? step : -step), 0.0f, 1.0f);
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto& r = direct[static_cast<std::size_t>(ch)];
                r.write(d[ch][i]);
                const float dry = d[ch][i], wet = back * outside[ch][i] + (mixed ? r.read(wait) : 0.0f);
                d[ch][i] = dry + srMix * (wet - dry);
            }
        }
    }
    void run(int block, float* const* d, int numCh, int n)
    {
        juce::AudioBuffer<float> view(d, numCh, n);
        blocks[static_cast<std::size_t>(block)].process(&target[static_cast<std::size_t>(kEx4FirstBlockParam + block * kEx4ParamsPerBlock)],
                                                        target[ex4p::Key], target[ex4p::Bpm], view);
        insert(1 + block, d, numCh, n);
    }
    void runLane(Ex4Lane lane, float* const* d, int numCh, int n)
    {
        for (const int b : now.order)
            if (now.lane[static_cast<std::size_t>(b)] == lane)
                run(b, d, numCh, n);
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float gain = dbToGain(-10.0f + 20.0f * p(ex4p::InGain)), foot = pedalGain();
        for (int i = 0; i < n; ++i)
        {
            float a = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                plain[ch][i] = d[ch][i];
                d[ch][i] *= gain;
                a = std::max(a, std::abs(d[ch][i]));
            }
            key[i] = a;
            fv += (foot - fv) * 0.004f;
            pedal[i] = fv;
        }
        insert(AtInput, d, numCh, n);

        const auto next     = wanted();
        if (choice(ex4p::Cut) != cut)
        {
            cut     = choice(ex4p::Cut);
            cutting = true;
        }
        const bool changing = cutting || !(next == now);
        if (now.structure == Ex4Wiring::Serial1)
            runLane(Ex4Lane::Before, d, numCh, n);
        else
            split(d, numCh, n);

        insert(AtOutput, d, numCh, n);
        const float g    = levelGain(p(ex4p::OutLevel)) * levelGain(p(ex4p::MemLevel));
        const float step = 1.0f / static_cast<float>(0.006 * sr), eqStep = 1.0f / static_cast<float>(0.01 * sr);
        const bool lowCut = p(ex4p::EqLowCut) > 0.005f, highCut = p(ex4p::EqHighCut) < 0.995f, eqOn = choice(ex4p::EqOn) == 1, bare = choice(ex4p::AllBypass) == 1;
        const float seam = p(ex4p::SeamLevel);
        for (int i = 0; i < n; ++i)
        {
            swap  = std::clamp(swap + (changing ? -step : step), 0.0f, 1.0f);
            clean = std::clamp(clean + (bare ? step : -step), 0.0f, 1.0f);
            eqMix = std::clamp(eqMix + (eqOn ? eqStep : -eqStep), 0.0f, 1.0f);
            for (int ch = 0; ch < numCh; ++ch)
            {
                float x = d[ch][i];
                if (eqMix > 0.0f)
                {
                    auto& f = eq[static_cast<std::size_t>(ch)];
                    float y = f[2].process(f[1].process(f[0].process(x)));
                    const float a = f[3].process(y);
                    y = lowCut ? a : y;
                    const float b = f[4].process(y);
                    y = highCut ? b : y;
                    x += eqMix * (y - x);
                }
                const float dry = plain[ch][i], y = x * g * swap + seam * (1.0f - swap) * dry;
                d[ch][i] = y + clean * (dry - y);
            }
        }
        if (changing && swap <= 0.0f)
        {
            now = next;
            if (std::exchange(cutting, false)) // the memory before leaves no echo behind
            {
                for (auto& b : blocks)
                    b.reset();
                for (auto& r : late)
                    r.reset();
            }
        }
    }
    /** Every structure with two paths: blocks before, A beside B, blocks after. */
    void split(float* const* d, int numCh, int n)
    {
        const bool leftRight = now.structure == Ex4Wiring::Serial2 || now.structure == Ex4Wiring::Parallel3; // the inputs feed A and B
        const bool twoAmps   = now.structure == Ex4Wiring::Serial2 || now.structure == Ex4Wiring::Parallel2; // A goes left, B goes right
        runLane(Ex4Lane::Before, d, numCh, n);
        float* other[2] = { store[0], store[1] };
        for (int ch = 0; ch < numCh; ++ch)
        {
            std::copy_n(d[leftRight && numCh > 1 ? 1 : ch], n, other[ch]);
        }
        if (leftRight && numCh > 1)
            std::copy_n(d[0], n, d[1]);
        insert(AtDividerA, d, numCh, n);
        runLane(Ex4Lane::A, d, numCh, n);
        insert(AtDividerB, other, numCh, n);
        runLane(Ex4Lane::B, other, numCh, n);

        const float bal = p(ex4p::Balance), wait = 0.03f * p(ex4p::Spread) * static_cast<float>(sr);
        for (int i = 0; i < n; ++i)
        {
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto& r = late[static_cast<std::size_t>(ch)];
                r.write(other[ch][i]);
                other[ch][i] = r.read(wait);
            }
            if (twoAmps && numCh > 1)
            {
                const float a = p(ex4p::ALevel) * std::min(1.0f, 2.0f * (1.0f - bal)), b = p(ex4p::BLevel) * std::min(1.0f, 2.0f * bal);
                const float left = 0.5f * a * (d[0][i] + d[1][i]), right = 0.5f * b * (other[0][i] + other[1][i]);
                d[0][i] = left;
                d[1][i] = right;
            }
            else
                for (int ch = 0; ch < numCh; ++ch)
                    d[ch][i] = p(ex4p::ALevel) * (1.0f - bal) * d[ch][i] + p(ex4p::BLevel) * bal * other[ch][i];
        }
        insert(AtMixer, d, numCh, n);
        runLane(Ex4Lane::After, d, numCh, n);
    }
    std::array<FxBlock, kNumFxBlocks> blocks;
    std::array<DelayRing, 2> late;
    std::array<std::array<Biquad, 5>, 2> eq;
    float store[2][kStep] {}, out[2][kStep] {}, plain[2][kStep] {}, key[kStep] {}, pedal[kStep] {};
    std::array<Suppressor, 2> ns;
    std::array<DelayRing, 2> direct;
    std::array<int, ex4p::Count> options {};
    Wiring now;
    float swap = 1.0f, fv = 1.0f, eqMix = 0.0f, clean = 0.0f, srMix = 1.0f;
    float internal = 1.0f, wave = 0.0f, expParked = -1.0f;
    int serial = 0, cut = 0;
    bool cutting = false;
};

} // namespace

std::unique_ptr<ExtraPedal> createEX4() { return std::make_unique<EX4Engine>(); }

} // namespace BossBD2Sim::DSP
