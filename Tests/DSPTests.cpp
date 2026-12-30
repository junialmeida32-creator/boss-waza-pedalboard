#include "DSP/BossAC2.h"
#include "DSP/BossBassDynamics.h"
#include "DSP/BossCEB3.h"
#include "DSP/BossGraphicEQ.h"
#include "DSP/BossIR2.h"
#include "DSP/BossIR200.h"
#include "DSP/BossNS1X.h"
#include "DSP/BossOC2.h"
#include "DSP/BossTU3w.h"
#include "DSP/BossXS1.h"
#include "DSP/BossCP1X.h"
#include "DSP/BossBP1w.h"
#include "DSP/BossPX1.h"
#include "DSP/BossBD2.h"
#include "DSP/BossCE2w.h"
#include "DSP/BossDC2w.h"
#include "DSP/BossRT2.h"
#include "DSP/BossRV6.h"
#include "DSP/BossMO2.h"
#include "DSP/BossDM2w.h"
#include "DSP/BossOverdrive.h"
#include "DSP/Amp/NamProcessor.h"
#include "DSP/ModularPedalboard.h"
#include "DSP/OutputLimiter.h"
#include "DSP/PedalID.h"
#include "DSP/PedalboardChain.h"
#include "Presets/PresetManager.h"
#include "UI/LevelMeter.h"
#include "Presets/LoopMemories.h"
#include "Presets/Ex4Memories.h"
#include "Presets/Ex4Pedals.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <numbers>
#include <numeric>
#include <memory>
#include <vector>

namespace
{

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSize     = 512;

struct SineMetrics
{
    double fundamentalPower = 0.0;
    double harmonicPower    = 0.0;
    double thdRatio         = 0.0;
};

double measureGoertzelPower(const std::vector<float>& samples,
                            int startIdx,
                            int length,
                            double freqHz,
                            double sampleRate)
{
    const double omega  = 2.0 * std::numbers::pi_v<double> * freqHz / sampleRate;
    const double coeff  = 2.0 * std::cos(omega);
    double q0 = 0.0, q1 = 0.0, q2 = 0.0;

    for (int n = 0; n < length; ++n)
    {
        // Hann window to minimize spectral leakage
        const double w = 0.5 * (1.0 - std::cos(2.0 * std::numbers::pi_v<double> * n / (length - 1)));
        const double x = static_cast<double>(samples[static_cast<std::size_t>(startIdx + n)]) * w;
        q0 = coeff * q1 - q2 + x;
        q2 = q1;
        q1 = q0;
    }

    const double real = q1 - q2 * std::cos(omega);
    const double imag = q2 * std::sin(omega);
    return real * real + imag * imag;
}

std::vector<float> runMonoSignal(BossBD2Sim::DSP::IPedalEffect& effect,
                                 const std::vector<float>& input)
{
    std::vector<float> output(input.size(), 0.0f);
    juce::AudioBuffer<float> buffer(1, kBlockSize);

    for (std::size_t offset = 0; offset < input.size(); offset += static_cast<std::size_t>(kBlockSize))
    {
        const int n = static_cast<int>(std::min<std::size_t>(kBlockSize, input.size() - offset));
        buffer.setSize(1, n, false, false, true);
        for (int i = 0; i < n; ++i)
            buffer.setSample(0, i, input[offset + static_cast<std::size_t>(i)]);

        effect.process(buffer);

        for (int i = 0; i < n; ++i)
            output[offset + static_cast<std::size_t>(i)] = buffer.getSample(0, i);
    }

    return output;
}

bool testNumericalStability()
{
    BossBD2Sim::DSP::BossBD2 pedal;
    pedal.prepare(kSampleRate, kBlockSize, 1);
    pedal.setGain(1.0f);
    pedal.setTone(0.5f);
    pedal.setLevel(1.0f);
    pedal.setInputTrimDb(12.0f);
    pedal.setBypassed(false);
    pedal.reset();

    // 1. Zero input -> zero output
    const std::vector<float> zeros(1024, 0.0f);
    const auto zeroOut = runMonoSignal(pedal, zeros);
    for (float s : zeroOut)
    {
        if (std::abs(s) > 1e-6f)
        {
            std::cerr << "[FAIL] NumericalStability: non-zero output for silent input: " << s << "\n";
            return false;
        }
    }

    // 2. High impulse + pseudo-random noise -> no NaN/Inf, peak <= 1.05
    std::vector<float> stress(4096, 0.0f);
    stress[0] = 10.0f;
    std::uint32_t rng = 0x12345678u;
    for (std::size_t i = 1; i < stress.size(); ++i)
    {
        rng = rng * 1664525u + 1013904223u;
        const float u = static_cast<float>(rng & 0xFFFFu) / 32768.0f - 1.0f;
        stress[i] = u * 2.0f;
    }

    const auto stressOut = runMonoSignal(pedal, stress);
    float peak = 0.0f;
    for (float s : stressOut)
    {
        if (!std::isfinite(s))
        {
            std::cerr << "[FAIL] NumericalStability: NaN/Inf detected\n";
            return false;
        }
        peak = std::max(peak, std::abs(s));
    }

    if (peak > 1.05f)
    {
        std::cerr << "[FAIL] NumericalStability: peak exceeded 1.05 (" << peak << ")\n";
        return false;
    }

    std::cout << "[PASS] NumericalStability (peak = " << peak << ")\n";
    return true;
}

bool testBypassAndLatencyAlignment()
{
    BossBD2Sim::DSP::BossBD2 pedal;
    pedal.prepare(kSampleRate, kBlockSize, 1);
    pedal.setGain(0.8f);
    pedal.setTone(0.9f);
    pedal.setLevel(0.9f);
    pedal.setBypassed(true);
    pedal.reset();

    const int latency = pedal.getLatencySamples();
    if (latency < 0)
    {
        std::cerr << "[FAIL] BypassLatency: negative latency\n";
        return false;
    }

    std::vector<float> input(2048, 0.0f);
    input[100] = 0.8f;
    for (std::size_t i = 0; i < input.size(); ++i)
        input[i] += 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));

    const auto output = runMonoSignal(pedal, input);
    float maxError = 0.0f;
    for (std::size_t i = static_cast<std::size_t>(latency); i < input.size(); ++i)
    {
        const float err = std::abs(output[i] - input[i - static_cast<std::size_t>(latency)]);
        maxError = std::max(maxError, err);
    }

    if (maxError > 1e-5f)
    {
        std::cerr << "[FAIL] BypassLatency: maxError = " << maxError << " (latency = " << latency << ")\n";
        return false;
    }

    std::cout << "[PASS] BypassLatency (latency = " << latency << " samples, maxError = " << maxError << ")\n";
    return true;
}

bool testDynamicCleanup()
{
    auto measureThd = [](float dbfs) -> double
    {
        BossBD2Sim::DSP::BossBD2 pedal;
        pedal.prepare(kSampleRate, kBlockSize, 1);
        pedal.setGain(0.50f);
        pedal.setTone(0.50f);
        pedal.setLevel(0.50f);
        pedal.setBypassed(false);
        pedal.reset();

        const float amp = std::pow(10.0f, dbfs / 20.0f);
        constexpr int totalSamples = 16384;
        std::vector<float> input(totalSamples);
        for (int i = 0; i < totalSamples; ++i)
            input[static_cast<std::size_t>(i)] = amp * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));

        const auto output = runMonoSignal(pedal, input);
        constexpr int start = 4096;
        constexpr int len   = 8192;

        const double f1 = measureGoertzelPower(output, start, len, 440.0, kSampleRate);
        double harmonics = 0.0;
        for (int h = 2; h <= 5; ++h)
            harmonics += measureGoertzelPower(output, start, len, 440.0 * h, kSampleRate);

        return std::sqrt(harmonics / std::max(1e-18, f1));
    };

    const double thdLow  = measureThd(-30.0f);
    const double thdHigh = measureThd(-6.0f);

    if (!(thdLow < thdHigh * 0.5))
    {
        std::cerr << "[FAIL] DynamicCleanup: thdLow=" << thdLow << " vs thdHigh=" << thdHigh << "\n";
        return false;
    }

    std::cout << "[PASS] DynamicCleanup (THD @ -30 dBFS = " << (thdLow * 100.0)
              << "%, THD @ -6 dBFS = " << (thdHigh * 100.0) << "%)\n";
    return true;
}

bool testToneStackCurve()
{
    auto measureBrightnessRatio = [](float toneValue) -> double
    {
        BossBD2Sim::DSP::BossBD2 pedal;
        pedal.prepare(kSampleRate, kBlockSize, 1);
        pedal.setGain(0.25f);
        pedal.setTone(toneValue);
        pedal.setLevel(0.50f);
        pedal.setBypassed(false);
        pedal.reset();

        constexpr int totalSamples = 16384;
        std::vector<float> input(totalSamples);
        for (int i = 0; i < totalSamples; ++i)
        {
            const double t = static_cast<double>(i) / kSampleRate;
            input[static_cast<std::size_t>(i)] = static_cast<float>(
                0.08 * std::sin(2.0 * std::numbers::pi_v<double> * 200.0 * t)
                + 0.08 * std::sin(2.0 * std::numbers::pi_v<double> * 3500.0 * t));
        }

        const auto output = runMonoSignal(pedal, input);
        constexpr int start = 4096;
        constexpr int len   = 8192;

        const double pLow  = measureGoertzelPower(output, start, len, 200.0, kSampleRate);
        const double pHigh = measureGoertzelPower(output, start, len, 3500.0, kSampleRate);
        return std::sqrt(pHigh / std::max(1e-18, pLow));
    };

    const double ratioDark   = measureBrightnessRatio(0.0f);
    const double ratioBright = measureBrightnessRatio(1.0f);

    if (!(ratioBright > ratioDark * 2.0))
    {
        std::cerr << "[FAIL] ToneStackCurve: ratioDark=" << ratioDark << " vs ratioBright=" << ratioBright << "\n";
        return false;
    }

    std::cout << "[PASS] ToneStackCurve (3.5kHz/200Hz ratio: tone 0.0 = " << ratioDark
              << ", tone 1.0 = " << ratioBright << ")\n";
    return true;
}

bool testOversamplingAliasing()
{
    BossBD2Sim::DSP::BossBD2 pedal;
    pedal.prepare(kSampleRate, kBlockSize, 1);
    pedal.setGain(0.85f);
    pedal.setTone(0.50f);
    pedal.setLevel(0.50f);
    pedal.setBypassed(false);
    pedal.reset();

    constexpr int totalSamples = 16384;
    const float amp = std::pow(10.0f, -12.0f / 20.0f);
    std::vector<float> input(totalSamples);
    for (int i = 0; i < totalSamples; ++i)
    {
        const double t = static_cast<double>(i) / kSampleRate;
        input[static_cast<std::size_t>(i)] = amp * static_cast<float>(std::sin(2.0 * std::numbers::pi_v<double> * 5000.0 * t));
    }

    const auto output = runMonoSignal(pedal, input);
    constexpr int start = 4096;
    constexpr int len   = 8192;

    const double fundPower = measureGoertzelPower(output, start, len, 5000.0, kSampleRate);

    // Check folded alias frequencies below 5 kHz for f0 = 5 kHz @ 48 kHz:
    // 8*5k = 40k -> 8k; 9*5k = 45k -> 3k; 10*5k = 50k -> 2k; 11*5k = 55k -> 7k (alias at 2k, 3k, 4k, 1k)
    double maxAliasPower = 0.0;
    for (double aliasFreq : { 1000.0, 2000.0, 3000.0, 4000.0 })
        maxAliasPower = std::max(maxAliasPower, measureGoertzelPower(output, start, len, aliasFreq, kSampleRate));

    const double aliasDb = 10.0 * std::log10(std::max(1e-18, maxAliasPower) / std::max(1e-18, fundPower));
    if (aliasDb > -40.0)
    {
        std::cerr << "[FAIL] OversamplingAliasing: max alias below 5kHz = " << aliasDb << " dBc\n";
        return false;
    }

    std::cout << "[PASS] OversamplingAliasing (max alias below 5kHz = " << aliasDb << " dBc)\n";
    return true;
}

bool testPedalboardChainIntegration()
{
    BossBD2Sim::DSP::PedalboardChain chain;
    auto* p1 = chain.addPedal<BossBD2Sim::DSP::BossBD2>();
    auto* p2 = chain.addPedal<BossBD2Sim::DSP::BossBD2>();

    chain.prepare(kSampleRate, kBlockSize, 2);

    if (chain.getNumPedals() != 2 || chain.getPedal<BossBD2Sim::DSP::BossBD2>(0) != p1 || chain.getPedal<BossBD2Sim::DSP::BossBD2>(1) != p2)
    {
        std::cerr << "[FAIL] PedalboardChain: pedal registration/access failed\n";
        return false;
    }

    const int expectedLatency = p1->getLatencySamples() + p2->getLatencySamples();
    if (chain.getLatencySamples() != expectedLatency || expectedLatency <= 0)
    {
        std::cerr << "[FAIL] PedalboardChain: latency mismatch (" << chain.getLatencySamples()
                  << " vs " << expectedLatency << ")\n";
        return false;
    }

    p1->setGain(0.4f);
    p2->setGain(0.3f);

    juce::AudioBuffer<float> stereoBuffer(2, kBlockSize);
    for (int i = 0; i < kBlockSize; ++i)
    {
        const float s = 0.125f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        stereoBuffer.setSample(0, i, s);
        stereoBuffer.setSample(1, i, s);
    }

    chain.process(stereoBuffer);

    float rms = 0.0f;
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float v = stereoBuffer.getSample(ch, i);
            if (!std::isfinite(v))
            {
                std::cerr << "[FAIL] PedalboardChain: NaN/Inf in stereo output\n";
                return false;
            }
            rms += v * v;
        }
    }

    if (rms <= 0.0f)
    {
        std::cerr << "[FAIL] PedalboardChain: silent stereo output\n";
        return false;
    }

    std::cout << "[PASS] PedalboardChain (2 pedals, total latency = " << chain.getLatencySamples() << " samples)\n";
    return true;
}

bool testWazaModeVoicing()
{
    auto measure100HzPower = [](BossBD2Sim::DSP::BossBD2::WazaMode mode) -> double
    {
        BossBD2Sim::DSP::BossBD2 pedal;
        pedal.prepare(kSampleRate, kBlockSize, 1);
        pedal.setGain(0.15f);
        pedal.setTone(0.50f);
        pedal.setLevel(0.50f);
        pedal.setBypassed(false);
        pedal.setWazaMode(mode);
        pedal.reset();

        constexpr int totalSamples = 16384;
        std::vector<float> input(totalSamples);
        for (int i = 0; i < totalSamples; ++i)
        {
            const double t = static_cast<double>(i) / kSampleRate;
            input[static_cast<std::size_t>(i)] = 0.03f * static_cast<float>(std::sin(2.0 * std::numbers::pi_v<double> * 100.0 * t));
        }

        const auto output = runMonoSignal(pedal, input);
        return measureGoertzelPower(output, 4096, 8192, 100.0, kSampleRate);
    };

    const double pStd  = measure100HzPower(BossBD2Sim::DSP::BossBD2::WazaMode::Standard);
    const double pCust = measure100HzPower(BossBD2Sim::DSP::BossBD2::WazaMode::Custom);
    const double gainDb = 10.0 * std::log10(std::max(1e-18, pCust) / std::max(1e-18, pStd));

    if (!(pCust > pStd * 1.25))
    {
        std::cerr << "[FAIL] WazaModeVoicing: 100Hz Custom (" << pCust << ") not significantly > Standard (" << pStd << ")\n";
        return false;
    }

    std::cout << "[PASS] WazaModeVoicing (100Hz Custom vs Standard = +" << gainDb << " dB)\n";
    return true;
}

bool testCE2wChorusAndChain()
{
    BossBD2Sim::DSP::PedalboardChain chain;
    auto* bd2 = chain.addPedal<BossBD2Sim::DSP::BossBD2>();
    auto* ce2 = chain.addPedal<BossBD2Sim::DSP::BossCE2w>();
    chain.prepare(kSampleRate, kBlockSize, 2);

    bd2->setGain(0.45f);
    ce2->setRate(0.50f);
    ce2->setDepth(0.75f);
    ce2->setMode(BossBD2Sim::DSP::BossCE2w::Mode::CE1Chorus);
    ce2->setBypassed(false);

    juce::AudioBuffer<float> stereoBuffer(2, kBlockSize);
    float maxDiffLR = 0.0f;

    for (int block = 0; block < 4; ++block)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const int sampleIdx = block * kBlockSize + i;
            const float s = 0.15f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f * static_cast<float>(sampleIdx) / static_cast<float>(kSampleRate));
            stereoBuffer.setSample(0, i, s);
            stereoBuffer.setSample(1, i, s);
        }

        chain.process(stereoBuffer);

        for (int i = 0; i < kBlockSize; ++i)
        {
            const float l = stereoBuffer.getSample(0, i);
            const float r = stereoBuffer.getSample(1, i);
            if (!std::isfinite(l) || !std::isfinite(r))
            {
                std::cerr << "[FAIL] CE2wChorusAndChain: NaN/Inf in stereo output\n";
                return false;
            }
            maxDiffLR = std::max(maxDiffLR, std::abs(l - r));
        }
    }

    if (maxDiffLR <= 1e-4f)
    {
        std::cerr << "[FAIL] CE2wChorusAndChain: expected stereo chorus L/R spread, got " << maxDiffLR << "\n";
        return false;
    }

    std::cout << "[PASS] CE2wChorusAndChain (BD-2w + CE-2w stereo spread = " << maxDiffLR
              << ", chain latency = " << chain.getLatencySamples() << " samples)\n";
    return true;
}

bool testDM2wDelayAndFullChain()
{
    using BossBD2Sim::DSP::BossBD2;
    using BossBD2Sim::DSP::BossCE2w;
    using BossBD2Sim::DSP::BossDM2w;
    using BossBD2Sim::DSP::PedalboardChain;

    BossDM2w dm2w;
    dm2w.prepare(kSampleRate, kBlockSize, 2);
    dm2w.setMode(BossDM2w::Mode::Standard);
    dm2w.setRepeatRate(0.30f); // ~100 ms
    dm2w.setEcho(0.85f);
    dm2w.setIntensity(0.45f);
    dm2w.setBypassed(false);

    // Send a short impulse and verify delayed echo repeats appear after 20 ms
    const int totalSamples = static_cast<int>(kSampleRate * 0.8);
    juce::AudioBuffer<float> buffer(2, totalSamples);
    buffer.clear();
    buffer.setSample(0, 0, 0.8f);
    buffer.setSample(1, 0, 0.8f);

    for (int offset = 0; offset < totalSamples; offset += kBlockSize)
    {
        const int n = std::min(kBlockSize, totalSamples - offset);
        juce::AudioBuffer<float> block(buffer.getArrayOfWritePointers(), 2, offset, n);
        dm2w.process(block);
    }

    float maxEchoStd = 0.0f;
    const int startCheck = static_cast<int>(kSampleRate * 0.025);
    for (int i = startCheck; i < totalSamples; ++i)
    {
        const float s = buffer.getSample(0, i);
        if (! std::isfinite(s))
        {
            std::cerr << "[FAIL] DM2wDelayAndFullChain: non-finite output in Standard mode\n";
            return false;
        }
        maxEchoStd = std::max(maxEchoStd, std::abs(s));
    }

    if (maxEchoStd < 0.05f)
    {
        std::cerr << "[FAIL] DM2wDelayAndFullChain: expected Standard delay echo >= 0.05, got " << maxEchoStd << "\n";
        return false;
    }

    // Verify Custom mode extended delay and bounded self-oscillation
    dm2w.reset();
    dm2w.setMode(BossDM2w::Mode::Custom);
    dm2w.setRepeatRate(0.75f); // long Custom BBD delay (> 300 ms)
    dm2w.setEcho(0.9f);
    dm2w.setIntensity(1.0f); // max feedback (soft-limited)

    const int customSamples = static_cast<int>(kSampleRate * 1.2);
    juce::AudioBuffer<float> customBuf(2, customSamples);
    customBuf.clear();
    customBuf.setSample(0, 0, 0.8f);
    customBuf.setSample(1, 0, 0.8f);

    for (int offset = 0; offset < customSamples; offset += kBlockSize)
    {
        const int n = std::min(kBlockSize, customSamples - offset);
        juce::AudioBuffer<float> block(customBuf.getArrayOfWritePointers(), 2, offset, n);
        dm2w.process(block);
    }

    float maxEchoCustom = 0.0f;
    for (int i = static_cast<int>(kSampleRate * 0.35); i < customSamples; ++i)
    {
        const float s = customBuf.getSample(0, i);
        if (! std::isfinite(s) || std::abs(s) > 3.0f)
        {
            std::cerr << "[FAIL] DM2wDelayAndFullChain: unstable self-oscillation in Custom mode (" << s << ")\n";
            return false;
        }
        maxEchoCustom = std::max(maxEchoCustom, std::abs(s));
    }

    if (maxEchoCustom < 0.05f)
    {
        std::cerr << "[FAIL] DM2wDelayAndFullChain: expected Custom delay echo >= 0.05, got " << maxEchoCustom << "\n";
        return false;
    }

    // Verify 3-pedal chain: BD-2w -> CE-2w -> DM-2w
    PedalboardChain chain;
    auto* bd2 = chain.addPedal<BossBD2>();
    auto* ce2w = chain.addPedal<BossCE2w>();
    auto* dm2wChain = chain.addPedal<BossDM2w>();

    bd2->setBypassed(false);
    bd2->setLevel(0.6f);
    bd2->setGain(0.5f);

    ce2w->setBypassed(false);
    ce2w->setMode(BossCE2w::Mode::CE1Chorus);
    ce2w->setRate(0.4f);
    ce2w->setDepth(0.7f);

    dm2wChain->setBypassed(false);
    dm2wChain->setMode(BossDM2w::Mode::Custom);
    dm2wChain->setRepeatRate(0.4f);
    dm2wChain->setEcho(0.6f);
    dm2wChain->setIntensity(0.4f);

    chain.prepare(kSampleRate, kBlockSize, 2);

    if (chain.getLatencySamples() != bd2->getLatencySamples())
    {
        std::cerr << "[FAIL] DM2wDelayAndFullChain: unexpected 3-pedal chain latency "
                  << chain.getLatencySamples() << " vs " << bd2->getLatencySamples() << "\n";
        return false;
    }

    juce::AudioBuffer<float> chainBuf(2, kBlockSize);
    for (int i = 0; i < kBlockSize; ++i)
    {
        const float s = 0.2f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        chainBuf.setSample(0, i, s);
        chainBuf.setSample(1, i, s);
    }

    chain.process(chainBuf);
    for (int i = 0; i < kBlockSize; ++i)
    {
        if (! std::isfinite(chainBuf.getSample(0, i)) || ! std::isfinite(chainBuf.getSample(1, i)))
        {
            std::cerr << "[FAIL] DM2wDelayAndFullChain: non-finite output in 3-pedal chain\n";
            return false;
        }
    }

    std::cout << "[PASS] DM2wDelayAndFullChain (Std echo = " << maxEchoStd
              << ", Custom echo = " << maxEchoCustom
              << ", 3-pedal latency = " << chain.getLatencySamples() << " samples)\n";
    return true;
}

bool testCP1XCompressorAndFourPedalChain()
{
    using BossBD2Sim::DSP::BossCP1X;
    using BossBD2Sim::DSP::BossBD2;
    using BossBD2Sim::DSP::BossCE2w;
    using BossBD2Sim::DSP::BossDM2w;
    using BossBD2Sim::DSP::PedalboardChain;

    BossCP1X cp1x;
    cp1x.prepare(kSampleRate, kBlockSize, 2);
    cp1x.setComp(0.85f);
    cp1x.setRatio(0.75f);
    cp1x.setAttack(0.15f);
    cp1x.setLevel(0.50f);
    cp1x.setBypassed(false);

    juce::AudioBuffer<float> buf(2, kBlockSize);
    for (int i = 0; i < kBlockSize; ++i)
    {
        const float s = 0.7f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        buf.setSample(0, i, s);
        buf.setSample(1, i, s);
    }

    cp1x.process(buf);
    cp1x.process(buf);
    const float grDb = cp1x.getGainReductionDb();
    if (! std::isfinite(grDb) || grDb < 1.0f)
    {
        std::cerr << "[FAIL] CP1XCompressorAndFourPedalChain: expected gain reduction >= 1.0 dB, got " << grDb << "\n";
        return false;
    }

    // 4-pedal chain: CP-1X -> BD-2w -> CE-2w -> DM-2w
    PedalboardChain chain;
    auto* cp   = chain.addPedal<BossCP1X>();
    auto* bd2  = chain.addPedal<BossBD2>();
    auto* ce2w = chain.addPedal<BossCE2w>();
    auto* dm2w = chain.addPedal<BossDM2w>();
    cp->setComp(0.6f);
    bd2->setGain(0.5f);
    ce2w->setDepth(0.5f);
    dm2w->setEcho(0.4f);
    chain.prepare(kSampleRate, kBlockSize, 2);

    if (chain.getLatencySamples() != bd2->getLatencySamples())
    {
        std::cerr << "[FAIL] CP1XCompressorAndFourPedalChain: latency mismatch\n";
        return false;
    }

    chain.process(buf);
    for (int i = 0; i < kBlockSize; ++i)
    {
        if (! std::isfinite(buf.getSample(0, i)) || ! std::isfinite(buf.getSample(1, i)))
        {
            std::cerr << "[FAIL] CP1XCompressorAndFourPedalChain: non-finite output in 4-pedal chain\n";
            return false;
        }
    }

    std::cout << "[PASS] CP1XCompressorAndFourPedalChain (GR = " << grDb
              << " dB, 4-pedal latency = " << chain.getLatencySamples() << " samples)\n";
    return true;
}

bool testTU3wBP1wAndSixPedalChain()
{
    using BossBD2Sim::DSP::BossTU3w;
    using BossBD2Sim::DSP::BossCP1X;
    using BossBD2Sim::DSP::BossBP1w;
    using BossBD2Sim::DSP::BossBD2;
    using BossBD2Sim::DSP::BossCE2w;
    using BossBD2Sim::DSP::BossDM2w;
    using BossBD2Sim::DSP::PedalboardChain;

    // 1. Verify TU-3W detects A4 (440 Hz -> note index 9) and mutes when active
    BossTU3w tu3w;
    tu3w.prepare(kSampleRate, kBlockSize, 2);
    tu3w.setBypassed(false); // tuner active -> silent mute

    juce::AudioBuffer<float> tunerBuf(2, kBlockSize);
    for (int block = 0; block < 6; ++block)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const int sampleIdx = block * kBlockSize + i;
            const float s = 0.4f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(sampleIdx) / static_cast<float>(kSampleRate));
            tunerBuf.setSample(0, i, s);
            tunerBuf.setSample(1, i, s);
        }
        tu3w.process(tunerBuf);
    }

    if (! tu3w.hasSignal() || tu3w.getDetectedNoteIndex() != 9 || std::abs(tu3w.getDetectedCents()) > 5.0f)
    {
        std::cerr << "[FAIL] TU3wBP1wAndSixPedalChain: expected A4 (note=9), got note="
                  << tu3w.getDetectedNoteIndex() << " cents=" << tu3w.getDetectedCents() << "\n";
        return false;
    }

    if (tunerBuf.getMagnitude(0, 0, kBlockSize) > 1e-3f)
    {
        std::cerr << "[FAIL] TU3wBP1wAndSixPedalChain: expected silent mute when TU-3W active\n";
        return false;
    }

    // 2. Verify BP-1W RE / NAT / CE boost modes
    BossBP1w bp1w;
    bp1w.prepare(kSampleRate, kBlockSize, 2);
    bp1w.setBypassed(false);
    bp1w.setLevel(0.8f);
    bp1w.setGain(0.6f);
    for (auto m : { BossBP1w::Mode::RE, BossBP1w::Mode::NAT, BossBP1w::Mode::CE })
    {
        bp1w.setMode(m);
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float s = 0.1f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
            tunerBuf.setSample(0, i, s);
            tunerBuf.setSample(1, i, s);
        }
        bp1w.process(tunerBuf);
        if (tunerBuf.getMagnitude(0, 0, kBlockSize) <= 0.12f)
        {
            std::cerr << "[FAIL] TU3wBP1wAndSixPedalChain: BP-1W did not boost signal\n";
            return false;
        }
    }

    // 3. Verify 6-pedal chain: TU-3W (bypassed) -> CP-1X -> BP-1W -> BD-2w -> CE-2w -> DM-2w
    PedalboardChain chain;
    auto* tu   = chain.addPedal<BossTU3w>();
    auto* cp   = chain.addPedal<BossCP1X>();
    auto* bp   = chain.addPedal<BossBP1w>();
    auto* bd2  = chain.addPedal<BossBD2>();
    auto* ce2w = chain.addPedal<BossCE2w>();
    auto* dm2w = chain.addPedal<BossDM2w>();

    tu->setBypassed(true);
    cp->setComp(0.5f);
    bp->setMode(BossBP1w::Mode::CE);
    bd2->setGain(0.5f);
    ce2w->setDepth(0.5f);
    dm2w->setEcho(0.4f);
    chain.prepare(kSampleRate, kBlockSize, 2);

    if (chain.getLatencySamples() != bd2->getLatencySamples())
    {
        std::cerr << "[FAIL] TU3wBP1wAndSixPedalChain: 6-pedal chain latency mismatch\n";
        return false;
    }

    chain.process(tunerBuf);
    for (int i = 0; i < kBlockSize; ++i)
    {
        if (! std::isfinite(tunerBuf.getSample(0, i)) || ! std::isfinite(tunerBuf.getSample(1, i)))
        {
            std::cerr << "[FAIL] TU3wBP1wAndSixPedalChain: non-finite output in 6-pedal chain\n";
            return false;
        }
    }

    std::cout << "[PASS] TU3wBP1wAndSixPedalChain (TU-3W note=A, cents=" << tu3w.getDetectedCents()
              << ", 6-pedal latency=" << chain.getLatencySamples() << " samples)\n";
    return true;
}

bool testPX1PlugoutAndSevenPedalChain()
{
    using BossBD2Sim::DSP::BossTU3w;
    using BossBD2Sim::DSP::BossCP1X;
    using BossBD2Sim::DSP::BossBP1w;
    using BossBD2Sim::DSP::BossPX1;
    using BossBD2Sim::DSP::BossBD2;
    using BossBD2Sim::DSP::BossCE2w;
    using BossBD2Sim::DSP::BossDM2w;
    using BossBD2Sim::DSP::PedalboardChain;

    BossPX1 px1;
    px1.prepare(kSampleRate, kBlockSize, 2);
    px1.setBypassed(false);
    px1.setParam1(0.55f);
    px1.setParam2(0.65f);
    px1.setParam3(0.50f);

    // (a) Numerical stability across all 8 models & (b) glitch-free model switching
    juce::AudioBuffer<float> buf(2, kBlockSize);
    for (int m = 0; m < static_cast<int>(BossPX1::Model::kNumModels); ++m)
    {
        px1.setModel(static_cast<BossPX1::Model>(m));
        for (int block = 0; block < 4; ++block)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const int idx = block * kBlockSize + i;
                const float s = 0.3f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            px1.process(buf);
            for (int i = 0; i < kBlockSize; ++i)
            {
                const float l = buf.getSample(0, i);
                const float r = buf.getSample(1, i);
                if (! std::isfinite(l) || ! std::isfinite(r) || std::abs(l) > 4.0f || std::abs(r) > 4.0f)
                {
                    std::cerr << "[FAIL] PX1Plugout: numerical instability in model " << m << "\n";
                    return false;
                }
            }
        }
    }

    // (b2) Transparent bypass check
    px1.setBypassed(true);
    for (int b = 0; b < 3; ++b)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float s = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
        px1.process(buf);
    }
    for (int i = 0; i < kBlockSize; ++i)
    {
        const float expected = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        if (std::abs(buf.getSample(0, i) - expected) > 1e-4f)
        {
            std::cerr << "[FAIL] PX1Plugout: bypass not transparent\n";
            return false;
        }
    }

    // (c0) OD-1 OverDrive generates warm asymmetric harmonics
    px1.setBypassed(false);
    px1.setModel(BossPX1::Model::OD1OverDrive);
    px1.setParam1(0.65f); // LEVEL
    px1.setParam2(0.80f); // OVER DRIVE
    for (int b = 0; b < 4; ++b)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const int idx = b * kBlockSize + i;
            const float s = 0.4f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
        px1.process(buf);
    }
    std::vector<float> od1Out(static_cast<size_t>(kBlockSize));
    for (int i = 0; i < kBlockSize; ++i)
        od1Out[static_cast<size_t>(i)] = buf.getSample(0, i);
    const double od1Fund = measureGoertzelPower(od1Out, 0, kBlockSize, 440.0, kSampleRate);
    const double od1Harm = measureGoertzelPower(od1Out, 0, kBlockSize, 880.0, kSampleRate)
                         + measureGoertzelPower(od1Out, 0, kBlockSize, 1320.0, kSampleRate);
    const double od1Thd  = std::sqrt(od1Harm / std::max(od1Fund, 1e-12));
    if (od1Thd < 0.03)
    {
        std::cerr << "[FAIL] PX1Plugout: OD-1 expected THD >= 3%, got " << (od1Thd * 100.0) << "%\n";
        return false;
    }

    // Rapid SWAP A/B between OD-1 and PH-1 without spikes
    for (int step = 0; step < 4; ++step)
    {
        px1.setModel((step % 2 == 0) ? BossPX1::Model::PH1Phaser : BossPX1::Model::OD1OverDrive);
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float s = 0.35f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
        px1.process(buf);
        if (buf.getMagnitude(0, 0, kBlockSize) > 2.5f)
        {
            std::cerr << "[FAIL] PX1Plugout: spike during rapid A/B swap\n";
            return false;
        }
    }

    // (c1) PN-2 modulates amplitude over time
    px1.setBypassed(false);
    px1.setModel(BossPX1::Model::PN2TremoloPan);
    px1.setParam1(0.75f); // fast rate
    px1.setParam2(1.00f); // full depth
    px1.setParam3(0.00f); // mono tremolo
    float minBlockPeak = 10.0f;
    float maxBlockPeak = 0.0f;
    for (int b = 0; b < 16; ++b)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const int idx = b * kBlockSize + i;
            const float s = 0.4f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
        px1.process(buf);
        const float pk = buf.getMagnitude(0, 0, kBlockSize);
        if (b >= 2)
        {
            minBlockPeak = std::min(minBlockPeak, pk);
            maxBlockPeak = std::max(maxBlockPeak, pk);
        }
    }
    if ((maxBlockPeak - minBlockPeak) < 0.10f)
    {
        std::cerr << "[FAIL] PX1Plugout: PN-2 did not modulate amplitude (min=" << minBlockPeak << ", max=" << maxBlockPeak << ")\n";
        return false;
    }

    // (c2) DS-1 generates additional harmonics on a 440 Hz sine
    px1.setModel(BossPX1::Model::DS1Distortion);
    px1.setParam1(0.60f);
    px1.setParam2(0.70f);
    px1.setParam3(0.85f);
    for (int b = 0; b < 4; ++b)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const int idx = b * kBlockSize + i;
            const float s = 0.4f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
        px1.process(buf);
    }
    std::vector<float> ds1Out(static_cast<size_t>(kBlockSize));
    for (int i = 0; i < kBlockSize; ++i)
        ds1Out[static_cast<size_t>(i)] = buf.getSample(0, i);

    const double fundPwr = measureGoertzelPower(ds1Out, 0, kBlockSize, 440.0, kSampleRate);
    const double harmPwr = measureGoertzelPower(ds1Out, 0, kBlockSize, 880.0, kSampleRate)
                         + measureGoertzelPower(ds1Out, 0, kBlockSize, 1320.0, kSampleRate)
                         + measureGoertzelPower(ds1Out, 0, kBlockSize, 1760.0, kSampleRate);
    const double thd     = std::sqrt(harmPwr / std::max(fundPwr, 1e-12));
    if (thd < 0.05)
    {
        std::cerr << "[FAIL] PX1Plugout: DS-1 expected THD >= 5%, got " << (thd * 100.0) << "%\n";
        return false;
    }

    // (d) 7-pedal chain Pre-Drive vs Post-Drive routing & latency sum
    PedalboardChain chain;
    auto* tu   = chain.addPedal<BossTU3w>();
    auto* cp   = chain.addPedal<BossCP1X>();
    auto* bp   = chain.addPedal<BossBP1w>();
    auto* bd2  = chain.addPedal<BossBD2>();
    auto* px   = chain.addPedal<BossPX1>();
    auto* ce2w = chain.addPedal<BossCE2w>();
    auto* dm2w = chain.addPedal<BossDM2w>();

    tu->setBypassed(true);
    cp->setBypassed(false);
    bp->setBypassed(false);
    bd2->setBypassed(false);
    px->setBypassed(false);
    px->setModel(BossPX1::Model::DS1Distortion);
    ce2w->setBypassed(false);
    dm2w->setBypassed(false);
    chain.prepare(kSampleRate, kBlockSize, 2);

    const int expectedLatency = bd2->getLatencySamples() + px->getLatencySamples();
    if (chain.getLatencySamples() != expectedLatency)
    {
        std::cerr << "[FAIL] PX1Plugout: 7-pedal latency mismatch (" << chain.getLatencySamples()
                  << " vs " << expectedLatency << ")\n";
        return false;
    }

    // Swap to Pre-Drive (index 3 <-> 4) and verify clean processing
    chain.swapPedals(3, 4);
    chain.process(buf);
    for (int i = 0; i < kBlockSize; ++i)
    {
        if (! std::isfinite(buf.getSample(0, i)) || ! std::isfinite(buf.getSample(1, i)))
        {
            std::cerr << "[FAIL] PX1Plugout: non-finite output in 7-pedal Pre-Drive chain\n";
            return false;
        }
    }

    std::cout << "[PASS] PX1PlugoutAndSevenPedalChain (PN-2 swing=" << (maxBlockPeak - minBlockPeak)
              << ", DS-1 THD=" << (thd * 100.0) << "%, 7-pedal latency=" << chain.getLatencySamples() << " samples)\n";
    return true;
}

bool testXS1PolyShifterAndEightPedalChain()
{
    using namespace BossBD2Sim::DSP;

    // 1. Latency check (< 12 ms at 48 kHz)
    BossXS1 xs1;
    xs1.prepare(kSampleRate, kBlockSize, 2);
    const int xsLat = xs1.getLatencySamples();
    if (xsLat <= 0 || xsLat > static_cast<int>(0.012 * kSampleRate))
    {
        std::cerr << "[FAIL] XS1: unexpected latency " << xsLat << " samples\n";
        return false;
    }

    // 2. Numerical stability across all 10 shift positions and all 3 directions
    constexpr int numSamples = 8192;
    std::vector<float> sine440(numSamples);
    for (int i = 0; i < numSamples; ++i)
        sine440[static_cast<std::size_t>(i)] = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));

    for (int dir = 0; dir < 3; ++dir)
    {
        for (int shift = 0; shift < 10; ++shift)
        {
            xs1.reset();
            xs1.setBypassed(false);
            xs1.setBalance(1.0f);
            xs1.setDirection(dir);
            xs1.setShiftIndex(shift);

            auto out = runMonoSignal(xs1, sine440);
            for (float s : out)
            {
                if (! std::isfinite(s) || std::abs(s) > 4.0f)
                {
                    std::cerr << "[FAIL] XS1: unstable sample (" << s << ") at dir=" << dir << " shift=" << shift << "\n";
                    return false;
                }
            }
        }
    }

    // 3. Transparent bypass check (after 8 ms crossfade)
    xs1.reset();
    xs1.setBypassed(true);
    auto bypassOut = runMonoSignal(xs1, sine440);
    double maxBypassErr = 0.0;
    for (int i = xsLat + 1024; i < numSamples; ++i)
    {
        const double err = std::abs(static_cast<double>(bypassOut[static_cast<std::size_t>(i)] - sine440[static_cast<std::size_t>(i - xsLat)]));
        maxBypassErr = std::max(maxBypassErr, err);
    }
    if (maxBypassErr > 1e-5)
    {
        std::cerr << "[FAIL] XS1: bypass error too high (" << maxBypassErr << ")\n";
        return false;
    }

    // 4. Spectral verification: 440 Hz -> 880 Hz (1 OCT Up) and 220 Hz (1 OCT Down)
    constexpr int measureLen = 4096;
    constexpr int measureStart = 3072;

    xs1.reset();
    xs1.setBypassed(false);
    xs1.setBalance(1.0f);
    xs1.setDirection(static_cast<int>(BossXS1::Direction::Up));
    xs1.setShiftIndex(7); // 1 OCT
    auto upOut = runMonoSignal(xs1, sine440);
    const double pUp880 = measureGoertzelPower(upOut, measureStart, measureLen, 880.0, kSampleRate);
    const double pUp440 = measureGoertzelPower(upOut, measureStart, measureLen, 440.0, kSampleRate);
    if (pUp880 <= pUp440 * 4.0)
    {
        std::cerr << "[FAIL] XS1: 1 OCT Up spectral check failed (p880=" << pUp880 << ", p440=" << pUp440 << ")\n";
        return false;
    }

    xs1.reset();
    xs1.setBypassed(false);
    xs1.setBalance(1.0f);
    xs1.setDirection(static_cast<int>(BossXS1::Direction::Down));
    xs1.setShiftIndex(7); // 1 OCT
    auto downOut = runMonoSignal(xs1, sine440);
    const double pDn220 = measureGoertzelPower(downOut, measureStart, measureLen, 220.0, kSampleRate);
    const double pDn440 = measureGoertzelPower(downOut, measureStart, measureLen, 440.0, kSampleRate);
    if (pDn220 <= pDn440 * 4.0)
    {
        std::cerr << "[FAIL] XS1: 1 OCT Down spectral check failed (p220=" << pDn220 << ", p440=" << pDn440 << ")\n";
        return false;
    }

    // 5. Detune stereo spread & mono compatibility
    xs1.reset();
    xs1.setBypassed(false);
    xs1.setBalance(0.55f);
    xs1.setDirection(static_cast<int>(BossXS1::Direction::Detune));
    xs1.setShiftIndex(4);
    constexpr int detuneSamples = 16384;
    juce::AudioBuffer<float> stereoBuf(2, detuneSamples);
    for (int i = 0; i < detuneSamples; ++i)
    {
        const float s = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        stereoBuf.setSample(0, i, s);
        stereoBuf.setSample(1, i, s);
    }
    xs1.process(stereoBuf);
    float maxLrDiff = 0.0f;
    double monoSumSq = 0.0;
    for (int i = 2048; i < detuneSamples; ++i)
    {
        const float l = stereoBuf.getSample(0, i);
        const float r = stereoBuf.getSample(1, i);
        maxLrDiff = std::max(maxLrDiff, std::abs(l - r));
        const double m = 0.5 * (static_cast<double>(l) + static_cast<double>(r));
        monoSumSq += m * m;
    }
    const double monoRms = std::sqrt(monoSumSq / static_cast<double>(detuneSamples - 2048));
    if (maxLrDiff < 0.01f || monoRms < 0.15)
    {
        std::cerr << "[FAIL] XS1: Detune stereo/mono check failed (maxLrDiff=" << maxLrDiff << ", monoRms=" << monoRms << ")\n";
        return false;
    }

    // 6. Full 8-pedal chain latency alignment
    PedalboardChain chain;
    auto* tu   = chain.addPedal<BossTU3w>();
    auto* xs   = chain.addPedal<BossXS1>();
    auto* cp   = chain.addPedal<BossCP1X>();
    auto* bp   = chain.addPedal<BossBP1w>();
    auto* bd2  = chain.addPedal<BossBD2>();
    auto* px   = chain.addPedal<BossPX1>();
    auto* ce2w = chain.addPedal<BossCE2w>();
    auto* dm2w = chain.addPedal<BossDM2w>();
    juce::ignoreUnused(tu, cp, bp, ce2w, dm2w);
    chain.prepare(kSampleRate, kBlockSize, 2);

    const int expected8Lat = xs->getLatencySamples() + bd2->getLatencySamples() + px->getLatencySamples();
    if (chain.getLatencySamples() != expected8Lat)
    {
        std::cerr << "[FAIL] XS1: 8-pedal latency mismatch (" << chain.getLatencySamples()
                  << " vs " << expected8Lat << ")\n";
        return false;
    }

    std::cout << "[PASS] XS1PolyShifterAndEightPedalChain (latency=" << xsLat
              << " samples, 8-pedal latency=" << expected8Lat
              << ", detune L/R diff=" << maxLrDiff << ", monoRms=" << monoRms << ")\n";
    return true;
}

bool testDC2wDimensionCAndModChain()
{
    using namespace BossBD2Sim::DSP;

    BossDC2w dc2w;
    dc2w.prepare(kSampleRate, kBlockSize, 2);
    if (dc2w.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] DC2W: expected 0 latency\n";
        return false;
    }

    constexpr int nSamples = 8192;
    juce::AudioBuffer<float> buf(2, nSamples);
    auto fillSine = [&]()
    {
        for (int i = 0; i < nSamples; ++i)
        {
            const float s = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
    };

    // Bypass check
    dc2w.setBypassed(true);
    fillSine();
    dc2w.process(buf);
    float maxBypassErr = 0.0f;
    for (int i = 1024; i < nSamples; ++i)
    {
        const float orig = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
        maxBypassErr = std::max(maxBypassErr, std::abs(buf.getSample(0, i) - orig));
    }
    if (maxBypassErr > 1e-5f)
    {
        std::cerr << "[FAIL] DC2W: bypass error " << maxBypassErr << "\n";
        return false;
    }

    // Active stereo spread & mono compatibility across modes 1..4 and S / SDD-320
    float maxSpread = 0.0f;
    double monoSumSq = 0.0;
    for (int v = 0; v < 2; ++v)
    {
        for (int b = 0; b < 4; ++b)
        {
            dc2w.reset();
            dc2w.setBypassed(false);
            dc2w.setVoicing(static_cast<BossDC2w::Voicing>(v));
            dc2w.setButtonIndex(b);
            fillSine();
            dc2w.process(buf);

            for (int i = 1024; i < nSamples; ++i)
            {
                const float l = buf.getSample(0, i);
                const float r = buf.getSample(1, i);
                if (! std::isfinite(l) || ! std::isfinite(r) || std::abs(l) > 2.5f || std::abs(r) > 2.5f)
                {
                    std::cerr << "[FAIL] DC2W: unstable output\n";
                    return false;
                }
                if (v == 1 && b == 3)
                {
                    maxSpread = std::max(maxSpread, std::abs(l - r));
                    const double m = 0.5 * (static_cast<double>(l) + static_cast<double>(r));
                    monoSumSq += m * m;
                }
            }
        }
    }

    const double monoRms = std::sqrt(monoSumSq / static_cast<double>(nSamples - 1024));
    if (maxSpread < 0.05f || monoRms < 0.15)
    {
        std::cerr << "[FAIL] DC2W: stereo/mono check failed (spread=" << maxSpread << ", monoRms=" << monoRms << ")\n";
        return false;
    }

    std::cout << "[PASS] DC2wDimensionCAndModChain (stereo spread=" << maxSpread << ", monoRms=" << monoRms << ")\n";
    return true;
}

bool testRT2RotaryEnsembleAndModChain()
{
    using namespace BossBD2Sim::DSP;

    BossRT2 rt2;
    rt2.prepare(kSampleRate, kBlockSize, 2);
    if (rt2.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] RT2: expected 0 latency\n";
        return false;
    }

    constexpr int nSamples = 8192;
    juce::AudioBuffer<float> buf(2, nSamples);
    auto fillChord = [&]()
    {
        for (int i = 0; i < nSamples; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            const float s = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f * t)
                          + 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 1320.0f * t);
            buf.setSample(0, i, s);
            buf.setSample(1, i, s);
        }
    };

    // Transparent bypass
    rt2.setBypassed(true);
    fillChord();
    rt2.process(buf);
    float maxBypErr = 0.0f;
    for (int i = 1024; i < nSamples; ++i)
    {
        const float t    = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float orig = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f * t)
                         + 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 1320.0f * t);
        maxBypErr = std::max(maxBypErr, std::abs(buf.getSample(0, i) - orig));
    }
    if (maxBypErr > 1e-5f)
    {
        std::cerr << "[FAIL] RT2: bypass error " << maxBypErr << "\n";
        return false;
    }

    // Active stability, stereo spread & rotor phase movement across modes and speeds
    float maxSpread = 0.0f;
    const float p0  = rt2.getHornPhase();
    for (int m = 0; m < 3; ++m)
    {
        for (int fast = 0; fast < 2; ++fast)
        {
            rt2.reset();
            rt2.setBypassed(false);
            rt2.setMode(static_cast<BossRT2::Mode>(m));
            rt2.setFastActive(fast == 1);
            rt2.setLevel(0.6f);
            rt2.setDrive(0.4f);
            fillChord();
            rt2.process(buf);

            for (int i = 512; i < nSamples; ++i)
            {
                const float l = buf.getSample(0, i);
                const float r = buf.getSample(1, i);
                if (! std::isfinite(l) || ! std::isfinite(r) || std::abs(l) > 4.0f || std::abs(r) > 4.0f)
                {
                    std::cerr << "[FAIL] RT2: unstable output\n";
                    return false;
                }
                if (m == 2 && fast == 1)
                    maxSpread = std::max(maxSpread, std::abs(l - r));
            }
        }
    }

    const float p1 = rt2.getHornPhase();
    if (maxSpread < 0.05f || std::abs(p1 - p0) < 1e-3f)
    {
        std::cerr << "[FAIL] RT2: rotation/phase failed (spread=" << maxSpread << ", phaseDelta=" << std::abs(p1 - p0) << ")\n";
        return false;
    }

    // Modulation chain DC-2W -> RT-2
    PedalboardChain modChain;
    auto* dc = modChain.addPedal<BossDC2w>();
    auto* rt = modChain.addPedal<BossRT2>();
    dc->setBypassed(false);
    rt->setBypassed(false);
    modChain.prepare(kSampleRate, kBlockSize, 2);
    fillChord();
    modChain.process(buf);
    if (modChain.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] RT2: modChain latency expected 0\n";
        return false;
    }

    std::cout << "[PASS] RT2RotaryEnsembleAndModChain (stereo spread=" << maxSpread
              << ", hornPhase=" << p1 << ")\n";
    return true;
}

bool testMO2MultiOvertoneAndModChain()
{
    using BossBD2Sim::DSP::BossDC2w;
    using BossBD2Sim::DSP::BossMO2;
    using BossBD2Sim::DSP::BossRT2;
    using BossBD2Sim::DSP::PedalboardChain;

    constexpr int kNumSamples = 24000;
    constexpr double kFreqHz  = 440.0;

    std::vector<float> sineInput(static_cast<std::size_t>(kNumSamples), 0.0f);
    for (int n = 0; n < kNumSamples; ++n)
        sineInput[static_cast<std::size_t>(n)] =
            0.25f * std::sin(2.0 * std::numbers::pi_v<double> * kFreqHz * static_cast<double>(n) / kSampleRate);

    // 1. Latency & true bypass transparency
    BossMO2 mo2;
    mo2.prepare(kSampleRate, kBlockSize, 1);
    if (mo2.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] BossMO2 should report 0 latency.\n";
        return false;
    }

    mo2.setBypassed(true);
    mo2.reset();
    const auto dryOut = runMonoSignal(mo2, sineInput);
    for (int n = 0; n < kNumSamples; ++n)
    {
        if (std::abs(dryOut[static_cast<std::size_t>(n)] - sineInput[static_cast<std::size_t>(n)]) > 1e-6f)
        {
            std::cerr << "[FAIL] BossMO2 bypass did not pass signal cleanly at sample " << n << ".\n";
            return false;
        }
    }

    // 2. Numerical stability across all 3 modes (zero-safe + finite)
    mo2.setBypassed(false);
    mo2.setBalance(0.85f);
    mo2.setTone(0.90f);
    mo2.setDetune(0.25f);
    const std::vector<float> zeros(2048, 0.0f);
    for (const auto mode : { BossMO2::Mode::Mode1, BossMO2::Mode::Mode2, BossMO2::Mode::Mode3 })
    {
        mo2.setMode(mode);
        mo2.reset();
        const auto zeroOut = runMonoSignal(mo2, zeros);
        for (float s : zeroOut)
        {
            if (!std::isfinite(s) || std::abs(s) > 1e-6f)
            {
                std::cerr << "[FAIL] BossMO2 non-zero output on silence.\n";
                return false;
            }
        }

        mo2.reset();
        const auto activeOut = runMonoSignal(mo2, sineInput);
        for (float s : activeOut)
        {
            if (!std::isfinite(s) || std::abs(s) > 5.0f)
            {
                std::cerr << "[FAIL] BossMO2 unstable output across modes.\n";
                return false;
            }
        }
    }

    // 3. Harmonic overtone generation (2f = 880 Hz in Mode 2) & Sub-octave (f/2 = 220 Hz in Mode 3)
    mo2.setMode(BossMO2::Mode::Mode2);
    mo2.reset();
    const auto mode2Out = runMonoSignal(mo2, sineInput);

    mo2.setMode(BossMO2::Mode::Mode3);
    mo2.reset();
    const auto mode3Out = runMonoSignal(mo2, sineInput);

    const double octPowerDry   = measureGoertzelPower(dryOut,   8192, 8192, 880.0, kSampleRate);
    const double octPowerMode2 = measureGoertzelPower(mode2Out, 8192, 8192, 880.0, kSampleRate);
    const double subPowerMode2 = measureGoertzelPower(mode2Out, 8192, 8192, 220.0, kSampleRate);
    const double subPowerMode3 = measureGoertzelPower(mode3Out, 8192, 8192, 220.0, kSampleRate);

    if (octPowerMode2 <= std::max(10.0, octPowerDry * 100.0))
    {
        std::cerr << "[FAIL] BossMO2 Mode 2 did not synthesize sufficient 880 Hz octave-up overtone ("
                  << octPowerMode2 << " vs dry " << octPowerDry << ").\n";
        return false;
    }

    if (subPowerMode3 <= subPowerMode2 * 5.0)
    {
        std::cerr << "[FAIL] BossMO2 Mode 3 did not add expected 220 Hz sub-octave ("
                  << subPowerMode3 << " vs Mode2 " << subPowerMode2 << ").\n";
        return false;
    }

    // 4. Stereo detune spread + Full 3-pedal Modulation Suite chain (MO-2 -> DC-2W -> RT-2)
    BossMO2 stereoMo2;
    stereoMo2.prepare(kSampleRate, kBlockSize, 2);
    stereoMo2.setBypassed(false);
    stereoMo2.setMode(BossMO2::Mode::Mode2);
    stereoMo2.setBalance(0.85f);
    stereoMo2.setTone(0.75f);
    stereoMo2.setDetune(0.75f);
    stereoMo2.reset();

    float maxMo2LRDiff = 0.0f;
    juce::AudioBuffer<float> stereoBuf(2, kBlockSize);
    for (int offset = 0; offset < kNumSamples; offset += kBlockSize)
    {
        const int n = std::min(kBlockSize, kNumSamples - offset);
        stereoBuf.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float x = sineInput[static_cast<std::size_t>(offset + i)];
            stereoBuf.setSample(0, i, x);
            stereoBuf.setSample(1, i, x);
        }
        stereoMo2.process(stereoBuf);

        if (offset >= 4096)
        {
            for (int i = 0; i < n; ++i)
                maxMo2LRDiff = std::max(maxMo2LRDiff, std::abs(stereoBuf.getSample(0, i) - stereoBuf.getSample(1, i)));
        }
    }

    if (maxMo2LRDiff <= 1e-3f)
    {
        std::cerr << "[FAIL] BossMO2 stereo detune did not produce L/R spread (" << maxMo2LRDiff << ").\n";
        return false;
    }

    PedalboardChain modChain;
    auto* chainMo2  = modChain.addPedal<BossMO2>();
    auto* chainDc2w = modChain.addPedal<BossDC2w>();
    auto* chainRt2  = modChain.addPedal<BossRT2>();
    modChain.prepare(kSampleRate, kBlockSize, 2);

    if (modChain.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] 3-pedal Modulation Suite chain should report 0 latency.\n";
        return false;
    }

    chainMo2->setBypassed(false);
    chainMo2->setMode(BossMO2::Mode::Mode2);
    chainMo2->setBalance(0.60f);
    chainMo2->setTone(0.65f);
    chainMo2->setDetune(0.45f);
    chainDc2w->setBypassed(false);
    chainDc2w->setVoicing(BossDC2w::Voicing::Standard);
    chainDc2w->setButtonIndex(2);
    chainRt2->setBypassed(false);
    chainRt2->setMode(BossRT2::Mode::Classic122);
    chainRt2->setFastActive(true);

    double chainSumSq  = 0.0;
    float chainMaxDiff = 0.0f;
    for (int offset = 0; offset < kNumSamples; offset += kBlockSize)
    {
        const int n = std::min(kBlockSize, kNumSamples - offset);
        stereoBuf.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float x = sineInput[static_cast<std::size_t>(offset + i)];
            stereoBuf.setSample(0, i, x);
            stereoBuf.setSample(1, i, x);
        }
        modChain.process(stereoBuf);

        for (int i = 0; i < n; ++i)
        {
            const float l = stereoBuf.getSample(0, i);
            const float r = stereoBuf.getSample(1, i);
            if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 6.0f || std::abs(r) > 6.0f)
            {
                std::cerr << "[FAIL] 3-pedal Modulation Suite produced unstable sample.\n";
                return false;
            }
            if (offset >= 4096)
            {
                chainSumSq += 0.5 * (static_cast<double>(l) * l + static_cast<double>(r) * r);
                chainMaxDiff = std::max(chainMaxDiff, std::abs(l - r));
            }
        }
    }

    const double chainRms = std::sqrt(chainSumSq / static_cast<double>(kNumSamples - 4096));
    if (chainRms <= 0.02 || chainMaxDiff <= 1e-3f)
    {
        std::cerr << "[FAIL] 3-pedal Modulation Suite chain output invalid (rms="
                  << chainRms << ", diff=" << chainMaxDiff << ").\n";
        return false;
    }

    std::cout << "[PASS] MO-2 Multi Overtone + 3-Pedal Mod Chain (880Hz=" << octPowerMode2
              << ", 220HzSub=" << subPowerMode3 << ", StereoDiff=" << chainMaxDiff << ")\n";

    // 5. Full unified 11-pedal PedalboardChain (TU-3W -> XS-1 -> CP-1X -> MO-2 -> BP-1W -> BD-2w -> PX-1 -> CE-2w -> DC-2W -> RT-2 -> DM-2w)
    using namespace BossBD2Sim::DSP;
    PedalboardChain fullChain;
    auto* fullTu  = fullChain.addPedal<BossTU3w>();
    auto* fullXs  = fullChain.addPedal<BossXS1>();
    auto* fullCp  = fullChain.addPedal<BossCP1X>();
    auto* fullMo2 = fullChain.addPedal<BossMO2>();
    auto* fullBp  = fullChain.addPedal<BossBP1w>();
    auto* fullBd2 = fullChain.addPedal<BossBD2>();
    auto* fullPx  = fullChain.addPedal<BossPX1>();
    auto* fullCe2 = fullChain.addPedal<BossCE2w>();
    auto* fullDc2 = fullChain.addPedal<BossDC2w>();
    auto* fullRt2 = fullChain.addPedal<BossRT2>();
    auto* fullDm2 = fullChain.addPedal<BossDM2w>();
    fullChain.prepare(kSampleRate, kBlockSize, 2);

    if (fullChain.getLatencySamples() != 387)
    {
        std::cerr << "[FAIL] Unified 11-pedal chain latency mismatch (" << fullChain.getLatencySamples() << " vs 387).\n";
        return false;
    }

    fullTu->setBypassed(true);   // Prevent tuner mute during signal pass
    fullXs->setBypassed(true);
    fullCp->setBypassed(false);
    fullMo2->setBypassed(false);
    fullMo2->setMode(BossMO2::Mode::Mode2);
    fullMo2->setBalance(0.55f);
    fullBp->setBypassed(false);
    fullBp->setMode(BossBP1w::Mode::NAT);
    fullBp->setLevel(0.55f);
    fullBp->setGain(0.40f);
    fullBd2->setBypassed(false);
    fullBd2->setGain(0.45f);
    fullBd2->setTone(0.50f);
    fullBd2->setLevel(0.55f);
    fullPx->setBypassed(true);
    fullCe2->setBypassed(false);
    fullCe2->setRate(0.38f);
    fullCe2->setDepth(0.55f);
    fullDc2->setBypassed(false);
    fullDc2->setButtonIndex(1);
    fullRt2->setBypassed(false);
    fullRt2->setLevel(0.65f);
    fullRt2->setFastActive(true);
    fullDm2->setBypassed(false);
    fullDm2->setRepeatRate(0.45f);
    fullDm2->setEcho(0.45f);
    fullDm2->setIntensity(0.35f);

    double fullSumSq  = 0.0;
    float fullMaxDiff = 0.0f;
    for (int offset = 0; offset < kNumSamples; offset += kBlockSize)
    {
        const int n = std::min(kBlockSize, kNumSamples - offset);
        stereoBuf.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float x = sineInput[static_cast<std::size_t>(offset + i)];
            stereoBuf.setSample(0, i, x);
            stereoBuf.setSample(1, i, x);
        }
        fullChain.process(stereoBuf);

        for (int i = 0; i < n; ++i)
        {
            const float l = stereoBuf.getSample(0, i);
            const float r = stereoBuf.getSample(1, i);
            if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 8.0f || std::abs(r) > 8.0f)
            {
                std::cerr << "[FAIL] Unified 11-pedal chain produced unstable sample.\n";
                return false;
            }
            if (offset >= 4096)
            {
                fullSumSq += 0.5 * (static_cast<double>(l) * l + static_cast<double>(r) * r);
                fullMaxDiff = std::max(fullMaxDiff, std::abs(l - r));
            }
        }
    }

    const double fullRms = std::sqrt(fullSumSq / static_cast<double>(kNumSamples - 4096));
    if (fullRms <= 0.02 || fullMaxDiff <= 1e-3f)
    {
        std::cerr << "[FAIL] Unified 11-pedal chain output invalid (rms="
                  << fullRms << ", diff=" << fullMaxDiff << ").\n";
        return false;
    }

    std::cout << "[PASS] Unified11PedalChain (latency=" << fullChain.getLatencySamples()
              << ", rms=" << fullRms << ", StereoDiff=" << fullMaxDiff << ")\n";
    return true;
}

class DummyAPVTSProcessor final : public juce::AudioProcessor
{
public:
    DummyAPVTSProcessor()
        : AudioProcessor(BusesProperties()
                             .withInput("Input", juce::AudioChannelSet::stereo(), true)
                             .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
          apvts(*this, nullptr, "PARAMETERS", BossBD2Sim::Presets::createParameterLayout())
    {
    }

    const juce::String getName() const override { return "BossBD2TestHost"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

    juce::AudioProcessorValueTreeState apvts;
};

bool testPresetManagerV2()
{
    using namespace BossBD2Sim::DSP;
    using namespace BossBD2Sim::Presets;

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("BossWazaPresetTest_" + juce::Uuid().toString());
    struct TempCleanup
    {
        juce::File dir;
        ~TempCleanup() { dir.deleteRecursively(); }
    } cleanup { tempDir };

    DummyAPVTSProcessor proc;
    auto& apvts = proc.apvts;
    PresetManager pm(apvts, tempDir);

    // 1. Verify exact parameter count + full round-trip XML serialization
    std::vector<juce::String> allIds = PresetManager::getAllMusicalParameterIds();
    allIds.emplace_back("pedalRouting");
    std::size_t expectedIds = 214; // the first 26 pedals, amp, routing and globals
    for (const auto& spec : BossBD2Sim::kExtraPedals)
    {
        ++expectedIds; // bypass
        for (int i = 0; i < spec.numParams; ++i)
            expectedIds += spec.params[static_cast<std::size_t>(i)].kind != BossBD2Sim::ExtraParamKind::Button ? 1u : 0u;
    }
    if (allIds.size() != expectedIds)
    {
        std::cerr << "[FAIL] PresetManagerV2: expected " << expectedIds << " parameters, got " << allIds.size() << "\n";
        return false;
    }

    std::vector<std::pair<juce::String, float>> customValues;
    customValues.reserve(149);
    int distinctSlotChoice = 1;
    for (std::size_t i = 0; i < allIds.size(); ++i)
    {
        const auto& id = allIds[i];
        auto* ranged   = apvts.getParameter(id);
        if (ranged == nullptr)
        {
            std::cerr << "[FAIL] PresetManagerV2: missing parameter " << id << "\n";
            return false;
        }

        float targetPlain = 0.0f;
        if (id.startsWith("slot_"))
        {
            targetPlain = static_cast<float>(distinctSlotChoice++);
        }
        else if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(ranged))
        {
            const int numChoices = choice->choices.size();
            targetPlain = static_cast<float>((static_cast<int>(i) + 1) % numChoices);
        }
        else if (dynamic_cast<juce::AudioParameterBool*>(ranged) != nullptr)
        {
            targetPlain = (i % 2 == 0) ? 1.0f : 0.0f;
        }
        else if (id == "inputTrim")
        {
            targetPlain = -4.5f;
        }
        else if (id == "cab_low_cut")
        {
            targetPlain = 95.0f;
        }
        else if (id == "cab_high_cut")
        {
            targetPlain = 9500.0f;
        }
        else if (id == "amp_fx_tap_ms")
        {
            targetPlain = 380.0f;
        }
        else if (id == "amp_solo_tap_ms")
        {
            targetPlain = 320.0f;
        }
        else
        {
            targetPlain = 0.13f + 0.015f * static_cast<float>(i % 45);
        }

        ranged->setValueNotifyingHost(ranged->convertTo0to1(targetPlain));
        const float actualSet = apvts.getRawParameterValue(id)->load(std::memory_order_relaxed);
        customValues.emplace_back(id, actualSet);
    }

    if (!pm.saveUserPreset("RoundTrip116"))
    {
        std::cerr << "[FAIL] PresetManagerV2: saveUserPreset failed\n";
        return false;
    }

    const juce::File savedFile = pm.getCurrentPresetFile();
    if (!savedFile.existsAsFile())
    {
        std::cerr << "[FAIL] PresetManagerV2: saved XML file missing\n";
        return false;
    }

    if (auto xml = juce::XmlDocument::parse(savedFile))
    {
        if (xml->getStringAttribute("schemaVersion") != "4"
            || xml->getStringAttribute("presetName") != "RoundTrip116"
            || xml->getStringAttribute("category") != "User Presets"
            || xml->getStringAttribute("isFactory") != "false")
        {
            std::cerr << "[FAIL] PresetManagerV2: invalid XML root metadata\n";
            return false;
        }
    }
    else
    {
        std::cerr << "[FAIL] PresetManagerV2: failed to parse saved XML\n";
        return false;
    }

    // Reset all parameters to clean init, then reload RoundTrip54 (preserveRouting=false)
    pm.loadInitPreset(false);
    if (!pm.loadPresetFromFile(savedFile, false))
    {
        std::cerr << "[FAIL] PresetManagerV2: loadPresetFromFile failed\n";
        return false;
    }

    for (const auto& kv : customValues)
    {
        const float restored = apvts.getRawParameterValue(kv.first)->load(std::memory_order_relaxed);
        if (std::abs(restored - kv.second) > 1e-4f)
        {
            std::cerr << "[FAIL] PresetManagerV2: round-trip mismatch for " << kv.first
                      << " (expected " << kv.second << ", got " << restored << ")\n";
            return false;
        }
    }

    // 2. Factory preset isolation check (switching Organ Overtone Pad -> Boutique Edge leaves no leaked pedals)
    if (!pm.loadFactoryPreset(13, true)) // Organ Overtone Pad
    {
        std::cerr << "[FAIL] PresetManagerV2: failed to load Organ Overtone Pad\n";
        return false;
    }
    if (!pm.loadFactoryPreset(2, true)) // Boutique Edge
    {
        std::cerr << "[FAIL] PresetManagerV2: failed to load Boutique Edge\n";
        return false;
    }
    if (pm.countActivePedals() != 2
        || apvts.getRawParameterValue("mo2_bypass")->load() < 0.5f
        || apvts.getRawParameterValue("dc2w_bypass")->load() < 0.5f
        || apvts.getRawParameterValue("rt2_bypass")->load() < 0.5f
        || apvts.getRawParameterValue("dm2wBypass")->load() < 0.5f
        || apvts.getRawParameterValue("rv6_bypass")->load() < 0.5f)
    {
        std::cerr << "[FAIL] PresetManagerV2: pedal state leaked from previous preset\n";
        return false;
    }

    // 3. Process audio through all 18 factory presets cleanly (zero NaN / Inf)
    PedalboardChain chain;
    auto* tu3 = chain.addPedal<BossTU3w>();
    auto* xs1 = chain.addPedal<BossXS1>();
    auto* cp1 = chain.addPedal<BossCP1X>();
    auto* mo2 = chain.addPedal<BossMO2>();
    auto* bp1 = chain.addPedal<BossBP1w>();
    auto* bd2 = chain.addPedal<BossBD2>();
    auto* px1 = chain.addPedal<BossPX1>();
    auto* ce2 = chain.addPedal<BossCE2w>();
    auto* dc2 = chain.addPedal<BossDC2w>();
    auto* rt2 = chain.addPedal<BossRT2>();
    auto* dm2 = chain.addPedal<BossDM2w>();
    auto* rv6 = chain.addPedal<BossRV6>();
    chain.prepare(kSampleRate, kBlockSize, 2);

    const int numFactory = pm.getNumFactoryPresets();
    const int numSongs   = static_cast<int>(BossBD2Sim::Presets::getSongPresets().size());
    if (numSongs < 100 || numFactory != BossBD2Sim::Presets::PresetManager::kNumCoreFactoryPresets + numSongs)
    {
        std::cerr << "[FAIL] PresetManagerV2: unexpected number of factory presets, got " << numFactory << "\n";
        return false;
    }

    juce::AudioBuffer<float> testBuf(2, kBlockSize);
    for (int fIdx = 0; fIdx < numFactory; ++fIdx)
    {
        if (!pm.loadFactoryPreset(fIdx, true))
        {
            std::cerr << "[FAIL] PresetManagerV2: failed loading factory preset " << fIdx << "\n";
            return false;
        }
        if (fIdx == 0 && pm.countActivePedals() != 0)
        {
            std::cerr << "[FAIL] PresetManagerV2: Init preset should have 0 active pedals\n";
            return false;
        }

        tu3->setBypassed(apvts.getRawParameterValue("tu3wBypass")->load() >= 0.5f);
        xs1->setBalance(apvts.getRawParameterValue("xs1_balance")->load());
        xs1->setShiftIndex(juce::roundToInt(apvts.getRawParameterValue("xs1_shift")->load()));
        xs1->setDirection(juce::roundToInt(apvts.getRawParameterValue("xs1_direction")->load()));
        xs1->setBypassed(apvts.getRawParameterValue("xs1_bypass")->load() >= 0.5f);
        cp1->setLevel(apvts.getRawParameterValue("cp1xLevel")->load());
        cp1->setAttack(apvts.getRawParameterValue("cp1xAttack")->load());
        cp1->setRatio(apvts.getRawParameterValue("cp1xRatio")->load());
        cp1->setComp(apvts.getRawParameterValue("cp1xComp")->load());
        cp1->setBypassed(apvts.getRawParameterValue("cp1xBypass")->load() >= 0.5f);
        mo2->setBalance(apvts.getRawParameterValue("mo2_balance")->load());
        mo2->setTone(apvts.getRawParameterValue("mo2_tone")->load());
        mo2->setDetune(apvts.getRawParameterValue("mo2_detune")->load());
        mo2->setMode(static_cast<BossMO2::Mode>(juce::roundToInt(apvts.getRawParameterValue("mo2_mode")->load())));
        mo2->setBypassed(apvts.getRawParameterValue("mo2_bypass")->load() >= 0.5f);
        bp1->setMode(static_cast<BossBP1w::Mode>(juce::roundToInt(apvts.getRawParameterValue("bp1wMode")->load())));
        bp1->setLevel(apvts.getRawParameterValue("bp1wLevel")->load());
        bp1->setGain(apvts.getRawParameterValue("bp1wGain")->load());
        bp1->setBypassed(apvts.getRawParameterValue("bp1wBypass")->load() >= 0.5f);
        bd2->setGain(apvts.getRawParameterValue("gain")->load());
        bd2->setTone(apvts.getRawParameterValue("tone")->load());
        bd2->setLevel(apvts.getRawParameterValue("level")->load());
        bd2->setInputTrimDb(apvts.getRawParameterValue("inputTrim")->load());
        bd2->setWazaMode(static_cast<BossBD2::WazaMode>(juce::roundToInt(apvts.getRawParameterValue("wazaMode")->load())));
        bd2->setBypassed(apvts.getRawParameterValue("bypass")->load() >= 0.5f);
        px1->setModel(static_cast<BossPX1::Model>(juce::roundToInt(apvts.getRawParameterValue("px1_model")->load())));
        px1->setParam1(apvts.getRawParameterValue("px1_p1")->load());
        px1->setParam2(apvts.getRawParameterValue("px1_p2")->load());
        px1->setParam3(apvts.getRawParameterValue("px1_p3")->load());
        px1->setBypassed(apvts.getRawParameterValue("px1_bypass")->load() >= 0.5f);
        ce2->setMode(static_cast<BossCE2w::Mode>(juce::roundToInt(apvts.getRawParameterValue("ce2wMode")->load())));
        ce2->setRate(apvts.getRawParameterValue("ce2wRate")->load());
        ce2->setDepth(apvts.getRawParameterValue("ce2wDepth")->load());
        ce2->setBypassed(apvts.getRawParameterValue("ce2wBypass")->load() >= 0.5f);
        dc2->setVoicing(static_cast<BossDC2w::Voicing>(juce::roundToInt(apvts.getRawParameterValue("dc2w_mode")->load())));
        dc2->setButtonIndex(juce::roundToInt(apvts.getRawParameterValue("dc2w_button")->load()));
        dc2->setBypassed(apvts.getRawParameterValue("dc2w_bypass")->load() >= 0.5f);
        rt2->setMode(static_cast<BossRT2::Mode>(juce::roundToInt(apvts.getRawParameterValue("rt2_mode")->load())));
        rt2->setFastActive(apvts.getRawParameterValue("rt2_speed")->load() >= 0.5f);
        rt2->setLevel(apvts.getRawParameterValue("rt2_level")->load());
        rt2->setDrive(apvts.getRawParameterValue("rt2_drive")->load());
        rt2->setSlowSpeed(apvts.getRawParameterValue("rt2_slow")->load());
        rt2->setFastSpeed(apvts.getRawParameterValue("rt2_fast")->load());
        rt2->setBypassed(apvts.getRawParameterValue("rt2_bypass")->load() >= 0.5f);
        dm2->setMode(static_cast<BossDM2w::Mode>(juce::roundToInt(apvts.getRawParameterValue("dm2wMode")->load())));
        dm2->setRepeatRate(apvts.getRawParameterValue("dm2wRepeatRate")->load());
        dm2->setEcho(apvts.getRawParameterValue("dm2wEcho")->load());
        dm2->setIntensity(apvts.getRawParameterValue("dm2wIntensity")->load());
        dm2->setBypassed(apvts.getRawParameterValue("dm2wBypass")->load() >= 0.5f);
        rv6->setELevel(apvts.getRawParameterValue("rv6_e_level")->load());
        rv6->setTone(apvts.getRawParameterValue("rv6_tone")->load());
        rv6->setTime(apvts.getRawParameterValue("rv6_time")->load());
        rv6->setMode(static_cast<BossRV6::Mode>(juce::roundToInt(apvts.getRawParameterValue("rv6_mode")->load())));
        rv6->setBypassed(apvts.getRawParameterValue("rv6_bypass")->load() >= 0.5f);

        if (fIdx == 15)
        {
            const auto& catSlots = pm.getCurrentSlots();
            if (catSlots[7] != BossBD2Sim::PedalID::RV6
                || pm.findPedalSlot(BossBD2Sim::PedalID::DC2W) < 0
                || pm.findPedalSlot(BossBD2Sim::PedalID::MO2) < 0
                || pm.findPedalSlot(BossBD2Sim::PedalID::RT2) < 0
                || pm.findPedalSlot(BossBD2Sim::PedalID::XS1) >= 0)
            {
                std::cerr << "[FAIL] PresetManagerV2: Cathedral Hall Clean slot layout unexpected\n";
                return false;
            }
        }

        for (int b = 0; b < 4; ++b)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const float x = (b == 0 && i == 0)
                    ? 0.5f
                    : 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f
                                       * static_cast<float>(b * kBlockSize + i) / static_cast<float>(kSampleRate));
                testBuf.setSample(0, i, x);
                testBuf.setSample(1, i, x);
            }
            chain.process(testBuf);
            for (int i = 0; i < kBlockSize; ++i)
            {
                const float l = testBuf.getSample(0, i);
                const float r = testBuf.getSample(1, i);
                if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 16.0f || std::abs(r) > 16.0f)
                {
                    std::cerr << "[FAIL] PresetManagerV2: non-finite/unstable sample in preset " << fIdx << "\n";
                    return false;
                }
            }
        }
    }

    // 4. Dirty state, Revert, Init & v1 backwards compatibility
    pm.loadFactoryPreset(3, true); // Classic Blues
    if (pm.isDirty())
    {
        std::cerr << "[FAIL] PresetManagerV2: freshly loaded preset marked dirty\n";
        return false;
    }

    if (auto* routeP = apvts.getParameter("pedalRouting"))
        routeP->setValueNotifyingHost(routeP->convertTo0to1(5.0f));
    if (pm.isDirty())
    {
        std::cerr << "[FAIL] PresetManagerV2: changing pedalRouting spuriously dirtied preset\n";
        return false;
    }

    const float originalGain = apvts.getRawParameterValue("gain")->load();
    if (auto* gainP = apvts.getParameter("gain"))
        gainP->setValueNotifyingHost(gainP->convertTo0to1(0.91f));
    if (!pm.isDirty())
    {
        std::cerr << "[FAIL] PresetManagerV2: modifying gain did not mark preset dirty\n";
        return false;
    }

    pm.revertToSaved(true);
    if (pm.isDirty() || std::abs(apvts.getRawParameterValue("gain")->load() - originalGain) > 1e-4f)
    {
        std::cerr << "[FAIL] PresetManagerV2: revertToSaved failed\n";
        return false;
    }

    // Legacy v1 partial XML backwards-compatibility check
    juce::XmlElement v1Xml("PARAMETERS");
    auto* gElem = v1Xml.createNewChildElement("PARAM");
    gElem->setAttribute("id", "gain");
    gElem->setAttribute("value", 0.77);
    auto* bElem = v1Xml.createNewChildElement("PARAM");
    bElem->setAttribute("id", "bypass");
    bElem->setAttribute("value", 0.0);

    if (!pm.applyXmlState(v1Xml, true)
        || std::abs(apvts.getRawParameterValue("gain")->load() - 0.77f) > 1e-4f
        || apvts.getRawParameterValue("mo2_bypass")->load() < 0.5f
        || apvts.getRawParameterValue("rv6_bypass")->load() < 0.5f)
    {
        std::cerr << "[FAIL] PresetManagerV2: v1 XML backwards-compatibility check failed\n";
        return false;
    }

    pm.loadInitPreset(true);
    if (pm.isDirty() || pm.countActivePedals() != 0)
    {
        std::cerr << "[FAIL] PresetManagerV2: loadInitPreset check failed\n";
        return false;
    }

    std::cout << "[PASS] PresetManagerV2 (116-param round-trip, 26 factory presets, isolation, dirty/revert/init, v1 compat)\n";
    return true;
}

bool testModularBoardSprint21()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    using namespace BossBD2Sim::Presets;

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("BossWazaModularTest_" + juce::Uuid().toString());
    struct TempCleanup
    {
        juce::File dir;
        ~TempCleanup() { dir.deleteRecursively(); }
    } cleanup { tempDir };

    DummyAPVTSProcessor proc;
    auto& apvts = proc.apvts;
    PresetManager pm(apvts, tempDir);

    // a) Single-instance rule & slot swap without duplication
    const auto initialSlots = pm.getCurrentSlots();
    if (initialSlots != kDefaultModularSlots)
    {
        std::cerr << "[FAIL] ModularBoard: unexpected initial default slots\n";
        return false;
    }

    // Assign BD2W (currently at slot 3) to slot 0 (currently TU3W) -> must swap slot 0 and slot 3!
    pm.assignPedalToSlot(0, PedalID::BD2W);
    auto afterSwap = pm.getCurrentSlots();
    if (afterSwap[0] != PedalID::BD2W || afterSwap[3] != PedalID::TU3W)
    {
        std::cerr << "[FAIL] ModularBoard: single-instance swap failed\n";
        return false;
    }

    // Verify no duplicate non-Empty pedal IDs exist across all 8 slots
    {
        std::array<bool, static_cast<std::size_t>(PedalID::Count)> seen {};
        for (const auto id : afterSwap)
        {
            if (id != PedalID::Empty)
            {
                if (seen[static_cast<std::size_t>(id)])
                {
                    std::cerr << "[FAIL] ModularBoard: duplicate pedal detected after swap\n";
                    return false;
                }
                seen[static_cast<std::size_t>(id)] = true;
            }
        }
    }

    pm.removePedalFromSlot(0);
    if (pm.getCurrentSlots()[0] != PedalID::Empty || pm.findPedalSlot(PedalID::BD2W) != -1)
    {
        std::cerr << "[FAIL] ModularBoard: removePedalFromSlot failed\n";
        return false;
    }

    // Restore defaults for latency test
    pm.loadFactoryPreset(3, true); // Classic Blues (no XS-1)

    // b) Dynamic latency: < 16 samples without XS-1, >= 384 samples with XS-1 mounted, back to < 16 when removed
    ModularPedalboard board;
    board.prepare(kSampleRate, kBlockSize, 2);
    board.getBD2()->setOversamplingMode(BossBD2::OversamplingMode::Over4x);

    const int noXsLatency = board.getLatencySamples(pm.getCurrentSlots());
    if (noXsLatency >= 16)
    {
        std::cerr << "[FAIL] ModularBoard: expected latency < 16 without XS-1, got " << noXsLatency << "\n";
        return false;
    }

    pm.assignPedalToSlot(1, PedalID::XS1);
    const int withXsLatency = board.getLatencySamples(pm.getCurrentSlots());
    if (withXsLatency < 384)
    {
        std::cerr << "[FAIL] ModularBoard: expected latency >= 384 with XS-1 mounted, got " << withXsLatency << "\n";
        return false;
    }

    pm.assignPedalToSlot(1, PedalID::CP1X);
    const int restoredLatency = board.getLatencySamples(pm.getCurrentSlots());
    if (restoredLatency >= 16)
    {
        std::cerr << "[FAIL] ModularBoard: latency failed to drop after removing XS-1 (" << restoredLatency << ")\n";
        return false;
    }

    // c) Lock-free crossfade stability during continuous audio streaming across dynamic slot changes
    pm.loadFactoryPreset(2, true); // Boutique Edge (BP-1W + BD-2w active)
    auto slotsA = pm.getCurrentSlots();
    board.setInitialSlots(slotsA);
    board.getBP1w()->setBypassed(false);
    board.getBP1w()->setLevel(0.55f);
    board.getBP1w()->setGain(0.45f);
    board.getBD2()->setBypassed(false);
    board.getBD2()->setGain(0.45f);
    board.getBD2()->setTone(0.52f);
    board.getBD2()->setLevel(0.55f);
    board.getMO2()->setBypassed(false);
    board.getDC2w()->setBypassed(false);

    auto slotsB = slotsA;
    slotsB[0] = PedalID::Empty;
    slotsB[1] = PedalID::MO2;
    slotsB[6] = PedalID::DC2W;

    juce::AudioBuffer<float> streamBuf(2, kBlockSize);
    float prevL = 0.0f;
    float maxJumpDuringSwap = 0.0f;

    for (int block = 0; block < 12; ++block)
    {
        const auto& useSlots = (block >= 4) ? slotsB : slotsA;
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float x = 0.2f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f
                                            * static_cast<float>(block * kBlockSize + i) / static_cast<float>(kSampleRate));
            streamBuf.setSample(0, i, x);
            streamBuf.setSample(1, i, x);
        }

        board.process(streamBuf, useSlots);

        for (int i = 0; i < kBlockSize; ++i)
        {
            const float l = streamBuf.getSample(0, i);
            const float r = streamBuf.getSample(1, i);
            if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 8.0f || std::abs(r) > 8.0f)
            {
                std::cerr << "[FAIL] ModularBoard: non-finite/unstable sample during dynamic slot swap\n";
                return false;
            }
            if (block >= 4 && block <= 6)
                maxJumpDuringSwap = std::max(maxJumpDuringSwap, std::abs(l - prevL));
            prevL = l;
        }
    }

    if (maxJumpDuringSwap > 0.25f)
    {
        std::cerr << "[FAIL] ModularBoard: abrupt click during slot swap (maxJump=" << maxJumpDuringSwap << ")\n";
        return false;
    }

    // d) Presets schemaVersion="3" slot round-trip + schemaVersion="2" legacy XML fallback
    pm.loadInitPreset(true);
    pm.assignPedalToSlot(0, PedalID::MO2);
    pm.assignPedalToSlot(2, PedalID::XS1);
    pm.assignPedalToSlot(5, PedalID::DC2W);
    pm.removePedalFromSlot(7);
    const auto customSlots = pm.getCurrentSlots();

    if (!pm.saveUserPreset("ModularCustomV3"))
    {
        std::cerr << "[FAIL] ModularBoard: failed saving v3 preset\n";
        return false;
    }

    const juce::File v3File = pm.getCurrentPresetFile();
    pm.loadFactoryPreset(3, true); // overwrite with Classic Blues
    if (!pm.loadPresetFromFile(v3File, true) || pm.getCurrentSlots() != customSlots)
    {
        std::cerr << "[FAIL] ModularBoard: schemaVersion=3 failed restoring modular 8-slot layout\n";
        return false;
    }

    // Simulate schemaVersion="2" XML (no slot_0_id..slot_7_id children)
    juce::XmlElement v2Xml("PARAMETERS");
    v2Xml.setAttribute("schemaVersion", "2");
    v2Xml.setAttribute("presetName", "LegacyV2");
    v2Xml.setAttribute("category", "User Presets");
    v2Xml.setAttribute("isFactory", "false");
    auto* pGain = v2Xml.createNewChildElement("PARAM");
    pGain->setAttribute("id", "gain");
    pGain->setAttribute("value", 0.64);
    auto* pByp = v2Xml.createNewChildElement("PARAM");
    pByp->setAttribute("id", "bypass");
    pByp->setAttribute("value", 0.0);

    if (!pm.applyXmlState(v2Xml, true)
        || pm.getCurrentSlots() != kDefaultModularSlots
        || std::abs(apvts.getRawParameterValue("gain")->load() - 0.64f) > 1e-4f)
    {
        std::cerr << "[FAIL] ModularBoard: schemaVersion=2 fallback check failed\n";
        return false;
    }

    std::cout << "[PASS] ModularBoardSprint21 (noXsLat=" << noXsLatency
              << ", xs1Lat=" << withXsLatency
              << ", maxSwapDelta=" << maxJumpDuringSwap << ", v3+v2 compat)\n";
    return true;
}

bool testBossRV6Reverb()
{
    using namespace BossBD2Sim::DSP;

    BossRV6 rv6;
    rv6.prepare(kSampleRate, kBlockSize, 2);

    // 1. Latency = 0 and bit-transparent bypass
    if (rv6.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] BossRV6: expected 0 latency samples, got " << rv6.getLatencySamples() << "\n";
        return false;
    }

    rv6.setBypassed(true);
    rv6.reset();
    juce::AudioBuffer<float> bypBuf(2, kBlockSize);
    float maxBypDiff = 0.0f;
    for (int i = 0; i < kBlockSize; ++i)
    {
        const float x = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f
                                        * static_cast<float>(i) / static_cast<float>(kSampleRate));
        bypBuf.setSample(0, i, x);
        bypBuf.setSample(1, i, x);
    }
    juce::AudioBuffer<float> refBuf;
    refBuf.makeCopyOf(bypBuf);
    rv6.process(bypBuf);
    for (int i = 0; i < kBlockSize; ++i)
        maxBypDiff = std::max(maxBypDiff, std::abs(bypBuf.getSample(0, i) - refBuf.getSample(0, i)));

    if (maxBypDiff > 1e-6f)
    {
        std::cerr << "[FAIL] BossRV6: bypass was not transparent (maxDiff=" << maxBypDiff << ")\n";
        return false;
    }

    // 2. Stability across all 5 modes (including Shimmer with TIME = 1.0)
    rv6.setBypassed(false);
    for (int m = 0; m < 5; ++m)
    {
        rv6.setMode(static_cast<BossRV6::Mode>(m));
        rv6.setELevel(0.65f);
        rv6.setTone(m == 4 ? 0.85f : 0.60f);
        rv6.setTime(m == 4 ? 1.00f : 0.72f);
        rv6.reset();

        double tailEnergy = 0.0;
        juce::AudioBuffer<float> modeBuf(2, kBlockSize);
        for (int blk = 0; blk < 120; ++blk)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const int globalIdx = blk * kBlockSize + i;
                const float dry = (globalIdx < 4800)
                    ? 0.22f * std::sin(2.0f * std::numbers::pi_v<float> * 261.63f
                                       * static_cast<float>(globalIdx) / static_cast<float>(kSampleRate))
                    : 0.0f;
                modeBuf.setSample(0, i, dry);
                modeBuf.setSample(1, i, dry);
            }

            rv6.process(modeBuf);

            for (int i = 0; i < kBlockSize; ++i)
            {
                const float l = modeBuf.getSample(0, i);
                const float r = modeBuf.getSample(1, i);
                if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.5f || std::abs(r) > 2.5f)
                {
                    std::cerr << "[FAIL] BossRV6: instability/clipping in mode " << m << " at block " << blk << "\n";
                    return false;
                }
                if (blk >= 25 && blk < 60)
                    tailEnergy += static_cast<double>(l) * l + static_cast<double>(r) * r;
            }
        }

        const double tailRms = std::sqrt(tailEnergy / static_cast<double>(35 * kBlockSize * 2));
        if (tailRms < 1e-4)
        {
            std::cerr << "[FAIL] BossRV6: missing wet tail in mode " << m << " (rms=" << tailRms << ")\n";
            return false;
        }
    }

    // 3. Decay tail scaling: TIME=0.85 >> TIME=0.15
    auto measureDecayTailRms = [&](float timeSetting) -> double
    {
        rv6.setMode(BossRV6::Mode::Hall);
        rv6.setELevel(0.60f);
        rv6.setTone(0.55f);
        rv6.setTime(timeSetting);
        rv6.setBypassed(false);
        rv6.reset();

        double energy = 0.0;
        int count     = 0;
        juce::AudioBuffer<float> buf(2, kBlockSize);
        for (int blk = 0; blk < 150; ++blk)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const int idx = blk * kBlockSize + i;
                const float s = (idx < 2400)
                    ? 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f
                                       * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                    : 0.0f;
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            rv6.process(buf);

            if (blk >= 45 && blk < 140)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    energy += static_cast<double>(l) * l + static_cast<double>(r) * r;
                    count += 2;
                }
            }
        }
        return std::sqrt(energy / static_cast<double>(std::max(1, count)));
    };

    const double shortTailRms = measureDecayTailRms(0.15f);
    const double longTailRms  = measureDecayTailRms(0.85f);
    if (longTailRms <= shortTailRms * 3.0)
    {
        std::cerr << "[FAIL] BossRV6: decay tail did not scale with TIME (short=" << shortTailRms
                  << ", long=" << longTailRms << ")\n";
        return false;
    }

    // 4. Stereo decorrelation without mono phase cancellation on identical dual-mono input
    rv6.setMode(BossRV6::Mode::Hall);
    rv6.setELevel(0.65f);
    rv6.setTone(0.58f);
    rv6.setTime(0.60f);
    rv6.setBypassed(false);
    rv6.reset();

    double sumLSq   = 0.0;
    double sumRSq   = 0.0;
    double sumDiffSq = 0.0;
    double sumMonoSq = 0.0;
    int stereoCount  = 0;

    juce::AudioBuffer<float> stBuf(2, kBlockSize);
    for (int blk = 0; blk < 90; ++blk)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const int idx = blk * kBlockSize + i;
            const float x = (idx < 3600)
                ? 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 196.0f
                                   * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                : 0.0f;
            stBuf.setSample(0, i, x);
            stBuf.setSample(1, i, x);
        }
        rv6.process(stBuf);

        if (blk >= 12)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const double l = stBuf.getSample(0, i);
                const double r = stBuf.getSample(1, i);
                const double m = 0.5 * (l + r);
                sumLSq    += l * l;
                sumRSq    += r * r;
                sumDiffSq += (l - r) * (l - r);
                sumMonoSq += m * m;
                ++stereoCount;
            }
        }
    }

    const double avgChanRms = 0.5 * (std::sqrt(sumLSq / stereoCount) + std::sqrt(sumRSq / stereoCount));
    const double diffRms    = std::sqrt(sumDiffSq / stereoCount);
    const double monoRms    = std::sqrt(sumMonoSq / stereoCount);

    if (diffRms < 0.005 || monoRms <= 0.55 * avgChanRms)
    {
        std::cerr << "[FAIL] BossRV6: stereo decorrelation/mono sum check failed (diffRms=" << diffRms
                  << ", monoRms=" << monoRms << ", avgChan=" << avgChanRms << ")\n";
        return false;
    }

    std::cout << "[PASS] BossRV6Reverb (5 modes + Shimmer TIME=1.0 stable, shortTail=" << shortTailRms
              << ", longTail=" << longTailRms << ", stereoDiff=" << diffRms << ", monoRms=" << monoRms << ")\n";
    return true;
}

bool testAmpCabAndFxLoopSprint23()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    using namespace BossBD2Sim::Presets;

    // a) Stability of BossKatanaAmp (all 5 voicings) & RolandJC120Amp at extreme Gain/Master
    {
        BossKatanaAmp katana;
        katana.prepare(kSampleRate, kBlockSize, 2);

        for (int v = 0; v < BossKatanaAmp::kNumVoicings; ++v)
        {
            for (float gExt : { 0.0f, 1.0f })
            {
                AmpParams p;
                p.voicing  = v;
                p.gain     = gExt;
                p.bass     = 0.85f;
                p.mid      = 0.80f;
                p.treble   = 0.85f;
                p.presence = 1.0f;
                p.master   = 1.0f;
                katana.setParams(p);
                katana.reset();

                juce::AudioBuffer<float> buf(2, kBlockSize);
                for (int blk = 0; blk < 20; ++blk)
                {
                    for (int i = 0; i < kBlockSize; ++i)
                    {
                        const float s = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f
                                                         * static_cast<float>(blk * kBlockSize + i) / static_cast<float>(kSampleRate));
                        buf.setSample(0, i, s);
                        buf.setSample(1, i, s);
                    }
                    katana.processPreamp(buf);
                    katana.processPowerAmp(buf);

                    for (int i = 0; i < kBlockSize; ++i)
                    {
                        const float l = buf.getSample(0, i);
                        const float r = buf.getSample(1, i);
                        if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.0f || std::abs(r) > 2.0f)
                        {
                            std::cerr << "[FAIL] AmpCabSprint23: Katana instability in voicing " << v << "\n";
                            return false;
                        }
                    }
                }
            }
        }

        RolandJC120Amp jc120;
        jc120.prepare(kSampleRate, kBlockSize, 2);
        for (bool br : { false, true })
        {
            AmpParams p;
            p.bright = br;
            p.gain   = 1.0f;
            p.bass   = 0.85f;
            p.mid    = 0.75f;
            p.treble = 0.90f;
            p.master = 1.0f;
            jc120.setParams(p);
            jc120.reset();

            juce::AudioBuffer<float> buf(2, kBlockSize);
            for (int blk = 0; blk < 16; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float s = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f
                                                     * static_cast<float>(blk * kBlockSize + i) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, s);
                    buf.setSample(1, i, s);
                }
                jc120.processPreamp(buf);
                jc120.processPowerAmp(buf);

                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.0f || std::abs(r) > 2.0f)
                    {
                        std::cerr << "[FAIL] AmpCabSprint23: JC-120 instability\n";
                        return false;
                    }
                }
            }
        }
    }

    // b) CabProcessor: 0 latency, transparent bypass, and >8 kHz guitar speaker roll-off
    double cabRatio10kTo1k = 0.0;
    {
        CabProcessor cab;
        cab.prepare(kSampleRate, kBlockSize, 2);
        if (cab.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] AmpCabSprint23: CabProcessor latency must be 0\n";
            return false;
        }

        cab.setBypassed(true);
        cab.reset();
        juce::AudioBuffer<float> bypBuf(2, kBlockSize);
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float x = 0.3f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f
                                            * static_cast<float>(i) / static_cast<float>(kSampleRate));
            bypBuf.setSample(0, i, x);
            bypBuf.setSample(1, i, x);
        }
        juce::AudioBuffer<float> refBuf;
        refBuf.makeCopyOf(bypBuf);
        cab.process(bypBuf);
        for (int i = 0; i < kBlockSize; ++i)
        {
            if (std::abs(bypBuf.getSample(0, i) - refBuf.getSample(0, i)) > 1e-6f)
            {
                std::cerr << "[FAIL] AmpCabSprint23: CabProcessor bypass not transparent\n";
                return false;
            }
        }

        auto measureCabToneRms = [&](int modelIdx, float freqHz) -> double
        {
            cab.setModel(modelIdx);
            cab.setLowCut(20.0f);
            cab.setHighCut(16000.0f);
            cab.setBypassed(false);
            cab.reset();

            double energy = 0.0;
            int count     = 0;
            juce::AudioBuffer<float> b(2, kBlockSize);
            for (int blk = 0; blk < 16; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float x = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                                     * static_cast<float>(blk * kBlockSize + i) / static_cast<float>(kSampleRate));
                    b.setSample(0, i, x);
                    b.setSample(1, i, x);
                }
                cab.process(b);
                if (blk >= 4)
                {
                    for (int i = 0; i < kBlockSize; ++i)
                    {
                        const double y = b.getSample(0, i);
                        energy += y * y;
                        ++count;
                    }
                }
            }
            return std::sqrt(energy / static_cast<double>(std::max(1, count)));
        };

        // Guitar cabinets (0..2) must roll off >8 kHz; model 4 (Acoustic FRFR, builtIn index 3) preserves highs up to 16 kHz
        for (int m = 0; m < 3; ++m)
        {
            const double rms1k  = measureCabToneRms(m, 1000.0f);
            const double rms10k = measureCabToneRms(m, 10000.0f);
            if (rms1k < 0.05 || rms10k >= rms1k * 0.35)
            {
                std::cerr << "[FAIL] AmpCabSprint23: Cab model " << m
                          << " insufficient >8 kHz roll-off (1k=" << rms1k << ", 10k=" << rms10k << ")\n";
                return false;
            }
            if (m == 2)
                cabRatio10kTo1k = rms10k / rms1k;
        }
        const double frfr1k  = measureCabToneRms(CabProcessor::kFrfrModel, 1000.0f);
        const double frfr10k = measureCabToneRms(CabProcessor::kFrfrModel, 10000.0f);
        if (frfr1k < 0.05 || frfr10k <= frfr1k * 0.70)
        {
            std::cerr << "[FAIL] AmpCabSprint23: Acoustic FRFR model did not preserve 10 kHz highs (1k="
                      << frfr1k << ", 10k=" << frfr10k << ")\n";
            return false;
        }
    }

    // c) FX LOOP Off vs Row 2 measurable difference with high-gain amp + Row 2 reverb/chorus
    double fxLoopDiffRms = 0.0;
    {
        auto runBoardWithLoopMode = [&](int loopMode) -> std::vector<float>
        {
            ModularPedalboard board;
            board.prepare(kSampleRate, kBlockSize, 2);

            std::array<PedalID, kNumModularSlots> slots {{
                PedalID::Empty, PedalID::Empty, PedalID::Empty, PedalID::Empty,
                PedalID::CE2W,  PedalID::RV6,   PedalID::Empty, PedalID::Empty
            }};

            AmpCabSettings ac;
            ac.ampEnabled = true;
            ac.ampModel   = 0; // Boss Katana
            ac.voicing    = 4; // Brown high-gain
            ac.gain       = 0.85f;
            ac.master     = 0.65f;
            ac.cabEnabled = true;
            ac.cabModel   = 2; // 4x12 V30
            ac.fxLoopMode = loopMode;

            board.setAmpCabSettings(ac);
            board.setInitialSlots(slots);

            board.getCE2w()->setBypassed(false);
            board.getCE2w()->setRate(0.45f);
            board.getCE2w()->setDepth(0.75f);
            board.getRV6()->setBypassed(false);
            board.getRV6()->setMode(BossRV6::Mode::Hall);
            board.getRV6()->setELevel(0.60f);
            board.getRV6()->setTime(0.65f);

            std::vector<float> captured;
            captured.reserve(32 * kBlockSize);
            juce::AudioBuffer<float> buf(2, kBlockSize);

            for (int blk = 0; blk < 32; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = (idx < 4096)
                        ? 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f
                                           * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                        : 0.0f;
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                board.process(buf, slots);
                for (int i = 0; i < kBlockSize; ++i)
                    captured.push_back(buf.getSample(0, i));
            }
            return captured;
        };

        const auto outFront = runBoardWithLoopMode(0);
        const auto outLoop  = runBoardWithLoopMode(1);

        double diffSq = 0.0;
        for (std::size_t i = 0; i < outFront.size(); ++i)
        {
            const double d = static_cast<double>(outFront[i]) - static_cast<double>(outLoop[i]);
            diffSq += d * d;
        }
        fxLoopDiffRms = std::sqrt(diffSq / static_cast<double>(outFront.size()));
        if (fxLoopDiffRms < 0.01)
        {
            std::cerr << "[FAIL] AmpCabSprint23: FX LOOP Off vs Row 2 difference too small (" << fxLoopDiffRms << ")\n";
            return false;
        }
    }

    // d) schemaVersion="4" round-trip (incl. userIrPath) + clean fallback of v2/v3 presets (amp_enabled=false)
    {
        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("BossWazaAmpV4Test_" + juce::Uuid().toString());
        struct TempCleanup
        {
            juce::File dir;
            ~TempCleanup() { dir.deleteRecursively(); }
        } cleanup { tempDir };

        DummyAPVTSProcessor proc;
        auto& apvts = proc.apvts;
        BossBD2Sim::Presets::PresetManager pm(apvts, tempDir);

        pm.loadFactoryPreset(19, true); // Katana Crunch FX Loop
        pm.setUserIrPath("/tmp/custom_v30_ir.wav", false);

        if (apvts.getRawParameterValue("amp_enabled")->load() < 0.5f
            || apvts.getRawParameterValue("cab_enabled")->load() < 0.5f
            || juce::roundToInt(apvts.getRawParameterValue("fx_loop_mode")->load()) != 1)
        {
            std::cerr << "[FAIL] AmpCabSprint23: factory preset 19 (Katana Crunch FX Loop) state mismatch\n";
            return false;
        }

        if (!pm.saveUserPreset("V4AmpRig"))
        {
            std::cerr << "[FAIL] AmpCabSprint23: saveUserPreset V4AmpRig failed\n";
            return false;
        }
        const juce::File v4File = pm.getCurrentPresetFile();

        pm.loadInitPreset(true);
        pm.setUserIrPath({}, false);
        if (apvts.getRawParameterValue("amp_enabled")->load() >= 0.5f)
        {
            std::cerr << "[FAIL] AmpCabSprint23: Init preset should have amp_enabled=false\n";
            return false;
        }

        if (!pm.loadPresetFromFile(v4File, true)
            || apvts.getRawParameterValue("amp_enabled")->load() < 0.5f
            || juce::roundToInt(apvts.getRawParameterValue("fx_loop_mode")->load()) != 1
            || pm.getUserIrPath() != "/tmp/custom_v30_ir.wav")
        {
            std::cerr << "[FAIL] AmpCabSprint23: schemaVersion=4 round-trip failed\n";
            return false;
        }

        // Legacy v3 XML without amp_*/cab_* -> must fall back to amp_enabled=false, cab_enabled=false
        juce::XmlElement v3Xml("PARAMETERS");
        v3Xml.setAttribute("schemaVersion", "3");
        v3Xml.setAttribute("presetName", "LegacyV3");
        auto* pGain = v3Xml.createNewChildElement("PARAM");
        pGain->setAttribute("id", "gain");
        pGain->setAttribute("value", 0.58);

        if (!pm.applyXmlState(v3Xml, true)
            || apvts.getRawParameterValue("amp_enabled")->load() >= 0.5f
            || apvts.getRawParameterValue("cab_enabled")->load() >= 0.5f
            || juce::roundToInt(apvts.getRawParameterValue("fx_loop_mode")->load()) != 0)
        {
            std::cerr << "[FAIL] AmpCabSprint23: schemaVersion=3 fallback failed\n";
            return false;
        }
    }

    std::cout << "[PASS] AmpCabAndFxLoopSprint23 (Katana 6v + JC-120 stable, Cab 10k/1k=" << cabRatio10kTo1k
              << ", fxLoopDiff=" << fxLoopDiffRms << ", v4+v3 compat)\n";

    // e) BOSS Katana Artist Gen 3 (100W) specific features:
    //    - 6 Amp Types (0..5 incl. Acoustic) x VARIATION x BLOOM + CONTOUR measurable difference & zero NaN/Inf
    //    - POWER CONTROL: Standby (0) -> silence (< -90 dB); 0.5W (1) vs Max (3) stable
    //    - SOLO (soloOn + soloLevel + soloDelay) + internal EFFECTS + TONE SETTING
    {
        BossKatanaAmp katana;
        katana.prepare(kSampleRate, kBlockSize, 2);

        auto renderKatanaTrace = [&](const AmpParams& p) -> std::pair<std::vector<float>, double>
        {
            katana.setParams(p);
            katana.reset();

            std::vector<float> trace;
            trace.reserve(24 * kBlockSize);
            double sumSq = 0.0;
            int count    = 0;

            juce::AudioBuffer<float> buf(2, kBlockSize);
            for (int blk = 0; blk < 24; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.28f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f
                                                     * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                                  + 0.14f * std::sin(2.0f * std::numbers::pi_v<float> * 660.0f
                                                     * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                katana.processPreamp(buf);
                katana.processPowerAmp(buf);

                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.0f || std::abs(r) > 2.0f)
                        return { {}, -1.0 };
                    trace.push_back(l);
                    if (blk >= 6)
                    {
                        sumSq += static_cast<double>(l) * l;
                        ++count;
                    }
                }
            }
            const double rms = std::sqrt(sumSq / static_cast<double>(std::max(1, count)));
            return { std::move(trace), rms };
        };

        auto calcDiffRms = [](const std::vector<float>& a, const std::vector<float>& b) -> double
        {
            if (a.size() != b.size() || a.empty())
                return 0.0;
            double s = 0.0;
            for (std::size_t i = 0; i < a.size(); ++i)
            {
                const double d = static_cast<double>(a[i]) - static_cast<double>(b[i]);
                s += d * d;
            }
            return std::sqrt(s / static_cast<double>(a.size()));
        };

        // 1. All 6 Amp Types x VARIATION x BLOOM stability
        for (int v = 0; v < BossKatanaAmp::kNumVoicings; ++v)
        {
            for (bool var : { false, true })
            {
                for (bool blm : { false, true })
                {
                    AmpParams p;
                    p.voicing   = v;
                    p.variation = var;
                    p.bloom     = blm;
                    p.gain      = 0.65f;
                    p.volume    = 0.72f;
                    p.master    = 0.75f;
                    const auto [tr, rms] = renderKatanaTrace(p);
                    if (rms < 0.01)
                    {
                        std::cerr << "[FAIL] KatanaArtistGen3: voicing " << v << " (var=" << var
                                  << ", bloom=" << blm << ") unstable or silent (rms=" << rms << ")\n";
                        return false;
                    }
                }
            }
        }

        // 2. Measurable difference for VARIATION, BLOOM, and CONTOUR
        AmpParams baseP;
        baseP.voicing   = 2; // Crunch
        baseP.gain      = 0.62f;
        baseP.volume    = 0.70f;
        baseP.master    = 0.70f;
        const auto [baseTr, baseRms] = renderKatanaTrace(baseP);

        AmpParams varP = baseP;
        varP.variation = true;
        const auto [varTr, varRms] = renderKatanaTrace(varP);

        AmpParams bloomP = baseP;
        bloomP.bloom = true;
        const auto [bloomTr, bloomRms] = renderKatanaTrace(bloomP);

        AmpParams contourP = baseP;
        contourP.contour = 2; // Contour 2
        const auto [cntTr, cntRms] = renderKatanaTrace(contourP);

        const double diffVar     = calcDiffRms(baseTr, varTr);
        const double diffBloom   = calcDiffRms(baseTr, bloomTr);
        const double diffContour = calcDiffRms(baseTr, cntTr);

        if (diffVar < 0.005 || diffBloom < 0.005 || diffContour < 0.005)
        {
            std::cerr << "[FAIL] KatanaArtistGen3: VARIATION/BLOOM/CONTOUR difference too small ("
                      << diffVar << ", " << diffBloom << ", " << diffContour << ")\n";
            return false;
        }

        // 3. POWER CONTROL: Standby (0) -> silence (< -90 dB); 0.5W (1) vs Max (3) stable
        AmpParams standbyP = baseP;
        standbyP.powerControl = 0; // Standby
        const auto [stbyTr, stbyRms] = renderKatanaTrace(standbyP);
        if (stbyRms < 0.0 || stbyRms >= 3.16e-5) // -90 dB = 3.162e-5
        {
            std::cerr << "[FAIL] KatanaArtistGen3: POWER CONTROL Standby not silent (rms=" << stbyRms << ")\n";
            return false;
        }

        AmpParams halfWattP = baseP;
        halfWattP.powerControl = 1; // 0.5W
        const auto [hwTr, hwRms] = renderKatanaTrace(halfWattP);
        if (hwRms <= 0.01 || hwRms >= baseRms)
        {
            std::cerr << "[FAIL] KatanaArtistGen3: POWER CONTROL 0.5W level unexpected (0.5W=" << hwRms
                      << ", Max=" << baseRms << ")\n";
            return false;
        }

        // 4. SOLO boost + Solo Delay + Internal FX stability
        AmpParams soloP = baseP;
        soloP.gain        = 0.30f;
        soloP.volume      = 0.45f;
        soloP.master      = 0.55f;
        const auto [preSoloTr, preSoloRms] = renderKatanaTrace(soloP);

        soloP.soloOn      = true;
        soloP.soloLevel   = 0.85f;
        soloP.soloDelay   = 0.35f;
        const auto [postSoloTr, postSoloRms] = renderKatanaTrace(soloP);

        if (postSoloRms <= preSoloRms * 1.25)
        {
            std::cerr << "[FAIL] KatanaArtistGen3: SOLO boost did not increase RMS sufficiently ("
                      << postSoloRms << " vs " << preSoloRms << ")\n";
            return false;
        }

        std::cout << "[PASS] KatanaArtistGen3 (6 AmpTypes x Var/Bloom/Contour diff=" << diffVar << "/"
                  << diffBloom << "/" << diffContour << ", StandbyRMS=" << stbyRms
                  << ", SoloGain=" << (postSoloRms / preSoloRms) << "x)\n";
    }
    return true;
}

bool testAcousticPackSprint31()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    using namespace BossBD2Sim::Presets;

    // a) BossAC2: stability across 4 modes, 0 latency, transparent bypass, spectral difference (Jumbo vs Piezo & TOP)
    double ac2JumboVsPiezoRatio = 0.0;
    double ac2TopHighRatio      = 0.0;
    {
        BossAC2 ac2;
        ac2.prepare(kSampleRate, kBlockSize, 2);
        if (ac2.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] AcousticSprint31: BossAC2 latency must be 0\n";
            return false;
        }

        // Transparent bypass check
        ac2.setBypassed(true);
        ac2.reset();
        juce::AudioBuffer<float> bypBuf(2, kBlockSize);
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float x = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 330.0f
                                             * static_cast<float>(i) / static_cast<float>(kSampleRate));
            bypBuf.setSample(0, i, x);
            bypBuf.setSample(1, i, x);
        }
        juce::AudioBuffer<float> refBuf;
        refBuf.makeCopyOf(bypBuf);
        ac2.process(bypBuf);
        for (int i = 0; i < kBlockSize; ++i)
        {
            if (std::abs(bypBuf.getSample(0, i) - refBuf.getSample(0, i)) > 1e-6f)
            {
                std::cerr << "[FAIL] AcousticSprint31: BossAC2 bypass not transparent\n";
                return false;
            }
        }

        // Stability across all 4 modes + silence check
        for (int m = 0; m < 4; ++m)
        {
            ac2.setMode(static_cast<BossAC2::Mode>(m));
            ac2.setLevel(0.75f);
            ac2.setTop(0.70f);
            ac2.setBody(0.75f);
            ac2.setBypassed(false);
            ac2.reset();

            juce::AudioBuffer<float> zeroBuf(2, kBlockSize);
            zeroBuf.clear();
            ac2.process(zeroBuf);
            for (int i = 0; i < kBlockSize; ++i)
            {
                if (!std::isfinite(zeroBuf.getSample(0, i)) || std::abs(zeroBuf.getSample(0, i)) > 1e-6f)
                {
                    std::cerr << "[FAIL] AcousticSprint31: BossAC2 non-zero output on silence in mode " << m << "\n";
                    return false;
                }
            }

            ac2.reset();
            juce::AudioBuffer<float> buf(2, kBlockSize);
            for (int blk = 0; blk < 20; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.22f * std::sin(2.0f * std::numbers::pi_v<float> * 110.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                                  + 0.18f * std::sin(2.0f * std::numbers::pi_v<float> * 3300.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                ac2.process(buf);
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.0f || std::abs(r) > 2.0f)
                    {
                        std::cerr << "[FAIL] AcousticSprint31: BossAC2 unstable in mode " << m << "\n";
                        return false;
                    }
                }
            }
        }

        // Spectral comparison: Jumbo vs Piezo (100 Hz low-body vs 3.1 kHz piezo presence) & TOP 0.0 vs 1.0 at 5 kHz
        auto measureAc2FreqRms = [&](BossAC2::Mode mode, float topVal, float bodyVal, float freqHz) -> double
        {
            ac2.setMode(mode);
            ac2.setLevel(0.60f);
            ac2.setTop(topVal);
            ac2.setBody(bodyVal);
            ac2.setBypassed(false);
            ac2.reset();

            double sumSq = 0.0;
            int count    = 0;
            juce::AudioBuffer<float> b(2, kBlockSize);
            for (int blk = 0; blk < 16; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                                     * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    b.setSample(0, i, x);
                    b.setSample(1, i, x);
                }
                ac2.process(b);
                if (blk >= 4)
                {
                    for (int i = 0; i < kBlockSize; ++i)
                    {
                        const double y = b.getSample(0, i);
                        sumSq += y * y;
                        ++count;
                    }
                }
            }
            return std::sqrt(sumSq / static_cast<double>(std::max(1, count)));
        };

        const double jumboLow   = measureAc2FreqRms(BossAC2::Mode::Jumbo, 0.55f, 0.75f, 98.0f);
        const double piezoLow   = measureAc2FreqRms(BossAC2::Mode::Piezo, 0.55f, 0.75f, 98.0f);
        const double jumbo3k    = measureAc2FreqRms(BossAC2::Mode::Jumbo, 0.55f, 0.55f, 3100.0f);
        const double piezo3k    = measureAc2FreqRms(BossAC2::Mode::Piezo, 0.55f, 0.55f, 3100.0f);
        const double top0At5k   = measureAc2FreqRms(BossAC2::Mode::Standard, 0.0f, 0.55f, 5200.0f);
        const double top1At5k   = measureAc2FreqRms(BossAC2::Mode::Standard, 1.0f, 0.55f, 5200.0f);

        ac2JumboVsPiezoRatio = (jumboLow / std::max(1e-6, piezoLow));
        ac2TopHighRatio      = (top1At5k / std::max(1e-6, top0At5k));

        if (jumboLow <= piezoLow * 1.40 || piezo3k <= jumbo3k * 1.25 || top1At5k <= top0At5k * 2.0)
        {
            std::cerr << "[FAIL] AcousticSprint31: BossAC2 spectral shaping failed (jumboLow=" << jumboLow
                      << ", piezoLow=" << piezoLow << ", top0=" << top0At5k << ", top1=" << top1At5k << ")\n";
            return false;
        }
    }

    // b) BossAC22LXAmp: stability across all 5 Air Feel modes & real stereo spread in AB/Mid-Side vs Dry (no mono cancellation)
    double ac22AbSpread  = 0.0;
    double ac22MsSpread  = 0.0;
    double ac22MsMonoRms = 0.0;
    {
        BossAC22LXAmp ac22;
        ac22.prepare(kSampleRate, kBlockSize, 2);
        if (ac22.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] AcousticSprint31: BossAC22LXAmp latency must be 0\n";
            return false;
        }

        auto measureAirFeel = [&](int airMode) -> std::tuple<double, double, double>
        {
            AmpParams p;
            p.airFeel = airMode;
            p.gain    = 0.50f;
            p.volume  = 0.72f;
            p.bass    = 0.52f;
            p.mid     = 0.50f;
            p.treble  = 0.58f;
            p.master  = 0.70f;
            ac22.setParams(p);
            ac22.reset();

            double sumDiffSq = 0.0;
            double sumMonoSq = 0.0;
            double sumChanSq = 0.0;
            int count        = 0;

            juce::AudioBuffer<float> buf(2, kBlockSize);
            for (int blk = 0; blk < 24; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.22f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                                  + 0.16f * std::sin(2.0f * std::numbers::pi_v<float> * 1760.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                ac22.processPreamp(buf);
                ac22.processPowerAmp(buf);

                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.0f || std::abs(r) > 2.0f)
                        return { -1.0, -1.0, -1.0 };

                    if (blk >= 6)
                    {
                        const double dl = l;
                        const double dr = r;
                        const double dm = 0.5 * (dl + dr);
                        sumDiffSq += (dl - dr) * (dl - dr);
                        sumMonoSq += dm * dm;
                        sumChanSq += 0.5 * (dl * dl + dr * dr);
                        ++count;
                    }
                }
            }
            return {
                std::sqrt(sumDiffSq / std::max(1, count)),
                std::sqrt(sumMonoSq / std::max(1, count)),
                std::sqrt(sumChanSq / std::max(1, count))
            };
        };

        for (int af = 0; af < BossAC22LXAmp::kNumAirFeelModes; ++af)
        {
            const auto [diffRms, monoRms, chanRms] = measureAirFeel(af);
            if (diffRms < 0.0 || chanRms < 0.05 || monoRms < chanRms * 0.65)
            {
                std::cerr << "[FAIL] AcousticSprint31: BossAC22LXAmp AirFeel " << af
                          << " failed stability/mono check (diff=" << diffRms << ", mono=" << monoRms << ", chan=" << chanRms << ")\n";
                return false;
            }
            if (af == 0 && diffRms > 1e-6)
            {
                std::cerr << "[FAIL] AcousticSprint31: BossAC22LXAmp Dry mode should have 0 stereo difference\n";
                return false;
            }
            if (af == 2)
                ac22AbSpread = diffRms;
            if (af == 4)
            {
                ac22MsSpread  = diffRms;
                ac22MsMonoRms = monoRms;
            }
        }

        if (ac22AbSpread < 0.015 || ac22MsSpread < 0.015)
        {
            std::cerr << "[FAIL] AcousticSprint31: BossAC22LXAmp insufficient stereo spread (AB="
                      << ac22AbSpread << ", MS=" << ac22MsSpread << ")\n";
            return false;
        }
    }

    // c) BossAcousticSingerAmp: Anti-Feedback Notch attenuation at target freq & Acoustic Resonance stability
    double notchAttenRatio = 0.0;
    {
        BossAcousticSingerAmp singer;
        singer.prepare(kSampleRate, kBlockSize, 2);
        if (singer.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] AcousticSprint31: BossAcousticSingerAmp latency must be 0\n";
            return false;
        }

        const float targetNorm   = 0.45f;
        const double notchFreqHz = BossAcousticSingerAmp::mapAntiFeedbackFreqHz(targetNorm);

        auto measureSingerFreqRms = [&](float antiFbVal, float acResVal, double testFreqHz) -> double
        {
            AmpParams p;
            p.gain         = 0.45f;
            p.volume       = 0.70f;
            p.bass         = 0.50f;
            p.mid          = 0.50f;
            p.treble       = 0.50f;
            p.master       = 0.70f;
            p.acResonance  = acResVal;
            p.antiFeedback = antiFbVal;
            singer.setParams(p);
            singer.reset();

            double sumSq = 0.0;
            int count    = 0;
            juce::AudioBuffer<float> buf(2, kBlockSize);
            for (int blk = 0; blk < 20; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>(testFreqHz)
                                                     * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                singer.processPreamp(buf);
                singer.processPowerAmp(buf);

                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.0f || std::abs(r) > 2.0f)
                        return -1.0;

                    if (blk >= 6)
                    {
                        sumSq += static_cast<double>(l) * l;
                        ++count;
                    }
                }
            }
            return std::sqrt(sumSq / static_cast<double>(std::max(1, count)));
        };

        const double rmsNotchOff = measureSingerFreqRms(0.0f,       0.65f, notchFreqHz);
        const double rmsNotchOn  = measureSingerFreqRms(targetNorm, 0.65f, notchFreqHz);
        const double rmsPassband = measureSingerFreqRms(targetNorm, 0.65f, notchFreqHz * 2.2);

        if (rmsNotchOff <= 0.05 || rmsNotchOn < 0.0 || rmsNotchOn >= rmsNotchOff * 0.25 || rmsPassband <= rmsNotchOn * 2.5)
        {
            std::cerr << "[FAIL] AcousticSprint31: Anti-Feedback Notch check failed at " << notchFreqHz
                      << " Hz (off=" << rmsNotchOff << ", on=" << rmsNotchOn << ", passband=" << rmsPassband << ")\n";
            return false;
        }
        notchAttenRatio = rmsNotchOn / rmsNotchOff;
    }

    // d) Full ModularPedalboard processing across all 4 new Acoustic Rigs factory presets (22..25)
    {
        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("BossWazaAcousticSprint31_" + juce::Uuid().toString());
        struct TempCleanup
        {
            juce::File dir;
            ~TempCleanup() { dir.deleteRecursively(); }
        } cleanup { tempDir };

        DummyAPVTSProcessor proc;
        auto& apvts = proc.apvts;
        BossBD2Sim::Presets::PresetManager pm(apvts, tempDir);

        ModularPedalboard board;
        board.prepare(kSampleRate, kBlockSize, 2);

        for (int pIdx = 22; pIdx < 26; ++pIdx)
        {
            if (!pm.loadFactoryPreset(pIdx, true))
            {
                std::cerr << "[FAIL] AcousticSprint31: failed to load acoustic preset " << pIdx << "\n";
                return false;
            }

            const auto slots = pm.getCurrentSlots();
            AmpCabSettings ac;
            ac.ampEnabled   = apvts.getRawParameterValue("amp_enabled")->load() >= 0.5f;
            ac.ampModel     = juce::roundToInt(apvts.getRawParameterValue("amp_model")->load());
            ac.gain         = apvts.getRawParameterValue("amp_gain")->load();
            ac.volume       = apvts.getRawParameterValue("amp_volume")->load();
            ac.bass         = apvts.getRawParameterValue("amp_bass")->load();
            ac.mid          = apvts.getRawParameterValue("amp_mid")->load();
            ac.treble       = apvts.getRawParameterValue("amp_treble")->load();
            ac.master       = apvts.getRawParameterValue("amp_master")->load();
            ac.airFeel      = juce::roundToInt(apvts.getRawParameterValue("amp_air_feel")->load());
            ac.acResonance  = apvts.getRawParameterValue("amp_ac_resonance")->load();
            ac.antiFeedback = apvts.getRawParameterValue("amp_anti_feedback")->load();
            ac.cabEnabled   = apvts.getRawParameterValue("cab_enabled")->load() >= 0.5f;
            ac.cabModel     = juce::roundToInt(apvts.getRawParameterValue("cab_model")->load());
            ac.lowCutHz     = apvts.getRawParameterValue("cab_low_cut")->load();
            ac.highCutHz    = apvts.getRawParameterValue("cab_high_cut")->load();
            ac.fxLoopMode   = juce::roundToInt(apvts.getRawParameterValue("fx_loop_mode")->load());

            board.setAmpCabSettings(ac);
            board.setInitialSlots(slots);
            board.getAC2()->setBypassed(apvts.getRawParameterValue("ac2_bypass")->load() >= 0.5f);
            board.getAC2()->setMode(static_cast<BossAC2::Mode>(juce::roundToInt(apvts.getRawParameterValue("ac2_mode")->load())));
            board.getAC2()->setLevel(apvts.getRawParameterValue("ac2_level")->load());
            board.getAC2()->setTop(apvts.getRawParameterValue("ac2_top")->load());
            board.getAC2()->setBody(apvts.getRawParameterValue("ac2_body")->load());

            juce::AudioBuffer<float> buf(2, kBlockSize);
            double sumSq = 0.0;
            for (int blk = 0; blk < 12; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 196.0f
                                                     * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                board.process(buf, slots);
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 4.0f || std::abs(r) > 4.0f)
                    {
                        std::cerr << "[FAIL] AcousticSprint31: unstable output in acoustic preset " << pIdx << "\n";
                        return false;
                    }
                    if (blk >= 4)
                        sumSq += 0.5 * (static_cast<double>(l) * l + static_cast<double>(r) * r);
                }
            }
            if (sumSq <= 1e-4)
            {
                std::cerr << "[FAIL] AcousticSprint31: silent output in acoustic preset " << pIdx << "\n";
                return false;
            }
        }

        // Round-trip save/load in PresetManager preserving AC-2 + Acoustic Amp parameters
        pm.loadFactoryPreset(22, true);
        if (!pm.saveUserPreset("Sprint31AcousticRT"))
        {
            std::cerr << "[FAIL] AcousticSprint31: failed to save user preset\n";
            return false;
        }
        pm.loadFactoryPreset(0, true);
        if (!pm.loadPresetByCombinedIndex(0, true)
            || juce::roundToInt(apvts.getRawParameterValue("amp_model")->load()) != 2
            || juce::roundToInt(apvts.getRawParameterValue("cab_model")->load()) != 4
            || apvts.getRawParameterValue("ac2_bypass")->load() >= 0.5f)
        {
            std::cerr << "[FAIL] AcousticSprint31: PresetManager round-trip mismatch\n";
            return false;
        }
    }

    std::cout << "[PASS] AcousticPackSprint31 (AC-2 Jumbo/Piezo=" << ac2JumboVsPiezoRatio
              << "x, TOP=" << ac2TopHighRatio << "x, AC-22LX AB/MS=" << ac22AbSpread << "/" << ac22MsSpread
              << ", MonoRMS=" << ac22MsMonoRms << ", SingerNotch=" << notchAttenRatio << ")\n";
    return true;
}

// ============================================================================
// 22. Sprint 3.2A: BassPackPartA (BC-1X, BB-1X, Katana-Bass & 1x15 / 4x10 Bass Cabs)
// ============================================================================
bool testBassPackPartA()
{
    using namespace BossBD2Sim::DSP;
    constexpr double kSampleRate = 48000.0;
    constexpr int kBlockSize     = 256;

    // a) BossBC1X: Multiband Bass Comp stability, 0 latency, GR meter response & 55 Hz fundamental clarity
    float bc1xPeakGr = 0.0f;
    {
        BossBC1X bc1x;
        bc1x.prepare(kSampleRate, kBlockSize, 2);
        if (bc1x.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] BassPackPartA: BossBC1X latency must be 0\n";
            return false;
        }

        bc1x.setLevel(0.55f);
        bc1x.setRelease(0.45f);
        bc1x.setRatio(0.65f);
        bc1x.setThreshold(0.70f);
        bc1x.setBypassed(false);

        juce::AudioBuffer<float> buf(2, kBlockSize);
        for (int blk = 0; blk < 20; ++blk)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const int idx = blk * kBlockSize + i;
                const float x = 0.35f * std::sin(2.0f * std::numbers::pi_v<float> * 55.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                              + 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * 440.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                buf.setSample(0, i, x);
                buf.setSample(1, i, x);
            }
            bc1x.process(buf);
            bc1xPeakGr = std::max(bc1xPeakGr, bc1x.getGainReductionDb());
            for (int i = 0; i < kBlockSize; ++i)
            {
                const float l = buf.getSample(0, i);
                const float r = buf.getSample(1, i);
                if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.5f || std::abs(r) > 2.5f)
                {
                    std::cerr << "[FAIL] BassPackPartA: BossBC1X unstable output\n";
                    return false;
                }
            }
        }
        if (bc1xPeakGr < 1.0f)
        {
            std::cerr << "[FAIL] BassPackPartA: BossBC1X expected positive gain reduction (got " << bc1xPeakGr << " dB)\n";
            return false;
        }
    }

    // b) BossBB1X: Multiband Bass Driver stability, 0 latency, phase-coherent BLEND & LOW/HIGH EQ
    double bb1xRms = 0.0;
    {
        BossBB1X bb1x;
        bb1x.prepare(kSampleRate, kBlockSize, 2);
        if (bb1x.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] BassPackPartA: BossBB1X latency must be 0\n";
            return false;
        }

        bb1x.setLevel(0.55f);
        bb1x.setBlend(0.55f);
        bb1x.setLow(0.62f);
        bb1x.setHigh(0.58f);
        bb1x.setDrive(0.60f);
        bb1x.setBypassed(false);

        double sumSq = 0.0;
        int count    = 0;
        juce::AudioBuffer<float> buf(2, kBlockSize);
        for (int blk = 0; blk < 20; ++blk)
        {
            for (int i = 0; i < kBlockSize; ++i)
            {
                const int idx = blk * kBlockSize + i;
                const float x = 0.30f * std::sin(2.0f * std::numbers::pi_v<float> * 55.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate))
                              + 0.15f * std::sin(2.0f * std::numbers::pi_v<float> * 220.0f * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                buf.setSample(0, i, x);
                buf.setSample(1, i, x);
            }
            bb1x.process(buf);
            for (int i = 0; i < kBlockSize; ++i)
            {
                const float l = buf.getSample(0, i);
                const float r = buf.getSample(1, i);
                if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.5f || std::abs(r) > 2.5f)
                {
                    std::cerr << "[FAIL] BassPackPartA: BossBB1X unstable output\n";
                    return false;
                }
                if (blk >= 6)
                {
                    sumSq += static_cast<double>(l) * l;
                    ++count;
                }
            }
        }
        bb1xRms = std::sqrt(sumSq / std::max(1, count));
        if (bb1xRms < 0.12)
        {
            std::cerr << "[FAIL] BassPackPartA: BossBB1X phase cancellation or low output (rms=" << bb1xRms << ")\n";
            return false;
        }
    }

    // c) BossKatanaBassAmp across all 3 Types (Vintage, Flat, Modern) & 4 Shapes
    {
        BossKatanaBassAmp kbass;
        kbass.prepare(kSampleRate, kBlockSize, 2);
        if (kbass.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] BassPackPartA: BossKatanaBassAmp latency must be 0\n";
            return false;
        }

        for (int t = 0; t < BossKatanaBassAmp::kNumBassTypes; ++t)
        {
            for (int sh = 0; sh < BossKatanaBassAmp::kNumBassShapes; ++sh)
            {
                AmpParams p;
                p.bassType  = t;
                p.bassShape = sh;
                p.bassBlend = 0.25f;
                p.bassHiMid = 0.55f;
                p.gain      = 0.50f;
                p.volume    = 0.70f;
                p.bass      = 0.55f;
                p.mid       = 0.50f;
                p.treble    = 0.55f;
                p.master    = 0.70f;
                kbass.setParams(p);
                kbass.reset();

                juce::AudioBuffer<float> buf(2, kBlockSize);
                double sumSq = 0.0;
                for (int blk = 0; blk < 12; ++blk)
                {
                    for (int i = 0; i < kBlockSize; ++i)
                    {
                        const int idx = blk * kBlockSize + i;
                        const float x = 0.28f * std::sin(2.0f * std::numbers::pi_v<float> * 55.0f
                                                         * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                        buf.setSample(0, i, x);
                        buf.setSample(1, i, x);
                    }
                    kbass.processPreamp(buf);
                    kbass.processPowerAmp(buf);
                    for (int i = 0; i < kBlockSize; ++i)
                    {
                        const float l = buf.getSample(0, i);
                        const float r = buf.getSample(1, i);
                        if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.5f || std::abs(r) > 2.5f)
                        {
                            std::cerr << "[FAIL] BassPackPartA: BossKatanaBassAmp unstable (type=" << t << ", shape=" << sh << ")\n";
                            return false;
                        }
                        if (blk >= 4)
                            sumSq += static_cast<double>(l) * l;
                    }
                }
                if (sumSq < 1e-3)
                {
                    std::cerr << "[FAIL] BassPackPartA: BossKatanaBassAmp silent (type=" << t << ", shape=" << sh << ")\n";
                    return false;
                }
            }
        }
    }

    // d) 55 Hz A1 Bass Fundamental preservation through 1x15 Vintage Bass (5) & 4x10 Modern Bass (6) with Low Cut = 35 Hz
    double cab1x15Rms55 = 0.0;
    double cab4x10Rms55 = 0.0;
    {
        CabProcessor cab;
        cab.prepare(kSampleRate, kBlockSize, 2);
        cab.setBypassed(false);
        cab.setLowCut(35.0f);
        cab.setHighCut(11000.0f);

        auto measureCab55Hz = [&](int cabModelIdx) -> double
        {
            cab.setModel(cabModelIdx);
            cab.reset();

            double inSq  = 0.0;
            double outSq = 0.0;
            juce::AudioBuffer<float> buf(2, kBlockSize);
            for (int blk = 0; blk < 20; ++blk)
            {
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const int idx = blk * kBlockSize + i;
                    const float x = 0.35f * std::sin(2.0f * std::numbers::pi_v<float> * 55.0f
                                                     * static_cast<float>(idx) / static_cast<float>(kSampleRate));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                    if (blk >= 6)
                        inSq += static_cast<double>(x) * x;
                }
                cab.process(buf);
                for (int i = 0; i < kBlockSize; ++i)
                {
                    const float y = buf.getSample(0, i);
                    if (!std::isfinite(y) || std::abs(y) > 2.5f)
                        return -1.0;
                    if (blk >= 6)
                        outSq += static_cast<double>(y) * y;
                }
            }
            return std::sqrt(outSq / std::max(1e-9, inSq));
        };

        cab1x15Rms55 = measureCab55Hz(CabProcessor::kBass1x15Model);
        cab4x10Rms55 = measureCab55Hz(CabProcessor::kBass4x10Model);

        if (cab1x15Rms55 < 0.70 || cab4x10Rms55 < 0.65)
        {
            std::cerr << "[FAIL] BassPackPartA: 55 Hz fundamental attenuated in bass cabs (1x15="
                      << cab1x15Rms55 << ", 4x10=" << cab4x10Rms55 << ")\n";
            return false;
        }
    }

    std::cout << "[PASS] BassPackPartA (BC-1X GR=" << bc1xPeakGr << " dB, BB-1X RMS=" << bb1xRms
              << ", 55Hz Gain 1x15=" << cab1x15Rms55 << "x, 4x10=" << cab4x10Rms55 << "x)\n";
    return true;
}

// ============================================================================
// 23. Sprint 3.2B: BassPackPartB (OC-2, CEB-3, GEB-7 & Bass Rigs Round-Trip)
// ============================================================================
bool testBassPackPartB()
{
    using namespace BossBD2Sim::DSP;
    constexpr double sr = 48000.0;
    constexpr int bs    = 256;

    // a) OC-2: generates 55 Hz sub-octave energy from a 110 Hz input
    double oc2SubPowerRatio = 0.0;
    {
        BossOC2 oc2;
        oc2.prepare(sr, bs, 2);
        if (oc2.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] BassPackPartB: OC-2 latency must be 0\n";
            return false;
        }
        oc2.setDirectLevel(0.0f);
        oc2.setOct1Level(1.0f);
        oc2.setOct2Level(0.0f);
        oc2.setBypassed(false);

        std::vector<float> captured;
        captured.reserve(4096);
        juce::AudioBuffer<float> buf(2, bs);
        for (int blk = 0; blk < 24; ++blk)
        {
            for (int i = 0; i < bs; ++i)
            {
                const int idx = blk * bs + i;
                const float x = 0.45f * std::sin(2.0f * std::numbers::pi_v<float> * 110.0f
                                                 * static_cast<float>(idx) / static_cast<float>(sr));
                buf.setSample(0, i, x);
                buf.setSample(1, i, x);
            }
            oc2.process(buf);
            for (int i = 0; i < bs; ++i)
            {
                const float y = buf.getSample(0, i);
                if (!std::isfinite(y) || std::abs(y) > 2.5f)
                {
                    std::cerr << "[FAIL] BassPackPartB: OC-2 unstable output\n";
                    return false;
                }
                if (blk >= 8)
                    captured.push_back(y);
            }
        }

        const double p55  = measureGoertzelPower(captured, 0, static_cast<int>(captured.size()), 55.0, sr);
        const double p110 = measureGoertzelPower(captured, 0, static_cast<int>(captured.size()), 110.0, sr);
        oc2SubPowerRatio  = p55 / std::max(1e-9, p110);
        if (p55 < 10.0 || oc2SubPowerRatio < 1.5)
        {
            std::cerr << "[FAIL] BassPackPartB: OC-2 failed to generate 55 Hz from 110 Hz (p55="
                      << p55 << ", p110=" << p110 << ")\n";
            return false;
        }
    }

    // b) CEB-3: with LOW FILTER high (~500 Hz), 55 Hz stays mono (L == R) while 1.5 kHz spreads in stereo
    double ceb3LowDiff  = 0.0;
    double ceb3HighDiff = 0.0;
    {
        BossCEB3 ceb3;
        ceb3.prepare(sr, bs, 2);
        if (ceb3.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] BassPackPartB: CEB-3 latency must be 0\n";
            return false;
        }
        ceb3.setEffectLevel(0.85f);
        ceb3.setLowFilter(0.80f); // ~505 Hz crossover
        ceb3.setRate(0.55f);
        ceb3.setDepth(0.75f);
        ceb3.setBypassed(false);

        auto measureStereoDiffAt = [&](float freqHz) -> double
        {
            ceb3.reset();
            double sumDiffSq = 0.0;
            double sumMonoSq = 0.0;
            int count        = 0;
            juce::AudioBuffer<float> buf(2, bs);
            for (int blk = 0; blk < 24; ++blk)
            {
                for (int i = 0; i < bs; ++i)
                {
                    const int idx = blk * bs + i;
                    const float x = 0.35f * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                                     * static_cast<float>(idx) / static_cast<float>(sr));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                ceb3.process(buf);
                for (int i = 0; i < bs; ++i)
                {
                    const float l = buf.getSample(0, i);
                    const float r = buf.getSample(1, i);
                    if (!std::isfinite(l) || !std::isfinite(r) || std::abs(l) > 2.5f || std::abs(r) > 2.5f)
                        return -1.0;
                    if (blk >= 8)
                    {
                        const double dl = l;
                        const double dr = r;
                        sumDiffSq += (dl - dr) * (dl - dr);
                        sumMonoSq += 0.25 * (dl + dr) * (dl + dr);
                        ++count;
                    }
                }
            }
            if (sumMonoSq < 1e-6)
                return -1.0;
            return std::sqrt(sumDiffSq / std::max(1, count));
        };

        ceb3LowDiff  = measureStereoDiffAt(55.0f);
        ceb3HighDiff = measureStereoDiffAt(1500.0f);
        if (ceb3LowDiff < 0.0 || ceb3HighDiff < 0.0 || ceb3LowDiff > 0.015 || ceb3HighDiff < 0.04)
        {
            std::cerr << "[FAIL] BassPackPartB: CEB-3 crossover failed (lowDiff="
                      << ceb3LowDiff << ", highDiff=" << ceb3HighDiff << ")\n";
            return false;
        }
    }

    // c) GEB-7: double-precision boost/cut at 50 Hz and 4.5 kHz
    double geb7Boost50Ratio = 0.0;
    double geb7Cut45kRatio  = 0.0;
    {
        BossGEB7 geb7;
        geb7.prepare(sr, bs, 2);
        if (geb7.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] BassPackPartB: GEB-7 latency must be 0\n";
            return false;
        }
        geb7.setBypassed(false);
        geb7.setLevelNormalized(0.5f);

        auto measureEqRms = [&](int bandIdx, float normVal, float freqHz) -> double
        {
            for (int b = 0; b < BossGraphicEQ::kNumBands; ++b)
                geb7.setBandNormalized(b, (b == bandIdx) ? normVal : 0.5f);
            geb7.reset();

            double sumSq = 0.0;
            int count    = 0;
            juce::AudioBuffer<float> buf(2, bs);
            for (int blk = 0; blk < 20; ++blk)
            {
                for (int i = 0; i < bs; ++i)
                {
                    const int idx = blk * bs + i;
                    const float x = 0.20f * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                                     * static_cast<float>(idx) / static_cast<float>(sr));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                geb7.process(buf);
                for (int i = 0; i < bs; ++i)
                {
                    const float y = buf.getSample(0, i);
                    if (!std::isfinite(y))
                        return -1.0;
                    if (blk >= 6)
                    {
                        sumSq += static_cast<double>(y) * y;
                        ++count;
                    }
                }
            }
            return std::sqrt(sumSq / std::max(1, count));
        };

        const double flat50  = measureEqRms(0, 0.5f, 50.0f);
        const double boost50 = measureEqRms(0, 1.0f, 50.0f);
        const double flat45  = measureEqRms(5, 0.5f, 4500.0f);
        const double cut45   = measureEqRms(5, 0.0f, 4500.0f);

        geb7Boost50Ratio = boost50 / std::max(1e-6, flat50);
        geb7Cut45kRatio  = cut45 / std::max(1e-6, flat45);

        if (geb7Boost50Ratio < 2.2 || geb7Cut45kRatio > 0.30)
        {
            std::cerr << "[FAIL] BassPackPartB: GEB-7 EQ response out of range (50Hz boost="
                      << geb7Boost50Ratio << "x, 4.5k cut=" << geb7Cut45kRatio << "x)\n";
            return false;
        }
    }

    // d) PresetManager round-trip for Bass Rigs presets (26..29) with cab_low_cut == 35 Hz
    {
        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("BossWazaBassPackPartB_" + juce::Uuid().toString());
        struct TempCleanup
        {
            juce::File dir;
            ~TempCleanup() { dir.deleteRecursively(); }
        } cleanup { tempDir };

        DummyAPVTSProcessor proc;
        auto& apvts = proc.apvts;
        BossBD2Sim::Presets::PresetManager pm(apvts, tempDir);

        for (int pIdx = 26; pIdx < 30; ++pIdx)
        {
            if (!pm.loadFactoryPreset(pIdx, true)
                || juce::roundToInt(apvts.getRawParameterValue("amp_model")->load()) != 4
                || std::abs(apvts.getRawParameterValue("cab_low_cut")->load() - 35.0f) > 0.5f)
            {
                std::cerr << "[FAIL] BassPackPartB: Bass Rigs preset " << pIdx << " mismatch\n";
                return false;
            }
        }

        pm.loadFactoryPreset(28, true); // Analog Sub-Synth (OC-2)
        if (!pm.saveUserPreset("BassPackRT"))
        {
            std::cerr << "[FAIL] BassPackPartB: failed to save user preset\n";
            return false;
        }
        pm.loadFactoryPreset(0, true);
        if (!pm.loadPresetByCombinedIndex(0, true)
            || apvts.getRawParameterValue("oc2_bypass")->load() >= 0.5f
            || juce::roundToInt(apvts.getRawParameterValue("amp_model")->load()) != 4)
        {
            std::cerr << "[FAIL] BassPackPartB: PresetManager round-trip failed\n";
            return false;
        }
    }

    std::cout << "[PASS] BassPackPartB (OC-2 55Hz/110Hz=" << oc2SubPowerRatio
              << "x, CEB-3 lowDiff=" << ceb3LowDiff << "/highDiff=" << ceb3HighDiff
              << ", GEB-7 50HzBoost=" << geb7Boost50Ratio << "x/4.5kCut=" << geb7Cut45kRatio << "x)\n";
    return true;
}

bool testStudioUtilitiesSprint33()
{
    using namespace BossBD2Sim::DSP;
    constexpr double sr = 48000.0;
    constexpr int bs    = 512;

    // ---- NS-1X ----
    auto runNs1x = [&](BossNS1X& ns, float keyAmp, float mainAmp, int blocks, const juce::AudioBuffer<float>* key) -> double
    {
        ns.setExternalKey(key);
        ns.reset();
        double peak = 0.0;
        juce::AudioBuffer<float> buf(2, bs);
        for (int blk = 0; blk < blocks; ++blk)
        {
            for (int i = 0; i < bs; ++i)
            {
                const int idx = blk * bs + i;
                const float x = mainAmp * std::sin(2.0f * std::numbers::pi_v<float> * 1000.0f
                                                   * static_cast<float>(idx) / static_cast<float>(sr));
                buf.setSample(0, i, x);
                buf.setSample(1, i, x);
            }
            (void) keyAmp;
            ns.process(buf);
            if (blk >= blocks - 8)
                for (int i = 0; i < bs; ++i)
                {
                    const float y = buf.getSample(0, i);
                    if (!std::isfinite(y)) return -1.0;
                    peak = std::max(peak, static_cast<double>(std::abs(y)));
                }
        }
        return peak;
    };

    auto makeKey = [&](float amp)
    {
        juce::AudioBuffer<float> k(2, bs);
        for (int i = 0; i < bs; ++i)
        {
            const float x = amp * std::sin(2.0f * std::numbers::pi_v<float> * 1000.0f
                                           * static_cast<float>(i) / static_cast<float>(sr));
            k.setSample(0, i, x);
            k.setSample(1, i, x);
        }
        return k;
    };

    double redDb = 0.0, gateDb = 0.0, muteDb = 0.0;
    {
        BossNS1X ns;
        ns.prepare(sr, bs, 2);
        if (ns.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: NS-1X latency must be 0\n";
            return false;
        }
        ns.setBypassed(false);
        ns.setThresholdDb(-45.0f);
        ns.setDecayMs(60.0f);
        ns.setDampDb(-30.0f);
        ns.setKeySource(0);

        const float quiet = 0.002f; // ~-54 dBFS
        ns.setMode(0);
        const double rPeak = runNs1x(ns, 0.0f, quiet, 120, nullptr);
        redDb = 20.0 * std::log10(std::max(1e-12, rPeak / quiet));
        const double loud = runNs1x(ns, 0.0f, 0.3f, 60, nullptr);
        if (redDb > -24.0 || redDb < -36.0 || loud < 0.28)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: NS-1X Reduction mode (red=" << redDb << " dB, loud=" << loud << ")\n";
            return false;
        }
        if (ns.getReductionDb() > 1.0f)
        {
            // loud pass: reduction readout must be ~0
            std::cerr << "[FAIL] StudioUtilitiesSprint33: NS-1X reduction meter stuck\n";
            return false;
        }

        ns.setMode(1);
        const double gPeak = runNs1x(ns, 0.0f, quiet, 120, nullptr);
        gateDb = 20.0 * std::log10(std::max(1e-12, gPeak / quiet));
        if (gateDb > -55.0)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: NS-1X Gate mode (" << gateDb << " dB)\n";
            return false;
        }

        ns.setMode(2);
        const double mPeak = runNs1x(ns, 0.0f, quiet, 200, nullptr);
        muteDb = 20.0 * std::log10(std::max(1e-12, mPeak));
        if (muteDb > -90.0)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: NS-1X Mute mode (" << muteDb << " dBFS)\n";
            return false;
        }

        // 4CM: key from external pre-board buffer
        ns.setMode(1);
        ns.setKeySource(1);
        const auto loudKey  = makeKey(0.3f);
        const auto quietKey = makeKey(0.002f);
        const double openByKey   = runNs1x(ns, 0.0f, quiet, 120, &loudKey);  // quiet main, loud key -> open
        const double closedByKey = runNs1x(ns, 0.0f, 0.3f, 120, &quietKey);  // loud main, quiet key -> closed
        if (openByKey < quiet * 0.9 || closedByKey > 0.3 * 0.05)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: NS-1X 4CM key (open=" << openByKey << ", closed=" << closedByKey << ")\n";
            return false;
        }
    }

    // ---- GE-7 ----
    double ge7Boost100 = 0.0, ge7Cut800 = 0.0, ge7Boost6400 = 0.0, ge7FlatErr = 0.0;
    {
        BossGE7 ge7;
        ge7.prepare(sr, bs, 2);
        if (ge7.getLatencySamples() != 0)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: GE-7 latency must be 0\n";
            return false;
        }
        ge7.setBypassed(false);
        ge7.setLevelNormalized(0.5f);

        auto measure = [&](int bandIdx, float norm, float freqHz) -> double
        {
            for (int b = 0; b < BossGraphicEQ::kNumBands; ++b)
                ge7.setBandNormalized(b, (b == bandIdx) ? norm : 0.5f);
            ge7.reset();
            double sumSq = 0.0;
            int count    = 0;
            juce::AudioBuffer<float> buf(2, bs);
            for (int blk = 0; blk < 20; ++blk)
            {
                for (int i = 0; i < bs; ++i)
                {
                    const int idx = blk * bs + i;
                    const float x = 0.20f * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                                     * static_cast<float>(idx) / static_cast<float>(sr));
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                ge7.process(buf);
                for (int i = 0; i < bs; ++i)
                {
                    const float y = buf.getSample(0, i);
                    if (!std::isfinite(y)) return -1.0;
                    if (blk >= 6) { sumSq += static_cast<double>(y) * y; ++count; }
                }
            }
            return std::sqrt(sumSq / std::max(1, count));
        };

        const double inRms = 0.20 / std::sqrt(2.0);
        const double flat100 = measure(0, 0.5f, 100.0f);
        const double flat800 = measure(3, 0.5f, 800.0f);
        const double flat6k4 = measure(6, 0.5f, 6400.0f);
        ge7FlatErr = std::max({ std::abs(20.0 * std::log10(flat100 / inRms)),
                                std::abs(20.0 * std::log10(flat800 / inRms)),
                                std::abs(20.0 * std::log10(flat6k4 / inRms)) });
        ge7Boost100  = measure(0, 1.0f, 100.0f) / std::max(1e-6, flat100);
        ge7Cut800    = measure(3, 0.0f, 800.0f) / std::max(1e-6, flat800);
        ge7Boost6400 = measure(6, 1.0f, 6400.0f) / std::max(1e-6, flat6k4);

        if (ge7FlatErr > 0.5 || ge7Boost100 < 2.0 || ge7Cut800 > 0.5 || ge7Boost6400 < 2.0)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: GE-7 (flatErr=" << ge7FlatErr << " dB, 100Hz boost=" << ge7Boost100
                      << "x, 800Hz cut=" << ge7Cut800 << "x, 6.4k boost=" << ge7Boost6400 << "x)\n";
            return false;
        }
    }

    // ---- Presets round-trip ----
    {
        const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                       .getChildFile("BossWazaStudioUtils_" + juce::Uuid().toString());
        struct TempCleanup
        {
            juce::File dir;
            ~TempCleanup() { dir.deleteRecursively(); }
        } cleanup { tempDir };

        DummyAPVTSProcessor proc;
        auto& apvts = proc.apvts;
        BossBD2Sim::Presets::PresetManager pm(apvts, tempDir);

        if (pm.getNumFactoryPresets() <= BossBD2Sim::Presets::PresetManager::kNumCoreFactoryPresets)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: song presets missing from the factory list\n";
            return false;
        }
        if (!pm.loadFactoryPreset(30, true)
            || juce::roundToInt(apvts.getRawParameterValue("slot_0_id")->load()) != static_cast<int>(BossBD2Sim::PedalID::NS1X)
            || apvts.getRawParameterValue("ns1x_bypass")->load() >= 0.5f
            || juce::roundToInt(apvts.getRawParameterValue("ns1x_mode")->load()) != 1
            || apvts.getRawParameterValue("ge7_bypass")->load() >= 0.5f)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: preset 30 mismatch\n";
            return false;
        }
        if (!pm.loadFactoryPreset(31, true) || apvts.getRawParameterValue("ge7_b800")->load() < 0.7f)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: preset 31 mismatch\n";
            return false;
        }
        if (!pm.loadFactoryPreset(32, true)
            || juce::roundToInt(apvts.getRawParameterValue("ns1x_mode")->load()) != 0
            || std::abs(apvts.getRawParameterValue("ns1x_threshold")->load() + 62.0f) > 0.2f)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: preset 32 mismatch\n";
            return false;
        }
        pm.loadFactoryPreset(30, true);
        if (!pm.saveUserPreset("StudioUtilsRT"))
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: failed to save user preset\n";
            return false;
        }
        pm.loadFactoryPreset(0, true);
        if (!pm.loadPresetByCombinedIndex(0, true)
            || apvts.getRawParameterValue("ns1x_bypass")->load() >= 0.5f
            || std::abs(apvts.getRawParameterValue("ns1x_threshold")->load() + 48.0f) > 0.2f
            || std::abs(apvts.getRawParameterValue("ge7_b800")->load() - 0.58f) > 0.01f)
        {
            std::cerr << "[FAIL] StudioUtilitiesSprint33: PresetManager round-trip failed\n";
            return false;
        }
    }

    std::cout << "[PASS] StudioUtilitiesSprint33 (NS-1X red=" << redDb << "dB gate=" << gateDb << "dB mute=" << muteDb
              << "dBFS, GE-7 flatErr=" << ge7FlatErr << "dB 100Hz+=" << ge7Boost100 << "x 800Hz-=" << ge7Cut800
              << "x 6.4k+=" << ge7Boost6400 << "x)\n";
    return true;
}

bool testBossIR2AmpAndCab()
{
    BossBD2Sim::DSP::BossIR2 ir2;
    ir2.prepare(48000.0, 256, 2);
    ir2.setBypassed(false);
    ir2.setLevel(0.60f);
    ir2.setGain(0.55f);
    ir2.setAmbience(0.30f);

    if (ir2.getLatencySamples() != 0)
    {
        std::cerr << "[FAIL] BossIR2: expected 0 latency\n";
        return false;
    }

    auto runType = [&](BossBD2Sim::DSP::BossIR2::Type t, bool chB, float amplitude) -> float
    {
        ir2.reset();
        ir2.setType(t);
        ir2.setChannelB(chB);
        double sumSq = 0.0;
        juce::AudioBuffer<float> buf(2, 256);
        for (int blk = 0; blk < 16; ++blk)
        {
            for (int i = 0; i < 256; ++i)
            {
                const int n = blk * 256 + i;
                const float s = amplitude * std::sin(2.0f * 3.14159265f * 220.0f * static_cast<float>(n) / 48000.0f);
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
            }
            ir2.process(buf);
            for (int i = 0; i < 256; ++i)
            {
                const float v = buf.getSample(0, i);
                if (!std::isfinite(v))
                    return -1.0f;
                if (blk >= 8)
                    sumSq += static_cast<double>(v) * static_cast<double>(v);
            }
        }
        return static_cast<float>(std::sqrt(sumSq / (8.0 * 256.0)));
    };

    const float rmsCleanA = runType(BossBD2Sim::DSP::BossIR2::Type::Clean, false, 0.25f);
    const float rmsRfierA = runType(BossBD2Sim::DSP::BossIR2::Type::Rfier, false, 0.25f);
    const float rmsRfierB = runType(BossBD2Sim::DSP::BossIR2::Type::Rfier, true, 0.25f);
    // Channel B has more drive but not more volume, so it must hold a quiet note up better than channel A.
    const float sustainA = runType(BossBD2Sim::DSP::BossIR2::Type::Rfier, false, 0.0025f) / rmsRfierA;
    const float sustainB = runType(BossBD2Sim::DSP::BossIR2::Type::Rfier, true, 0.0025f) / rmsRfierB;
    if (rmsCleanA <= 0.01f || rmsRfierA <= 0.01f || rmsRfierB <= 0.01f || sustainB <= sustainA * 1.05f)
    {
        std::cerr << "[FAIL] BossIR2: unexpected RMS cleanA=" << rmsCleanA << " rfierA=" << rmsRfierA << " rfierB=" << rmsRfierB << " sustainA=" << sustainA << " sustainB=" << sustainB << "\n";
        return false;
    }

    std::cout << "[PASS] BossIR2AmpAndCab (cleanA=" << rmsCleanA << " rfierA=" << rmsRfierA << " rfierB=" << rmsRfierB << ")\n";
    return true;
}

} // namespace

static bool testBossOverdriveTriplet()
{
    using namespace BossBD2Sim::DSP;
    bool ok = true;

    BossOD1  od1;
    BossSD1  sd1;
    BossSD1w sd1w;

    for (IPedalEffect* p : { static_cast<IPedalEffect*>(&od1),
                             static_cast<IPedalEffect*>(&sd1),
                             static_cast<IPedalEffect*>(&sd1w) })
    {
        p->prepare(kSampleRate, kBlockSize, 2);
        ok &= (p->getLatencySamples() == 0);
    }
    od1.setBypassed(false);
    sd1.setBypassed(false);
    sd1w.setBypassed(false);

    auto makeSine = [](float freqHz, float amp)
    {
        juce::AudioBuffer<float> buf(2, kBlockSize);
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float v = amp * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                           * static_cast<float>(i) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, v);
            buf.setSample(1, i, v);
        }
        return buf;
    };

    auto rms = [](const juce::AudioBuffer<float>& buf)
    {
        double sum = 0.0;
        const int n = buf.getNumSamples();
        for (int i = 0; i < n; ++i)
        {
            const float v = buf.getSample(0, i);
            if (!std::isfinite(v))
                return -1.0f;
            sum += static_cast<double>(v) * static_cast<double>(v);
        }
        return static_cast<float>(std::sqrt(sum / static_cast<double>(n)));
    };

    // 1. OD-1 overdrive produces finite, boosted signal with Drive > 0
    od1.setLevel(0.6f);
    od1.setDrive(0.8f);
    auto bOd1 = makeSine(440.0f, 0.25f);
    od1.process(bOd1);
    const float rOd1 = rms(bOd1);
    ok &= (rOd1 > 0.05f && rOd1 < 5.0f);

    // 2. SD-1 Tone sweep changes high-frequency energy
    sd1.setLevel(0.6f);
    sd1.setDrive(0.65f);
    sd1.setTone(0.05f);
    sd1.reset(); // skip the fade-in from bypass, which would let the dry sine into the measurement
    auto bSd1Dark = makeSine(3500.0f, 0.2f);
    sd1.process(bSd1Dark);
    const float rSd1Dark = rms(bSd1Dark);

    sd1.reset();
    sd1.setTone(0.95f);
    auto bSd1Bright = makeSine(3500.0f, 0.2f);
    sd1.process(bSd1Bright);
    const float rSd1Bright = rms(bSd1Bright);
    ok &= (rSd1Bright > rSd1Dark * 1.15f);

    // 3. SD-1W Standard vs Custom mode produces distinct voicing
    sd1w.setLevel(0.6f);
    sd1w.setDrive(0.6f);
    sd1w.setTone(0.5f);
    sd1w.setCustomMode(false);
    auto bStd = makeSine(160.0f, 0.2f);
    sd1w.process(bStd);

    sd1w.reset();
    sd1w.setCustomMode(true);
    auto bCust = makeSine(160.0f, 0.2f);
    sd1w.process(bCust);

    float diff = 0.0f;
    for (int i = 0; i < kBlockSize; ++i)
        diff = std::max(diff, std::abs(bStd.getSample(0, i) - bCust.getSample(0, i)));
    ok &= (diff > 0.005f);

    // 4. ModularPedalboard mounts OD1, SD1, SD1W
    ModularPedalboard board;
    board.prepare(kSampleRate, kBlockSize, 2);
    ok &= (board.getOD1() != nullptr && board.getSD1() != nullptr && board.getSD1w() != nullptr);

    std::cout << (ok ? "[PASS] " : "[FAIL] ")
              << "testBossOverdriveTriplet (od1Rms=" << rOd1
              << ", sd1Dark=" << rSd1Dark << ", sd1Bright=" << rSd1Bright
              << ", wazaDiff=" << diff << ")\n";
    return ok;
}

static bool testBossIR200DualIRAndBass()
{
    using namespace BossBD2Sim::DSP;
    bool ok = true;

    BossIR200 ir200;
    ir200.prepare(kSampleRate, kBlockSize, 2);
    ir200.setBypassed(false);
    ok &= (ir200.getLatencySamples() == 0);

    auto makeTone = [](float freqHz)
    {
        juce::AudioBuffer<float> buf(2, kBlockSize);
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float v = 0.25f * std::sin(2.0f * std::numbers::pi_v<float> * freqHz
                                             * static_cast<float>(i) / static_cast<float>(kSampleRate));
            buf.setSample(0, i, v);
            buf.setSample(1, i, v);
        }
        return buf;
    };

    auto rms = [](const juce::AudioBuffer<float>& buf)
    {
        double sum = 0.0;
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float v = buf.getSample(0, i);
            if (!std::isfinite(v))
                return -1.0f;
            sum += static_cast<double>(v) * static_cast<double>(v);
        }
        return static_cast<float>(std::sqrt(sum / static_cast<double>(buf.getNumSamples())));
    };

    // Guitar Amp (Brit Stack) + Dual IR (Celestion V30 + BOSS Natural) + Stereo Out Mode
    ir200.setAmpType(BossIR200::AmpType::BritishStack);
    ir200.setCabAModel(148);
    ir200.setCabBModel(0);
    ir200.setDualIrMix(0.5f);
    ir200.setCabOutModeStereo(true);
    ir200.setAmbienceType(BossIR200::AmbienceType::Hall);
    auto gtrBuf = makeTone(220.0f);
    ir200.process(gtrBuf);
    const float gtrRms = rms(gtrBuf);
    ok &= (gtrRms > 0.02f && gtrRms < 5.0f);

    // Bass Amp (Concert Bass) + Dual Bass IR (B215 WIDE + B810 A 81)
    ir200.reset();
    ir200.setAmpType(BossIR200::AmpType::ConcertBass);
    ir200.setCabAModel(108);
    ir200.setCabBModel(132);
    ir200.setCabOutModeStereo(false);
    auto bassBuf = makeTone(82.4f);
    ir200.process(bassBuf);
    const float bassRms = rms(bassBuf);
    ok &= (bassRms > 0.02f && bassRms < 5.0f);

    ModularPedalboard board;
    board.prepare(kSampleRate, kBlockSize, 2);
    ok &= (board.getIR200() != nullptr);

    std::cout << (ok ? "[PASS] " : "[FAIL] ")
              << "testBossIR200DualIRAndBass (gtrRms=" << gtrRms << ", bassRms=" << bassRms << ")\n";
    return ok;
}

// ---------------------------------------------------------------------------------------------
// Host robustness: every pedal, un-bypassed, at common session rates and irregular block sizes.
// Real hosts call processBlock with blocks smaller than prepareToPlay() announced, of varying size.
// ---------------------------------------------------------------------------------------------
static void unbypassAllPedals(BossBD2Sim::DSP::ModularPedalboard& b)
{
    b.getTU3w()->setBypassed(false);  b.getXS1()->setBypassed(false);  b.getCP1X()->setBypassed(false);
    b.getMO2()->setBypassed(false);   b.getBP1w()->setBypassed(false); b.getBD2()->setBypassed(false);
    b.getPX1()->setBypassed(false);   b.getCE2w()->setBypassed(false); b.getDC2w()->setBypassed(false);
    b.getRT2()->setBypassed(false);   b.getDM2w()->setBypassed(false); b.getRV6()->setBypassed(false);
    b.getAC2()->setBypassed(false);   b.getBC1X()->setBypassed(false); b.getBB1X()->setBypassed(false);
    b.getOC2()->setBypassed(false);   b.getGEB7()->setBypassed(false); b.getCEB3()->setBypassed(false);
    b.getNS1X()->setBypassed(false);  b.getGE7()->setBypassed(false);  b.getIR2()->setBypassed(false);
    b.getIR200()->setBypassed(false); b.getOD1()->setBypassed(false);  b.getSD1()->setBypassed(false);
    b.getSD1w()->setBypassed(false);
    for (int e = 0; e < BossBD2Sim::kNumExtraPedals; ++e)
        b.getExtraPedal(e)->setBypassed(false);
}

static bool testHostRatesAndBlockSizes()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;

    constexpr double kRates[]     = { 44100.0, 48000.0, 88200.0, 96000.0 };
    constexpr int kBlockPattern[] = { 1, 7, 64, 333, 512, 2, 511, 128 };
    constexpr int kPrepared       = 512;

    // Boards that together mount every slot pedal.
    const std::array<std::array<PedalID, kNumModularSlots>, 6> boards {{
        {{ PedalID::TU3W, PedalID::XS1, PedalID::CP1X, PedalID::MO2, PedalID::BP1W, PedalID::BD2W, PedalID::PX1, PedalID::CE2W }},
        {{ PedalID::DC2W, PedalID::RT2, PedalID::DM2W, PedalID::RV6, PedalID::AC2, PedalID::BC1X, PedalID::BB1X, PedalID::OC2 }},
        {{ PedalID::GEB7, PedalID::CEB3, PedalID::NS1X, PedalID::GE7, PedalID::IR2, PedalID::OD1, PedalID::SD1, PedalID::SD1W }},
        {{ PedalID::IR200, PedalID::Empty, PedalID::Empty, PedalID::Empty, PedalID::Empty, PedalID::Empty, PedalID::Empty, PedalID::Empty }},
        {{ PedalID::XS100, PedalID::PW3, PedalID::DS1, PedalID::DS2, PedalID::HM2, PedalID::MT2, PedalID::OD3, PedalID::OD1X }},
        {{ PedalID::DS1X, PedalID::CS3, PedalID::TR2, PedalID::AC3, PedalID::AD2, PedalID::RC5, PedalID::Empty, PedalID::Empty }},
    }};

    for (const double sr : kRates)
    {
        for (std::size_t bi = 0; bi < boards.size(); ++bi)
        {
            auto board = std::make_unique<ModularPedalboard>();
            board->prepare(sr, kPrepared, 2);
            board->setInitialSlots(boards[bi]);
            unbypassAllPedals(*board);

            juce::AudioBuffer<float> buf(2, kPrepared);
            double phase = 0.0;
            const double inc = 2.0 * std::numbers::pi * 196.0 / sr;
            float peak = 0.0f;
            const int totalSamples = static_cast<int>(sr * 0.5); // half a second
            int done = 0, patternIdx = 0;
            while (done < totalSamples)
            {
                const int n = std::min(kBlockPattern[patternIdx++ % 8], totalSamples - done);
                buf.setSize(2, n, false, false, true);
                for (int i = 0; i < n; ++i)
                {
                    const float x = 0.3f * static_cast<float>(std::sin(phase));
                    phase += inc;
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, x);
                }
                board->process(buf, boards[bi]);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < n; ++i)
                    {
                        const float v = buf.getSample(ch, i);
                        if (!std::isfinite(v))
                        {
                            std::cerr << "[FAIL] HostRatesAndBlockSizes: non-finite output (sr=" << sr
                                      << ", board=" << bi << ")\n";
                            return false;
                        }
                        peak = std::max(peak, std::abs(v));
                    }
                done += n;
            }
            if (peak > 16.0f)
            {
                std::cerr << "[FAIL] HostRatesAndBlockSizes: runaway level " << peak << " (sr=" << sr
                          << ", board=" << bi << ")\n";
                return false;
            }
        }
    }
    std::cout << "[PASS] HostRatesAndBlockSizes (39 pedals x 4 rates x 8 irregular block sizes)\n";
    return true;
}

// ---------------------------------------------------------------------------------------------
// Table-driven pedals: routes and slots, clean bypass, matched loudness, pitch and wah sweep.
// ---------------------------------------------------------------------------------------------
static juce::AudioBuffer<float> runExtra(BossBD2Sim::DSP::ExtraPedal& pedal, const juce::AudioBuffer<float>& in, int block = 256)
{
    juce::AudioBuffer<float> out(in);
    for (int pos = 0; pos < in.getNumSamples(); pos += block)
    {
        const int n = std::min(block, in.getNumSamples() - pos);
        juce::AudioBuffer<float> part(out.getArrayOfWritePointers(), out.getNumChannels(), pos, n);
        pedal.process(part);
    }
    return out;
}

static juce::AudioBuffer<float> sineBuffer(double hz, float amp, double seconds)
{
    juce::AudioBuffer<float> b(2, static_cast<int>(seconds * kSampleRate));
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float x = amp * static_cast<float>(std::sin(2.0 * std::numbers::pi * hz * i / kSampleRate));
        b.setSample(0, i, x);
        b.setSample(1, i, x);
    }
    return b;
}

static double toneLevel(const juce::AudioBuffer<float>& b, double hz, int from)
{
    double re = 0.0, im = 0.0;
    for (int i = from; i < b.getNumSamples(); ++i)
    {
        const double a = 2.0 * std::numbers::pi * hz * i / kSampleRate;
        re += b.getSample(0, i) * std::cos(a);
        im += b.getSample(0, i) * std::sin(a);
    }
    return 2.0 * std::sqrt(re * re + im * im) / (b.getNumSamples() - from);
}

static bool testExtraPedals()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    auto fail = [](const juce::String& what)
    {
        std::cerr << "[FAIL] ExtraPedals: " << what << "\n";
        return false;
    };

    // The saved value 26 is still the whole board, and every pedal has a route of its own.
    if (routeIndexToPedalID(kRouteAllChain) != PedalID::Empty || pedalIdToRouteIndex(PedalID::NAM) != 25)
        return fail("route 26 must stay the whole board");
    for (int id = 1; id < static_cast<int>(PedalID::Count); ++id)
        if (routeIndexToPedalID(pedalIdToRouteIndex(static_cast<PedalID>(id))) != static_cast<PedalID>(id)
            || getPedalMetadata(static_cast<PedalID>(id)) == nullptr)
            return fail("route or catalog entry of pedal " + juce::String(id));

    DummyAPVTSProcessor proc;
    auto* route = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter("pedalRouting"));
    auto* slot  = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter("slot_0_id"));
    if (route->choices[kRouteAllChain] != "All (Chain)" || route->choices.size() != kNumRoutes
        || slot->choices.size() != static_cast<int>(PedalID::Count))
        return fail("routing and slot lists");
    for (std::size_t e = 0; e < kExtraPedals.size(); ++e)
    {
        const auto& spec = kExtraPedals[e];
        const int id     = static_cast<int>(spec.id);
        if (id != kFirstExtraPedalId + static_cast<int>(e) || slot->choices[id] != spec.hostPrefix
            || route->choices[id] != juce::String(spec.hostPrefix) + " Only"
            || juce::String(getPedalMetadata(spec.id)->bypassParamId) != spec.bypassId)
            return fail(juce::String(spec.hostPrefix) + " is out of order in a table");
        for (int i = 0; i < spec.numParams; ++i)
        {
            const auto& q = spec.params[static_cast<std::size_t>(i)];
            if (std::abs(proc.apvts.getRawParameterValue(q.id)->load() - q.def) > 0.001f)
                return fail(juce::String(q.id) + " does not start at its default");
        }
    }

    const auto in = sineBuffer(220.0, 0.25f, 0.4);
    for (const auto& spec : kExtraPedals)
    {
        auto pedal = createExtraPedal(spec.id);
        pedal->setBypassed(true);
        pedal->prepare(kSampleRate, 256, 2);
        const auto out = runExtra(*pedal, in);
        const int lat  = pedal->getLatencySamples();
        for (int i = lat; i < in.getNumSamples(); ++i)
            if (std::abs(out.getSample(0, i) - in.getSample(0, i - lat)) > 1.0e-6f)
                return fail(juce::String(spec.hostPrefix) + " changes the sound while off");
    }

    // Wah: the heel lets the low tone through, the toe the high one.
    for (const float mode : { 0.0f, 1.0f })
    {
        auto band = [&](float pos, double hz)
        {
            auto wah = createExtraPedal(PedalID::PW3);
            wah->setParam(0, pos);
            wah->setParam(1, mode);
            wah->setBypassed(false);
            wah->prepare(kSampleRate, 256, 2);
            return toneLevel(runExtra(*wah, sineBuffer(hz, 0.05f, 0.3)), hz, 4800);
        };
        if (band(0.0f, 420.0) < 3.0 * band(0.0f, 2000.0) || band(1.0f, 2000.0) < 3.0 * band(1.0f, 420.0) * (mode > 0.5f ? 0.5 : 1.0))
            return fail("the wah pedal does not sweep");
    }

    // XS-100: the toe reaches the chosen range, the heel is the untouched sound.
    {
        auto shifted = [&](float pos, float range)
        {
            auto xs = createExtraPedal(PedalID::XS100);
            xs->setParam(0, pos);
            xs->setParam(1, range);
            xs->setBypassed(false);
            xs->prepare(kSampleRate, 256, 2);
            return runExtra(*xs, sineBuffer(220.0, 0.25f, 0.6));
        };
        const auto heel = shifted(0.0f, 10.0f), up = shifted(1.0f, 10.0f), down = shifted(1.0f, 3.0f);
        if (toneLevel(heel, 220.0, 9600) < 0.24 || toneLevel(up, 440.0, 9600) < 5.0 * toneLevel(up, 220.0, 9600)
            || toneLevel(down, 110.0, 9600) < 5.0 * toneLevel(down, 220.0, 9600))
            return fail("XS-100 pitch (heel " + juce::String(toneLevel(heel, 220.0, 9600)) + ", up "
                        + juce::String(toneLevel(up, 440.0, 9600)) + ", down " + juce::String(toneLevel(down, 110.0, 9600)) + ")");
    }

    std::cout << "[PASS] ExtraPedals (" << kNumExtraPedals << " pedals: routes, defaults, bypass, wah and shifter)\n";
    return true;
}

/** EX-4: every effect in a block, the four ways to connect them, and changes while playing. */
static bool testEffectsExpander()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    auto fail = [](const juce::String& what)
    {
        std::cerr << "[FAIL] EX-4: " << what << "\n";
        return false;
    };
    const auto hosts = juce::StringArray::fromTokens(juce::String(kFxHostChoices), "|", "");
    if (hosts.size() != kNumFxTypes)
        return fail("the list of effects and the host's list differ in length");
    for (int t = 0; t < kNumFxTypes; ++t)
        if (hosts[t] != kFxTypes[static_cast<std::size_t>(t)].host)
            return fail(hosts[t] + " is out of order");

    const auto& spec = *getExtraPedalSpec(PedalID::EX4);
    auto param  = [](int block, int which) { return kEx4FirstBlockParam + block * kEx4ParamsPerBlock + which; };
    for (int b = 0; b < kNumFxBlocks; ++b)
    {
        if (juce::String(spec.params[static_cast<std::size_t>(param(b, 0))].id) != "ex4_b" + juce::String(b + 1) + "_on")
            return fail("parameter order");
        const auto& type = kFxTypes[static_cast<std::size_t>(spec.params[static_cast<std::size_t>(param(b, 1))].def)];
        for (int k = 0; k < kFxKnobs; ++k)
            if (const auto& q = type.knobs[static_cast<std::size_t>(k)];
                q.label != nullptr && std::abs(q.def - spec.params[static_cast<std::size_t>(param(b, 2 + k))].def) > 0.001f)
                return fail(juce::String("starting position of ") + type.host);
    }

    auto load = [&](ExtraPedal& ex, int block, int type)
    {
        ex.setParam(param(block, 1), static_cast<float>(type));
        for (int k = 0; k < kFxKnobs; ++k)
            ex.setParam(param(block, 2 + k), kFxTypes[static_cast<std::size_t>(type)].knobs[static_cast<std::size_t>(k)].def);
    };
    auto make = [&](double rate, int size, int channels)
    {
        auto ex = createExtraPedal(PedalID::EX4);
        for (int b = 0; b < kNumFxBlocks; ++b)
            ex->setParam(param(b, 0), 0.0f);
        ex->setParam(ex4p::MemLevel, 0.5f); // 0 dB: the pedal starts with the volume of its first memory
        ex->setBypassed(false);
        ex->prepare(rate, size, channels);
        return ex;
    };
    auto peak = [](const juce::AudioBuffer<float>& b, int from)
    {
        float m = 0.0f;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = from; i < b.getNumSamples(); ++i)
            {
                const float x = std::abs(b.getSample(ch, i));
                if (!std::isfinite(x))
                    return 1.0e9f;
                m = std::max(m, x);
            }
        return m;
    };

    // Send/return: the next pedal of the board plays inside, once, wherever the block sits.
    {
        ModularPedalboard board;
        board.prepare(kSampleRate, 256, 2);
        std::array<PedalID, kNumModularSlots> slots {};
        slots[0] = PedalID::EX4;
        slots[2] = PedalID::OC2;
        auto* ex   = board.getExtraPedal(static_cast<int>(PedalID::EX4) - kFirstExtraPedalId);
        AmpCabSettings amp;
        board.setAmpCabSettings(amp);
        board.setInitialSlots(slots);
        board.getOC2()->setBypassed(false);
        for (int b = 0; b < kNumFxBlocks; ++b)
            ex->setParam(param(b, 0), 0.0f);
        ex->setParam(ex4p::MemLevel, 0.5f);
        ex->setBypassed(false);
        const auto play = [&](int enabled, int on, int invert)
        {
            ex->setParam(ex4p::SrEnabled, static_cast<float>(enabled));
            ex->setParam(ex4p::SrOn, static_cast<float>(on));
            ex->setParam(ex4p::SrInvert, static_cast<float>(invert));
            board.reset();
            auto b = sineBuffer(220.0, 0.25f, 0.4);
            for (int at = 0; at + 256 <= b.getNumSamples(); at += 256)
            {
                juce::AudioBuffer<float> part(b.getArrayOfWritePointers(), b.getNumChannels(), at, 256);
                board.process(part, slots);
            }
            return b;
        };
        const auto apart = play(0, 1, 0), inside = play(1, 1, 0), without = play(1, 0, 0), turned = play(1, 1, 1);
        const auto far = [&](const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, float sign)
        {
            float m = 0.0f;
            for (int i = 9728; i < 18000; ++i)
                m = std::max(m, std::abs(a.getSample(0, i) - sign * b.getSample(0, i)));
            return m;
        };
        if (far(apart, inside, 1.0f) > 0.01f)
            return fail("the pedal in the loop sounds different by " + juce::String(far(apart, inside, 1.0f)));
        if (far(inside, turned, -1.0f) > 0.01f)
            return fail("the return is not inverted");
        if (far(inside, without, 1.0f) < 0.02f)
            return fail("the loop did not switch off");
    }
    // Links that follow a pedal, the clean sound, and the echo after a change of memory.
    {
        auto ex = make(kSampleRate, 256, 2);
        ex->setParam(ex4AssignParam(0, Ex4AssignField::On), 1.0f);
        ex->setParam(ex4AssignParam(0, Ex4AssignField::Source), static_cast<float>(Ex4Source::Exp));
        ex->setParam(ex4AssignParam(0, Ex4AssignField::Mode), 1.0f);
        ex->setParam(ex4AssignParam(0, Ex4AssignField::Target), static_cast<float>(kEx4FirstParamTarget + ex4p::FvPosition));
        ex->setParam(ex4AssignParam(0, Ex4AssignField::Max), 1.0f);
        ex->setParam(ex4p::Exp, 0.0f);
        const auto tone = sineBuffer(220.0, 0.25f, 0.4);
        if (peak(runExtra(*ex, tone), 14000) > 0.002f)
            return fail("the expression pedal does not close the volume");
        ex->setParam(ex4p::Exp, 1.0f);
        if (std::abs(peak(runExtra(*ex, tone), 14000) - 0.25f) > 0.01f)
            return fail("the expression pedal does not open the volume");

        const auto tail = [&](float carry)
        {
            auto e = make(kSampleRate, 256, 2);
            load(*e, 0, 61);
            e->setParam(param(0, 0), 1.0f);
            runExtra(*e, tone);
            if (carry < 0.5f)
                e->setParam(ex4p::Cut, 1.0f);
            juce::AudioBuffer<float> quiet(2, 48000);
            quiet.clear();
            return peak(runExtra(*e, quiet), 2400);
        };
        if (tail(1.0f) < 0.02f || tail(0.0f) > 0.001f)
            return fail("the echo after a change of memory");

        auto bare = make(kSampleRate, 256, 2);
        load(*bare, 0, 17);
        bare->setParam(param(0, 0), 1.0f);
        bare->setParam(ex4p::AllBypass, 1.0f);
        const auto same = runExtra(*bare, tone);
        for (int i = 4800; i < tone.getNumSamples(); ++i)
            if (std::abs(same.getSample(0, i) - tone.getSample(0, i)) > 1.0e-5f)
                return fail("the clean sound is not untouched");
    }
    // The second suppressor closes one path only.
    {
        auto ex = make(kSampleRate, 256, 2);
        ex->setParam(ex4p::Structure, static_cast<float>(Ex4Wiring::Parallel1));
        ex->setParam(ex4p::Ns2On, 1.0f);
        ex->setParam(ex4p::Ns2Place, 8.0f);
        ex->setParam(ex4p::Ns2Threshold, 1.0f);
        ex->reset();
        const auto soft  = sineBuffer(220.0, 0.02f, 0.6);
        const float half = peak(runExtra(*ex, soft), 24000);
        if (std::abs(half - 0.01f) > 0.001f)
            return fail("the second suppressor: " + juce::String(half, 4));
    }

    // All blocks off: the untouched sound, in every structure.
    const auto in = sineBuffer(220.0, 0.25f, 0.4);
    for (int structure = 0; structure < 5; ++structure)
    {
        auto ex = make(kSampleRate, 256, 2);
        ex->setParam(1, static_cast<float>(structure));
        const auto out = runExtra(*ex, in);
        for (int i = 9600; i < in.getNumSamples(); ++i)
            if (std::abs(out.getSample(0, i) - in.getSample(0, i)) > 1.0e-3f)
                return fail("structure " + juce::String(structure) + " changes the sound with its blocks off");
    }

    // Every effect, one after the other in the same block, at three sample rates and mono as well.
    struct Run { double rate; int size, channels; };
    for (const Run r : { Run { 44100.0, 64, 1 }, Run { 48000.0, 480, 2 }, Run { 96000.0, 333, 2 } })
    {
        auto ex = make(r.rate, r.size, r.channels);
        ex->setParam(param(1, 0), 1.0f);
        double phase = 0.0;
        for (int t = 0; t < kNumFxTypes; ++t)
        {
            load(*ex, 1, t);
            float top = 0.0f;
            const int blocks = static_cast<int>(0.5 * r.rate) / r.size;
            for (int n = 0; n < blocks; ++n)
            {
                juce::AudioBuffer<float> b(r.channels, r.size);
                for (int i = 0; i < r.size; ++i, phase += 220.0 / r.rate)
                    for (int ch = 0; ch < r.channels; ++ch)
                        b.setSample(ch, i, 0.2f * static_cast<float>(1.0 - 2.0 * (phase - std::floor(phase)))); // sawtooth: something for every filter
                ex->process(b);
                const float m = peak(b, 0);
                if (n > blocks / 4)
                    top = std::max(top, m);
                if (m > 4.0f)
                    return fail(juce::String(kFxTypes[static_cast<std::size_t>(t)].host) + " peaks at " + juce::String(m) + " (" + juce::String(r.rate) + " Hz)");
            }
            if (top < 0.02f)
                return fail(juce::String(kFxTypes[static_cast<std::size_t>(t)].host) + " is silent (" + juce::String(r.rate) + " Hz)");
        }
    }

    // The effects that follow the note land where they should.
    {
        auto pitchOf = [&](const char* effect, std::initializer_list<std::pair<int, float>> knobs, double hz, float key)
        {
            auto ex = make(kSampleRate, 256, 2);
            ex->setParam(param(0, 0), 1.0f);
            load(*ex, 0, hosts.indexOf(effect));
            for (const auto& [k, v] : knobs)
                ex->setParam(param(0, 2 + k), v);
            ex->setParam(ex4p::Key, key);
            const auto out = runExtra(*ex, sineBuffer(hz, 0.25f, 1.2));
            int crossings = 0;
            const int from = out.getNumSamples() / 2;
            for (int i = from; i < out.getNumSamples(); ++i)
                crossings += out.getSample(0, i - 1) < 0.0f && out.getSample(0, i) >= 0.0f ? 1 : 0;
            return crossings * kSampleRate / (out.getNumSamples() - from);
        };
        struct Case { const char* effect; std::initializer_list<std::pair<int, float>> knobs; double hz; float key; double expected; };
        const Case cases[] = {
            { "Harmonist", { { 2, 0.0f } }, 220.0, 0.0f, 261.63 },                  // A in C: a third above is C
            { "Harmonist", { { 2, 0.0f } }, 220.0, 9.0f, 277.18 },                  // A in A: a third above is C sharp
            { "Harmonist", { { 2, 0.0f }, { 0, 0.25f } }, 261.63, 0.0f, 130.81 },   // an octave below
            { "S-Bend", { { 0, 1.0f }, { 3, 0.0f } }, 220.0, 0.0f, 440.0 },
            { "Pedal Bend", { { 0, 1.0f } }, 220.0, 0.0f, 440.0 },
            { "Heavy Octave", { { 1, 0.0f }, { 2, 0.0f } }, 220.0, 0.0f, 110.0 },
            { "Guitar Synth", { { 1, 0.0f }, { 6, 0.0f } }, 196.0, 0.0f, 196.0 }
        };
        for (const auto& c : cases)
            if (const double got = pitchOf(c.effect, c.knobs, c.hz, c.key); std::abs(got / c.expected - 1.0) > 0.025)
                return fail(juce::String(c.effect) + " plays " + juce::String(got) + " Hz instead of " + juce::String(c.expected));
    }

    // Order, lanes and the two-amplifier structures.
    {
        for (int i = 0; i < 24; ++i)
            if (ex4OrderIndex(ex4Order(i)) != i)
                return fail("block orders");
        auto ex = make(kSampleRate, 256, 2);
        ex->setParam(ex4p::Structure, static_cast<float>(Ex4Wiring::Parallel2));
        ex->setParam(param(2, 0), 1.0f); // block 3 plays in lane B, which goes to the right
        load(*ex, 2, hosts.indexOf("Graphic EQ"));
        ex->setParam(param(2, 2 + 10), 1.0f);
        const auto out = runExtra(*ex, in);
        const float left = out.getRMSLevel(0, 9600, 9000), right = out.getRMSLevel(1, 9600, 9000);
        if (left < 0.1f || right < 5.0f * left)
            return fail("lanes A and B do not reach left and right");

        // A note of the tempo sets the delay: a quarter at 120 BPM comes back after half a second.
        auto echo = make(kSampleRate, 256, 2);
        echo->setParam(param(0, 0), 1.0f);
        load(*echo, 0, hosts.indexOf("Giga Delay"));
        echo->setParam(param(0, 2 + 5), 4.0f / 9.0f);
        juce::AudioBuffer<float> click(2, 48000);
        click.clear();
        click.setSample(0, 9600, 0.5f);
        click.setSample(1, 9600, 0.5f);
        const auto back = runExtra(*echo, click);
        int at = 0;
        for (int i = 12000; i < 48000; ++i)
            if (std::abs(back.getSample(0, i)) > std::abs(back.getSample(0, at)) || at == 0)
                at = i;
        if (std::abs(at - 9600 - 24000) > 200)
            return fail("quarter-note echo after " + juce::String(at - 9600) + " samples");
    }

    // Changing effect or structure while a note rings must not click: compare the largest
    // sample-to-sample step with that of the same note through the pedal at rest.
    {
        auto ex = make(kSampleRate, 256, 2);
        ex->setParam(param(0, 0), 1.0f);
        load(*ex, 0, hosts.indexOf("Chorus"));
        const auto note = sineBuffer(110.0, 0.25f, 0.8);
        float step = 0.0f, last = 0.0f;
        for (int pos = 0, n = 0; pos + 256 <= note.getNumSamples(); pos += 256, ++n)
        {
            if (n == 60)
                load(*ex, 0, hosts.indexOf("Parametric EQ"));
            if (n == 90)
                ex->setParam(1, 1.0f);
            if (n == 120)
                ex->setParam(param(0, 0), 0.0f);
            juce::AudioBuffer<float> b(2, 256);
            for (int ch = 0; ch < 2; ++ch)
                b.copyFrom(ch, 0, note, 0, pos, 256);
            ex->process(b);
            for (int i = 0; i < 256; ++i)
            {
                if (n > 20)
                    step = std::max(step, std::abs(b.getSample(0, i) - last));
                last = b.getSample(0, i);
            }
        }
        if (step > 0.02f) // the note itself moves 0.0036 a sample
            return fail("a change of effect clicks (step " + juce::String(step, 4) + ")");
    }

    std::cout << "[PASS] EX-4 (" << kNumFxTypes << " effects at 44.1/48/96 kHz, five structures, changes while playing)\n";
    return true;
}

/** BF-3, PH-3, FZ-2, DD-8 and RE-2: the echo falls where the knob says and the rest does something. */
static bool testSecondWave()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    auto fail = [](const juce::String& what)
    {
        std::cerr << "[FAIL] SecondWave: " << what << "\n";
        return false;
    };
    // A click through a delay: position of the loudest moment after the click itself, in seconds.
    auto echoAt = [](PedalID id, std::initializer_list<std::pair<int, float>> params)
    {
        auto pedal = createExtraPedal(id);
        const auto& spec = *getExtraPedalSpec(id);
        for (int i = 0; i < spec.numParams; ++i)
            pedal->setParam(i, spec.params[static_cast<std::size_t>(i)].def);
        for (const auto& [i, v] : params)
            pedal->setParam(i, v);
        pedal->setBypassed(false);
        pedal->prepare(kSampleRate, 256, 2);
        juce::AudioBuffer<float> in(2, static_cast<int>(kSampleRate * 2.0));
        in.clear();
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 48; ++i)
                in.setSample(ch, 9600 + i, 0.5f * static_cast<float>(std::sin(std::numbers::pi * i / 24.0)));
        const auto out = runExtra(*pedal, in);
        int best = 0;
        float top = 0.0f;
        for (int i = 9600 + 480; i < out.getNumSamples(); ++i)
            if (std::abs(out.getSample(0, i)) > top)
            {
                top  = std::abs(out.getSample(0, i));
                best = i;
            }
        return top > 0.01f ? (best - 9600) / kSampleRate : -1.0;
    };
    const double half = echoAt(PedalID::DD8, { { 1, 0.0f }, { 2, 0.5f } }); // 200 ms
    if (std::abs(half - 0.2) > 0.004)
        return fail("DD-8 echo at " + juce::String(half * 1000.0, 1) + " ms instead of 200");
    const double head1 = echoAt(PedalID::RE2, { { 1, 0.0f }, { 2, 0.0f }, { 6, 0.0f } });
    const double head2 = echoAt(PedalID::RE2, { { 1, 0.0f }, { 2, 0.0f }, { 6, 1.0f } });
    if (head1 <= 0.0 || std::abs(head2 / head1 - 2.0) > 0.25)
        return fail("RE-2 heads at " + juce::String(head1 * 1000.0, 1) + " and " + juce::String(head2 * 1000.0, 1) + " ms");

    // The modulation and the fuzz change the note, and every mode of each stays in range.
    const auto in = sineBuffer(220.0, 0.25f, 1.5);
    for (const auto id : { PedalID::BF3, PedalID::PH3, PedalID::FZ2, PedalID::DD8, PedalID::RE2 })
    {
        const auto& spec = *getExtraPedalSpec(id);
        const auto last  = spec.numParams - 1; // the mode selector
        const int modes  = juce::StringArray::fromTokens(juce::String(spec.params[static_cast<std::size_t>(last)].choices), "|", "").size();
        for (int m = 0; m < modes; ++m)
        {
            auto pedal = createExtraPedal(id);
            for (int i = 0; i < spec.numParams; ++i)
                pedal->setParam(i, spec.params[static_cast<std::size_t>(i)].def);
            pedal->setParam(last, static_cast<float>(m));
            pedal->setBypassed(false);
            pedal->prepare(kSampleRate, 256, 2);
            const auto out = runExtra(*pedal, in);
            float top = 0.0f, change = 0.0f;
            for (int i = 4800; i < in.getNumSamples(); ++i)
            {
                top    = std::max(top, std::abs(out.getSample(0, i)));
                change = std::max(change, std::abs(out.getSample(0, i) - in.getSample(0, i)));
            }
            if (!(top < 2.0f) || change < 0.02f)
                return fail(juce::String(spec.hostPrefix) + " mode " + juce::String(m + 1) + " (peak " + juce::String(top) + ", change " + juce::String(change) + ")");
        }
    }
    std::cout << "[PASS] SecondWave (echo times, tape heads, every mode of the five pedals)\n";
    return true;
}

// The loop station's 99 memories: written, read back, renamed, erased, at another rate, and in a session.
static bool testEx4Memories()
{
    using namespace BossBD2Sim;
    using Memories = Presets::Ex4Memories;
    const auto fail = [](const std::string& what) { std::cerr << "[FAIL] Ex4Memories: " << what << "\n"; return false; };

    const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Ex4Test_" + juce::Uuid().toString());
    struct Cleanup { juce::File d; ~Cleanup() { d.deleteRecursively(); } } cleanup { dir };
    DummyAPVTSProcessor proc;
    auto& apvts = proc.apvts;
    Memories mem(apvts, dir);

    // Every factory memory names effects and knobs that exist, and fits the ranges.
    for (int i = 0; i < Memories::kNumUser; ++i)
    {
        const auto& m = Presets::kEx4Factory[static_cast<std::size_t>(i)];
        const auto name = mem.getName(Memories::kNumUser + i).toStdString();
        if (name.empty() || mem.getName(Memories::kNumUser + i).length() > Memories::kNameLength)
            return fail("bad name in memory " + std::to_string(i + 1));
        for (const char* block : m.blocks)
        {
            const auto text = juce::String::fromUTF8(block).trimCharactersAtStart("-");
            const int type  = Memories::typeCalled(text.upToFirstOccurrenceOf("{", false, false));
            if (type < 0)
                return fail(name + " names an unknown effect: " + block);
            for (const auto& item : juce::StringArray::fromTokens(text.fromFirstOccurrenceOf("{", false, false).upToLastOccurrenceOf("}", false, false), ";", ""))
                if (Memories::knobCalled(kFxTypes[static_cast<std::size_t>(type)], item.upToFirstOccurrenceOf("=", false, false)) < 0)
                    return fail(name + " names an unknown knob: " + item.toStdString());
        }
        for (const auto& [id, v] : Memories::factoryValues(i))
            if (const auto r = apvts.getParameterRange(id); v < r.start || v > r.end)
                return fail(name + " is out of range in " + id.toStdString());
        mem.select(Memories::kNumUser + i);
        if (mem.isEdited())
            return fail(name + " does not read back");
    }

    // Writing, coming back, reopening and initialising.
    auto* knob = apvts.getParameter("ex4_b1_p1");
    mem.select(4);
    const float before = knob->getValue();
    knob->setValueNotifyingHost(before > 0.5f ? 0.1f : 0.9f);
    const float mine = knob->getValue();
    if (!mem.isEdited() || !mem.write(17, "MEU SOM") || mem.isEdited() || mem.getCurrent() != 17)
        return fail("writing a memory");
    if (mem.write(Memories::kNumUser, "X"))
        return fail("a factory memory was overwritten");
    mem.select(4);
    if (std::abs(knob->getValue() - before) > 1.0e-3f)
        return fail("the memory read before changed");
    Memories again(apvts, dir);
    again.select(17);
    if (again.getName(17) != "MEU SOM" || std::abs(knob->getValue() - mine) > 1.0e-3f)
        return fail("the written memory was not found again");
    again.initialise(17);
    if (again.getName(17) != again.getName(Memories::kNumUser + 17) || again.valuesOf(17) != Memories::factoryValues(17))
        return fail("initialising");

    // Range, order, tempo hold and links.
    again.setRange(10, 12);
    again.select(12);
    again.step(1);
    if (again.getCurrent() != 10)
        return fail("the range of memories");
    again.setRange(0, Memories::kNumMemories - 1);
    std::array<int, 128> order {};
    std::iota(order.begin(), order.end(), 0);
    std::rotate(order.begin(), order.begin() + 1, order.begin() + 3); // 2, 3, 1
    again.select(0);
    if (!again.reorder(order) || again.getCurrent() != 2 || again.getName(0) != again.getName(Memories::kNumUser + 1) || again.valuesOf(2) != Memories::factoryValues(0) || again.isEdited())
        return fail("the order of the memories");
    for (int i = 0; i < 3; ++i)
        again.initialise(i);
    const auto set   = [&](const juce::String& id, float v) { auto* q = apvts.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); };
    const auto plain = [&](const char* id) { return apvts.getRawParameterValue(id)->load(); };
    set("ex4_tempo_hold", 1.0f);
    again.write(5, "SEGURA");
    set("ex4_bpm", 97.0f);
    again.select(5);
    if (std::abs(plain("ex4_bpm") - 97.0f) > 0.01f || again.isEdited())
        return fail("tempo hold");
    {
        Presets::Ex4Pedals pedals(apvts, again);
        const auto index = [](const char* id)
        {
            const auto& spec = *getExtraPedalSpec(PedalID::EX4);
            for (int i = 0; i < spec.numParams; ++i)
                if (juce::String(spec.params[static_cast<std::size_t>(i)].id) == id)
                    return i;
            return -1;
        };
        if (index("ex4_as1_on") != ex4p::FirstAssign || index("ex4_as8_max") != ex4p::Count - 1 || index("ex4_ctl2") != ex4p::Ctl2 || index("ex4_ns2_place") != ex4p::Ns2Place)
            return fail("the list of parameters and its positions differ");
        set("ex4_b1_on", 1.0f);
        set("ex4_as1_on", 1.0f);
        set("ex4_as1_source", 0.0f);
        set("ex4_as1_mode", 0.0f);
        set("ex4_as1_target", static_cast<float>(kEx4FirstParamTarget + index("ex4_b1_on")));
        pedals.press(0);
        const bool off = plain("ex4_b1_on") < 0.5f;
        pedals.press(0);
        if (!off || plain("ex4_b1_on") < 0.5f)
            return fail("a link that toggles a block");
        again.setSystemAssign(0, true);
        again.select(7);
        if (plain("ex4_as1_on") < 0.5f)
            return fail("a link of the pedal was lost with the memory");
        again.setSystemAssign(0, false);
        again.select(8);
        if (plain("ex4_as1_on") > 0.5f)
            return fail("a link of a memory stayed on in the next one");
        pedals.tap(10000.0);
        for (int i = 1; i < 6; ++i)
            pedals.tap(10000.0 + 600.0 * i);
        if (std::abs(plain("ex4_bpm") - 100.0f) > 0.6f)
            return fail("tapping the tempo");
    }
    // Back to the first day, with what was there kept beside it.
    again.write(3, "GUARDADA");
    if (!again.factoryReset() || again.getName(3) != again.getName(Memories::kNumUser + 3) || again.isEdited())
        return fail("back to the factory");
    const juce::File kept = dir.getSiblingFile(dir.getFileName() + " (antes de restaurar)");
    if (!kept.getChildFile("U004.json").existsAsFile())
        return fail("no copy of the memories was kept");
    kept.deleteRecursively();
    dir.createDirectory();

    // A damaged file gives the factory's sound, never values out of range.
    dir.getChildFile("U002.json").replaceWithText("{ \"name\": \"Z\", \"ex4_b1_type\": 99999, \"ex4_bpm\": -5 }");
    dir.getChildFile("U003.json").replaceWithText("{ broken");
    for (const auto& [id, v] : again.valuesOf(1))
        if (const auto r = apvts.getParameterRange(id); v < r.start || v > r.end)
            return fail("a damaged file went out of range in " + id.toStdString());
    if (again.valuesOf(2) != Memories::factoryValues(2))
        return fail("a broken file");

    // Presets of the first J-EX: "1 (2 / 3) 4" is now a PARALLEL 1 with its lanes.
    Presets::PresetManager pm(apvts, dir);
    if (!pm.saveUserPreset("antigo"))
        return fail("saving a preset");
    juce::File saved;
    for (const auto& f : dir.findChildFiles(juce::File::findFiles, true, "*"))
        if (f.getFileName().containsIgnoreCase("antigo"))
            saved = f;
    if (const auto xml = juce::parseXML(saved))
    {
        std::function<void(juce::XmlElement&)> walk = [&](juce::XmlElement& e)
        {
            for (auto* c = e.getFirstChildElement(); c != nullptr;)
            {
                auto* next = c->getNextElement();
                const auto id = c->getStringAttribute("id");
                if (id == "ex4_order" || id.endsWith("_lane"))
                    e.removeChildElement(c, true);
                else
                {
                    if (id == "ex4_structure")
                        c->setAttribute("value", 2.0);
                    walk(*c);
                }
                c = next;
            }
        };
        walk(*xml);
        xml->writeTo(saved);
    }
    else
        return fail("the saved preset is not there");
    const auto value = [&](const char* id) { return juce::roundToInt(apvts.getRawParameterValue(id)->load()); };
    if (!pm.loadPresetFromFile(saved) || value("ex4_structure") != 1 || value("ex4_b1_lane") != 0
        || value("ex4_b2_lane") != 1 || value("ex4_b3_lane") != 2 || value("ex4_b4_lane") != 3)
        return fail("an old preset lost its structure");

    std::cout << "[PASS] Ex4Memories (128 factory memories, writing, damaged files, old presets)\n";
    return true;
}

static bool testLoopMemories()
{
    using BossBD2Sim::DSP::BossRC5;
    using Memories = BossBD2Sim::Presets::LoopMemories;
    auto fail = [](const juce::String& why) { std::cerr << "[FAIL] Loop memories: " << why << "\n"; return false; };
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("jp-loops", "");
    struct Cleanup { juce::File f; ~Cleanup() { f.deleteRecursively(); } } cleanup { folder };

    DummyAPVTSProcessor proc;
    juce::CriticalSection lock;
    BossRC5 rc;
    rc.prepare(48000.0, 512, 2);
    rc.setMounted(true);
    auto sine = [](int n, double rate)
    {
        juce::AudioBuffer<float> b(2, n);
        for (int i = 0; i < n; ++i)
        {
            b.setSample(0, i, 0.4f * static_cast<float>(std::sin(2.0 * juce::MathConstants<double>::pi * 300.0 * i / rate)));
            b.setSample(1, i, 0.2f * static_cast<float>(std::cos(2.0 * juce::MathConstants<double>::pi * 500.0 * i / rate)));
        }
        return b;
    };
    auto same = [](const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, float within)
    {
        if (a.getNumSamples() != b.getNumSamples())
            return false;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < a.getNumSamples(); ++i)
                if (std::abs(a.getSample(ch, i) - b.getSample(ch, i)) > within)
                    return false;
        return true;
    };
    auto set = [&](const char* id, float v) { auto* p = proc.apvts.getParameter(id); p->setValueNotifyingHost(p->convertTo0to1(v)); };
    auto get = [&](const char* id) { return proc.apvts.getRawParameterValue(id)->load(); };
    const auto phrase = sine(48000, 48000.0);
    {
        Memories m(proc.apvts, rc, lock, folder);
        if (m.hasPhrase(4) || m.isUnsaved() || m.getName(4) != juce::String::fromUTF8("Mem\xc3\xb3ria 05"))
            return fail("not empty at first");
        rc.replacePhrase(lock, phrase);
        if (!m.isUnsaved())
            return fail("a new phrase counts as saved");
        set("rc5_tempo", 97.0f);
        set("rc5_kit", 3.0f);
        if (!m.write(4) || m.isUnsaved() || m.getCurrent() != 4 || !m.hasPhrase(4))
            return fail("write");
        m.rename(4, "Refrao longo demais");
        if (m.getName(4) != "Refrao longo")
            return fail("name: " + m.getName(4));
        m.select(0);
        if (rc.getState() != BossRC5::State::Empty || std::abs(get("rc5_tempo") - 120.0f) > 0.01f || get("rc5_kit") > 0.01f)
            return fail("an empty memory keeps the last one's settings");
    }
    {
        Memories m(proc.apvts, rc, lock, folder); // as after opening the program again
        if (!m.hasPhrase(4) || m.getName(4) != "Refrao longo")
            return fail("gone after reopening");
        m.select(4);
        if (std::abs(get("rc5_tempo") - 97.0f) > 0.01f || std::abs(get("rc5_kit") - 3.0f) > 0.01f || !same(rc.copyPhrase(lock), phrase, 0.0f))
            return fail("read back differently");

        // Another sample rate: same length in time, same notes, no click at the ends.
        rc.prepare(44100.0, 512, 2);
        rc.setMounted(true);
        m.tick();
        if (!same(rc.copyPhrase(lock), sine(44100, 44100.0), 0.01f)) // half a sample of delay at most
            return fail("at 44.1 kHz");
        rc.prepare(48000.0, 512, 2);
        rc.setMounted(true);
        m.tick();
        if (!same(rc.copyPhrase(lock), phrase, 0.0f))
            return fail("back at 48 kHz");

        m.erase(4);
        if (m.hasPhrase(4) || rc.getState() != BossRC5::State::Empty || folder.getNumberOfChildFiles(juce::File::findFiles) != 0)
            return fail("erase");
        rc.replacePhrase(lock, phrase);
        m.write(7);
        m.restoreIndex(0);
        if (rc.getState() != BossRC5::State::Empty)
            return fail("session on another memory keeps the phrase");
        m.restoreIndex(7);
        if (!same(rc.copyPhrase(lock), phrase, 0.0f))
            return fail("session does not bring its phrase");
    }
    std::cout << "[PASS] Loop memories (write, read, rename, erase, 44.1 kHz, session)\n";
    return true;
}

static bool testLooper()
{
    using namespace BossBD2Sim;
    using namespace BossBD2Sim::DSP;
    using State = BossRC5::State;
    constexpr int kB = 480;

    BossRC5 rc;
    const auto& spec = *getExtraPedalSpec(PedalID::RC5);
    for (int i = 0; i < spec.numParams; ++i)
        rc.setParam(i, spec.params[static_cast<std::size_t>(i)].def);
    auto set = [&](const char* id, float v)
    {
        for (int i = 0; i < spec.numParams; ++i)
            if (juce::String(spec.params[static_cast<std::size_t>(i)].id) == id)
                rc.setParam(i, v);
    };
    set("rc5_rec_action", 1.0f); // record, then play
    rc.setBypassed(false);
    rc.prepare(kSampleRate, kB, 2);

    auto fail = [](const juce::String& what)
    {
        std::cerr << "[FAIL] Looper: " << what << "\n";
        return false;
    };
    juce::AudioBuffer<float> out;
    auto play = [&](double hz, float amp, double seconds)
    {
        out = runExtra(rc, hz > 0.0 ? sineBuffer(hz, amp, seconds) : sineBuffer(100.0, 0.0f, seconds), kB);
    };
    auto tap = [&](BossRC5::Button b)
    {
        rc.setButton(b, true); // shorter than a block, like a mouse click
        rc.setButton(b, false);
    };
    auto heard = [&](double hz) { return toneLevel(out, hz, 0); };

    // Record one second of 300 Hz, then hear it again (exact: 300 cycles).
    tap(BossRC5::Switch);
    play(300.0, 0.2f, 1.0);
    if (rc.getState() != State::Recording)
        return fail("does not record");
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 1.0);
    if (rc.getState() != State::Playing || std::abs(rc.getLoopSeconds() - 1.0f) > 0.001f || std::abs(heard(300.0) - 0.2) > 0.01)
        return fail("does not play back at the same level: " + juce::String(heard(300.0)));
    play(0.0, 0.0f, 1.0);
    float jump = 0.0f;
    for (int i = 1; i < out.getNumSamples(); ++i)
        jump = std::max(jump, std::abs(out.getSample(0, i) - out.getSample(0, i - 1)));
    if (jump > 0.012f) // 0.2 at 300 Hz moves 0.0079 per sample
        return fail("clicks at the loop point: " + juce::String(jump));

    // Two layers; undo takes only the last one away, and again brings it back.
    auto dub = [&](double hz)
    {
        tap(BossRC5::Switch);
        play(hz, 0.2f, 1.0);
        tap(BossRC5::Switch);
        play(0.0, 0.0f, 1.0);
    };
    dub(500.0);
    dub(700.0);
    if (std::abs(heard(300.0) - 0.2) > 0.01 || std::abs(heard(500.0) - 0.2) > 0.01 || std::abs(heard(700.0) - 0.2) > 0.01)
        return fail("overdub");
    tap(BossRC5::Undo);
    play(0.0, 0.0f, 0.1);
    play(0.0, 0.0f, 1.0);
    if (!rc.isUndone() || heard(700.0) > 0.005 || std::abs(heard(500.0) - 0.2) > 0.01)
        return fail("undo");
    tap(BossRC5::Undo);
    play(0.0, 0.0f, 0.1);
    play(0.0, 0.0f, 1.0);
    if (std::abs(heard(700.0) - 0.2) > 0.01)
        return fail("redo");

    // Holding the switch while it plays also undoes, without keeping what came in meanwhile.
    rc.setButton(BossRC5::Switch, true);
    play(900.0, 0.2f, 2.1);
    rc.setButton(BossRC5::Switch, false);
    play(0.0, 0.0f, 0.9);
    play(0.0, 0.0f, 1.0);
    if (rc.getState() != State::Playing || heard(700.0) > 0.005 || heard(900.0) > 0.005 || std::abs(heard(500.0) - 0.2) > 0.01)
        return fail("undo by holding the switch");

    // Two quick taps stop it; what came in between them is not kept.
    tap(BossRC5::Switch);
    play(900.0, 0.2f, 0.2);
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 0.5);
    if (rc.getState() != State::Stopped || out.getMagnitude(4800, 4800) > 1.0e-6f)
        return fail("double tap does not stop");
    rc.reset(); // a transport reset keeps the phrase
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 1.0);
    if (std::abs(heard(300.0) - 0.2) > 0.01 || heard(900.0) > 0.005)
        return fail("phrase lost after stopping");

    // Off (or off the board): silent, stopped, phrase kept. Then clear.
    rc.setBypassed(true);
    play(0.0, 0.0f, 0.1);
    play(0.0, 0.0f, 0.1);
    if (rc.getState() != State::Stopped || out.getMagnitude(0, out.getNumSamples()) > 1.0e-6f)
        return fail("keeps running while off");
    rc.setBypassed(false);
    tap(BossRC5::Clear);
    play(0.0, 0.0f, 0.1);
    if (rc.getState() != State::Empty || rc.getLoopSeconds() > 0.0f)
        return fail("clear");

    // With the drums on, the phrase closes on the bar: 120 BPM, 4/4 = 2 s, early and late.
    rc.setParam(4, 1.0f);
    for (const double seconds : { 1.9, 2.1 })
    {
        tap(BossRC5::Switch);
        play(300.0, 0.2f, seconds);
        tap(BossRC5::Switch);
        play(0.0, 0.0f, 0.5);
        if (rc.getState() != State::Playing || std::abs(rc.getLoopSeconds() - 2.0f) > 0.0001f)
            return fail("bar length " + juce::String(rc.getLoopSeconds()));
        tap(BossRC5::Clear);
        play(0.0, 0.0f, 0.7);
    }

    // What the RC-5's menus change. Drums off again.
    set("rc5_rhythm", 0.0f);
    auto record = [&](double hz, double seconds)
    {
        tap(BossRC5::Clear);
        play(0.0, 0.0f, 0.1);
        tap(BossRC5::Switch);
        play(hz, 0.2f, seconds);
        tap(BossRC5::Switch);
        play(0.0, 0.0f, 0.05);
    };
    set("rc5_rec_action", 0.0f);
    record(300.0, 1.0);
    if (rc.getState() != State::Overdubbing)
        return fail("REC > DUB");
    play(500.0, 0.2f, 1.0);
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 1.0);
    play(0.0, 0.0f, 1.0);
    if (rc.getState() != State::Playing || std::abs(heard(300.0) - 0.2) > 0.01 || std::abs(heard(500.0) - 0.2) > 0.02)
        return fail("the layer right after recording");
    set("rc5_rec_action", 1.0f);

    set("rc5_dub_mode", 1.0f); // replace: what was there goes away
    dub(700.0);
    play(0.0, 0.0f, 1.0);
    if (heard(300.0) > 0.02 || std::abs(heard(700.0) - 0.2) > 0.02)
        return fail("REPLACE keeps the old phrase");
    set("rc5_dub_mode", 0.0f);

    set("rc5_measure", 1.0f); // closes by itself after one bar of 2 s
    tap(BossRC5::Clear);
    play(0.0, 0.0f, 0.1);
    tap(BossRC5::Switch);
    play(300.0, 0.2f, 2.5);
    if (rc.getState() != State::Playing || std::abs(rc.getLoopSeconds() - 2.0f) > 0.0001f)
        return fail("MEASURE");
    set("rc5_measure", 0.0f);

    set("rc5_auto_rec", 1.0f);
    tap(BossRC5::Clear);
    play(0.0, 0.0f, 0.1);
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 0.5);
    if (rc.getState() != State::Standby)
        return fail("AUTO REC does not wait");
    play(300.0, 0.2f, 0.5);
    if (rc.getState() != State::Recording || std::abs(rc.getLoopSeconds() - 0.5f) > 0.01f)
        return fail("AUTO REC does not start with the note");
    set("rc5_auto_rec", 0.0f);

    set("rc5_oneshot", 1.0f);
    record(300.0, 0.5);
    play(0.0, 0.0f, 0.7);
    if (rc.getState() != State::Stopped)
        return fail("1SHOT does not stop by itself");
    set("rc5_oneshot", 0.0f);

    // Reverse: a rising note comes out falling. Half of the phrase at 300, half at 500 Hz.
    tap(BossRC5::Clear);
    play(0.0, 0.0f, 0.1);
    tap(BossRC5::Switch);
    play(300.0, 0.2f, 0.5);
    play(500.0, 0.2f, 0.5);
    set("rc5_reverse", 1.0f);
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 0.4);
    if (heard(500.0) < 0.15 || heard(300.0) > 0.03)
        return fail("REVERSE");
    set("rc5_reverse", 0.0f);

    set("rc5_stop_mode", 2.0f); // to the end of the phrase
    record(300.0, 1.0);
    tap(BossRC5::Stop);
    play(0.0, 0.0f, 0.5);
    if (rc.getState() != State::Playing || !rc.isEnding())
        return fail("LOOP END stops too early");
    play(0.0, 0.0f, 0.6);
    if (rc.getState() != State::Stopped)
        return fail("LOOP END does not stop");
    set("rc5_stop_mode", 1.0f); // fade out over one bar, 2 s
    record(300.0, 1.0);
    tap(BossRC5::Stop);
    play(0.0, 0.0f, 1.0);
    const double halfWay = heard(300.0);
    play(0.0, 0.0f, 1.1);
    if (halfWay < 0.08 || halfWay > 0.19 || rc.getState() != State::Stopped)
        return fail("FADE OUT (" + juce::String(halfWay) + ")");
    set("rc5_stop_mode", 0.0f);

    set("rc5_rec_count", 1.0f);
    tap(BossRC5::Clear);
    play(0.0, 0.0f, 0.1);
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 1.9);
    if (rc.getState() != State::CountIn || out.getMagnitude(0, out.getNumSamples()) < 0.02f)
        return fail("REC COUNT");
    play(0.0, 0.0f, 0.2);
    if (rc.getState() != State::Recording)
        return fail("REC COUNT does not hand over");
    set("rc5_rec_count", 0.0f);

    // Rhythm waiting for the loop: in with it, out with it.
    tap(BossRC5::Clear);
    set("rc5_rhythm", 2.0f);
    set("rc5_rhythm_stop", 1.0f);
    play(0.0, 0.0f, 0.5);
    if (rc.isRhythmPlaying())
        return fail("READY plays on its own");
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 1.9);
    if (!rc.isRhythmPlaying())
        return fail("READY does not start with the loop");
    tap(BossRC5::Switch);
    play(0.0, 0.0f, 1.2);
    tap(BossRC5::Stop);
    play(0.0, 0.0f, 0.1);
    if (rc.isRhythmPlaying())
        return fail("LOOP STOP leaves the rhythm running");
    tap(BossRC5::Clear);
    set("rc5_rhythm_stop", 0.0f);

    // Every pattern, kit and beat: sound, within range, and the bar has the right length.
    set("rc5_rhythm", 1.0f);
    for (int i = 0; i < rhythm::kNumPatterns; ++i)
    {
        set("rc5_beat_pattern", static_cast<float>(i));
        set("rc5_kit", static_cast<float>(i % rhythm::NumKits));
        set("rc5_variation", static_cast<float>(i % 2));
        set("rc5_part4", 1.0f);
        play(0.0, 0.0f, 0.02);
        play(0.0, 0.0f, 2.0);
        const float top = out.getMagnitude(0, out.getNumSamples());
        if (i + 1 < rhythm::kNumPatterns ? (top < 0.03f || top > 0.95f) : false)
            return fail("pattern " + juce::String(i + 1) + " peaks at " + juce::String(top));
    }
    set("rc5_beat_pattern", 0.0f);
    for (int b = 0; b < 17; ++b)
    {
        set("rc5_beat", static_cast<float>(b));
        set("rc5_measure", 1.0f);
        tap(BossRC5::Clear);
        play(0.0, 0.0f, 0.1);
        tap(BossRC5::Switch);
        play(0.0, 0.0f, 4.0);
        const auto beat = rhythm::beatAt(b);
        if (std::abs(rc.getLoopSeconds() - beat.count * (beat.unit == 8 ? 0.25f : 0.5f)) > 0.001f)
            return fail("a bar of " + juce::String(beat.count) + "/" + juce::String(beat.unit) + " lasts " + juce::String(rc.getLoopSeconds()));
    }
    set("rc5_rhythm", 0.0f);

    // Saving and loading keep the phrase bit by bit.
    set("rc5_measure", 0.0f);
    record(300.0, 1.0);
    juce::CriticalSection lock;
    const auto saved = rc.copyPhrase(lock);
    tap(BossRC5::Clear);
    play(0.0, 0.0f, 0.1);
    rc.replacePhrase(lock, saved);
    const auto again = rc.copyPhrase(lock);
    if (saved.getNumSamples() != 48000 || again.getNumSamples() != 48000 || saved.getMagnitude(0, 48000) < 0.19f)
        return fail("copy of the phrase");
    for (int i = 0; i < 48000; ++i)
        if (!juce::exactlyEqual(saved.getSample(0, i), again.getSample(0, i)))
            return fail("the phrase changed after saving and loading");

    std::cout << "[PASS] Looper (record, overdub, undo and redo, hold, double tap, clear, bar length, every RC-5 mode, 57 patterns, save and load)\n";
    return true;
}

// ---------------------------------------------------------------------------------------------
// NAM: load a factory capture shipped in the repository and verify the sample-rate conversion.
// The capture is trained at 48 kHz; at 44.1 / 96 kHz it must sound the same (similar level and
// brightness), not be fed at the wrong rate.
// ---------------------------------------------------------------------------------------------
struct NamRunResult
{
    bool ok = false;
    float rms = 0.0f;
    float zeroCrossRateHz = 0.0f; // proxy for brightness / harmonic content
};

static NamRunResult runNamAt(const juce::File& model, double sr, int blockSize)
{
    NamRunResult r;
    BossBD2Sim::DSP::NamProcessor nam;
    nam.prepare(sr, blockSize, 2);
    if (!nam.loadModel(model))
        return r;
    nam.setBypassed(false);
    nam.reset();

    const int total   = static_cast<int>(sr * 1.0);
    const int skip    = static_cast<int>(sr * 0.25);
    const double inc  = 2.0 * std::numbers::pi * 220.0 / sr;
    double phase      = 0.0, sumSq = 0.0;
    int counted = 0, crossings = 0;
    float prev = 0.0f;
    juce::AudioBuffer<float> buf(2, blockSize);
    for (int done = 0; done < total; done += blockSize)
    {
        const int n = std::min(blockSize, total - done);
        buf.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.2f * static_cast<float>(std::sin(phase));
            phase += inc;
            buf.setSample(0, i, x);
            buf.setSample(1, i, x);
        }
        nam.process(buf);
        for (int i = 0; i < n; ++i)
        {
            const float v = buf.getSample(0, i);
            if (!std::isfinite(v))
                return r;
            if (done + i >= skip)
            {
                sumSq += static_cast<double>(v) * v;
                if ((v >= 0.0f) != (prev >= 0.0f))
                    ++crossings;
                ++counted;
            }
            prev = v;
        }
    }
    r.ok = counted > 0;
    r.rms = static_cast<float>(std::sqrt(sumSq / std::max(1, counted)));
    r.zeroCrossRateHz = static_cast<float>(0.5 * crossings * sr / std::max(1, counted));
    return r;
}

static int testNamSampleRateConversion()
{
    const juce::File model = juce::File(BOSS_SOURCE_DIR)
                                 .getChildFile("Resources/NAM/FenderTwin67_SRV/BF_TWIN_67_clean_Lenny_Dirty_Pool.nam");
    if (!model.existsAsFile())
    {
        std::cerr << "[FAIL] NamProcessor: factory capture missing at " << model.getFullPathName() << "\n";
        return 0;
    }

    const auto ref = runNamAt(model, 48000.0, 256);
    if (!ref.ok || ref.rms < 1.0e-4f)
    {
        std::cerr << "[FAIL] NamProcessor: native 48 kHz run produced no signal\n";
        return 0;
    }

    struct Case { double sr; int block; };
    const Case cases[] = { { 44100.0, 256 }, { 96000.0, 512 }, { 88200.0, 64 }, { 44100.0, 1 } };
    for (const auto& c : cases)
    {
        const auto r = runNamAt(model, c.sr, c.block);
        const float levelDb = juce::Decibels::gainToDecibels(r.rms / ref.rms);
        const float brightRatio = r.zeroCrossRateHz / std::max(1.0f, ref.zeroCrossRateHz);
        if (!r.ok || std::abs(levelDb) > 1.5f || brightRatio < 0.85f || brightRatio > 1.15f)
        {
            std::cerr << "[FAIL] NamProcessor SRC @" << c.sr << " Hz/" << c.block << ": level " << levelDb
                      << " dB, brightness ratio " << brightRatio << "\n";
            return 0;
        }
    }
    std::cout << "[PASS] NamProcessor (48k ref rms=" << ref.rms << "; 44.1k/88.2k/96k within 1.5 dB and 15% brightness)\n";
    return 1;
}

/** Turning a drive or amp on must not jump the volume, whatever its gain knob. */
static bool testLoudnessMatch()
{
    using namespace BossBD2Sim::DSP;
    constexpr int kLength = 48000 * 2;

    // Plucked strings (Karplus-Strong) peaking at -12 dBFS, like a guitar into the interface.
    std::vector<float> guitar;
    juce::Random random(7);
    for (const double hz : { 110.0, 146.8, 196.0, 220.0, 261.6, 329.6, 392.0, 440.0 })
    {
        std::vector<float> string(static_cast<std::size_t>(kSampleRate / hz));
        float smooth = 0.0f, previous = 0.0f;
        for (auto& s : string)
            s = smooth += 0.45f * (random.nextFloat() * 2.0f - 1.0f - smooth);
        for (int i = 0; i < kLength / 8; ++i)
        {
            auto& s       = string[static_cast<std::size_t>(i) % string.size()];
            const float x = s;
            s             = 0.4985f * (x + previous);
            previous      = x;
            guitar.push_back(x);
        }
    }
    float peak = 0.0f;
    for (const float s : guitar)
        peak = std::max(peak, std::abs(s));
    for (auto& s : guitar)
        s *= 0.25f / peak;

    // Loudness change in dB, with the K-weighting of ITU-R BS.1770.
    auto changeDb = [&](IPedalEffect& pedal)
    {
        auto energy = [](const std::vector<float>& x)
        {
            juce::dsp::IIR::Filter<double> shelf(juce::dsp::IIR::Coefficients<double>::makeHighShelf(kSampleRate, 1500.0, 0.707, 1.585));
            juce::dsp::IIR::Filter<double> lowCut(juce::dsp::IIR::Coefficients<double>::makeHighPass(kSampleRate, 38.0, 0.5));
            double sum = 0.0;
            for (const float s : x)
            {
                const double y = lowCut.processSample(shelf.processSample(static_cast<double>(s)));
                sum += y * y;
            }
            return sum;
        };
        std::vector<float> out = guitar;
        juce::AudioBuffer<float> buf(2, kBlockSize);
        pedal.reset();
        for (int off = 0; off + kBlockSize <= kLength; off += kBlockSize)
        {
            for (int ch = 0; ch < 2; ++ch)
                buf.copyFrom(ch, 0, guitar.data() + off, kBlockSize);
            pedal.process(buf);
            std::copy_n(buf.getReadPointer(0), kBlockSize, out.begin() + off);
        }
        return static_cast<float>(10.0 * std::log10(energy(out) / energy(guitar)));
    };

    BossOD1 od1;
    BossSD1 sd1;
    BossSD1w sd1w;
    BossIR2 ir2;
    for (IPedalEffect* p : { static_cast<IPedalEffect*>(&od1), static_cast<IPedalEffect*>(&sd1),
                             static_cast<IPedalEffect*>(&sd1w), static_cast<IPedalEffect*>(&ir2) })
    {
        p->prepare(kSampleRate, kBlockSize, 2);
    }
    od1.setBypassed(false);
    sd1.setBypassed(false);
    sd1w.setBypassed(false);
    ir2.setBypassed(false);

    bool ok     = true;
    float worst = 0.0f;
    auto check  = [&](const char* name, float knob, IPedalEffect& pedal)
    {
        const float db = changeDb(pedal);
        worst          = std::max(worst, std::abs(db));
        if (!(std::abs(db) <= 3.0f))
        {
            std::cerr << "[FAIL] LoudnessMatch: " << name << " at gain " << knob << " changes the volume by " << db << " dB\n";
            ok = false;
        }
    };
    for (const float knob : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
    {
        od1.setDrive(knob);
        sd1.setDrive(knob);
        sd1w.setDrive(knob);
        check("OD-1", knob, od1);
        check("SD-1", knob, sd1);
        check("SD-1W", knob, sd1w);
        ir2.setGain(knob);
        for (const auto type : { BossIR2::Type::Clean, BossIR2::Type::Rfier })
            for (const bool channelB : { false, true })
            {
                ir2.setType(type);
                ir2.setChannelB(channelB);
                check(channelB ? "IR-2 B" : "IR-2 A", knob, ir2);
            }
    }
    if (ok)
        std::cout << "[PASS] LoudnessMatch (largest change " << worst << " dB)\n";
    return ok;
}

static bool testOutputLimiter()
{
    using BossBD2Sim::DSP::OutputLimiter;
    auto fail = [](const char* what) { std::cerr << "[FAIL] OutputLimiter: " << what << "\n"; return false; };

    OutputLimiter limiter;
    limiter.prepare(kSampleRate);
    juce::AudioBuffer<float> buf(2, kBlockSize), before(2, kBlockSize);
    auto fill = [&](float amplitude)
    {
        for (int i = 0; i < kBlockSize; ++i)
        {
            const float s = amplitude * std::sin(0.05f * static_cast<float>(i));
            buf.setSample(0, i, s);
            buf.setSample(1, i, 0.5f * s);
        }
        before.makeCopyOf(buf);
    };

    fill(0.95f);
    limiter.process(buf);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < kBlockSize; ++i)
            if (buf.getSample(ch, i) != before.getSample(ch, i))
                return fail("changed a signal that was under the ceiling");

    fill(4.0f);
    limiter.process(buf);
    if (buf.getMagnitude(0, kBlockSize) > OutputLimiter::kCeiling + 1.0e-5f)
        return fail("let a peak over the ceiling");
    for (int i = 0; i < kBlockSize; ++i)
        if (std::abs(buf.getSample(1, i) - 0.5f * buf.getSample(0, i)) > 1.0e-5f)
            return fail("moved the stereo image");

    for (int block = 0; block < 100; ++block) // about one second of quiet signal
    {
        fill(0.2f);
        limiter.process(buf);
    }
    if (buf.getSample(0, 100) != before.getSample(0, 100))
        return fail("did not return to the full level");

    std::cout << "[PASS] OutputLimiter\n";
    return true;
}

static bool testHeaderLevelMeter()
{
    using BossBD2Sim::UI::MeterBallistics;
    using BossBD2Sim::UI::PeakTap;
    auto fail = [](const char* what) { std::cerr << "[FAIL] HeaderLevelMeter: " << what << "\n"; return false; };

    auto pluck = [](juce::AudioBuffer<float>& b, int channel, float db)
    {
        b.clear();
        b.setSample(channel, b.getNumSamples() / 2, -juce::Decibels::decibelsToGain(db));
    };

    // A guitar on only one side of the interface, at levels from hot to very quiet, must read true
    // (the previous meter ignored anything below about -50 dBFS).
    juce::AudioBuffer<float> block(2, 128);
    for (int channel = 0; channel < 2; ++channel)
    {
        for (const float db : { -6.0f, -30.0f, -50.0f, -55.0f, -65.0f })
        {
            PeakTap tap;
            MeterBallistics meter;
            pluck(block, channel, db);
            tap.pushBlock(block);
            block.clear();
            for (int i = 0; i < 12; ++i) // the pluck is over before the screen refreshes
                tap.pushBlock(block);
            if (!meter.tick(tap.take()))
                return fail("a new signal did not ask for a redraw");
            if (std::abs(meter.getDb() - db) > 0.1f)
                return fail("wrong reading for a one-channel signal");
            if (db > MeterBallistics::kBarBottomDb && meter.getBarFraction() <= 0.0f)
                return fail("bar empty with a signal present");
        }
    }

    // Input muted: the processor clears the buffer before the tap, so the meter stays silent.
    PeakTap tap;
    MeterBallistics meter;
    block.clear();
    tap.pushBlock(block);
    if (meter.tick(tap.take()) || !meter.isSilent())
        return fail("silence must read as silence");

    // One refresh without audio (large buffers) holds the reading; stopped audio falls to silence.
    pluck(block, 0, -20.0f);
    tap.pushBlock(block);
    meter.tick(tap.take());
    meter.tick(tap.take());
    if (std::abs(meter.getDb() + 20.0f) > 0.1f)
        return fail("meter flickered when a refresh had no new audio");
    bool lastRedraw = false;
    int ticksToSilence = 0;
    while (!meter.isSilent() && ticksToSilence < 300)
    {
        lastRedraw = meter.tick(tap.take());
        ++ticksToSilence;
    }
    if (!meter.isSilent() || !lastRedraw)
        return fail("meter must fall to silence and redraw once there");

    std::cout << "[PASS] HeaderLevelMeter (one-channel input read from -6 to -65 dBFS; falls to silence in "
              << ticksToSilence << " ticks)\n";
    return true;
}

bool testSongPresets()
{
    using BossBD2Sim::Presets::PresetManager;
    const auto fail = [](const juce::String& what)
    {
        std::cerr << "[FAIL] SongPresets: " << what << "\n";
        return false;
    };

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("jp_songs", "");
    DummyAPVTSProcessor proc;
    PresetManager pm(proc.apvts, tempDir);

    juce::StringArray names, finishedArtists;
    juce::String artist;
    const auto& songs = BossBD2Sim::Presets::getSongPresets();
    for (std::size_t i = 0; i < songs.size(); ++i)
    {
        const auto& song        = songs[i];
        const int factoryIndex  = PresetManager::kNumCoreFactoryPresets + static_cast<int>(i);
        const auto& name        = pm.getFactoryPresets()[static_cast<std::size_t>(factoryIndex)].name;
        const auto songArtist   = juce::String::fromUTF8(song.artist);

        // Sessions find a factory preset by name; the menu builds one submenu per run of the same artist
        if (names.contains(name))
            return fail("repeated name " + name);
        names.add(name);
        if (songArtist != artist)
        {
            if (finishedArtists.contains(songArtist))
                return fail("songs of the same artist are not together: " + songArtist);
            finishedArtists.add(artist);
            artist = songArtist;
        }
        if (std::abs(song.outputGainDb) > 12.0f)
            return fail("output gain out of range in " + name);

        if (!pm.loadFactoryPreset(factoryIndex, true) || pm.getCurrentSong() != &song)
            return fail("could not load " + name);
        if (pm.countActivePedals() < 1)
            return fail("no active pedal in " + name);

        for (const auto& [id, value] : song.values)
        {
            const auto* raw = proc.apvts.getRawParameterValue(id);
            if (raw == nullptr || std::abs(raw->load() - value) > 0.051f)
                return fail(juce::String(id) + " was not applied in " + name);
        }
        if (pm.getCurrentHostProgramIndex() >= PresetManager::kNumCoreFactoryPresets)
            return fail("a song leaked into the host program list");
    }

    // A saved session comes back as the same song
    const auto state = pm.createStateXml();
    const auto* last = pm.getCurrentSong();
    pm.loadInitPreset(true);
    if (pm.getCurrentSong() != nullptr || !pm.applyXmlState(*state) || pm.getCurrentSong() != last || pm.isDirty())
        return fail("session round trip lost the song");

    tempDir.deleteRecursively();
    std::cout << "[PASS] SongPresets: " << songs.size() << " songs\n";
    return true;
}

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceInit;
    bool allPassed = true;
    allPassed &= testNumericalStability();
    allPassed &= testBypassAndLatencyAlignment();
    allPassed &= testDynamicCleanup();
    allPassed &= testToneStackCurve();
    allPassed &= testOversamplingAliasing();
    allPassed &= testPedalboardChainIntegration();
    allPassed &= testWazaModeVoicing();
    allPassed &= testCE2wChorusAndChain();
    allPassed &= testDM2wDelayAndFullChain();
    allPassed &= testCP1XCompressorAndFourPedalChain();
    allPassed &= testTU3wBP1wAndSixPedalChain();
    allPassed &= testPX1PlugoutAndSevenPedalChain();
    allPassed &= testXS1PolyShifterAndEightPedalChain();
    allPassed &= testDC2wDimensionCAndModChain();
    allPassed &= testRT2RotaryEnsembleAndModChain();
    allPassed &= testMO2MultiOvertoneAndModChain();
    allPassed &= testPresetManagerV2();
    allPassed &= testSongPresets();
    allPassed &= testModularBoardSprint21();
    allPassed &= testBossRV6Reverb();
    allPassed &= testAmpCabAndFxLoopSprint23();
    allPassed &= testAcousticPackSprint31();
    allPassed &= testBassPackPartA();
    allPassed &= testBassPackPartB();
    allPassed &= testStudioUtilitiesSprint33();
    allPassed &= testBossIR2AmpAndCab();
    allPassed &= testBossOverdriveTriplet();
    allPassed &= testBossIR200DualIRAndBass();

    allPassed &= testLoudnessMatch();
    allPassed &= testOutputLimiter();
    allPassed &= testHeaderLevelMeter();
    allPassed &= testHostRatesAndBlockSizes();
    allPassed &= testExtraPedals();
    allPassed &= testEffectsExpander();
    allPassed &= testSecondWave();
    allPassed &= testLooper();
    allPassed &= testLoopMemories();
    allPassed &= testEx4Memories();
    allPassed &= (testNamSampleRateConversion() == 1);

    return allPassed ? 0 : 1;
}
