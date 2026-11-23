#include "BossNS1X.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossNS1X::Biquad::setHighPass(double sr, double f, double q) noexcept
{
    const double w = 2.0 * std::numbers::pi * f / sr;
    const double c = std::cos(w), alpha = std::sin(w) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 + c) * 0.5) / a0;
    b1 = -(1.0 + c) / a0;
    b2 = b0;
    a1 = (-2.0 * c) / a0;
    a2 = (1.0 - alpha) / a0;
}

void BossNS1X::Biquad::setLowPass(double sr, double f, double q) noexcept
{
    const double w = 2.0 * std::numbers::pi * std::min(f, sr * 0.45) / sr;
    const double c = std::cos(w), alpha = std::sin(w) / (2.0 * q);
    const double a0 = 1.0 + alpha;
    b0 = ((1.0 - c) * 0.5) / a0;
    b1 = (1.0 - c) / a0;
    b2 = b0;
    a1 = (-2.0 * c) / a0;
    a2 = (1.0 - alpha) / a0;
}

void BossNS1X::prepare(double sr, int, int numChannels)
{
    sampleRate     = std::max(8000.0, sr);
    numChannelsCfg = std::max(1, numChannels);
    wetMixSmooth.reset(sampleRate, 0.008);
    keyHP.setHighPass(sampleRate, 85.0, 0.7071);
    keyLP.setLowPass(sampleRate, 6000.0, 0.7071);
    envAttackCoeff  = static_cast<float>(std::exp(-1.0 / (0.0008 * sampleRate)));
    envReleaseCoeff = static_cast<float>(std::exp(-1.0 / (0.040 * sampleRate)));
    gainAttackCoeff = static_cast<float>(std::exp(-1.0 / (0.0015 * sampleRate)));
    reset();
}

void BossNS1X::reset()
{
    keyHP.reset();
    keyLP.reset();
    envelope = 0.0;
    gain     = 1.0f;
    open     = true;
    reductionDb.store(0.0f, std::memory_order_relaxed);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossNS1X::setThresholdDb(float db) noexcept { thresholdDb.store(juce::jlimit(-75.0f, -15.0f, db), std::memory_order_relaxed); }
void BossNS1X::setDecayMs(float ms) noexcept     { decayMs.store(juce::jlimit(20.0f, 800.0f, ms), std::memory_order_relaxed); }
void BossNS1X::setDampDb(float db) noexcept      { dampDb.store(juce::jlimit(-60.0f, 0.0f, db), std::memory_order_relaxed); }
void BossNS1X::setMode(int m) noexcept           { mode.store(juce::jlimit(0, 2, m), std::memory_order_relaxed); }
void BossNS1X::setKeySource(int s) noexcept      { keySource.store(juce::jlimit(0, 1, s), std::memory_order_relaxed); }

void BossNS1X::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossNS1X::process(juce::AudioBuffer<float>& buffer)
{
    const int n  = buffer.getNumSamples();
    const int nc = std::min(buffer.getNumChannels(), 2);
    if (n <= 0 || nc <= 0)
        return;

    if (bypassed && !wetMixSmooth.isSmoothing())
    {
        reductionDb.store(0.0f, std::memory_order_relaxed);
        return;
    }

    const float thrOpen  = thresholdDb.load(std::memory_order_relaxed);
    const float thrClose = thrOpen - 3.0f; // 3 dB hysteresis
    const int   m        = mode.load(std::memory_order_relaxed);
    const float damp     = dampDb.load(std::memory_order_relaxed);
    const float dMs      = decayMs.load(std::memory_order_relaxed);

    float closedGain = 1.0f;
    float effDecayMs = dMs;
    switch (m)
    {
        case 0:  closedGain = juce::Decibels::decibelsToGain(damp, -80.0f); break;
        case 1:  closedGain = juce::Decibels::decibelsToGain(-80.0f);       break;
        default: closedGain = 0.0f; effDecayMs = std::min(dMs, 30.0f);      break;
    }
    const float gainReleaseCoeff = static_cast<float>(std::exp(-1.0 / (0.001 * static_cast<double>(effDecayMs) * sampleRate)));

    // Key source selection (4CM = pre-board input, read-only)
    const juce::AudioBuffer<float>* key = &buffer;
    if (keySource.load(std::memory_order_relaxed) == 1)
    {
        if (const auto* ext = externalKey.load(std::memory_order_acquire))
            if (ext->getNumSamples() >= n && ext->getNumChannels() >= 1)
                key = ext;
    }
    const int kc = std::min(key->getNumChannels(), 2);

    float minGain = 1.0f;
    for (int i = 0; i < n; ++i)
    {
        // Band-pass the (signed) mono key, then rectify
        double mono = 0.0;
        for (int c = 0; c < kc; ++c)
            mono += static_cast<double>(key->getSample(c, i));
        mono /= static_cast<double>(kc);
        const double bp  = keyLP.process(keyHP.process(mono));
        const double rect = std::abs(bp);
        const double coeff = (rect > envelope) ? envAttackCoeff : envReleaseCoeff;
        envelope = rect + coeff * (envelope - rect);
        if (envelope < 1e-12)
            envelope = 0.0;

        const float envDb = (envelope > 1e-9) ? static_cast<float>(20.0 * std::log10(envelope)) : -200.0f;
        if (open)
        {
            if (envDb < thrClose) open = false;
        }
        else if (envDb > thrOpen)
        {
            open = true;
        }

        const float target = open ? 1.0f : closedGain;
        const float c      = (target > gain) ? gainAttackCoeff : gainReleaseCoeff;
        gain = target + c * (gain - target);
        if (gain < 1e-6f && target == 0.0f)
            gain = 0.0f;
        minGain = std::min(minGain, gain);

        const float wet = wetMixSmooth.getNextValue();
        for (int ch = 0; ch < nc; ++ch)
        {
            const float dry = buffer.getSample(ch, i);
            buffer.setSample(ch, i, dry + wet * (dry * gain - dry));
        }
    }

    const float red = (gain > 1e-5f) ? -20.0f * std::log10(gain) : 80.0f;
    reductionDb.store(std::min(80.0f, red), std::memory_order_relaxed);
}

} // namespace BossBD2Sim::DSP
