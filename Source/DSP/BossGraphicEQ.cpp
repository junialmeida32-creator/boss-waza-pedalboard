#include "BossGraphicEQ.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

namespace
{
constexpr float kMaxBoostCutDb = 15.0f;
constexpr float kSafetyKnee    = 3.9810717f; // +12 dBFS
} // namespace

void BossGraphicEQ::DoubleBiquad::setLowShelf(double sr, double freq, double q, double gainDb) noexcept
{
    if (std::abs(gainDb) < 1e-4)
    {
        b0 = 1.0; b1 = 0.0; b2 = 0.0; a1 = 0.0; a2 = 0.0;
        return;
    }

    const double A      = std::pow(10.0, gainDb / 40.0);
    const double w0     = 2.0 * std::numbers::pi_v<double> * std::clamp(freq, 10.0, sr * 0.45) / sr;
    const double cosW0  = std::cos(w0);
    const double sinW0  = std::sin(w0);
    const double alpha  = sinW0 / (2.0 * std::max(0.1, q));
    const double twoSqA = 2.0 * std::sqrt(A) * alpha;

    const double a0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSqA;
    b0 = (A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqA)) / a0;
    b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0)) / a0;
    b2 = (A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqA)) / a0;
    a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cosW0)) / a0;
    a2 = ((A + 1.0) + (A - 1.0) * cosW0 - twoSqA) / a0;
}

void BossGraphicEQ::DoubleBiquad::setHighShelf(double sr, double freq, double q, double gainDb) noexcept
{
    if (std::abs(gainDb) < 1e-4)
    {
        b0 = 1.0; b1 = 0.0; b2 = 0.0; a1 = 0.0; a2 = 0.0;
        return;
    }

    const double A      = std::pow(10.0, gainDb / 40.0);
    const double w0     = 2.0 * std::numbers::pi_v<double> * std::clamp(freq, 10.0, sr * 0.45) / sr;
    const double cosW0  = std::cos(w0);
    const double sinW0  = std::sin(w0);
    const double alpha  = sinW0 / (2.0 * std::max(0.1, q));
    const double twoSqA = 2.0 * std::sqrt(A) * alpha;

    const double a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqA;
    b0 = (A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqA)) / a0;
    b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0)) / a0;
    b2 = (A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqA)) / a0;
    a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosW0)) / a0;
    a2 = ((A + 1.0) - (A - 1.0) * cosW0 - twoSqA) / a0;
}

void BossGraphicEQ::DoubleBiquad::setPeaking(double sr, double freq, double q, double gainDb) noexcept
{
    if (std::abs(gainDb) < 1e-4)
    {
        b0 = 1.0; b1 = 0.0; b2 = 0.0; a1 = 0.0; a2 = 0.0;
        return;
    }

    const double A     = std::pow(10.0, gainDb / 40.0);
    const double w0    = 2.0 * std::numbers::pi_v<double> * std::clamp(freq, 10.0, sr * 0.45) / sr;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * std::max(0.1, q));

    const double a0 = 1.0 + alpha / A;
    b0 = (1.0 + alpha * A) / a0;
    b1 = (-2.0 * cosW0) / a0;
    b2 = (1.0 - alpha * A) / a0;
    a1 = (-2.0 * cosW0) / a0;
    a2 = (1.0 - alpha / A) / a0;
}

BossGraphicEQ::BossGraphicEQ(std::array<double, kNumBands> bandFreqsHz)
    : freqsHz(bandFreqsHz)
{
}

void BossGraphicEQ::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    for (auto& sm : bandSm)
        sm.reset(currentSampleRate, 0.020);
    levelSm.reset(currentSampleRate, 0.020);
    wetMixSmooth.reset(currentSampleRate, 0.008);

    lastBandDb.fill(-99.0f);
    reset();
}

void BossGraphicEQ::reset()
{
    for (std::size_t ch = 0; ch < 2; ++ch)
        for (std::size_t b = 0; b < static_cast<std::size_t>(kNumBands); ++b)
            filters[ch][b].reset();

    for (std::size_t b = 0; b < static_cast<std::size_t>(kNumBands); ++b)
    {
        bandSm[b].setCurrentAndTargetValue(targetBandNorm[b]);
        updateBandFilter(static_cast<int>(b), (targetBandNorm[b] - 0.5f) * 2.0f * kMaxBoostCutDb);
    }

    levelSm.setCurrentAndTargetValue(targetLevelNorm);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    wasBypassed = bypassed;
}

void BossGraphicEQ::setBandNormalized(int bandIndex, float normalized) noexcept
{
    if (bandIndex < 0 || bandIndex >= kNumBands)
        return;

    const auto idx      = static_cast<std::size_t>(bandIndex);
    targetBandNorm[idx] = juce::jlimit(0.0f, 1.0f, normalized);
    bandSm[idx].setTargetValue(targetBandNorm[idx]);
}

void BossGraphicEQ::setLevelNormalized(float normalized) noexcept
{
    targetLevelNorm = juce::jlimit(0.0f, 1.0f, normalized);
    levelSm.setTargetValue(targetLevelNorm);
}

void BossGraphicEQ::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossGraphicEQ::updateBandFilter(int bandIndex, float gainDb) noexcept
{
    const auto idx = static_cast<std::size_t>(bandIndex);
    if (std::abs(gainDb - lastBandDb[idx]) <= 0.01f)
        return;

    lastBandDb[idx] = gainDb;
    const double f  = freqsHz[idx];
    const double db = static_cast<double>(gainDb);

    if (bandIndex == 0)
        filters[0][idx].setLowShelf(currentSampleRate, f, 0.707, db);
    else if (bandIndex == kNumBands - 1)
        filters[0][idx].setHighShelf(currentSampleRate, f, 0.707, db);
    else
        filters[0][idx].setPeaking(currentSampleRate, f, 1.40, db);

    filters[1][idx].b0 = filters[0][idx].b0;
    filters[1][idx].b1 = filters[0][idx].b1;
    filters[1][idx].b2 = filters[0][idx].b2;
    filters[1][idx].a1 = filters[0][idx].a1;
    filters[1][idx].a2 = filters[0][idx].a2;
}

void BossGraphicEQ::process(juce::AudioBuffer<float>& buffer)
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
            for (std::size_t b = 0; b < static_cast<std::size_t>(kNumBands); ++b)
                filters[ch][b].reset();
        wasBypassed = false;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const bool updateCoeffs = ((i & 15) == 0);
        for (int b = 0; b < kNumBands; ++b)
        {
            const float normVal = bandSm[static_cast<std::size_t>(b)].getNextValue();
            if (updateCoeffs)
                updateBandFilter(b, (normVal - 0.5f) * 2.0f * kMaxBoostCutDb);
        }

        const float lvlNorm = levelSm.getNextValue();
        const float lvlGain = juce::Decibels::decibelsToGain((lvlNorm - 0.5f) * 2.0f * kMaxBoostCutDb);
        const float wetMix  = wetMixSmooth.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const auto c    = static_cast<std::size_t>(ch);
            const float dry = buffer.getSample(ch, i);
            double y        = static_cast<double>(dry);

            for (std::size_t b = 0; b < static_cast<std::size_t>(kNumBands); ++b)
                y = filters[c][b].process(y);

            float wet = static_cast<float>(y) * lvlGain;
            if (std::abs(wet) > kSafetyKnee)
                wet = kSafetyKnee * std::tanh(wet / kSafetyKnee);

            buffer.setSample(ch, i, dry + wetMix * (wet - dry));
        }
    }
}

} // namespace BossBD2Sim::DSP
