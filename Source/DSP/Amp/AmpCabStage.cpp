#include "AmpCabStage.h"
#include "../LoudnessTables.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

AmpCabStage::AmpCabStage() = default;

IAmpModel& AmpCabStage::model(int idx) noexcept
{
    switch (idx)
    {
        case 1:  return jc120;
        case 2:  return ac22lx;
        case 3:  return acousticSinger;
        case 4:  return katanaBass;
        case 0:
        default: return katana;
    }
}

const IAmpModel& AmpCabStage::model(int idx) const noexcept
{
    switch (idx)
    {
        case 1:  return jc120;
        case 2:  return ac22lx;
        case 3:  return acousticSinger;
        case 4:  return katanaBass;
        case 0:
        default: return katana;
    }
}

void AmpCabStage::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    const double sr = std::max(8000.0, sampleRate);
    maxBlock        = std::max(16, maxBlockSize);
    numCh           = std::clamp(numChannels, 1, 2);
    duckN           = std::max(1, juce::roundToInt(sr * 0.004));

    katana.prepare(sr, maxBlock, numCh);
    jc120.prepare(sr, maxBlock, numCh);
    ac22lx.prepare(sr, maxBlock, numCh);
    acousticSinger.prepare(sr, maxBlock, numCh);
    katanaBass.prepare(sr, maxBlock, numCh);
    cab.prepare(sr, maxBlock, numCh);
    nam.prepare(sr, maxBlock, numCh);

    dryScratch.setSize(2, maxBlock, false, true, false);
    preMix.reset(sr, 0.008);
    powerMix.reset(sr, 0.008);

    reset();
}

void AmpCabStage::reset()
{
    loudnessTrim.reset();
    katana.reset();
    jc120.reset();
    ac22lx.reset();
    acousticSinger.reset();
    katanaBass.reset();
    cab.reset();
    nam.reset();

    const float en = target.ampEnabled ? 1.0f : 0.0f;
    preMix.setCurrentAndTargetValue(en);
    powerMix.setCurrentAndTargetValue(en);
    duck      = Duck::Stable;
    duckPos   = 0;
    preIdle   = true;
    powerIdle = true;
}

void AmpCabStage::snapToSettings() noexcept
{
    activeModel   = std::clamp(target.ampModel, 0, kNumAmpModels - 1);
    activeVoicing = std::clamp(target.voicing, 0, BossKatanaAmp::kNumVoicings - 1);
    activeCab     = std::clamp(target.cabModel, 0, CabProcessor::kMaxModelIdx);
    duck          = Duck::Stable;
    duckPos       = 0;

    const float en = target.ampEnabled ? 1.0f : 0.0f;
    preMix.setCurrentAndTargetValue(en);
    powerMix.setCurrentAndTargetValue(en);

    cab.setModel(activeCab);
    model(activeModel).setParams(makeParams());
    model(activeModel).reset();
}

AmpParams AmpCabStage::makeParams() const noexcept
{
    AmpParams p;
    p.voicing        = activeVoicing;
    p.variation      = target.variation;
    p.bloom          = target.bloom;
    p.bright         = target.bright;
    p.gain           = target.gain;
    p.volume         = target.volume;
    p.bass           = target.bass;
    p.mid            = target.mid;
    p.treble         = target.treble;
    p.contour        = target.contour;
    p.resonance      = target.resonance;
    p.presence       = target.presence;
    p.master         = target.master;
    p.powerControl   = target.powerControl;
    p.cabResonance   = target.cabResonance;
    p.fxBoosterOn    = target.fxBoosterOn;
    p.fxBoosterVal   = target.fxBoosterVal;
    p.fxModOn        = target.fxModOn;
    p.fxModVal       = target.fxModVal;
    p.fxFxOn         = target.fxFxOn;
    p.fxFxVal        = target.fxFxVal;
    p.fxDelayOn      = target.fxDelayOn;
    p.fxDelayVal     = target.fxDelayVal;
    p.fxTapMs        = target.fxTapMs;
    p.fxReverbOn     = target.fxReverbOn;
    p.fxReverbVal    = target.fxReverbVal;
    p.soloOn         = target.soloOn;
    p.soloLevel      = target.soloLevel;
    p.soloDelay      = target.soloDelay;
    p.soloTapMs      = target.soloTapMs;
    p.lineOutOn      = target.lineOutOn;
    p.lineOutAirFeel = target.lineOutAirFeel;
    p.globalEqOn     = target.globalEqOn;
    p.airFeel        = target.airFeel;
    p.acResonance    = target.acResonance;
    p.antiFeedback   = target.antiFeedback;
    p.bassType       = target.bassType;
    p.bassShape      = target.bassShape;
    p.bassBlend      = target.bassBlend;
    p.bassHiMid      = target.bassHiMid;
    return p;
}

int AmpCabStage::getLatencySamples(const AmpCabSettings& s) const noexcept
{
    if (!s.ampEnabled)
        return 0;
    return model(std::clamp(s.ampModel, 0, kNumAmpModels - 1)).getLatencySamples();
}

void AmpCabStage::beginBlock() noexcept
{
    const int wantModel   = std::clamp(target.ampModel, 0, kNumAmpModels - 1);
    const int wantVoicing = std::clamp(target.voicing, 0, BossKatanaAmp::kNumVoicings - 1);
    const int wantCab     = std::clamp(target.cabModel, 0, CabProcessor::kMaxModelIdx);

    if (duck == Duck::Stable)
    {
        if (wantModel != activeModel || wantVoicing != activeVoicing || wantCab != activeCab)
        {
            duck    = Duck::Out;
            duckPos = 0;
        }
    }
    else if (duck == Duck::Out && duckPos >= duckN)
    {
        const bool modelChanged = (wantModel != activeModel);
        activeModel             = wantModel;
        activeVoicing           = wantVoicing;
        activeCab               = wantCab;
        cab.setModel(activeCab);
        if (modelChanged)
            model(activeModel).reset();
        duck    = Duck::In;
        duckPos = 0;
    }

    model(activeModel).setParams(makeParams());
    preMix.setTargetValue(target.ampEnabled ? 1.0f : 0.0f);
    powerMix.setTargetValue(target.ampEnabled ? 1.0f : 0.0f);
}

void AmpCabStage::processPreamp(juce::AudioBuffer<float>& buffer)
{
    beginBlock();

    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    const int useCh = std::min(nch, 2);

    for (int off = 0; off < total; off += maxBlock)
    {
        const int n = std::min(maxBlock, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);

        if (!preMix.isSmoothing() && preMix.getTargetValue() <= 0.0f)
        {
            preIdle = true;
        }
        else
        {
            if (preIdle)
            {
                model(activeModel).reset();
                preIdle = false;
            }

            for (int ch = 0; ch < useCh; ++ch)
                dryScratch.copyFrom(ch, 0, sub, ch, 0, n);

            model(activeModel).processPreamp(sub);

            for (int i = 0; i < n; ++i)
            {
                const float m = preMix.getNextValue();
                for (int ch = 0; ch < useCh; ++ch)
                {
                    const float dry = dryScratch.getSample(ch, i);
                    sub.setSample(ch, i, dry + m * (sub.getSample(ch, i) - dry));
                }
            }
        }

        if (!skipNamInPreamp)
        {
            nam.setBypassed(!target.namEnabled);
            nam.setInputGainDb(target.namInputDb);
            nam.setOutputGainDb(target.namOutputDb);
            nam.setGateEnabled(target.namGateEnabled);
            nam.setGateThresholdDb(target.namGateThreshDb);
            nam.setEqEnabled(target.namEqEnabled);
            nam.setEqBands(target.namBass, target.namMid, target.namTreble);
            nam.process(sub);
        }
    }
}

void AmpCabStage::processNamOnly(juce::AudioBuffer<float>& buffer)
{
    nam.setBypassed(!target.namEnabled);
    nam.setInputGainDb(target.namInputDb);
    nam.setOutputGainDb(target.namOutputDb);
    nam.setGateEnabled(target.namGateEnabled);
    nam.setGateThresholdDb(target.namGateThreshDb);
    nam.setEqEnabled(target.namEqEnabled);
    nam.setEqBands(target.namBass, target.namMid, target.namTreble);
    nam.process(buffer);
}

void AmpCabStage::processPowerAndCab(juce::AudioBuffer<float>& buffer)
{
    const int total = buffer.getNumSamples();
    const int nch   = buffer.getNumChannels();
    const int useCh = std::min(nch, 2);

    for (int off = 0; off < total; off += maxBlock)
    {
        const int n = std::min(maxBlock, total - off);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), nch, off, n);

        if (!powerMix.isSmoothing() && powerMix.getTargetValue() <= 0.0f)
        {
            powerIdle = true;
        }
        else
        {
            powerIdle = false;
            for (int ch = 0; ch < useCh; ++ch)
                dryScratch.copyFrom(ch, 0, sub, ch, 0, n);

            model(activeModel).processPowerAmp(sub);

            // 6 Katana voicings, JC-120, AC-22LX, Acoustic Singer, then the 3 Katana-Bass types
            const int curve = (activeModel == 0) ? activeVoicing
                            : (activeModel == 4) ? 9 + std::clamp(target.bassType, 0, 2)
                                                 : 5 + activeModel;
            loudnessTrim.beginBlock(LoudnessTables::kAmpStage[static_cast<std::size_t>(curve)], target.gain, n);

            for (int i = 0; i < n; ++i)
            {
                const float m    = powerMix.getNextValue();
                const float trim = loudnessTrim.next();
                for (int ch = 0; ch < useCh; ++ch)
                {
                    const float dry = dryScratch.getSample(ch, i);
                    sub.setSample(ch, i, dry + m * (sub.getSample(ch, i) * trim - dry));
                }
            }
        }

        cab.setBypassed(!target.cabEnabled);
        cab.setLowCut(target.lowCutHz);
        cab.setHighCut(target.highCutHz);
        cab.process(sub);

        // Duck around model / voicing / cab-model switches
        if (duck != Duck::Stable)
        {
            for (int i = 0; i < n; ++i)
            {
                float g = 1.0f;
                if (duck == Duck::Out)
                {
                    const float t = static_cast<float>(std::min(duckPos, duckN)) / static_cast<float>(duckN);
                    g             = 0.5f * (1.0f + std::cos(std::numbers::pi_v<float> * t));
                    if (duckPos < duckN)
                        ++duckPos;
                }
                else
                {
                    const float t = static_cast<float>(std::min(duckPos, duckN)) / static_cast<float>(duckN);
                    g             = 0.5f * (1.0f - std::cos(std::numbers::pi_v<float> * t));
                    if (duckPos < duckN)
                        ++duckPos;
                    else
                        duck = Duck::Stable;
                }

                for (int ch = 0; ch < useCh; ++ch)
                    sub.setSample(ch, i, sub.getSample(ch, i) * g);
            }
        }
    }
}

} // namespace BossBD2Sim::DSP
