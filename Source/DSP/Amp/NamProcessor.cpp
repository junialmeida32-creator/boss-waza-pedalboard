#include "NamProcessor.h"

#include <NAM/dsp.h>
#include <NAM/get_dsp.h>
#include <algorithm>
#include <cmath>
#include <filesystem>

namespace BossBD2Sim::DSP
{

NamProcessor::NamProcessor() = default;

NamProcessor::~NamProcessor()
{
    delete activeModel;
    delete pendingModel.exchange(nullptr, std::memory_order_acq_rel);
    reclaimRetired();
}

void NamProcessor::prepare(double sr, int maxBlockSize, int numChannels)
{
    sampleRate = std::max(8000.0, sr);
    maxBlock   = std::max(64, maxBlockSize);
    numCh      = std::max(1, numChannels);

    inScratch.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    outScratch.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    dryScratchL.assign(static_cast<std::size_t>(maxBlock), 0.0f);
    dryScratchR.assign(static_cast<std::size_t>(maxBlock), 0.0f);

    if (activeModel != nullptr && activeModel->dsp != nullptr)
        activeModel->dsp->Reset(sampleRate, maxBlock);
    if (auto* pending = pendingModel.load(std::memory_order_acquire))
    {
        if (pending->dsp != nullptr)
            pending->dsp->Reset(sampleRate, maxBlock);
    }
    reclaimRetired();

    mixSm.reset(sampleRate, 0.008);
    inGainSm.reset(sampleRate, 0.010);
    outGainSm.reset(sampleRate, 0.010);
    reset();
}

void NamProcessor::reset()
{
    mixSm.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);
    inGainSm.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(inputGainDb));
    outGainSm.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputGainDb));
    gateEnv = 0.0f;
    gateGain = 1.0f;
    bassFilter.reset();
    midFilter.reset();
    trebleFilter.reset();
    eqCoeffsDirty = true;
    inMeterLinear.store(0.0f, std::memory_order_relaxed);
    outMeterLinear.store(0.0f, std::memory_order_relaxed);
}

void NamProcessor::setEqBands(float bass0to10, float mid0to10, float treble0to10) noexcept
{
    const float b = juce::jlimit(0.0f, 10.0f, bass0to10);
    const float m = juce::jlimit(0.0f, 10.0f, mid0to10);
    const float t = juce::jlimit(0.0f, 10.0f, treble0to10);
    if (std::abs(b - eqBass) > 0.001f || std::abs(m - eqMid) > 0.001f || std::abs(t - eqTreble) > 0.001f)
    {
        eqBass = b;
        eqMid = m;
        eqTreble = t;
        eqCoeffsDirty = true;
    }
}

void NamProcessor::updateEqCoeffs() noexcept
{
    eqCoeffsDirty = false;
    const double sr = std::max(8000.0, sampleRate);
    constexpr double kPi = 3.14159265358979323846;

    auto makeShelf = [sr, kPi](SimpleBiquad& f, double freq, double gainDb, bool highShelf)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / 2.0 * std::sqrt(2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        double b0, b1, b2, a0, a1, a2;
        if (highShelf)
        {
            b0 = A * ((A + 1.0) + (A - 1.0) * cosW + twoSqrtAAlpha);
            b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW);
            b2 = A * ((A + 1.0) + (A - 1.0) * cosW - twoSqrtAAlpha);
            a0 = (A + 1.0) - (A - 1.0) * cosW + twoSqrtAAlpha;
            a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosW);
            a2 = (A + 1.0) - (A - 1.0) * cosW - twoSqrtAAlpha;
        }
        else
        {
            b0 = A * ((A + 1.0) - (A - 1.0) * cosW + twoSqrtAAlpha);
            b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosW);
            b2 = A * ((A + 1.0) - (A - 1.0) * cosW - twoSqrtAAlpha);
            a0 = (A + 1.0) + (A - 1.0) * cosW + twoSqrtAAlpha;
            a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW);
            a2 = (A + 1.0) + (A - 1.0) * cosW - twoSqrtAAlpha;
        }
        f.b0 = static_cast<float>(b0 / a0);
        f.b1 = static_cast<float>(b1 / a0);
        f.b2 = static_cast<float>(b2 / a0);
        f.a1 = static_cast<float>(a1 / a0);
        f.a2 = static_cast<float>(a2 / a0);
    };

    auto makePeak = [sr, kPi](SimpleBiquad& f, double freq, double q, double gainDb)
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * freq / sr;
        const double cosW = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double b0 = 1.0 + alpha * A;
        const double b1 = -2.0 * cosW;
        const double b2 = 1.0 - alpha * A;
        const double a0 = 1.0 + alpha / A;
        const double a1 = -2.0 * cosW;
        const double a2 = 1.0 - alpha / A;
        f.b0 = static_cast<float>(b0 / a0);
        f.b1 = static_cast<float>(b1 / a0);
        f.b2 = static_cast<float>(b2 / a0);
        f.a1 = static_cast<float>(a1 / a0);
        f.a2 = static_cast<float>(a2 / a0);
    };

    makeShelf(bassFilter,   110.0,  (static_cast<double>(eqBass) - 5.0) * 2.4, false);
    makePeak (midFilter,    750.0,  0.85, (static_cast<double>(eqMid) - 5.0) * 2.4);
    makeShelf(trebleFilter, 3200.0, (static_cast<double>(eqTreble) - 5.0) * 2.4, true);
}

void NamProcessor::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    mixSm.setTargetValue(shouldBypass ? 0.0f : 1.0f);
}

void NamProcessor::setInputGainDb(float db) noexcept
{
    inputGainDb = juce::jlimit(-18.0f, 18.0f, db);
    inGainSm.setTargetValue(juce::Decibels::decibelsToGain(inputGainDb));
}

void NamProcessor::setOutputGainDb(float db) noexcept
{
    outputGainDb = juce::jlimit(-18.0f, 18.0f, db);
    outGainSm.setTargetValue(juce::Decibels::decibelsToGain(outputGainDb));
}

void NamProcessor::pushRetired(LoadedModel* model) noexcept
{
    if (model == nullptr)
        return;
    LoadedModel* head = retiredHead.load(std::memory_order_relaxed);
    do
    {
        model->nextRetired = head;
    } while (!retiredHead.compare_exchange_weak(head, model, std::memory_order_release, std::memory_order_relaxed));
}

void NamProcessor::reclaimRetired() noexcept
{
    LoadedModel* node = retiredHead.exchange(nullptr, std::memory_order_acq_rel);
    while (node != nullptr)
    {
        LoadedModel* next = node->nextRetired;
        delete node;
        node = next;
    }
}

bool NamProcessor::loadModel(const juce::File& namFile)
{
    reclaimRetired();
    if (!namFile.existsAsFile())
        return false;

    try
    {
        std::unique_ptr<nam::DSP> dsp = nam::get_dsp(std::filesystem::path(namFile.getFullPathName().toStdString()));
        if (dsp == nullptr)
            return false;

        dsp->Reset(sampleRate, maxBlock);
        dsp->prewarm();

        auto* next = new LoadedModel();
        next->dsp  = std::move(dsp);
        expectedSampleRate.store(next->dsp->GetExpectedSampleRate(), std::memory_order_relaxed);

        if (auto* unconsumed = pendingModel.exchange(next, std::memory_order_acq_rel))
            delete unconsumed;

        clearRequested.store(false, std::memory_order_release);
        loadedName = namFile.getFileNameWithoutExtension();
        loadedPath = namFile.getFullPathName();
        modelLoaded.store(true, std::memory_order_release);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

void NamProcessor::clearModel()
{
    reclaimRetired();
    clearRequested.store(true, std::memory_order_release);
    if (auto* unconsumed = pendingModel.exchange(nullptr, std::memory_order_acq_rel))
        delete unconsumed;
    loadedName.clear();
    loadedPath.clear();
    expectedSampleRate.store(-1.0, std::memory_order_relaxed);
    modelLoaded.store(false, std::memory_order_release);
}

void NamProcessor::process(juce::AudioBuffer<float>& buffer)
{
    if (clearRequested.exchange(false, std::memory_order_acq_rel))
    {
        if (activeModel != nullptr)
        {
            pushRetired(activeModel);
            activeModel = nullptr;
        }
    }

    if (auto* next = pendingModel.exchange(nullptr, std::memory_order_acq_rel))
    {
        if (activeModel != nullptr)
            pushRetired(activeModel);
        activeModel = next;
    }

    if (activeModel == nullptr || activeModel->dsp == nullptr)
    {
        inMeterLinear.store(0.0f, std::memory_order_relaxed);
        outMeterLinear.store(0.0f, std::memory_order_relaxed);
        return;
    }

    const int chunkCap = std::min({ maxBlock,
                                    static_cast<int>(inScratch.size()),
                                    static_cast<int>(outScratch.size()),
                                    static_cast<int>(dryScratchL.size()),
                                    static_cast<int>(dryScratchR.size()) });
    if (chunkCap <= 0)
        return;

    if (!mixSm.isSmoothing() && mixSm.getTargetValue() <= 0.0f)
    {
        inMeterLinear.store(0.0f, std::memory_order_relaxed);
        outMeterLinear.store(0.0f, std::memory_order_relaxed);
        return;
    }

    if (eqCoeffsDirty)
        updateEqCoeffs();

    const int nTotal = buffer.getNumSamples();
    const int nCh    = buffer.getNumChannels();
    if (nTotal <= 0 || nCh <= 0)
        return;

    const float threshLin = juce::Decibels::decibelsToGain(gateThresholdDb);
    const float envAttack = std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRate * 0.002)));
    const float envRel    = std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRate * 0.060)));
    float peakIn = 0.0f;
    float peakOut = 0.0f;

    for (int off = 0; off < nTotal; off += chunkCap)
    {
        const int n = std::min(chunkCap, nTotal - off);
        auto* chL   = buffer.getWritePointer(0) + off;
        auto* chR   = (nCh > 1) ? (buffer.getWritePointer(1) + off) : nullptr;

        for (int i = 0; i < n; ++i)
        {
            const float l = chL[i];
            const float r = (chR != nullptr) ? chR[i] : l;
            dryScratchL[static_cast<std::size_t>(i)] = l;
            dryScratchR[static_cast<std::size_t>(i)] = r;
            const float mono = (chR != nullptr) ? 0.5f * (l + r) : l;
            float x = mono * inGainSm.getNextValue();
            peakIn = std::max(peakIn, std::abs(x));

            if (gateEnabled)
            {
                const float ax = std::abs(x);
                const float c = (ax > gateEnv) ? envAttack : envRel;
                gateEnv = c * gateEnv + (1.0f - c) * ax;
                const float targetG = (gateEnv >= threshLin) ? 1.0f : 0.0f;
                gateGain += 0.008f * (targetG - gateGain);
                x *= gateGain;
            }
            inScratch[static_cast<std::size_t>(i)] = x;
        }

        float* inPtr  = inScratch.data();
        float* outPtr = outScratch.data();
        activeModel->dsp->process(&inPtr, &outPtr, n);

        for (int i = 0; i < n; ++i)
        {
            float wet = outScratch[static_cast<std::size_t>(i)];
            if (eqEnabled)
            {
                wet = bassFilter.process(wet);
                wet = midFilter.process(wet);
                wet = trebleFilter.process(wet);
            }
            wet *= outGainSm.getNextValue();
            peakOut = std::max(peakOut, std::abs(wet));

            const float m    = mixSm.getNextValue();
            const float dryL = dryScratchL[static_cast<std::size_t>(i)];
            chL[i] = dryL + m * (wet - dryL);
            if (chR != nullptr)
            {
                const float dryR = dryScratchR[static_cast<std::size_t>(i)];
                chR[i] = dryR + m * (wet - dryR);
            }
        }
    }

    inMeterLinear.store(peakIn, std::memory_order_relaxed);
    outMeterLinear.store(peakOut, std::memory_order_relaxed);
}

} // namespace BossBD2Sim::DSP
