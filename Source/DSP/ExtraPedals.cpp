#include "ExtraPedals.h"

#include "Amp/AmpDsp.h"
#include "AnalogModels.h"
#include "BossAC2.h"
#include "BossRC5.h"
#include "LoudnessTables.h"
#include "SpliceShifter.h"

#include <algorithm>
#include <cmath>
#include <juce_dsp/juce_dsp.h>
#include <numbers>

namespace BossBD2Sim::DSP
{

// ---------------------------------------------------------------------------------------------
// Base

float ExtraPedal::levelGain(float knob) noexcept
{
    return knob <= 0.0f ? 0.0f : std::pow(knob * 2.0f, 1.65f);
}

void ExtraPedal::prepare(double sampleRate, int, int numChannels)
{
    sr          = std::max(8000.0, sampleRate);
    channels    = std::clamp(numChannels, 1, 2);
    smoothCoeff = 1.0f - std::exp(-static_cast<float>(kStep) / static_cast<float>(0.012 * sr));
    mix.reset(sr, 0.008);
    prepareEngine();
    reset();
}

void ExtraPedal::reset()
{
    snap();
    mix.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    idle = true;
    resetEngine();
}

void ExtraPedal::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    if (bypassed && !mix.isSmoothing())
    {
        idle = true;
        whileOff();
        return;
    }
    if (idle)
    {
        idle = false;
        snap();
        resetEngine();
    }

    const int numCh = std::min(buffer.getNumChannels(), channels);
    const int total = buffer.getNumSamples();
    if (numCh <= 0)
        return;

    float dry[2][kStep];
    float* ptr[2] = { nullptr, nullptr };
    for (int pos = 0; pos < total; pos += kStep)
    {
        const int n = std::min(kStep, total - pos);
        for (std::size_t i = 0; i < smooth.size(); ++i)
        {
            smooth[i] += (target[i] - smooth[i]) * smoothCoeff;
            if (std::abs(target[i] - smooth[i]) < 1.0e-5f)
                smooth[i] = target[i];
        }
        for (int ch = 0; ch < numCh; ++ch)
        {
            ptr[ch] = buffer.getWritePointer(ch) + pos;
            std::copy_n(ptr[ch], n, dry[ch]);
        }

        update();
        render(ptr, numCh, n);

        const bool fading = mix.isSmoothing();
        for (int i = 0; i < n; ++i)
        {
            const float m = fading ? mix.getNextValue() : 1.0f;
            for (int ch = 0; ch < numCh; ++ch)
            {
                float y = ptr[ch][i];
                if (!std::isfinite(y))
                    y = 0.0f;
                ptr[ch][i] = fading ? dry[ch][i] + m * (y - dry[ch][i]) : y;
            }
        }
    }
}

namespace
{

constexpr float kVolts = VoltageCalibration::kDigitalToVolts;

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
        trim.beginBlock(LoudnessTables::kExtraDrive[static_cast<std::size_t>(curveBase + curveOffset())], p(driveIdx), n);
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

/** DS-1: transistor booster, op-amp into hard silicon clipping, tilt tone with the mid scoop. */
class DS1Engine final : public DrivePedal
{
public:
    DS1Engine() : DrivePedal(2, 1, 0) {}

private:
    void prepareCircuit() override
    {
        setPole(osr, 33.0f, inHp);
        setPole(osr, 72.0f, opHp);
        setPole(osr, 7200.0f, clipLp);
        setPole(sr, 234.0f, toneLp);
        setPole(sr, 1063.0f, toneHp);
    }
    void resetCircuit() override { resetAll(inHp, opHp, clipLp, toneLp, toneHp); }
    void update() override
    {
        opGain = 1.0f + 21.0f * std::pow(p(2), 1.8f);
        t      = p(0);
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float booster = diodeAsym(9.0f * inHp[i].processHighPass(v), 3.6f, 2.9f);
        const float amp     = diode(opGain * opHp[i].processHighPass(booster), 4.2f);
        return clipLp[i].processLowPass(diode(amp, 0.62f));
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        return 1.6f * ((1.0f - t) * toneLp[i].processLowPass(v) + t * toneHp[i].processHighPass(v));
    }
    Poles inHp, opHp, clipLp, toneLp, toneHp;
    float opGain = 10.0f, t = 0.5f;
};

/** DS-2: Turbo I is flat and warm; Turbo II drives a mid peak around 900 Hz into the clipper. */
class DS2Engine final : public DrivePedal
{
public:
    DS2Engine() : DrivePedal(2, 0, 1) {}

private:
    [[nodiscard]] int curveOffset() const noexcept override { return turbo ? 1 : 0; }
    void prepareCircuit() override
    {
        setPole(osr, 60.0f, inHp);
        setPole(osr, 90.0f, midHp);
        setPole(osr, 6200.0f, clipLp);
        setPole(sr, 2000.0f, toneLp);
        for (std::size_t i = 0; i < 2; ++i)
            peak[i].setPeaking(osr, 900.0, 1.3, 13.0);
        for (auto& f : postPeak)
            f.setPeaking(sr, 950.0, 0.9, 5.0);
    }
    void resetCircuit() override { resetAll(inHp, midHp, clipLp, toneLp, peak, postPeak); }
    void update() override
    {
        turbo = choice(3) == 1;
        gain  = 3.0f + (turbo ? 95.0f : 60.0f) * std::pow(p(2), 1.8f);
        for (auto& f : toneLp)
            f.setCutoff(700.0f * std::pow(9.0f, p(1)));
        bright = p(1);
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        float x = inHp[i].processHighPass(v);
        const float pk = peak[i].process(x); // kept running so switching TURBO does not click
        if (turbo)
            x = pk * 0.7f;
        const float first = diodeAsym(gain * x, 1.6f, 1.25f);
        return clipLp[i].processLowPass(diode(3.0f * midHp[i].processHighPass(first), 0.7f));
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float mids = postPeak[i].process(v);
        const float x    = turbo ? mids : v;
        const float lp   = toneLp[i].processLowPass(x);
        return lp + 0.35f * bright * (x - lp);
    }
    Poles inHp, midHp, clipLp, toneLp;
    Quads peak, postPeak;
    bool turbo   = false;
    float gain   = 10.0f, bright = 0.5f;
};

/** HM-2: two clipping stages, then the COLOR MIX resonators at 87 Hz and 960 Hz + 1.3 kHz. */
class HM2Engine final : public DrivePedal
{
public:
    HM2Engine() : DrivePedal(3, 0, 3) {}

private:
    void prepareCircuit() override
    {
        setPole(osr, 70.0f, inHp);
        setPole(osr, 160.0f, midHp);
        setPole(osr, 8000.0f, clipLp);
        setPole(sr, 6500.0f, outLp);
        for (auto& f : pre)
            f.setPeaking(osr, 1100.0, 0.8, 7.0);
    }
    void resetCircuit() override { resetAll(inHp, midHp, clipLp, outLp, pre, low, hiA, hiB); }
    void update() override
    {
        gain = 2.0f + 94.0f * std::pow(p(3), 1.7f);
        const double lowDb  = -14.0 + 28.0 * p(1);
        const double highDb = -10.0 + 22.0 * p(2);
        for (std::size_t i = 0; i < 2; ++i)
        {
            low[i].setPeaking(sr, 87.0, 1.0, lowDb);
            hiA[i].setPeaking(sr, 960.0, 1.5, highDb);
            hiB[i].setPeaking(sr, 1300.0, 1.7, highDb);
        }
        // Part of the boost is given back, so the chainsaw setting is not a jump in volume.
        ease = dbToGain(-0.75f * static_cast<float>(std::max(0.0, highDb - 1.0)));
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float a = diodeAsym(gain * pre[i].process(inHp[i].processHighPass(v)), 1.1f, 0.6f);
        const float b = diode(6.0f * midHp[i].processHighPass(a), 0.55f);
        return clipLp[i].processLowPass(diodeAsym(b * 1.8f, 0.45f, 0.62f));
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        return ease * outLp[i].processLowPass(hiB[i].process(hiA[i].process(low[i].process(v))));
    }
    Poles inHp, midHp, clipLp, outLp;
    Quads pre, low, hiA, hiB;
    float gain = 20.0f, ease = 1.0f;
};

/** MT-2: 1 kHz peak into x2..x252, resonators at 105 Hz and 4.9 kHz, then the active EQ. */
class MT2Engine final : public DrivePedal
{
public:
    MT2Engine() : DrivePedal(5, 0, 4) {}

private:
    void prepareCircuit() override
    {
        setPole(osr, 106.0f, inHp);
        setPole(osr, 48.0f, midHp);
        setPole(osr, 7200.0f, preLp);
        setPole(osr, 9000.0f, clipLp);
        for (std::size_t i = 0; i < 2; ++i)
        {
            pre[i].setPeaking(osr, 1000.0, 0.9, 12.0);
            resLow[i].setPeaking(sr, 105.0, 2.2, 9.0);
            resHigh[i].setPeaking(sr, 4900.0, 2.4, 8.0);
            outLp[i].setLowPass(sr, std::min(8500.0, sr * 0.42), 0.7);
        }
    }
    void resetCircuit() override { resetAll(inHp, midHp, preLp, clipLp, pre, resLow, resHigh, outLp, lowS, highS, midP); }
    void update() override
    {
        gain = 2.0f * std::pow(126.0f, p(5));
        const double midHz = 240.0 * std::pow(26.25, static_cast<double>(p(4)));
        for (std::size_t i = 0; i < 2; ++i)
        {
            lowS[i].setLowShelf(sr, 105.0, 0.8, -20.0 + 40.0 * p(1));
            highS[i].setHighShelf(sr, 3800.0, 0.7, -20.0 + 40.0 * p(2));
            midP[i].setPeaking(sr, midHz, 1.3, -15.0 + 30.0 * p(3));
        }
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float x = preLp[i].processLowPass(pre[i].process(inHp[i].processHighPass(v)));
        const float a = diode(2.0f * x, 1.9f);
        return clipLp[i].processLowPass(diode(gain * midHp[i].processHighPass(a), 0.6f));
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float x = resHigh[i].process(resLow[i].process(v));
        return outLp[i].process(midP[i].process(highS[i].process(lowS[i].process(x))));
    }
    Poles inHp, midHp, preLp, clipLp;
    Quads pre, resLow, resHigh, outLp, lowS, highS, midP;
    float gain = 20.0f;
};

/** OD-3: two overdrive stages in series with a clean-ish low path beside them. */
class OD3Engine final : public DrivePedal
{
public:
    OD3Engine() : DrivePedal(2, 0, 5) {}

private:
    void prepareCircuit() override
    {
        setPole(osr, 60.0f, inHp);
        setPole(osr, 720.0f, bassCut);
        setPole(osr, 5300.0f, lpA);
        setPole(sr, 2800.0f, toneLp);
        for (auto& f : dip)
            f.setPeaking(sr, 500.0, 0.8, -3.0);
    }
    void resetCircuit() override { resetAll(inHp, bassCut, lpA, toneLp, dip); }
    void update() override
    {
        gain = dbToGain(8.0f + 27.0f * p(2));
        for (auto& f : toneLp)
            f.setCutoff(900.0f * std::pow(7.0f, p(1)));
        t = p(1);
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float x  = inHp[i].processHighPass(v);
        const float hp = bassCut[i].processHighPass(x);
        const float a  = 1.3f * std::tanh(gain * (hp + 0.28f * (x - hp)) / 1.3f);
        const float b  = diodeAsym(2.2f * a + 0.9f * x, 0.95f, 0.8f);
        return lpA[i].processLowPass(b);
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float x  = dip[i].process(v);
        const float lp = toneLp[i].processLowPass(x);
        return lp + 0.4f * t * (x - lp);
    }
    Poles inHp, bassCut, lpA, toneLp;
    Quads dip;
    float gain = 8.0f, t = 0.5f;
};

/**
 * X series drives (OD-1X, DS-1X): the signal is split in three bands that clip on their own, so
 * low notes do not smear the pick attack, and a little of the attack is let through on top.
 */
class XDriveEngine final : public DrivePedal
{
public:
    explicit XDriveEngine(bool isDistortion) : DrivePedal(3, 0, isDistortion ? 7 : 6), dist(isDistortion) {}

private:
    void prepareCircuit() override
    {
        setPole(osr, 45.0f, inHp);
        setPole(osr, dist ? 190.0f : 230.0f, splitLow);
        setPole(osr, dist ? 1500.0f : 1900.0f, splitHigh);
        setPole(osr, dist ? 7000.0f : 7800.0f, outLp);
        fastA = 1.0f - std::exp(-1.0f / static_cast<float>(0.0006 * osr));
        slowA = 1.0f - std::exp(-1.0f / static_cast<float>(0.025 * osr));
    }
    void resetCircuit() override
    {
        resetAll(inHp, splitLow, splitHigh, outLp, lowS, highS);
        fast = slow = {};
    }
    void update() override
    {
        const float d = std::pow(p(3), 1.5f);
        gLow  = dist ? 4.0f + 26.0f * d  : 1.6f + 10.0f * d;
        gMid  = dist ? 8.0f + 110.0f * d : 2.5f + 34.0f * d;
        gHigh = dist ? 6.0f + 70.0f * d  : 2.0f + 22.0f * d;
        for (std::size_t i = 0; i < 2; ++i)
        {
            lowS[i].setLowShelf(sr, 170.0, 0.75, -13.0 + 26.0 * p(1));
            highS[i].setHighShelf(sr, 2600.0, 0.7, -13.0 + 26.0 * p(2));
        }
    }
    float clipStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        const float x = inHp[i].processHighPass(v);
        float low, rest, mid, high;
        splitLow[i].processSplit(x, low, rest);
        splitHigh[i].processSplit(rest, mid, high);

        const float a = std::abs(x);
        fast[i] += (a - fast[i]) * fastA;
        slow[i] += (a - slow[i]) * slowA;
        const float attack = std::clamp((fast[i] - slow[i]) / (slow[i] + 0.08f), 0.0f, 1.0f);

        float y = 0.75f * diode(gLow * low, 0.75f) + diodeAsym(gMid * mid, 0.80f, dist ? 0.74f : 0.62f)
                  + 0.62f * diode(gHigh * high, 0.55f);
        if (dist)
            y = diode(1.35f * y, 1.0f);
        return outLp[i].processLowPass(y * (1.0f + 0.35f * attack));
    }
    float toneStage(int c, float v) noexcept override
    {
        const auto i = static_cast<std::size_t>(c);
        return highS[i].process(lowS[i].process(v));
    }
    const bool dist;
    Poles inHp, splitLow, splitHigh, outLp;
    Quads lowS, highS;
    std::array<float, 2> fast {}, slow {};
    float fastA = 0.1f, slowA = 0.01f, gLow = 2.0f, gMid = 5.0f, gHigh = 3.0f;
};

// ---------------------------------------------------------------------------------------------
/** CS-3: one VCA for both channels, soft knee, tilt tone after it. */
class CS3Engine final : public ExtraPedal
{
    void prepareEngine() override
    {
        for (auto& f : tilt)
        {
            f.prepare(sr);
            f.setCutoff(900.0f);
        }
    }
    void resetEngine() override
    {
        env = -80.0f;
        trim.reset();
        for (auto& f : tilt)
            f.reset();
    }
    void update() override
    {
        const float srF = static_cast<float>(sr);
        atk   = 1.0f - std::exp(-1.0f / (0.0008f * std::pow(50.0f, p(2)) * srF));
        rel   = 1.0f - std::exp(-1.0f / ((0.12f + 0.45f * p(3)) * srF));
        thr   = -18.0f - 24.0f * p(3);
        slope = 1.0f - 1.0f / (2.0f + 8.0f * p(3));
        const float db = -9.0f + 18.0f * p(1);
        gLo = dbToGain(-0.5f * db);
        gHi = dbToGain(0.5f * db);
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float lvl = levelGain(p(0));
        trim.beginBlock(LoudnessTables::kCs3[0], p(3), n);
        for (int i = 0; i < n; ++i)
        {
            float a = std::abs(d[0][i]);
            if (numCh > 1)
                a = std::max(a, std::abs(d[1][i]));
            const float db = 20.0f * std::log10(a + 1.0e-5f);
            env += (db - env) * (db > env ? atk : rel);
            constexpr float kKnee = 8.0f;
            const float over = env - thr;
            const float soft = over <= -kKnee * 0.5f ? 0.0f
                             : over >= kKnee * 0.5f  ? over
                                                     : (over + kKnee * 0.5f) * (over + kKnee * 0.5f) / (2.0f * kKnee);
            const float g = dbToGain(-soft * slope) * trim.next() * lvl;
            for (int ch = 0; ch < numCh; ++ch)
            {
                float lo, hi;
                tilt[static_cast<std::size_t>(ch)].processSplit(d[ch][i], lo, hi);
                d[ch][i] = g * (lo * gLo + hi * gHi);
            }
        }
    }
    std::array<OnePoleTPT, 2> tilt;
    LoudnessTrim trim;
    float env = -80.0f, atk = 0.1f, rel = 0.001f, thr = -30.0f, slope = 0.8f, gLo = 1.0f, gHi = 1.0f;
};

/** TR-2: triangle to square LFO, with the volume the pedal loses given back. */
class TR2Engine final : public ExtraPedal
{
    void prepareEngine() override {}
    void resetEngine() override { phase = 0.0f; gain = 1.0f; }
    void update() override
    {
        inc   = 0.9f * std::pow(13.0f, p(0)) / static_cast<float>(sr);
        edge  = 1.0f + 24.0f * p(1) * p(1);
        depth = 0.98f * p(2);
        const float w  = std::min(1.0f, p(1) * 1.6f);
        const float ms = 1.0f - depth + depth * depth * (0.3333f + 0.1667f * w);
        makeUp = 1.0f / std::sqrt(std::max(0.3f, ms));
        lag    = 1.0f - std::exp(-1.0f / static_cast<float>(0.0012 * sr));
    }
    void render(float* const* d, int numCh, int n) override
    {
        for (int i = 0; i < n; ++i)
        {
            phase += inc;
            if (phase >= 1.0f)
                phase -= 1.0f;
            const float tri = 1.0f - 4.0f * std::abs(phase - 0.5f); // -1..1
            const float w   = std::clamp(tri * edge, -1.0f, 1.0f) * 0.5f + 0.5f;
            gain += ((1.0f - depth * (1.0f - w)) * makeUp - gain) * lag;
            for (int ch = 0; ch < numCh; ++ch)
                d[ch][i] *= gain;
        }
    }
    float phase = 0.0f, inc = 0.0f, edge = 1.0f, depth = 0.5f, makeUp = 1.0f, gain = 1.0f, lag = 0.1f;
};

// ---------------------------------------------------------------------------------------------
/** PW-3: resonant band-pass swept by the pedal. */
class PW3Engine final : public ExtraPedal
{
    void prepareEngine() override
    {
        for (auto& f : body)
        {
            f.prepare(sr);
            f.setCutoff(240.0f);
        }
    }
    void resetEngine() override
    {
        s1 = s2 = {};
        trim.reset();
        for (auto& f : body)
            f.reset();
    }
    void update() override
    {
        rich += ((choice(1) == 1 ? 1.0f : 0.0f) - rich) * 0.06f;
        const float pos = std::clamp(p(0), 0.0f, 1.0f);
        const float lo = 430.0f - 110.0f * rich, hi = 1750.0f + 750.0f * rich;
        const float hz = lo * std::pow(hi / lo, pos);
        const float q  = (6.5f - 2.8f * pos) * (1.0f - 0.35f * rich);
        const float g  = std::tan(std::numbers::pi_v<float> * std::min(hz, static_cast<float>(sr) * 0.4f) / static_cast<float>(sr));
        k  = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void render(float* const* d, int numCh, int n) override
    {
        const float lvl = levelGain(p(2));
        const float db  = loudnessCurveDb(LoudnessTables::kPw3[0], p(0)) * (1.0f - rich)
                         + loudnessCurveDb(LoudnessTables::kPw3[1], p(0)) * rich;
        trim.beginBlockDb(db, n);
        for (int i = 0; i < n; ++i)
        {
            const float g = trim.next() * lvl;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c  = static_cast<std::size_t>(ch);
                const float x = d[ch][i];
                const float v3 = x - s2[c];
                const float bp = a1 * s1[c] + a2 * v3;
                const float lp = s2[c] + a2 * s1[c] + a3 * v3;
                s1[c] = 2.0f * bp - s1[c];
                s2[c] = 2.0f * lp - s2[c];
                const float lows = body[c].processLowPass(x);
                // The inductor and transistor round off loud peaks a little.
                const float y = bp * (1.0f + 0.35f * k) + 0.10f * lp + 0.45f * rich * lows;
                d[ch][i] = g * 0.9f * std::tanh(y / 0.9f);
            }
        }
    }
    std::array<float, 2> s1 {}, s2 {};
    std::array<OnePoleTPT, 2> body;
    LoudnessTrim trim;
    float rich = 0.0f, k = 0.2f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
};

/** XS-100: continuous polyphonic shifter driven by the expression pedal. */
class XS100Engine final : public ExtraPedal
{
public:
    // Constant, on or off, so switching the pedal never moves the rest of the signal in time.
    [[nodiscard]] int getLatencySamples() const noexcept override { return latency; }

    void process(juce::AudioBuffer<float>& buffer) override
    {
        const int total = buffer.getNumSamples();
        const int numCh = std::min(buffer.getNumChannels(), channels);
        for (int pos = 0; pos < total; pos += kStep)
        {
            const int n = std::min(kStep, total - pos);
            // Toe switch: straight to the end of the range while it is held.
            const float goal = target[7] >= 0.5f ? 1.0f : std::clamp(target[0], 0.0f, 1.0f);
            const float time = 2.0f * (goal > travel ? target[4] * target[4] : target[5] * target[5]) + 0.004f;
            const float step = static_cast<float>(n) / (time * static_cast<float>(sr));
            travel += std::clamp(goal - travel, -step, step);
            balance += (target[3] - balance) * 0.06f;
            const auto ratios = currentRatios();

            for (int ch = 0; ch < numCh; ++ch)
            {
                const auto c = static_cast<std::size_t>(ch);
                voice[c].setRatio(ratios[c]);
                float* x          = buffer.getWritePointer(ch) + pos;
                const float moved = std::abs(ratios[c] - 1.0f) > 2.0e-4f ? ramp : -ramp;
                const float on    = bypassed ? -ramp : ramp;
                for (int i = 0; i < n; ++i)
                {
                    auto& w = delayPos[c];
                    const float dry = line[c][static_cast<std::size_t>(w)];
                    line[c][static_cast<std::size_t>(w)] = x[i];
                    w = w + 1 >= latency ? 0 : w + 1;

                    // The heel is the untouched signal, not a copy that went through the shifter.
                    engaged[c] = std::clamp(engaged[c] + moved, 0.0f, 1.0f);
                    active[c]  = std::clamp(active[c] + on, 0.0f, 1.0f);
                    const float shifted = voice[c].process(x[i]);
                    const float wet     = dry + engaged[c] * (shifted - dry);
                    // Shifted and dry add as power, so an even crossfade would dip 3 dB in the middle.
                    const float k      = 1.0f - balance;
                    const float makeUp = 1.0f + engaged[c] * (1.0f / std::sqrt(k * k + balance * balance) - 1.0f);
                    const float y      = (k * dry + balance * wet) * makeUp;
                    x[i] = dry + active[c] * (y - dry);
                }
            }
        }
    }

private:
    void prepareEngine() override
    {
        latency = juce::roundToInt(0.008 * sr);
        ramp    = 1.0f / static_cast<float>(latency);
        for (auto& l : line)
            l.assign(static_cast<std::size_t>(latency), 0.0f);
        for (auto& v : voice)
            v.prepare(sr);
    }
    void resetEngine() override
    {
        travel  = std::clamp(target[0], 0.0f, 1.0f);
        balance = target[3];
        const auto ratios = currentRatios();
        for (std::size_t c = 0; c < 2; ++c)
        {
            std::fill(line[c].begin(), line[c].end(), 0.0f);
            delayPos[c] = 0;
            active[c]   = bypassed ? 0.0f : 1.0f;
            engaged[c]  = std::abs(ratios[c] - 1.0f) > 2.0e-4f ? 1.0f : 0.0f;
            voice[c].setRatio(ratios[c]);
            voice[c].reset();
        }
    }
    void update() override {}
    void render(float* const*, int, int) override {}

    [[nodiscard]] std::array<float, 2> currentRatios() const noexcept
    {
        static constexpr std::array<float, 14> kRange {{ -48, -36, -24, -12, -7, -5, -2, 2, 5, 7, 12, 24, 36, 48 }};
        const auto r     = static_cast<std::size_t>(std::clamp(choice(1), 0, 13));
        const float semi = std::clamp(kRange[r] * travel + std::round(target[2]), -48.0f, 48.0f);
        const float det  = target[6] * 0.01f;
        return { std::pow(2.0f, (semi + det) / 12.0f), std::pow(2.0f, (semi - det) / 12.0f) };
    }

    std::array<SpliceShifter, 2> voice;
    std::array<std::vector<float>, 2> line;
    std::array<int, 2> delayPos {};
    std::array<float, 2> engaged {}, active {};
    int latency = 384;
    float travel = 0.0f, balance = 1.0f, ramp = 0.0026f;
};

// ---------------------------------------------------------------------------------------------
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

/** AC-3: the AC-2 acoustic model with the reverb that the AC-3 adds. */
class AC3Engine final : public ExtraPedal
{
    void prepareEngine() override
    {
        ac.prepare(sr, kStep, channels);
        ac.setBypassed(false);
        room.prepare(sr);
    }
    void resetEngine() override
    {
        push();
        ac.reset();
        room.reset();
    }
    void push()
    {
        ac.setLevel(target[0]);
        ac.setBody(target[1]);
        ac.setTop(target[2]);
        ac.setMode(static_cast<BossAC2::Mode>(std::clamp(choice(4), 0, 3)));
        room.set(0.45f + 0.35f * p(3), 0.35f, 0.16f * p(3));
    }
    void update() override { push(); }
    void render(float* const* d, int numCh, int n) override
    {
        juce::AudioBuffer<float> b(d, numCh, n);
        ac.process(b);
        room.run(d, numCh, n);
    }
    BossAC2 ac;
    Ambience room;
};

/** AD-2: for a real acoustic-electric. Body modes, less piezo quack, ambience and a notch. */
class AD2Engine final : public ExtraPedal
{
    static constexpr int kModes = 6;
    void prepareEngine() override
    {
        static constexpr double kHz[kModes] = { 98.0, 187.0, 236.0, 372.0, 545.0, 980.0 };
        static constexpr double kQ[kModes]  = { 4.0, 5.0, 5.5, 5.0, 5.0, 4.0 };
        for (std::size_t c = 0; c < 2; ++c)
            for (std::size_t m = 0; m < kModes; ++m)
                modes[c][m].setBandPass(sr, kHz[m], kQ[m]);
        room.prepare(sr);
        lastNotch = -1.0f;
    }
    void resetEngine() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            for (auto& m : modes[c])
                m.reset();
            quack[c].reset();
            air[c].reset();
            notch[c].reset();
        }
        room.reset();
    }
    void update() override
    {
        for (std::size_t c = 0; c < 2; ++c)
        {
            quack[c].setPeaking(sr, 2600.0, 0.8, -7.0 * p(0));
            air[c].setHighShelf(sr, 7000.0, 0.7, 2.5 * p(0));
        }
        room.set(0.35f + 0.5f * p(1), 0.45f, 0.20f * p(1));
        if (std::abs(p(2) - lastNotch) > 1.0e-7f)
        {
            lastNotch = p(2);
            const double depth = -20.0 * std::min(1.0f, p(2) / 0.04f); // fades in past the OFF stop
            for (auto& f : notch)
                f.setPeaking(sr, notchHz(p(2)), 7.0, depth);
        }
    }
    static double notchHz(float knob) noexcept { return 70.0 * std::pow(500.0 / 70.0, static_cast<double>(knob)); }
    void render(float* const* d, int numCh, int n) override
    {
        static constexpr float kMix[kModes] = { 0.85f, 0.70f, 0.55f, 0.45f, 0.30f, 0.22f };
        const float amt = p(0);
        const float out = 1.0f + 0.14f * amt; // the quack cut takes more level than the wood adds
        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            for (int i = 0; i < n; ++i)
            {
                const float x = d[ch][i];
                float wood = 0.0f;
                for (std::size_t m = 0; m < kModes; ++m)
                    wood += kMix[m] * modes[c][m].process(x);
                d[ch][i] = notch[c].process(out * (air[c].process(quack[c].process(x)) + amt * wood));
            }
        }
        room.run(d, numCh, n);
    }
    std::array<std::array<Biquad, kModes>, 2> modes;
    std::array<Biquad, 2> quack, air, notch;
    Ambience room;
    float lastNotch = -1.0f;
};

} // namespace

std::unique_ptr<ExtraPedal> createExtraPedal(PedalID id)
{
    std::unique_ptr<ExtraPedal> e;
    if (id == PedalID::XS100) e = std::make_unique<XS100Engine>();
    if (id == PedalID::PW3) e = std::make_unique<PW3Engine>();
    if (id == PedalID::DS1) e = std::make_unique<DS1Engine>();
    if (id == PedalID::DS2) e = std::make_unique<DS2Engine>();
    if (id == PedalID::HM2) e = std::make_unique<HM2Engine>();
    if (id == PedalID::MT2) e = std::make_unique<MT2Engine>();
    if (id == PedalID::OD3) e = std::make_unique<OD3Engine>();
    if (id == PedalID::OD1X) e = std::make_unique<XDriveEngine>(false);
    if (id == PedalID::DS1X) e = std::make_unique<XDriveEngine>(true);
    if (id == PedalID::CS3) e = std::make_unique<CS3Engine>();
    if (id == PedalID::TR2) e = std::make_unique<TR2Engine>();
    if (id == PedalID::AC3) e = std::make_unique<AC3Engine>();
    if (id == PedalID::AD2) e = std::make_unique<AD2Engine>();
    if (id == PedalID::RC5) e = std::make_unique<BossRC5>();
    if (e == nullptr)
        return nullptr;
    if (const auto* spec = getExtraPedalSpec(id))
        for (int i = 0; i < spec->numParams; ++i)
            e->setParam(i, spec->params[static_cast<std::size_t>(i)].def);
    return e;
}

} // namespace BossBD2Sim::DSP
