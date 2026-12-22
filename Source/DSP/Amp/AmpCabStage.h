#pragma once

#include "BossAcousticAmps.h"
#include "../LoudnessTrim.h"
#include "BossKatanaAmp.h"
#include "BossKatanaBassAmp.h"
#include "CabProcessor.h"
#include "IAmpModel.h"
#include "NamProcessor.h"
#include "RolandJC120Amp.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace BossBD2Sim::DSP
{

enum class FxLoopMode : int
{
    Off  = 0, // all pedals in front of the amp
    Row2 = 1  // Row 1 -> preamp -> Row 2 (send/return) -> power amp -> cab
};

/** Snapshot of all AMP / CAB / FX LOOP controls (read once per block from the APVTS). */
struct AmpCabSettings
{
    bool ampEnabled      = false;
    int ampModel         = 0;     // 0=Katana Artist Gen 3, 1=Roland JC-120, 2=Boss AC-22LX, 3=Boss Acoustic Singer Pro
    int voicing          = 0;     // 0..5 (Clean, Pushed, Crunch, Lead, Brown, Acoustic)
    bool variation       = false;
    bool bloom           = false;
    bool bright          = false;
    float gain           = 0.45f;
    float volume         = 0.70f;
    float bass           = 0.50f;
    float mid            = 0.50f;
    float treble         = 0.55f;
    int contour          = 0;     // 0..3
    float resonance      = 0.50f;
    float presence       = 0.50f;
    float master         = 0.70f;
    int powerControl     = 3;     // 0=Standby, 1=0.5W, 2=Half, 3=Max
    int cabResonance     = 0;     // 0=Vintage, 1=Modern, 2=Deep

    bool fxBoosterOn     = false;
    float fxBoosterVal   = 0.45f;
    bool fxModOn         = false;
    float fxModVal       = 0.45f;
    bool fxFxOn          = false;
    float fxFxVal        = 0.45f;
    bool fxDelayOn       = false;
    float fxDelayVal     = 0.35f;
    float fxTapMs        = 420.0f;
    bool fxReverbOn      = false;
    float fxReverbVal    = 0.35f;

    bool soloOn          = false;
    float soloLevel      = 0.50f;
    float soloDelay      = 0.30f;
    float soloTapMs      = 360.0f;

    bool lineOutOn       = false;
    int lineOutAirFeel   = 1;     // 0=Custom, 1=Rec, 2=Blend, 3=Live
    bool globalEqOn      = false;

    // Acoustic Amplifiers (Boss AC-22LX & Boss Acoustic Singer Pro)
    int airFeel          = 1;     // 0=Dry, 1=XY, 2=AB, 3=ORTF, 4=Mid-Side
    float acResonance    = 0.50f; // Acoustic Resonance (0..1)
    float antiFeedback   = 0.00f; // Anti-Feedback Notch (0=Off, >0.05 sweeps 80..800 Hz, Q~10)

    // Bass Amplifier (Boss Katana-Bass)
    int bassType         = 1;     // 0=Vintage, 1=Flat, 2=Modern
    int bassShape        = 0;     // 0=Off, 1=Mid Scoop, 2=Bright, 3=Wide
    float bassBlend      = 0.25f; // Phase-coherent dry blend (0..1)
    float bassHiMid      = 0.50f; // 4-band EQ Hi-Mid (1.2 kHz, 0..1)

    bool cabEnabled      = false;
    int cabModel         = 0;
    float lowCutHz       = 80.0f;
    float highCutHz      = 11000.0f;
    int fxLoopMode       = 0;

    bool namEnabled         = false;
    float namInputDb        = 0.0f;
    float namOutputDb       = 0.0f;
    bool namGateEnabled     = false;
    float namGateThreshDb   = -80.0f;
    bool namEqEnabled       = false;
    float namBass           = 5.0f;
    float namMid            = 5.0f;
    float namTreble         = 5.0f;
};

/**
 * @brief AMP & CAB stage: polymorphic amp models + cabinet, with clickless state changes.
 *
 * - amp_enabled / cab_enabled use 8 ms dry/wet crossfades.
 * - amp model / voicing / cab model changes use a ~8 ms duck (4 ms out + 4 ms in) around the switch.
 */
class AmpCabStage final
{
public:
    static constexpr int kNumAmpModels = 5;

    AmpCabStage();

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void setSettings(const AmpCabSettings& s) noexcept { target = s; }
    /** Makes switch-governed state (model / voicing / cab) follow the target immediately. */
    void snapToSettings() noexcept;

    void processPreamp(juce::AudioBuffer<float>& buffer);
    void processPowerAndCab(juce::AudioBuffer<float>& buffer);
    void setSkipNamInPreamp(bool shouldSkip) noexcept { skipNamInPreamp = shouldSkip; }
    void processNamOnly(juce::AudioBuffer<float>& buffer);

    [[nodiscard]] int getLatencySamples(const AmpCabSettings& s) const noexcept;

    CabProcessor& getCab() noexcept { return cab; }
    const CabProcessor& getCab() const noexcept { return cab; }
    NamProcessor& getNam() noexcept { return nam; }
    const NamProcessor& getNam() const noexcept { return nam; }
    BossKatanaAmp& getKatana() noexcept { return katana; }
    RolandJC120Amp& getJC120() noexcept { return jc120; }
    BossAC22LXAmp& getAC22LX() noexcept { return ac22lx; }
    BossAcousticSingerAmp& getAcousticSinger() noexcept { return acousticSinger; }
    BossKatanaBassAmp& getKatanaBass() noexcept { return katanaBass; }

private:
    enum class Duck
    {
        Stable,
        Out,
        In
    };

    [[nodiscard]] IAmpModel& model(int idx) noexcept;
    [[nodiscard]] const IAmpModel& model(int idx) const noexcept;
    void beginBlock() noexcept;
    [[nodiscard]] AmpParams makeParams() const noexcept;

    BossKatanaAmp katana;
    RolandJC120Amp jc120;
    BossAC22LXAmp ac22lx;
    BossAcousticSingerAmp acousticSinger;
    BossKatanaBassAmp katanaBass;
    CabProcessor cab;
    NamProcessor nam;

    AmpCabSettings target;
    int activeModel   = 0;
    int activeVoicing = 0;
    int activeCab     = 0;

    Duck duck     = Duck::Stable;
    int duckPos   = 0;
    int duckN     = 192;
    int maxBlock  = 512;
    int numCh     = 2;

    bool preIdle         = true;
    bool powerIdle       = true;
    bool skipNamInPreamp = false;

    juce::AudioBuffer<float> dryScratch;
    LoudnessTrim loudnessTrim;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> preMix, powerMix;
};

} // namespace BossBD2Sim::DSP
