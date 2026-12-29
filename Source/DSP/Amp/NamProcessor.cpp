#include "NamProcessor.h"

#include <NAM/dsp.h>
#include <NAM/get_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <juce_dsp/juce_dsp.h>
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

    const auto rsCap = static_cast<std::size_t>(maxBlock * kMaxRateRatio + 256);
    hostInFifo.assign(static_cast<std::size_t>(maxBlock + 256), 0.0f);
    modelInScratch.assign(rsCap, 0.0f);
    modelOutFifo.assign(rsCap * 2, 0.0f);

    if (activeModel != nullptr && activeModel->dsp != nullptr)
    {
        configureModel(*activeModel);
        resetResampler(*activeModel);
    }
    if (auto* pending = pendingModel.load(std::memory_order_acquire))
    {
        if (pending->dsp != nullptr)
            configureModel(*pending);
    }
    reclaimRetired();

    mixSm.reset(sampleRate, 0.008);
    inGainSm.reset(sampleRate, 0.010);
    outGainSm.reset(sampleRate, 0.010);
    reset();
}

void NamProcessor::configureModel(LoadedModel& model) const
{
    const double trained = model.dsp->GetExpectedSampleRate();
    const bool rateKnown = trained > 0.0;
    const bool differs   = rateKnown && std::abs(trained - sampleRate) > 0.5;
    const double ratio   = differs ? trained / sampleRate : 1.0;

    model.resample = differs && !model.dsp->SupportsArbitrarySampleRate()
                  && ratio <= static_cast<double>(kMaxRateRatio)
                  && ratio >= 1.0 / static_cast<double>(kMaxRateRatio);
    model.processRate   = model.resample ? trained : sampleRate;
    model.modelChunkCap = model.resample
                              ? static_cast<int>(std::ceil(static_cast<double>(maxBlock) * ratio)) + 16
                              : maxBlock;
    model.dsp->Reset(model.processRate, model.modelChunkCap);
}

float NamProcessor::measureLoudnessGain(LoadedModel& model)
{
    // Plucked strings (Karplus-Strong): eight single notes, then two strummed chords, peaking at -12 dBFS.
    const double sr = model.processRate;
    const int total = static_cast<int>(sr * 2.6);
    std::vector<float> in(static_cast<std::size_t>(total), 0.0f), out(static_cast<std::size_t>(total), 0.0f);

    juce::Random random(7); // fixed seed: the same capture always gets the same gain
    auto pluck = [&](double startSec, double lengthSec, double hz, float level)
    {
        const int period = std::max(8, static_cast<int>(sr / hz));
        std::vector<float> string(static_cast<std::size_t>(period));
        float smooth = 0.0f;
        for (auto& s : string)
        {
            smooth += 0.45f * (random.nextFloat() * 2.0f - 1.0f - smooth);
            s = smooth * level;
        }
        const int start = static_cast<int>(startSec * sr);
        const int end   = std::min(total, start + static_cast<int>(lengthSec * sr));
        float previous  = 0.0f;
        for (int i = start, p = 0; i < end; ++i, p = (p + 1) % period)
        {
            auto& s       = string[static_cast<std::size_t>(p)];
            const float x = s;
            s             = 0.4985f * (x + previous);
            previous      = x;
            in[static_cast<std::size_t>(i)] += x;
        }
    };
    constexpr std::array<double, 8> kNotes {{ 110.0, 146.8, 196.0, 220.0, 261.6, 329.6, 392.0, 440.0 }};
    for (std::size_t n = 0; n < kNotes.size(); ++n)
        pluck(0.2 * static_cast<double>(n), 0.2, kNotes[n], 1.0f);
    for (const double hz : { 82.4, 123.5, 164.8, 207.7, 246.9 })
        pluck(1.6, 0.5, hz, 0.55f);
    for (const double hz : { 98.0, 146.8, 196.0, 246.9, 293.7 })
        pluck(2.1, 0.5, hz, 0.55f);

    float peak = 0.0f;
    for (const float s : in)
        peak = std::max(peak, std::abs(s));
    for (auto& s : in)
        s *= 0.25f / std::max(1.0e-6f, peak);

    for (int off = 0; off < total;)
    {
        const int len = std::min(model.modelChunkCap, total - off);
        float* inPtr  = in.data() + off;
        float* outPtr = out.data() + off;
        model.dsp->process(&inPtr, &outPtr, len);
        off += len;
    }

    // Energy as the ear weighs it (ITU-R BS.1770: treble shelf, then a low cut).
    auto energy = [sr](const std::vector<float>& v)
    {
        auto shelf  = juce::dsp::IIR::Coefficients<double>::makeHighShelf(sr, 1500.0, 0.707, 1.585);
        auto lowCut = juce::dsp::IIR::Coefficients<double>::makeHighPass(sr, 38.0, 0.5);
        juce::dsp::IIR::Filter<double> f1(shelf), f2(lowCut);
        double sum = 0.0;
        for (const float s : v)
        {
            const double y = f2.processSample(f1.processSample(static_cast<double>(s)));
            sum += y * y;
        }
        return sum;
    };
    const double eIn = energy(in), eOut = energy(out);
    if (!(eOut > 1.0e-9) || !std::isfinite(eOut))
        return 1.0f;
    return juce::jlimit(0.03f, 16.0f, static_cast<float>(std::sqrt(eIn / eOut)));
}

void NamProcessor::resetResampler(const LoadedModel& model) noexcept
{
    hostToModel.reset();
    modelToHost.reset();
    hostInCount = 0;
    // Prime the output FIFO with a few silent model-rate samples so the host-rate converter never
    // starves because of the +/-1 sample jitter of the input converter. Costs < 0.5 ms of latency.
    modelOutCount = model.resample ? 16 : 0;
    std::fill(modelOutFifo.begin(), modelOutFifo.end(), 0.0f);
}

void NamProcessor::runModelChunked(LoadedModel& model, float* in, float* out, int n) noexcept
{
    for (int off = 0; off < n;)
    {
        const int len = std::min(model.modelChunkCap, n - off);
        float* inPtr  = in + off;
        float* outPtr = out + off;
        model.dsp->process(&inPtr, &outPtr, len);
        off += len;
    }
}

void NamProcessor::runModelResampled(LoadedModel& model, int n) noexcept
{
    const double speedIn  = sampleRate / model.processRate; // host samples consumed per model sample
    const double speedOut = model.processRate / sampleRate; // model samples consumed per host sample

    // 1. Queue host-rate input.
    const int room = static_cast<int>(hostInFifo.size()) - hostInCount;
    const int push = std::min(n, room);
    std::copy_n(inScratch.data(), push, hostInFifo.data() + hostInCount);
    hostInCount += push;

    // 2. Convert as much as is safely available to the model rate (keep a small guard for the kernel).
    constexpr int kGuard = 2;
    const int modelRoom  = static_cast<int>(modelOutFifo.size()) - modelOutCount;
    int numModel = static_cast<int>(std::floor(static_cast<double>(std::max(0, hostInCount - kGuard)) / speedIn));
    numModel     = std::clamp(numModel, 0, std::min(static_cast<int>(modelInScratch.size()), modelRoom));
    if (numModel > 0)
    {
        const int used = hostToModel.process(speedIn, hostInFifo.data(), modelInScratch.data(), numModel);
        const int keep = std::max(0, hostInCount - used);
        std::memmove(hostInFifo.data(), hostInFifo.data() + used, static_cast<std::size_t>(keep) * sizeof(float));
        hostInCount = keep;

        // 3. Run the network at its training rate.
        runModelChunked(model, modelInScratch.data(), modelOutFifo.data() + modelOutCount, numModel);
        modelOutCount += numModel;
    }

    // 4. Convert back to exactly n host-rate samples.
    const int needed = static_cast<int>(std::ceil(static_cast<double>(n) * speedOut)) + kGuard;
    if (modelOutCount >= needed)
    {
        const int used = modelToHost.process(speedOut, modelOutFifo.data(), outScratch.data(), n);
        const int keep = std::max(0, modelOutCount - used);
        std::memmove(modelOutFifo.data(), modelOutFifo.data() + used, static_cast<std::size_t>(keep) * sizeof(float));
        modelOutCount = keep;
    }
    else
    {
        std::fill_n(outScratch.data(), n, 0.0f); // only while the converters are priming
    }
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

        auto* next = new LoadedModel();
        next->dsp  = std::move(dsp);
        configureModel(*next); // Reset() at the right processing rate (prewarms by default)
        next->loudnessGain = measureLoudnessGain(*next);
        configureModel(*next); // clear the test phrase from the network's memory
        next->dsp->prewarm();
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
        resetResampler(*activeModel);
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

        if (activeModel->resample)
            runModelResampled(*activeModel, n);
        else
            runModelChunked(*activeModel, inScratch.data(), outScratch.data(), n);

        for (int i = 0; i < n; ++i)
        {
            float wet = outScratch[static_cast<std::size_t>(i)];
            if (eqEnabled)
            {
                wet = bassFilter.process(wet);
                wet = midFilter.process(wet);
                wet = trebleFilter.process(wet);
            }
            wet *= outGainSm.getNextValue() * activeModel->loudnessGain;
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
