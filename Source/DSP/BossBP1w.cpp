#include "BossBP1w.h"
#include "LoudnessTables.h"
#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossBP1w::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(std::max(1, maxBlockSize));
    spec.numChannels      = 1;

    for (int ch = 0; ch < 2; ++ch)
    {
        inputShapeFilter[static_cast<size_t>(ch)].prepare(spec);
        highShapeFilter[static_cast<size_t>(ch)].prepare(spec);
    }

    dryBuffer.setSize(2, std::max(1, maxBlockSize), false, true, true);

    driveGainSmooth.reset(currentSampleRate, 0.015);
    levelGainSmooth.reset(currentSampleRate, 0.015);
    wetMixSmooth.reset(currentSampleRate, 0.008);

    updateFilters();
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    reset();
}

void BossBP1w::reset()
{
    loudnessTrim.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        inputShapeFilter[static_cast<size_t>(ch)].reset();
        highShapeFilter[static_cast<size_t>(ch)].reset();
    }
    dryBuffer.clear();
}

void BossBP1w::setLevel(float normalizedLevel) noexcept
{
    levelNorm = juce::jlimit(0.0f, 1.0f, normalizedLevel);
    // Unity around 0.50, up to +18 dB clean/preamp boost at 1.0
    const float db = (levelNorm - 0.35f) * 24.0f;
    levelGainSmooth.setTargetValue(juce::Decibels::decibelsToGain(db));
}

void BossBP1w::setGain(float normalizedGain) noexcept
{
    gainNorm = juce::jlimit(0.0f, 1.0f, normalizedGain);
    const float driveDb = (mode == Mode::NAT)
                            ? (gainNorm * 10.0f)
                            : (2.0f + gainNorm * 18.0f);
    driveGainSmooth.setTargetValue(juce::Decibels::decibelsToGain(driveDb));
}

void BossBP1w::setMode(Mode newMode) noexcept
{
    if (mode != newMode)
    {
        mode = newMode;
        updateFilters();
        setGain(gainNorm);
    }
}

void BossBP1w::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossBP1w::updateFilters()
{
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    juce::dsp::IIR::Coefficients<float>::Ptr lowCoeffs;
    juce::dsp::IIR::Coefficients<float>::Ptr highCoeffs;

    if (mode == Mode::RE)
    {
        // RE-201 Space Echo preamp: warm low-mid body + gentle vintage top rolloff
        lowCoeffs  = Coeffs::makePeakFilter(currentSampleRate, 240.0f, 0.75f, juce::Decibels::decibelsToGain(2.2f));
        highCoeffs = Coeffs::makeHighShelf(currentSampleRate, 4200.0f, 0.707f, juce::Decibels::decibelsToGain(-1.6f));
    }
    else if (mode == Mode::CE)
    {
        // CE-1 Chorus Ensemble preamp: tight bass + crisp mid-presence bite
        lowCoeffs  = Coeffs::makeHighPass(currentSampleRate, 75.0f, 0.707f);
        highCoeffs = Coeffs::makePeakFilter(currentSampleRate, 1450.0f, 0.8f, juce::Decibels::decibelsToGain(2.6f));
    }
    else
    {
        // NAT: flat transparent clean boost
        lowCoeffs  = Coeffs::makePeakFilter(currentSampleRate, 240.0f, 0.707f, 1.0f);
        highCoeffs = Coeffs::makeHighShelf(currentSampleRate, 4200.0f, 0.707f, 1.0f);
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        *inputShapeFilter[static_cast<size_t>(ch)].coefficients = *lowCoeffs;
        *highShapeFilter[static_cast<size_t>(ch)].coefficients  = *highCoeffs;
    }
}

void BossBP1w::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (bypassed && ! wetMixSmooth.isSmoothing())
        return;

    if (dryBuffer.getNumSamples() < numSamples)
        dryBuffer.setSize(2, numSamples, false, false, true);

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

    const bool isNat = (mode == Mode::NAT);
    const bool isCe  = (mode == Mode::CE);
    loudnessTrim.beginBlock(LoudnessTables::kBp1w[static_cast<std::size_t>(mode)], gainNorm, numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const float drive  = driveGainSmooth.getNextValue();
        const float outG   = levelGainSmooth.getNextValue() * loudnessTrim.next();
        const float wetMix = wetMixSmooth.getNextValue();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = dryBuffer.getSample(ch, i);
            float x = inputShapeFilter[static_cast<size_t>(ch)].processSample(dry);
            x = highShapeFilter[static_cast<size_t>(ch)].processSample(x);

            x *= drive;

            // Asymmetric JFET/analog preamp saturation (NAT stays ultra-clean)
            if (isNat)
            {
                x = std::tanh(x * 0.45f) / 0.45f;
            }
            else if (isCe)
            {
                // CE-1 asymmetric bite
                const float pos = std::tanh(x * 0.85f);
                const float neg = std::tanh(x * 0.65f);
                x = (x >= 0.0f ? pos : neg) * 1.15f;
            }
            else
            {
                // RE-201 warm tape-preamp saturation
                x = std::tanh(x * 0.72f) * 1.18f;
            }

            const float wet = x * outG;
            buffer.setSample(ch, i, dry + wetMix * (wet - dry));
        }
    }
}

} // namespace BossBD2Sim::DSP
