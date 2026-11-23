#include "BossAC2.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

namespace
{

inline void copyBiquadCoeffs(Biquad& dst, const Biquad& src) noexcept
{
    dst.b0 = src.b0;
    dst.b1 = src.b1;
    dst.b2 = src.b2;
    dst.a1 = src.a1;
    dst.a2 = src.a2;
}

inline float cleanSoftClip(float x, float ceiling = 1.35f) noexcept
{
    return ceiling * std::tanh(x / ceiling);
}

} // namespace

void BossAC2::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    maxBlock          = std::max(16, maxBlockSize);
    numCh             = std::clamp(numChannels, 1, 2);

    fastAtk = std::exp(-1.0f / (0.0012f * static_cast<float>(currentSampleRate)));
    fastRel = std::exp(-1.0f / (0.0180f * static_cast<float>(currentSampleRate)));
    slowAtk = std::exp(-1.0f / (0.0160f * static_cast<float>(currentSampleRate)));
    slowRel = std::exp(-1.0f / (0.0850f * static_cast<float>(currentSampleRate)));

    levelSm.reset(currentSampleRate, kParamSmoothTimeSec);
    topSm.reset(currentSampleRate, kParamSmoothTimeSec);
    bodySm.reset(currentSampleRate, kParamSmoothTimeSec);
    bypassMixSm.reset(currentSampleRate, kBypassSmoothTimeSec);

    activeMode    = targetMode;
    lastTopCoeff  = -1.0f;
    lastBodyCoeff = -1.0f;
    updateModeFilters();
    updateDynamicFilters(targetTop, targetBody);
    reset();
}

void BossAC2::reset()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto c = static_cast<std::size_t>(ch);
        subsonicHp[c].reset();
        magScoop1[c].reset();
        magScoop2[c].reset();
        pickHp[c].reset();
        fastEnv[c] = 0.0f;
        slowEnv[c] = 0.0f;
        modal1[c].reset();
        modal2[c].reset();
        modal3[c].reset();
        bodyWarmShelf[c].reset();
        modeShape1[c].reset();
        modeShape2[c].reset();
        topShelf[c].reset();
        topPeak[c].reset();
        airLimitLp[c].reset();
    }

    levelSm.setCurrentAndTargetValue(targetLevel);
    topSm.setCurrentAndTargetValue(targetTop);
    bodySm.setCurrentAndTargetValue(targetBody);
    bypassMixSm.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);
    wasBypassed = targetBypassed;
}

void BossAC2::setLevel(float normalizedLevel) noexcept
{
    targetLevel = std::clamp(normalizedLevel, 0.0f, 1.0f);
    levelSm.setTargetValue(targetLevel);
}

void BossAC2::setTop(float normalizedTop) noexcept
{
    targetTop = std::clamp(normalizedTop, 0.0f, 1.0f);
    topSm.setTargetValue(targetTop);
}

void BossAC2::setBody(float normalizedBody) noexcept
{
    targetBody = std::clamp(normalizedBody, 0.0f, 1.0f);
    bodySm.setTargetValue(targetBody);
}

void BossAC2::setMode(Mode newMode) noexcept
{
    const int idx = std::clamp(static_cast<int>(newMode), 0, 3);
    targetMode    = static_cast<Mode>(idx);
}

void BossAC2::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    bypassMixSm.setTargetValue(shouldBypass ? 0.0f : 1.0f);
}

void BossAC2::updateModeFilters() noexcept
{
    const double sr = currentSampleRate;

    // Pick-attack transient detector HPF (~2.6 kHz) & ultrasonic smooth roll-off (~15.5 kHz)
    pickHp[0].setHighPass(sr, 2600.0, 0.707);
    airLimitLp[0].setLowPass(sr, std::min(15500.0, sr * 0.44), 0.707);

    switch (activeMode)
    {
        case Mode::Jumbo:
            // Deep jumbo acoustic body: lower subsonic cutoff, deep Helmholtz/top modes (~95 / 185 / 390 Hz)
            subsonicHp[0].setHighPass(sr, 55.0, 0.75);
            magScoop1[0].setPeaking(sr, 520.0, 1.15, -9.5);
            magScoop2[0].setPeaking(sr, 820.0, 1.35, -7.0);
            modal1[0].setBandPass(sr, 95.0, 3.8);
            modal2[0].setBandPass(sr, 185.0, 4.2);
            modal3[0].setBandPass(sr, 390.0, 4.5);
            modeShape1[0].setLowShelf(sr, 135.0, 0.75, 4.8);
            modeShape2[0].setHighShelf(sr, 4200.0, 0.70, 2.5);
            break;

        case Mode::Enhance:
            // Articulate Dreadnought with enhanced upper-mid & string presence (3.2 - 6.5 kHz) for band mix
            subsonicHp[0].setHighPass(sr, 65.0, 0.72);
            magScoop1[0].setPeaking(sr, 480.0, 1.10, -8.5);
            magScoop2[0].setPeaking(sr, 780.0, 1.25, -6.5);
            modal1[0].setBandPass(sr, 105.0, 3.6);
            modal2[0].setBandPass(sr, 215.0, 4.0);
            modal3[0].setBandPass(sr, 430.0, 4.6);
            modeShape1[0].setPeaking(sr, 3600.0, 1.10, 5.2);
            modeShape2[0].setHighShelf(sr, 6200.0, 0.75, 4.5);
            break;

        case Mode::Piezo:
            // Tight low end + direct undersaddle piezo quack & percussive attack (2.4 - 4.2 kHz)
            subsonicHp[0].setHighPass(sr, 82.0, 0.80);
            magScoop1[0].setPeaking(sr, 450.0, 1.00, -10.5);
            magScoop2[0].setPeaking(sr, 740.0, 1.30, -7.5);
            modal1[0].setBandPass(sr, 112.0, 3.5);
            modal2[0].setBandPass(sr, 228.0, 3.9);
            modal3[0].setBandPass(sr, 445.0, 4.4);
            modeShape1[0].setLowShelf(sr, 150.0, 0.75, -4.5);
            modeShape2[0].setPeaking(sr, 3100.0, 1.30, 6.8);
            break;

        case Mode::Standard:
        default:
            // Classic Dreadnought acoustic balance (105 / 215 / 430 Hz modal box)
            subsonicHp[0].setHighPass(sr, 65.0, 0.72);
            magScoop1[0].setPeaking(sr, 500.0, 1.10, -8.5);
            magScoop2[0].setPeaking(sr, 800.0, 1.30, -6.0);
            modal1[0].setBandPass(sr, 105.0, 3.7);
            modal2[0].setBandPass(sr, 215.0, 4.2);
            modal3[0].setBandPass(sr, 430.0, 4.6);
            modeShape1[0].setLowShelf(sr, 125.0, 0.72, 2.2);
            modeShape2[0].setPeaking(sr, 4500.0, 1.05, 3.0);
            break;
    }

    copyBiquadCoeffs(pickHp[1], pickHp[0]);
    copyBiquadCoeffs(airLimitLp[1], airLimitLp[0]);
    copyBiquadCoeffs(subsonicHp[1], subsonicHp[0]);
    copyBiquadCoeffs(magScoop1[1], magScoop1[0]);
    copyBiquadCoeffs(magScoop2[1], magScoop2[0]);
    copyBiquadCoeffs(modal1[1], modal1[0]);
    copyBiquadCoeffs(modal2[1], modal2[0]);
    copyBiquadCoeffs(modal3[1], modal3[0]);
    copyBiquadCoeffs(modeShape1[1], modeShape1[0]);
    copyBiquadCoeffs(modeShape2[1], modeShape2[0]);
}

void BossAC2::updateDynamicFilters(float topVal, float bodyVal) noexcept
{
    if (std::abs(topVal - lastTopCoeff) < 1e-3f && std::abs(bodyVal - lastBodyCoeff) < 1e-3f)
        return;

    lastTopCoeff  = topVal;
    lastBodyCoeff = bodyVal;

    const double sr = currentSampleRate;

    // BODY warm low-mid wood shelf (165 Hz)
    const double bodyShelfDb = -3.0 + 9.5 * static_cast<double>(bodyVal);
    bodyWarmShelf[0].setLowShelf(sr, 165.0, 0.72, bodyShelfDb);
    copyBiquadCoeffs(bodyWarmShelf[1], bodyWarmShelf[0]);

    // TOP control: string brilliance high-shelf (3.4 kHz) + bronze harmonic air peak (7.2 kHz)
    const double topShelfDb = -8.0 + 18.0 * static_cast<double>(topVal);
    const double topPeakDb  = -4.0 + 12.0 * static_cast<double>(topVal);
    topShelf[0].setHighShelf(sr, 3400.0, 0.72, topShelfDb);
    topPeak[0].setPeaking(sr, std::min(7200.0, sr * 0.38), 1.15, topPeakDb);
    copyBiquadCoeffs(topShelf[1], topShelf[0]);
    copyBiquadCoeffs(topPeak[1], topPeak[0]);
}

void BossAC2::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    if (numSamples <= 0 || numChannels <= 0)
        return;

    if (targetMode != activeMode)
    {
        activeMode = targetMode;
        updateModeFilters();
    }

    if (targetBypassed && !bypassMixSm.isSmoothing())
    {
        wasBypassed = true;
        return;
    }

    if (wasBypassed && !targetBypassed)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            subsonicHp[c].reset();
            magScoop1[c].reset();
            magScoop2[c].reset();
            pickHp[c].reset();
            fastEnv[c] = 0.0f;
            slowEnv[c] = 0.0f;
            modal1[c].reset();
            modal2[c].reset();
            modal3[c].reset();
            bodyWarmShelf[c].reset();
            modeShape1[c].reset();
            modeShape2[c].reset();
            topShelf[c].reset();
            topPeak[c].reset();
            airLimitLp[c].reset();
        }
        wasBypassed = false;
    }

    const float transientScale = (activeMode == Mode::Enhance) ? 0.55f
                               : (activeMode == Mode::Piezo)   ? 0.65f
                                                               : 0.35f;
    const float modalW1 = (activeMode == Mode::Jumbo) ? 1.55f : (activeMode == Mode::Piezo ? 0.70f : 1.25f);
    const float modalW2 = (activeMode == Mode::Jumbo) ? 1.35f : (activeMode == Mode::Piezo ? 0.85f : 1.15f);
    const float modalW3 = 0.95f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float lvl     = levelSm.getNextValue();
        const float topVal  = topSm.getNextValue();
        const float bodyVal = bodySm.getNextValue();
        const float mix     = bypassMixSm.getNextValue();

        if ((i & 15) == 0)
            updateDynamicFilters(topVal, bodyVal);

        const float outGain  = 0.25f + 1.55f * lvl;
        const float bodyGain = 0.20f + 1.65f * bodyVal;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto c    = static_cast<std::size_t>(ch);
            const float dry = buffer.getSample(ch, i);

            // Stage 1: subsonic filter + magnetic mid scoop + pick-attack transient enhancer
            const float subClean = subsonicHp[c].process(dry);
            const float scooped  = magScoop2[c].process(magScoop1[c].process(subClean));

            const float highPick = pickHp[c].process(subClean);
            const float absPick  = std::abs(highPick);
            fastEnv[c]           = absPick + ((absPick > fastEnv[c]) ? fastAtk : fastRel) * (fastEnv[c] - absPick);
            slowEnv[c]           = absPick + ((absPick > slowEnv[c]) ? slowAtk : slowRel) * (slowEnv[c] - absPick);
            const float transBoost = 1.0f + transientScale * std::clamp((fastEnv[c] - slowEnv[c]) * 8.0f, 0.0f, 1.2f);
            const float stg1       = scooped + (highPick * (transBoost - 1.0f));

            // Stage 2 (BODY): 3 parallel modal body resonators + warm wood shelf
            const float m1      = modal1[c].process(stg1);
            const float m2      = modal2[c].process(stg1);
            const float m3      = modal3[c].process(stg1);
            const float bodyBox = bodyGain * (modalW1 * m1 + modalW2 * m2 + modalW3 * m3);
            const float stg2    = bodyWarmShelf[c].process(stg1 * 0.78f + bodyBox);

            // Stage 3: Mode voicing curve (Standard / Jumbo / Enhance / Piezo)
            const float stg3 = modeShape2[c].process(modeShape1[c].process(stg2));

            // Stage 4: TOP brilliance control + clean soft-clip + LEVEL
            float wet = topPeak[c].process(topShelf[c].process(stg3));
            wet       = airLimitLp[c].process(wet);
            wet       = cleanSoftClip(wet * outGain, 1.35f);

            buffer.setSample(ch, i, dry + mix * (wet - dry));
        }
    }
}

} // namespace BossBD2Sim::DSP
