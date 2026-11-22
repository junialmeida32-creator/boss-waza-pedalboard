#include "RolandJC120Amp.h"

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

inline float softClip(float v, float ceiling) noexcept
{
    return ceiling * std::tanh(v / ceiling);
}
} // namespace

void RolandJC120Amp::prepare(double newSampleRate, int /*maxBlockSize*/, int numChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    numCh      = std::clamp(numChannels, 1, 2);

    for (auto* sm : { &gainSm, &bassSm, &midSm, &trebleSm, &masterSm, &brightSm })
        sm->reset(sampleRate, static_cast<double>(kSmoothSec));

    for (std::size_t c = 0; c < 2; ++c)
        dcBlock[c].setHighPass(sampleRate, 20.0, 0.707);

    reset();
}

void RolandJC120Amp::reset()
{
    for (std::size_t c = 0; c < 2; ++c)
    {
        brightEq[c].reset();
        dcBlock[c].reset();
        bassEq[c].reset();
        midEq[c].reset();
        trebleEq[c].reset();
    }

    gainSm.setCurrentAndTargetValue(params.gain);
    bassSm.setCurrentAndTargetValue(params.bass);
    midSm.setCurrentAndTargetValue(params.mid);
    trebleSm.setCurrentAndTargetValue(params.treble);
    masterSm.setCurrentAndTargetValue(params.master);
    brightSm.setCurrentAndTargetValue(params.bright ? 1.0f : 0.0f);
}

void RolandJC120Amp::setParams(const AmpParams& newParams) noexcept
{
    params          = newParams;
    params.gain     = std::clamp(newParams.gain, 0.0f, 1.0f);
    params.bass     = std::clamp(newParams.bass, 0.0f, 1.0f);
    params.mid      = std::clamp(newParams.mid, 0.0f, 1.0f);
    params.treble   = std::clamp(newParams.treble, 0.0f, 1.0f);
    params.master   = std::clamp(newParams.master, 0.0f, 1.0f);

    gainSm.setTargetValue(params.gain);
    bassSm.setTargetValue(params.bass);
    midSm.setTargetValue(params.mid);
    trebleSm.setTargetValue(params.treble);
    masterSm.setTargetValue(params.master);
    brightSm.setTargetValue(params.bright ? 1.0f : 0.0f);
}

void RolandJC120Amp::preChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    const float bass   = bassSm.skip(n);
    const float mid    = midSm.skip(n);
    const float treble = trebleSm.skip(n);
    const float bright = brightSm.skip(n);

    brightEq[0].setHighShelf(sampleRate, 3200.0, 0.7, static_cast<double>(bright * 6.0f));
    bassEq[0].setLowShelf(sampleRate, 110.0, 0.7, static_cast<double>((bass - 0.5f) * 20.0f));
    midEq[0].setPeaking(sampleRate, 600.0, 0.7, static_cast<double>((mid - 0.5f) * 16.0f));
    trebleEq[0].setHighShelf(sampleRate, 3500.0, 0.7, static_cast<double>((treble - 0.5f) * 20.0f));
    copyCoeffs(brightEq[1], brightEq[0]);
    copyCoeffs(bassEq[1], bassEq[0]);
    copyCoeffs(midEq[1], midEq[0]);
    copyCoeffs(trebleEq[1], trebleEq[0]);

    for (int i = 0; i < n; ++i)
    {
        const float g      = gainSm.getNextValue();
        const float preAmp = 0.6f + 4.4f * g;

        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float y      = brightEq[c].process(sub.getSample(ch, i));
            y            = softClip(y * preAmp, 1.5f); // solid-state: huge headroom
            y            = dcBlock[c].process(y);
            y            = bassEq[c].process(y);
            y            = midEq[c].process(y);
            y            = trebleEq[c].process(y);
            sub.setSample(ch, i, y);
        }
    }
}

void RolandJC120Amp::powerChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    for (int i = 0; i < n; ++i)
    {
        const float m         = masterSm.getNextValue();
        const float powerGain = 0.30f + 1.40f * m;
        for (int ch = 0; ch < nch; ++ch)
            sub.setSample(ch, i, softClip(sub.getSample(ch, i) * powerGain, 1.3f));
    }
}

void RolandJC120Amp::processPreamp(juce::AudioBuffer<float>& buffer)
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

void RolandJC120Amp::processPowerAmp(juce::AudioBuffer<float>& buffer)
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
