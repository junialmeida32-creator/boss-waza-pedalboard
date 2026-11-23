#include "CabProcessor.h"

#include <cmath>

namespace BossBD2Sim::DSP
{

namespace
{
inline void copyCoeffs(Biquad& dst, const Biquad& src) noexcept
{
    dst.b0 = src.b0;
    dst.b1 = src.b1;
    dst.b2 = src.b2;
    dst.a1 = src.a1;
    dst.a2 = src.a2;
}
} // namespace

CabProcessor::CabProcessor() = default;

void CabProcessor::designModel(int builtInModel, double sr, Cascade& out, int& count) noexcept
{
    for (auto& b : out)
        b.setIdentity();

    int n = 0;
    switch (builtInModel)
    {
        case 1: // 2x12 JC-120 Bright: wide response, firm lows, clean sparkle
            out[static_cast<std::size_t>(n++)].setHighPass(sr, 70.0, 0.707);
            out[static_cast<std::size_t>(n++)].setLowShelf(sr, 110.0, 0.7, 1.5);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 3500.0, 1.0, 2.5);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 7000.0, 0.707);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 7000.0, 0.707);
            break;

        case 2: // 4x12 Vintage V30: tight lows, 2-3 kHz focus, steep top end
            out[static_cast<std::size_t>(n++)].setHighPass(sr, 85.0, 0.9);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 110.0, 1.6, 3.0);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 350.0, 1.0, -2.5);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 2500.0, 1.1, 4.5);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 4200.0, 2.0, -2.0);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 5000.0, 0.75);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 5000.0, 0.75);
            break;

        case 3: // Acoustic Full-Range (FRFR): extended flat response + coaxial dome tweeter up to ~16 kHz
            out[static_cast<std::size_t>(n++)].setHighPass(sr, 42.0, 0.707);
            out[static_cast<std::size_t>(n++)].setLowShelf(sr, 105.0, 0.72, 1.2);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 380.0, 1.10, -0.8);
            out[static_cast<std::size_t>(n++)].setHighShelf(sr, 8500.0, 0.72, 1.4);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, std::min(16000.0, sr * 0.44), 0.707);
            break;

        case 4: // 1x15 Vintage Bass: deep 40-75 Hz fundamental weight, warm low-mids, smooth 3.8 kHz roll-off
            out[static_cast<std::size_t>(n++)].setHighPass(sr, 32.0, 0.707);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 62.0, 1.05, 3.2);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 280.0, 1.10, -1.5);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 1150.0, 1.20, 2.0);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 4200.0, 0.72);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 4800.0, 0.707);
            break;

        case 5: // 4x10 Modern Bass: fast punchy lows (50-90 Hz), articulate 1.6-2.8 kHz attack, tweeter top to ~9 kHz
            out[static_cast<std::size_t>(n++)].setHighPass(sr, 35.0, 0.707);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 72.0, 1.15, 2.8);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 360.0, 1.10, -2.0);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 1850.0, 1.15, 3.0);
            out[static_cast<std::size_t>(n++)].setHighShelf(sr, 4800.0, 0.72, 1.6);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 9500.0, 0.707);
            break;

        case 0:
        default: // 1x12 Waza Open-Back: open mids, soft highs
            out[static_cast<std::size_t>(n++)].setHighPass(sr, 90.0, 0.707);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 130.0, 1.0, 2.5);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 480.0, 1.2, -2.0);
            out[static_cast<std::size_t>(n++)].setPeaking(sr, 2200.0, 1.2, 3.0);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 5500.0, 0.707);
            out[static_cast<std::size_t>(n++)].setLowPass(sr, 5500.0, 0.707);
            break;
    }
    count = n;
}

float CabProcessor::measureNormalisation(int builtInModel, double sr) noexcept
{
    Cascade casc;
    int count = 0;
    designModel(builtInModel, sr, casc, count);

    // Guitar-band probe: deterministic noise through 150 Hz HP + 3 kHz LP
    Biquad probeHp, probeLp;
    probeHp.setHighPass(sr, 150.0, 0.707);
    probeLp.setLowPass(sr, 3000.0, 0.707);

    std::uint32_t rng = 0x2468ace1u;
    double inEnergy   = 0.0;
    double outEnergy  = 0.0;
    constexpr int kN  = 16384;
    for (int i = 0; i < kN; ++i)
    {
        rng            = rng * 1664525u + 1013904223u;
        const float w  = (static_cast<float>(rng >> 8) / 8388608.0f) - 1.0f;
        const float x  = probeLp.process(probeHp.process(w));
        float y        = x;
        for (int s = 0; s < count; ++s)
            y = casc[static_cast<std::size_t>(s)].process(y);

        if (i > 2048)
        {
            inEnergy += static_cast<double>(x) * x;
            outEnergy += static_cast<double>(y) * y;
        }
    }

    if (outEnergy <= 1e-12)
        return 1.0f;
    return std::clamp(static_cast<float>(std::sqrt(inEnergy / outEnergy)), 0.25f, 4.0f);
}

std::vector<float> CabProcessor::renderBuiltInIR(int builtInModel, double sr, int length)
{
    const int m = std::clamp(builtInModel, 0, kNumBuiltIn - 1);
    Cascade casc;
    int count = 0;
    designModel(m, sr, casc, count);
    const float g = measureNormalisation(m, sr);

    std::vector<float> ir(static_cast<std::size_t>(std::max(1, length)), 0.0f);
    for (std::size_t i = 0; i < ir.size(); ++i)
    {
        float y = (i == 0) ? 1.0f : 0.0f;
        for (int s = 0; s < count; ++s)
            y = casc[static_cast<std::size_t>(s)].process(y);
        ir[i] = y * g;
    }
    return ir;
}

void CabProcessor::prepare(double newSampleRate, int maxBlockSize, int numChannels)
{
    sampleRate = std::max(8000.0, newSampleRate);
    maxBlock   = std::max(16, maxBlockSize);
    numCh      = std::clamp(numChannels, 1, 2);

    for (int m = 0; m < kNumBuiltIn; ++m)
    {
        Cascade proto;
        int count = 0;
        designModel(m, sampleRate, proto, count);
        counts[static_cast<std::size_t>(m)] = count;
        norm[static_cast<std::size_t>(m)]   = measureNormalisation(m, sampleRate);
        for (std::size_t c = 0; c < 2; ++c)
            chan[c][static_cast<std::size_t>(m)] = proto;
    }

    lowSm.reset(sampleRate, 0.020);
    highSm.reset(sampleRate, 0.020);
    mixSm.reset(sampleRate, 0.008);
    lowSm.setCurrentAndTargetValue(80.0f);
    highSm.setCurrentAndTargetValue(11000.0f);
    mixSm.setCurrentAndTargetValue(1.0f);

    wetScratch.setSize(2, maxBlock, false, true, false);
    userConv.prepare({ sampleRate, static_cast<juce::uint32>(maxBlock), 2 });

    reset();
}

void CabProcessor::reset()
{
    for (auto& perChan : chan)
        for (auto& casc : perChan)
            for (auto& b : casc)
                b.reset();

    lowSm.setCurrentAndTargetValue(targetLowCutHz);
    highSm.setCurrentAndTargetValue(targetHighCutHz);
    mixSm.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);

    for (std::size_t c = 0; c < 2; ++c)
    {
        lowCutF[c].setHighPass(sampleRate, static_cast<double>(targetLowCutHz), 0.7071);
        highCutF[c].setLowPass(sampleRate, static_cast<double>(targetHighCutHz), 0.7071);
        lowCutF[c].reset();
        highCutF[c].reset();
    }

    userConv.reset();
    wasIdle = true;
}

void CabProcessor::setLowCut(float hz) noexcept
{
    targetLowCutHz = std::clamp(hz, 20.0f, 200.0f);
    lowSm.setTargetValue(targetLowCutHz);
}

void CabProcessor::setHighCut(float hz) noexcept
{
    targetHighCutHz = std::clamp(hz, 4000.0f, 16000.0f);
    highSm.setTargetValue(targetHighCutHz);
}

void CabProcessor::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    mixSm.setTargetValue(shouldBypass ? 0.0f : 1.0f);
}

bool CabProcessor::loadUserIR(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    userConv.loadImpulseResponse(file,
                                 juce::dsp::Convolution::Stereo::yes,
                                 juce::dsp::Convolution::Trim::yes,
                                 0,
                                 juce::dsp::Convolution::Normalise::yes);
    userIrName = file.getFileName();
    userIrLoaded.store(true, std::memory_order_release);
    return true;
}

void CabProcessor::clearUserIR()
{
    userIrLoaded.store(false, std::memory_order_release);
    userIrName = {};
}

void CabProcessor::processChunk(juce::AudioBuffer<float>& sub) noexcept
{
    const int n   = sub.getNumSamples();
    const int nch = std::min(sub.getNumChannels(), numCh);
    if (n <= 0 || nch <= 0)
        return;

    if (!mixSm.isSmoothing() && mixSm.getTargetValue() <= 0.0f)
    {
        wasIdle = true;
        return;
    }

    if (wasIdle)
    {
        for (auto& perChan : chan)
            for (auto& casc : perChan)
                for (auto& b : casc)
                    b.reset();
        wasIdle = false;
    }

    const bool useUser = (model == kUserIrModel) && userIrLoaded.load(std::memory_order_acquire);
    int builtIn = 0;
    if (model == kFrfrModel)
        builtIn = 3;
    else if (model == kBass1x15Model)
        builtIn = 4;
    else if (model == kBass4x10Model)
        builtIn = 5;
    else if (model >= 0 && model < 3)
        builtIn = model;
    const auto mIdx    = static_cast<std::size_t>(builtIn);
    const int stageCnt = counts[mIdx];
    const float gain   = norm[mIdx];

    const float lc = lowSm.skip(n);
    const float hc = highSm.skip(n);
    lowCutF[0].setHighPass(sampleRate, static_cast<double>(lc), 0.7071);
    highCutF[0].setLowPass(sampleRate, static_cast<double>(hc), 0.7071);
    copyCoeffs(lowCutF[1], lowCutF[0]);
    copyCoeffs(highCutF[1], highCutF[0]);

    if (useUser)
    {
        wetScratch.copyFrom(0, 0, sub, 0, 0, n);
        wetScratch.copyFrom(1, 0, sub, nch > 1 ? 1 : 0, 0, n);
        juce::dsp::AudioBlock<float> block(wetScratch);
        auto sb = block.getSubBlock(0, static_cast<size_t>(n));
        userConv.process(juce::dsp::ProcessContextReplacing<float>(sb));
    }

    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSm.getNextValue();
        for (int ch = 0; ch < nch; ++ch)
        {
            const auto c  = static_cast<std::size_t>(ch);
            const float dry = sub.getSample(ch, i);
            float wet;
            if (useUser)
            {
                wet = wetScratch.getSample(ch, i);
            }
            else
            {
                wet = dry;
                auto& casc = chan[c][mIdx];
                for (int s = 0; s < stageCnt; ++s)
                    wet = casc[static_cast<std::size_t>(s)].process(wet);
                wet *= gain;
            }

            wet = highCutF[c].process(lowCutF[c].process(wet));
            sub.setSample(ch, i, dry + mix * (wet - dry));
        }
    }
}

void CabProcessor::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    for (int off = 0; off < total; off += maxBlock)
    {
        const int n = std::min(maxBlock, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);
        processChunk(sub);
    }
}

} // namespace BossBD2Sim::DSP
