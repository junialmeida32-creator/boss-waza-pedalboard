#include "BossKatanaBassAmp.h"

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

inline float shapePreampVoice(float x, float driveGain, int bassType) noexcept
{
    const float u = x * driveGain;
    if (bassType == 0) // Vintage: warm tube-like asymmetric saturation
    {
        const float asym = u + 0.16f * u * u / (1.0f + std::abs(u));
        const float sat  = 1.25f * std::tanh(asym / 1.25f);
        return sat / std::sqrt(1.0f + 0.20f * driveGain);
    }
    if (bassType == 2) // Modern: punchy bi-amp grit with fast transient edge
    {
        const float asym = u + 0.10f * u * u / (1.0f + std::abs(u));
        const float sat  = 1.35f * std::tanh(asym / 1.15f);
        return sat / std::sqrt(1.0f + 0.18f * driveGain);
    }
    // Flat: high-headroom clean Class-AB preamp
    const float sat = 1.55f * std::tanh(u / 1.55f);
    return sat / std::sqrt(1.0f + 0.10f * driveGain);
}
} // namespace

void BossKatanaBassAmp::prepare(double newSampleRate, int /*maxBlockSize*/, int numChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    numCh      = std::clamp(numChannels, 1, 2);

    for (std::size_t c = 0; c < 2; ++c)
    {
        dcBlock[c].setHighPass(sampleRate, 20.0, 0.707);
        subHp[c].setHighPass(sampleRate, 28.0, 0.707);
        directLowWarmth[c].setLowShelf(sampleRate, 95.0, 0.707, 1.5);
        powerSubBump[c].setPeaking(sampleRate, 62.0, 0.90, 1.8);
        powerPresence[c].setHighShelf(sampleRate, 3800.0, 0.707, 0.8);
    }

    for (auto* sm : { &gainSm, &volumeSm, &masterSm, &bassSm, &lowMidSm, &hiMidSm, &trebleSm, &blendSm })
        sm->reset(sampleRate, static_cast<double>(kSmoothSec));

    activeType  = -1;
    activeShape = -1;
    setParams(params);
    reset();
}

void BossKatanaBassAmp::reset()
{
    for (std::size_t c = 0; c < 2; ++c)
    {
        dcBlock[c].reset();
        subHp[c].reset();
        typePreFilter[c].reset();
        typePostFilter[c].reset();
        shapeFilter1[c].reset();
        shapeFilter2[c].reset();
        eq60Hz[c].reset();
        eq250Hz[c].reset();
        eq1200Hz[c].reset();
        eq4500Hz[c].reset();
        directLowWarmth[c].reset();
        powerSubBump[c].reset();
        powerPresence[c].reset();
    }

    gainSm.setCurrentAndTargetValue(params.gain);
    volumeSm.setCurrentAndTargetValue(params.volume);
    masterSm.setCurrentAndTargetValue(params.master);
    bassSm.setCurrentAndTargetValue(params.bass);
    lowMidSm.setCurrentAndTargetValue(params.mid);
    hiMidSm.setCurrentAndTargetValue(params.bassHiMid);
    trebleSm.setCurrentAndTargetValue(params.treble);
    blendSm.setCurrentAndTargetValue(params.bassBlend);
}

void BossKatanaBassAmp::setParams(const AmpParams& newParams) noexcept
{
    params           = newParams;
    params.bassType  = std::clamp(newParams.bassType, 0, kNumBassTypes - 1);
    params.bassShape = std::clamp(newParams.bassShape, 0, kNumBassShapes - 1);
    params.gain      = std::clamp(newParams.gain, 0.0f, 1.0f);
    params.volume    = std::clamp(newParams.volume, 0.0f, 1.0f);
    params.master    = std::clamp(newParams.master, 0.0f, 1.0f);
    params.bass      = std::clamp(newParams.bass, 0.0f, 1.0f);
    params.mid       = std::clamp(newParams.mid, 0.0f, 1.0f);
    params.bassHiMid = std::clamp(newParams.bassHiMid, 0.0f, 1.0f);
    params.treble    = std::clamp(newParams.treble, 0.0f, 1.0f);
    params.bassBlend = std::clamp(newParams.bassBlend, 0.0f, 1.0f);

    gainSm.setTargetValue(params.gain);
    volumeSm.setTargetValue(params.volume);
    masterSm.setTargetValue(params.master);
    bassSm.setTargetValue(params.bass);
    lowMidSm.setTargetValue(params.mid);
    hiMidSm.setTargetValue(params.bassHiMid);
    trebleSm.setTargetValue(params.treble);
    blendSm.setTargetValue(params.bassBlend);

    if (params.bassType != activeType || params.bassShape != activeShape)
    {
        activeType  = params.bassType;
        activeShape = params.bassShape;
        updateTypeAndShapeFilters();
    }
}

void BossKatanaBassAmp::updateTypeAndShapeFilters() noexcept
{
    const double sr = sampleRate;

    typePreFilter[0].setIdentity();
    typePostFilter[0].setIdentity();

    switch (activeType)
    {
        case 0: // Vintage: warm 180 Hz low-mid push + smooth 4.2 kHz roll-off
            typePreFilter[0].setPeaking(sr, 180.0, 0.85, 2.8);
            typePostFilter[0].setHighShelf(sr, 3600.0, 0.707, -2.5);
            break;

        case 2: // Modern: tight low-mid clarity + extended 2.4 kHz attack & sub weight
            typePreFilter[0].setPeaking(sr, 1800.0, 0.95, 3.2);
            typePostFilter[0].setLowShelf(sr, 75.0, 0.72, 2.2);
            break;

        case 1: // Flat: neutral linear response
        default:
            break;
    }

    shapeFilter1[0].setIdentity();
    shapeFilter2[0].setIdentity();

    switch (activeShape)
    {
        case 1: // Mid Scoop
            shapeFilter1[0].setPeaking(sr, 420.0, 0.90, -5.5);
            shapeFilter2[0].setHighShelf(sr, 3200.0, 0.707, 2.4);
            break;

        case 2: // Bright
            shapeFilter1[0].setHighShelf(sr, 2200.0, 0.707, 4.2);
            shapeFilter2[0].setPeaking(sr, 1400.0, 1.0, 1.8);
            break;

        case 3: // Wide
            shapeFilter1[0].setLowShelf(sr, 68.0, 0.72, 3.2);
            shapeFilter2[0].setHighShelf(sr, 3800.0, 0.72, 3.2);
            break;

        case 0: // Off
        default:
            break;
    }

    copyCoeffs(typePreFilter[1], typePreFilter[0]);
    copyCoeffs(typePostFilter[1], typePostFilter[0]);
    copyCoeffs(shapeFilter1[1], shapeFilter1[0]);
    copyCoeffs(shapeFilter2[1], shapeFilter2[0]);
}

void BossKatanaBassAmp::preChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    const float bass   = bassSm.skip(n);
    const float lowMid = lowMidSm.skip(n);
    const float hiMid  = hiMidSm.skip(n);
    const float treble = trebleSm.skip(n);

    // 4-Band Active Bass EQ: 60 Hz, 250 Hz, 1.2 kHz, 4.5 kHz (+/- 12 dB)
    eq60Hz[0].setLowShelf(sampleRate, 60.0, 0.707, static_cast<double>((bass - 0.5f) * 24.0f));
    eq250Hz[0].setPeaking(sampleRate, 250.0, 0.95, static_cast<double>((lowMid - 0.5f) * 24.0f));
    eq1200Hz[0].setPeaking(sampleRate, 1200.0, 0.95, static_cast<double>((hiMid - 0.5f) * 24.0f));
    eq4500Hz[0].setHighShelf(sampleRate, 4500.0, 0.707, static_cast<double>((treble - 0.5f) * 24.0f));

    copyCoeffs(eq60Hz[1], eq60Hz[0]);
    copyCoeffs(eq250Hz[1], eq250Hz[0]);
    copyCoeffs(eq1200Hz[1], eq1200Hz[0]);
    copyCoeffs(eq4500Hz[1], eq4500Hz[0]);

    const float typeDriveScale = (activeType == 0) ? 4.2f : ((activeType == 2) ? 5.2f : 2.2f);

    for (int i = 0; i < n; ++i)
    {
        const float g     = gainSm.getNextValue();
        const float vol   = 0.30f + 1.15f * volumeSm.getNextValue();
        const float blend = blendSm.getNextValue();
        const float drive = 0.75f + std::pow(g, 1.35f) * typeDriveScale;

        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c       = static_cast<std::size_t>(ch);
            const float cleanIn = subHp[c].process(sub.getSample(ch, i));

            // Amp preamp path: Voicing pre-emphasis -> non-linear stage -> Voicing post -> Shape -> 4-band EQ
            float ampPath = typePreFilter[c].process(cleanIn);
            ampPath       = shapePreampVoice(ampPath, drive, activeType);
            ampPath       = dcBlock[c].process(ampPath);
            ampPath       = typePostFilter[c].process(ampPath);
            ampPath       = shapeFilter2[c].process(shapeFilter1[c].process(ampPath));
            ampPath       = eq60Hz[c].process(ampPath);
            ampPath       = eq250Hz[c].process(ampPath);
            ampPath       = eq1200Hz[c].process(ampPath);
            ampPath       = eq4500Hz[c].process(ampPath);

            // Phase-coherent direct parallel BLEND
            const float directPath = directLowWarmth[c].process(cleanIn);
            const float mixed      = ((1.0f - blend) * ampPath + blend * directPath) * vol;

            sub.setSample(ch, i, mixed);
        }
    }
}

void BossKatanaBassAmp::powerChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    if (params.powerControl == 0) // Standby
    {
        sub.clear();
        return;
    }

    const float pwrScale = (params.powerControl == 1) ? 0.55f : ((params.powerControl == 2) ? 0.80f : 1.0f);

    for (int i = 0; i < n; ++i)
    {
        const float mst = (0.15f + 1.30f * masterSm.getNextValue()) * pwrScale;
        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c = static_cast<std::size_t>(ch);
            float y      = sub.getSample(ch, i);
            y            = powerPresence[c].process(powerSubBump[c].process(y));
            y            = 1.65f * std::tanh((y * mst) / 1.65f);
            sub.setSample(ch, i, y);
        }
    }
}

void BossKatanaBassAmp::processPreamp(juce::AudioBuffer<float>& buffer)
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

void BossKatanaBassAmp::processPowerAmp(juce::AudioBuffer<float>& buffer)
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
