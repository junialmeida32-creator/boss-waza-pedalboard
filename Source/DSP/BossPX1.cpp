#include "BossPX1.h"
#include "LoudnessTables.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

void BossPX1::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate   = std::max(8000.0, sampleRate);
    currentMaxBlockSize = std::max(1, maxBlockSize);
    currentNumChannels  = juce::jlimit(1, 2, numChannels);

    dryBuffer.setSize(2, currentMaxBlockSize, false, true, true);
    crossfadeBuffer.setSize(2, currentMaxBlockSize, false, true, true);

    p1Smooth.reset(currentSampleRate, 0.015);
    p2Smooth.reset(currentSampleRate, 0.015);
    p3Smooth.reset(currentSampleRate, 0.015);
    wetMixSmooth.reset(currentSampleRate, 0.008);    // 8 ms clickless bypass
    modelFadeSmooth.reset(currentSampleRate, 0.015); // 15 ms glitch-free model crossfade

    p1Smooth.setCurrentAndTargetValue(0.50f);
    p2Smooth.setCurrentAndTargetValue(0.50f);
    p3Smooth.setCurrentAndTargetValue(0.50f);
    wetMixSmooth.setCurrentAndTargetValue(bypassed ? 0.0f : 1.0f);
    modelFadeSmooth.setCurrentAndTargetValue(1.0f);

    juce::dsp::ProcessSpec monoSpec { currentSampleRate, static_cast<juce::uint32>(currentMaxBlockSize), 1 };
    juce::dsp::ProcessSpec stereoSpec { currentSampleRate, static_cast<juce::uint32>(currentMaxBlockSize), 2 };

    bf2Delay.prepare(stereoSpec);
    vb2Delay.prepare(stereoSpec);

    for (int ch = 0; ch < 2; ++ch)
    {
        auto idx = static_cast<size_t>(ch);

        od1InputHP[idx].prepare(monoSpec);
        *od1InputHP[idx].coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, 85.0f, 0.707f);

        od1MidFocus[idx].prepare(monoSpec);
        *od1MidFocus[idx].coefficients = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(currentSampleRate, 760.0f, 0.85f, juce::Decibels::decibelsToGain(4.0f));

        od1PostLP[idx].prepare(monoSpec);
        *od1PostLP[idx].coefficients = *juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, 4600.0f, 0.707f);

        tw1Filter[idx].prepare(monoSpec);
        tw1Filter[idx].setType(juce::dsp::StateVariableTPTFilterType::bandpass);

        oc2InputLP[idx].prepare(monoSpec);
        oc2InputLP[idx].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        oc2InputLP[idx].setCutoffFrequency(360.0f);

        oc2SubLP1[idx].prepare(monoSpec);
        oc2SubLP1[idx].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        oc2SubLP1[idx].setCutoffFrequency(260.0f);

        oc2SubLP2[idx].prepare(monoSpec);
        oc2SubLP2[idx].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        oc2SubLP2[idx].setCutoffFrequency(180.0f);

        ds1PreMidFilter[idx].prepare(monoSpec);
        *ds1PreMidFilter[idx].coefficients = *juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, 65.0f, 0.707f);

        ds1ToneLP[idx].prepare(monoSpec);
        ds1ToneLP[idx].setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        ds1ToneLP[idx].setCutoffFrequency(520.0f);

        ds1ToneHP[idx].prepare(monoSpec);
        ds1ToneHP[idx].setType(juce::dsp::StateVariableTPTFilterType::highpass);
        ds1ToneHP[idx].setCutoffFrequency(1050.0f);
    }

    ds1Oversampling.initProcessing(static_cast<size_t>(currentMaxBlockSize));

    reset();
}

void BossPX1::reset()
{
    for (auto& trim : loudnessTrims)
        trim.reset();
    dryBuffer.clear();
    crossfadeBuffer.clear();
    for (int m = 0; m < static_cast<int>(Model::kNumModels); ++m)
        resetModelStates(static_cast<Model>(m));
}

void BossPX1::resetModelStates(Model modelToReset)
{
    switch (modelToReset)
    {
        case Model::OD1OverDrive:
            for (int ch = 0; ch < 2; ++ch)
            {
                auto idx = static_cast<size_t>(ch);
                od1InputHP[idx].reset();
                od1MidFocus[idx].reset();
                od1PostLP[idx].reset();
            }
            break;
        case Model::PH1Phaser:
            for (auto& s : ph1States) s.fill(0.0f);
            ph1Feedback.fill(0.0f);
            ph1Phase = 0.0;
            break;
        case Model::BF2Flanger:
            bf2Delay.reset();
            bf2Feedback.fill(0.0f);
            bf2Phase = 0.0;
            break;
        case Model::VB2Vibrato:
            vb2Delay.reset();
            vb2Phase    = 0.0;
            vb2RiseEnv  = 0.0f;
            vb2DepthEnv = 0.0f;
            break;
        case Model::PN2TremoloPan:
            pn2Phase = 0.0;
            break;
        case Model::SG1SlowGear:
            sg1FastEnv   = 0.0f;
            sg1SlowGain  = 0.0f;
            sg1Triggered = false;
            break;
        case Model::TW1TWah:
            tw1Env = 0.0f;
            for (auto& f : tw1Filter) f.reset();
            break;
        case Model::OC2Octave:
            for (int ch = 0; ch < 2; ++ch)
            {
                auto idx = static_cast<size_t>(ch);
                oc2InputLP[idx].reset();
                oc2SubLP1[idx].reset();
                oc2SubLP2[idx].reset();
            }
            oc2PrevSample.fill(0.0f);
            oc2Div2State.fill(1);
            oc2Div4State.fill(1);
            oc2EdgeCount.fill(0);
            oc2Env.fill(0.0f);
            break;
        case Model::DS1Distortion:
            ds1Oversampling.reset();
            for (int ch = 0; ch < 2; ++ch)
            {
                auto idx = static_cast<size_t>(ch);
                ds1PreMidFilter[idx].reset();
                ds1ToneLP[idx].reset();
                ds1ToneHP[idx].reset();
            }
            break;
        case Model::kNumModels:
        default:
            break;
    }
}

int BossPX1::getLatencySamples() const noexcept
{
    if (activeModel == Model::DS1Distortion || targetModel == Model::DS1Distortion)
        return static_cast<int>(std::llround(ds1Oversampling.getLatencyInSamples()));
    return 0;
}

void BossPX1::setModel(Model newModel) noexcept
{
    if (newModel != targetModel)
    {
        targetModel = newModel;
        resetModelStates(targetModel);
        modelFadeSmooth.setCurrentAndTargetValue(0.0f);
        modelFadeSmooth.setTargetValue(1.0f);
    }
}

void BossPX1::setParam1(float normalizedValue) noexcept
{
    p1Smooth.setTargetValue(juce::jlimit(0.0f, 1.0f, normalizedValue));
}

void BossPX1::setParam2(float normalizedValue) noexcept
{
    p2Smooth.setTargetValue(juce::jlimit(0.0f, 1.0f, normalizedValue));
}

void BossPX1::setParam3(float normalizedValue) noexcept
{
    p3Smooth.setTargetValue(juce::jlimit(0.0f, 1.0f, normalizedValue));
}

void BossPX1::setBypassed(bool shouldBypass) noexcept
{
    bypassed = shouldBypass;
    wetMixSmooth.setTargetValue(bypassed ? 0.0f : 1.0f);
}

void BossPX1::processModelBlock(Model modelToRun, juce::AudioBuffer<float>& buffer)
{
    switch (modelToRun)
    {
        case Model::OD1OverDrive:  processOD1(buffer); break;
        case Model::PH1Phaser:     processPH1(buffer); break;
        case Model::BF2Flanger:    processBF2(buffer); break;
        case Model::VB2Vibrato:    processVB2(buffer); break;
        case Model::PN2TremoloPan: processPN2(buffer); break;
        case Model::SG1SlowGear:   processSG1(buffer); break;
        case Model::TW1TWah:       processTW1(buffer); break;
        case Model::OC2Octave:     processOC2(buffer); break;
        case Model::DS1Distortion: processDS1(buffer); break;
        case Model::kNumModels:
        default:                   break;
    }

    // Level the loud models; the modulation and octave models already match their input.
    const LoudnessCurve* curve = nullptr;
    float knob                 = 0.5f;
    if (modelToRun == Model::OD1OverDrive)
    {
        curve = &LoudnessTables::kPx1Od1[0];
        knob  = p2Smooth.getTargetValue();
    }
    else if (modelToRun == Model::DS1Distortion)
    {
        curve = &LoudnessTables::kPx1Ds1[0];
        knob  = p3Smooth.getTargetValue();
    }
    else if (modelToRun == Model::TW1TWah)
    {
        curve = &LoudnessTables::kPx1Wah[0];
    }

    if (curve != nullptr)
    {
        auto& trim            = loudnessTrims[static_cast<std::size_t>(modelToRun)];
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
        trim.beginBlock(*curve, knob, numSamples);
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = trim.next();
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.setSample(ch, i, buffer.getSample(ch, i) * g);
        }
    }
}

void BossPX1::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    if (bypassed && ! wetMixSmooth.isSmoothing())
    {
        if (activeModel != targetModel)
            activeModel = targetModel;
        return;
    }

    if (dryBuffer.getNumSamples() < numSamples)
    {
        dryBuffer.setSize(2, numSamples, false, false, true);
        crossfadeBuffer.setSize(2, numSamples, false, false, true);
    }

    for (int ch = 0; ch < numChannels; ++ch)
        dryBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

    const bool isSwitching = (activeModel != targetModel);
    if (isSwitching)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            crossfadeBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

        processModelBlock(activeModel, crossfadeBuffer);
        processModelBlock(targetModel, buffer);

        for (int i = 0; i < numSamples; ++i)
        {
            const float fade = modelFadeSmooth.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float prevSample = crossfadeBuffer.getSample(ch, i);
                const float nextSample = buffer.getSample(ch, i);
                buffer.setSample(ch, i, prevSample + fade * (nextSample - prevSample));
            }
        }

        if (! modelFadeSmooth.isSmoothing())
            activeModel = targetModel;
    }
    else
    {
        processModelBlock(activeModel, buffer);
    }

    // Apply 8 ms clickless bypass mix + absolute numerical safety
    for (int i = 0; i < numSamples; ++i)
    {
        const float wetMix = wetMixSmooth.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = dryBuffer.getSample(ch, i);
            const float wet = buffer.getSample(ch, i);
            const float out = dry + wetMix * (wet - dry);
            buffer.setSample(ch, i, std::isfinite(out) ? juce::jlimit(-4.0f, 4.0f, out) : 0.0f);
        }
    }
}

void BossPX1::processOD1(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float levelNorm = p1Smooth.getNextValue();
        const float driveNorm = p2Smooth.getNextValue();
        (void) p3Smooth.getNextValue();

        const float driveGain = 1.4f + std::pow(driveNorm, 1.5f) * 18.0f;
        const float outGain   = 0.25f + levelNorm * 1.45f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto idx       = static_cast<size_t>(ch);
            const float in = buffer.getSample(ch, i);
            float x        = od1InputHP[idx].processSample(in);
            x              = od1MidFocus[idx].processSample(x);
            x             *= driveGain;

            // Classic Boss OD-1 asymmetric diode soft-clipping (2nd + 3rd order harmonics)
            const float clipped = (x >= 0.0f) ? std::tanh(x * 1.18f) : std::tanh(x * 0.76f);
            const float out     = od1PostLP[idx].processSample(clipped) * outGain;
            buffer.setSample(ch, i, out);
        }
    }
}

void BossPX1::processPH1(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();
    const float invFs     = 1.0f / static_cast<float>(currentSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        const float rateNorm  = p1Smooth.getNextValue();
        const float depthNorm = p2Smooth.getNextValue();
        const float resNorm   = p3Smooth.getNextValue();

        const double lfoHz = 0.12 + std::pow(rateNorm, 1.7) * 6.5;
        ph1Phase += lfoHz / currentSampleRate;
        if (ph1Phase >= 1.0)
            ph1Phase -= 1.0;

        const float lfo  = 0.5f + 0.5f * std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>(ph1Phase));
        const float fc   = 180.0f + depthNorm * (lfo * 2400.0f + 140.0f);
        const float t    = std::tan(std::numbers::pi_v<float> * std::min(fc * invFs, 0.42f));
        const float ap   = (1.0f - t) / (1.0f + t);
        const float fb   = resNorm * 0.78f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float in = buffer.getSample(ch, i);
            float x        = std::tanh(in + ph1Feedback[static_cast<size_t>(ch)] * fb);

            for (int st = 0; st < 4; ++st)
            {
                const float prev = ph1States[static_cast<size_t>(ch)][static_cast<size_t>(st)];
                const float y    = -ap * x + prev;
                ph1States[static_cast<size_t>(ch)][static_cast<size_t>(st)] = x + ap * y;
                x = y;
            }

            ph1Feedback[static_cast<size_t>(ch)] = x;
            buffer.setSample(ch, i, 0.58f * in + 0.58f * x);
        }
    }
}

void BossPX1::processBF2(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float manualNorm = p1Smooth.getNextValue();
        const float depthNorm  = p2Smooth.getNextValue();
        const float rateNorm   = p3Smooth.getNextValue();

        const double lfoHz = 0.08 + std::pow(rateNorm, 1.8) * 5.5;
        bf2Phase += lfoHz / currentSampleRate;
        if (bf2Phase >= 1.0)
            bf2Phase -= 1.0;

        const float lfo       = 0.5f + 0.5f * std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>(bf2Phase));
        const float baseMs    = 0.5f + manualNorm * 5.5f;
        const float sweepMs   = depthNorm * 6.5f * lfo;
        const float delaySamp = juce::jlimit(1.0f, 3500.0f, (baseMs + sweepMs) * 0.001f * static_cast<float>(currentSampleRate));
        constexpr float fb    = 0.58f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float in  = buffer.getSample(ch, i);
            const float del = bf2Delay.popSample(ch, delaySamp, true);
            bf2Delay.pushSample(ch, std::tanh(in + del * fb));
            buffer.setSample(ch, i, 0.65f * in + 0.55f * del);
        }
    }
}

void BossPX1::processVB2(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float rateNorm  = p1Smooth.getNextValue();
        const float depthNorm = p2Smooth.getNextValue();
        const float riseNorm  = p3Smooth.getNextValue();

        const float inMono = (numChannels > 1)
                                 ? 0.5f * (std::abs(buffer.getSample(0, i)) + std::abs(buffer.getSample(1, i)))
                                 : std::abs(buffer.getSample(0, i));

        // Rise envelope gently ramps vibrato depth when signal enters
        vb2RiseEnv = 0.995f * vb2RiseEnv + 0.005f * inMono;
        const float targetDepth = (vb2RiseEnv > 0.003f || riseNorm < 0.05f) ? 1.0f : 0.0f;
        const float riseCoeff   = std::exp(-1.0f / static_cast<float>(currentSampleRate * (0.015 + riseNorm * 0.65)));
        vb2DepthEnv = riseCoeff * vb2DepthEnv + (1.0f - riseCoeff) * targetDepth;

        const double lfoHz = 1.2 + rateNorm * 8.0;
        vb2Phase += lfoHz / currentSampleRate;
        if (vb2Phase >= 1.0)
            vb2Phase -= 1.0;

        const float lfo       = std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>(vb2Phase));
        const float depthMs   = (0.2f + depthNorm * 5.2f) * vb2DepthEnv;
        const float delayMs   = 7.5f + depthMs * lfo;
        const float delaySamp = juce::jlimit(1.0f, 3500.0f, delayMs * 0.001f * static_cast<float>(currentSampleRate));

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float in  = buffer.getSample(ch, i);
            const float wet = vb2Delay.popSample(ch, delaySamp, true);
            vb2Delay.pushSample(ch, in);
            buffer.setSample(ch, i, wet); // Pure vibrato (100% wet)
        }
    }
}

void BossPX1::processPN2(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float rateNorm  = p1Smooth.getNextValue();
        const float depthNorm = p2Smooth.getNextValue();
        const float panNorm   = p3Smooth.getNextValue();

        const double lfoHz = 0.6 + std::pow(rateNorm, 1.6) * 11.5;
        pn2Phase += lfoHz / currentSampleRate;
        if (pn2Phase >= 1.0)
            pn2Phase -= 1.0;

        const float lfoL = 0.5f + 0.5f * std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>(pn2Phase));
        const float lfoR = 0.5f + 0.5f * std::sin(2.0f * std::numbers::pi_v<float> * static_cast<float>(pn2Phase)
                                                  + panNorm * std::numbers::pi_v<float>);

        const float gainL = (1.0f - depthNorm) + depthNorm * lfoL;
        const float gainR = (1.0f - depthNorm) + depthNorm * lfoR;

        buffer.setSample(0, i, buffer.getSample(0, i) * gainL);
        if (numChannels > 1)
            buffer.setSample(1, i, buffer.getSample(1, i) * gainR);
    }
}

void BossPX1::processSG1(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float sensNorm   = p1Smooth.getNextValue();
        const float attackNorm = p2Smooth.getNextValue();
        const float levelNorm  = p3Smooth.getNextValue();

        const float inAbs = (numChannels > 1)
                                ? 0.5f * (std::abs(buffer.getSample(0, i)) + std::abs(buffer.getSample(1, i)))
                                : std::abs(buffer.getSample(0, i));

        const float envCoeff = (inAbs > sg1FastEnv) ? 0.96f : 0.9992f;
        sg1FastEnv = envCoeff * sg1FastEnv + (1.0f - envCoeff) * inAbs;

        const float thresh = 0.002f + (1.0f - sensNorm) * 0.045f;
        if (! sg1Triggered && sg1FastEnv > thresh)
            sg1Triggered = true;
        else if (sg1Triggered && sg1FastEnv < thresh * 0.45f)
            sg1Triggered = false;

        const float attackSec = 0.04f + std::pow(attackNorm, 1.5f) * 1.15f;
        const float atkCoeff  = std::exp(-1.0f / static_cast<float>(currentSampleRate * attackSec));
        const float relCoeff  = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.08f));

        if (sg1Triggered)
            sg1SlowGain = atkCoeff * sg1SlowGain + (1.0f - atkCoeff) * 1.0f;
        else
            sg1SlowGain = relCoeff * sg1SlowGain;

        const float outGain = sg1SlowGain * (0.35f + levelNorm * 1.45f);
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample(ch, i, buffer.getSample(ch, i) * outGain);
    }
}

void BossPX1::processTW1(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float sensNorm = p1Smooth.getNextValue();
        const float peakNorm = p2Smooth.getNextValue();
        const float dirNorm  = p3Smooth.getNextValue();

        const float inAbs = (numChannels > 1)
                                ? 0.5f * (std::abs(buffer.getSample(0, i)) + std::abs(buffer.getSample(1, i)))
                                : std::abs(buffer.getSample(0, i));

        const float coeff = (inAbs > tw1Env) ? 0.988f : 0.9993f;
        tw1Env = coeff * tw1Env + (1.0f - coeff) * inAbs;

        const float envScaled = juce::jlimit(0.0f, 1.0f, tw1Env * (2.5f + sensNorm * 16.0f));
        const float sweepPos  = (dirNorm < 0.5f) ? envScaled : (1.0f - envScaled);
        const float cutoffHz  = 280.0f + sweepPos * 2350.0f;
        const float qVal      = 1.2f + peakNorm * 5.8f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto idx = static_cast<size_t>(ch);
            tw1Filter[idx].setCutoffFrequency(cutoffHz);
            tw1Filter[idx].setResonance(qVal);
            const float in  = buffer.getSample(ch, i);
            const float bp  = tw1Filter[idx].processSample(0, in);
            buffer.setSample(ch, i, 0.35f * in + 1.15f * bp);
        }
    }
}

void BossPX1::processOC2(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        const float directLevel = p1Smooth.getNextValue() * 1.25f;
        const float oct1Level   = p2Smooth.getNextValue() * 1.10f;
        const float oct2Level   = p3Smooth.getNextValue() * 0.95f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto idx       = static_cast<size_t>(ch);
            const float in = buffer.getSample(ch, i);

            // Isolate fundamental for clean sub-octave tracking
            const float fund = oc2InputLP[idx].processSample(0, in);
            const float absF = std::abs(fund);
            const float eC   = (absF > oc2Env[idx]) ? 0.985f : 0.9985f;
            oc2Env[idx]      = eC * oc2Env[idx] + (1.0f - eC) * absF;

            if (oc2PrevSample[idx] <= 0.0f && fund > 0.0f)
            {
                oc2Div2State[idx] = -oc2Div2State[idx];
                ++oc2EdgeCount[idx];
                if ((oc2EdgeCount[idx] & 1) == 0)
                    oc2Div4State[idx] = -oc2Div4State[idx];
            }
            oc2PrevSample[idx] = fund;

            const float sub1Raw = static_cast<float>(oc2Div2State[idx]) * oc2Env[idx];
            const float sub2Raw = static_cast<float>(oc2Div4State[idx]) * oc2Env[idx];

            const float sub1 = oc2SubLP1[idx].processSample(0, sub1Raw) * 1.8f;
            const float sub2 = oc2SubLP2[idx].processSample(0, sub2Raw) * 1.9f;

            buffer.setSample(ch, i, in * directLevel + sub1 * oct1Level + sub2 * oct2Level);
        }
    }
}

void BossPX1::processDS1(juce::AudioBuffer<float>& buffer)
{
    const int numChannels = std::min(buffer.getNumChannels(), currentNumChannels);
    const int numSamples  = buffer.getNumSamples();

    const float toneNorm  = p1Smooth.skip(numSamples);
    const float levelNorm = p2Smooth.skip(numSamples);
    const float distNorm  = p3Smooth.skip(numSamples);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto idx = static_cast<size_t>(ch);
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample(ch, i, ds1PreMidFilter[idx].processSample(buffer.getSample(ch, i)));
    }

    // 4x oversampled silicon hard-clipping
    juce::dsp::AudioBlock<float> block(buffer);
    auto subBlock = block.getSubsetChannelBlock(0, static_cast<size_t>(numChannels));
    auto osBlock  = ds1Oversampling.processSamplesUp(subBlock);

    const float drive = 2.2f + std::pow(distNorm, 1.5f) * 32.0f;
    for (size_t ch = 0; ch < osBlock.getNumChannels(); ++ch)
    {
        auto* data = osBlock.getChannelPointer(ch);
        for (size_t i = 0; i < osBlock.getNumSamples(); ++i)
        {
            const float x = data[i] * drive;
            // Silicon diode hard-clip + smooth knee
            data[i] = juce::jlimit(-0.72f, 0.72f, std::tanh(x * 0.9f) * 0.95f);
        }
    }

    ds1Oversampling.processSamplesDown(subBlock);

    // Classic DS-1 tilt/scoop tone stack + level
    const float outGain = 0.25f + levelNorm * 1.35f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto idx = static_cast<size_t>(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float x  = buffer.getSample(ch, i);
            const float lp = ds1ToneLP[idx].processSample(0, x);
            const float hp = ds1ToneHP[idx].processSample(0, x);
            const float shaped = (1.0f - toneNorm) * lp * 1.35f + toneNorm * hp * 1.25f;
            buffer.setSample(ch, i, shaped * outGain);
        }
    }
}

} // namespace BossBD2Sim::DSP
