#include "Ex4Parts.h"

/**
 * The effects that complete the EX-4's list: compressors and limiters after other makers' units,
 * the pitch effects that follow the note, instrument simulations, synthesizers, the graphic
 * equalizer, pedal wahs, bass versions of the modulations and the remaining delays and reverbs.
 */
namespace BossBD2Sim::DSP::ex4
{

namespace
{

constexpr float kPi = std::numbers::pi_v<float>;

inline float maxAbs(float* const* d, int numCh, int i) noexcept
{
    const float a = std::abs(d[0][i]);
    return numCh > 1 ? std::max(a, std::abs(d[1][i])) : a;
}
inline float monoOf(float* const* d, int numCh, int i) noexcept { return numCh > 1 ? 0.5f * (d[0][i] + d[1][i]) : d[0][i]; }

// ------------------------------------------------------------------------------------ dynamics
struct CompVoice
{
    float ratio, kneeDb;
    float thrLo, thrHi;        // dB at the first and last position of the main knob
    float attack, release;     // seconds with the ATTACK knob at noon
    float tilt;                // treble lost with compression, dB
    float drive;               // saturation of the gain element
    float makeUp;              // part of the threshold given back
};
constexpr std::array<CompVoice, 6> kComps {{
    { 6.0f, 6.0f, -14, -42, 0.0060f, 0.180f, 1.0f, 0.10f, 0.22f },   // boss comp
    { 10.0f, 3.0f, -16, -46, 0.0030f, 0.300f, 3.0f, 0.20f, 0.32f },  // d-comp
    { 7.0f, 10.0f, -12, -40, 0.0012f, 0.090f, -1.0f, 0.30f, 0.22f }, // orange
    { 3.0f, 8.0f, -14, -38, 0.0120f, 0.160f, 0.0f, 0.00f, 0.15f },   // stereo
    { 8.0f, 0.0f, -10, -38, 0.0040f, 0.070f, 0.0f, 0.00f, 0.09f },   // rack 160d: hard knee
    { 14.0f, 4.0f, -10, -40, 0.0002f, 0.110f, 0.5f, 0.55f, 0.24f }   // vintage rack u: very fast
}};

/** 0 sustain or threshold, 1 attack, 2 volume, 3 tone, 4 voice, 5 release, 6 ratio */
class CompFx final : public MiniFx
{
public:
    CompFx() : MiniFx({ 0.5f, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f, 0.5f }) {}

private:
    void prepareEngine() override
    {
        for (auto& f : split)
        {
            f.prepare(sr);
            f.setCutoff(1900.0f);
        }
    }
    void resetEngine() override
    {
        env = -90.0f;
        gr  = 0.0f;
        for (auto& f : split)
            f.reset();
    }
    void update() override
    {
        v     = kComps[static_cast<std::size_t>(std::clamp(choice(4), 0, 5))];
        thr   = v.thrLo + (v.thrHi - v.thrLo) * p(0);
        slope = 1.0f - 1.0f / (1.0f + (v.ratio - 1.0f) * std::pow(4.0f, p(6) - 0.5f));
        atk   = pole(v.attack * std::pow(12.0f, p(1) - 0.5f));
        rel   = pole(v.release * std::pow(8.0f, p(5) - 0.5f));
        out   = dbToGain(-thr * slope * v.makeUp) * level(2);
        tone  = dbToGain(-9.0f + 18.0f * p(3));
    }
    void render(float* const* d, int numCh, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            const float in = 20.0f * std::log10(maxAbs(d, numCh, i) + 1.0e-6f);
            env += (in - env) * (in > env ? atk : rel);
            const float over = env - thr;
            float want = over;
            if (v.kneeDb > 0.0f && std::abs(over) < v.kneeDb)
                want = (over + v.kneeDb) * (over + v.kneeDb) / (4.0f * v.kneeDb);
            gr += (std::max(0.0f, want) * slope - gr) * 0.05f;
            const float g = dbToGain(-gr), hi = tone * dbToGain(-v.tilt * std::min(1.0f, gr / 12.0f));
            for (int ch = 0; ch < numCh; ++ch)
            {
                float low, high, y = g * d[ch][i];
                if (v.drive > 0.0f)
                    y = std::tanh(y * (1.0f + 3.0f * v.drive)) / (1.0f + 3.0f * v.drive);
                split[static_cast<std::size_t>(ch)].processSplit(y, low, high);
                d[ch][i] = out * (low + hi * high);
            }
        }
    }
    std::array<OnePoleTPT, 2> split;
    CompVoice v = kComps[0];
    float env = -90.0f, gr = 0.0f, thr = -20.0f, slope = 0.8f, atk = 0.1f, rel = 0.01f, out = 1.0f, tone = 1.0f;
};

// --------------------------------------------------------------------------------------- pitch
/** 0 voice 1 in scale steps, 1 volume 1, 2 direct, 3 voice 2, 4 volume 2, 5 feedback, 6 pre-delay, 7 stereo */
class HarmonistFx final : public MiniFx
{
public:
    HarmonistFx() : MiniFx({ 2.0f, 0.5f, 0.6f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        tracker.prepare(sr);
        for (auto& v : voice)
        {
            v.shift.prepare(sr);
            v.ring.prepare(sr, 0.32);
        }
    }
    void resetEngine() override
    {
        tracker.reset();
        note = -1;
        for (auto& v : voice)
        {
            v.shift.reset();
            v.ring.reset();
            v.semis = v.goal = 0.0f;
            v.last  = 0.0f;
        }
        aim();
        for (auto& v : voice)
            v.semis = v.goal;
    }
    /** How far the voice is from the note, in semitones, inside the major scale of the key. */
    [[nodiscard]] float interval(int steps) const noexcept
    {
        static constexpr int kScale[7] = { 0, 2, 4, 5, 7, 9, 11 };
        const int key = std::clamp(juce::roundToInt(target[kKeyParam]), 0, 11);
        const int pc  = note < 0 ? 0 : ((note - key) % 12 + 12) % 12;
        int degree = 6;
        while (degree > 0 && kScale[degree] > pc)
            --degree; // a note outside the scale moves like the one below it
        const int to  = degree + steps;
        const int oct = to >= 0 ? to / 7 : -((6 - to) / 7);
        return static_cast<float>(kScale[to - 7 * oct] + 12 * oct - kScale[degree]);
    }
    void aim() noexcept
    {
        voice[0].goal = interval(juce::roundToInt(target[0]));
        voice[1].goal = interval(juce::roundToInt(target[3]));
    }
    void update() override
    {
        aim();
        for (auto& v : voice)
        {
            v.semis += (v.goal - v.semis) * 0.25f;
            if (std::abs(v.goal - v.semis) < 0.01f)
                v.semis = v.goal;
            v.shift.setRatio(std::pow(2.0f, v.semis / 12.0f));
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float g1 = 1.55f * p(1), g2 = 1.55f * p(4), dry = 1.55f * p(2), fb = 0.75f * p(5), wide = p(7);
        const float out = 1.0f / std::sqrt(std::max(1.0f, g1 * g1 + g2 * g2 + dry * dry));
        const float pre = 0.3f * p(6) * srF();
        for (int i = 0; i < n; ++i)
        {
            const float x = monoOf(d, numCh, i);
            if (tracker.push(x) && tracker.frequency() > 0.0f)
            {
                const float midi = 69.0f + 12.0f * std::log2(tracker.frequency() / 440.0f);
                if (std::abs(midi - static_cast<float>(note)) > 0.6f)
                    note = juce::roundToInt(midi);
            }
            float y[2];
            for (std::size_t k = 0; k < 2; ++k)
            {
                auto& v = voice[k];
                v.ring.write(x + fb * v.last);
                v.last = v.shift.process(v.ring.read(pre));
                y[k]   = v.last * (k == 0 ? g1 : g2);
            }
            for (int ch = 0; ch < numCh; ++ch)
            {
                // Two voices open to the sides in stereo; one alone stays in the middle.
                const float a = ch == 0 ? 1.0f + 0.4f * wide : 1.0f - 0.7f * wide, b = ch == 0 ? 1.0f - 0.7f * wide : 1.0f + 0.4f * wide;
                d[ch][i] = out * (dry * d[ch][i] + a * y[0] + b * y[1]);
            }
        }
    }
    struct Voice
    {
        SpliceShifter shift;
        DelayRing ring;
        float semis = 0.0f, goal = 0.0f, last = 0.0f;
    };
    std::array<Voice, 2> voice;
    PitchTracker tracker;
    int note = -1;
};

/** 0 one octave down, 1 two octaves down, 2 direct, 3 bass or heavy, 4 tone */
class OctaveFx final : public MiniFx
{
public:
    OctaveFx() : MiniFx({ 0.6f, 0.3f, 0.6f, 0.0f, 0.5f }) {}

private:
    void prepareEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            one[c].prepare(sr);
            two[c].prepare(sr);
            for (auto* f : { &lp[c], &lp2[c] })
                f->prepare(sr);
            hp[c].prepare(sr);
            hp[c].setCutoff(28.0f);
        }
    }
    void resetEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            one[c].reset();
            two[c].reset();
            lp[c].reset();
            lp2[c].reset();
            hp[c].reset();
            one[c].setRatio(0.5f);
            two[c].setRatio(0.25f);
        }
    }
    void update() override
    {
        heavy = choice(3) == 1;
        for (std::size_t c = 0; c < 2; ++c)
        {
            lp[c].setCutoff((heavy ? 900.0f : 420.0f) * std::pow(6.0f, p(4) - 0.5f));
            lp2[c].setCutoff((heavy ? 1600.0f : 700.0f) * std::pow(6.0f, p(4) - 0.5f));
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float g1 = 1.7f * p(0), g2 = 2.0f * p(1), dry = 1.4f * p(2);
        const float out = 1.12f / std::sqrt(std::max(1.0f, g1 * g1 + g2 * g2 + dry * dry));
        const float push = heavy ? 5.0f : 1.6f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[ch][i];
                float low = g1 * one[c].process(x) + g2 * two[c].process(x);
                low = std::tanh(push * lp[c].processLowPass(low)) / push;
                low = 1.25f * lp2[c].processLowPass(hp[c].processHighPass(low));
                d[ch][i] = out * (dry * x + low);
            }
        }
    }
    std::array<SpliceShifter, 2> one, two;
    std::array<OnePoleTPT, 2> lp, lp2, hp;
    bool heavy = false;
};

/** S-Bend and Pedal Bend. 0 trigger or pedal, 1 reach, 2 rise or heel, 3 fall, 4 volume, 5 direct, 6 pedal */
class BendFx final : public MiniFx
{
public:
    BendFx() : MiniFx({ 0.0f, 4.0f, 0.3f, 0.3f, 0.5f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        for (auto& v : voice)
            v.prepare(sr);
    }
    void resetEngine() override
    {
        for (auto& v : voice)
            v.reset();
        amount = goalAmount();
        semis  = goalSemis();
        tune();
    }
    [[nodiscard]] bool pedal() const noexcept { return choice(6) == 1; }
    [[nodiscard]] float goalAmount() const noexcept { return target[0] >= 0.5f ? 1.0f : 0.0f; }
    [[nodiscard]] float goalSemis() const noexcept
    {
        if (pedal())
            return p(2) + (p(1) - p(2)) * p(0);
        static constexpr float kReach[7] = { -36, -24, -12, 12, 24, 36, 48 };
        return amount * kReach[std::clamp(choice(1), 0, 6)];
    }
    void tune() noexcept
    {
        for (auto& v : voice)
            v.setRatio(std::pow(2.0f, semis / 12.0f));
    }
    void update() override
    {
        const float dt = static_cast<float>(kStep) / srF();
        if (!pedal())
        {
            const float goal = goalAmount(), time = 0.02f * std::pow(150.0f, goal > amount ? p(2) : p(3));
            amount = goal > amount ? std::min(goal, amount + dt / time) : std::max(goal, amount - dt / time);
        }
        semis = goalSemis();
        tune();
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float g = level(4), dry = direct(5);
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
                d[ch][i] = g * voice[static_cast<std::size_t>(ch)].process(d[ch][i]) + dry * d[ch][i];
    }
    std::array<SpliceShifter, 2> voice;
    float amount = 0.0f, semis = 0.0f;
};

// --------------------------------------------------------------------------------- instruments
/** 0 sens, 1 tone, 2 volume, 3 attack, 4 depth, 5 resonance, 6 direct, 7 bass */
class DefretterFx final : public MiniFx
{
public:
    DefretterFx() : MiniFx({ 0.5f, 0.5f, 0.5f, 0.4f, 0.5f, 0.5f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        pick.prepare(srF());
        for (auto& r : ring)
            r.prepare(sr, 0.03);
    }
    void resetEngine() override
    {
        pick.reset();
        env = sing = 0.0f;
        gain  = 1.0f;
        slide = 0.0f;
        for (auto& r : ring)
            r.reset();
        for (auto& f : svf)
            f.reset();
        for (auto& f : lp)
            f.reset();
    }
    void update() override
    {
        // After the attack the string opens slowly: the resonance climbs while the note settles
        const float base = (choice(7) == 1 ? 170.0f : 330.0f) * std::pow(4.0f, p(1) - 0.5f);
        const float hz   = base * std::pow(2.0f, 0.4f + 2.3f * p(4) * sing);
        for (auto& f : svf)
            f.set(sr, hz, 0.9f + 4.5f * p(5));
        for (auto& f : lp)
            f.setLowPass(sr, base * std::pow(2.0f, 2.6f + 1.2f * sing), 0.65);
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float thr = dbToGain(-26.0f - 28.0f * p(0)), rise = pole(0.006f + 0.10f * p(3) * p(3));
        const float open = pole(0.09f + 0.16f * p(3)), back = pole(0.055f);
        const float g = (choice(7) == 1 ? 2.1f : 1.5f) * level(2), dry = direct(6), q = 0.55f + 1.1f * p(4);
        for (int i = 0; i < n; ++i)
        {
            const float x = maxAbs(d, numCh, i);
            env += (x - env) * (x > env ? 0.02f : 0.0003f);
            if (pick.process(x, thr))
            {
                sing  = 0.0f;
                gain  = std::min(gain, 0.15f);
                slide = 1.0f;
            }
            sing += ((env > 0.4f * thr ? 1.0f : 0.0f) - sing) * open;
            gain += (1.0f - gain) * rise;
            slide -= slide * back; // the finger slides into the note
            const float at = 0.004f * srF() + 0.0035f * srF() * slide;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                const float in = d[ch][i];
                ring[c].write(in);
                float bp, low;
                svf[c].process(ring[c].read(at), bp, low);
                d[ch][i] = g * gain * (0.55f * lp[c].process(ring[c].read(at)) + q * bp * svf[c].k) + dry * in;
            }
        }
    }
    PickDetector pick;
    std::array<DelayRing, 2> ring;
    std::array<Svf, 2> svf;
    std::array<Biquad, 2> lp;
    float env = 0.0f, sing = 0.0f, gain = 1.0f, slide = 0.0f;
};

/** Body of an upright bass (voice 0) or of a guitar (1 natural, 2 wide, 3 bright): 0 low, 1 high, 2 volume, 3 body, 4 voice */
class BodyFx final : public MiniFx
{
public:
    BodyFx() : MiniFx({ 0.5f, 0.5f, 0.5f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        for (auto& r : ring)
            r.prepare(sr, 0.05);
        pick.prepare(srF());
        tuned = -1.0f;
    }
    void resetEngine() override
    {
        for (auto& row : mode)
            for (auto& f : row)
                f.reset();
        for (auto& row : shelf)
            for (auto& f : row)
                f.reset();
        for (auto& r : ring)
            r.reset();
        click = 0.0f;
        pick.reset();
    }
    void update() override
    {
        // Resonances of the wood: frequency, sharpness, weight
        static constexpr float kModes[4][5][3] = {
            { { 62, 3.0f, 0.9f }, { 104, 5.0f, 1.0f }, { 188, 5.0f, 0.7f }, { 410, 4.0f, 0.35f }, { 900, 3.0f, 0.16f } },
            { { 98, 6.0f, 0.8f }, { 196, 8.0f, 0.8f }, { 395, 7.0f, 0.45f }, { 780, 5.0f, 0.30f }, { 2300, 3.0f, 0.22f } },
            { { 88, 5.0f, 0.9f }, { 172, 7.0f, 0.9f }, { 330, 6.0f, 0.55f }, { 690, 4.0f, 0.32f }, { 2700, 2.5f, 0.24f } },
            { { 110, 6.0f, 0.5f }, { 220, 8.0f, 0.55f }, { 480, 6.0f, 0.40f }, { 1400, 4.0f, 0.36f }, { 3600, 2.2f, 0.42f } }
        };
        kind = std::clamp(choice(4), 0, 3);
        for (std::size_t k = 0; k < 5; ++k)
            weight[k] = kModes[kind][k][2];
        const float now = 10.0f * static_cast<float>(kind) + p(0) + 100.0f * p(1);
        if (std::abs(now - tuned) < 1.0e-5f)
            return;
        tuned = now;
        for (std::size_t c = 0; c < 2; ++c)
        {
            for (std::size_t k = 0; k < 5; ++k)
                mode[c][k].setBandPass(sr, kModes[kind][k][0] * (c == 1 && kind == 2 ? 1.035f : 1.0f), kModes[kind][k][1]);
            shelf[c][0].setLowShelf(sr, kind == 0 ? 120.0 : 180.0, 0.7, -12.0 + 24.0 * p(0));
            shelf[c][1].setHighShelf(sr, kind == 0 ? 1100.0 : 2800.0, 0.7, (kind == 0 ? -18.0 : -12.0) + 24.0 * p(1));
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        static constexpr float kRoom[3] = { 0.0031f, 0.0067f, 0.0109f };
        const float g = level(2) * (kind == 0 ? 1.75f : 1.15f), body = 2.0f * p(3) * (kind == 0 ? 0.9f : 1.0f);
        const float air = kind == 2 ? 0.30f : kind == 0 ? 0.10f : 0.16f;
        for (int i = 0; i < n; ++i)
        {
            if (kind == 0 && pick.process(maxAbs(d, numCh, i), 0.02f))
                click = 0.25f * pick.fast; // the finger leaves a gut string with a knock
            click -= click * 0.004f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                float x = d[ch][i];
                if (kind == 0)
                    x += click * (noise.nextFloat() - 0.5f);
                float wood = 0.0f;
                for (std::size_t k = 0; k < 5; ++k)
                    wood += weight[k] * mode[c][k].process(x);
                float y = 0.72f * x + body * wood;
                float room = 0.0f;
                for (std::size_t k = 0; k < 3; ++k)
                    room += ring[c].read(kRoom[k] * srF() * (c == 1 && kind == 2 ? 1.23f : 1.0f)) * (k == 1 ? -1.0f : 1.0f);
                y += air * room;
                ring[c].write(0.7f * y);
                d[ch][i] = g * shelf[c][1].process(shelf[c][0].process(y));
            }
        }
    }
    std::array<std::array<Biquad, 5>, 2> mode;
    std::array<std::array<Biquad, 2>, 2> shelf;
    std::array<float, 5> weight {};
    std::array<DelayRing, 2> ring;
    PickDetector pick;
    juce::Random noise { 11 };
    int kind = 0;
    float tuned = -1.0f, click = 0.0f;
};

/** 0 sens, 1 depth, 2 tone, 3 resonance, 4 buzz, 5 volume, 6 direct */
class SitarFx final : public MiniFx
{
public:
    SitarFx() : MiniFx({ 0.5f, 0.6f, 0.5f, 0.5f, 0.5f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        for (auto& s : side)
        {
            s.bridge.prepare(sr, 0.02);
            for (auto& r : s.string)
                r.prepare(sr, 0.03);
            s.hp.prepare(sr);
            s.hp.setCutoff(750.0f);
        }
    }
    void resetEngine() override
    {
        env = 0.0f;
        for (auto& s : side)
        {
            s.bridge.reset();
            for (auto& r : s.string)
                r.reset();
            s.damp.fill(0.0f);
            s.hp.reset();
            s.tone.reset();
        }
    }
    void update() override
    {
        for (auto& s : side)
            s.tone.setPeaking(sr, 1200.0 * std::pow(3.0, static_cast<double>(p(2))), 0.9, 3.0 + 6.0 * p(1));
    }
    void render(float* const* d, int numCh, int n) override
    {
        // Sympathetic strings tuned to the key: root, fifth, octave and the octave's fifth
        const float root = 130.81f * std::pow(2.0f, target[kKeyParam] / 12.0f);
        const float len[4] = { srF() / root, srF() / (1.4983f * root), srF() / (2.0f * root), srF() / (2.9966f * root) };
        const float sens = 3.0f * std::pow(16.0f, p(0)), buzz = 3.2f * p(4), depth = p(1), ring = 0.9f + 0.093f * p(3), g = 0.42f * level(5), dry = direct(6);
        for (int i = 0; i < n; ++i)
        {
            const float a = maxAbs(d, numCh, i);
            env += (a - env) * (a > env ? 0.03f : 0.0004f);
            const float m = 1.0f - std::exp(-sens * env); // how hard the string slaps the curved bridge
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto& s = side[static_cast<std::size_t>(ch)];
                const float x = d[ch][i];
                s.bridge.write(x);
                // Touching the bridge shortens the string a little on every swing
                const float bent = s.bridge.read(srF() * (0.0002f + 0.0016f * depth * m * (0.5f + 0.5f * std::tanh(8.0f * x))));
                const float rattle = s.hp.processHighPass(std::tanh(14.0f * m * std::max(0.0f, bent - 0.18f * env) / (env + 0.004f)) * env);
                float strings = 0.0f;
                for (std::size_t k = 0; k < 4; ++k)
                {
                    const float y = s.string[k].read(len[k] - 1.0f);
                    s.damp[k] += (y - s.damp[k]) * 0.62f;
                    s.string[k].write(0.05f * (bent + rattle) + ring * s.damp[k]);
                    strings += y;
                }
                d[ch][i] = g * (s.tone.process((1.0f - 0.45f * depth) * x + depth * bent + buzz * rattle) + 1.3f * p(3) * strings) + dry * x;
            }
        }
    }
    struct Side
    {
        DelayRing bridge;
        std::array<DelayRing, 4> string;
        std::array<float, 4> damp {};
        OnePoleTPT hp;
        Biquad tone;
    };
    std::array<Side, 2> side;
    float env = 0.0f;
};

/** 0 saw or square, 1 cutoff, 2 resonance, 3 sens, 4 decay, 5 depth, 6 volume, 7 direct, 8 bass */
class SynthFx final : public MiniFx
{
public:
    SynthFx() : MiniFx({ 0.0f, 0.4f, 0.4f, 0.5f, 0.5f, 0.6f, 0.5f, 0.0f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        tracker.prepare(sr);
        pick.prepare(srF());
    }
    void resetEngine() override
    {
        tracker.reset();
        pick.reset();
        vcf[0].reset();
        vcf[1].reset();
        env = sweep = gate = phase = sub = 0.0f;
        hz  = goal = 220.0f;
    }
    void update() override {}
    static float blep(float t, float dt) noexcept
    {
        if (t < dt)
        {
            t /= dt;
            return t + t - t * t - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            t = (t - 1.0f) / dt;
            return t * t + t + t + 1.0f;
        }
        return 0.0f;
    }
    void render(float* const* d, int numCh, int n) override
    {
        const bool square = choice(0) == 1, bass = choice(8) == 1;
        const float cut = (bass ? 70.0f : 130.0f) * std::pow(40.0f, p(1)), q = 0.7f * std::pow(16.0f, p(2));
        const float dec = pole(0.05f * std::pow(30.0f, p(4))), g = 1.3f * level(6), dry = direct(7), glide = pole(0.006f);
        const float sens = 4.0f * std::pow(12.0f, p(3));
        for (int i = 0; i < n; ++i)
        {
            const float x = monoOf(d, numCh, i), a = std::abs(x);
            if (tracker.push(x) && tracker.frequency() > 0.0f)
                goal = tracker.frequency();
            hz += (goal - hz) * glide;
            env += (a - env) * (a > env ? 0.01f : 0.0005f);
            if (pick.process(x, 0.006f))
                sweep = std::min(1.0f, sens * std::max(env, pick.fast));
            sweep -= sweep * dec;
            gate += ((env > 0.0025f && tracker.frequency() > 0.0f ? 1.0f : 0.0f) - gate) * 0.002f;
            const float dt = std::clamp(hz / srF(), 1.0e-5f, 0.4f);
            phase += dt;
            phase -= std::floor(phase);
            float o = 2.0f * phase - 1.0f - blep(phase, dt);
            if (square)
            {
                float half = phase + 0.5f;
                half -= std::floor(half);
                o -= 2.0f * half - 1.0f - blep(half, dt);
            }
            if (bass)
            {
                sub += 0.5f * dt;
                sub -= std::floor(sub);
                o = 0.8f * o + 0.6f * Lfo::sine(sub);
            }
            if ((i & 7) == 0)
                for (auto& f : vcf)
                    f.set(sr, std::min(cut * std::pow(2.0f, 5.0f * p(5) * sweep), 14000.0f), q);
            float bp, lp, bp2, lp2;
            vcf[0].process(o, bp, lp);
            vcf[1].process(lp * std::sqrt(vcf[0].k), bp2, lp2);
            const float y = (square ? 0.72f : 1.0f) * g * std::tanh(1.4f * lp2) * std::min(0.5f, 1.5f * env) * gate;
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] = y + dry * d[ch][i];
        }
    }
    PitchTracker tracker;
    PickDetector pick;
    std::array<Svf, 2> vcf;
    float env = 0.0f, sweep = 0.0f, gate = 0.0f, phase = 0.0f, sub = 0.0f, hz = 220.0f, goal = 220.0f;
};

// ------------------------------------------------------------------------- equalizers and wahs
/** Ten octaves from 31.5 Hz to 16 kHz, 20 dB each way, and the volume. */
class GraphicEqFx final : public MiniFx
{
public:
    GraphicEqFx() : MiniFx({ 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f }) {}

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
        for (std::size_t k = 0; k < 10; ++k)
        {
            const double hz = std::min(31.25 * std::pow(2.0, static_cast<double>(k)), sr * 0.42);
            for (auto& row : f)
                row[k].setPeaking(sr, hz, 1.2, -20.0 + 40.0 * p(static_cast<int>(k)));
        }
        out = dbToGain(-20.0f + 40.0f * p(10));
    }
    void render(float* const* d, int numCh, int n) override
    {
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
            {
                float x = d[ch][i];
                for (auto& q : f[static_cast<std::size_t>(ch)])
                    x = q.process(x);
                d[ch][i] = out * x;
            }
    }
    std::array<std::array<Biquad, 10>, 2> f;
    float out = 1.0f;
};

/** 0 low cut, 1 low, 2 low-mid Hz, 3 its Q, 4 its gain, 5 high-mid Hz, 6 Q, 7 gain, 8 high, 9 high cut, 10 volume */
class FullEqFx final : public MiniFx
{
public:
    FullEqFx() : MiniFx({ 0.0f, 0.5f, 0.35f, 0.3f, 0.5f, 0.65f, 0.3f, 0.5f, 0.5f, 1.0f, 0.5f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override
    {
        for (auto& row : f)
            for (auto& q : row)
                q.reset();
    }
    [[nodiscard]] static double midHz(float v) { return 20.0 * std::pow(800.0, static_cast<double>(v)); }
    void update() override
    {
        auto db = [this](int i) { return -20.0 + 40.0 * p(i); };
        auto q  = [this](int i) { return 0.5 * std::pow(32.0, static_cast<double>(p(i))); };
        for (auto& row : f)
        {
            row[0].setHighPass(sr, 10.0 * std::pow(80.0, static_cast<double>(p(0))), 0.707);
            row[1].setLowShelf(sr, 110.0, 0.75, db(1));
            row[2].setPeaking(sr, std::min(midHz(p(2)), sr * 0.42), q(3), db(4));
            row[3].setPeaking(sr, std::min(midHz(p(5)), sr * 0.42), q(6), db(7));
            row[4].setHighShelf(sr, 3600.0, 0.7, db(8));
            row[5].setLowPass(sr, std::min(630.0 * std::pow(32.0, static_cast<double>(p(9))), sr * 0.45), 0.707);
        }
        out = dbToGain(-20.0f + 40.0f * p(10));
    }
    void render(float* const* d, int numCh, int n) override
    {
        const bool low = p(0) > 0.005f, high = p(9) < 0.995f;
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
            {
                auto& row = f[static_cast<std::size_t>(ch)];
                const float cut = row[0].process(d[ch][i]);
                float x = low ? cut : d[ch][i];
                for (std::size_t k = 1; k < 5; ++k)
                    x = row[k].process(x);
                const float top = row[5].process(x);
                d[ch][i] = out * (high ? top : x);
            }
    }
    std::array<std::array<Biquad, 6>, 2> f;
    float out = 1.0f;
};

/** The original's pedal wahs: 0 position, 1 type, 2 volume, 3 direct */
class WahFx final : public MiniFx
{
public:
    WahFx() : MiniFx({ 0.5f, 0.0f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override {}
    void resetEngine() override
    {
        for (auto& f : svf)
            f.reset();
    }
    void update() override
    {
        struct Voice { float lo, hi, q, low, drive, gain; };
        static constexpr Voice kVoice[7] = {
            { 420, 2200, 5.0f, 0.10f, 1.3f, 0.75f },  // cry
            { 340, 1900, 3.6f, 0.22f, 0.8f, 0.78f },  // vo
            { 240, 1700, 3.4f, 0.45f, 1.2f, 0.83f },  // fat
            { 480, 2600, 2.0f, 0.20f, 0.5f, 0.72f },  // light
            { 230, 2300, 4.6f, 0.18f, 1.0f, 0.82f },  // 7 string
            { 320, 2700, 11.0f, 0.06f, 1.0f, 0.82f }, // reso
            { 140, 1100, 3.6f, 0.50f, 0.6f, 1.05f }   // bass
        };
        const auto& v = kVoice[std::clamp(choice(1), 0, 6)];
        for (auto& f : svf)
            f.set(sr, v.lo * std::pow(v.hi / v.lo, p(0)), v.q);
        low   = v.low;
        drive = 0.5f + v.drive;
        gain  = v.gain;
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float g = gain * level(2), dry = direct(3);
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto& f = svf[static_cast<std::size_t>(ch)];
            for (int i = 0; i < n; ++i)
            {
                float bp, lp;
                const float x = d[ch][i];
                f.process(x, bp, lp);
                const float y = 2.1f * bp * std::sqrt(f.k) + low * lp;
                d[ch][i] = g * std::tanh(drive * y) / drive + dry * x;
            }
        }
    }
    std::array<Svf, 2> svf;
    float low = 0.1f, drive = 1.0f, gain = 1.0f;
};

/** 0 mode, 1 depth, 2 rise, 3 hold, 4 feedback, 5 octave feedback, 6 vibrato speed, 7 vibrato depth */
class FeedbackerFx final : public MiniFx
{
public:
    FeedbackerFx() : MiniFx({ 0.0f, 0.5f, 0.4f, 1.0f, 0.5f, 0.3f, 0.5f, 0.2f }) {}

private:
    void prepareEngine() override
    {
        tracker.prepare(sr);
        pick.prepare(srF());
    }
    void resetEngine() override
    {
        tracker.reset();
        pick.reset();
        for (auto& f : svf)
            f.reset();
        lfo.phase = one.phase = two.phase = 0.0f;
        grow = growOct = env = loop = 0.0f;
        hz   = 220.0f;
    }
    void update() override
    {
        for (auto& f : svf)
            f.set(sr, 2.0f * hz, 14.0f);
    }
    void render(float* const* d, int numCh, int n) override
    {
        const bool osc = choice(0) == 1, held = choice(3) == 1;
        const float rise = pole(0.15f * std::pow(16.0f, p(2))), fall = pole(0.12f), depth = p(1);
        const float vibInc = 2.0f * std::pow(5.0f, p(6)) / srF(), vib = 0.03f * p(7);
        for (int i = 0; i < n; ++i)
        {
            const float x = monoOf(d, numCh, i), a = std::abs(x);
            if (tracker.push(x) && tracker.frequency() > 0.0f)
            {
                const float f = tracker.frequency();
                steady = std::abs(f / hz - 1.0f) < 0.04f ? steady + 1 : 0;
                if (steady == 0 || steady > 3)
                    hz = f;
            }
            env += (a - env) * (a > env ? 0.01f : 0.0004f);
            if (pick.process(x, 0.02f))
                grow = growOct = 0.0f;
            const bool sounding = held && env > 0.0025f && steady > 6;
            grow += ((sounding ? 1.0f : 0.0f) - grow) * (sounding ? rise : fall);
            growOct += ((sounding && grow > 0.5f ? 1.0f : 0.0f) - growOct) * (sounding ? rise : fall);
            const float amp = std::min(0.35f, 1.6f * env + 0.01f);
            float y;
            if (osc)
            {
                const float f = hz * (1.0f + vib * Lfo::sine(lfo.step(vibInc))) / srF();
                y = 1.5f * amp * (p(4) * grow * Lfo::sine(one.step(f)) + p(5) * growOct * Lfo::sine(two.step(2.0f * f)));
            }
            else
            {
                // The string's second harmonic goes round a saturated loop, like an amp too close
                float bp, lp, bp2;
                svf[0].process(x + 0.75f * loop, bp, lp);
                svf[1].process(bp * svf[0].k, bp2, lp);
                loop = amp * std::tanh(3.0f * bp2 * svf[1].k / amp);
                y    = 1.1f * loop * grow;
            }
            const float mix = osc ? 1.0f : 2.0f * depth, keep = 1.0f - 0.6f * grow * (osc ? 0.5f : depth);
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] = keep * d[ch][i] + mix * y;
        }
    }
    PitchTracker tracker;
    PickDetector pick;
    std::array<Svf, 2> svf;
    Lfo lfo, one, two;
    int steady = 0;
    float grow = 0.0f, growOct = 0.0f, env = 0.0f, loop = 0.0f, hz = 220.0f;
};

// --------------------------------------------------------------------------------- modulations
/** 0 speed, 1 depth, 2 volume, 3 mono / direct and effect / stereo, 4 pre-delay, 5 tone, 6 direct */
class ChorusFx final : public MiniFx
{
public:
    ChorusFx() : MiniFx({ 0.4f, 0.5f, 0.5f, 2.0f, 0.3f, 0.6f, 0.5f }) {}

private:
    void prepareEngine() override
    {
        ring.prepare(sr, 0.08);
        for (auto& f : lp)
            f.prepare(sr);
    }
    void resetEngine() override
    {
        ring.reset();
        lfo.phase = 0.0f;
        for (auto& f : lp)
            f.reset();
    }
    void update() override
    {
        for (auto& f : lp)
            f.setCutoff(1800.0f * std::pow(8.0f, p(5)));
    }
    void render(float* const* d, int numCh, int n) override
    {
        const int kind  = choice(3);
        const float hz  = 0.1f * std::pow(80.0f, p(0)), inc = hz / srF();
        const float dep = std::min(0.0045f, 0.0045f * p(1) / std::max(0.35f, hz)) * srF(), pre = (0.006f + 0.03f * p(4)) * srF();
        const float wet = 1.02f * level(2), dry = 1.4f * p(6);
        for (int i = 0; i < n; ++i)
        {
            ring.write(monoOf(d, numCh, i));
            const float ph = lfo.step(inc);
            const float a = lp[0].processLowPass(ring.read(pre + dep * Lfo::sine(ph)));
            const float b = lp[1].processLowPass(ring.read(pre + dep * Lfo::sine(ph + 0.25f)));
            if (numCh < 2 || kind == 0)
            {
                for (int ch = 0; ch < numCh; ++ch)
                    d[ch][i] = dry * d[ch][i] + 0.72f * wet * a;
            }
            else if (kind == 1) // the sound on one side, the moving copy on the other
            {
                d[0][i] *= 1.42f * dry;
                d[1][i] = 1.0f * wet * a;
            }
            else
            {
                d[0][i] = dry * d[0][i] + 0.72f * wet * a;
                d[1][i] = dry * d[1][i] + 0.72f * wet * b;
            }
        }
    }
    DelayRing ring;
    std::array<OnePoleTPT, 2> lp;
    Lfo lfo;
};

/** Flanger that leaves the lows of a bass alone: 0 speed, 1 depth, 2 resonance, 3 manual, 4 volume, 5 crossover, 6 direct */
class BassFlangerFx final : public MiniFx
{
public:
    BassFlangerFx() : MiniFx({ 0.35f, 0.6f, 0.4f, 0.4f, 0.5f, 0.35f, 0.5f }) {}

private:
    void prepareEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            ring[c].prepare(sr, 0.03);
            split[c].prepare(sr);
        }
    }
    void resetEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            ring[c].reset();
            split[c].reset();
            fb[c] = 0.0f;
        }
        lfo.phase = 0.0f;
    }
    void update() override
    {
        for (auto& f : split)
            f.setCutoff(60.0f * std::pow(12.0f, p(5)));
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float inc = 0.05f * std::pow(200.0f, p(0)) / srF(), mid = 0.0006f * std::pow(14.0f, 1.0f - p(3)) * srF();
        const float res = 0.88f * p(2), g = 0.82f * level(4), wet = 0.95f, dry = 1.6f * p(6);
        for (int i = 0; i < n; ++i)
        {
            const float ph = lfo.step(inc);
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                const float del = std::clamp(mid * std::pow(2.0f, 2.2f * p(1) * Lfo::tri(ph + (ch == 1 ? 0.12f : 0.0f))), 3.0f, 0.025f * srF());
                float low, high;
                split[c].processSplit(d[ch][i], low, high);
                ring[c].write(high + res * fb[c]);
                fb[c]    = std::tanh(ring[c].read(del));
                d[ch][i] = g * (low * 1.1f + dry * high + wet * fb[c]);
            }
        }
    }
    std::array<DelayRing, 2> ring;
    std::array<OnePoleTPT, 2> split;
    std::array<float, 2> fb {};
    Lfo lfo;
};

/** Four plain stages. 0 speed, 1 depth, 2 volume, 3 resonance, 4 manual, 5 bass or script */
class VintagePhaserFx final : public MiniFx
{
public:
    VintagePhaserFx() : MiniFx({ 0.35f, 0.7f, 0.5f, 0.0f, 0.5f, 0.0f }) {}

private:
    void prepareEngine() override
    {
        for (auto& f : split)
        {
            f.prepare(sr);
            f.setCutoff(150.0f);
        }
    }
    void resetEngine() override
    {
        lfo.phase = 0.0f;
        for (auto& r : z)
            r.fill(0.0f);
        fb.fill(0.0f);
        for (auto& f : split)
            f.reset();
    }
    void update() override {}
    void render(float* const* d, int numCh, int n) override
    {
        const bool bass = choice(5) == 1;
        const float inc = 0.06f * std::pow(130.0f, p(0)) / srF(), mid = (bass ? 260.0f : 420.0f) * std::pow(5.0f, p(4) - 0.5f);
        const float res = 0.8f * p(3), g = 1.16f * level(2);
        for (int i = 0; i < n; ++i)
        {
            const float ph = lfo.step(inc);
            if ((i & 7) == 0)
            {
                const float t = std::tan(kPi * std::min(mid * std::pow(2.0f, 2.0f * p(1) * Lfo::tri(ph)), 0.4f * srF()) / srF());
                a = (t - 1.0f) / (t + 1.0f);
            }
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                float low = 0.0f, x = d[ch][i];
                if (bass)
                {
                    float high;
                    split[c].processSplit(x, low, high);
                    x = high;
                }
                float y = x - res * fb[c];
                for (auto& s : z[c])
                {
                    const float o = a * y + s;
                    s = y - a * o;
                    y = o;
                }
                fb[c]    = std::tanh(y);
                d[ch][i] = g * (0.62f * (x + y) + 0.9f * low);
            }
        }
    }
    std::array<std::array<float, 4>, 2> z {};
    std::array<float, 2> fb {};
    std::array<OnePoleTPT, 2> split;
    Lfo lfo;
    float a = -0.9f;
};

/** Ring modulator that keeps its distance from the note: 0 interval, 1 effect, 2 direct, 3 tone */
class SmartRingFx final : public MiniFx
{
public:
    SmartRingFx() : MiniFx({ 0.5f, 0.6f, 0.4f, 0.7f }) {}

private:
    void prepareEngine() override
    {
        tracker.prepare(sr);
        for (auto& f : lp)
            f.prepare(sr);
    }
    void resetEngine() override
    {
        tracker.reset();
        osc.phase = 0.0f;
        hz = goal = 220.0f;
        for (auto& f : lp)
            f.reset();
    }
    void update() override
    {
        for (auto& f : lp)
            f.setCutoff(900.0f * std::pow(14.0f, p(3)));
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float ratio = 0.25f * std::pow(16.0f, p(0)), glide = pole(0.008f);
        for (int i = 0; i < n; ++i)
        {
            if (tracker.push(monoOf(d, numCh, i)) && tracker.frequency() > 0.0f)
                goal = tracker.frequency();
            hz += (goal - hz) * glide;
            const float o = 1.4142f * Lfo::sine(osc.step(std::min(0.4f, ratio * hz / srF())));
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] = 1.5f * p(1) * lp[static_cast<std::size_t>(ch)].processLowPass(o * d[ch][i]) + 1.4f * p(2) * d[ch][i];
        }
    }
    PitchTracker tracker;
    std::array<OnePoleTPT, 2> lp;
    Lfo osc;
    float hz = 220.0f, goal = 220.0f;
};

// ------------------------------------------------------------------------------ delay and reverb
/**
 * 0 volume, 1 repeats, 2 time, 3 type, 4 colour (tone or what the type adds), 5 hold for the types with a switch, 6 direct.
 * Types: pan, bin echo, giga, vintage digital, slow attack, warp, twist, glitch.
 */
class DelayFx final : public MiniFx
{
public:
    DelayFx() : MiniFx({ 0.5f, 0.35f, 0.6f, 0.0f, 0.5f, 0.0f, 0.5f }) {}

private:
    enum Type { Pan, Bin, Giga, Vintage, Slow, Warp, Twist, Glitch };
    void prepareEngine() override
    {
        for (auto& s : side)
        {
            s.ring.prepare(sr, 2.2);
            s.lp.prepare(sr);
            s.hp.prepare(sr);
        }
        pick.prepare(srF());
        verb.prepare(sr);
    }
    void resetEngine() override
    {
        for (auto& s : side)
        {
            s.ring.reset();
            s.lp.reset();
            s.hp.reset();
            s.held = 0.0f;
        }
        verb.reset();
        pick.reset();
        time  = goal();
        swell = 0.0f;
        push  = spin = 0.0f;
        wow.phase = flutter.phase = turn.phase = 0.0f;
        crush = grain = 0.0f;
    }
    [[nodiscard]] float goal() const noexcept { return 0.02f * std::pow(100.0f, target[2]) * srF(); }
    void update() override
    {
        kind = std::clamp(choice(3), 0, 7);
        const float c = p(4);
        float top = 9000.0f, bottom = 40.0f;
        if (kind == Bin)          { top = 2600.0f * std::pow(3.0f, c); bottom = 130.0f; }
        else if (kind == Vintage) { top = 2800.0f * std::pow(3.0f, c); bottom = 60.0f; }
        else if (kind == Pan || kind == Giga || kind == Slow) top = 1500.0f * std::pow(9.0f, c);
        for (auto& s : side)
        {
            s.lp.setCutoff(top);
            s.hp.setCutoff(bottom);
        }
        const float dt = static_cast<float>(kStep) / srF();
        const float want = choice(5) == 1 ? 1.0f : 0.0f;
        push += (want - push) * std::min(1.0f, dt / 0.5f);
        if (kind == Warp)
            verb.set(0.86f, 0.35f, 0.5f * push);
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float wet = 1.6f * std::pow(p(0), 1.3f), dry = direct(6), c = p(4);
        float back = 0.97f * p(1);
        if (kind == Warp || kind == Twist)
            back += (0.985f - back) * push;
        const float glide = pole(0.09f), srNow = srF(), g0 = goal();
        const float rise = 1.0f / ((0.03f + 0.5f * c) * srNow), bits = std::exp2(11.0f), hold = std::min(1.0f, 15000.0f / srNow);
        float echo[2][kStep] {};
        for (int i = 0; i < n; ++i)
        {
            time += (g0 - time) * glide;
            const float in = monoOf(d, numCh, i);
            float at = time;
            if (kind == Bin) // a drum that never turns quite evenly
                at += srNow * (0.00055f * Lfo::sine(wow.step(1.1f / srNow)) + 0.00010f * Lfo::sine(flutter.step(6.3f / srNow))) * (0.4f + 1.2f * c);
            else if (kind == Warp)
                at += srNow * 0.004f * c * Lfo::sine(wow.step(0.6f / srNow));
            else if (kind == Twist) // the head runs away while the switch is held
            {
                spin += (push * (0.6f + 3.4f * c) - spin) * 0.0002f;
                at = std::max(0.02f * srNow, at * (1.0f - 0.45f * push * (0.5f + 0.5f * Lfo::sine(turn.step(spin * 1.6f / srNow)))));
            }
            if (kind == Slow)
            {
                if (pick.process(in, 0.01f))
                    swell = 0.0f;
                swell = std::min(1.0f, swell + rise);
            }
            if (kind == Glitch)
            {
                // A short slice taken again and again, like a stuck disc
                const float slice = std::max(0.02f, 0.18f - 0.16f * c) * srNow;
                grain += 1.0f;
                if (grain >= slice)
                    grain -= slice;
                const float turnNo = time > slice ? std::floor(time / slice) : 1.0f;
                at = std::min(slice * turnNo, time);
                at = choice(5) == 1 ? slice : at;
            }
            crush += hold;
            const bool sample = crush >= 1.0f;
            if (sample)
                crush -= 1.0f;
            for (std::size_t s = 0; s < 2; ++s)
            {
                auto& me = side[s];
                float y  = me.ring.read(at);
                if (kind == Bin) // four heads, the later ones softer
                    y = 0.55f * y + 0.35f * me.ring.read(at * 0.75f) + 0.28f * me.ring.read(at * 0.5f) + 0.2f * me.ring.read(at * 0.25f);
                if (kind == Vintage)
                {
                    if (sample)
                        me.held = std::round(std::tanh(1.2f * y) / 1.2f * bits) / bits;
                    y = me.held;
                }
                if (kind == Glitch)
                {
                    const float slice = std::max(0.02f, 0.18f - 0.16f * c) * srNow, edge = 0.002f * srNow;
                    y *= std::min(1.0f, std::min(grain, slice - grain) / edge);
                }
                echo[s][i] = me.hp.processHighPass(me.lp.processLowPass(y));
            }
            const float x = in * (kind == Slow ? swell * swell : 1.0f) * ((kind == Warp || kind == Twist) ? 1.0f - 0.7f * push : 1.0f);
            if (kind == Pan) // the repeats go from one side to the other
            {
                side[0].ring.write(x + back * echo[1][i]);
                side[1].ring.write(back > 0.0f ? echo[0][i] : 0.0f);
            }
            else
                for (std::size_t s = 0; s < 2; ++s)
                    side[s].ring.write(std::tanh(x + back * echo[s][i]));
        }
        if (kind == Warp && push > 0.001f)
        {
            float* w[2] = { echo[0], echo[1] };
            verb.run(w, 2, n);
        }
        for (int ch = 0; ch < numCh; ++ch)
            for (int i = 0; i < n; ++i)
                d[ch][i] = dry * d[ch][i] + wet * (numCh > 1 ? echo[ch][i] : 0.7f * (echo[0][i] + echo[1][i]));
    }
    struct Side
    {
        DelayRing ring;
        OnePoleTPT lp, hp;
        float held = 0.0f;
    };
    std::array<Side, 2> side;
    PickDetector pick;
    Ambience verb;
    Lfo wow, flutter, turn;
    int kind = 0;
    float time = 1000.0f, swell = 0.0f, push = 0.0f, spin = 0.0f, crush = 0.0f, grain = 0.0f;
};

/** 0 volume, 1 time, 2 pre-delay, 3 low cut, 4 high cut, 5 type, 6 direct. Types: small and large room, small and medium hall, ambience. */
class StudioVerbFx final : public MiniFx
{
public:
    StudioVerbFx() : MiniFx({ 0.4f, 0.5f, 0.1f, 0.2f, 0.7f, 1.0f, 0.5f }) {}

private:
    static constexpr int kLines = 8;
    void prepareEngine() override
    {
        for (auto& l : line)
            l.prepare(sr, 0.19);
        for (auto& l : diffuse)
            l.prepare(sr, 0.03);
        pre.prepare(sr, 0.22);
        for (std::size_t c = 0; c < 2; ++c)
        {
            lo[c].prepare(sr);
            hi[c].prepare(sr);
        }
    }
    void resetEngine() override
    {
        for (auto& l : line)
            l.reset();
        for (auto& l : diffuse)
            l.reset();
        pre.reset();
        damp.fill(0.0f);
        lfo.phase = 0.0f;
        for (std::size_t c = 0; c < 2; ++c)
        {
            lo[c].reset();
            hi[c].reset();
        }
        size = shape().size;
    }
    struct Shape { float size, seconds, damp, early, late; };
    [[nodiscard]] Shape shape() const noexcept
    {
        static constexpr Shape kShapes[5] = {
            { 0.30f, 0.55f, 0.42f, 0.7f, 1.05f }, { 0.52f, 1.1f, 0.36f, 0.6f, 1.0f }, { 0.75f, 1.9f, 0.22f, 0.35f, 0.95f },
            { 1.0f, 2.8f, 0.30f, 0.25f, 0.95f }, { 0.22f, 0.28f, 0.18f, 1.1f, 0.8f }
        };
        return kShapes[std::clamp(choice(5), 0, 4)];
    }
    void update() override
    {
        const auto s = shape();
        size += (s.size - size) * 0.02f;
        const float seconds = s.seconds * std::pow(6.0f, p(1) - 0.5f);
        static constexpr float kLen[kLines] = { 0.0397f, 0.0451f, 0.0533f, 0.0617f, 0.0719f, 0.0829f, 0.0967f, 0.1123f };
        for (std::size_t k = 0; k < kLines; ++k)
        {
            len[k] = kLen[k] * size * srF();
            fb[k]  = std::pow(10.0f, -3.0f * kLen[k] * size / seconds);
        }
        soft  = 1.0f - s.damp;
        early = s.early;
        late  = s.late * std::pow(0.9f / std::max(0.2f, seconds), 0.25f);
        for (std::size_t c = 0; c < 2; ++c)
        {
            lo[c].setCutoff(20.0f * std::pow(40.0f, p(3)));
            hi[c].setCutoff(700.0f * std::pow(24.0f, p(4)));
        }
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float wet = 2.6f * std::pow(p(0), 1.3f), dry = direct(6), wait = 0.2f * p(2) * srF();
        static constexpr float kTaps[2][4] = { { 0.0043f, 0.0117f, 0.0191f, 0.0273f }, { 0.0061f, 0.0101f, 0.0213f, 0.0289f } };
        static constexpr float kAp[4] = { 0.0049f, 0.0037f, 0.0123f, 0.0089f };
        for (int i = 0; i < n; ++i)
        {
            pre.write(monoOf(d, numCh, i));
            float x = pre.read(wait);
            for (std::size_t k = 0; k < 4; ++k)
            {
                const float z = diffuse[k].read(kAp[k] * srF());
                const float v = x - 0.62f * z;
                diffuse[k].write(v);
                x = z + 0.62f * v;
            }
            const float move = 5.0f * Lfo::sine(lfo.step(0.7f / srF()));
            std::array<float, kLines> y;
            float sum = 0.0f;
            for (std::size_t k = 0; k < kLines; ++k)
            {
                const float o = line[k].read(len[k] + (k % 2 == 0 ? move : -move));
                damp[k] += (o - damp[k]) * soft;
                y[k] = damp[k] * fb[k];
                sum += y[k];
            }
            sum *= 2.0f / kLines; // Householder: every line feeds every other
            for (std::size_t k = 0; k < kLines; ++k)
                line[k].write(x + y[k] - sum);
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                float first = 0.0f, tail = 0.0f;
                for (const float t : kTaps[c])
                    first += pre.read(wait + t * srF());
                for (std::size_t k = 0; k < kLines; ++k)
                    tail += y[k] * (((k >> (1 + c)) & 1u) != 0u ? -1.0f : 1.0f) * (k % 2 == c ? 1.2f : 0.8f);
                const float r = lo[c].processHighPass(hi[c].processLowPass(0.35f * early * first + 0.42f * late * tail));
                d[ch][i] = dry * d[ch][i] + wet * r;
            }
        }
    }
    std::array<DelayRing, kLines> line;
    std::array<DelayRing, 4> diffuse;
    DelayRing pre;
    std::array<OnePoleTPT, 2> lo, hi;
    std::array<float, kLines> damp {}, len {}, fb {};
    Lfo lfo;
    float size = 0.5f, soft = 0.6f, early = 0.5f, late = 1.0f;
};

} // namespace

std::unique_ptr<ExtraPedal> createExtraFx(FxEngine e)
{
    switch (e)
    {
        case FxEngine::Comp:          return std::make_unique<CompFx>();
        case FxEngine::Harmonist:     return std::make_unique<HarmonistFx>();
        case FxEngine::PolyOctave:    return std::make_unique<OctaveFx>();
        case FxEngine::Bend:          return std::make_unique<BendFx>();
        case FxEngine::Defretter:     return std::make_unique<DefretterFx>();
        case FxEngine::Body:          return std::make_unique<BodyFx>();
        case FxEngine::Sitar:         return std::make_unique<SitarFx>();
        case FxEngine::Synth:         return std::make_unique<SynthFx>();
        case FxEngine::GraphicEq:     return std::make_unique<GraphicEqFx>();
        case FxEngine::FullEq:        return std::make_unique<FullEqFx>();
        case FxEngine::WahTypes:      return std::make_unique<WahFx>();
        case FxEngine::Feedbacker:    return std::make_unique<FeedbackerFx>();
        case FxEngine::Chorus:        return std::make_unique<ChorusFx>();
        case FxEngine::BassFlanger:   return std::make_unique<BassFlangerFx>();
        case FxEngine::VintagePhaser: return std::make_unique<VintagePhaserFx>();
        case FxEngine::SmartRing:     return std::make_unique<SmartRingFx>();
        case FxEngine::DelayTypes:    return std::make_unique<DelayFx>();
        case FxEngine::StudioVerb:    return std::make_unique<StudioVerbFx>();
        default:                      return nullptr;
    }
}

} // namespace BossBD2Sim::DSP::ex4
