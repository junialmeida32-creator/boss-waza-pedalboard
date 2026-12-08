#include "BossTU3w.h"
#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossTU3w::prepare(double sampleRate, int /*maxBlockSize*/, int numChannels)
{
    currentSampleRate  = std::max(8000.0, sampleRate);
    currentNumChannels = juce::jlimit(1, 2, numChannels);
    decimFactor        = std::max(1, static_cast<int>(std::round(currentSampleRate / 24000.0)));

    analysisRing.assign(kAnalysisSize, 0.0f);
    yinBuffer.assign(kAnalysisSize / 2, 0.0f);

    passGainSmooth.reset(currentSampleRate, 0.008); // 8 ms clickless mute/unmute
    passGainSmooth.setCurrentAndTargetValue(bypassed ? 1.0f : 0.0f);

    reset();
}

void BossTU3w::reset()
{
    std::fill(analysisRing.begin(), analysisRing.end(), 0.0f);
    std::fill(yinBuffer.begin(), yinBuffer.end(), 0.0f);
    ringWritePos    = 0;
    samplesSinceHop = 0;
    decimCounter    = 0;
    decimAccum      = 0.0f;
    candidateNote   = -1;
    candidateCount  = 0;
    lockedNote      = -1;
    lockedMidi      = -1;
    smoothedCents   = 0.0f;
    holdFrames      = 0;

    detectedNoteIndex.store(-1, std::memory_order_relaxed);
    detectedMidiNote.store(-1, std::memory_order_relaxed);
    detectedCents.store(0.0f, std::memory_order_relaxed);
    signalPresent.store(false, std::memory_order_relaxed);
}

void BossTU3w::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    // Active tuner (bypassed == false) mutes output; bypassed == true passes audio cleanly
    passGainSmooth.setTargetValue(bypassed ? 1.0f : 0.0f);
}

void BossTU3w::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    const auto* inL = buffer.getReadPointer(0);
    const auto* inR = (numChannels > 1) ? buffer.getReadPointer(1) : nullptr;

    if (!bypassed && !analysisRing.empty())
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float mono = (inR != nullptr) ? 0.5f * (inL[i] + inR[i]) : inL[i];
            decimAccum += mono;
            if (++decimCounter >= decimFactor)
            {
                analysisRing[static_cast<size_t>(ringWritePos)] = decimAccum / static_cast<float>(decimFactor);
                ringWritePos = (ringWritePos + 1) % kAnalysisSize;
                decimAccum   = 0.0f;
                decimCounter = 0;

                if (++samplesSinceHop >= 256)
                {
                    samplesSinceHop = 0;
                    analyzePitch();
                }
            }
        }
    }

    if (bypassed && ! passGainSmooth.isSmoothing())
        return;

    auto* outL = buffer.getWritePointer(0);
    auto* outR = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = passGainSmooth.getNextValue();
        outL[i] *= g;
        if (outR != nullptr)
            outR[i] *= g;
    }
}

void BossTU3w::analyzePitch()
{
    const int halfN = kAnalysisSize / 2;
    if (static_cast<int>(yinBuffer.size()) < halfN)
        return;

    // 1. Check RMS level to avoid false triggers on noise floor
    double energy = 0.0;
    for (int i = 0; i < kAnalysisSize; ++i)
    {
        const float s = analysisRing[static_cast<size_t>(i)];
        energy += static_cast<double>(s) * static_cast<double>(s);
    }
    const float rms = static_cast<float>(std::sqrt(energy / static_cast<double>(kAnalysisSize)));
    if (rms < 0.0015f)
    {
        if (holdFrames > 0)
        {
            --holdFrames;
        }
        else
        {
            lockedNote     = -1;
            lockedMidi     = -1;
            candidateNote  = -1;
            candidateCount = 0;
            detectedMidiNote.store(-1, std::memory_order_relaxed);
            signalPresent.store(false, std::memory_order_relaxed);
        }
        return;
    }

    // 2. YIN difference function + cumulative mean normalized difference (on decimated rate ~24 kHz -> down to 26 Hz B0)
    const double effSr = currentSampleRate / static_cast<double>(decimFactor);
    const int minTau   = std::max(6, static_cast<int>(effSr / 1400.0));
    const int maxTau   = std::min(halfN - 2, static_cast<int>(effSr / 26.0));

    auto getSample = [this](int idx) -> float
    {
        return analysisRing[static_cast<size_t>((ringWritePos + idx) % kAnalysisSize)];
    };

    yinBuffer[0] = 1.0f;
    double runningSum = 0.0;
    int bestTau = -1;
    constexpr float kYinThreshold = 0.16f;

    for (int tau = 1; tau <= maxTau; ++tau)
    {
        double diff = 0.0;
        for (int j = 0; j < halfN; ++j)
        {
            const double d = static_cast<double>(getSample(j)) - static_cast<double>(getSample(j + tau));
            diff += d * d;
        }
        runningSum += diff;
        const float cmndf = (runningSum > 1e-12)
                              ? static_cast<float>(diff * static_cast<double>(tau) / runningSum)
                              : 1.0f;
        yinBuffer[static_cast<size_t>(tau)] = cmndf;

        if (tau >= minTau && bestTau < 0 && cmndf < kYinThreshold)
        {
            if (tau + 1 <= maxTau && yinBuffer[static_cast<size_t>(tau)] <= yinBuffer[static_cast<size_t>(tau - 1)])
                bestTau = tau;
        }
    }

    // Refine local minimum
    if (bestTau > 0)
    {
        while (bestTau + 1 <= maxTau
               && yinBuffer[static_cast<size_t>(bestTau + 1)] < yinBuffer[static_cast<size_t>(bestTau)])
        {
            ++bestTau;
        }
    }
    else
    {
        float minVal = 0.35f;
        for (int tau = minTau; tau <= maxTau; ++tau)
        {
            if (yinBuffer[static_cast<size_t>(tau)] < minVal)
            {
                minVal  = yinBuffer[static_cast<size_t>(tau)];
                bestTau = tau;
            }
        }
    }

    if (bestTau <= 1 || bestTau >= maxTau)
    {
        signalPresent.store(false, std::memory_order_relaxed);
        return;
    }

    // Parabolic interpolation for sub-sample cent accuracy
    const float s0 = yinBuffer[static_cast<size_t>(bestTau - 1)];
    const float s1 = yinBuffer[static_cast<size_t>(bestTau)];
    const float s2 = yinBuffer[static_cast<size_t>(bestTau + 1)];
    const float denom = 2.0f * (2.0f * s1 - s2 - s0);
    const float shift = (std::abs(denom) > 1e-6f) ? juce::jlimit(-0.5f, 0.5f, (s2 - s0) / denom) : 0.0f;
    const double freq = effSr / (static_cast<double>(bestTau) + static_cast<double>(shift));

    if (freq < 26.0 || freq > 1400.0)
    {
        signalPresent.store(false, std::memory_order_relaxed);
        return;
    }

    const double midiFloat = 69.0 + 12.0 * std::log2(freq / static_cast<double>(refPitchHz));
    const int nearestMidi  = juce::roundToInt(midiFloat);
    const int noteIdx      = ((nearestMidi % 12) + 12) % 12;
    const float rawCents   = juce::jlimit(-50.0f, 50.0f, static_cast<float>((midiFloat - static_cast<double>(nearestMidi)) * 100.0));

    // Note lock hysteresis + smooth cent ballistics
    if (noteIdx == lockedNote)
    {
        smoothedCents = 0.35f * rawCents + 0.65f * smoothedCents;
        lockedMidi     = nearestMidi;
        candidateNote  = noteIdx;
        candidateCount = 2;
    }
    else
    {
        if (noteIdx == candidateNote)
            ++candidateCount;
        else
        {
            candidateNote  = noteIdx;
            candidateCount = 1;
        }

        if (candidateCount >= 2 || lockedNote < 0)
        {
            lockedNote    = noteIdx;
            lockedMidi    = nearestMidi;
            smoothedCents = rawCents;
        }
        else
        {
            return;
        }
    }

    holdFrames = 18;
    detectedNoteIndex.store(lockedNote, std::memory_order_relaxed);
    detectedMidiNote.store(lockedMidi, std::memory_order_relaxed);
    detectedCents.store(smoothedCents, std::memory_order_relaxed);
    signalPresent.store(true, std::memory_order_relaxed);
}

} // namespace BossBD2Sim::DSP
