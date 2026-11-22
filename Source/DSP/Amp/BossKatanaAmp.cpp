#include "BossKatanaAmp.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

namespace
{
constexpr float kSmoothSec = 0.020f;

constexpr int nextPow2(int v) noexcept
{
    int p = 1;
    while (p < v)
        p <<= 1;
    return p;
}

inline void copyCoeffs(Biquad& dst, const Biquad& src) noexcept
{
    dst.b0 = src.b0;
    dst.b1 = src.b1;
    dst.b2 = src.b2;
    dst.a1 = src.a1;
    dst.a2 = src.a2;
}

inline float softClip(float v, float ceiling) noexcept
{
    return ceiling * std::tanh(v / ceiling);
}
} // namespace

BossKatanaAmp::VoicingSpec BossKatanaAmp::specFor(int voicing, bool variation) noexcept
{
    static constexpr std::array<VoicingSpec, kNumVoicings> kBase {{
        { -2.0f, 10.0f, 0.05f, 0.00f,  60.0f,  780.0f, 0.0f,  9500.0f, 0.95f, false }, // 0: Clean
        {  4.0f, 22.0f, 0.12f, 0.00f,  80.0f,  780.0f, 2.0f,  8500.0f, 0.85f, false }, // 1: Pushed
        { 10.0f, 34.0f, 0.18f, 0.60f, 100.0f,  820.0f, 3.0f,  7500.0f, 0.75f, false }, // 2: Crunch
        { 20.0f, 48.0f, 0.22f, 1.10f, 130.0f,  900.0f, 4.0f,  6800.0f, 0.62f, true  }, // 3: Lead
        { 28.0f, 56.0f, 0.28f, 1.70f, 160.0f,  950.0f, 5.0f,  6200.0f, 0.55f, true  }, // 4: Brown
        { -4.0f,  6.0f, 0.01f, 0.00f,  35.0f,  250.0f,-1.8f, 14500.0f, 1.02f, false }  // 5: Acoustic
    }};

    VoicingSpec s = kBase[static_cast<std::size_t>(std::clamp(voicing, 0, kNumVoicings - 1))];
    if (variation)
    {
        if (voicing == 5)
        {
            s.midPushHz = 1850.0f;
            s.midPushDb = -2.4f;
            s.gainMaxDb += 2.5f;
        }
        else
        {
            s.gainMinDb += 2.2f;
            s.gainMaxDb += 3.5f;
            s.bias      += 0.09f;
            s.stage2    += 0.25f;
            s.hpHz      *= 1.24f;
            s.midPushHz *= 1.38f;
            s.midPushDb += 2.4f;
            s.fizzHz    *= 1.08f;
        }
    }
    return s;
}

float BossKatanaAmp::shape(float v, float bias, float stage2, bool bloom) noexcept
{
    const float pre = bloom ? (v * 1.12f / (1.0f + 0.18f * std::abs(v))) : v;
    float s = std::tanh(pre + bias) - std::tanh(bias);
    if (stage2 > 0.0f)
    {
        const float b2 = bias * (bloom ? 0.82f : 0.60f);
        s              = std::tanh(s * (1.0f + 3.0f * stage2) + b2) - std::tanh(b2);
    }
    return s;
}

juce::dsp::Oversampling<float>& BossKatanaAmp::activeOversampler() noexcept
{
    return useFourX ? *os4 : *os2;
}

const juce::dsp::Oversampling<float>& BossKatanaAmp::activeOversampler() const noexcept
{
    return useFourX ? *os4 : *os2;
}

void BossKatanaAmp::prepare(double newSampleRate, int /*maxBlockSize*/, int numChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    numCh      = std::clamp(numChannels, 1, 2);

    os2 = std::make_unique<juce::dsp::Oversampling<float>>(
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    os4 = std::make_unique<juce::dsp::Oversampling<float>>(
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    os2->initProcessing(static_cast<size_t>(kChunk));
    os4->initProcessing(static_cast<size_t>(kChunk));

    for (auto* sm : { &gainSm, &volumeSm, &bassSm, &midSm, &trebleSm, &resonanceSm, &presenceSm, &masterSm })
        sm->reset(sampleRate, static_cast<double>(kSmoothSec));

    standbyMixSm.reset(sampleRate, 0.008);
    soloMixSm.reset(sampleRate, 0.008);

    envAttack  = std::exp(-1.0f / (0.004f * static_cast<float>(sampleRate)));
    envRelease = std::exp(-1.0f / (0.150f * static_cast<float>(sampleRate)));

    const int modCap  = nextPow2(static_cast<int>(sampleRate * 0.045) + 16);
    const int delCap  = nextPow2(static_cast<int>(sampleRate * 1.35) + 64);
    const int sDelCap = nextPow2(static_cast<int>(sampleRate * 1.10) + 64);
    const int revCap1 = nextPow2(static_cast<int>(sampleRate * 0.031) + 16);
    const int revCap2 = nextPow2(static_cast<int>(sampleRate * 0.047) + 16);

    modMask       = modCap - 1;
    delayMask     = delCap - 1;
    soloDelayMask = sDelCap - 1;
    revMask1      = revCap1 - 1;
    revMask2      = revCap2 - 1;

    for (std::size_t c = 0; c < 2; ++c)
    {
        modBuf[c].assign(static_cast<std::size_t>(modCap), 0.0f);
        delayBuf[c].assign(static_cast<std::size_t>(delCap), 0.0f);
        soloDelayBuf[c].assign(static_cast<std::size_t>(sDelCap), 0.0f);
        revBuf1[c].assign(static_cast<std::size_t>(revCap1), 0.0f);
        revBuf2[c].assign(static_cast<std::size_t>(revCap2), 0.0f);

        dcBlock[c].setHighPass(sampleRate, 22.0, 0.707);
        boosterMid[c].setPeaking(sampleRate, 760.0, 0.85, 5.5);
        delayDampLp[c].setLowPass(sampleRate, 4200.0, 0.707);
        soloDelayDampLp[c].setLowPass(sampleRate, 3600.0, 0.707);
        reverbDampLp[c].setLowPass(sampleRate, 4800.0, 0.707);
        globalEqHp[c].setHighPass(sampleRate, 45.0, 0.707);
        globalEqMid[c].setPeaking(sampleRate, 340.0, 1.1, -1.8);
        globalEqHigh[c].setPeaking(sampleRate, 2850.0, 0.9, 1.6);
    }

    reset();
}

void BossKatanaAmp::reset()
{
    if (os2 != nullptr)
        os2->reset();
    if (os4 != nullptr)
        os4->reset();

    for (std::size_t c = 0; c < 2; ++c)
    {
        for (auto* bq : { &boosterMid[c], &tight[c], &push[c], &bloomLow[c], &bloomAir[c],
                          &fizz[c], &dcBlock[c], &bassEq[c], &midEq[c], &trebleEq[c],
                          &contourEq1[c], &contourEq2[c], &resonanceEq[c], &presenceEq[c],
                          &cabResEq1[c], &cabResEq2[c], &airFeelEq1[c], &airFeelEq2[c],
                          &globalEqHp[c], &globalEqMid[c], &globalEqHigh[c],
                          &delayDampLp[c], &soloDelayDampLp[c], &reverbDampLp[c] })
        {
            bq->reset();
        }

        std::fill(modBuf[c].begin(), modBuf[c].end(), 0.0f);
        std::fill(delayBuf[c].begin(), delayBuf[c].end(), 0.0f);
        std::fill(soloDelayBuf[c].begin(), soloDelayBuf[c].end(), 0.0f);
        std::fill(revBuf1[c].begin(), revBuf1[c].end(), 0.0f);
        std::fill(revBuf2[c].begin(), revBuf2[c].end(), 0.0f);
        phaserState[c].fill(0.0f);
    }

    modWritePos       = 0;
    delayWritePos     = 0;
    soloDelayWritePos = 0;
    revPos1           = 0;
    revPos2           = 0;
    modPhase          = 0.0f;
    phaserPhase       = 0.0f;
    powerEnv          = 0.0f;

    gainSm.setCurrentAndTargetValue(params.gain);
    volumeSm.setCurrentAndTargetValue(params.volume);
    bassSm.setCurrentAndTargetValue(params.bass);
    midSm.setCurrentAndTargetValue(params.mid);
    trebleSm.setCurrentAndTargetValue(params.treble);
    resonanceSm.setCurrentAndTargetValue(params.resonance);
    presenceSm.setCurrentAndTargetValue(params.presence);
    masterSm.setCurrentAndTargetValue(params.master);
    standbyMixSm.setCurrentAndTargetValue(params.powerControl == 0 ? 0.0f : 1.0f);
    soloMixSm.setCurrentAndTargetValue(params.soloOn ? 1.0f : 0.0f);

    applyVoicingFilters();
    updateContourAndAuxFilters();
}

void BossKatanaAmp::applyVoicingFilters() noexcept
{
    const auto v = specFor(voicingIdx, variationActive);
    for (std::size_t c = 0; c < 2; ++c)
    {
        tight[c].setHighPass(sampleRate, static_cast<double>(v.hpHz), 0.707);
        push[c].setPeaking(sampleRate, static_cast<double>(v.midPushHz), 0.9, static_cast<double>(v.midPushDb));
        fizz[c].setLowPass(sampleRate, static_cast<double>(v.fizzHz), 0.707);

        if (bloomActive)
        {
            bloomLow[c].setPeaking(sampleRate, 165.0, 0.85, 3.2);
            bloomAir[c].setHighShelf(sampleRate, 3900.0, 0.707, 2.8);
        }
        else
        {
            bloomLow[c].setIdentity();
            bloomAir[c].setIdentity();
        }
    }
}

void BossKatanaAmp::updateContourAndAuxFilters() noexcept
{
    for (std::size_t c = 0; c < 2; ++c)
    {
        switch (contourIdx)
        {
            case 1:
                contourEq1[c].setPeaking(sampleRate, 520.0, 1.15, -4.5);
                contourEq2[c].setPeaking(sampleRate, 2400.0, 0.95, 2.6);
                break;
            case 2:
                contourEq1[c].setPeaking(sampleRate, 840.0, 1.10, 4.2);
                contourEq2[c].setLowShelf(sampleRate, 115.0, 0.707, -2.0);
                break;
            case 3:
                contourEq1[c].setPeaking(sampleRate, 380.0, 1.00, -5.5);
                contourEq2[c].setPeaking(sampleRate, 1650.0, 1.05, 3.6);
                break;
            case 0:
            default:
                contourEq1[c].setIdentity();
                contourEq2[c].setIdentity();
                break;
        }

        switch (cabResIdx)
        {
            case 1: // Modern
                cabResEq1[c].setPeaking(sampleRate, 78.0, 1.45, 3.2);
                cabResEq2[c].setPeaking(sampleRate, 260.0, 1.15, -2.4);
                break;
            case 2: // Deep
                cabResEq1[c].setPeaking(sampleRate, 64.0, 1.30, 4.6);
                cabResEq2[c].setLowShelf(sampleRate, 130.0, 0.707, 1.8);
                break;
            case 0: // Vintage
            default:
                cabResEq1[c].setPeaking(sampleRate, 105.0, 1.15, 2.2);
                cabResEq2[c].setPeaking(sampleRate, 190.0, 1.10, -1.2);
                break;
        }

        switch (airFeelIdx)
        {
            case 0: // Custom (focused close mic)
                airFeelEq1[c].setPeaking(sampleRate, 2100.0, 1.1, 2.2);
                airFeelEq2[c].setLowPass(sampleRate, 9200.0, 0.707);
                break;
            case 2: // Blend (room air + warmth)
                airFeelEq1[c].setLowShelf(sampleRate, 150.0, 0.707, 1.8);
                airFeelEq2[c].setHighShelf(sampleRate, 5200.0, 0.707, 2.5);
                break;
            case 3: // Live (stage punch)
                airFeelEq1[c].setPeaking(sampleRate, 1100.0, 0.9, 2.6);
                airFeelEq2[c].setHighPass(sampleRate, 72.0, 0.707);
                break;
            case 1: // Rec (balanced dual mic)
            default:
                airFeelEq1[c].setPeaking(sampleRate, 140.0, 1.1, 1.4);
                airFeelEq2[c].setHighShelf(sampleRate, 4600.0, 0.707, 1.5);
                break;
        }
    }
}

void BossKatanaAmp::setParams(const AmpParams& newParams) noexcept
{
    params              = newParams;
    params.voicing      = std::clamp(newParams.voicing, 0, kNumVoicings - 1);
    params.gain         = std::clamp(newParams.gain, 0.0f, 1.0f);
    params.volume       = std::clamp(newParams.volume, 0.0f, 1.0f);
    params.bass         = std::clamp(newParams.bass, 0.0f, 1.0f);
    params.mid          = std::clamp(newParams.mid, 0.0f, 1.0f);
    params.treble       = std::clamp(newParams.treble, 0.0f, 1.0f);
    params.contour      = std::clamp(newParams.contour, 0, 3);
    params.resonance    = std::clamp(newParams.resonance, 0.0f, 1.0f);
    params.presence     = std::clamp(newParams.presence, 0.0f, 1.0f);
    params.master       = std::clamp(newParams.master, 0.0f, 1.0f);
    params.powerControl = std::clamp(newParams.powerControl, 0, 3);
    params.cabResonance = std::clamp(newParams.cabResonance, 0, 2);
    params.lineOutAirFeel = std::clamp(newParams.lineOutAirFeel, 0, 3);

    gainSm.setTargetValue(params.gain);
    volumeSm.setTargetValue(params.volume);
    bassSm.setTargetValue(params.bass);
    midSm.setTargetValue(params.mid);
    trebleSm.setTargetValue(params.treble);
    resonanceSm.setTargetValue(params.resonance);
    presenceSm.setTargetValue(params.presence);
    masterSm.setTargetValue(params.master);
    standbyMixSm.setTargetValue(params.powerControl == 0 ? 0.0f : 1.0f);
    soloMixSm.setTargetValue(params.soloOn ? 1.0f : 0.0f);

    if (params.voicing != voicingIdx || params.variation != variationActive || params.bloom != bloomActive)
    {
        voicingIdx      = params.voicing;
        variationActive = params.variation;
        bloomActive     = params.bloom;
        applyVoicingFilters();

        const bool wantFour = specFor(voicingIdx, variationActive).highGain;
        if (wantFour != useFourX)
        {
            useFourX = wantFour;
            if (os2 != nullptr && os4 != nullptr)
                activeOversampler().reset();
        }
    }

    if (params.contour != contourIdx || params.cabResonance != cabResIdx || params.lineOutAirFeel != airFeelIdx)
    {
        contourIdx = params.contour;
        cabResIdx  = params.cabResonance;
        airFeelIdx = params.lineOutAirFeel;
        updateContourAndAuxFilters();
    }
}

int BossKatanaAmp::getLatencySamples() const noexcept
{
    if (os2 == nullptr || os4 == nullptr)
        return 0;
    return static_cast<int>(std::ceil(activeOversampler().getLatencyInSamples()));
}

void BossKatanaAmp::preChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    const auto v = specFor(voicingIdx, variationActive);

    // 0. Optional internal BOOSTER in front of preamp
    if (params.fxBoosterOn)
    {
        const float boostDrive = 1.15f + 2.8f * std::clamp(params.fxBoosterVal, 0.0f, 1.0f);
        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float* d     = sub.getWritePointer(ch);
            for (int i = 0; i < n; ++i)
            {
                const float m = boosterMid[c].process(d[i]);
                d[i]          = 0.92f * std::tanh(m * boostDrive + 0.06f);
            }
        }
    }

    for (int i = 0; i < n; ++i)
    {
        const float g  = gainSm.getNextValue();
        const float db = v.gainMinDb + g * (v.gainMaxDb - v.gainMinDb);
        gainLin[static_cast<std::size_t>(i)] = std::pow(10.0f, db * 0.05f);
    }

    const float bass   = bassSm.skip(n);
    const float mid    = midSm.skip(n);
    const float treble = trebleSm.skip(n);

    bassEq[0].setLowShelf(sampleRate, 120.0, 0.7, static_cast<double>((bass - 0.5f) * 24.0f));
    midEq[0].setPeaking(sampleRate, 650.0, 0.7, static_cast<double>((mid - 0.5f) * 20.0f));
    trebleEq[0].setHighShelf(sampleRate, 3200.0, 0.7, static_cast<double>((treble - 0.5f) * 24.0f));
    copyCoeffs(bassEq[1], bassEq[0]);
    copyCoeffs(midEq[1], midEq[0]);
    copyCoeffs(trebleEq[1], trebleEq[0]);

    // 1. Tight high-pass + mid push + optional Bloom pre-shaping (base rate)
    for (int ch = 0; ch < nch; ++ch)
    {
        const auto c = static_cast<std::size_t>(ch);
        float* d     = sub.getWritePointer(ch);
        for (int i = 0; i < n; ++i)
        {
            float s = push[c].process(tight[c].process(d[i]));
            if (bloomActive)
                s = bloomAir[c].process(bloomLow[c].process(s));
            d[i] = s;
        }
    }

    // 2. Oversampled asymmetric saturation
    juce::dsp::AudioBlock<float> block(sub.getArrayOfWritePointers(), static_cast<size_t>(nch), static_cast<size_t>(n));
    auto& os        = activeOversampler();
    auto up         = os.processSamplesUp(block);
    const int fac   = static_cast<int>(os.getOversamplingFactor());
    const int total = n * fac;
    for (int ch = 0; ch < nch; ++ch)
    {
        float* d = up.getChannelPointer(static_cast<size_t>(ch));
        for (int j = 0; j < total; ++j)
            d[j] = shape(d[j] * gainLin[static_cast<std::size_t>(j / fac)], v.bias, v.stage2, bloomActive);
    }
    os.processSamplesDown(block);

    // 3. Fizz LP, DC block, tone stack, Contour, and Preamp VOLUME
    for (int i = 0; i < n; ++i)
    {
        const float vol = (0.15f + 1.25f * volumeSm.getNextValue()) * v.outTrim;
        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float y      = fizz[c].process(sub.getSample(ch, i));
            y            = dcBlock[c].process(y);
            y            = bassEq[c].process(y);
            y            = midEq[c].process(y);
            y            = trebleEq[c].process(y);
            if (contourIdx != 0)
                y = contourEq2[c].process(contourEq1[c].process(y));
            sub.setSample(ch, i, y * vol);
        }
    }

    // 4. Optional internal Katana [EFFECTS] (MOD, FX, DELAY, REVERB) when enabled on panel
    if (params.fxModOn && !modBuf[0].empty())
    {
        const float depth    = 0.0028f * static_cast<float>(sampleRate) * std::clamp(params.fxModVal, 0.05f, 1.0f);
        const float baseDel  = 0.0075f * static_cast<float>(sampleRate);
        const float phaseInc = 2.0f * std::numbers::pi_v<float> * 0.85f / static_cast<float>(sampleRate);
        const float mix      = 0.45f * std::clamp(params.fxModVal, 0.0f, 1.0f);

        for (int i = 0; i < n; ++i)
        {
            modPhase += phaseInc;
            if (modPhase >= 2.0f * std::numbers::pi_v<float>)
                modPhase -= 2.0f * std::numbers::pi_v<float>;

            for (int ch = 0; ch < nch; ++ch)
            {
                const auto c    = static_cast<std::size_t>(ch);
                const float dry = sub.getSample(ch, i);
                modBuf[c][static_cast<std::size_t>(modWritePos)] = dry;

                const float lfo  = std::sin(modPhase + (ch == 1 ? 1.5707963f : 0.0f));
                const int dSamps = std::clamp(static_cast<int>(baseDel + depth * lfo), 1, modMask - 2);
                const float wet  = modBuf[c][static_cast<std::size_t>((modWritePos - dSamps) & modMask)];
                sub.setSample(ch, i, dry + mix * wet);
            }
            modWritePos = (modWritePos + 1) & modMask;
        }
    }

    if (params.fxFxOn)
    {
        const float rateInc = 2.0f * std::numbers::pi_v<float> * (0.35f + 1.2f * params.fxFxVal) / static_cast<float>(sampleRate);
        const float mix     = 0.42f * std::clamp(params.fxFxVal, 0.0f, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            phaserPhase += rateInc;
            if (phaserPhase >= 2.0f * std::numbers::pi_v<float>)
                phaserPhase -= 2.0f * std::numbers::pi_v<float>;
            const float a = 0.25f + 0.55f * (0.5f + 0.5f * std::sin(phaserPhase));

            for (int ch = 0; ch < nch; ++ch)
            {
                const auto c  = static_cast<std::size_t>(ch);
                const float x = sub.getSample(ch, i);
                float y       = x;
                for (std::size_t st = 0; st < 4; ++st)
                {
                    const float yn     = -a * y + phaserState[c][st];
                    phaserState[c][st] = y + a * yn;
                    y                  = yn;
                }
                sub.setSample(ch, i, x + mix * y);
            }
        }
    }

    if (params.fxDelayOn && !delayBuf[0].empty())
    {
        const int dSamps = std::clamp(static_cast<int>(params.fxTapMs * 0.001f * static_cast<float>(sampleRate)),
                                      32, delayMask - 4);
        const float mix  = 0.55f * std::clamp(params.fxDelayVal, 0.0f, 1.0f);
        for (int i = 0; i < n; ++i)
        {
            for (int ch = 0; ch < nch; ++ch)
            {
                const auto c    = static_cast<std::size_t>(ch);
                const float dry = sub.getSample(ch, i);
                const float tap = delayDampLp[c].process(delayBuf[c][static_cast<std::size_t>((delayWritePos - dSamps) & delayMask)]);
                delayBuf[c][static_cast<std::size_t>(delayWritePos)] = softClip(dry + 0.34f * tap, 1.5f);
                sub.setSample(ch, i, dry + mix * tap);
            }
            delayWritePos = (delayWritePos + 1) & delayMask;
        }
    }

    if (params.fxReverbOn && !revBuf1[0].empty() && !revBuf2[0].empty())
    {
        const float mix = 0.42f * std::clamp(params.fxReverbVal, 0.0f, 1.0f);
        const int d1    = std::max(16, revMask1 - 8);
        const int d2    = std::max(16, revMask2 - 8);
        for (int i = 0; i < n; ++i)
        {
            for (int ch = 0; ch < nch; ++ch)
            {
                const auto c    = static_cast<std::size_t>(ch);
                const float dry = sub.getSample(ch, i);
                const float t1  = revBuf1[c][static_cast<std::size_t>((revPos1 - d1 + ch * 17) & revMask1)];
                const float t2  = revBuf2[c][static_cast<std::size_t>((revPos2 - d2 + ch * 29) & revMask2)];
                const float wet = reverbDampLp[c].process(0.55f * (t1 + t2));
                revBuf1[c][static_cast<std::size_t>(revPos1)] = softClip(dry + 0.58f * wet, 1.5f);
                revBuf2[c][static_cast<std::size_t>(revPos2)] = softClip(t1 - 0.52f * wet, 1.5f);
                sub.setSample(ch, i, dry + mix * wet);
            }
            revPos1 = (revPos1 + 1) & revMask1;
            revPos2 = (revPos2 + 1) & revMask2;
        }
    }
}

void BossKatanaAmp::powerChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    // 1. [SOLO] Boost + Solo Delay (clickless 8 ms crossfade)
    if ((params.soloOn || soloMixSm.isSmoothing()) && !soloDelayBuf[0].empty())
    {
        const float targetBoost = 1.0f + 1.51f * std::clamp(params.soloLevel, 0.0f, 1.0f); // up to +8 dB
        const float sDelMix     = 0.45f * std::clamp(params.soloDelay, 0.0f, 1.0f);
        const int sDelSamps     = std::clamp(static_cast<int>(params.soloTapMs * 0.001f * static_cast<float>(sampleRate)),
                                             32, soloDelayMask - 4);

        for (int i = 0; i < n; ++i)
        {
            const float sMix = soloMixSm.getNextValue();
            const float gain = 1.0f + sMix * (targetBoost - 1.0f);

            for (int ch = 0; ch < nch; ++ch)
            {
                const auto c    = static_cast<std::size_t>(ch);
                const float dry = sub.getSample(ch, i) * gain;
                const float tap = soloDelayDampLp[c].process(
                    soloDelayBuf[c][static_cast<std::size_t>((soloDelayWritePos - sDelSamps) & soloDelayMask)]);
                soloDelayBuf[c][static_cast<std::size_t>(soloDelayWritePos)] = softClip(dry + 0.32f * tap, 1.5f);
                sub.setSample(ch, i, dry + (sMix * sDelMix) * tap);
            }
            soloDelayWritePos = (soloDelayWritePos + 1) & soloDelayMask;
        }
    }

    // 2. Power Amp Feedback Loop: RESONANCE (82 Hz) + PRESENCE (3.8 kHz)
    const float resonance = resonanceSm.skip(n);
    const float presence  = presenceSm.skip(n);
    resonanceEq[0].setPeaking(sampleRate, 82.0, 1.15, static_cast<double>((resonance - 0.5f) * 12.0f));
    presenceEq[0].setHighShelf(sampleRate, 3800.0, 0.7, static_cast<double>((presence - 0.3f) * 11.0f));
    copyCoeffs(resonanceEq[1], resonanceEq[0]);
    copyCoeffs(presenceEq[1], presenceEq[0]);

    // 3. POWER CONTROL scaling (0=Standby, 1=0.5W, 2=Half, 3=Max 100W)
    float preDrive   = 1.0f;
    float clipCeil   = 1.28f;
    float postMakeup = 1.0f;
    float sagScale   = 1.0f;
    if (params.powerControl == 1) // 0.5W (rich cranked power-stage compression at whisper output)
    {
        preDrive   = 1.85f;
        clipCeil   = 0.54f;
        postMakeup = 0.72f;
        sagScale   = 1.45f;
    }
    else if (params.powerControl == 2) // Half (50W)
    {
        preDrive   = 1.32f;
        clipCeil   = 0.88f;
        postMakeup = 0.88f;
        sagScale   = 1.20f;
    }

    for (int i = 0; i < n; ++i)
    {
        const float m          = masterSm.getNextValue();
        const float standbyMix = standbyMixSm.getNextValue();

        float peak = 0.0f;
        for (int ch = 0; ch < nch; ++ch)
            peak = std::max(peak, std::abs(sub.getSample(ch, i)));

        const float coef = (peak > powerEnv) ? envAttack : envRelease;
        powerEnv         = peak + coef * (powerEnv - peak);

        // Tube Logic + Bloom elastic power sag
        const float bloomBoost = bloomActive ? 1.08f : 1.0f;
        const float sagDepth   = std::min(0.82f, (0.15f + 0.52f * m) * sagScale);
        const float sag        = 1.0f - sagDepth * (powerEnv / (powerEnv + (bloomActive ? 0.48f : 0.60f)));
        const float powerGain  = (0.22f + 1.55f * m) * sag * bloomBoost;

        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float x      = resonanceEq[c].process(sub.getSample(ch, i));
            x            = presenceEq[c].process(x);
            x            = cabResEq2[c].process(cabResEq1[c].process(x));
            x            = softClip(x * powerGain * preDrive, clipCeil) * postMakeup;

            if (params.lineOutOn)
                x = airFeelEq2[c].process(airFeelEq1[c].process(x));

            if (params.globalEqOn)
                x = globalEqHigh[c].process(globalEqMid[c].process(globalEqHp[c].process(x)));

            sub.setSample(ch, i, softClip(x, 1.35f) * standbyMix);
        }
    }
}

void BossKatanaAmp::processPreamp(juce::AudioBuffer<float>& buffer)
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

void BossKatanaAmp::processPowerAmp(juce::AudioBuffer<float>& buffer)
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
