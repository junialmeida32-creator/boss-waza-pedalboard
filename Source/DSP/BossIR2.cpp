#include "BossIR2.h"
#include "LoudnessTables.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

namespace
{
struct Ir2Voicing
{
    float inputHpHz;
    float preMidHz;
    float preMidDb;
    float driveMin;
    float driveMax;
    float asym;
    float toneMidHz;
    float cabResHz;
    float cabResDb;
    float cabDipHz;
    float cabDipDb;
    float cabPresHz;
    float cabPresDb;
    float cabLpHz;
    float cabTrim;
};

constexpr std::array<Ir2Voicing, BossIR2::kNumTypes> kIr2Voicings {{
    // 0: CLEAN (BOSS Natural Clean + 1x12 V-Type)
    { 68.0f,  750.0f,  0.5f, 0.85f,  2.6f, 0.05f, 650.0f, 115.0f, 2.2f, 420.0f, -1.8f, 3400.0f, 2.0f, 6400.0f, 1.05f },
    // 1: TWN (Twin Reverb + 2x12 A-Type)
    { 65.0f,  900.0f, -1.2f, 0.90f,  3.2f, 0.06f, 550.0f, 105.0f, 2.6f, 460.0f, -3.0f, 4100.0f, 3.2f, 6600.0f, 1.02f },
    // 2: TWEED (1959 Bassman + 4x10 G10 Gold)
    { 72.0f,  680.0f,  2.0f, 1.25f,  6.5f, 0.14f, 620.0f, 125.0f, 2.8f, 380.0f, -1.5f, 2900.0f, 2.6f, 5800.0f, 0.96f },
    // 3: DIAMOND (AC-30 + 2x12 Celestion Blue)
    { 78.0f, 1150.0f,  2.4f, 1.20f,  6.8f, 0.13f, 820.0f, 118.0f, 2.0f, 440.0f, -2.0f, 3600.0f, 4.0f, 6200.0f, 0.95f },
    // 4: CRUNCH (BOSS MDP Crunch + 2x12 G12-65)
    { 82.0f,  850.0f,  2.8f, 1.80f, 10.5f, 0.16f, 700.0f, 112.0f, 2.6f, 410.0f, -2.2f, 3000.0f, 2.8f, 5600.0f, 0.92f },
    // 5: BRIT (1959 Super Lead + 4x12 G12M-Heritage)
    { 85.0f, 1050.0f,  3.4f, 2.20f, 14.5f, 0.18f, 760.0f, 110.0f, 3.0f, 390.0f, -2.4f, 3100.0f, 3.4f, 5500.0f, 0.90f },
    // 6: HI-GAIN (BOSS Hi-Gain + 4x12 G12M Creamback)
    { 92.0f,  950.0f,  3.6f, 3.20f, 21.0f, 0.20f, 720.0f, 105.0f, 3.2f, 430.0f, -2.8f, 2850.0f, 3.0f, 5200.0f, 0.86f },
    // 7: SLDN (SLO-100 + 4x12 Vintage 30)
    { 95.0f, 1100.0f,  4.2f, 3.60f, 24.5f, 0.21f, 800.0f, 108.0f, 3.0f, 420.0f, -2.5f, 2700.0f, 3.8f, 5300.0f, 0.85f },
    // 8: BROWN (Katana Brown + 4x12 V30)
    { 94.0f, 1000.0f,  4.0f, 3.80f, 26.0f, 0.22f, 780.0f, 106.0f, 3.1f, 410.0f, -2.6f, 2750.0f, 3.6f, 5200.0f, 0.84f },
    // 9: MODDED (BOSS Modded + 4x12 G12K-100)
    { 102.0f, 920.0f,  4.4f, 4.40f, 30.0f, 0.22f, 740.0f,  98.0f, 3.5f, 450.0f, -3.2f, 2950.0f, 3.4f, 5400.0f, 0.82f },
    // 10: RFIER (Dual Rectifier Ch2 Modern + 4x12 V30)
    { 108.0f, 820.0f,  3.8f, 4.20f, 29.0f, 0.24f, 540.0f,  96.0f, 3.8f, 480.0f, -3.6f, 2650.0f, 4.0f, 5100.0f, 0.82f }
}};
} // namespace

void BossIR2::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    maxBlock          = std::max(1, maxBlockSize);
    numCh             = std::clamp(numChannels, 1, 2);

    dryBuffer.setSize(2, maxBlock, false, false, true);

    gainSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    levelSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    bassSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    midSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    trebleSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    ambienceSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    bypassWetSmooth.reset(currentSampleRate, kBypassSmoothTimeSec);

    gainSmooth.setCurrentAndTargetValue(targetGain);
    levelSmooth.setCurrentAndTargetValue(targetLevel);
    bassSmooth.setCurrentAndTargetValue(targetBass);
    midSmooth.setCurrentAndTargetValue(targetMiddle);
    trebleSmooth.setCurrentAndTargetValue(targetTreble);
    ambienceSmooth.setCurrentAndTargetValue(targetAmbience);
    bypassWetSmooth.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);

    // Preallocate stereo room ambience delay lines (~13..31 ms)
    static constexpr std::array<std::array<float, kNumAmbLines>, 2> kDelayMs {{
        { 13.7f, 19.3f, 24.9f, 31.1f },
        { 15.1f, 21.1f, 26.3f, 32.7f }
    }};
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int line = 0; line < kNumAmbLines; ++line)
        {
            const int len = std::max(16, static_cast<int>(std::round(kDelayMs[ch][line] * 0.001 * currentSampleRate)));
            ambLengths[ch][line] = len;
            ambBuffers[ch][line].assign(static_cast<std::size_t>(len), 0.0f);
            ambWriteIdx[ch][line] = 0;
        }
    }
    ambDampCoeff = static_cast<float>(std::exp(-2.0 * 3.14159265358979323846 * 4200.0 / currentSampleRate));

    activeType      = targetType;
    lastBassCoeff   = -1.0f;
    lastMidCoeff    = -1.0f;
    lastTrebleCoeff = -1.0f;
    updateAmpAndCabVoicing();
    updateToneStack(targetBass, targetMiddle, targetTreble);
    reset();
}

void BossIR2::reset()
{
    loudnessTrim.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        inputHpf[ch].reset();
        preMidPush[ch].reset();
        interStageHpf[ch].reset();
        eqBass[ch].reset();
        eqMid[ch].reset();
        eqTreble[ch].reset();
        for (auto& s : cabStages[ch])
            s.reset();
        for (int line = 0; line < kNumAmbLines; ++line)
            std::fill(ambBuffers[ch][line].begin(), ambBuffers[ch][line].end(), 0.0f);
        ambWriteIdx[ch].fill(0);
        ambDampState[ch] = 0.0f;
    }
}

void BossIR2::setType(Type newType) noexcept
{
    const int idx = std::clamp(static_cast<int>(newType), 0, kNumTypes - 1);
    targetType = static_cast<Type>(idx);
}

void BossIR2::setGain(float normalizedGain) noexcept
{
    targetGain = std::clamp(normalizedGain, 0.0f, 1.0f);
    gainSmooth.setTargetValue(targetGain);
}

void BossIR2::setLevel(float normalizedLevel) noexcept
{
    targetLevel = std::clamp(normalizedLevel, 0.0f, 1.0f);
    levelSmooth.setTargetValue(targetLevel);
}

void BossIR2::setBass(float normalizedBass) noexcept
{
    targetBass = std::clamp(normalizedBass, 0.0f, 1.0f);
    bassSmooth.setTargetValue(targetBass);
}

void BossIR2::setMiddle(float normalizedMiddle) noexcept
{
    targetMiddle = std::clamp(normalizedMiddle, 0.0f, 1.0f);
    midSmooth.setTargetValue(targetMiddle);
}

void BossIR2::setTreble(float normalizedTreble) noexcept
{
    targetTreble = std::clamp(normalizedTreble, 0.0f, 1.0f);
    trebleSmooth.setTargetValue(targetTreble);
}

void BossIR2::setAmbience(float normalizedAmbience) noexcept
{
    targetAmbience = std::clamp(normalizedAmbience, 0.0f, 1.0f);
    ambienceSmooth.setTargetValue(targetAmbience);
}

void BossIR2::setChannelB(bool isChannelB) noexcept
{
    targetChannelB = isChannelB;
}

void BossIR2::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    bypassWetSmooth.setTargetValue(shouldBypass ? 0.0f : 1.0f);
}

void BossIR2::updateAmpAndCabVoicing() noexcept
{
    const auto& v = kIr2Voicings[static_cast<std::size_t>(std::clamp(static_cast<int>(activeType), 0, kNumTypes - 1))];
    modelDriveMin = v.driveMin;
    modelDriveMax = v.driveMax;
    modelAsym     = v.asym;
    modelMidFreq  = v.toneMidHz;
    modelCabTrim  = v.cabTrim;

    for (int ch = 0; ch < 2; ++ch)
    {
        inputHpf[ch].setHighPass(currentSampleRate, v.inputHpHz, 0.707f);
        preMidPush[ch].setPeaking(currentSampleRate, v.preMidHz, 0.90f, v.preMidDb);
        interStageHpf[ch].setHighPass(currentSampleRate, 32.0f, 0.707f);

        cabStages[ch][0].setPeaking(currentSampleRate, v.cabResHz, 1.6f, v.cabResDb);
        cabStages[ch][1].setPeaking(currentSampleRate, v.cabDipHz, 1.2f, v.cabDipDb);
        cabStages[ch][2].setPeaking(currentSampleRate, v.cabPresHz, 1.5f, v.cabPresDb);
        cabStages[ch][3].setLowPass(currentSampleRate, v.cabLpHz, 0.78f);
    }
    lastMidCoeff = -1.0f;
}

void BossIR2::updateToneStack(float bassVal, float midVal, float trebleVal) noexcept
{
    const float bassDb   = (bassVal - 0.5f) * 18.0f;
    const float midDb    = (midVal - 0.5f) * 18.0f;
    const float trebleDb = (trebleVal - 0.5f) * 18.0f;

    if (std::abs(bassVal - lastBassCoeff) > 0.002f)
    {
        lastBassCoeff = bassVal;
        for (int ch = 0; ch < 2; ++ch)
            eqBass[ch].setLowShelf(currentSampleRate, 115.0f, 0.75f, bassDb);
    }
    if (std::abs(midVal - lastMidCoeff) > 0.002f)
    {
        lastMidCoeff = midVal;
        for (int ch = 0; ch < 2; ++ch)
            eqMid[ch].setPeaking(currentSampleRate, modelMidFreq, 0.85f, midDb);
    }
    if (std::abs(trebleVal - lastTrebleCoeff) > 0.002f)
    {
        lastTrebleCoeff = trebleVal;
        for (int ch = 0; ch < 2; ++ch)
            eqTreble[ch].setHighShelf(currentSampleRate, 3200.0f, 0.75f, trebleDb);
    }
}

void BossIR2::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int channels   = std::min(buffer.getNumChannels(), 2);
    if (numSamples <= 0 || channels <= 0)
        return;

    if (!bypassWetSmooth.isSmoothing() && bypassWetSmooth.getCurrentValue() <= 0.0001f)
        return;

    if (activeType != targetType)
    {
        activeType = targetType;
        updateAmpAndCabVoicing();
    }

    const int chunkCap = dryBuffer.getNumSamples();
    if (chunkCap <= 0)
        return;

    const float chBDriveBoost = targetChannelB ? 1.32f : 1.0f;
    const float chBLevelBoost = targetChannelB ? 1.15f : 1.0f;
    const auto trimCurve      = static_cast<std::size_t>(static_cast<int>(activeType) + (targetChannelB ? kNumTypes : 0));
    loudnessTrim.beginBlock(LoudnessTables::kIr2[trimCurve], targetGain, numSamples);

    for (int offset = 0; offset < numSamples; offset += chunkCap)
    {
        const int chunkSize = std::min(chunkCap, numSamples - offset);
        for (int ch = 0; ch < channels; ++ch)
            dryBuffer.copyFrom(ch, 0, buffer, ch, offset, chunkSize);

        for (int i = 0; i < chunkSize; ++i)
        {
            const float gVal   = gainSmooth.getNextValue();
            const float lvlVal = levelSmooth.getNextValue();
            const float bVal   = bassSmooth.getNextValue();
            const float mVal   = midSmooth.getNextValue();
            const float tVal   = trebleSmooth.getNextValue();
            const float ambVal = ambienceSmooth.getNextValue();
            const float wetMix = bypassWetSmooth.getNextValue();

            if ((i & 15) == 0)
                updateToneStack(bVal, mVal, tVal);

            const float drive = (modelDriveMin + gVal * gVal * (modelDriveMax - modelDriveMin)) * chBDriveBoost;
            const float outGain = (0.15f + lvlVal * 1.45f) * modelCabTrim * chBLevelBoost * loudnessTrim.next();
            const float ambWet  = ambVal * 0.34f;

            for (int ch = 0; ch < channels; ++ch)
            {
                float x = buffer.getSample(ch, offset + i);

                // 1. Pre-amp conditioning
                x = inputHpf[ch].process(x);
                x = preMidPush[ch].process(x);

                // 2. Dual-stage asymmetric tube saturation
                const float s1 = std::tanh(x * drive + modelAsym) - std::tanh(modelAsym);
                float s2       = interStageHpf[ch].process(s1);
                s2             = std::tanh(s2 * (1.25f + gVal * 1.35f));

                // 3. 3-Band Tone Stack
                float y = eqBass[ch].process(s2);
                y       = eqMid[ch].process(y);
                y       = eqTreble[ch].process(y);

                // 4. Minimum-phase Celestion Cab IR cascade
                for (auto& cab : cabStages[static_cast<std::size_t>(ch)])
                    y = cab.process(y);

                // 5. Stereo room AMBIENCE
                float ambSum = 0.0f;
                for (int line = 0; line < kNumAmbLines; ++line)
                {
                    auto& buf = ambBuffers[ch][line];
                    int& idx  = ambWriteIdx[ch][line];
                    const int len = ambLengths[ch][line];
                    const float delayed = buf[static_cast<std::size_t>(idx)];
                    ambSum += delayed * (line % 2 == 0 ? 0.28f : -0.24f);
                    buf[static_cast<std::size_t>(idx)] = y + delayed * 0.36f;
                    if (++idx >= len)
                        idx = 0;
                }
                ambDampState[ch] = (1.0f - ambDampCoeff) * ambSum + ambDampCoeff * ambDampState[ch];
                y = y + ambDampState[ch] * ambWet;

                y *= outGain;

                const float dry = dryBuffer.getSample(ch, i);
                buffer.setSample(ch, offset + i, dry + (y - dry) * wetMix);
            }
        }
    }
}

} // namespace BossBD2Sim::DSP
