#include "BossIR200.h"
#include "LoudnessTables.h"

#include <algorithm>
#include <cmath>

namespace BossBD2Sim::DSP
{

void BossIR200::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    currentSampleRate = std::max(8000.0, sampleRate);
    maxBlock          = std::max(1, maxBlockSize);
    numCh             = std::clamp(numChannels, 1, 2);

    gainSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    levelSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    bassSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    midSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    trebleSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    ambSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    irMixSmooth.reset(currentSampleRate, kParamSmoothTimeSec);
    bypassWetSmooth.reset(currentSampleRate, kBypassSmoothTimeSec);

    gainSmooth.setCurrentAndTargetValue(targetGain);
    levelSmooth.setCurrentAndTargetValue(targetLevel);
    bassSmooth.setCurrentAndTargetValue(targetBass);
    midSmooth.setCurrentAndTargetValue(targetMiddle);
    trebleSmooth.setCurrentAndTargetValue(targetTreble);
    ambSmooth.setCurrentAndTargetValue(targetAmbLevel);
    irMixSmooth.setCurrentAndTargetValue(targetIrMix);
    bypassWetSmooth.setCurrentAndTargetValue(targetBypassed ? 0.0f : 1.0f);

    dryBuffer.setSize(2, maxBlock, false, true, true);
    cabABuffer.setSize(2, maxBlock, false, true, true);
    cabBBuffer.setSize(2, maxBlock, false, true, true);

    cabA.prepare(currentSampleRate, maxBlock, numCh);
    cabB.prepare(currentSampleRate, maxBlock, numCh);
    setCabAModel(cabAPresetIdx);
    setCabBModel(cabBPresetIdx);

    const double srScale = currentSampleRate / 48000.0;
    constexpr std::array<int, kNumAmbLines> kBaseDelays {{ 311, 467, 673, 919 }};
    for (std::size_t i = 0; i < kNumAmbLines; ++i)
    {
        ambLengths[i] = std::max(32, static_cast<int>(std::round(static_cast<double>(kBaseDelays[i]) * srScale * 2.5)));
        ambLines[i].assign(static_cast<std::size_t>(ambLengths[i]), 0.0f);
    }

    updateAmpVoicing();
    reset();
}

void BossIR200::reset()
{
    loudnessTrim.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        inputHpf[static_cast<std::size_t>(ch)].reset();
        midShape[static_cast<std::size_t>(ch)].reset();
        bassFilter[static_cast<std::size_t>(ch)].reset();
        midFilter[static_cast<std::size_t>(ch)].reset();
        trebleFilter[static_cast<std::size_t>(ch)].reset();
        dcBlocker[static_cast<std::size_t>(ch)].reset();
    }
    cabA.reset();
    cabB.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        cabAMicFilter[static_cast<std::size_t>(ch)].reset();
        cabADistFilter[static_cast<std::size_t>(ch)].reset();
        cabBMicFilter[static_cast<std::size_t>(ch)].reset();
        cabBDistFilter[static_cast<std::size_t>(ch)].reset();
    }
    for (auto& line : ambLines)
        std::fill(line.begin(), line.end(), 0.0f);
    ambWriteIdx.fill(0);
    ambLpState.fill(0.0f);
    lastBassCoeff   = -1.0f;
    lastMidCoeff    = -1.0f;
    lastTrebleCoeff = -1.0f;
}

void BossIR200::setAmpType(AmpType type) noexcept
{
    const int clamped = std::clamp(static_cast<int>(type), 0, kNumAmpTypes - 1);
    targetAmpType     = static_cast<AmpType>(clamped);
    if (targetAmpType != activeAmpType)
    {
        activeAmpType = targetAmpType;
        updateAmpVoicing();
    }
}

void BossIR200::setGain(float norm) noexcept         { targetGain     = std::clamp(norm, 0.0f, 1.0f); gainSmooth.setTargetValue(targetGain); }
void BossIR200::setLevel(float norm) noexcept        { targetLevel    = std::clamp(norm, 0.0f, 1.0f); levelSmooth.setTargetValue(targetLevel); }
void BossIR200::setBass(float norm) noexcept         { targetBass     = std::clamp(norm, 0.0f, 1.0f); bassSmooth.setTargetValue(targetBass); }
void BossIR200::setMiddle(float norm) noexcept       { targetMiddle   = std::clamp(norm, 0.0f, 1.0f); midSmooth.setTargetValue(targetMiddle); }
void BossIR200::setTreble(float norm) noexcept       { targetTreble   = std::clamp(norm, 0.0f, 1.0f); trebleSmooth.setTargetValue(targetTreble); }
void BossIR200::setAmbienceLevel(float norm) noexcept{ targetAmbLevel = std::clamp(norm, 0.0f, 1.0f); ambSmooth.setTargetValue(targetAmbLevel); }
void BossIR200::setAmbienceType(AmbienceType t) noexcept
{
    targetAmbType = static_cast<AmbienceType>(std::clamp(static_cast<int>(t), 0, kNumAmbienceType - 1));
}
static void configureIrPresetSlot(int presetIdx,
                                  double sr,
                                  CabProcessor& cab,
                                  std::array<Biquad, 2>& micFilter,
                                  std::array<Biquad, 2>& distFilter) noexcept
{
    const int idx = std::clamp(presetIdx, 0, BossIR200::kNumIrPresets - 1);
    if (idx == BossIR200::kUserIrPresetIdx)
    {
        cab.setModel(CabProcessor::kUserIrModel);
        for (std::size_t ch = 0; ch < 2; ++ch)
        {
            micFilter[ch].setPeaking(sr, 2000.0, 0.707, 0.0);
            distFilter[ch].setHighShelf(sr, 6000.0, 0.707, 0.0);
        }
        return;
    }

    int baseCabModel = 2;
    int micIdx       = 0;
    bool isLong      = false;

    if (idx < 96)
    {
        // 8 BOSS Guitar cabinets x 6 mics x 2 distances
        const int cabGroup = idx / 12;
        const int sub      = idx % 12;
        micIdx = sub / 2;
        isLong = (sub % 2) == 1;
        static constexpr std::array<int, 8> kGtrBase {{ 0, 1, 1, 0, 0, 2, 2, 2 }};
        baseCabModel = kGtrBase[static_cast<std::size_t>(cabGroup)];
    }
    else if (idx < 144)
    {
        // 4 BOSS Bass cabinets x 6 mics x 2 distances
        const int bassIdx  = idx - 96;
        const int cabGroup = bassIdx / 12;
        const int sub      = bassIdx % 12;
        micIdx = sub / 2;
        isLong = (sub % 2) == 1;
        static constexpr std::array<int, 4> kBassBase {{ 5, 5, 6, 6 }};
        baseCabModel = kBassBase[static_cast<std::size_t>(cabGroup)];
    }
    else
    {
        // 10 Celestion Digital IRs (indices 144..153)
        const int celIdx = idx - 144;
        static constexpr std::array<int, 10> kCelBase {{ 0, 0, 1, 1, 2, 2, 2, 2, 2, 2 }};
        static constexpr std::array<int, 10> kCelMic  {{ 3, 3, 1, 3, 0, 3, 0, 3, 4, 4 }};
        baseCabModel = kCelBase[static_cast<std::size_t>(celIdx)];
        micIdx       = kCelMic[static_cast<std::size_t>(celIdx)];
        isLong       = (celIdx == 9); // MULTI+ROOM
    }

    cab.setModel(baseCabModel);

    // Acoustic microphone EQ shaping (SM57, MD421, C451B, R121, D57+R121, U87)
    double micFreq = 2600.0;
    double micQ    = 1.1;
    double micDb   = 0.0;
    switch (micIdx)
    {
        case 0: micFreq = 2900.0; micQ = 1.25; micDb =  2.8; break; // DYN57 (SM57 upper-mid bite)
        case 1: micFreq = 180.0;  micQ = 0.85; micDb =  2.4; break; // DYN421 (MD-421 extended low end)
        case 2: micFreq = 5200.0; micQ = 0.90; micDb =  2.6; break; // CND451 (C451B crisp top)
        case 3: micFreq = 1400.0; micQ = 0.80; micDb = -2.2; break; // RBN121 (R-121 warm ribbon)
        case 4: micFreq = 2200.0; micQ = 0.95; micDb =  1.2; break; // D57+R121 (balanced blend)
        case 5: micFreq = 3800.0; micQ = 0.70; micDb =  0.8; break; // CND87 (U87 flat condenser)
    }
    const double distHighDb = isLong ? -2.4 : 0.6;
    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        micFilter[ch].setPeaking(sr, micFreq, micQ, micDb);
        distFilter[ch].setHighShelf(sr, 4800.0, 0.707, distHighDb);
    }
}

void BossIR200::setCabAModel(int cabPresetIdx) noexcept
{
    cabAPresetIdx = std::clamp(cabPresetIdx, 0, kNumIrPresets - 1);
    configureIrPresetSlot(cabAPresetIdx, currentSampleRate, cabA, cabAMicFilter, cabADistFilter);
}

void BossIR200::setCabBModel(int cabPresetIdx) noexcept
{
    cabBPresetIdx = std::clamp(cabPresetIdx, 0, kNumIrPresets - 1);
    configureIrPresetSlot(cabBPresetIdx, currentSampleRate, cabB, cabBMicFilter, cabBDistFilter);
}

juce::String BossIR200::getIrPresetCabName(int idx)
{
    const int i = std::clamp(idx, 0, kNumIrPresets - 1);
    if (i == kUserIrPresetIdx)
        return "Custom User WAV";
    if (i < 96)
    {
        static constexpr std::array<const char*, 8> kGtrCabs {{
            "1x12\" Original", "2x12\" Roland JC-120", "2x12\" Fender Twin", "2x12\" VOX AC-30",
            "4x10\" Fender Bassman", "4x12\" Marshall GB", "4x12\" Marshall G12T", "4x12\" Bogner Uber"
        }};
        return kGtrCabs[static_cast<std::size_t>(i / 12)];
    }
    if (i < 144)
    {
        static constexpr std::array<const char*, 4> kBassCabs {{
            "1x18\" SWR Big Ben", "2x15\" Wide Bass", "4x10\" SWR Goliath", "8x10\" Ampeg 810E"
        }};
        return kBassCabs[static_cast<std::size_t>((i - 96) / 12)];
    }
    static constexpr std::array<const char*, 10> kCelCabs {{
        "1x12\" Celestion Cream", "1x12\" Celestion Ruby", "2x12\" Celestion Blue", "2x12\" Celestion G12H",
        "4x12\" Celestion V30", "4x12\" Celestion G12T", "4x12\" Celestion Creamback", "4x12\" Celestion Greenback",
        "4x12\" Celestion G12H", "4x12\" Celestion V30"
    }};
    return kCelCabs[static_cast<std::size_t>(i - 144)];
}

juce::String BossIR200::getIrPresetMicName(int idx)
{
    const int i = std::clamp(idx, 0, kNumIrPresets - 1);
    if (i == kUserIrPresetIdx)
        return "Custom WAV";
    if (i < 144)
    {
        static constexpr std::array<const char*, 12> kMics {{
            "SM57 Close", "SM57 Room", "MD-421 Close", "MD-421 Room",
            "C451B Close", "C451B Room", "R-121 Close", "R-121 Room",
            "SM57+R121 Close", "SM57+R121 Room", "U87 Close", "U87 Room"
        }};
        return kMics[static_cast<std::size_t>(i % 12)];
    }
    static constexpr std::array<const char*, 10> kCelMics {{
        "R-121 Dark", "Multi-Mic", "MD-421 Balanced", "R-121 Balanced", "SM57 Fat",
        "R-121 Balanced", "SM57 Bright", "R-121 Bright", "MD-421 + R-121", "Multi + Room"
    }};
    return kCelMics[static_cast<std::size_t>(i - 144)];
}

juce::String BossIR200::getIrPresetCabDescription(int idx)
{
    const int i = std::clamp(idx, 0, kNumIrPresets - 1);
    if (i == kUserIrPresetIdx)
        return "Custom User WAV Impulse Response";
    if (i < 96)
    {
        static constexpr std::array<const char*, 8> kGtrDesc {{
            "1x12\" Original Open",
            "2x12\" Roland JC-120 Open",
            "2x12\" Fender Twin Reverb (Jensen C-12K)",
            "2x12\" VOX AC-30 (Celestion Greenback)",
            "4x10\" Fender Bassman (Jensen P10R)",
            "4x12\" Marshall 1960B (Celestion G12M Greenback)",
            "4x12\" Marshall 1960B (Celestion G12T-75)",
            "4x12\" Bogner Ubercab (Celestion Greenback)"
        }};
        return kGtrDesc[static_cast<std::size_t>(i / 12)];
    }
    if (i < 144)
    {
        static constexpr std::array<const char*, 4> kBassDesc {{
            "1x18\" SWR Big Ben Bass Reflex",
            "2x15\" Wide Range Bass Closed",
            "4x10\" SWR Goliath w/ Horn Tweeter",
            "8x10\" Ampeg 810E Closed"
        }};
        return kBassDesc[static_cast<std::size_t>((i - 96) / 12)];
    }
    static constexpr std::array<const char*, 10> kCelDesc {{
        "1x12\" Celestion Cream (Open)",
        "1x12\" Celestion Ruby (Open)",
        "2x12\" Celestion Alnico Blue (Open)",
        "2x12\" Celestion Heritage G12H-55 (Closed)",
        "4x12\" Celestion Vintage 30 (Closed)",
        "4x12\" Celestion G12T-75 (Closed)",
        "4x12\" Celestion G12H-75 Creamback (Closed)",
        "4x12\" Celestion G12M Greenback (Closed)",
        "4x12\" Celestion Heritage G12H-55 (Closed)",
        "4x12\" Celestion Vintage 30 (Closed)"
    }};
    return kCelDesc[static_cast<std::size_t>(i - 144)];
}

juce::String BossIR200::getIrPresetMicDescription(int idx)
{
    const int i = std::clamp(idx, 0, kNumIrPresets - 1);
    if (i == kUserIrPresetIdx)
        return "Custom .wav IR";
    if (i < 144)
    {
        static constexpr std::array<const char*, 12> kMicDesc {{
            "Shure SM57 (Close)",      "Shure SM57 (Room)",
            "Sennheiser MD-421 (Close)", "Sennheiser MD-421 (Room)",
            "AKG C451B (Close)",       "AKG C451B (Room)",
            "Royer R-121 (Close)",     "Royer R-121 (Room)",
            "Shure SM57 + Royer R-121 (Close)", "Shure SM57 + Royer R-121 (Room)",
            "Neumann U87 (Close)",     "Neumann U87 (Room)"
        }};
        return kMicDesc[static_cast<std::size_t>(i % 12)];
    }
    static constexpr std::array<const char*, 10> kCelMicDesc {{
        "Royer R-121 Dark",        "Multi-Mic Blend",
        "Sennheiser MD-421 Balanced", "Royer R-121 Balanced",
        "Shure SM57 Fat",          "Royer R-121 Balanced",
        "Shure SM57 Bright",       "Royer R-121 Bright",
        "MD-421 + Royer R-121",    "Multi-Mic + Room"
    }};
    return kCelMicDesc[static_cast<std::size_t>(i - 144)];
}

const std::array<BossIR200::FactoryMemory, BossIR200::kNumFactoryMemories>& BossIR200::getFactoryMemories() noexcept
{
    static constexpr std::array<FactoryMemory, kNumFactoryMemories> kMemories {{
        // Guitar Factory Memories (001-028, Official BOSS IR-200 Sound List with real amp/cab names)
        {  1, "Clean Natural 1",     "1x12\" Original Open (SM57 + R-121)",                0,   8,   8, false },
        {  2, "Roland JC-120 1",     "2x12\" Roland JC-120 (Royer R-121)",                 1,  18,  18, false },
        {  3, "Fender Twin 1",       "2x12\" Fender Twin Jensen C-12K (Neumann U87)",      2,  34,  34, false },
        {  4, "Fender Bassman 1",    "4x10\" Fender Bassman Jensen P10R (MD-421)",         4,  50,  50, false },
        {  5, "VOX AC-30 1",         "2x12\" VOX AC-30 Greenback (Shure SM57)",            3,  36,  36, false },
        {  6, "X-Hi Gain 1",         "4x12\" Marshall 1960B Greenback (Shure SM57)",       5,  60,  60, false },
        {  7, "Marshall 1959 1",     "4x12\" Celestion Greenback (Royer R-121 Bright)",    6, 151, 151, false },
        {  8, "Bogner Uberschall 1", "4x12\" Celestion Vintage 30 (Multi + Room)",         7, 153, 153, false },
        {  9, "Clean Natural 2",     "1x12\" Original Open Alt (SM57 + R-121)",            0,   8,   8, false },
        { 10, "Roland JC-120 2",     "2x12\" Roland JC-120 Alt (Royer R-121)",             1,  18,  18, false },
        { 11, "Fender Twin 2",       "2x12\" Fender Twin Jensen C-12K (Shure SM57)",       2,  24,  24, false },
        { 12, "Fender Bassman 2",    "4x10\" Fender Bassman Crunch (MD-421)",              4,  50,  50, false },
        { 13, "VOX AC-30 2",         "2x12\" VOX AC-30 Drive (Sennheiser MD-421)",         3,  38,  38, false },
        { 14, "X-Hi Gain 2",         "4x12\" Marshall 1960B Lead (Shure SM57)",            5,  60,  60, false },
        { 15, "Marshall 1959 2",     "4x12\" Marshall 1960B Greenback (Neumann U87)",      6,  70,  70, false },
        { 16, "Bogner Uberschall 2", "4x12\" Celestion V30 Lead (Multi + Room)",           7, 153, 153, false },
        { 17, "Fender Twin 3",       "2x12\" Celestion Heritage G12H-55 (R-121)",          2, 147, 147, false },
        { 18, "Fender Twin 4",       "2x12\" Celestion G12H-55 Warm (R-121)",              2, 147, 147, false },
        { 19, "Fender Bassman 3",    "4x10\" Fender Bassman Jensen P10R (Neumann U87)",    4,  58,  58, false },
        { 20, "Fender Bassman 4",    "4x10\" Fender Bassman Lead (Neumann U87)",           4,  58,  58, false },
        { 21, "VOX AC-30 3",         "2x12\" Celestion Alnico Blue (MD-421)",              3, 146, 146, false },
        { 22, "VOX AC-30 4",         "2x12\" Celestion Alnico Blue Bright (MD-421)",       3, 146, 146, false },
        { 23, "X-Hi Gain 3",         "4x12\" Celestion Creamback (SM57 Bright)",           5, 150, 150, false },
        { 24, "X-Hi Gain 4",         "4x12\" Celestion Creamback Tight (SM57)",            5, 150, 150, false },
        { 25, "Marshall 1959 3",     "4x12\" Celestion G12T-75 (Royer R-121)",             6, 149, 149, false },
        { 26, "Marshall 1959 4",     "4x12\" Celestion G12T-75 Hot (Royer R-121)",         6, 149, 149, false },
        { 27, "Bogner Uberschall 3", "4x12\" Bogner Ubercab (SM57 + R-121)",               7,  92,  92, false },
        { 28, "Bogner Uberschall 4", "4x12\" Bogner Ubercab Scooped (SM57 + R-121)",       7,  92,  92, false },
        // Bass Factory Memories (029-032)
        { 29, "Clean Natural Bass",  "2x15\" Wide Range Bass (Neumann U87)",               8, 118, 118, true  },
        { 30, "Fingerstyle Bass",    "2x15\" Wide Range Bass (Sennheiser MD-421)",         8, 110, 110, true  },
        { 31, "Ampeg SVT Pick Bass", "8x10\" Ampeg 810E (Shure SM57 Room)",               10, 133, 133, true  },
        { 32, "X-Drive Bass",        "2x15\" Wide Range Bass (Neumann U87)",               9, 118, 118, true  }
    }};
    return kMemories;
}
void BossIR200::setDualIrMix(float normMix) noexcept   { targetIrMix = std::clamp(normMix, 0.0f, 1.0f); irMixSmooth.setTargetValue(targetIrMix); }
void BossIR200::setBypassed(bool shouldBypass) noexcept
{
    targetBypassed = shouldBypass;
    bypassWetSmooth.setTargetValue(shouldBypass ? 0.0f : 1.0f);
}

bool BossIR200::loadUserIrA(const juce::File& file) { return cabA.loadUserIR(file); }
bool BossIR200::loadUserIrB(const juce::File& file) { return cabB.loadUserIR(file); }
void BossIR200::clearUserIrA() { cabA.clearUserIR(); }
void BossIR200::clearUserIrB() { cabB.clearUserIR(); }

void BossIR200::updateAmpVoicing() noexcept
{
    float hpfHz  = 65.0f;
    float midDb  = 1.5f;
    float midQ   = 0.85f;
    modelMidFreq = 720.0f;

    switch (activeAmpType)
    {
        case AmpType::Natural:      modelDriveMin = 0.8f; modelDriveMax = 2.8f;  modelAsym = 0.04f; hpfHz = 55.0f;  modelMidFreq = 620.0f;  midDb =  0.2f; break; // 01 NATURAL (unembellished clean)
        case AmpType::JC120:        modelDriveMin = 0.8f; modelDriveMax = 2.6f;  modelAsym = 0.03f; hpfHz = 55.0f;  modelMidFreq = 600.0f;  midDb = -1.5f; break; // 02 JC-120
        case AmpType::TwinCombo:    modelDriveMin = 0.9f; modelDriveMax = 4.2f;  modelAsym = 0.07f; hpfHz = 58.0f;  modelMidFreq = 540.0f;  midDb = -1.6f; break; // 03 TWIN COMBO
        case AmpType::DiamondAmp:   modelDriveMin = 1.3f; modelDriveMax = 8.4f;  modelAsym = 0.12f; hpfHz = 70.0f;  modelMidFreq = 1100.0f; midDb =  2.0f; break; // 04 DIAMOND AMP (VOX AC30)
        case AmpType::TweedCombo:   modelDriveMin = 1.2f; modelDriveMax = 7.4f;  modelAsym = 0.14f; hpfHz = 62.0f;  modelMidFreq = 750.0f;  midDb =  2.2f; break; // 05 TWEED COMBO (Fender Bassman 4x10)
        case AmpType::XHiGain:      modelDriveMin = 2.2f; modelDriveMax = 22.0f; modelAsym = 0.17f; hpfHz = 95.0f;  modelMidFreq = 950.0f;  midDb =  3.4f; break; // 06 X-HI GAIN (BOSS MDP)
        case AmpType::BritishStack: modelDriveMin = 1.7f; modelDriveMax = 14.5f; modelAsym = 0.16f; hpfHz = 75.0f;  modelMidFreq = 820.0f;  midDb =  3.6f; break; // 07 BRITISH STACK (Marshall 1959)
        case AmpType::BgrUbMetal:   modelDriveMin = 2.6f; modelDriveMax = 27.0f; modelAsym = 0.20f; hpfHz = 98.0f;  modelMidFreq = 1020.0f; midDb =  3.2f; break; // 08 BGR UB METAL (Bogner Uberschall)
        case AmpType::NaturalBass:  modelDriveMin = 0.9f; modelDriveMax = 3.2f;  modelAsym = 0.04f; hpfHz = 30.0f;  modelMidFreq = 450.0f;  midDb =  0.5f; break; // 09 NATURAL BASS
        case AmpType::XDriveBass:   modelDriveMin = 1.6f; modelDriveMax = 14.0f; modelAsym = 0.16f; hpfHz = 35.0f;  modelMidFreq = 680.0f;  midDb =  2.8f; break; // 10 X-DRIVE BASS (BOSS MDP)
        case AmpType::ConcertBass:  modelDriveMin = 1.1f; modelDriveMax = 6.2f;  modelAsym = 0.10f; hpfHz = 32.0f;  modelMidFreq = 520.0f;  midDb =  1.9f; break; // 11 CONCERT BASS (Ampeg SVT)
    }

    for (std::size_t ch = 0; ch < 2; ++ch)
    {
        inputHpf[ch].setHighPass(currentSampleRate, hpfHz, 0.707f);
        midShape[ch].setPeaking(currentSampleRate, modelMidFreq, midQ, midDb);
        dcBlocker[ch].setHighPass(currentSampleRate, 18.0f, 0.707f);
    }
    lastBassCoeff   = -1.0f;
    lastMidCoeff    = -1.0f;
    lastTrebleCoeff = -1.0f;
}

void BossIR200::updateToneStack(float bassVal, float midVal, float trebleVal) noexcept
{
    const float bassDb   = (bassVal   - 0.5f) * 16.0f;
    const float midDb    = (midVal    - 0.5f) * 14.0f;
    const float trebleDb = (trebleVal - 0.5f) * 16.0f;

    const bool isBassAmp = (static_cast<int>(activeAmpType) >= kNumGuitarAmps);
    const float bassFreq   = isBassAmp ? 85.0f : 115.0f;
    const float midFreq    = isBassAmp ? 480.0f : modelMidFreq;
    const float trebleFreq = isBassAmp ? 2600.0f : 3200.0f;

    if (std::abs(bassVal - lastBassCoeff) > 0.002f)
    {
        lastBassCoeff = bassVal;
        for (auto& f : bassFilter)
            f.setLowShelf(currentSampleRate, bassFreq, 0.707f, bassDb);
    }
    if (std::abs(midVal - lastMidCoeff) > 0.002f)
    {
        lastMidCoeff = midVal;
        for (auto& f : midFilter)
            f.setPeaking(currentSampleRate, midFreq, 0.85f, midDb);
    }
    if (std::abs(trebleVal - lastTrebleCoeff) > 0.002f)
    {
        lastTrebleCoeff = trebleVal;
        for (auto& f : trebleFilter)
            f.setHighShelf(currentSampleRate, trebleFreq, 0.707f, trebleDb);
    }
}

void BossIR200::process(juce::AudioBuffer<float>& buffer)
{
    const int totalSamples = buffer.getNumSamples();
    const int activeChans  = std::min(buffer.getNumChannels(), numCh);
    if (totalSamples <= 0 || activeChans <= 0)
        return;

    if (targetBypassed && !bypassWetSmooth.isSmoothing() && bypassWetSmooth.getCurrentValue() <= 0.0f)
        return;

    const int chunkCap = std::min({ maxBlock,
                                    dryBuffer.getNumSamples(),
                                    cabABuffer.getNumSamples(),
                                    cabBBuffer.getNumSamples() });
    if (chunkCap <= 0)
        return;

    loudnessTrim.beginBlock(LoudnessTables::kIr200[static_cast<std::size_t>(activeAmpType)], targetGain, totalSamples);

    float ambFeedback = 0.42f;
    float ambDamp     = 0.35f;
    if (targetAmbType == AmbienceType::Studio)
    {
        ambFeedback = 0.52f;
        ambDamp     = 0.25f;
    }
    else if (targetAmbType == AmbienceType::Hall)
    {
        ambFeedback = 0.68f;
        ambDamp     = 0.45f;
    }

    for (int offset = 0; offset < totalSamples; offset += chunkCap)
    {
        const int chunkSize = std::min(chunkCap, totalSamples - offset);

        for (int ch = 0; ch < activeChans; ++ch)
            dryBuffer.copyFrom(ch, 0, buffer, ch, offset, chunkSize);

        // 1. Preamp + Tone Stack
        for (int i = 0; i < chunkSize; ++i)
        {
            const float gVal = gainSmooth.getNextValue();
            const float bVal = bassSmooth.getNextValue();
            const float mVal = midSmooth.getNextValue();
            const float tVal = trebleSmooth.getNextValue();
            if ((i & 7) == 0)
                updateToneStack(bVal, mVal, tVal);

            const float drive = modelDriveMin + (modelDriveMax - modelDriveMin) * (gVal * gVal);

            for (int ch = 0; ch < activeChans; ++ch)
            {
                const std::size_t c = static_cast<std::size_t>(ch);
                float x = inputHpf[c].process(buffer.getSample(ch, offset + i));
                x = midShape[c].process(x);

                const float pre = x * drive + modelAsym * (x * drive * x * drive);
                float y = std::tanh(pre);
                y = dcBlocker[c].process(y);
                y = bassFilter[c].process(y);
                y = midFilter[c].process(y);
                y = trebleFilter[c].process(y);
                buffer.setSample(ch, offset + i, y);
            }
        }

        // 2. Dual Simultaneous IR Cabinets (Cab A + Cab B) using exact chunkSize non-allocating views
        for (int ch = 0; ch < activeChans; ++ch)
        {
            cabABuffer.copyFrom(ch, 0, buffer, ch, offset, chunkSize);
            cabBBuffer.copyFrom(ch, 0, buffer, ch, offset, chunkSize);
        }
        juce::AudioBuffer<float> cabAView(cabABuffer.getArrayOfWritePointers(), activeChans, 0, chunkSize);
        juce::AudioBuffer<float> cabBView(cabBBuffer.getArrayOfWritePointers(), activeChans, 0, chunkSize);
        cabA.process(cabAView);
        cabB.process(cabBView);

        for (int ch = 0; ch < activeChans; ++ch)
        {
            const std::size_t c = static_cast<std::size_t>(ch);
            for (int i = 0; i < chunkSize; ++i)
            {
                cabABuffer.setSample(ch, i, cabADistFilter[c].process(cabAMicFilter[c].process(cabABuffer.getSample(ch, i))));
                cabBBuffer.setSample(ch, i, cabBDistFilter[c].process(cabBMicFilter[c].process(cabBBuffer.getSample(ch, i))));
            }
        }

        // 3. Blend Dual IRs, Level, Ambience (Room/Studio/Hall), and clickless Bypass
        for (int i = 0; i < chunkSize; ++i)
        {
            const float mix = irMixSmooth.getNextValue();
            const float lvl = (0.15f + 1.35f * levelSmooth.getNextValue()) * loudnessTrim.next();
            const float amb = ambSmooth.getNextValue() * 0.32f;
            const float wet = bypassWetSmooth.getNextValue();

            const float aL = cabABuffer.getSample(0, i);
            const float aR = (activeChans > 1) ? cabABuffer.getSample(1, i) : aL;
            const float bL = cabBBuffer.getSample(0, i);
            const float bR = (activeChans > 1) ? cabBBuffer.getSample(1, i) : bL;

            const float lDry = cabOutStereo ? aL : (aL * (1.0f - mix) + bL * mix);
            const float rDry = cabOutStereo ? bR : (aR * (1.0f - mix) + bR * mix);
            const float monoIn = 0.5f * (lDry + rDry);

            float ambL = 0.0f;
            float ambR = 0.0f;
            for (std::size_t l = 0; l < kNumAmbLines; ++l)
            {
                const int len = ambLengths[l];
                int idx = ambWriteIdx[l];
                const float tap = ambLines[l][static_cast<std::size_t>(idx)];
                ambLpState[l] = ambLpState[l] * ambDamp + tap * (1.0f - ambDamp);
                ambLines[l][static_cast<std::size_t>(idx)] = monoIn + ambLpState[l] * ambFeedback;
                ambWriteIdx[l] = (idx + 1 >= len) ? 0 : (idx + 1);
                if ((l & 1u) == 0u) ambL += tap * 0.5f;
                else                 ambR += tap * 0.5f;
            }

            const float outL = (lDry + amb * ambL) * lvl;
            const float outR = (rDry + amb * ambR) * lvl;
            buffer.setSample(0, offset + i, dryBuffer.getSample(0, i) * (1.0f - wet) + outL * wet);
            if (activeChans > 1)
                buffer.setSample(1, offset + i, dryBuffer.getSample(1, i) * (1.0f - wet) + outR * wet);
        }
    }
}

} // namespace BossBD2Sim::DSP
