#include "BossBD2.h"
#include "LoudnessTables.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossBD2::OversampledFilters::prepare(double sampleRate) noexcept
{
    inputDcBlocker.prepare(sampleRate);
    inputDcBlocker.setCutoff(12.0f);

    stage1PreHpfStd.prepare(sampleRate);
    stage1PreHpfStd.setCutoff(140.0f); // Standard BD-2 open/bright low cut

    stage1PreHpfCust.prepare(sampleRate);
    stage1PreHpfCust.setCutoff(80.0f);  // Waza Custom fuller low-mid body

    stage1To2DcBlocker.prepare(sampleRate);
    stage1To2DcBlocker.setCutoff(12.0f);

    stage1To2Lpf.prepare(sampleRate);
    stage1To2Lpf.setCutoff(5200.0f);

    stage2To3DcBlocker.prepare(sampleRate);
    stage2To3DcBlocker.setCutoff(12.0f);

    stage2To3Lpf.prepare(sampleRate);
    stage2To3Lpf.setCutoff(4600.0f);

    stage3PostDcBlocker.prepare(sampleRate);
    stage3PostDcBlocker.setCutoff(12.0f);
}

void BossBD2::OversampledFilters::reset() noexcept
{
    inputDcBlocker.reset();
    stage1PreHpfStd.reset();
    stage1PreHpfCust.reset();
    stage1To2DcBlocker.reset();
    stage1To2Lpf.reset();
    stage2To3DcBlocker.reset();
    stage2To3Lpf.reset();
    stage3PostDcBlocker.reset();
}

void BossBD2::BaseRateFilters::prepare(double sampleRate) noexcept
{
    tonePivotFilter.prepare(sampleRate);
    tonePivotFilter.setCutoff(820.0f);

    antiFizzLpfStd.prepare(sampleRate);
    antiFizzLpfStd.setCutoff(5800.0f);

    antiFizzLpfCust.prepare(sampleRate);
    antiFizzLpfCust.setCutoff(4400.0f); // Waza Custom smoother sustain
}

void BossBD2::BaseRateFilters::reset() noexcept
{
    tonePivotFilter.reset();
    antiFizzLpfStd.reset();
    antiFizzLpfCust.reset();
}

void BossBD2::ChannelState::prepare(double baseRate, double rate2x, double rate4x) noexcept
{
    osFilters[0].prepare(baseRate);
    osFilters[1].prepare(rate2x);
    osFilters[2].prepare(rate4x);
    baseFilters.prepare(baseRate);
}

void BossBD2::ChannelState::reset() noexcept
{
    for (auto& f : osFilters)
        f.reset();
    baseFilters.reset();
}

void BossBD2::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    baseSampleRate       = (sampleRate > 0.0) ? sampleRate : 44100.0;
    preparedChannels     = std::max(1, numChannels);
    preparedMaxBlockSize = std::max(1, maxBlockSize);

    // Pre-allocate both 2x (order 1) and 4x (order 2) minimum-phase oversamplers
    oversampling2x = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(preparedChannels),
        1u,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        false,
        false);
    oversampling2x->initProcessing(static_cast<size_t>(preparedMaxBlockSize));

    oversampling4x = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(preparedChannels),
        2u,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
        false,
        false);
    oversampling4x->initProcessing(static_cast<size_t>(preparedMaxBlockSize));

    latencyByMode[0] = 0;
    latencyByMode[1] = static_cast<int>(std::round(oversampling2x->getLatencyInSamples()));
    latencyByMode[2] = static_cast<int>(std::round(oversampling4x->getLatencyInSamples()));

    const double rate2x = baseSampleRate * static_cast<double>(oversampling2x->getOversamplingFactor());
    const double rate4x = baseSampleRate * static_cast<double>(oversampling4x->getOversamplingFactor());

    const int maxLat = std::max({ 16, latencyByMode[1], latencyByMode[2] });
    const juce::dsp::ProcessSpec drySpec {
        baseSampleRate,
        static_cast<juce::uint32>(preparedMaxBlockSize),
        static_cast<juce::uint32>(preparedChannels)
    };
    dryDelayLine.setMaximumDelayInSamples(maxLat + 16);
    dryDelayLine.prepare(drySpec);
    updateLatencyForActiveMode();

    channelStates.resize(static_cast<size_t>(preparedChannels));
    for (auto& state : channelStates)
        state.prepare(baseSampleRate, rate2x, rate4x);

    dryBuffer.setSize(preparedChannels, preparedMaxBlockSize, false, false, true);

    stage1Params = {
        .linearGain        = 2.0f,
        .diodeThresholdPos = 0.68f,
        .diodeThresholdNeg = 0.73f,
        .diodeSoftness     = 0.38f,
        .jfetAsymmetryBias = 0.045f,
        .railLimit         = VoltageCalibration::kHalfSupplyRail
    };

    stage2Params = {
        .linearGain        = 1.5f,
        .diodeThresholdPos = 0.66f,
        .diodeThresholdNeg = 0.71f,
        .diodeSoftness     = 0.34f,
        .jfetAsymmetryBias = 0.035f,
        .railLimit         = VoltageCalibration::kHalfSupplyRail
    };

    stage3Params = {
        .linearGain        = 1.65f,
        .diodeThresholdPos = 1.10f,
        .diodeThresholdNeg = 1.16f,
        .diodeSoftness     = 0.48f,
        .jfetAsymmetryBias = 0.025f,
        .railLimit         = VoltageCalibration::kHalfSupplyRail
    };

    smoothedGainByMode[0].reset(baseSampleRate, kSmoothingTimeSec);
    smoothedGainByMode[1].reset(rate2x, kSmoothingTimeSec);
    smoothedGainByMode[2].reset(rate4x, kSmoothingTimeSec);

    smoothedTone.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedLevel.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedInputTrimLinear.reset(baseSampleRate, kSmoothingTimeSec);
    smoothedActiveMix.reset(baseSampleRate, kBypassSmoothingTimeSec);
    smoothedWazaMix.reset(baseSampleRate, kSmoothingTimeSec);

    reset();
}

void BossBD2::updateLatencyForActiveMode() noexcept
{
    const auto modeIdx = static_cast<size_t>(activeOversamplingMode);
    alignedLatencySamples = latencyByMode[modeIdx];
    dryDelayLine.setDelay(static_cast<float>(alignedLatencySamples));
}

void BossBD2::reset()
{
    loudnessTrim.reset();
    if (oversampling2x != nullptr)
        oversampling2x->reset();
    if (oversampling4x != nullptr)
        oversampling4x->reset();

    dryDelayLine.reset();

    for (auto& state : channelStates)
        state.reset();

    dryBuffer.clear();

    for (auto& sg : smoothedGainByMode)
        sg.setCurrentAndTargetValue(targetGain);

    smoothedTone.setCurrentAndTargetValue(targetTone);
    smoothedLevel.setCurrentAndTargetValue(targetLevel);
    smoothedInputTrimLinear.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(targetTrimDb));
    smoothedActiveMix.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);
    smoothedWazaMix.setCurrentAndTargetValue(targetWaza == WazaMode::Custom ? 1.0f : 0.0f);
}

int BossBD2::getLatencySamples() const noexcept
{
    return alignedLatencySamples;
}

void BossBD2::setGain(float normalizedGain) noexcept
{
    targetGain = std::clamp(normalizedGain, 0.0f, 1.0f);
    for (auto& sg : smoothedGainByMode)
        sg.setTargetValue(targetGain);
}

void BossBD2::setTone(float normalizedTone) noexcept
{
    targetTone = std::clamp(normalizedTone, 0.0f, 1.0f);
    smoothedTone.setTargetValue(targetTone);
}

void BossBD2::setLevel(float normalizedLevel) noexcept
{
    targetLevel = std::clamp(normalizedLevel, 0.0f, 1.0f);
    smoothedLevel.setTargetValue(targetLevel);
}

void BossBD2::setInputTrimDb(float trimDb) noexcept
{
    targetTrimDb = std::clamp(trimDb, -12.0f, 12.0f);
    smoothedInputTrimLinear.setTargetValue(juce::Decibels::decibelsToGain(targetTrimDb));
}

void BossBD2::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    smoothedActiveMix.setTargetValue(targetBypassed ? 0.0f : 1.0f);
}

void BossBD2::setWazaMode(WazaMode mode) noexcept
{
    targetWaza = mode;
    smoothedWazaMix.setTargetValue(targetWaza == WazaMode::Custom ? 1.0f : 0.0f);
}

void BossBD2::setOversamplingMode(OversamplingMode mode) noexcept
{
    if (activeOversamplingMode == mode)
        return;

    activeOversamplingMode = mode;
    updateLatencyForActiveMode();
}

float BossBD2::applySoftDigitalCeiling(float sample) noexcept
{
    constexpr float kThreshold = 0.85f;
    constexpr float kHeadroom  = 0.13f;

    const float absVal = std::abs(sample);
    if (absVal <= kThreshold)
        return sample;

    const float excess = absVal - kThreshold;
    const float shaped = kThreshold + kHeadroom * std::tanh(excess / kHeadroom);
    return std::copysign(shaped, sample);
}

void BossBD2::process(juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = std::min(buffer.getNumChannels(), preparedChannels);
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    // 1. Capture latency-aligned dry signal for clickless bypass crossfade
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* inPtr = buffer.getReadPointer(ch);
        float* dryPtr      = dryBuffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            dryDelayLine.pushSample(ch, inPtr[i]);
            dryPtr[i] = dryDelayLine.popSample(ch);
        }
    }

    // Fast path when completely bypassed and smoother has settled (latency-aligned)
    if (targetBypassed && !smoothedActiveMix.isSmoothing() && smoothedActiveMix.getCurrentValue() <= 0.0f)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.copyFrom(ch, 0, dryBuffer, ch, 0, numSamples);
        return;
    }

    // Apply input trim & convert to virtual volts
    for (int i = 0; i < numSamples; ++i)
    {
        const float trimGain = smoothedInputTrimLinear.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float x = buffer.getSample(ch, i) * trimGain;
            buffer.setSample(ch, i, VoltageCalibration::toVolts(x));
        }
    }

    // 2. Selectable Oversampled Nonlinear Cascade (1x / 2x / 4x)
    const size_t modeIdx = static_cast<size_t>(activeOversamplingMode);
    juce::dsp::Oversampling<float>* activeOversampler = nullptr;
    if (activeOversamplingMode == OversamplingMode::Over2x)
        activeOversampler = oversampling2x.get();
    else if (activeOversamplingMode == OversamplingMode::Over4x)
        activeOversampler = oversampling4x.get();

    // Advance Waza mix once per block or smoothly per base sample; use block-start/current for OS stage
    // and advance smoothedWazaMix sample-by-sample in the base-rate loop
    const float wazaMixForStages = smoothedWazaMix.getCurrentValue();
    const float wazaGainBoost    = 1.0f + 0.18f * wazaMixForStages; // +18% gain in Custom mode

    juce::dsp::AudioBlock<float> baseBlock(
        buffer.getArrayOfWritePointers(),
        static_cast<size_t>(numChannels),
        static_cast<size_t>(numSamples));

    auto runNonlinearCascade = [&](juce::dsp::AudioBlock<float>& block)
    {
        const size_t osNumSamples = block.getNumSamples();
        auto& gainSmoother        = smoothedGainByMode[modeIdx];

        for (size_t osIdx = 0; osIdx < osNumSamples; ++osIdx)
        {
            const float gainNorm  = gainSmoother.getNextValue();
            const float gainTaper = std::pow(gainNorm, 2.0f);

            stage1Params.linearGain = (1.2f + gainTaper * 8.8f) * wazaGainBoost;
            stage2Params.linearGain = (1.1f + gainTaper * 6.4f) * wazaGainBoost;

            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto& filters = channelStates[static_cast<size_t>(ch)].osFilters[modeIdx];
                float* osData = block.getChannelPointer(static_cast<size_t>(ch));

                float v = osData[osIdx];

                // Input DC block & blended S/C pre-gain HPF (~140 Hz Std vs ~80 Hz Custom)
                v = filters.inputDcBlocker.processHighPass(v);
                const float vStd  = filters.stage1PreHpfStd.processHighPass(v);
                const float vCust = filters.stage1PreHpfCust.processHighPass(v);
                v = vStd + wazaMixForStages * (vCust - vStd);

                // Stage 1 (coupled dual-gang)
                v = DiscreteGainStage::processSample(v, stage1Params);
                v = filters.stage1To2DcBlocker.processHighPass(v);
                v = filters.stage1To2Lpf.processLowPass(v);

                // Stage 2 (coupled dual-gang)
                v = DiscreteGainStage::processSample(v, stage2Params);
                v = filters.stage2To3DcBlocker.processHighPass(v);
                v = filters.stage2To3Lpf.processLowPass(v);

                // Stage 3 (fixed discrete output stage)
                v = DiscreteGainStage::processSample(v, stage3Params);
                v = filters.stage3PostDcBlocker.processHighPass(v);

                osData[osIdx] = v;
            }
        }
    };

    if (activeOversampler != nullptr)
    {
        auto oversampledBlock = activeOversampler->processSamplesUp(baseBlock);
        runNonlinearCascade(oversampledBlock);
        activeOversampler->processSamplesDown(baseBlock);
    }
    else
    {
        runNonlinearCascade(baseBlock);
    }

    loudnessTrim.beginBlock(LoudnessTables::kBd2[targetWaza == WazaMode::Custom ? 1 : 0], targetGain, numSamples);

    // 3. Base-rate Post-Processing: Tone Stack (~820 Hz pivot), S/C Anti-Fizz, Level & Soft Ceiling
    for (int i = 0; i < numSamples; ++i)
    {
        const float toneVal   = smoothedTone.getNextValue();
        const float levelVal  = smoothedLevel.getNextValue();
        const float activeMix = smoothedActiveMix.getNextValue();
        const float wazaMix   = smoothedWazaMix.getNextValue();

        const float tilt     = (toneVal - 0.5f) * 2.0f;
        const float lowGain  = 1.0f - 0.55f * std::max(0.0f, tilt) + 0.25f * std::max(0.0f, -tilt);
        const float highGain = 1.0f + 0.65f * std::max(0.0f, tilt) - 0.72f * std::max(0.0f, -tilt);
        const float levelGain = std::pow(levelVal, 1.6f) * 2.2f;
        const float trim      = loudnessTrim.next();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto& baseFilters = channelStates[static_cast<size_t>(ch)].baseFilters;
            float digital     = VoltageCalibration::toDigital(buffer.getSample(ch, i));

            // Tone stack (~820 Hz pivot)
            float lp = 0.0f;
            float hp = 0.0f;
            baseFilters.tonePivotFilter.processSplit(digital, lp, hp);
            digital = lp * lowGain + hp * highGain;

            // Output anti-fizz LPF (blended ~5800 Hz Std vs ~4400 Hz Custom)
            const float lpfStd  = baseFilters.antiFizzLpfStd.processLowPass(digital);
            const float lpfCust = baseFilters.antiFizzLpfCust.processLowPass(digital);
            digital = lpfStd + wazaMix * (lpfCust - lpfStd);

            // Level + soft digital clipping protection
            digital = applySoftDigitalCeiling(digital * levelGain) * trim;

            // Clickless latency-aligned bypass crossfade
            const float dry = dryBuffer.getSample(ch, i);
            const float out = dry + activeMix * (digital - dry);

            buffer.setSample(ch, i, out);
        }
    }
}

} // namespace BossBD2Sim::DSP
