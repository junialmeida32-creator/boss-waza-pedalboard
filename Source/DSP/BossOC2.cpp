#include "BossOC2.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossOC2::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    detectHp.setHighPass(currentSampleRate, 30.0, 0.707);
    detectLp.setLowPass(currentSampleRate, 240.0, 0.707);
    oct1PostLp.setLowPass(currentSampleRate, 260.0, 0.707);
    oct1PostLp2.setLowPass(currentSampleRate, 260.0, 0.707);
    oct2PostLp.setLowPass(currentSampleRate, 145.0, 0.707);
    oct2PostLp2.setLowPass(currentSampleRate, 145.0, 0.707);
    subOutHp.setHighPass(currentSampleRate, 24.0, 0.707);

    envAtkCoeff   = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.003));
    envRelCoeff   = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.045));
    minHalfPeriod = std::max(4, static_cast<int>(currentSampleRate / 700.0));

    for (auto* sm : { &directSm, &oct1Sm, &oct2Sm })
        sm->reset(currentSampleRate, 0.020);
    wetMixSmooth.reset(currentSampleRate, 0.008);

    reset();
}

void BossOC2::reset()
{
    detectHp.reset();
    detectLp.reset();
    oct1PostLp.reset();
    oct1PostLp2.reset();
    oct2PostLp.reset();
    oct2PostLp2.reset();
    subOutHp.reset();

    envFollower    = 0.0f;
    prevPositive   = false;
    oct1Flip       = false;
    oct2Flip       = false;
    samplesSinceZc = 0;

    directSm.setCurrentAndTargetValue(targetDirect);
    oct1Sm.setCurrentAndTargetValue(targetOct1);
    oct2Sm.setCurrentAndTargetValue(targetOct2);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    wasBypassed = bypassed;
}

void BossOC2::setDirectLevel(float normalized) noexcept
{
    targetDirect = juce::jlimit(0.0f, 1.0f, normalized);
    directSm.setTargetValue(targetDirect);
}

void BossOC2::setOct1Level(float normalized) noexcept
{
    targetOct1 = juce::jlimit(0.0f, 1.0f, normalized);
    oct1Sm.setTargetValue(targetOct1);
}

void BossOC2::setOct2Level(float normalized) noexcept
{
    targetOct2 = juce::jlimit(0.0f, 1.0f, normalized);
    oct2Sm.setTargetValue(targetOct2);
}

void BossOC2::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossOC2::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (bypassed && !wetMixSmooth.isSmoothing())
    {
        wasBypassed = true;
        return;
    }

    if (wasBypassed)
    {
        detectHp.reset();
        detectLp.reset();
        oct1PostLp.reset();
        oct1PostLp2.reset();
        oct2PostLp.reset();
        oct2PostLp2.reset();
        subOutHp.reset();
        envFollower    = 0.0f;
        prevPositive   = false;
        samplesSinceZc = 0;
        wasBypassed    = false;
    }

    auto* ch0 = buffer.getWritePointer(0);
    auto* ch1 = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float dirLvl  = directSm.getNextValue();
        const float oct1Lvl = oct1Sm.getNextValue();
        const float oct2Lvl = oct2Sm.getNextValue();
        const float wetMix  = wetMixSmooth.getNextValue();

        const float inL  = ch0[i];
        const float inR  = (ch1 != nullptr) ? ch1[i] : inL;
        const float mono = (ch1 != nullptr) ? 0.5f * (inL + inR) : inL;

        // 1. Pre-filter ~240 Hz + envelope follower
        const float filtered = detectLp.process(detectHp.process(mono));
        const float absSig   = std::abs(filtered);
        const float coeff    = (absSig > envFollower) ? envAtkCoeff : envRelCoeff;
        envFollower          = coeff * envFollower + (1.0f - coeff) * absSig;

        // 2. Monophonic zero-crossing divider (/2 and /4) with Schmitt-trigger hysteresis
        ++samplesSinceZc;
        const float schmitt = std::max(0.0005f, envFollower * 0.06f);
        if (!prevPositive && filtered > schmitt && samplesSinceZc >= minHalfPeriod && envFollower > 0.0015f)
        {
            prevPositive = true;
            oct1Flip     = !oct1Flip;
            if (oct1Flip)
                oct2Flip = !oct2Flip;
            samplesSinceZc = 0;
        }
        else if (prevPositive && filtered < -schmitt)
        {
            prevPositive = false;
        }

        // 3. Envelope-modulated square waves shaped through 4th-order analog LPFs + 24 Hz HPF
        const float envAmp  = envFollower * 1.45f;
        const float rawOct1 = (oct1Flip ? 1.0f : -1.0f) * envAmp;
        const float rawOct2 = (oct2Flip ? 1.0f : -1.0f) * envAmp;

        const float oct1Sig = oct1PostLp2.process(oct1PostLp.process(rawOct1)) * (oct1Lvl * 1.25f);
        const float oct2Sig = oct2PostLp2.process(oct2PostLp.process(rawOct2)) * (oct2Lvl * 1.25f);
        const float subSum  = subOutHp.process(oct1Sig + oct2Sig);

        const float wetL = inL * dirLvl + subSum;
        ch0[i]           = inL + wetMix * (wetL - inL);

        if (ch1 != nullptr)
        {
            const float wetR = inR * dirLvl + subSum;
            ch1[i]           = inR + wetMix * (wetR - inR);
        }
    }
}

} // namespace BossBD2Sim::DSP
