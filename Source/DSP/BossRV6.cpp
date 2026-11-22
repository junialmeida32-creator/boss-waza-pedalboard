#include "BossRV6.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

namespace
{

constexpr int nextPowerOfTwo(int value) noexcept
{
    int p = 1;
    while (p < value)
        p <<= 1;
    return p;
}

inline float softLimitTank(float x) noexcept
{
    constexpr float kCeiling = 1.65f;
    return kCeiling * std::tanh(x / kCeiling);
}

// Mutually coprime diffuser primes (in samples @ 48 kHz) for L & R stereo spread
constexpr std::array<int, 4> kDiffuserPrimesL { 149, 211, 307, 419 };
constexpr std::array<int, 4> kDiffuserPrimesR { 163, 229, 331, 443 };
constexpr std::array<int, 2> kSpringChirpPrimesL { 53, 89 };
constexpr std::array<int, 2> kSpringChirpPrimesR { 61, 97 };

// Mutually coprime 8-line FDN delay lengths (@ 48 kHz, spanning ~23 ms .. ~65.4 ms)
constexpr std::array<int, 8> kTankPrimes {
    1103, 1307, 1549, 1789, 2083, 2399, 2741, 3137
};

} // namespace

void BossRV6::AllPassDelay::allocate(int maxSamples)
{
    const int size = nextPowerOfTwo(std::max(16, maxSamples + 8));
    buffer.assign(static_cast<std::size_t>(size), 0.0f);
    mask     = size - 1;
    writeIdx = 0;
}

void BossRV6::AllPassDelay::reset() noexcept
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writeIdx = 0;
}

float BossRV6::AllPassDelay::process(float input, float coeff) noexcept
{
    const int readIdx     = (writeIdx - delaySamps) & mask;
    const float delayed   = buffer[static_cast<std::size_t>(readIdx)];
    const float feed      = input - coeff * delayed;
    buffer[static_cast<std::size_t>(writeIdx)] = feed;
    writeIdx              = (writeIdx + 1) & mask;
    return delayed + coeff * feed;
}

void BossRV6::TankLine::allocate(int maxSamples)
{
    const int size = nextPowerOfTwo(std::max(64, maxSamples + 64));
    buffer.assign(static_cast<std::size_t>(size), 0.0f);
    mask     = size - 1;
    writeIdx = 0;
}

void BossRV6::TankLine::reset() noexcept
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writeIdx = 0;
    dampLpf.reset();
    dcBlocker.reset();
}

void BossRV6::TankLine::write(float sample) noexcept
{
    buffer[static_cast<std::size_t>(writeIdx)] = sample;
    writeIdx = (writeIdx + 1) & mask;
}

float BossRV6::TankLine::readInterpolated(float delayInSamples) const noexcept
{
    const float clamped = std::clamp(delayInSamples, 1.0f, static_cast<float>(mask - 4));
    const int intDelay  = static_cast<int>(clamped);
    const float frac    = clamped - static_cast<float>(intDelay);

    const int idx0 = (writeIdx - intDelay) & mask;
    const int idx1 = (idx0 - 1) & mask;
    const float s0 = buffer[static_cast<std::size_t>(idx0)];
    const float s1 = buffer[static_cast<std::size_t>(idx1)];
    return s0 + frac * (s1 - s0);
}

void BossRV6::ShimmerShifter::prepare(double sampleRate)
{
    const double srScale = std::max(8000.0, sampleRate) / 48000.0;
    grainLen             = std::max(512, static_cast<int>(std::round(2400.0 * srScale)));
    const int cap        = nextPowerOfTwo(grainLen * 2 + 64);
    buffer.assign(static_cast<std::size_t>(cap), 0.0f);
    mask   = cap - 1;
    phaseA = 0.0f;

    hpf.prepare(sampleRate);
    hpf.setCutoff(220.0f);
    silkLpf.prepare(sampleRate);
    silkLpf.setCutoff(4600.0f);

    reset();
}

void BossRV6::ShimmerShifter::reset() noexcept
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writeIdx = 0;
    phaseA   = 0.0f;
    hpf.reset();
    silkLpf.reset();
}

float BossRV6::ShimmerShifter::process(float input) noexcept
{
    buffer[static_cast<std::size_t>(writeIdx)] = input;

    // For +1 octave (rate = 2.0x write), relative read delay drops by 1 sample/sample
    // so fractional phase decreases cleanly in [0, 1) across a Hann grain window.
    const float grainF  = static_cast<float>(grainLen);
    const float phaseB  = phaseA + 0.5f - std::floor(phaseA + 0.5f);

    auto readTap = [this, grainF](float phase) noexcept -> float
    {
        const float delaySamps = 2.0f + phase * grainF;
        const int iDel         = static_cast<int>(delaySamps);
        const float frac       = delaySamps - static_cast<float>(iDel);
        const int r0           = (writeIdx - iDel) & mask;
        const int r1           = (r0 - 1) & mask;
        return buffer[static_cast<std::size_t>(r0)]
             + frac * (buffer[static_cast<std::size_t>(r1)] - buffer[static_cast<std::size_t>(r0)]);
    };

    const float tapA = readTap(phaseA);
    const float tapB = readTap(phaseB);

    // sin^2(pi*p) + sin^2(pi*(p+0.5)) == 1.0 constant amplitude sum
    const float winA = std::sin(std::numbers::pi_v<float> * phaseA);
    const float winB = std::sin(std::numbers::pi_v<float> * phaseB);
    const float mix  = tapA * (winA * winA) + tapB * (winB * winB);

    phaseA -= 1.0f / grainF;
    if (phaseA < 0.0f)
        phaseA += 1.0f;

    writeIdx = (writeIdx + 1) & mask;

    const float highPassed = hpf.processHighPass(mix);
    return silkLpf.processLowPass(highPassed);
}

void BossRV6::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    baseSampleRate   = std::max(8000.0, sampleRate);
    preparedChannels = std::max(1, numChannels);

    const double srScale = baseSampleRate / 48000.0;

    for (std::size_t s = 0; s < kNumDiffuserStages; ++s)
    {
        const int lenL = std::max(11, static_cast<int>(std::round(static_cast<double>(kDiffuserPrimesL[s]) * srScale)));
        const int lenR = std::max(13, static_cast<int>(std::round(static_cast<double>(kDiffuserPrimesR[s]) * srScale)));
        diffuserL[s].allocate(lenL + 16);
        diffuserL[s].delaySamps = lenL;
        diffuserR[s].allocate(lenR + 16);
        diffuserR[s].delaySamps = lenR;
    }

    for (std::size_t s = 0; s < 2; ++s)
    {
        const int cL = std::max(7, static_cast<int>(std::round(static_cast<double>(kSpringChirpPrimesL[s]) * srScale)));
        const int cR = std::max(9, static_cast<int>(std::round(static_cast<double>(kSpringChirpPrimesR[s]) * srScale)));
        springChirpL[s].allocate(cL + 16);
        springChirpL[s].delaySamps = cL;
        springChirpR[s].allocate(cR + 16);
        springChirpR[s].delaySamps = cR;
    }

    for (int i = 0; i < kNumLines; ++i)
    {
        auto& line           = tankLines[static_cast<std::size_t>(i)];
        const double scaled  = static_cast<double>(kTankPrimes[static_cast<std::size_t>(i)]) * srScale;
        const int maxCap     = static_cast<int>(std::ceil(scaled * 1.25)) + 128;
        line.allocate(maxCap);
        line.baseSamples     = static_cast<float>(scaled);
        line.lfoPhase        = static_cast<float>(i) * (std::numbers::pi_v<float> * 0.25f);
        line.dampLpf.prepare(baseSampleRate);
        line.dcBlocker.prepare(baseSampleRate);
        line.dcBlocker.setCutoff(12.0f);
    }

    const int maxPreDelay = std::max(64, static_cast<int>(std::ceil(0.050 * baseSampleRate)));
    const int preSize     = nextPowerOfTwo(maxPreDelay + 8);
    preDelayBufL.assign(static_cast<std::size_t>(preSize), 0.0f);
    preDelayBufR.assign(static_cast<std::size_t>(preSize), 0.0f);
    preDelayMask = preSize - 1;

    shimmerShifter.prepare(baseSampleRate);

    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        wetOutHpf[ch].prepare(baseSampleRate);
        wetOutLpf[ch].prepare(baseSampleRate);
        springMidLpf[ch].prepare(baseSampleRate);
        springMidLpf[ch].setCutoff(2600.0f);
        preDelayFilter[ch].prepare(baseSampleRate);
        preDelayFilter[ch].setCutoff(6500.0f);
    }

    // Quadrature tank LFO ~0.55 Hz, excursion ~0.22 ms
    lfoPhaseInc = (2.0f * std::numbers::pi_v<float> * 0.55f) / static_cast<float>(baseSampleRate);
    lfoDepth    = static_cast<float>(0.00022 * baseSampleRate);

    smoothedELevel.reset(baseSampleRate, kParamSmoothTimeSec);
    smoothedTone.reset(baseSampleRate, kParamSmoothTimeSec);
    smoothedTime.reset(baseSampleRate, kParamSmoothTimeSec);
    smoothedShimmerMix.reset(baseSampleRate, kParamSmoothTimeSec);
    smoothedSpringMix.reset(baseSampleRate, kParamSmoothTimeSec);
    smoothedActiveMix.reset(baseSampleRate, kBypassSmoothTimeSec);

    reset();
}

void BossRV6::resetTankOnly() noexcept
{
    for (auto& d : diffuserL)
        d.reset();
    for (auto& d : diffuserR)
        d.reset();
    for (auto& s : springChirpL)
        s.reset();
    for (auto& s : springChirpR)
        s.reset();
    for (int i = 0; i < kNumLines; ++i)
    {
        auto& line    = tankLines[static_cast<std::size_t>(i)];
        line.reset();
        line.lfoPhase = static_cast<float>(i) * (std::numbers::pi_v<float> * 0.25f);
    }

    std::fill(preDelayBufL.begin(), preDelayBufL.end(), 0.0f);
    std::fill(preDelayBufR.begin(), preDelayBufR.end(), 0.0f);
    preDelayWrite = 0;

    shimmerShifter.reset();

    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        wetOutHpf[ch].reset();
        wetOutLpf[ch].reset();
        springMidLpf[ch].reset();
        preDelayFilter[ch].reset();
    }
}

void BossRV6::reset()
{
    resetTankOnly();

    smoothedELevel.setCurrentAndTargetValue(targetELevel);
    smoothedTone.setCurrentAndTargetValue(targetTone);
    smoothedTime.setCurrentAndTargetValue(targetTime);
    smoothedShimmerMix.setCurrentAndTargetValue(targetMode == Mode::Shimmer ? 1.0f : 0.0f);
    smoothedSpringMix.setCurrentAndTargetValue(targetMode == Mode::Spring ? 1.0f : 0.0f);
    smoothedActiveMix.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);
    clearedWhileBypassed = targetBypassed;

    updateControlDerivedState(targetTone, targetTime, targetMode == Mode::Shimmer ? 1.0f : 0.0f);
}

void BossRV6::setELevel(float normalizedLevel) noexcept
{
    targetELevel = std::clamp(normalizedLevel, 0.0f, 1.0f);
    smoothedELevel.setTargetValue(targetELevel);
}

void BossRV6::setTone(float normalizedTone) noexcept
{
    targetTone = std::clamp(normalizedTone, 0.0f, 1.0f);
    smoothedTone.setTargetValue(targetTone);
}

void BossRV6::setTime(float normalizedTime) noexcept
{
    targetTime = std::clamp(normalizedTime, 0.0f, 1.0f);
    smoothedTime.setTargetValue(targetTime);
}

void BossRV6::setMode(Mode newMode) noexcept
{
    if (targetMode == newMode)
        return;

    targetMode = newMode;
    smoothedShimmerMix.setTargetValue(targetMode == Mode::Shimmer ? 1.0f : 0.0f);
    smoothedSpringMix.setTargetValue(targetMode == Mode::Spring ? 1.0f : 0.0f);
}

void BossRV6::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    smoothedActiveMix.setTargetValue(targetBypassed ? 0.0f : 1.0f);
    if (!targetBypassed)
        clearedWhileBypassed = false;
}

void BossRV6::updateControlDerivedState(float toneVal, float timeVal, float shimmerAmt) noexcept
{
    const float t = std::clamp(toneVal, 0.0f, 1.0f);
    const float tm = std::clamp(timeVal, 0.0f, 1.0f);

    float modeTimeScale = 1.0f;
    float modePreMs     = 14.0f;
    float modeSizeScale = 1.0f;
    float modeDampBias  = 1.0f;
    float modeHpHz      = 95.0f;
    float modeDiffCoeff = 0.62f;
    float modeTrim      = 1.0f;

    switch (targetMode)
    {
        case Mode::Room:
            modeTimeScale = 0.68f;
            modePreMs     = 6.0f;
            modeSizeScale = 0.72f;
            modeDampBias  = 1.10f;
            modeHpHz      = 115.0f;
            modeDiffCoeff = 0.56f;
            modeTrim      = 0.96f;
            break;

        case Mode::Hall:
            modeTimeScale = 1.04f;
            modePreMs     = 19.0f;
            modeSizeScale = 1.05f;
            modeDampBias  = 0.92f;
            modeHpHz      = 80.0f;
            modeDiffCoeff = 0.65f;
            modeTrim      = 1.04f;
            break;

        case Mode::Plate:
            modeTimeScale = 0.92f;
            modePreMs     = 4.0f;
            modeSizeScale = 0.90f;
            modeDampBias  = 1.28f;
            modeHpHz      = 140.0f;
            modeDiffCoeff = 0.71f;
            modeTrim      = 1.02f;
            break;

        case Mode::Spring:
            modeTimeScale = 0.66f;
            modePreMs     = 11.0f;
            modeSizeScale = 0.78f;
            modeDampBias  = 0.98f;
            modeHpHz      = 175.0f;
            modeDiffCoeff = 0.48f;
            modeTrim      = 1.05f;
            break;

        case Mode::Shimmer:
            modeTimeScale = 1.06f;
            modePreMs     = 16.0f;
            modeSizeScale = 1.04f;
            modeDampBias  = 0.88f;
            modeHpHz      = 120.0f;
            modeDiffCoeff = 0.66f;
            modeTrim      = 1.00f;
            break;
    }

    // Exponential RT60 curve (~0.35 s at 0.0 -> ~9.5 s at 1.0, scaled by mode)
    const float baseRt60      = 0.35f * std::pow(9.5f / 0.35f, tm);
    const float effectiveRt60 = std::clamp(baseRt60 * modeTimeScale, 0.24f, 10.2f);

    // Damping LP inside tank + wet output filter
    const float nyquistGuard = static_cast<float>(baseSampleRate) * 0.42f;
    dampCutoffHz = std::clamp(1150.0f * std::pow(10.0f, t) * modeDampBias, 850.0f, nyquistGuard);
    outCutoffHz  = std::clamp(1350.0f * std::pow(10.5f, t), 900.0f, nyquistGuard);
    hpCutoffHz   = modeHpHz;

    diffuserCoeff   = modeDiffCoeff;
    modeWetTrim     = modeTrim;
    preDelaySamples = std::clamp(modePreMs * 0.001f * static_cast<float>(baseSampleRate),
                                 1.0f,
                                 static_cast<float>(preDelayMask - 2));

    shimmerShifter.silkLpf.setCutoff(std::clamp(2600.0f + 3400.0f * t * (1.0f - 0.1f * shimmerAmt),
                                                1800.0f,
                                                nyquistGuard));

    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        wetOutHpf[ch].setCutoff(hpCutoffHz);
        wetOutLpf[ch].setCutoff(outCutoffHz);
    }

    const float invSr = 1.0f / static_cast<float>(baseSampleRate);
    for (int i = 0; i < kNumLines; ++i)
    {
        auto& line          = tankLines[static_cast<std::size_t>(i)];
        const float delayS  = (line.baseSamples * modeSizeScale) * invSr;
        const float rawGain = std::exp(-6.9077553f * delayS / effectiveRt60);
        line.fbGain         = std::clamp(rawGain, 0.05f, 0.991f);
        line.dampLpf.setCutoff(dampCutoffHz);
    }
}

void BossRV6::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    // Bit-transparent steady bypass fast path
    if (targetBypassed && !smoothedActiveMix.isSmoothing())
    {
        if (!clearedWhileBypassed)
        {
            resetTankOnly();
            clearedWhileBypassed = true;
        }
        return;
    }

    const float modeSizeScale = (targetMode == Mode::Room)   ? 0.72f
                              : (targetMode == Mode::Plate)  ? 0.90f
                              : (targetMode == Mode::Spring) ? 0.78f
                              : (targetMode == Mode::Hall)   ? 1.05f
                                                             : 1.04f;
    const float twoPi         = 2.0f * std::numbers::pi_v<float>;

    for (int i = 0; i < numSamples; ++i)
    {
        const float eLevel     = smoothedELevel.getNextValue();
        const float toneVal    = smoothedTone.getNextValue();
        const float timeVal    = smoothedTime.getNextValue();
        const float shimmerAmt = smoothedShimmerMix.getNextValue();
        const float springAmt  = smoothedSpringMix.getNextValue();
        const float activeMix  = smoothedActiveMix.getNextValue();

        if ((i & 15) == 0)
            updateControlDerivedState(toneVal, timeVal, shimmerAmt);

        const float dryL = buffer.getSample(0, i);
        const float dryR = (numChannels >= 2) ? buffer.getSample(1, i) : dryL;

        // Pre-delay + gentle input headroom conditioning
        preDelayBufL[static_cast<std::size_t>(preDelayWrite)] = dryL;
        preDelayBufR[static_cast<std::size_t>(preDelayWrite)] = dryR;

        const int preReadIdx = (preDelayWrite - static_cast<int>(preDelaySamples)) & preDelayMask;
        preDelayWrite        = (preDelayWrite + 1) & preDelayMask;

        float inL = preDelayFilter[0].processLowPass(preDelayBufL[static_cast<std::size_t>(preReadIdx)]);
        float inR = preDelayFilter[1].processLowPass(preDelayBufR[static_cast<std::size_t>(preReadIdx)]);

        // Optional Spring dispersion chirp prior to main diffusion
        if (springAmt > 0.001f)
        {
            float sprL = springChirpL[0].process(inL, 0.72f);
            sprL       = springChirpL[1].process(sprL, -0.68f);
            sprL       = springMidLpf[0].processLowPass(sprL * 1.15f);

            float sprR = springChirpR[0].process(inR, 0.72f);
            sprR       = springChirpR[1].process(sprR, -0.68f);
            sprR       = springMidLpf[1].processLowPass(sprR * 1.15f);

            inL += springAmt * (sprL - inL);
            inR += springAmt * (sprR - inR);
        }

        // 4-stage series stereo diffusion (independent primes L vs R)
        float diffL = inL;
        float diffR = inR;
        for (std::size_t s = 0; s < kNumDiffuserStages; ++s)
        {
            const float stageCoeff = (s & 1u) ? -diffuserCoeff : diffuserCoeff;
            diffL                  = diffuserL[s].process(diffL, stageCoeff);
            diffR                  = diffuserR[s].process(diffR, stageCoeff);
        }

        // Read all 8 modulated delay lines
        std::array<float, kNumLines> x {};
        float sum = 0.0f;

        for (int k = 0; k < kNumLines; ++k)
        {
            auto& line = tankLines[static_cast<std::size_t>(k)];
            line.lfoPhase += lfoPhaseInc;
            if (line.lfoPhase >= twoPi)
                line.lfoPhase -= twoPi;

            const float modOffsets = lfoDepth * std::sin(line.lfoPhase);
            const float targetDel  = line.baseSamples * modeSizeScale + modOffsets;
            float tap              = line.readInterpolated(targetDel);

            tap = line.dampLpf.processLowPass(tap);
            tap = line.dcBlocker.processHighPass(tap);
            tap = softLimitTank(tap);

            x[static_cast<std::size_t>(k)] = tap;
            sum += tap;
        }

        // 8-line Householder matrix: out_i = x_i - 0.25 * sum
        const float householderMean = 0.25f * sum;

        // Shimmer +1 octave generation fed strictly energy-conservingly into tank
        float octaveUp = 0.0f;
        if (shimmerAmt > 0.001f)
            octaveUp = shimmerShifter.process(sum * 0.20f) * shimmerAmt;

        // Inject stereo diffused input across even (L-dominant) and odd (R-dominant) lines
        const float injL = diffL * 0.36f + diffR * 0.12f;
        const float injR = diffR * 0.36f + diffL * 0.12f;
        const float normalFeedbackScale = 1.0f - 0.18f * shimmerAmt;

        for (int k = 0; k < kNumLines; ++k)
        {
            auto& line       = tankLines[static_cast<std::size_t>(k)];
            const float hOut = x[static_cast<std::size_t>(k)] - householderMean;
            const float inj  = ((k & 1) == 0) ? injL : injR;
            const float shim = octaveUp * (((k & 2) == 0) ? 0.30f : -0.22f);
            const float next = softLimitTank(inj + line.fbGain * (normalFeedbackScale * hOut + shim));
            line.write(next);
        }

        // Decorrelated stereo wet extraction with positive mono-sum coherence (no phase cancellation)
        float rawWetL = 0.42f * (x[0] + x[2] + x[4] + x[6]) + 0.14f * (x[1] - x[3] + x[5] + x[7]);
        float rawWetR = 0.42f * (x[1] + x[3] + x[5] + x[7]) + 0.14f * (x[0] + x[2] - x[4] + x[6]);

        rawWetL = wetOutLpf[0].processLowPass(wetOutHpf[0].processHighPass(rawWetL * modeWetTrim));
        rawWetR = wetOutLpf[1].processLowPass(wetOutHpf[1].processHighPass(rawWetR * modeWetTrim));

        // E.LEVEL mix law: preserve 100% dry through 0.72, then smoothly fade dry -> 0 toward 1.00 (kill-dry)
        float dryGain = 1.0f;
        float wetGain = 0.0f;
        if (eLevel <= 0.72f)
        {
            const float norm = eLevel / 0.72f;
            wetGain          = std::pow(norm, 1.15f) * 0.92f;
            dryGain          = 1.0f;
        }
        else
        {
            const float killNorm = (eLevel - 0.72f) / 0.28f;
            dryGain              = std::cos(killNorm * (std::numbers::pi_v<float> * 0.5f));
            wetGain              = 0.92f + 0.18f * killNorm;
        }

        if (numChannels == 1)
        {
            const float monoWet   = 0.5f * (rawWetL + rawWetR);
            const float effectOut = dryL * dryGain + monoWet * wetGain;
            buffer.setSample(0, i, dryL + activeMix * (effectOut - dryL));
        }
        else
        {
            const float effL = dryL * dryGain + rawWetL * wetGain;
            const float effR = dryR * dryGain + rawWetR * wetGain;
            buffer.setSample(0, i, dryL + activeMix * (effL - dryL));
            buffer.setSample(1, i, dryR + activeMix * (effR - dryR));

            for (int ch = 2; ch < numChannels; ++ch)
            {
                const float pass = buffer.getSample(ch, i);
                buffer.setSample(ch, i, pass);
            }
        }
    }
}

} // namespace BossBD2Sim::DSP
