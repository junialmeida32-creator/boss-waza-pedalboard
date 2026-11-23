#include "BossAcousticAmps.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

namespace
{
constexpr float kSmoothSec = 0.020f;

inline void copyCoeffs(Biquad& dst, const Biquad& src) noexcept
{
    dst.b0 = src.b0;
    dst.b1 = src.b1;
    dst.b2 = src.b2;
    dst.a1 = src.a1;
    dst.a2 = src.a2;
}

inline float softClip(float v, float ceiling = 1.45f) noexcept
{
    return ceiling * std::tanh(v / ceiling);
}

int nextPowerOfTwo(int v) noexcept
{
    int p = 128;
    while (p < v)
        p <<= 1;
    return p;
}
} // namespace

// ============================================================================
// BossAC22LXAmp
// ============================================================================

void BossAC22LXAmp::prepare(double newSampleRate, int /*maxBlockSize*/, int numChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    numCh      = std::clamp(numChannels, 1, 2);

    const int maxReflSamps = nextPowerOfTwo(static_cast<int>(sampleRate * 0.055) + 64);
    reflMask               = maxReflSamps - 1;
    for (std::size_t c = 0; c < 2; ++c)
    {
        reflBuf[c].assign(static_cast<std::size_t>(maxReflSamps), 0.0f);
        dcBlock[c].setHighPass(sampleRate, 22.0, 0.707);
        subHp[c].setHighPass(sampleRate, 55.0, 0.707);
    }

    for (auto* sm : { &gainSm, &volumeSm, &bassSm, &midSm, &trebleSm, &masterSm })
        sm->reset(sampleRate, static_cast<double>(kSmoothSec));

    activeAirFeel = -1;
    setParams(params);
    reset();
}

void BossAC22LXAmp::reset()
{
    for (std::size_t c = 0; c < 2; ++c)
    {
        dcBlock[c].reset();
        subHp[c].reset();
        bassEq[c].reset();
        midEq[c].reset();
        trebleEq[c].reset();
        std::fill(reflBuf[c].begin(), reflBuf[c].end(), 0.0f);
    }

    airSpecL.reset();
    airSpecR.reset();
    sideHp.reset();
    sideAirShelf.reset();
    reflWritePos = 0;

    gainSm.setCurrentAndTargetValue(params.gain);
    volumeSm.setCurrentAndTargetValue(params.volume);
    bassSm.setCurrentAndTargetValue(params.bass);
    midSm.setCurrentAndTargetValue(params.mid);
    trebleSm.setCurrentAndTargetValue(params.treble);
    masterSm.setCurrentAndTargetValue(params.master);
}

void BossAC22LXAmp::setParams(const AmpParams& newParams) noexcept
{
    params         = newParams;
    params.gain    = std::clamp(newParams.gain, 0.0f, 1.0f);
    params.volume  = std::clamp(newParams.volume, 0.0f, 1.0f);
    params.bass    = std::clamp(newParams.bass, 0.0f, 1.0f);
    params.mid     = std::clamp(newParams.mid, 0.0f, 1.0f);
    params.treble  = std::clamp(newParams.treble, 0.0f, 1.0f);
    params.master  = std::clamp(newParams.master, 0.0f, 1.0f);
    params.airFeel = std::clamp(newParams.airFeel, 0, kNumAirFeelModes - 1);

    gainSm.setTargetValue(params.gain);
    volumeSm.setTargetValue(params.volume);
    bassSm.setTargetValue(params.bass);
    midSm.setTargetValue(params.mid);
    trebleSm.setTargetValue(params.treble);
    masterSm.setTargetValue(params.master);

    if (params.airFeel != activeAirFeel)
    {
        activeAirFeel = params.airFeel;
        updateAirFeelFilters();
    }
}

void BossAC22LXAmp::updateAirFeelFilters() noexcept
{
    const double sr = sampleRate;
    airSpecL.setIdentity();
    airSpecR.setIdentity();
    sideHp.setHighPass(sr, 210.0, 0.707);
    sideAirShelf.setHighShelf(sr, 4500.0, 0.72, 3.0);

    switch (activeAirFeel)
    {
        case 1: // XY: coherent studio cardioid pair at 90 deg
            airSpecL.setPeaking(sr, 2800.0, 1.1, 1.8);
            airSpecR.setPeaking(sr, 3600.0, 1.1, 1.8);
            break;

        case 2: // AB: wide spaced omnidirectional pair with spectral & Haas offset
            airSpecL.setLowShelf(sr, 180.0, 0.72, 2.2);
            airSpecR.setHighShelf(sr, 3800.0, 0.72, 2.6);
            break;

        case 3: // ORTF: 17 cm / 110 deg French Radio standard with airy top
            airSpecL.setHighShelf(sr, 5200.0, 0.72, 3.2);
            airSpecR.setPeaking(sr, 2200.0, 1.05, 2.2);
            break;

        case 4: // Mid-Side: solid center + spacious stereo figure-8 side ambience
            airSpecL.setPeaking(sr, 140.0, 1.1, 1.6);
            airSpecR.setHighShelf(sr, 4800.0, 0.70, 2.8);
            sideAirShelf.setHighShelf(sr, 3800.0, 0.72, 4.5);
            break;

        case 0: // Dry
        default:
            break;
    }
}

void BossAC22LXAmp::preChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    const float bass   = bassSm.skip(n);
    const float mid    = midSm.skip(n);
    const float treble = trebleSm.skip(n);

    // Acoustic-voiced 3-band EQ (95 Hz body warmth, 720 Hz wood/box contour, 5.2 kHz string air)
    bassEq[0].setLowShelf(sampleRate, 95.0, 0.70, static_cast<double>((bass - 0.5f) * 18.0f));
    midEq[0].setPeaking(sampleRate, 720.0, 0.85, static_cast<double>((mid - 0.5f) * 15.0f));
    trebleEq[0].setHighShelf(sampleRate, 5200.0, 0.70, static_cast<double>((treble - 0.5f) * 18.0f));
    copyCoeffs(bassEq[1], bassEq[0]);
    copyCoeffs(midEq[1], midEq[0]);
    copyCoeffs(trebleEq[1], trebleEq[0]);

    for (int i = 0; i < n; ++i)
    {
        const float g   = gainSm.getNextValue();
        const float vol = 0.25f + 1.15f * volumeSm.getNextValue();
        const float pre = (0.55f + 2.85f * g) * vol;

        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float y      = subHp[c].process(sub.getSample(ch, i));
            y            = softClip(y * pre, 1.55f);
            y            = dcBlock[c].process(y);
            y            = bassEq[c].process(y);
            y            = midEq[c].process(y);
            y            = trebleEq[c].process(y);
            sub.setSample(ch, i, y);
        }
    }
}

void BossAC22LXAmp::powerChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    const bool hasStereo = (nch >= 2) && !reflBuf[0].empty() && !reflBuf[1].empty();
    const float sr       = static_cast<float>(sampleRate);

    // Precompute sample delays for each Air Feel microphone geometry
    const int xyTapL   = std::clamp(static_cast<int>(0.0029f * sr), 4, reflMask - 4);
    const int xyTapR   = std::clamp(static_cast<int>(0.0043f * sr), 4, reflMask - 4);
    const int abHaasR  = std::clamp(static_cast<int>(0.00055f * sr), 2, reflMask - 4);
    const int abTapL   = std::clamp(static_cast<int>(0.0068f * sr), 4, reflMask - 4);
    const int abTapR   = std::clamp(static_cast<int>(0.0112f * sr), 4, reflMask - 4);
    const int ortfHaas = std::clamp(static_cast<int>(0.00048f * sr), 2, reflMask - 4);
    const int ortfTapL = std::clamp(static_cast<int>(0.0051f * sr), 4, reflMask - 4);
    const int ortfTapR = std::clamp(static_cast<int>(0.0079f * sr), 4, reflMask - 4);
    const int msTap1   = std::clamp(static_cast<int>(0.0064f * sr), 4, reflMask - 4);
    const int msTap2   = std::clamp(static_cast<int>(0.0147f * sr), 4, reflMask - 4);

    for (int i = 0; i < n; ++i)
    {
        const float m         = masterSm.getNextValue();
        const float powerGain = 0.30f + 1.35f * m;

        if (!hasStereo)
        {
            const float x = sub.getSample(0, i);
            sub.setSample(0, i, softClip(x * powerGain, 1.35f));
            continue;
        }

        const float inL = sub.getSample(0, i);
        const float inR = sub.getSample(1, i);
        reflBuf[0][static_cast<std::size_t>(reflWritePos)] = inL;
        reflBuf[1][static_cast<std::size_t>(reflWritePos)] = inR;

        float outL = inL;
        float outR = inR;

        switch (activeAirFeel)
        {
            case 1: // XY: focused coincident stereo image + short studio reflections
            {
                const float rL = reflBuf[0][static_cast<std::size_t>((reflWritePos - xyTapL) & reflMask)];
                const float rR = reflBuf[1][static_cast<std::size_t>((reflWritePos - xyTapR) & reflMask)];
                outL           = airSpecL.process(inL) + 0.16f * rL - 0.06f * rR;
                outR           = airSpecR.process(inR) + 0.16f * rR - 0.06f * rL;
                break;
            }
            case 2: // AB: wide spaced pair with inter-channel time & spectral differences (mono-safe)
            {
                const float delayedR = reflBuf[1][static_cast<std::size_t>((reflWritePos - abHaasR) & reflMask)];
                const float rL       = reflBuf[0][static_cast<std::size_t>((reflWritePos - abTapL) & reflMask)];
                const float rR       = reflBuf[1][static_cast<std::size_t>((reflWritePos - abTapR) & reflMask)];
                const float sideAmb  = sideHp.process(0.28f * (rL - rR));
                outL                 = airSpecL.process(inL) + 0.18f * rL + sideAmb;
                outR                 = airSpecR.process(0.55f * inR + 0.45f * delayedR) + 0.18f * rR - sideAmb;
                break;
            }
            case 3: // ORTF: 17 cm spacing + 110 deg angle with airy high-end
            {
                const float delayedR = reflBuf[1][static_cast<std::size_t>((reflWritePos - ortfHaas) & reflMask)];
                const float rL       = reflBuf[0][static_cast<std::size_t>((reflWritePos - ortfTapL) & reflMask)];
                const float rR       = reflBuf[1][static_cast<std::size_t>((reflWritePos - ortfTapR) & reflMask)];
                outL                 = airSpecL.process(inL) + 0.20f * rL;
                outR                 = airSpecR.process(0.65f * inR + 0.35f * delayedR) + 0.20f * rR;
                break;
            }
            case 4: // Mid-Side: solid center + rich figure-8 Side ambience (Side cancels cleanly in mono sum)
            {
                const float midSig = 0.5f * (inL + inR);
                const float t1     = reflBuf[0][static_cast<std::size_t>((reflWritePos - msTap1) & reflMask)];
                const float t2     = reflBuf[1][static_cast<std::size_t>((reflWritePos - msTap2) & reflMask)];
                const float side   = sideAirShelf.process(sideHp.process(0.5f * (inL - inR) + 0.36f * (t1 - 0.85f * t2)));
                outL               = airSpecL.process(midSig) + side;
                outR               = airSpecR.process(midSig) - side;
                break;
            }
            case 0: // Dry
            default:
                break;
        }

        reflWritePos = (reflWritePos + 1) & reflMask;
        sub.setSample(0, i, softClip(outL * powerGain, 1.35f));
        sub.setSample(1, i, softClip(outR * powerGain, 1.35f));
    }
}

void BossAC22LXAmp::processPreamp(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    for (int off = 0; off < total; off += kChunk)
    {
        const int n = std::min(kChunk, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);
        preChunk(sub);
    }
}

void BossAC22LXAmp::processPowerAmp(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    for (int off = 0; off < total; off += kChunk)
    {
        const int n = std::min(kChunk, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);
        powerChunk(sub);
    }
}

// ============================================================================
// BossAcousticSingerAmp
// ============================================================================

double BossAcousticSingerAmp::mapAntiFeedbackFreqHz(float normVal) noexcept
{
    if (normVal <= 0.05f)
        return 80.0;
    const double t = std::clamp((static_cast<double>(normVal) - 0.05) / 0.95, 0.0, 1.0);
    return 80.0 * std::pow(10.0, t); // 80 Hz -> 800 Hz logarithmic sweep
}

void BossAcousticSingerAmp::prepare(double newSampleRate, int /*maxBlockSize*/, int numChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    numCh      = std::clamp(numChannels, 1, 2);

    envAtk = std::exp(-1.0f / (0.0025f * static_cast<float>(sampleRate)));
    envRel = std::exp(-1.0f / (0.0450f * static_cast<float>(sampleRate)));

    for (auto* sm : { &gainSm, &volumeSm, &bassSm, &midSm, &trebleSm, &masterSm, &acResSm, &antiFbSm })
        sm->reset(sampleRate, static_cast<double>(kSmoothSec));

    for (std::size_t c = 0; c < 2; ++c)
    {
        dcBlock[c].setHighPass(sampleRate, 22.0, 0.707);
        subHp[c].setHighPass(sampleRate, 52.0, 0.707);
        resModalLow[c].setBandPass(sampleRate, 112.0, 3.8);
        resModalMid[c].setBandPass(sampleRate, 235.0, 4.1);
        notchFilter[c].setIdentity();
    }

    setParams(params);
    reset();
}

void BossAcousticSingerAmp::reset()
{
    for (std::size_t c = 0; c < 2; ++c)
    {
        dcBlock[c].reset();
        subHp[c].reset();
        bassEq[c].reset();
        midEq[c].reset();
        trebleEq[c].reset();
        resModalLow[c].reset();
        resModalMid[c].reset();
        piezoTameEq[c].reset();
        resAirShelf[c].reset();
        notchFilter[c].reset();
        resEnv[c] = 0.0f;
    }

    gainSm.setCurrentAndTargetValue(params.gain);
    volumeSm.setCurrentAndTargetValue(params.volume);
    bassSm.setCurrentAndTargetValue(params.bass);
    midSm.setCurrentAndTargetValue(params.mid);
    trebleSm.setCurrentAndTargetValue(params.treble);
    masterSm.setCurrentAndTargetValue(params.master);
    acResSm.setCurrentAndTargetValue(params.acResonance);
    antiFbSm.setCurrentAndTargetValue(params.antiFeedback);
}

void BossAcousticSingerAmp::setParams(const AmpParams& newParams) noexcept
{
    params              = newParams;
    params.gain         = std::clamp(newParams.gain, 0.0f, 1.0f);
    params.volume       = std::clamp(newParams.volume, 0.0f, 1.0f);
    params.bass         = std::clamp(newParams.bass, 0.0f, 1.0f);
    params.mid          = std::clamp(newParams.mid, 0.0f, 1.0f);
    params.treble       = std::clamp(newParams.treble, 0.0f, 1.0f);
    params.master       = std::clamp(newParams.master, 0.0f, 1.0f);
    params.acResonance  = std::clamp(newParams.acResonance, 0.0f, 1.0f);
    params.antiFeedback = std::clamp(newParams.antiFeedback, 0.0f, 1.0f);

    gainSm.setTargetValue(params.gain);
    volumeSm.setTargetValue(params.volume);
    bassSm.setTargetValue(params.bass);
    midSm.setTargetValue(params.mid);
    trebleSm.setTargetValue(params.treble);
    masterSm.setTargetValue(params.master);
    acResSm.setTargetValue(params.acResonance);
    antiFbSm.setTargetValue(params.antiFeedback);
}

void BossAcousticSingerAmp::preChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    const float bass   = bassSm.skip(n);
    const float mid    = midSm.skip(n);
    const float treble = trebleSm.skip(n);
    const float acRes  = acResSm.skip(n);
    const float antiFb = antiFbSm.skip(n);

    // 1. Acoustic Resonance filters: soften piezo harshness around 2.8 kHz + add silk top air
    piezoTameEq[0].setPeaking(sampleRate, 2850.0, 1.35, static_cast<double>(-6.5f * acRes));
    resAirShelf[0].setHighShelf(sampleRate, 6800.0, 0.72, static_cast<double>(3.8f * acRes));
    copyCoeffs(piezoTameEq[1], piezoTameEq[0]);
    copyCoeffs(resAirShelf[1], resAirShelf[0]);

    // 2. 3-Band EQ (Bass 90 Hz, Middle 780 Hz, Treble 5.5 kHz)
    bassEq[0].setLowShelf(sampleRate, 90.0, 0.70, static_cast<double>((bass - 0.5f) * 18.0f));
    midEq[0].setPeaking(sampleRate, 780.0, 0.85, static_cast<double>((mid - 0.5f) * 15.0f));
    trebleEq[0].setHighShelf(sampleRate, 5500.0, 0.70, static_cast<double>((treble - 0.5f) * 18.0f));
    copyCoeffs(bassEq[1], bassEq[0]);
    copyCoeffs(midEq[1], midEq[0]);
    copyCoeffs(trebleEq[1], trebleEq[0]);

    // 3. Anti-Feedback Notch filter (active when antiFb > 0.05, Q = 10, sweeping 80..800 Hz)
    const bool notchOn = (antiFb > 0.05f);
    if (notchOn)
    {
        const double notchHz = mapAntiFeedbackFreqHz(antiFb);
        notchFilter[0].setNotch(sampleRate, notchHz, 10.0);
        copyCoeffs(notchFilter[1], notchFilter[0]);
    }

    for (int i = 0; i < n; ++i)
    {
        const float g   = gainSm.getNextValue();
        const float vol = 0.25f + 1.15f * volumeSm.getNextValue();
        const float pre = (0.55f + 2.85f * g) * vol;

        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float x      = subHp[c].process(sub.getSample(ch, i));

            // Dynamic Acoustic Resonance: envelope-tracked body wood restoration + piezo harshness taming
            const float absX = std::abs(x);
            resEnv[c]        = absX + ((absX > resEnv[c]) ? envAtk : envRel) * (resEnv[c] - absX);
            const float dynBodyScale = acRes * (1.25f / (1.0f + 2.5f * resEnv[c]));
            const float woodRes = dynBodyScale * (1.15f * resModalLow[c].process(x) + 0.90f * resModalMid[c].process(x));

            float y = piezoTameEq[c].process(x) + woodRes;
            y       = resAirShelf[c].process(y);
            y       = softClip(y * pre, 1.55f);
            y       = dcBlock[c].process(y);
            y       = bassEq[c].process(y);
            y       = midEq[c].process(y);
            y       = trebleEq[c].process(y);
            if (notchOn)
                y = notchFilter[c].process(y);

            sub.setSample(ch, i, y);
        }
    }
}

void BossAcousticSingerAmp::powerChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    for (int i = 0; i < n; ++i)
    {
        const float m         = masterSm.getNextValue();
        const float powerGain = 0.30f + 1.35f * m;
        for (int ch = 0; ch < nch; ++ch)
            sub.setSample(ch, i, softClip(sub.getSample(ch, i) * powerGain, 1.40f));
    }
}

void BossAcousticSingerAmp::processPreamp(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    for (int off = 0; off < total; off += kChunk)
    {
        const int n = std::min(kChunk, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);
        preChunk(sub);
    }
}

void BossAcousticSingerAmp::processPowerAmp(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    for (int off = 0; off < total; off += kChunk)
    {
        const int n = std::min(kChunk, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);
        powerChunk(sub);
    }
}

} // namespace BossBD2Sim::DSP
