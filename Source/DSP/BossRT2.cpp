#include "BossRT2.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossRT2::prepare(double sampleRate, int /*maxBlockSize*/, int /*numChannels*/)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    hornDelay.assign(kDelaySize, 0.0f);
    drumDelay.assign(kDelaySize, 0.0f);

    levelSmoother.reset(currentSampleRate, 0.015);
    driveSmoother.reset(currentSampleRate, 0.015);
    bypassMixSmoother.reset(currentSampleRate, 0.008);

    levelSmoother.setCurrentAndTargetValue(0.55f);
    driveSmoother.setCurrentAndTargetValue(0.30f);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    reset();
}

void BossRT2::reset()
{
    std::fill(hornDelay.begin(), hornDelay.end(), 0.0f);
    std::fill(drumDelay.begin(), drumDelay.end(), 0.0f);
    writePos      = 0;
    hornRateHz    = 0.8f;
    drumRateHz    = 0.65f;
    hornPhase     = 0.0f;
    drumPhase     = 0.25f;
    lpCrossState  = 0.0f;
    hornToneState = 0.0f;
    uiHornPhase.store(hornPhase, std::memory_order_relaxed);
    uiDrumPhase.store(drumPhase, std::memory_order_relaxed);
    bypassMixSmoother.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossRT2::setLevel(float newLevel) noexcept
{
    levelSmoother.setTargetValue(juce::jlimit(0.0f, 1.0f, newLevel));
}

void BossRT2::setDrive(float newDrive) noexcept
{
    driveSmoother.setTargetValue(juce::jlimit(0.0f, 1.0f, newDrive));
}

void BossRT2::setSlowSpeed(float newSlowNorm) noexcept
{
    slowNorm = juce::jlimit(0.0f, 1.0f, newSlowNorm);
}

void BossRT2::setFastSpeed(float newFastNorm) noexcept
{
    fastNorm = juce::jlimit(0.0f, 1.0f, newFastNorm);
}

void BossRT2::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    bypassMixSmoother.setTargetValue(bypassed ? 0.0f : 1.0f);
}

float BossRT2::readLinear(const std::vector<float>& buf, float exactPos) noexcept
{
    const float wrapped = std::fmod(exactPos, static_cast<float>(kDelaySize));
    const float pos     = (wrapped < 0.0f) ? (wrapped + static_cast<float>(kDelaySize)) : wrapped;
    const int i0        = static_cast<int>(pos) & kDelayMask;
    const int i1        = (i0 + 1) & kDelayMask;
    const float frac    = pos - std::floor(pos);
    return buf[static_cast<std::size_t>(i0)] * (1.0f - frac)
         + buf[static_cast<std::size_t>(i1)] * frac;
}

void BossRT2::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
    const float sr         = static_cast<float>(currentSampleRate);

    // 800 Hz crossover between Drum (low) and Horn (high)
    const float crossAlpha = 1.0f - std::exp(-kTwoPi * 800.0f / sr);

    // Mode voicings (official BOSS RT-2 Mode I / II / III)
    float hornLpfHz   = 4800.0f;
    float stereoWidth = 0.72f;
    float driveScale  = 1.00f;
    float modScale    = 1.00f;
    float drumMix     = 0.68f;
    if (mode == Mode::Bright147)
    {
        hornLpfHz   = 7600.0f;
        stereoWidth = 0.88f;
        driveScale  = 1.05f;
        modScale    = 1.05f;
        drumMix     = 0.58f;
    }
    else if (mode == Mode::WideStudio)
    {
        hornLpfHz   = 10500.0f;
        stereoWidth = 0.96f;
        driveScale  = 1.35f;
        modScale    = 1.25f;
        drumMix     = 0.62f;
    }
    const float hornLpfA = 1.0f - std::exp(-kTwoPi * hornLpfHz / sr);

    // Target horn and drum speeds (Hz)
    const float targetHornHz = fastActive ? (4.5f + fastNorm * 3.3f) : (0.45f + slowNorm * 0.95f);
    const float targetDrumHz = targetHornHz * 0.82f;

    // Mechanical inertia time constants (horn ~0.80 s, drum ~2.20 s)
    const float hornInertia = 1.0f - std::exp(-1.0f / (0.80f * sr));
    const float drumInertia = 1.0f - std::exp(-1.0f / (2.20f * sr));

    for (int n = 0; n < numSamples; ++n)
    {
        const float mix = bypassMixSmoother.getNextValue();
        const float lvl = 0.45f + 1.10f * levelSmoother.getNextValue();
        const float drv = driveSmoother.getNextValue();

        hornRateHz += hornInertia * (targetHornHz - hornRateHz);
        drumRateHz += drumInertia * (targetDrumHz - drumRateHz);

        hornPhase += hornRateHz / sr;
        if (hornPhase >= 1.0f) hornPhase -= 1.0f;

        drumPhase += drumRateHz / sr;
        if (drumPhase >= 1.0f) drumPhase -= 1.0f;

        const float inL  = buffer.getSample(0, n);
        const float inR  = (numChannels > 1) ? buffer.getSample(1, n) : inL;
        const float mono = 0.5f * (inL + inR);

        // Warm rotary tube preamp drive
        const float preGain = 1.0f + drv * 4.5f * driveScale;
        const float driven  = std::tanh(mono * preGain) / std::tanh(std::max(1.0f, preGain * 0.75f));

        // 800 Hz crossover
        lpCrossState += crossAlpha * (driven - lpCrossState);
        const float drumIn = lpCrossState;
        const float hornIn = driven - lpCrossState;

        hornToneState += hornLpfA * (hornIn - hornToneState);

        hornDelay[static_cast<std::size_t>(writePos)] = hornToneState;
        drumDelay[static_cast<std::size_t>(writePos)] = drumIn;

        const float hAng = kTwoPi * hornPhase;
        const float dAng = kTwoPi * drumPhase;

        // Doppler delay modulation (scaled by mode)
        const float hDelL = (1.6f + 0.85f * modScale * std::sin(hAng)) * 0.001f * sr;
        const float hDelR = (1.6f + 0.85f * modScale * std::cos(hAng)) * 0.001f * sr;
        const float dDelL = (2.2f + 0.45f * modScale * std::sin(dAng)) * 0.001f * sr;
        const float dDelR = (2.2f + 0.45f * modScale * std::cos(dAng)) * 0.001f * sr;

        const float hornL = readLinear(hornDelay, static_cast<float>(writePos) - hDelL)
                          * (1.0f + 0.34f * stereoWidth * std::cos(hAng));
        const float hornR = readLinear(hornDelay, static_cast<float>(writePos) - hDelR)
                          * (1.0f - 0.34f * stereoWidth * std::sin(hAng));

        const float drumL = readLinear(drumDelay, static_cast<float>(writePos) - dDelL)
                          * (1.0f + 0.22f * stereoWidth * std::cos(dAng));
        const float drumR = readLinear(drumDelay, static_cast<float>(writePos) - dDelR)
                          * (1.0f - 0.22f * stereoWidth * std::sin(dAng));

        const float activeL = (hornL * 0.62f + drumL * drumMix) * lvl;
        const float activeR = (hornR * 0.62f + drumR * drumMix) * lvl;

        buffer.setSample(0, n, inL * (1.0f - mix) + activeL * mix);
        if (numChannels > 1)
            buffer.setSample(1, n, inR * (1.0f - mix) + activeR * mix);

        writePos = (writePos + 1) & kDelayMask;
    }

    uiHornPhase.store(hornPhase, std::memory_order_relaxed);
    uiDrumPhase.store(drumPhase, std::memory_order_relaxed);
}

} // namespace BossBD2Sim::DSP
