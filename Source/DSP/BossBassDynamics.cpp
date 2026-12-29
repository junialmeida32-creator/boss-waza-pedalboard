#include "BossBassDynamics.h"
#include "LoudnessTables.h"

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
} // namespace

// ============================================================================
// BossBC1X — Multiband Bass Compressor (140 Hz / 1.2 kHz)
// ============================================================================

void BossBC1X::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
    spec.numChannels      = 1;

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto c = static_cast<std::size_t>(ch);
        lowCrossoverLP[c].prepare(spec);
        lowCrossoverLP[c].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        lowCrossoverLP[c].setCutoffFrequency(140.0f);
        lowCrossoverLP[c].setResonance(0.5f);

        lowCrossoverHP[c].prepare(spec);
        lowCrossoverHP[c].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        lowCrossoverHP[c].setCutoffFrequency(140.0f);
        lowCrossoverHP[c].setResonance(0.5f);

        highCrossoverLP[c].prepare(spec);
        highCrossoverLP[c].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        highCrossoverLP[c].setCutoffFrequency(1200.0f);
        highCrossoverLP[c].setResonance(0.5f);

        highCrossoverHP[c].prepare(spec);
        highCrossoverHP[c].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        highCrossoverHP[c].setCutoffFrequency(1200.0f);
        highCrossoverHP[c].setResonance(0.5f);
    }

    dryBuffer.setSize(2, std::max(1, maxBlockSize), false, true, true);

    levelGainSmooth.reset(currentSampleRate, 0.015);
    wetMixSmooth.reset(currentSampleRate, 0.008); // 8 ms clickless bypass

    updateParameters();
    levelGainSmooth.setCurrentAndTargetValue(makeupGain);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);

    reset();
}

void BossBC1X::reset()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto c = static_cast<std::size_t>(ch);
        lowCrossoverLP[c].reset();
        lowCrossoverHP[c].reset();
        highCrossoverLP[c].reset();
        highCrossoverHP[c].reset();
    }

    bandEnvelopes.fill(0.0f);
    bandGainSmooth.fill(1.0f);
    dryBuffer.clear();
    currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
}

void BossBC1X::setLevel(float normalizedLevel) noexcept
{
    levelNorm = juce::jlimit(0.0f, 1.0f, normalizedLevel);
    updateParameters();
}

void BossBC1X::setRelease(float normalizedRelease) noexcept
{
    releaseNorm = juce::jlimit(0.0f, 1.0f, normalizedRelease);
    updateParameters();
}

void BossBC1X::setRatio(float normalizedRatio) noexcept
{
    ratioNorm = juce::jlimit(0.0f, 1.0f, normalizedRatio);
    updateParameters();
}

void BossBC1X::setThreshold(float normalizedThreshold) noexcept
{
    thresholdNorm = juce::jlimit(0.0f, 1.0f, normalizedThreshold);
    updateParameters();
}

void BossBC1X::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
    if (bypassed)
        currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
}

void BossBC1X::updateParameters() noexcept
{
    // THRESHOLD: clockwise increases compression depth (-10 dB subtle down to -42 dB deep sustain)
    thresholdDb = -10.0f - thresholdNorm * 32.0f;

    // RATIO: 1.5:1 up to 16:1 (studio limiting at the top)
    ratioValue = 1.5f + std::pow(ratioNorm, 1.35f) * 14.5f;

    // Fast MDP bass attack (~4.5 ms) preserves finger/pick transient punch
    constexpr float attackSec = 0.0045f;
    attackCoeff = std::exp(-1.0f / static_cast<float>(currentSampleRate * attackSec));

    // RELEASE knob: 35 ms (tight slap recovery) to 420 ms (smooth fingerstyle sustain)
    const float releaseSec = 0.035f + std::pow(releaseNorm, 1.5f) * 0.385f;
    releaseCoeff           = std::exp(-1.0f / static_cast<float>(currentSampleRate * releaseSec));

    // LEVEL: -12 dB to +12 dB output trim + gentle auto-makeup
    const float userLevelDb  = (levelNorm - 0.5f) * 24.0f;
    const float autoMakeupDb = thresholdNorm * 4.5f;
    makeupGain               = juce::Decibels::decibelsToGain(userLevelDb + autoMakeupDb);
    levelGainSmooth.setTargetValue(makeupGain);
}

void BossBC1X::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (bypassed && !wetMixSmooth.isSmoothing())
    {
        currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
        return;
    }

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize(2, numSamples, false, false, true);

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

    auto* left  = buffer.getWritePointer(0);
    auto* right = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    const auto* dryL = dryBuffer.getReadPointer(0);
    const auto* dryR = (numChannels > 1) ? dryBuffer.getReadPointer(1) : dryL;

    // Bass MDP calibration: higher threshold offset on Low band (<140 Hz) keeps fundamental solid
    constexpr std::array<float, kNumBands> bandThreshOffsetDb { 4.2f, 0.0f, -1.8f };
    constexpr std::array<float, kNumBands> bandRatioScale     { 0.78f, 1.0f, 1.15f };
    constexpr float kneeWidthDb = 6.5f;

    constexpr float kMakeUp = 1.45f; // about what the default setting takes away

    float maxBlockGrDb = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float inL = left[i];
        const float inR = (right != nullptr) ? right[i] : inL;

        const float lowL  = lowCrossoverLP[0].processSample(0, inL);
        const float restL = lowCrossoverHP[0].processSample(0, inL);
        const float midL  = highCrossoverLP[0].processSample(0, restL);
        const float highL = highCrossoverHP[0].processSample(0, restL);

        float lowR = lowL, midR = midL, highR = highL;
        if (right != nullptr)
        {
            lowR              = lowCrossoverLP[1].processSample(0, inR);
            const float restR = lowCrossoverHP[1].processSample(0, inR);
            midR              = highCrossoverLP[1].processSample(0, restR);
            highR             = highCrossoverHP[1].processSample(0, restR);
        }

        const std::array<float, kNumBands> bandPeak {
            std::max(std::abs(lowL), std::abs(lowR)),
            std::max(std::abs(midL), std::abs(midR)),
            std::max(std::abs(highL), std::abs(highR))
        };

        std::array<float, kNumBands> bandGain { 1.0f, 1.0f, 1.0f };

        for (std::size_t b = 0; b < kNumBands; ++b)
        {
            const float envIn = bandPeak[b];
            const float coeff = (envIn > bandEnvelopes[b]) ? attackCoeff : releaseCoeff;
            bandEnvelopes[b]  = coeff * bandEnvelopes[b] + (1.0f - coeff) * envIn;

            const float envDb  = juce::Decibels::gainToDecibels(bandEnvelopes[b] + 1.0e-7f, -90.0f);
            const float thresh = thresholdDb + bandThreshOffsetDb[b];
            const float ratio  = std::max(1.0f, ratioValue * bandRatioScale[b]);
            const float slope  = 1.0f - (1.0f / ratio);

            const float overDb = envDb - thresh;
            float grDb         = 0.0f;
            if (overDb > 0.5f * kneeWidthDb)
            {
                grDb = overDb * slope;
            }
            else if (overDb > -0.5f * kneeWidthDb)
            {
                const float x = overDb + 0.5f * kneeWidthDb;
                grDb          = slope * (x * x) / (2.0f * kneeWidthDb);
            }

            maxBlockGrDb      = std::max(maxBlockGrDb, grDb);
            const float tgtG  = juce::Decibels::decibelsToGain(-grDb);
            bandGainSmooth[b] = 0.92f * bandGainSmooth[b] + 0.08f * tgtG;
            bandGain[b]       = bandGainSmooth[b];
        }

        const float outGain = levelGainSmooth.getNextValue() * kMakeUp;
        const float wetMix  = wetMixSmooth.getNextValue();

        const float wetL = (lowL * bandGain[0] + midL * bandGain[1] + highL * bandGain[2]) * outGain;
        left[i]          = dryL[i] + wetMix * (wetL - dryL[i]);

        if (right != nullptr)
        {
            const float wetR = (lowR * bandGain[0] + midR * bandGain[1] + highR * bandGain[2]) * outGain;
            right[i]         = dryR[i] + wetMix * (wetR - dryR[i]);
        }
    }

    if (bypassed)
    {
        currentGainReductionDb.store(0.0f, std::memory_order_relaxed);
    }
    else
    {
        const float prevGr = currentGainReductionDb.load(std::memory_order_relaxed);
        const float decay  = std::exp(-static_cast<float>(numSamples) / static_cast<float>(currentSampleRate * 0.14));
        const float nextGr = std::max(maxBlockGrDb, prevGr * decay);
        currentGainReductionDb.store(nextGr, std::memory_order_relaxed);
    }
}

// ============================================================================
// BossBB1X — Multiband Bass Driver (<130 Hz clean + 2x OS Mid/High Drive + Blend + EQ)
// ============================================================================

void BossBB1X::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
    spec.numChannels      = 1;

    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        subCrossoverLP[ch].prepare(spec);
        subCrossoverLP[ch].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        subCrossoverLP[ch].setCutoffFrequency(130.0f);
        subCrossoverLP[ch].setResonance(0.5f);

        midHighCrossoverHP[ch].prepare(spec);
        midHighCrossoverHP[ch].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        midHighCrossoverHP[ch].setCutoffFrequency(130.0f);
        midHighCrossoverHP[ch].setResonance(0.5f);

        preMidFocus[ch].setPeaking(currentSampleRate, 780.0, 0.90, 3.2);
        postDriveLp[ch].setLowPass(currentSampleRate, std::min(5800.0, currentSampleRate * 0.42), 0.72);
    }

    for (auto* sm : { &levelSm, &blendSm, &lowSm, &highSm, &driveSm })
        sm->reset(currentSampleRate, 0.020);
    wetMixSmooth.reset(currentSampleRate, 0.008);

    lastLowCoeff  = -1.0f;
    lastHighCoeff = -1.0f;
    updateEqFilters(targetLow, targetHigh);

    reset();
}

void BossBB1X::reset()
{
    loudnessTrim.reset();
    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        subCrossoverLP[ch].reset();
        midHighCrossoverHP[ch].reset();
        preMidFocus[ch].reset();
        postDriveLp[ch].reset();
        lowShelfEq[ch].reset();
        highShelfEq[ch].reset();
        prevMidHighIn[ch] = 0.0f;
    }

    levelSm.setCurrentAndTargetValue(targetLevel);
    blendSm.setCurrentAndTargetValue(targetBlend);
    lowSm.setCurrentAndTargetValue(targetLow);
    highSm.setCurrentAndTargetValue(targetHigh);
    driveSm.setCurrentAndTargetValue(targetDrive);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    wasBypassed = bypassed;
}

void BossBB1X::setLevel(float normalizedLevel) noexcept
{
    targetLevel = juce::jlimit(0.0f, 1.0f, normalizedLevel);
    levelSm.setTargetValue(targetLevel);
}

void BossBB1X::setBlend(float normalizedBlend) noexcept
{
    targetBlend = juce::jlimit(0.0f, 1.0f, normalizedBlend);
    blendSm.setTargetValue(targetBlend);
}

void BossBB1X::setLow(float normalizedLow) noexcept
{
    targetLow = juce::jlimit(0.0f, 1.0f, normalizedLow);
    lowSm.setTargetValue(targetLow);
}

void BossBB1X::setHigh(float normalizedHigh) noexcept
{
    targetHigh = juce::jlimit(0.0f, 1.0f, normalizedHigh);
    highSm.setTargetValue(targetHigh);
}

void BossBB1X::setDrive(float normalizedDrive) noexcept
{
    targetDrive = juce::jlimit(0.0f, 1.0f, normalizedDrive);
    driveSm.setTargetValue(targetDrive);
}

void BossBB1X::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossBB1X::updateEqFilters(float lowVal, float highVal) noexcept
{
    if (std::abs(lowVal - lastLowCoeff) > 0.002f)
    {
        lastLowCoeff = lowVal;
        const double lowDb = static_cast<double>((lowVal - 0.5f) * 20.0f); // +/- 10 dB @ 65 Hz
        lowShelfEq[0].setLowShelf(currentSampleRate, 65.0, 0.707, lowDb);
        copyBiquadCoeffs(lowShelfEq[1], lowShelfEq[0]);
    }

    if (std::abs(highVal - lastHighCoeff) > 0.002f)
    {
        lastHighCoeff = highVal;
        const double highDb = static_cast<double>((highVal - 0.5f) * 20.0f); // +/- 10 dB @ 3.2 kHz
        highShelfEq[0].setHighShelf(currentSampleRate, 3200.0, 0.707, highDb);
        copyBiquadCoeffs(highShelfEq[1], highShelfEq[0]);
    }
}

float BossBB1X::shapeBassDriveSample(float x, float driveGain) noexcept
{
    const float u    = x * driveGain;
    // Asymmetric Class-A JFET / MDP harmonic waveshaper with auto-headroom compensation
    const float asym = u + 0.14f * u * u / (1.0f + std::abs(u));
    const float sat  = std::tanh(asym);
    const float norm = 1.0f / std::sqrt(1.0f + 0.22f * driveGain);
    return sat * norm * 1.35f;
}

void BossBB1X::process(juce::AudioBuffer<float>& buffer)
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
        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            subCrossoverLP[ch].reset();
            midHighCrossoverHP[ch].reset();
            preMidFocus[ch].reset();
            postDriveLp[ch].reset();
            lowShelfEq[ch].reset();
            highShelfEq[ch].reset();
            prevMidHighIn[ch] = 0.0f;
        }
        wasBypassed = false;
    }

    // The table is for the driven path alone, so weight it by BLEND. It scales the finished mix because the
    // two paths are partly out of phase: changing their ratio would change the tone.
    loudnessTrim.beginBlockDb(loudnessCurveDb(LoudnessTables::kBb1x[0], targetDrive) * targetBlend, numSamples);
    for (int i = 0; i < numSamples; ++i)
    {
        const float trim     = loudnessTrim.next();
        const float lvlVal   = levelSm.getNextValue();
        const float blendVal = blendSm.getNextValue();
        const float lowVal   = lowSm.getNextValue();
        const float highVal  = highSm.getNextValue();
        const float drvVal   = driveSm.getNextValue();
        const float wetMix   = wetMixSmooth.getNextValue();

        if ((i & 15) == 0)
            updateEqFilters(lowVal, highVal);

        const float driveGain = 1.15f + std::pow(drvVal, 1.55f) * 16.85f;
        const float outGain   = juce::Decibels::decibelsToGain((lvlVal - 0.5f) * 24.0f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto c    = static_cast<std::size_t>(ch);
            const float dry = buffer.getSample(ch, i);

            // 1. Split at 130 Hz (Linkwitz-Riley 2nd-order: Q=0.5, HP inverted)
            const float subBand = subCrossoverLP[c].processSample(0, dry);
            const float midHigh = preMidFocus[c].process(-midHighCrossoverHP[c].processSample(0, dry));

            // 2. Lightweight zero-latency 2x oversampled waveshaping on mids/highs
            const float midInterp  = 0.5f * (prevMidHighIn[c] + midHigh);
            prevMidHighIn[c]       = midHigh;
            const float shapedHalf = shapeBassDriveSample(midInterp, driveGain);
            const float shapedFull = shapeBassDriveSample(midHigh, driveGain);
            const float drivenMid  = postDriveLp[c].process(0.5f * (shapedHalf + shapedFull));

            // 3. Recombine phase-coherent clean sub (<130 Hz) + driven mids/highs (>130 Hz)
            const float cleanSubTight = 1.15f * std::tanh(subBand * (1.05f + 0.35f * drvVal));
            float drivenFull          = cleanSubTight + drivenMid;

            // 4. Active 2-band post-drive EQ (LOW 65 Hz / HIGH 3.2 kHz)
            drivenFull = highShelfEq[c].process(lowShelfEq[c].process(drivenFull));

            // 5. Phase-coherent parallel BLEND between direct bass and driven/EQ signal
            const float blended = ((1.0f - blendVal) * dry + blendVal * drivenFull) * outGain * trim;

            buffer.setSample(ch, i, dry + wetMix * (blended - dry));
        }
    }
}

} // namespace BossBD2Sim::DSP
