#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

namespace BossBD2Sim::DSP
{

/** Continuous + discrete controls shared by amplifier models (including Katana Artist Gen 3). */
struct AmpParams
{
    int voicing          = 0;     // 0=Clean, 1=Pushed, 2=Crunch, 3=Lead, 4=Brown, 5=Acoustic
    bool variation       = false; // Katana Gen 3 Variation switch
    bool bloom           = false; // Katana Artist Gen 3 Bloom circuit
    bool bright          = false; // JC-120 Bright switch
    float gain           = 0.45f;
    float volume         = 0.70f; // Preamp Volume (independent of Master)
    float bass           = 0.50f;
    float mid            = 0.50f;
    float treble         = 0.55f;
    int contour          = 0;     // 0=Off, 1=Contour 1, 2=Contour 2, 3=Contour 3
    float resonance      = 0.50f; // Power Amp low-end feedback resonance
    float presence       = 0.50f; // Power Amp high-frequency feedback presence
    float master         = 0.70f;
    int powerControl     = 3;     // 0=Standby, 1=0.5W, 2=Half, 3=Max (100W)
    int cabResonance     = 0;     // 0=Vintage, 1=Modern, 2=Deep

    // Internal Katana Artist Gen 3 Effects section (OFF by default when using pedalboard)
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

    // Solo section
    bool soloOn          = false;
    float soloLevel      = 0.50f;
    float soloDelay      = 0.30f;
    float soloTapMs      = 360.0f;

    // Line Out Air Feel & Global EQ
    bool lineOutOn       = false;
    int lineOutAirFeel   = 1;     // 0=Custom, 1=Rec, 2=Blend, 3=Live
    bool globalEqOn      = false;

    // Acoustic Amplifiers (Boss AC-22LX & Boss Acoustic Singer Pro)
    int airFeel          = 1;     // AC-22LX Air Feel: 0=Dry, 1=XY, 2=AB, 3=ORTF, 4=Mid-Side
    float acResonance    = 0.50f; // Acoustic Singer Pro Acoustic Resonance (0..1)
    float antiFeedback   = 0.00f; // Acoustic Singer Pro Anti-Feedback Notch (0=Off, >0.05 sweeps 80..800 Hz, Q~10)

    // Bass Amplifier (Boss Katana-Bass)
    int bassType         = 1;     // 0=Vintage, 1=Flat, 2=Modern
    int bassShape        = 0;     // 0=Off, 1=Mid Scoop, 2=Bright, 3=Wide
    float bassBlend      = 0.25f; // Phase-coherent dry blend (0..1)
    float bassHiMid      = 0.50f; // 4-band EQ Hi-Mid (1.2 kHz, 0..1)
};

/**
 * @brief Polymorphic amplifier interface.
 *
 * Future models (AC-22LX, Acoustic Singer Pro, Katana-Bass...) only need to implement this
 * interface and be registered in AmpCabStage; the routing in ModularPedalboard stays untouched.
 *
 * processPreamp()   : input gain, clipping, tone stack and pre-loop amp FX (before FX loop return).
 * processPowerAmp() : solo boost/delay, power section (sag, resonance, presence, master, power control)
 *                     and line-out/global EQ (after FX loop return).
 */
class IAmpModel
{
public:
    virtual ~IAmpModel() = default;

    virtual void prepare(double sampleRate, int maxBlockSize, int numChannels) = 0;
    virtual void reset()                                                       = 0;
    virtual void setParams(const AmpParams& params) noexcept                   = 0;
    virtual void processPreamp(juce::AudioBuffer<float>& buffer)               = 0;
    virtual void processPowerAmp(juce::AudioBuffer<float>& buffer)             = 0;
    [[nodiscard]] virtual int getLatencySamples() const noexcept               = 0;
};

} // namespace BossBD2Sim::DSP
