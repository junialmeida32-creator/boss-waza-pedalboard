#include "BossOverdrive.h"
#include "LoudnessTables.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossOverdrive::OnePole::setLowPass(double sr, double cutoffHz) noexcept
{
    const double safeSr = std::max(8000.0, sr);
    const double fc     = std::clamp(cutoffHz, 5.0, safeSr * 0.45);
    b1 = static_cast<float>(std::exp(-2.0 * std::numbers::pi_v<double> * fc / safeSr));
    a0 = 1.0f - b1;
}

BossOverdrive::BossOverdrive(Variant v) noexcept
    : variant(v)
{
}

void BossOverdrive::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    levelSmooth.reset(currentSampleRate, 0.010);
    driveSmooth.reset(currentSampleRate, 0.010);
    toneSmooth.reset(currentSampleRate, 0.010);
    mixSmooth.reset(currentSampleRate, 0.008);

    const double osRate = currentSampleRate * 2.0;
    for (int ch = 0; ch < 2; ++ch)
    {
        inHpf[static_cast<std::size_t>(ch)].setLowPass(currentSampleRate, 34.0);
        fbHpf[static_cast<std::size_t>(ch)].setLowPass(osRate, (variant == Variant::SD1W && customMode) ? 360.0 : 720.0);
        toneLpf[static_cast<std::size_t>(ch)].setLowPass(currentSampleRate, 1800.0);
        postLpf[static_cast<std::size_t>(ch)].setLowPass(currentSampleRate, variant == Variant::OD1 ? 5200.0 : 6200.0);
        dcBlock[static_cast<std::size_t>(ch)].setLowPass(currentSampleRate, 12.0);
        osDownLpf[static_cast<std::size_t>(ch)].setLowPass(osRate, currentSampleRate * 0.42);
    }

    reset();
}

void BossOverdrive::reset()
{
    loudnessTrim.reset();
    levelSmooth.setCurrentAndTargetValue(levelNorm);
    driveSmooth.setCurrentAndTargetValue(driveNorm);
    toneSmooth.setCurrentAndTargetValue(toneNorm);
    mixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto idx = static_cast<std::size_t>(ch);
        inHpf[idx].reset();
        fbHpf[idx].reset();
        toneLpf[idx].reset();
        postLpf[idx].reset();
        dcBlock[idx].reset();
        osDownLpf[idx].reset();
        prevSample[idx] = 0.0f;
    }
}

void BossOverdrive::setLevel(float norm) noexcept
{
    levelNorm = juce::jlimit(0.0f, 1.0f, norm);
    levelSmooth.setTargetValue(levelNorm);
}

void BossOverdrive::setTone(float norm) noexcept
{
    toneNorm = juce::jlimit(0.0f, 1.0f, norm);
    toneSmooth.setTargetValue(toneNorm);
}

void BossOverdrive::setDrive(float norm) noexcept
{
    driveNorm = juce::jlimit(0.0f, 1.0f, norm);
    driveSmooth.setTargetValue(driveNorm);
}

void BossOverdrive::setCustomMode(bool isCustom) noexcept
{
    if (customMode != isCustom)
    {
        customMode = isCustom;
        const double osRate = currentSampleRate * 2.0;
        const double fbFc   = (variant == Variant::SD1W && customMode) ? 360.0 : 720.0;
        for (int ch = 0; ch < 2; ++ch)
            fbHpf[static_cast<std::size_t>(ch)].setLowPass(osRate, fbFc);
    }
}

void BossOverdrive::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    mixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

float BossOverdrive::processSample(int ch, float x, float drv, float ton, float lvl) noexcept
{
    const auto idx = static_cast<std::size_t>(ch);

    // 1. Input buffer coupling HPF (C1 = 0.047 uF)
    const float cleanIn = inHpf[idx].processHP(x);

    // 2. 2x oversampled non-inverting op-amp + asymmetric 2-vs-1 silicon diode clipping
    const bool isWazaCustom = (variant == Variant::SD1W && customMode);
    const float maxGain     = isWazaCustom ? 46.0f : (variant == Variant::OD1 ? 34.0f : 36.0f);
    const float opGain      = 1.0f + std::pow(drv, 1.65f) * maxGain;
    const float posScale    = isWazaCustom ? 1.35f : 1.15f; // 2 series diodes forward
    const float negScale    = isWazaCustom ? 0.72f : 0.58f; // 1 diode reverse (even-order warmth)

    auto clipAsym = [posScale, negScale](float v) noexcept -> float
    {
        if (v >= 0.0f)
            return posScale * std::tanh(v / posScale);
        return -negScale * std::tanh(-v / negScale);
    };

    const float midX = 0.5f * (prevSample[idx] + cleanIn);
    prevSample[idx]  = cleanIn;

    float osAcc = 0.0f;
    for (int sub = 0; sub < 2; ++sub)
    {
        const float sIn    = (sub == 0) ? midX : cleanIn;
        const float hpPart = fbHpf[idx].processHP(sIn);
        // Non-inverting op-amp: clean unity path + frequency-shaped gain path
        const float preClip = sIn + opGain * hpPart;
        const float clipped = clipAsym(preClip);
        osAcc = osDownLpf[idx].processLP(clipped);
    }

    // Remove DC offset introduced by asymmetric clipping
    float wet = dcBlock[idx].processHP(osAcc);

    // 3. Tone stack (OD-1 has fixed vintage rolloff; SD-1 / SD-1W have active Tone control)
    if (variant == Variant::OD1)
    {
        wet = postLpf[idx].processLP(wet);
    }
    else
    {
        const double toneFc = isWazaCustom
            ? (750.0 + static_cast<double>(ton) * 4400.0)
            : (680.0 + static_cast<double>(ton) * 3800.0);
        toneLpf[idx].setLowPass(currentSampleRate, toneFc);
        const float dark = toneLpf[idx].processLP(wet);
        const float tilt = 0.55f + ton * 0.85f;
        wet = postLpf[idx].processLP((1.0f - ton * 0.45f) * dark + (ton * 0.45f) * wet * tilt);
    }

    // 4. Output Level potentiometer
    const float outGain = std::pow(lvl, 1.35f) * (isWazaCustom ? 1.85f : 1.55f);
    return wet * outGain;
}

void BossOverdrive::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    if (bypassed && !mixSmooth.isSmoothing())
        return;

    const int nCh      = std::min(buffer.getNumChannels(), currentNumChannels);
    const int nSamples = buffer.getNumSamples();
    if (nCh <= 0 || nSamples <= 0)
        return;

    const std::size_t curve = (variant == Variant::OD1) ? 0u : ((variant == Variant::SD1W && customMode) ? 2u : 1u);
    loudnessTrim.beginBlock(LoudnessTables::kOverdrive[curve], driveNorm, nSamples);

    for (int i = 0; i < nSamples; ++i)
    {
        const float trim = loudnessTrim.next();
        const float m   = mixSmooth.getNextValue();
        const float drv = driveSmooth.getNextValue();
        const float ton = toneSmooth.getNextValue();
        const float lvl = levelSmooth.getNextValue();
        for (int ch = 0; ch < nCh; ++ch)
        {
            const float dry = buffer.getSample(ch, i);
            const float wet = processSample(ch, dry, drv, ton, lvl) * trim;
            buffer.setSample(ch, i, dry + m * (wet - dry));
        }
    }
}

} // namespace BossBD2Sim::DSP
