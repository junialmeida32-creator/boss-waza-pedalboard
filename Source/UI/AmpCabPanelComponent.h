#pragma once

#include "../PluginProcessor.h"
#include "BD2LookAndFeel.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <memory>
#include <numbers>

namespace BossBD2Sim::UI
{

/**
 * @brief Custom dual-concentric knob for Katana Artist Gen 3 (BOOSTER/MOD, FX/DELAY, SOLO DELAY/LEVEL).
 *
 * Dragging the center cap controls the inner parameter; dragging the fluted outer ring controls
 * the outer parameter. Reports live hover/drag text to the panel status readout.
 */
class KatanaConcentricKnob final : public juce::Component
{
public:
    KatanaConcentricKnob(juce::AudioProcessorValueTreeState& state,
                         const char* innerId,
                         const char* outerId,
                         const char* innerLabel,
                         const char* outerLabel)
        : apvts(state),
          innerParamId(innerId),
          outerParamId(outerId),
          innerName(innerLabel),
          outerName(outerLabel)
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        setWantsKeyboardFocus(false);
    }

    std::function<void(const juce::String&)> onReadout;

    void paint(juce::Graphics& g) override
    {
        const auto b   = getLocalBounds().toFloat();
        const float cx = b.getCentreX();
        const float cy = b.getCentreY();
        const float r  = std::min(b.getWidth(), b.getHeight()) * 0.48f;

        const float innerVal = readNorm(innerParamId);
        const float outerVal = readNorm(outerParamId);

        // Drop shadow
        g.setColour(juce::Colour(0x88000000));
        g.fillEllipse(cx - r, cy - r + 2.5f, r * 2.0f, r * 2.0f);

        // Silver chamfered base collar
        juce::ColourGradient collarGrad(
            juce::Colour(0xffd8dfe8), cx - r, cy - r,
            juce::Colour(0xff59626e), cx + r, cy + r, false);
        g.setGradientFill(collarGrad);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff0b0d10));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);

        // Outer 6-flute black skirt
        const float outerR = r * 0.88f;
        const float outerAng = (-0.75f + outerVal * 1.50f) * std::numbers::pi_v<float>;
        drawFlutedBody(g, cx, cy, outerR, outerAng, hoveringInner ? false : isMouseOverOrDragging());

        //Outer pointer line (white tick on outer ring)
        {
            const float r0 = outerR * 0.62f;
            const float r1 = outerR * 0.96f;
            g.setColour(juce::Colour(0xfff2f6fc));
            g.drawLine(cx + r0 * std::sin(outerAng), cy - r0 * std::cos(outerAng),
                       cx + r1 * std::sin(outerAng), cy - r1 * std::cos(outerAng), 2.0f);
        }

        // Inner metallic separator ring
        const float innerR = r * 0.54f;
        g.setColour(juce::Colour(0xffaeb7c4));
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.1f);

        // Inner elevated knob cap
        const float capR   = r * 0.50f;
        const float inAng  = (-0.75f + innerVal * 1.50f) * std::numbers::pi_v<float>;
        juce::ColourGradient capGrad(
            juce::Colour(0xff383e47), cx - capR * 0.5f, cy - capR * 0.5f,
            juce::Colour(0xff14171c), cx + capR * 0.6f, cy + capR * 0.6f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colour(0xff090b0e));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Inner pointer line
        g.setColour(juce::Colour(0xffffe59e));
        g.drawLine(cx + capR * 0.18f * std::sin(inAng), cy - capR * 0.18f * std::cos(inAng),
                   cx + capR * 0.92f * std::sin(inAng), cy - capR * 0.92f * std::cos(inAng), 1.9f);
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        hoveringInner = isInnerHit(e.position);
        emitReadout();
        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        draggingInner = isInnerHit(e.position);
        hoveringInner = draggingInner;
        dragStartY    = e.position.y;
        dragStartVal  = readNorm(draggingInner ? innerParamId : outerParamId);
        emitReadout();
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const float dy   = dragStartY - e.position.y;
        const float next = std::clamp(dragStartVal + dy / 130.0f, 0.0f, 1.0f);
        writeNorm(draggingInner ? innerParamId : outerParamId, next);
        emitReadout();
        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        const bool inner = isInnerHit(e.position);
        writeNorm(inner ? innerParamId : outerParamId, 0.45f);
        emitReadout();
        repaint();
    }

private:
    static void drawFlutedBody(juce::Graphics& g, float cx, float cy, float radius, float angle, bool hi)
    {
        juce::Path p;
        constexpr int kSteps = 96;
        for (int i = 0; i <= kSteps; ++i)
        {
            const float t  = static_cast<float>(i) / static_cast<float>(kSteps);
            const float th = t * 2.0f * std::numbers::pi_v<float>;
            const float fl = 0.5f - 0.5f * std::cos(6.0f * (th - angle));
            const float rr = radius * (1.0f - 0.065f * fl);
            const float px = cx + rr * std::sin(th);
            const float py = cy - rr * std::cos(th);
            if (i == 0)
                p.startNewSubPath(px, py);
            else
                p.lineTo(px, py);
        }
        p.closeSubPath();

        juce::ColourGradient bodyGrad(
            juce::Colour(hi ? 0xff3b424d : 0xff2f353e), cx - radius * 0.5f, cy - radius * 0.5f,
            juce::Colour(0xff101317), cx + radius * 0.5f, cy + radius * 0.6f, false);
        g.setGradientFill(bodyGrad);
        g.fillPath(p);
        g.setColour(juce::Colour(0x55ffffff));
        g.strokePath(p, juce::PathStrokeType(0.8f));
    }

    [[nodiscard]] bool isInnerHit(juce::Point<float> pt) const noexcept
    {
        const auto b   = getLocalBounds().toFloat();
        const float r  = std::min(b.getWidth(), b.getHeight()) * 0.48f;
        return pt.getDistanceFrom(b.getCentre()) < (r * 0.55f);
    }

    [[nodiscard]] float readNorm(const char* id) const noexcept
    {
        if (const auto* p = apvts.getParameter(id))
            return p->getValue();
        return 0.5f;
    }

    void writeNorm(const char* id, float normVal)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(std::clamp(normVal, 0.0f, 1.0f));
    }

    void emitReadout()
    {
        if (!onReadout)
            return;
        const int inPct  = juce::roundToInt(readNorm(innerParamId) * 100.0f);
        const int outPct = juce::roundToInt(readNorm(outerParamId) * 100.0f);
        onReadout(juce::String(innerName) + " (INNER): " + juce::String(inPct) + "%   |   "
                  + juce::String(outerName) + " (OUTER): " + juce::String(outPct) + "%");
    }

    juce::AudioProcessorValueTreeState& apvts;
    const char* innerParamId;
    const char* outerParamId;
    const char* innerName;
    const char* outerName;
    bool hoveringInner = false;
    bool draggingInner = false;
    float dragStartY   = 0.0f;
    float dragStartVal = 0.5f;
};

/**
 * @brief Custom LookAndFeel overrides for Katana Artist Gen 3 fluted knobs with silver collar
 *        and Chicken-Head fin rotary selectors (AIR FEEL / POWER CONTROL).
 */
class KatanaKnobLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    enum class Style : int
    {
        FlutedSilverCollar = 0,
        ChickenHeadFin     = 1,
        SteppedAmpType     = 2
    };

    static void setStyle(juce::Slider& s, Style st)
    {
        s.getProperties().set("katanaKnobStyle", static_cast<int>(st));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto b    = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(1.5f);
        const float cx  = b.getCentreX();
        const float cy  = b.getCentreY();
        const float r   = std::min(b.getWidth(), b.getHeight()) * 0.47f;
        const int st    = static_cast<int>(slider.getProperties().getWithDefault("katanaKnobStyle", 0));
        const float ang = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Drop shadow
        g.setColour(juce::Colour(0x88000000));
        g.fillEllipse(cx - r, cy - r + 2.2f, r * 2.0f, r * 2.0f);

        if (st == static_cast<int>(Style::ChickenHeadFin))
        {
            // Dark phenolic round base
            const float baseR = r * 0.82f;
            juce::ColourGradient baseG(
                juce::Colour(0xff323741), cx - baseR * 0.4f, cy - baseR * 0.4f,
                juce::Colour(0xff101318), cx + baseR * 0.5f, cy + baseR * 0.5f, false);
            g.setGradientFill(baseG);
            g.fillEllipse(cx - baseR, cy - baseR, baseR * 2.0f, baseR * 2.0f);
            g.setColour(juce::Colour(0xff5f6876));
            g.drawEllipse(cx - baseR, cy - baseR, baseR * 2.0f, baseR * 2.0f, 1.1f);

            // Chicken-head tapered fin pointer
            juce::Path fin;
            fin.startNewSubPath(0.0f, -r * 1.02f);
            fin.lineTo(r * 0.24f, r * 0.55f);
            fin.quadraticTo(0.0f, r * 0.72f, -r * 0.24f, r * 0.55f);
            fin.closeSubPath();
            fin.applyTransform(juce::AffineTransform::rotation(ang).translated(cx, cy));

            juce::ColourGradient finG(
                juce::Colour(0xff454c58), cx - r * 0.3f, cy - r * 0.3f,
                juce::Colour(0xff171a20), cx + r * 0.3f, cy + r * 0.3f, false);
            g.setGradientFill(finG);
            g.fillPath(fin);
            g.setColour(juce::Colour(0x66ffffff));
            g.strokePath(fin, juce::PathStrokeType(0.9f));

            // White pointer tip line
            g.setColour(juce::Colour(0xfff4f7fc));
            g.drawLine(cx + r * 0.20f * std::sin(ang), cy - r * 0.20f * std::cos(ang),
                       cx + r * 0.94f * std::sin(ang), cy - r * 0.94f * std::cos(ang), 2.1f);
            return;
        }

        // Brushed silver chamfered base skirt collar
        juce::ColourGradient collarG(
            juce::Colour(0xffe0e6ef), cx - r, cy - r,
            juce::Colour(0xff5c6572), cx + r, cy + r, false);
        collarG.addColour(0.5, juce::Colour(0xffa9b2bf));
        g.setGradientFill(collarG);
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff0b0d11));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);

        // 6-flute black matte Boss/Katana body
        const float bodyR = r * 0.84f;
        juce::Path fluted;
        constexpr int kSteps = 96;
        for (int i = 0; i <= kSteps; ++i)
        {
            const float t  = static_cast<float>(i) / static_cast<float>(kSteps);
            const float th = t * 2.0f * std::numbers::pi_v<float>;
            const float fl = 0.5f - 0.5f * std::cos(6.0f * (th - ang));
            const float rr = bodyR * (1.0f - 0.068f * fl);
            const float px = cx + rr * std::sin(th);
            const float py = cy - rr * std::cos(th);
            if (i == 0)
                fluted.startNewSubPath(px, py);
            else
                fluted.lineTo(px, py);
        }
        fluted.closeSubPath();

        juce::ColourGradient bodyG(
            juce::Colour(0xff353b45), cx - bodyR * 0.5f, cy - bodyR * 0.5f,
            juce::Colour(0xff12151a), cx + bodyR * 0.5f, cy + bodyR * 0.6f, false);
        g.setGradientFill(bodyG);
        g.fillPath(fluted);
        g.setColour(juce::Colour(0x44ffffff));
        g.strokePath(fluted, juce::PathStrokeType(0.8f));

        // Top dark cap depression
        const float topR = bodyR * 0.66f;
        g.setColour(juce::Colour(0xff1e2228));
        g.fillEllipse(cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);
        g.setColour(juce::Colour(0x33ffffff));
        g.drawEllipse(cx - topR, cy - topR, topR * 2.0f, topR * 2.0f, 0.7f);

        // Crisp white pointer line
        g.setColour(juce::Colour(0xfff2f6fc));
        g.drawLine(cx + bodyR * 0.22f * std::sin(ang), cy - bodyR * 0.22f * std::cos(ang),
                   cx + bodyR * 0.94f * std::sin(ang), cy - bodyR * 0.94f * std::cos(ang), 2.1f);
    }
};

class AmpCabPanelComponent final : public juce::Component
{
public:
    explicit AmpCabPanelComponent(BossBD2SimAudioProcessor& proc, BD2LookAndFeel& laf)
        : audioProcessor(proc),
          lookAndFeel(laf),
          boosterModKnob(proc.getAPVTS(), "amp_fx_booster_val", "amp_fx_mod_val", "BOOSTER", "MOD"),
          fxDelayKnob(proc.getAPVTS(),    "amp_fx_fx_val",      "amp_fx_delay_val", "FX",      "DELAY"),
          soloConcentricKnob(proc.getAPVTS(), "amp_solo_level", "amp_solo_delay",   "SOLO LEVEL", "SOLO DELAY")
    {
        auto& apvts = audioProcessor.getAPVTS();

        initTonePresets();

        styleTabButton(katanaModelBtn, true, 0);
        styleTabButton(jc120ModelBtn, false, 0);
        styleTabButton(ac22lxModelBtn, false, 1);
        styleTabButton(singerProModelBtn, false, 1);
        styleTabButton(katanaBassModelBtn, false, 2);
        katanaModelBtn.onClick     = [this] { selectAmpModel(0); };
        jc120ModelBtn.onClick      = [this] { selectAmpModel(1); };
        ac22lxModelBtn.onClick     = [this] { selectAmpModel(2); };
        singerProModelBtn.onClick  = [this] { selectAmpModel(3); };
        katanaBassModelBtn.onClick = [this] { selectAmpModel(4); };
        addAndMakeVisible(katanaModelBtn);
        addAndMakeVisible(jc120ModelBtn);
        addAndMakeVisible(ac22lxModelBtn);
        addAndMakeVisible(singerProModelBtn);
        addAndMakeVisible(katanaBassModelBtn);

        ampEnableBtn.setClickingTogglesState(true);
        ampEnableBtn.setWantsKeyboardFocus(false);
        ampEnableBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(ampEnableBtn);
        ampEnableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, "amp_enabled", ampEnableBtn);

        // Katana Artist Gen 3 controls
        configureKatanaKnob(ampTypeSlider, 0.0, KatanaKnobLookAndFeel::Style::SteppedAmpType);
        ampTypeSlider.setRange(0.0, 5.0, 1.0);
        ampTypeSlider.setRotaryParameters(1.18f * std::numbers::pi_v<float>,
                                          2.25f * std::numbers::pi_v<float>,
                                          true);
        ampTypeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            apvts, "amp_voicing", ampTypeSlider);

        configureKatanaKnob(gainSlider,      0.45, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(volumeSlider,    0.70, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(bassSlider,      0.50, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(midSlider,       0.50, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(trebleSlider,    0.55, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(reverbKnobSlider,0.35, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(resonanceSlider, 0.50, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(presenceSlider,  0.50, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(masterSlider,    0.70, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);

        configureKatanaKnob(airFeelSlider, 1.0, KatanaKnobLookAndFeel::Style::ChickenHeadFin);
        airFeelSlider.setRange(0.0, 3.0, 1.0);
        airFeelSlider.setRotaryParameters(1.25f * std::numbers::pi_v<float>,
                                          2.75f * std::numbers::pi_v<float>,
                                          true);

        configureKatanaKnob(powerCtrlSlider, 3.0, KatanaKnobLookAndFeel::Style::ChickenHeadFin);
        powerCtrlSlider.setRange(0.0, 3.0, 1.0);
        powerCtrlSlider.setRotaryParameters(1.25f * std::numbers::pi_v<float>,
                                            2.75f * std::numbers::pi_v<float>,
                                            true);

        gainAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_gain",              gainSlider);
        volumeAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_volume",            volumeSlider);
        bassAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_bass",              bassSlider);
        midAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_mid",               midSlider);
        trebleAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_treble",            trebleSlider);
        reverbKnobAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_fx_reverb_val",     reverbKnobSlider);
        resonanceAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_resonance",         resonanceSlider);
        presenceAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_presence",          presenceSlider);
        masterAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_master",            masterSlider);
        airFeelAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_line_out_air_feel", airFeelSlider);
        powerCtrlAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_power_control",     powerCtrlSlider);

        configureKatanaKnob(acResonanceSlider,  0.50, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(antiFeedbackSlider, 0.00, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        acResonanceAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_ac_resonance",  acResonanceSlider);
        antiFeedbackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_anti_feedback", antiFeedbackSlider);

        configureKatanaKnob(bassBlendSlider, 0.25, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        configureKatanaKnob(bassHiMidSlider, 0.50, KatanaKnobLookAndFeel::Style::FlutedSilverCollar);
        bassBlendAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_bass_blend",  bassBlendSlider);
        bassHiMidAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "amp_bass_hi_mid", bassHiMidSlider);

        auto updateReadout = [this](const juce::String& text)
        {
            liveReadoutText = text;
            repaint(360, 4, 420, 26);
        };
        boosterModKnob.onReadout     = updateReadout;
        fxDelayKnob.onReadout        = updateReadout;
        soloConcentricKnob.onReadout = updateReadout;
        addAndMakeVisible(boosterModKnob);
        addAndMakeVisible(fxDelayKnob);
        addAndMakeVisible(soloConcentricKnob);

        brightBtn.setButtonText("BRIGHT: OFF");
        brightBtn.setClickingTogglesState(true);
        brightBtn.setWantsKeyboardFocus(false);
        brightBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(brightBtn);
        brightAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, "amp_bright", brightBtn);

        configureWazaKnob(lowCutSlider,  80.0);
        configureWazaKnob(highCutSlider, 11000.0);
        lowCutAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cab_low_cut",  lowCutSlider);
        highCutAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cab_high_cut", highCutSlider);

        cabEnableBtn.setClickingTogglesState(true);
        cabEnableBtn.setWantsKeyboardFocus(false);
        cabEnableBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(cabEnableBtn);
        cabEnableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, "cab_enabled", cabEnableBtn);

        fxLoopBtn.setWantsKeyboardFocus(false);
        fxLoopBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        fxLoopBtn.onClick = [this]
        {
            setChoiceParam("fx_loop_mode", cachedFxLoopMode == 0 ? 1 : 0);
        };
        addAndMakeVisible(fxLoopBtn);

        loadIrBtn.setButtonText("Load .wav");
        loadIrBtn.setWantsKeyboardFocus(false);
        loadIrBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        loadIrBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff21466e));
        loadIrBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffeaf4ff));
        loadIrBtn.onClick = [this] { openLoadIrDialog(); };
        addAndMakeVisible(loadIrBtn);

        buildCaches();
        syncFromProcessor(true);
    }

    ~AmpCabPanelComponent() override
    {
        for (auto* s : { &ampTypeSlider, &gainSlider, &volumeSlider, &bassSlider, &midSlider,
                         &trebleSlider, &reverbKnobSlider, &resonanceSlider, &presenceSlider,
                         &masterSlider, &airFeelSlider, &powerCtrlSlider,
                         &acResonanceSlider, &antiFeedbackSlider,
                         &bassBlendSlider, &bassHiMidSlider,
                         &lowCutSlider, &highCutSlider })
        {
            s->setLookAndFeel(nullptr);
        }
    }

    void syncFromProcessor(bool force = false)
    {
        const auto& apvts = audioProcessor.getAPVTS();
        auto rd = [&apvts](const char* id, float defVal) noexcept -> float
        {
            if (const auto* p = apvts.getRawParameterValue(id))
                return p->load(std::memory_order_relaxed);
            return defVal;
        };

        const bool ampOn   = rd("amp_enabled", 0.0f) >= 0.5f;
        const int ampMod   = juce::jlimit(0, 4, juce::roundToInt(rd("amp_model", 0.0f)));
        const int voicing  = juce::jlimit(0, 5, juce::roundToInt(rd("amp_voicing", 0.0f)));
        const bool varOn   = rd("amp_variation", 0.0f) >= 0.5f;
        const bool bloomOn = rd("amp_bloom", 0.0f) >= 0.5f;
        const bool bright  = rd("amp_bright", 0.0f) >= 0.5f;
        const int contour  = juce::jlimit(0, 3, juce::roundToInt(rd("amp_contour", 0.0f)));
        const int pwrCtrl  = juce::jlimit(0, 3, juce::roundToInt(rd("amp_power_control", 3.0f)));
        const int cabRes   = juce::jlimit(0, 2, juce::roundToInt(rd("amp_cab_resonance", 0.0f)));
        const bool bstOn   = rd("amp_fx_booster_on", 0.0f) >= 0.5f;
        const bool modOn   = rd("amp_fx_mod_on", 0.0f) >= 0.5f;
        const bool fxOn    = rd("amp_fx_fx_on", 0.0f) >= 0.5f;
        const bool dlyOn   = rd("amp_fx_delay_on", 0.0f) >= 0.5f;
        const bool revOn   = rd("amp_fx_reverb_on", 0.0f) >= 0.5f;
        const bool soloOn  = rd("amp_solo_on", 0.0f) >= 0.5f;
        const bool lineOn  = rd("amp_line_out_on", 0.0f) >= 0.5f;
        const int airFeel  = juce::jlimit(0, 3, juce::roundToInt(rd("amp_line_out_air_feel", 1.0f)));
        const bool geqOn   = rd("amp_global_eq_on", 0.0f) >= 0.5f;
        const int toneSet  = juce::jlimit(0, 8, juce::roundToInt(rd("amp_tone_setting", 0.0f)));
        const int acAir    = juce::jlimit(0, 4, juce::roundToInt(rd("amp_air_feel", 1.0f)));
        const float acRes  = rd("amp_ac_resonance", 0.50f);
        const float antiFb = rd("amp_anti_feedback", 0.00f);
        const int bType    = juce::jlimit(0, 2, juce::roundToInt(rd("amp_bass_type", 1.0f)));
        const int bShape   = juce::jlimit(0, 3, juce::roundToInt(rd("amp_bass_shape", 0.0f)));
        const float bBlend = rd("amp_bass_blend", 0.25f);
        const float bHiMid = rd("amp_bass_hi_mid", 0.50f);

        const bool cabOn   = rd("cab_enabled", 0.0f) >= 0.5f;
        const int cabMod   = juce::jlimit(0, 6, juce::roundToInt(rd("cab_model", 0.0f)));
        const int loopMode = juce::jlimit(0, 1, juce::roundToInt(rd("fx_loop_mode", 0.0f)));
        const float lcHz   = rd("cab_low_cut", 80.0f);
        const float hcHz   = rd("cab_high_cut", 11000.0f);
        const auto irName  = audioProcessor.getUserCabIRName();

        const bool modelChanged = force || (ampMod != cachedAmpModel);

        cachedAmpEnabled   = ampOn;
        cachedAmpModel     = ampMod;
        cachedVoicing      = voicing;
        cachedVariation    = varOn;
        cachedBloom        = bloomOn;
        cachedBright       = bright;
        cachedContour      = contour;
        cachedPowerControl = pwrCtrl;
        cachedCabResonance = cabRes;
        cachedBoosterOn    = bstOn;
        cachedModOn        = modOn;
        cachedFxOn         = fxOn;
        cachedDelayOn      = dlyOn;
        cachedReverbOn     = revOn;
        cachedSoloOn       = soloOn;
        cachedLineOutOn    = lineOn;
        cachedAirFeel      = airFeel;
        cachedGlobalEqOn   = geqOn;
        cachedToneSetting  = toneSet;
        cachedAcAirFeel    = acAir;
        cachedAcResonance  = acRes;
        cachedAntiFeedback = antiFb;
        cachedBassType     = bType;
        cachedBassShape    = bShape;
        cachedBassBlend    = bBlend;
        cachedBassHiMid    = bHiMid;
        cachedCabEnabled   = cabOn;
        cachedCabModel     = cabMod;
        cachedFxLoopMode   = loopMode;
        cachedLowCutHz     = lcHz;
        cachedHighCutHz    = hcHz;
        cachedIrName       = irName;

        styleTabButton(katanaModelBtn,     cachedAmpModel == 0, 0);
        styleTabButton(jc120ModelBtn,      cachedAmpModel == 1, 0);
        styleTabButton(ac22lxModelBtn,     cachedAmpModel == 2, 1);
        styleTabButton(singerProModelBtn,  cachedAmpModel == 3, 1);
        styleTabButton(katanaBassModelBtn, cachedAmpModel == 4, 2);

        ampEnableBtn.setButtonText(cachedAmpEnabled ? "AMP: ON" : "AMP: STANDBY");
        ampEnableBtn.setColour(juce::TextButton::buttonColourId,
                               cachedAmpEnabled ? juce::Colour(0xff235e3a) : juce::Colour(0xff3a2224));
        ampEnableBtn.setColour(juce::TextButton::buttonOnColourId,
                               cachedAmpEnabled ? juce::Colour(0xff235e3a) : juce::Colour(0xff3a2224));
        ampEnableBtn.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        ampEnableBtn.setColour(juce::TextButton::textColourOnId,  juce::Colours::white);

        const bool isKatana     = (cachedAmpModel == 0);
        const bool isJc120      = (cachedAmpModel == 1);
        const bool isSinger     = (cachedAmpModel == 3);
        const bool isKatanaBass = (cachedAmpModel == 4);
        ampTypeSlider.setVisible(isKatana);
        volumeSlider.setVisible(isKatana);
        reverbKnobSlider.setVisible(isKatana);
        resonanceSlider.setVisible(isKatana);
        presenceSlider.setVisible(isKatana);
        airFeelSlider.setVisible(isKatana);
        powerCtrlSlider.setVisible(isKatana);
        boosterModKnob.setVisible(isKatana);
        fxDelayKnob.setVisible(isKatana);
        soloConcentricKnob.setVisible(isKatana);

        brightBtn.setVisible(isJc120);
        brightBtn.setButtonText(cachedBright ? "BRIGHT: ON" : "BRIGHT: OFF");
        brightBtn.setColour(juce::TextButton::buttonColourId,
                            cachedBright ? juce::Colour(0xff1f5c78) : juce::Colour(0xff232830));
        brightBtn.setColour(juce::TextButton::buttonOnColourId,
                            cachedBright ? juce::Colour(0xff1f5c78) : juce::Colour(0xff232830));

        acResonanceSlider.setVisible(isSinger);
        antiFeedbackSlider.setVisible(isSinger);

        bassBlendSlider.setVisible(isKatanaBass);
        bassHiMidSlider.setVisible(isKatanaBass);

        cabEnableBtn.setButtonText(cachedCabEnabled ? "CAB: ACTIVE" : "CAB: BYPASSED");
        cabEnableBtn.setColour(juce::TextButton::buttonColourId,
                               cachedCabEnabled ? juce::Colour(0xff1e5641) : juce::Colour(0xff3a2224));
        cabEnableBtn.setColour(juce::TextButton::buttonOnColourId,
                               cachedCabEnabled ? juce::Colour(0xff1e5641) : juce::Colour(0xff3a2224));

        const bool loopRow2 = (cachedFxLoopMode == 1);
        fxLoopBtn.setButtonText(loopRow2 ? "FX LOOP: ROW 2 (SEND/RET)" : "FX LOOP: OFF (ALL FRONT)");
        fxLoopBtn.setColour(juce::TextButton::buttonColourId,
                            loopRow2 ? juce::Colour(0xff6b4816) : juce::Colour(0xff242a33));
        fxLoopBtn.setColour(juce::TextButton::textColourOffId,
                            loopRow2 ? juce::Colour(0xffffe2a8) : juce::Colour(0xffc7d0dd));

        if (modelChanged)
            resized();

        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        const auto pt = e.getPosition();

        // 1. Katana Artist Gen 3 interactive panel LED buttons & switches
        if (cachedAmpModel == 0)
        {
            auto hitCircle = [&](float cx, float cy, float r = 12.0f) noexcept -> bool
            {
                return pt.toFloat().getDistanceFrom({ cx, cy }) <= r;
            };

            if (hitCircle(122.0f, 82.0f))
            {
                setBoolParam("amp_variation", !cachedVariation);
                liveReadoutText = juce::String("VARIATION: ") + (!cachedVariation ? "ON" : "OFF");
                return;
            }
            if (hitCircle(238.0f, 82.0f))
            {
                setBoolParam("amp_bloom", !cachedBloom);
                liveReadoutText = juce::String("GEN 3 BLOOM: ") + (!cachedBloom ? "ON" : "OFF");
                return;
            }
            if (hitCircle(340.0f, 82.0f))
            {
                const int next = (cachedContour + 1) % 4;
                setChoiceParam("amp_contour", next);
                static constexpr const char* kCnt[4] = { "OFF", "CONTOUR 1 (GREEN)", "CONTOUR 2 (RED)", "CONTOUR 3 (AMBER)" };
                liveReadoutText = juce::String("CONTOUR: ") + kCnt[next];
                return;
            }
            if (hitCircle(430.0f, 82.0f, 10.5f))
            {
                setBoolParam("amp_fx_booster_on", !cachedBoosterOn);
                liveReadoutText = juce::String("INTERNAL BOOSTER: ") + (!cachedBoosterOn ? "ON" : "OFF");
                return;
            }
            if (hitCircle(454.0f, 82.0f, 10.5f))
            {
                setBoolParam("amp_fx_mod_on", !cachedModOn);
                liveReadoutText = juce::String("INTERNAL MOD: ") + (!cachedModOn ? "ON" : "OFF");
                return;
            }
            if (hitCircle(482.0f, 82.0f, 10.5f))
            {
                setBoolParam("amp_fx_fx_on", !cachedFxOn);
                liveReadoutText = juce::String("INTERNAL FX: ") + (!cachedFxOn ? "ON" : "OFF");
                return;
            }
            if (hitCircle(506.0f, 82.0f, 10.5f))
            {
                setBoolParam("amp_fx_delay_on", !cachedDelayOn);
                liveReadoutText = juce::String("INTERNAL DELAY: ") + (!cachedDelayOn ? "ON" : "OFF");
                return;
            }
            if (hitCircle(518.0f, 174.0f, 9.5f))
            {
                triggerTapTempo("amp_fx_tap_ms", lastFxTapMs, "EFFECTS DELAY TAP");
                return;
            }
            if (hitCircle(544.0f, 82.0f, 10.5f))
            {
                setBoolParam("amp_fx_reverb_on", !cachedReverbOn);
                liveReadoutText = juce::String("INTERNAL REVERB: ") + (!cachedReverbOn ? "ON" : "OFF");
                return;
            }

            // TONE SETTING: BANK, CH1..CH4, PANEL
            for (int t = 0; t < 6; ++t)
            {
                const juce::Rectangle<int> pillRect(571 + t * 24, 62, 22, 34);
                if (pillRect.contains(pt))
                {
                    handleToneSettingClick(t, e.mods.isShiftDown());
                    return;
                }
            }

            if (hitCircle(747.0f, 82.0f))
            {
                setBoolParam("amp_solo_on", !cachedSoloOn);
                liveReadoutText = juce::String("SOLO BOOST/DELAY: ") + (!cachedSoloOn ? "ON" : "OFF");
                return;
            }
            if (hitCircle(734.0f, 106.0f, 9.5f))
            {
                triggerTapTempo("amp_solo_tap_ms", lastSoloTapMs, "SOLO DELAY TAP");
                return;
            }
            if (hitCircle(804.0f, 82.0f))
            {
                setBoolParam("amp_line_out_on", !cachedLineOutOn);
                liveReadoutText = juce::String("LINE OUT AIR FEEL: ") + (!cachedLineOutOn ? "ON" : "OFF");
                return;
            }
            if (hitCircle(864.0f, 82.0f))
            {
                setBoolParam("amp_global_eq_on", !cachedGlobalEqOn);
                liveReadoutText = juce::String("GLOBAL EQ: ") + (!cachedGlobalEqOn ? "ON" : "OFF");
                return;
            }

            // CAB RESONANCE button/stack (x = 898..950, y = 56..114)
            if (juce::Rectangle<int>(898, 56, 52, 58).contains(pt))
            {
                const int next = (cachedCabResonance + 1) % 3;
                setChoiceParam("amp_cab_resonance", next);
                static constexpr const char* kCr[3] = { "VINTAGE", "MODERN", "DEEP" };
                liveReadoutText = juce::String("CAB RESONANCE: ") + kCr[next];
                return;
            }

            // POWER Rocker Switch (x = 906, y = 128, w = 36, h = 56)
            if (juce::Rectangle<int>(904, 126, 40, 60).contains(pt))
            {
                setBoolParam("amp_enabled", !cachedAmpEnabled);
                liveReadoutText = juce::String("KATANA POWER: ") + (!cachedAmpEnabled ? "ON" : "OFF");
                return;
            }
        }
        else if (cachedAmpModel == 2)
        {
            // Boss AC-22LX 5-position AIR FEEL selector pills (DRY | XY | AB | ORTF | M-S)
            static constexpr const char* kAirNames[5] = { "DRY", "XY", "AB", "ORTF", "MID-SIDE" };
            for (int af = 0; af < 5; ++af)
            {
                if (getAc22AirFeelPillRect(af).contains(pt))
                {
                    setChoiceParam("amp_air_feel", af);
                    liveReadoutText = juce::String("AC-22LX AIR FEEL: ") + kAirNames[af];
                    return;
                }
            }
        }
        else if (cachedAmpModel == 4)
        {
            // Boss Katana-Bass TYPE (VINTAGE | FLAT | MODERN) & SHAPE (OFF | MID SCOOP | BRIGHT | WIDE)
            static constexpr const char* kTypeNames[3]  = { "VINTAGE", "FLAT", "MODERN" };
            static constexpr const char* kShapeNames[4] = { "OFF", "MID SCOOP", "BRIGHT", "WIDE" };
            for (int t = 0; t < 3; ++t)
            {
                if (getKatanaBassTypePillRect(t).contains(pt))
                {
                    setChoiceParam("amp_bass_type", t);
                    liveReadoutText = juce::String("KATANA-BASS TYPE: ") + kTypeNames[t];
                    return;
                }
            }
            for (int sh = 0; sh < 4; ++sh)
            {
                if (getKatanaBassShapePillRect(sh).contains(pt))
                {
                    setChoiceParam("amp_bass_shape", sh);
                    liveReadoutText = juce::String("KATANA-BASS SHAPE: ") + kShapeNames[sh];
                    return;
                }
            }
        }

        // 2. Lower Cabinet Cards (0..6)
        for (int c = 0; c < 7; ++c)
        {
            if (getCabCardRect(c).contains(pt))
            {
                setChoiceParam("cab_model", c);
                if (c == 5 || c == 6)
                    setFloatParam("cab_low_cut", 35.0f);
                if (!cachedCabEnabled)
                    setBoolParam("cab_enabled", true);
                break;
            }
        }
    }

    void resized() override
    {
        katanaModelBtn.setBounds(48,      5, 84, 24);
        jc120ModelBtn.setBounds(134,      5, 48, 24);
        ac22lxModelBtn.setBounds(238,     5, 58, 24);
        singerProModelBtn.setBounds(298,  5, 74, 24);
        katanaBassModelBtn.setBounds(412, 5, 86, 24);
        ampEnableBtn.setBounds(838,       5, 128, 24);

        if (cachedAmpModel == 0)
        {
            // Exact BOSS Katana Artist Gen 3 Front Panel geometry
            ampTypeSlider.setBounds(122, 122, 40, 40);
            gainSlider.setBounds(166, 120, 42, 42);
            volumeSlider.setBounds(216, 120, 42, 42);

            bassSlider.setBounds(272, 120, 44, 44);
            midSlider.setBounds(318, 120, 44, 44);
            trebleSlider.setBounds(364, 120, 44, 44);

            boosterModKnob.setBounds(419, 120, 46, 46);
            fxDelayKnob.setBounds(471, 120, 46, 46);
            reverbKnobSlider.setBounds(522, 120, 44, 44);

            resonanceSlider.setBounds(572, 124, 42, 42);
            presenceSlider.setBounds(622, 124, 42, 42);
            masterSlider.setBounds(672, 124, 42, 42);

            soloConcentricKnob.setBounds(724, 120, 46, 46);
            airFeelSlider.setBounds(783, 124, 42, 42);
            powerCtrlSlider.setBounds(843, 124, 42, 42);
        }
        else if (cachedAmpModel == 1)
        {
            // Roland JC-120 layout
            brightBtn.setBounds(380, 156, 114, 24);
            gainSlider.setBounds(118, 204, 82, 82);
            bassSlider.setBounds(268, 204, 82, 82);
            midSlider.setBounds(418, 204, 82, 82);
            trebleSlider.setBounds(568, 204, 82, 82);
            masterSlider.setBounds(738, 204, 82, 82);
        }
        else if (cachedAmpModel == 2)
        {
            // BOSS AC-22LX Acoustic Amplifier layout
            gainSlider.setBounds(82,  198, 76, 76);
            bassSlider.setBounds(196, 198, 76, 76);
            midSlider.setBounds(310,  198, 76, 76);
            trebleSlider.setBounds(424, 198, 76, 76);
            masterSlider.setBounds(808, 198, 76, 76);
        }
        else if (cachedAmpModel == 3)
        {
            // BOSS Acoustic Singer Pro Bi-Amp layout
            acResonanceSlider.setBounds(68,  198, 74, 74);
            gainSlider.setBounds(188,        198, 74, 74);
            bassSlider.setBounds(302,        198, 74, 74);
            midSlider.setBounds(416,         198, 74, 74);
            trebleSlider.setBounds(530,      198, 74, 74);
            antiFeedbackSlider.setBounds(668,198, 74, 74);
            masterSlider.setBounds(808,      198, 74, 74);
        }
        else
        {
            // BOSS Katana-Bass layout (GAIN, BLEND, BASS 60Hz, LOW MID 250Hz, HI MID 1.2kHz, TREBLE 4.5kHz, MASTER)
            gainSlider.setBounds(268,      198, 70, 70);
            bassBlendSlider.setBounds(362, 198, 70, 70);
            bassSlider.setBounds(464,      198, 70, 70);
            midSlider.setBounds(556,       198, 70, 70);
            bassHiMidSlider.setBounds(648, 198, 70, 70);
            trebleSlider.setBounds(740,    198, 70, 70);
            masterSlider.setBounds(842,    198, 70, 70);
        }

        const auto userCard = getCabCardRect(3);
        loadIrBtn.setBounds(userCard.getRight() - 78, userCard.getBottom() - 26, 72, 20);

        cabEnableBtn.setBounds(666, 382, 128, 24);
        fxLoopBtn.setBounds(800, 382, 146, 24);

        lowCutSlider.setBounds(698, 426, 62, 62);
        highCutSlider.setBounds(840, 426, 62, 62);
    }

    void paint(juce::Graphics& g) override
    {
        if (!katanaComboCache.isValid() || !jc120HeadCache.isValid()
            || !ac22lxHeadCache.isValid() || !singerProHeadCache.isValid()
            || !katanaBassHeadCache.isValid())
        {
            buildCaches();
        }

        // Top GUITAR / ACOUSTIC / BASS category labels
        g.setColour(juce::Colour(0xff8e9bad));
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText("GUITAR:",   8,   5, 40, 24, juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xffe0b458));
        g.drawText("ACOUSTIC:", 188, 5, 50, 24, juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xffb8c4d4));
        g.drawText("BASS:",     378, 5, 34, 24, juce::Justification::centredLeft, false);

        // Top context bar status readout & pilot lamp
        g.setColour(juce::Colour(0xff13171d));
        g.fillRoundedRectangle(504.0f, 5.0f, 300.0f, 24.0f, 5.0f);
        g.setColour(juce::Colour(0xff2c3442));
        g.drawRoundedRectangle(504.0f, 5.0f, 300.0f, 24.0f, 5.0f, 1.0f);

        static constexpr const char* kVoicingNames[6]   = { "CLEAN", "PUSHED", "CRUNCH", "LEAD", "BROWN", "ACOUSTIC" };
        static constexpr const char* kPwrNames[4]       = { "STANDBY", "0.5W", "HALF (50W)", "MAX (100W)" };
        static constexpr const char* kAc22AirNames[5]   = { "DRY", "XY", "AB", "ORTF", "MID-SIDE" };
        static constexpr const char* kBassTypeNames[3]  = { "VINTAGE", "FLAT", "MODERN" };
        static constexpr const char* kBassShapeNames[4] = { "OFF", "MID SCOOP", "BRIGHT", "WIDE" };

        juce::String defaultStatus;
        if (cachedAmpModel == 0)
        {
            defaultStatus = "KATANA ARTIST GEN 3  |  " + juce::String(kVoicingNames[cachedVoicing])
                          + (cachedVariation ? " [VAR]" : "") + (cachedBloom ? " [BLOOM]" : "")
                          + "  |  " + juce::String(kPwrNames[cachedPowerControl]);
        }
        else if (cachedAmpModel == 1)
        {
            defaultStatus = "ROLAND JAZZ CHORUS JC-120   |   BRIGHT: " + juce::String(cachedBright ? "ON" : "OFF");
        }
        else if (cachedAmpModel == 2)
        {
            defaultStatus = "BOSS AC-22LX ACOUSTIC   |   AIR FEEL: " + juce::String(kAc22AirNames[cachedAcAirFeel]);
        }
        else if (cachedAmpModel == 3)
        {
            const juce::String notchTxt = (cachedAntiFeedback <= 0.05f)
                ? "OFF"
                : (juce::String(juce::roundToInt(BossBD2Sim::DSP::BossAcousticSingerAmp::mapAntiFeedbackFreqHz(cachedAntiFeedback))) + " Hz");
            defaultStatus = "BOSS ACOUSTIC SINGER PRO   |   RES: "
                          + juce::String(juce::roundToInt(cachedAcResonance * 100.0f)) + "%   |   NOTCH: " + notchTxt;
        }
        else
        {
            defaultStatus = "BOSS KATANA-BASS  |  TYPE: " + juce::String(kBassTypeNames[cachedBassType])
                          + "  |  SHAPE: " + juce::String(kBassShapeNames[cachedBassShape])
                          + "  |  BLEND: " + juce::String(juce::roundToInt(cachedBassBlend * 100.0f)) + "%";
        }

        g.setColour(juce::Colour(0xffdfe8f5));
        g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
        g.drawFittedText(liveReadoutText.isNotEmpty() ? liveReadoutText : defaultStatus,
                         508, 5, 292, 24, juce::Justification::centred, 1, 0.82f);

        drawPilotJewel(g, 820.0f, 17.0f, cachedAmpEnabled,
                       cachedAmpModel == 0 ? juce::Colour(0xffff3826)
                     : cachedAmpModel == 4 ? juce::Colour(0xff52e39c)
                     : cachedAmpModel >= 2 ? juce::Colour(0xffffb638)
                                           : juce::Colour(0xffff7828));

        if (cachedAmpModel == 0)
        {
            g.setColour(juce::Colours::white);
            g.drawImage(katanaComboCache,
                        juce::Rectangle<float>(12.0f, 32.0f, 956.0f, 604.0f),
                        juce::RectanglePlacement::stretchToFit);
            paintKatanaLiveOverlays(g);
        }
        else if (cachedAmpModel == 1)
        {
            g.setColour(juce::Colours::white);
            g.drawImage(jc120HeadCache,
                        juce::Rectangle<float>(14.0f, 34.0f, 952.0f, 322.0f),
                        juce::RectanglePlacement::stretchToFit);
            paintJC120LiveOverlays(g);
        }
        else if (cachedAmpModel == 2)
        {
            g.setColour(juce::Colours::white);
            g.drawImage(ac22lxHeadCache,
                        juce::Rectangle<float>(14.0f, 34.0f, 952.0f, 322.0f),
                        juce::RectanglePlacement::stretchToFit);
            paintAC22LXLiveOverlays(g);
        }
        else if (cachedAmpModel == 3)
        {
            g.setColour(juce::Colours::white);
            g.drawImage(singerProHeadCache,
                        juce::Rectangle<float>(14.0f, 34.0f, 952.0f, 322.0f),
                        juce::RectanglePlacement::stretchToFit);
            paintSingerProLiveOverlays(g);
        }
        else
        {
            g.setColour(juce::Colours::white);
            g.drawImage(katanaBassHeadCache,
                        juce::Rectangle<float>(14.0f, 34.0f, 952.0f, 322.0f),
                        juce::RectanglePlacement::stretchToFit);
            paintKatanaBassLiveOverlays(g);
        }

        // Lower Translucent Cabinet / IR & FX Loop Section (leaves BOSS 刀 crest visible at y=220..352)
        paintLowerCabinetAndRoutingSection(g);
    }

private:
    struct ToneChannelPreset
    {
        const char* name;
        int voicing;
        bool variation;
        bool bloom;
        float gain;
        float volume;
        float bass;
        float mid;
        float treble;
        int contour;
        float resonance;
        float presence;
        int cabResonance;
        bool soloOn;
    };

    std::array<ToneChannelPreset, 8> tonePresets {};
    int activeBank = 0; // 0 = Bank A, 1 = Bank B

    void initTonePresets() noexcept
    {
        tonePresets = {{
            // Bank A (CH1..CH4)
            { "A-CH1 Clean Boutique",  0, false, true,  0.34f, 0.76f, 0.54f, 0.50f, 0.58f, 0, 0.52f, 0.52f, 0, false },
            { "A-CH2 Pushed Bloom",    1, true,  true,  0.48f, 0.72f, 0.52f, 0.58f, 0.56f, 1, 0.54f, 0.55f, 0, false },
            { "A-CH3 Crunch Classic",  2, false, true,  0.58f, 0.72f, 0.52f, 0.60f, 0.56f, 0, 0.55f, 0.52f, 0, false },
            { "A-CH4 Brown Lead Solo", 4, true,  true,  0.66f, 0.70f, 0.50f, 0.62f, 0.55f, 2, 0.58f, 0.56f, 1, true  },
            // Bank B (CH1..CH4)
            { "B-CH1 Acoustic Natural",5, false, false, 0.35f, 0.78f, 0.50f, 0.48f, 0.60f, 0, 0.48f, 0.54f, 0, false },
            { "B-CH2 Edge of Breakup", 1, false, true,  0.38f, 0.74f, 0.55f, 0.54f, 0.58f, 0, 0.52f, 0.50f, 0, false },
            { "B-CH3 Modern Metal",    4, true,  false, 0.78f, 0.68f, 0.56f, 0.44f, 0.62f, 3, 0.64f, 0.62f, 2, false },
            { "B-CH4 Ambient Clean",   0, true,  true,  0.32f, 0.76f, 0.56f, 0.52f, 0.62f, 1, 0.54f, 0.58f, 2, false }
        }};
    }

    void handleToneSettingClick(int btnIdx, bool shiftStore)
    {
        if (btnIdx == 0) // BANK A/B
        {
            activeBank = 1 - activeBank;
            liveReadoutText = juce::String("TONE SETTING BANK: ") + (activeBank == 0 ? "BANK A" : "BANK B");
            repaint();
            return;
        }
        if (btnIdx == 5) // PANEL
        {
            setChoiceParam("amp_tone_setting", 0);
            liveReadoutText = "TONE SETTING: PANEL (LIVE KNOB VALUES)";
            return;
        }

        const int chIdx   = (btnIdx - 1); // 0..3
        const int slotIdx = activeBank * 4 + chIdx;
        auto& preset      = tonePresets[static_cast<std::size_t>(slotIdx)];

        if (shiftStore)
        {
            preset.voicing      = cachedVoicing;
            preset.variation    = cachedVariation;
            preset.bloom        = cachedBloom;
            preset.gain         = static_cast<float>(gainSlider.getValue());
            preset.volume       = static_cast<float>(volumeSlider.getValue());
            preset.bass         = static_cast<float>(bassSlider.getValue());
            preset.mid          = static_cast<float>(midSlider.getValue());
            preset.treble       = static_cast<float>(trebleSlider.getValue());
            preset.contour      = cachedContour;
            preset.resonance    = static_cast<float>(resonanceSlider.getValue());
            preset.presence     = static_cast<float>(presenceSlider.getValue());
            preset.cabResonance = cachedCabResonance;
            preset.soloOn       = cachedSoloOn;
            setChoiceParam("amp_tone_setting", slotIdx + 1);
            liveReadoutText = "STORED TO " + juce::String(activeBank == 0 ? "BANK A - CH" : "BANK B - CH") + juce::String(chIdx + 1);
            return;
        }

        setChoiceParam("amp_voicing",       preset.voicing);
        setBoolParam("amp_variation",       preset.variation);
        setBoolParam("amp_bloom",           preset.bloom);
        setFloatParam("amp_gain",           preset.gain);
        setFloatParam("amp_volume",         preset.volume);
        setFloatParam("amp_bass",           preset.bass);
        setFloatParam("amp_mid",            preset.mid);
        setFloatParam("amp_treble",         preset.treble);
        setChoiceParam("amp_contour",       preset.contour);
        setFloatParam("amp_resonance",      preset.resonance);
        setFloatParam("amp_presence",       preset.presence);
        setChoiceParam("amp_cab_resonance", preset.cabResonance);
        setBoolParam("amp_solo_on",         preset.soloOn);
        setChoiceParam("amp_tone_setting",  slotIdx + 1);

        liveReadoutText = "TONE SETTING: " + juce::String(preset.name);
        syncFromProcessor(true);
    }

    void triggerTapTempo(const char* paramId, double& lastTapTimeMs, const char* label)
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double dt  = now - lastTapTimeMs;
        lastTapTimeMs    = now;
        if (dt >= 90.0 && dt <= 1150.0)
        {
            setFloatParam(paramId, static_cast<float>(dt));
            liveReadoutText = juce::String(label) + ": " + juce::String(juce::roundToInt(dt)) + " ms";
        }
        else
        {
            liveReadoutText = juce::String(label) + ": TAP AGAIN...";
        }
        repaint();
    }

    void paintKatanaLiveOverlays(juce::Graphics& g) const
    {
        // Round illuminated LED buttons across the Katana Artist Gen 3 front panel
        drawPanelLedButton(g, 122.0f, 82.0f, cachedVariation, juce::Colour(0xffff3828));
        drawPanelLedButton(g, 238.0f, 82.0f, cachedBloom,     juce::Colour(0xffffa826));

        const juce::Colour contourCol = (cachedContour == 1) ? juce::Colour(0xff2ee86c)
                                      : (cachedContour == 2) ? juce::Colour(0xffff3828)
                                                             : juce::Colour(0xffffae24);
        drawPanelLedButton(g, 340.0f, 82.0f, cachedContour > 0, contourCol);

        drawPanelLedButton(g, 430.0f, 82.0f, cachedBoosterOn, juce::Colour(0xff2ee86c), 7.5f);
        drawPanelLedButton(g, 454.0f, 82.0f, cachedModOn,     juce::Colour(0xff2ee86c), 7.5f);
        drawPanelLedButton(g, 482.0f, 82.0f, cachedFxOn,      juce::Colour(0xffffae24), 7.5f);
        drawPanelLedButton(g, 506.0f, 82.0f, cachedDelayOn,   juce::Colour(0xff2ee86c), 7.5f);
        drawPanelLedButton(g, 518.0f, 174.0f, cachedDelayOn,  juce::Colour(0xffff3228), 6.2f);
        drawPanelLedButton(g, 544.0f, 82.0f, cachedReverbOn,  juce::Colour(0xff2ee86c), 7.5f);

        // TONE SETTING: BANK, CH1..CH4, PANEL pill buttons with embedded LED
        static constexpr const char* kToneBoxes[6] = { "BANK", "CH1", "CH2", "CH3", "CH4", "PANEL" };
        for (int t = 0; t < 6; ++t)
        {
            const float bx = 571.0f + static_cast<float>(t) * 24.5f;
            bool lit = false;
            juce::Colour ledCol(0xffff3426);
            if (t == 0)
            {
                lit    = (activeBank == 1);
                ledCol = juce::Colour(0xffff3426);
            }
            else if (t == 5)
            {
                lit = (cachedToneSetting == 0);
            }
            else
            {
                const int slot = activeBank * 4 + (t - 1) + 1;
                lit = (cachedToneSetting == slot);
            }

            // Pill button body under white box label
            const juce::Rectangle<float> pill(bx + 2.0f, 77.0f, 17.5f, 18.0f);
            g.setColour(juce::Colour(0xff0d1014));
            g.fillRoundedRectangle(pill, 4.0f);
            g.setColour(juce::Colour(0xff424a57));
            g.drawRoundedRectangle(pill, 4.0f, 0.9f);

            const juce::Rectangle<float> ledRect(pill.getCentreX() - 4.0f, pill.getY() + 3.5f, 8.0f, 3.8f);
            if (lit)
            {
                g.setColour(ledCol);
                g.fillRoundedRectangle(ledRect, 1.5f);
            }
            else
            {
                g.setColour(juce::Colour(0xff2b1616));
                g.fillRoundedRectangle(ledRect, 1.5f);
            }
            juce::ignoreUnused(kToneBoxes);
        }

        drawPanelLedButton(g, 747.0f, 82.0f, cachedSoloOn,    juce::Colour(0xffff9a22));
        drawPanelLedButton(g, 734.0f, 106.0f, cachedSoloOn,   juce::Colour(0xffff3228), 6.0f);
        drawPanelLedButton(g, 804.0f, 82.0f, cachedLineOutOn, juce::Colour(0xffff3828));
        drawPanelLedButton(g, 864.0f, 82.0f, cachedGlobalEqOn,juce::Colour(0xff2ee86c));

        // CAB RESONANCE active LED (VINTAGE / MODERN / DEEP)
        for (int cr = 0; cr < 3; ++cr)
        {
            const float ly  = 78.0f + static_cast<float>(cr) * 11.5f;
            const bool isOn = (cachedCabResonance == cr);
            g.setColour(isOn ? juce::Colour(0xffff3828) : juce::Colour(0xff2c1717));
            g.fillEllipse(901.0f, ly, 5.5f, 5.5f);
            if (isOn)
            {
                g.setColour(juce::Colour(0x88ff6450));
                g.drawEllipse(900.0f, ly - 1.0f, 7.5f, 7.5f, 1.0f);
            }
        }

        // POWER Rocker Switch state on far right (x = 910, y = 134, w = 28, h = 44)
        const juce::Rectangle<float> rocker(910.0f, 134.0f, 28.0f, 44.0f);
        g.setColour(juce::Colour(0xff0b0d10));
        g.fillRoundedRectangle(rocker, 3.0f);
        g.setColour(juce::Colour(0xff4a5260));
        g.drawRoundedRectangle(rocker, 3.0f, 1.2f);

        const auto halfRect = cachedAmpEnabled ? rocker.withTrimmedBottom(20.0f).reduced(2.0f)
                                               : rocker.withTrimmedTop(20.0f).reduced(2.0f);
        juce::ColourGradient rkG(
            cachedAmpEnabled ? juce::Colour(0xff4b201c) : juce::Colour(0xff2b313a),
            halfRect.getX(), halfRect.getY(),
            juce::Colour(0xff14171c),
            halfRect.getX(), halfRect.getBottom(), false);
        g.setGradientFill(rkG);
        g.fillRoundedRectangle(halfRect, 2.0f);

        if (cachedAmpEnabled)
        {
            g.setColour(juce::Colour(0xffff3b28));
            g.fillRoundedRectangle(rocker.getCentreX() - 6.0f, rocker.getY() + 5.0f, 12.0f, 3.5f, 1.5f);
        }
    }

    void paintJC120LiveOverlays(juce::Graphics& g) const
    {
        static constexpr const char* kJcTitles[5] = { "GAIN", "BASS", "MIDDLE", "TREBLE", "MASTER" };
        static constexpr int kJcXs[5]             = { 118, 268, 418, 568, 738 };
        const juce::Slider* knobs[5]              = { &gainSlider, &bassSlider, &midSlider, &trebleSlider, &masterSlider };
        const juce::Colour labelCol(0xff12161c);

        for (int i = 0; i < 5; ++i)
        {
            const float cx = static_cast<float>(kJcXs[i]) + 41.0f;
            const float cy = 245.0f;
            drawKnobScaleTicks(g, cx, cy, 44.0f, labelCol.withAlpha(0.75f));

            g.setColour(labelCol);
            g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
            g.drawText(kJcTitles[i], kJcXs[i] - 8, 186, 98, 16, juce::Justification::centred, false);

            const int pct = juce::roundToInt(knobs[i]->getValue() * 100.0);
            g.setColour(juce::Colour(0xff1e466e));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawText(juce::String(pct) + "%", kJcXs[i] - 8, 290, 98, 15, juce::Justification::centred, false);
        }
    }

    [[nodiscard]] static juce::Rectangle<int> getAc22AirFeelPillRect(int idx) noexcept
    {
        return { 526 + idx * 54, 218, 50, 32 };
    }

    void paintAC22LXLiveOverlays(juce::Graphics& g) const
    {
        static constexpr const char* kTitles[5] = { "GAIN", "BASS", "MIDDLE", "TREBLE", "MASTER" };
        static constexpr int kXs[5]             = { 82, 196, 310, 424, 808 };
        const juce::Slider* knobs[5]            = { &gainSlider, &bassSlider, &midSlider, &trebleSlider, &masterSlider };
        const juce::Colour champagne(0xffe8c980);

        for (int i = 0; i < 5; ++i)
        {
            const float cx = static_cast<float>(kXs[i]) + 38.0f;
            const float cy = 236.0f;
            drawKnobScaleTicks(g, cx, cy, 41.0f, champagne.withAlpha(0.72f));

            g.setColour(champagne);
            g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
            g.drawText(kTitles[i], kXs[i] - 10, 178, 96, 15, juce::Justification::centred, false);

            const int pct = juce::roundToInt(knobs[i]->getValue() * 100.0);
            g.setColour(juce::Colour(0xfff5e3b3));
            g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
            g.drawText(juce::String(pct) + "%", kXs[i] - 10, 278, 96, 14, juce::Justification::centred, false);
        }

        // 5-position AIR FEEL selector (DRY | XY | AB | ORTF | M-S)
        g.setColour(champagne);
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("AIR FEEL STEREO MIC MODELING", 524, 182, 268, 15, juce::Justification::centred, false);

        static constexpr const char* kAirLabels[5] = { "DRY", "XY", "AB", "ORTF", "M-S" };
        static constexpr const char* kAirDescs[5]  = {
            "Direct Acoustic Preamp (No Spatial Mic)",
            "Coincident Cardioid Pair  |  Focused Stereo",
            "Wide Spaced Omni Pair  |  Lush Room Width",
            "17 cm / 110\xc2\xb0 French Stereo  |  Natural Air",
            "Mid-Side Figure-8 Rig  |  Enveloping Side"
        };

        for (int af = 0; af < 5; ++af)
        {
            const auto r      = getAc22AirFeelPillRect(af).toFloat();
            const bool active = (cachedAcAirFeel == af);

            juce::ColourGradient bg(
                active ? juce::Colour(0xff946a20) : juce::Colour(0xff1e1915),
                r.getX(), r.getY(),
                active ? juce::Colour(0xff5e4010) : juce::Colour(0xff13100d),
                r.getX(), r.getBottom(),
                false);
            g.setGradientFill(bg);
            g.fillRoundedRectangle(r, 5.0f);

            g.setColour(active ? juce::Colour(0xffffd97d) : juce::Colour(0xff5c4b36));
            g.drawRoundedRectangle(r, 5.0f, active ? 1.6f : 1.0f);

            // Top LED indicator inside pill
            g.setColour(active ? juce::Colour(0xffffb830) : juce::Colour(0xff33261a));
            g.fillRoundedRectangle(r.getCentreX() - 6.0f, r.getY() + 4.0f, 12.0f, 3.5f, 1.5f);

            g.setColour(active ? juce::Colours::white : juce::Colour(0xffcbb793));
            g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
            g.drawText(kAirLabels[af], r.withTrimmedTop(8.0f).toNearestInt(), juce::Justification::centred, false);
        }

        g.setColour(juce::Colour(0xffe0c486));
        g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
        g.drawText(kAirDescs[juce::jlimit(0, 4, cachedAcAirFeel)],
                   520, 258, 276, 15, juce::Justification::centred, false);
    }

    void paintSingerProLiveOverlays(juce::Graphics& g) const
    {
        static constexpr const char* kTitles[7] = {
            "ACOUSTIC RES", "GAIN", "BASS", "MIDDLE", "TREBLE", "ANTI-FEEDBACK", "MASTER"
        };
        static constexpr int kXs[7] = { 68, 188, 302, 416, 530, 668, 808 };
        const juce::Slider* knobs[7] = {
            &acResonanceSlider, &gainSlider, &bassSlider, &midSlider, &trebleSlider, &antiFeedbackSlider, &masterSlider
        };
        const juce::Colour amberGold(0xfff0c46c);

        for (int i = 0; i < 7; ++i)
        {
            const float cx = static_cast<float>(kXs[i]) + 37.0f;
            const float cy = 235.0f;
            drawKnobScaleTicks(g, cx, cy, 40.0f, amberGold.withAlpha(0.75f));

            g.setColour(amberGold);
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawText(kTitles[i], kXs[i] - 18, 178, 110, 15, juce::Justification::centred, false);

            juce::String valStr;
            if (i == 5)
            {
                const float v = static_cast<float>(knobs[i]->getValue());
                if (v <= 0.05f)
                    valStr = "OFF";
                else
                    valStr = juce::String(juce::roundToInt(BossBD2Sim::DSP::BossAcousticSingerAmp::mapAntiFeedbackFreqHz(v))) + " Hz (Q=10)";
            }
            else
            {
                valStr = juce::String(juce::roundToInt(knobs[i]->getValue() * 100.0)) + "%";
            }

            g.setColour((i == 5 && knobs[i]->getValue() > 0.05) ? juce::Colour(0xffff8a47) : juce::Colour(0xfff6e2b3));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText(valStr, kXs[i] - 20, 276, 114, 15, juce::Justification::centred, false);
        }
    }

    [[nodiscard]] static juce::Rectangle<int> getKatanaBassTypePillRect(int idx) noexcept
    {
        return { 46 + idx * 66, 178, 62, 30 };
    }

    [[nodiscard]] static juce::Rectangle<int> getKatanaBassShapePillRect(int idx) noexcept
    {
        return { 46 + idx * 50, 238, 46, 28 };
    }

    void paintKatanaBassLiveOverlays(juce::Graphics& g) const
    {
        const juce::Colour silverAccent(0xffd0dae8);
        const juce::Colour emeraldAccent(0xff42e096);

        // Section 1: TYPE (VINTAGE | FLAT | MODERN) & SHAPE (OFF | SCOOP | BRIGHT | WIDE)
        g.setColour(silverAccent);
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawText("AMP TYPE VOICING", 46, 160, 194, 14, juce::Justification::centred, false);

        static constexpr const char* kTypes[3] = { "VINTAGE", "FLAT", "MODERN" };
        for (int t = 0; t < 3; ++t)
        {
            const auto r      = getKatanaBassTypePillRect(t).toFloat();
            const bool active = (cachedBassType == t);
            juce::ColourGradient bg(
                active ? juce::Colour(0xff2c3644) : juce::Colour(0xff14181e),
                r.getX(), r.getY(),
                active ? juce::Colour(0xff1b222c) : juce::Colour(0xff0e1116),
                r.getX(), r.getBottom(), false);
            g.setGradientFill(bg);
            g.fillRoundedRectangle(r, 4.5f);
            g.setColour(active ? emeraldAccent : juce::Colour(0xff424c5c));
            g.drawRoundedRectangle(r, 4.5f, active ? 1.5f : 1.0f);

            g.setColour(active ? emeraldAccent : juce::Colour(0xff232a33));
            g.fillRoundedRectangle(r.getCentreX() - 6.0f, r.getY() + 3.5f, 12.0f, 3.2f, 1.5f);

            g.setColour(active ? juce::Colours::white : juce::Colour(0xff9aa6b8));
            g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
            g.drawText(kTypes[t], r.withTrimmedTop(7.0f).toNearestInt(), juce::Justification::centred, false);
        }

        g.setColour(silverAccent);
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawText("SHAPE CONTOUR", 46, 220, 194, 14, juce::Justification::centred, false);

        static constexpr const char* kShapes[4] = { "OFF", "SCOOP", "BRIGHT", "WIDE" };
        for (int s = 0; s < 4; ++s)
        {
            const auto r      = getKatanaBassShapePillRect(s).toFloat();
            const bool active = (cachedBassShape == s);
            g.setColour(active ? juce::Colour(0xff25332d) : juce::Colour(0xff13171c));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(active ? emeraldAccent : juce::Colour(0xff3e4756));
            g.drawRoundedRectangle(r, 4.0f, active ? 1.4f : 1.0f);

            g.setColour(active ? juce::Colours::white : juce::Colour(0xff98a4b5));
            g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
            g.drawText(kShapes[s], r.toNearestInt(), juce::Justification::centred, false);
        }

        // Section 2 & 3: Knobs (GAIN, BLEND, BASS 60Hz, LOW MID 250Hz, HI MID 1.2kHz, TREBLE 4.5kHz, MASTER)
        static constexpr const char* kTitles[7] = {
            "GAIN", "DRY BLEND", "BASS (60Hz)", "LO-MID (250)", "HI-MID (1.2k)", "TREBLE (4.5k)", "MASTER"
        };
        static constexpr int kXs[7] = { 268, 362, 464, 556, 648, 740, 842 };
        const juce::Slider* knobs[7] = {
            &gainSlider, &bassBlendSlider, &bassSlider, &midSlider, &bassHiMidSlider, &trebleSlider, &masterSlider
        };

        for (int i = 0; i < 7; ++i)
        {
            const float cx = static_cast<float>(kXs[i]) + 35.0f;
            const float cy = 233.0f;
            drawKnobScaleTicks(g, cx, cy, 38.0f, silverAccent.withAlpha(0.72f));

            g.setColour(silverAccent);
            g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
            g.drawText(kTitles[i], kXs[i] - 14, 178, 98, 14, juce::Justification::centred, false);

            juce::String valStr;
            const double v = knobs[i]->getValue();
            if (i >= 2 && i <= 5)
            {
                const float db = static_cast<float>((v - 0.5) * 24.0);
                valStr = (db >= 0.0f ? "+" : "") + juce::String(db, 1) + " dB";
            }
            else
            {
                valStr = juce::String(juce::roundToInt(v * 100.0)) + "%";
            }

            g.setColour(i == 1 ? emeraldAccent : juce::Colour(0xffe0e8f5));
            g.setFont(juce::Font(juce::FontOptions(9.6f).withStyle("Bold")));
            g.drawText(valStr, kXs[i] - 14, 272, 98, 14, juce::Justification::centred, false);
        }
    }

    void paintLowerCabinetAndRoutingSection(juce::Graphics& g) const
    {
        // Translucent dark lower panel over grille cloth (leaves BOSS 刀 crest uncovered at y=220..356)
        const juce::Rectangle<float> lowerPanel(28.0f, 366.0f, 924.0f, 250.0f);
        g.setColour(juce::Colour(0xdc11151c));
        g.fillRoundedRectangle(lowerPanel, 10.0f);
        g.setColour(juce::Colour(0x884a5568));
        g.drawRoundedRectangle(lowerPanel, 10.0f, 1.3f);

        g.setColour(juce::Colour(0xffe6edf7));
        g.setFont(juce::Font(juce::FontOptions(11.2f).withStyle("Bold")));
        g.drawText("CABINET & ZERO-LATENCY IR STAGE  (GUITAR 12\" / USER .WAV / ACOUSTIC FRFR / BASS 1x15 & 4x10)",
                   42, 376, 616, 16, juce::Justification::centredLeft, false);

        static constexpr const char* kCabTitles[7] = {
            "1x12 Waza Speaker",
            "2x12 JC-120 Bright",
            "4x12 Vintage V30",
            "USER IR (.wav)",
            "Acoustic Full-Range (FRFR)",
            "1x15 Vintage Bass",
            "4x10 Modern Bass"
        };
        static constexpr const char* kCabSubs[7] = {
            "Katana Artist Waza G12W  |  Blues / Crunch",
            "Stereo silver-cone clarity  |  80s Clean / Chorus",
            "Tight low-end & 2.5 kHz bite  |  Lead / Brown",
            "Zero-latency custom impulse response loader",
            "Extended flat 42 Hz - 16 kHz coaxial tweeter",
            "Deep 40-75 Hz fundamental weight & warm punch",
            "Fast 4x10 transient snap & studio tweeter air"
        };

        for (int c = 0; c < 7; ++c)
        {
            const auto cardRect = getCabCardRect(c).toFloat();
            const bool selected = (cachedCabModel == c);
            const bool active   = selected && cachedCabEnabled;
            const bool isFrfr   = (c == 4);
            const bool isBass   = (c == 5 || c == 6);

            const juce::Colour selTop = isFrfr ? juce::Colour(0xee3b2d18)
                                      : isBass ? juce::Colour(0xee1c342b)
                                               : juce::Colour(0xee253347);
            const juce::Colour selBot = isFrfr ? juce::Colour(0xee261c0e)
                                      : isBass ? juce::Colour(0xee12241d)
                                               : juce::Colour(0xee192331);
            const juce::Colour actBdr = isFrfr ? juce::Colour(0xffffc14d)
                                      : isBass ? juce::Colour(0xff42e398)
                                               : juce::Colour(0xff47c4ff);

            juce::ColourGradient cg(
                selected ? selTop : juce::Colour(0xd8181c24),
                cardRect.getX(), cardRect.getY(),
                selected ? selBot : juce::Colour(0xd811141a),
                cardRect.getX(), cardRect.getBottom(),
                false);
            g.setGradientFill(cg);
            g.fillRoundedRectangle(cardRect, 7.0f);

            g.setColour(active ? actBdr : (selected ? juce::Colour(0xff7b8da6) : juce::Colour(0xff2f3643)));
            g.drawRoundedRectangle(cardRect, 7.0f, selected ? 1.8f : 1.0f);

            drawCabIcon(g, cardRect.getX() + 6.0f, cardRect.getY() + 9.0f, c, active);

            const int textX = static_cast<int>(cardRect.getX()) + (c >= 4 ? 48 : 54);
            const int textW = static_cast<int>(cardRect.getWidth()) - (c >= 4 ? 52 : 60);

            g.setColour(selected ? juce::Colours::white : juce::Colour(0xffd0d8e4));
            g.setFont(juce::Font(juce::FontOptions(c >= 4 ? 10.2f : 11.0f).withStyle("Bold")));
            g.drawFittedText(kCabTitles[c],
                             textX,
                             static_cast<int>(cardRect.getY()) + 5,
                             textW,
                             14,
                             juce::Justification::centredLeft,
                             1,
                             0.85f);

            g.setColour(selected ? (isFrfr ? juce::Colour(0xfff0d08c) : isBass ? juce::Colour(0xff9ee8c4) : juce::Colour(0xffa8c5e6))
                                 : juce::Colour(0xff848f9e));
            g.setFont(juce::Font(juce::FontOptions(c >= 4 ? 8.8f : 9.4f)));
            g.drawFittedText(kCabSubs[c],
                             textX,
                             static_cast<int>(cardRect.getY()) + 20,
                             textW,
                             13,
                             juce::Justification::centredLeft,
                             1,
                             0.82f);

            if (c == 3)
            {
                const juce::String irText = cachedIrName.isNotEmpty()
                                                ? ("IR: " + cachedIrName)
                                                : "No .wav loaded (1x12 Waza fallback)";
                g.setColour(cachedIrName.isNotEmpty() ? juce::Colour(0xff7cf2b0) : juce::Colour(0xff8f99a8));
                g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
                g.drawFittedText(irText,
                                 textX,
                                 static_cast<int>(cardRect.getBottom()) - 19,
                                 textW - 80,
                                 13,
                                 juce::Justification::centredLeft,
                                 1,
                                 0.80f);
            }
            else
            {
                g.setColour(active ? actBdr : juce::Colour(0xff636d7c));
                g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
                g.drawFittedText(selected ? (cachedCabEnabled ? "ACTIVE CAB" : "SELECTED (BYPASSED)") : "CLICK TO SELECT",
                                 textX,
                                 static_cast<int>(cardRect.getBottom()) - 18,
                                 textW,
                                 12,
                                 juce::Justification::centredLeft,
                                 1,
                                 0.85f);
            }
        }

        g.setColour(juce::Colour(0xffdce4f0));
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawText("LOW CUT (12 dB)",  672, 412, 114, 13, juce::Justification::centred, false);
        g.drawText("HIGH CUT (12 dB)", 814, 412, 114, 13, juce::Justification::centred, false);

        g.setColour(juce::Colour(0xff7ec8ff));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(juce::String(juce::roundToInt(cachedLowCutHz)) + " Hz",
                   672, 490, 114, 13, juce::Justification::centred, false);
        g.drawText(juce::String(cachedHighCutHz * 0.001f, 1) + " kHz",
                   814, 490, 114, 13, juce::Justification::centred, false);

        drawSignalFlowDiagram(g, { 666.0f, 512.0f, 276.0f, 92.0f });
    }

    static void drawPanelLedButton(juce::Graphics& g, float cx, float cy, bool isOn,
                                   juce::Colour activeCol, float r = 8.8f)
    {
        const juce::Rectangle<float> bezel(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff0b0d11));
        g.fillEllipse(bezel.expanded(1.2f));

        juce::ColourGradient ringG(
            juce::Colour(0xff4a515d), cx - r, cy - r,
            juce::Colour(0xff1e2228), cx + r, cy + r, false);
        g.setGradientFill(ringG);
        g.fillEllipse(bezel);

        const float lr = r * 0.56f;
        const juce::Rectangle<float> led(cx - lr, cy - lr, lr * 2.0f, lr * 2.0f);
        if (isOn)
        {
            juce::ColourGradient glow(activeCol.withAlpha(0.80f), cx, cy,
                                      activeCol.withAlpha(0.0f), cx, cy + r * 1.8f, true);
            g.setGradientFill(glow);
            g.fillEllipse(bezel.expanded(4.5f));

            g.setColour(activeCol.interpolatedWith(juce::Colours::white, 0.35f));
            g.fillEllipse(led);
        }
        else
        {
            g.setColour(juce::Colour(0xff231b1b));
            g.fillEllipse(led);
        }
    }

    void configureKatanaKnob(juce::Slider& slider, double defaultValue, KatanaKnobLookAndFeel::Style st)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, defaultValue);
        slider.setLookAndFeel(&katanaLaf);
        KatanaKnobLookAndFeel::setStyle(slider, st);
        slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        addAndMakeVisible(slider);
    }

    void configureWazaKnob(juce::Slider& slider, double defaultValue)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, defaultValue);
        slider.setLookAndFeel(&lookAndFeel);
        BD2LookAndFeel::setKnobStyle(slider, BD2LookAndFeel::KnobStyle::BossWazaStandard);
        slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        addAndMakeVisible(slider);
    }

    static void styleTabButton(juce::TextButton& btn, bool active, int group = 0)
    {
        btn.setWantsKeyboardFocus(false);
        btn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        const juce::Colour activeBg = (group == 1) ? juce::Colour(0xff8c5e1a)
                                    : (group == 2) ? juce::Colour(0xff235442)
                                                   : juce::Colour(0xff2c5d8f);
        const juce::Colour offText  = (group == 1) ? juce::Colour(0xffd8be8a)
                                    : (group == 2) ? juce::Colour(0xff9ccdb8)
                                                   : juce::Colour(0xff9aa5b5);
        btn.setColour(juce::TextButton::buttonColourId,
                      active ? activeBg : juce::Colour(0xff1b1f27));
        btn.setColour(juce::TextButton::textColourOffId,
                      active ? juce::Colours::white : offText);
    }

    void selectAmpModel(int newModelIdx)
    {
        setChoiceParam("amp_model", newModelIdx);
        if (newModelIdx == 4)
        {
            // Switching to Boss Katana-Bass: suggest 4x10 Modern Bass cab (or keep 1x15/4x10) and cab_low_cut = 35 Hz
            if (cachedCabModel < 5 && cachedCabModel != 3)
                setChoiceParam("cab_model", 6);
            setFloatParam("cab_low_cut", 35.0f);
            setFloatParam("cab_high_cut", 11000.0f);
        }
        else if (newModelIdx >= 2 && newModelIdx <= 3 && (cachedCabModel < 3 || cachedCabModel >= 5))
        {
            setChoiceParam("cab_model", 4);
            setFloatParam("cab_low_cut", 45.0f);
            setFloatParam("cab_high_cut", 15500.0f);
        }
        else if (newModelIdx < 2 && cachedCabModel >= 4)
        {
            setChoiceParam("cab_model", newModelIdx == 1 ? 1 : 0);
            setFloatParam("cab_low_cut", 80.0f);
            setFloatParam("cab_high_cut", 11000.0f);
        }
    }

    void setChoiceParam(const char* paramId, int index)
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter(paramId))
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(index)));
        syncFromProcessor(true);
    }

    void setBoolParam(const char* paramId, bool value)
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter(paramId))
            p->setValueNotifyingHost(value ? 1.0f : 0.0f);
        syncFromProcessor(true);
    }

    void setFloatParam(const char* paramId, float plainVal)
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter(paramId))
            p->setValueNotifyingHost(p->convertTo0to1(plainVal));
        syncFromProcessor(true);
    }

    [[nodiscard]] static juce::Rectangle<int> getCabCardRect(int index) noexcept
    {
        if (index >= 4)
        {
            const int subIdx = index - 4;
            return { 42 + subIdx * 204, 540, 196, 62 };
        }

        const int col = index % 2;
        const int row = index / 2;
        const int x   = 42 + col * 308;
        const int y   = 400 + row * 70;
        return { x, y, 296, 62 };
    }

    void openLoadIrDialog()
    {
        irChooser = std::make_unique<juce::FileChooser>(
            "Load Cabinet Impulse Response (.wav)",
            juce::File::getSpecialLocation(juce::File::userHomeDirectory),
            "*.wav");

        juce::Component::SafePointer<AmpCabPanelComponent> safeThis(this);
        irChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safeThis](const juce::FileChooser& fc)
            {
                if (safeThis == nullptr)
                    return;
                const auto file = fc.getResult();
                if (file.existsAsFile() && safeThis->audioProcessor.loadUserCabIR(file))
                {
                    safeThis->setChoiceParam("cab_model", 3);
                    safeThis->setBoolParam("cab_enabled", true);
                    safeThis->syncFromProcessor(true);
                }
            });
    }

    static void drawPilotJewel(juce::Graphics& g, float cx, float cy, bool isOn, juce::Colour activeCol)
    {
        const float r = 6.5f;
        const juce::Rectangle<float> bezel(cx - r - 1.5f, cy - r - 1.5f, (r + 1.5f) * 2.0f, (r + 1.5f) * 2.0f);
        g.setColour(juce::Colour(0xff525a66));
        g.fillEllipse(bezel);
        g.setColour(juce::Colour(0xff14171c));
        g.drawEllipse(bezel, 1.0f);

        const juce::Rectangle<float> lens(cx - r, cy - r, r * 2.0f, r * 2.0f);
        if (isOn)
        {
            juce::ColourGradient glow(activeCol.withAlpha(0.85f), cx, cy,
                                      activeCol.withAlpha(0.0f), cx, cy + 16.0f, true);
            g.setGradientFill(glow);
            g.fillEllipse(lens.expanded(8.0f));
            g.setColour(activeCol.interpolatedWith(juce::Colours::white, 0.45f));
            g.fillEllipse(lens);
        }
        else
        {
            g.setColour(juce::Colour(0xff2a1515));
            g.fillEllipse(lens);
        }
    }

    static void drawKnobScaleTicks(juce::Graphics& g, float cx, float cy, float radius, juce::Colour col)
    {
        g.setColour(col);
        for (int t = 0; t <= 10; ++t)
        {
            const float norm = static_cast<float>(t) / 10.0f;
            const float deg  = -135.0f + norm * 270.0f;
            const float rad  = juce::degreesToRadians(deg);
            const float rIn  = radius - 2.5f;
            const float rOut = radius + ((t % 5 == 0) ? 3.0f : 1.2f);
            g.drawLine(cx + rIn * std::sin(rad), cy - rIn * std::cos(rad),
                       cx + rOut * std::sin(rad), cy - rOut * std::cos(rad),
                       (t % 5 == 0) ? 1.4f : 0.9f);
        }
    }

    static void drawCabIcon(juce::Graphics& g, float x, float y, int cabType, bool active)
    {
        const juce::Rectangle<float> box(x, y, 40.0f, 40.0f);
        g.setColour(juce::Colour(0xff0f1217));
        g.fillRoundedRectangle(box, 5.0f);
        g.setColour(active ? juce::Colour(0xff58c8ff) : juce::Colour(0xff495363));
        g.drawRoundedRectangle(box, 5.0f, 1.3f);

        const juce::Colour coneCol = active ? juce::Colour(0xff9adfff) : juce::Colour(0xff778396);
        g.setColour(coneCol);

        if (cabType == 0)
        {
            g.drawEllipse(x + 8.0f, y + 8.0f, 24.0f, 24.0f, 1.6f);
            g.fillEllipse(x + 16.5f, y + 16.5f, 7.0f, 7.0f);
        }
        else if (cabType == 1)
        {
            g.drawEllipse(x + 4.5f,  y + 12.5f, 14.5f, 14.5f, 1.4f);
            g.drawEllipse(x + 21.0f, y + 12.5f, 14.5f, 14.5f, 1.4f);
            g.fillEllipse(x + 10.0f, y + 18.0f, 3.6f, 3.6f);
            g.fillEllipse(x + 26.5f, y + 18.0f, 3.6f, 3.6f);
        }
        else if (cabType == 2)
        {
            for (int r = 0; r < 2; ++r)
            {
                for (int c = 0; c < 2; ++c)
                {
                    const float sx = x + 6.0f + static_cast<float>(c) * 15.0f;
                    const float sy = y + 6.0f + static_cast<float>(r) * 15.0f;
                    g.drawEllipse(sx, sy, 12.5f, 12.5f, 1.2f);
                    g.fillEllipse(sx + 4.6f, sy + 4.6f, 3.2f, 3.2f);
                }
            }
        }
        else if (cabType == 3)
        {
            juce::Path wave;
            wave.startNewSubPath(x + 5.0f, y + 20.0f);
            wave.lineTo(x + 11.0f, y + 20.0f);
            wave.lineTo(x + 14.0f, y + 9.0f);
            wave.lineTo(x + 18.0f, y + 31.0f);
            wave.lineTo(x + 22.0f, y + 13.0f);
            wave.lineTo(x + 26.0f, y + 26.0f);
            wave.lineTo(x + 30.0f, y + 18.0f);
            wave.lineTo(x + 35.0f, y + 20.0f);
            g.strokePath(wave, juce::PathStrokeType(1.6f));
        }
        else if (cabType == 4)
        {
            // Coaxial Full-Range FRFR Woofer + Dome Tweeter
            g.setColour(active ? juce::Colour(0xffffcf6e) : juce::Colour(0xff9b8a6d));
            g.drawEllipse(x + 7.0f, y + 7.0f, 26.0f, 26.0f, 1.6f);
            g.drawEllipse(x + 13.5f, y + 13.5f, 13.0f, 13.0f, 1.3f);
            g.fillEllipse(x + 17.5f, y + 17.5f, 5.0f, 5.0f);
        }
        else if (cabType == 5)
        {
            // 1x15 Vintage Bass: large 15" heavy woofer cone with deep dustcap
            g.setColour(active ? juce::Colour(0xff52e39c) : juce::Colour(0xff6b8c7c));
            g.drawEllipse(x + 5.0f, y + 5.0f, 30.0f, 30.0f, 2.0f);
            g.drawEllipse(x + 9.0f, y + 9.0f, 22.0f, 22.0f, 1.0f);
            g.fillEllipse(x + 14.5f, y + 14.5f, 11.0f, 11.0f);
        }
        else
        {
            // 4x10 Modern Bass: 4x10 grid + center horn tweeter
            g.setColour(active ? juce::Colour(0xff52e39c) : juce::Colour(0xff6b8c7c));
            for (int r = 0; r < 2; ++r)
            {
                for (int c = 0; c < 2; ++c)
                {
                    const float sx = x + 5.5f + static_cast<float>(c) * 16.0f;
                    const float sy = y + 5.5f + static_cast<float>(r) * 16.0f;
                    g.drawEllipse(sx, sy, 13.0f, 13.0f, 1.3f);
                    g.fillEllipse(sx + 4.5f, sy + 4.5f, 4.0f, 4.0f);
                }
            }
            g.fillRect(x + 18.0f, y + 18.0f, 4.0f, 4.0f);
        }
    }

    void drawSignalFlowDiagram(juce::Graphics& g, juce::Rectangle<float> area) const
    {
        g.setColour(juce::Colour(0xff0f1318));
        g.fillRoundedRectangle(area, 7.0f);
        g.setColour(juce::Colour(0xff313947));
        g.drawRoundedRectangle(area, 7.0f, 1.0f);

        const bool loopRow2 = (cachedFxLoopMode == 1);
        g.setColour(loopRow2 ? juce::Colour(0xffffcf78) : juce::Colour(0xffa4b0c0));
        g.setFont(juce::Font(juce::FontOptions(9.6f).withStyle("Bold")));
        g.drawText(loopRow2 ? "SIGNAL PATH: FX LOOP ROW 2 (4-CABLE SEND/RETURN)"
                            : "SIGNAL PATH: FX LOOP OFF (ALL 8 SLOTS IN FRONT)",
                   static_cast<int>(area.getX()) + 8,
                   static_cast<int>(area.getY()) + 5,
                   static_cast<int>(area.getWidth()) - 16,
                   13,
                   juce::Justification::centredLeft,
                   false);

        struct Node
        {
            const char* label;
            bool active;
            juce::Colour col;
        };

        const std::array<Node, 5> nodes = loopRow2
            ? std::array<Node, 5> {{
                  { "ROW 1 (1-4)", true,             juce::Colour(0xff2c5d8f) },
                  { "PREAMP",      cachedAmpEnabled, juce::Colour(0xff8c331e) },
                  { "ROW 2 (LOOP)",true,             juce::Colour(0xff7a5216) },
                  { "POWER AMP",   cachedAmpEnabled, juce::Colour(0xff8c331e) },
                  { "CAB IR",      cachedCabEnabled, juce::Colour(0xff1e5c45) }
              }}
            : std::array<Node, 5> {{
                  { "ROW 1 (1-4)", true,             juce::Colour(0xff2c5d8f) },
                  { "ROW 2 (5-8)", true,             juce::Colour(0xff2c5d8f) },
                  { "PREAMP",      cachedAmpEnabled, juce::Colour(0xff8c331e) },
                  { "POWER AMP",   cachedAmpEnabled, juce::Colour(0xff8c331e) },
                  { "CAB IR",      cachedCabEnabled, juce::Colour(0xff1e5c45) }
              }};

        const float startX = area.getX() + 7.0f;
        const float boxY   = area.getY() + 24.0f;
        const float boxW   = 46.5f;
        const float boxH   = 32.0f;
        const float stepX  = 53.5f;

        g.setFont(juce::Font(juce::FontOptions(8.4f).withStyle("Bold")));
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            const float bx = startX + static_cast<float>(i) * stepX;
            const juce::Rectangle<float> br(bx, boxY, boxW, boxH);
            const auto& nd = nodes[i];

            g.setColour(nd.active ? nd.col : juce::Colour(0xff1c2028));
            g.fillRoundedRectangle(br, 4.5f);
            g.setColour(nd.active ? nd.col.brighter(0.45f) : juce::Colour(0xff38404d));
            g.drawRoundedRectangle(br, 4.5f, 1.0f);

            g.setColour(nd.active ? juce::Colours::white : juce::Colour(0xff6d7785));
            g.drawFittedText(nd.label, br.reduced(2.0f).toNearestInt(), juce::Justification::centred, 2, 0.82f);

            if (i + 1 < nodes.size())
            {
                g.setColour(juce::Colour(0xff8694a8));
                const float ax = br.getRight() + 1.2f;
                const float ay = br.getCentreY();
                g.drawLine(ax, ay, ax + 4.2f, ay, 1.4f);
            }
        }

        g.setColour(juce::Colour(0xff8490a0));
        g.setFont(juce::Font(juce::FontOptions(8.8f)));
        g.drawText(loopRow2 ? "Row 2 pedals sit between Preamp Send and Power Amp Return"
                            : "All 8 pedal slots feed the Amplifier Input in series",
                   static_cast<int>(area.getX()) + 8,
                   static_cast<int>(area.getBottom()) - 17,
                   static_cast<int>(area.getWidth()) - 16,
                   13,
                   juce::Justification::centredLeft,
                   false);
    }

    void buildCaches()
    {
        katanaComboCache    = renderKatanaArtistGen3Image();
        jc120HeadCache      = renderJC120HeadImage();
        ac22lxHeadCache     = renderAC22LXHeadImage();
        singerProHeadCache  = renderSingerProHeadImage();
        katanaBassHeadCache = renderKatanaBassHeadImage();
    }

    static juce::Image renderKatanaArtistGen3Image()
    {
        // Local coords inside (12, 32, 956, 604) -> offset by (-12, -32) from component coords
        constexpr int w       = 956;
        constexpr int h       = 604;
        constexpr float scale = 2.0f;
        constexpr float ox    = -12.0f;
        constexpr float oy    = -32.0f;

        juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));

        // 0. Top Black Leather Strap Handle + Chrome End Brackets
        {
            const juce::Rectangle<float> strap(416.0f + ox, 32.0f + oy, 148.0f, 10.0f);
            g.setColour(juce::Colour(0xff14161a));
            g.fillRoundedRectangle(strap, 4.0f);
            g.setColour(juce::Colour(0xff383e48));
            g.drawRoundedRectangle(strap, 4.0f, 1.0f);

            for (float hx : { 398.0f + ox, 558.0f + ox })
            {
                const juce::Rectangle<float> cap(hx, 34.0f + oy, 22.0f, 8.0f);
                juce::ColourGradient cg(juce::Colour(0xffe0e6f0), hx, cap.getY(),
                                        juce::Colour(0xff6b7380), hx, cap.getBottom(), false);
                g.setGradientFill(cg);
                g.fillRoundedRectangle(cap, 2.5f);
            }
        }

        // 1. Outer Black Granulated Tolex Cabinet Frame
        const juce::Rectangle<float> cab(0.0f, 6.0f, static_cast<float>(w), static_cast<float>(h) - 6.0f);
        juce::ColourGradient tolexG(
            juce::Colour(0xff1c1f24), cab.getX(), cab.getY(),
            juce::Colour(0xff0d0f12), cab.getX(), cab.getBottom(), false);
        g.setGradientFill(tolexG);
        g.fillRoundedRectangle(cab, 14.0f);

        // Subtle leather pebble grain on tolex frame
        std::uint32_t rng = 0x24681357u;
        for (int py = 8; py < h - 4; py += 3)
        {
            for (int px = 4; px < w - 4; px += 3)
            {
                rng = rng * 1664525u + 1013904223u;
                const auto v = static_cast<juce::uint8>((rng >> 24) & 0xFFu);
                g.setColour(juce::Colour(v, v, v).withAlpha(0.025f));
                g.fillRect(px, py, 2, 2);
            }
        }

        g.setColour(juce::Colour(0xff383f4b));
        g.drawRoundedRectangle(cab.reduced(0.8f), 14.0f, 1.5f);

        // 4 Rounded Black Metal Corner Protectors with rivets
        auto drawCornerProtector = [&](float cx, float cy, bool left, bool top)
        {
            const juce::Rectangle<float> cr(cx, cy, 26.0f, 26.0f);
            g.setColour(juce::Colour(0xff101215));
            g.fillRoundedRectangle(cr, 8.0f);
            g.setColour(juce::Colour(0xff353b45));
            g.drawRoundedRectangle(cr, 8.0f, 1.2f);
            const float sx = left ? (cx + 8.0f) : (cx + 18.0f);
            const float sy = top  ? (cy + 8.0f) : (cy + 18.0f);
            g.setColour(juce::Colour(0xff232830));
            g.fillEllipse(sx - 2.5f, sy - 2.5f, 5.0f, 5.0f);
        };
        drawCornerProtector(0.0f, 6.0f, true, true);
        drawCornerProtector(static_cast<float>(w) - 26.0f, 6.0f, false, true);
        drawCornerProtector(0.0f, static_cast<float>(h) - 26.0f, true, false);
        drawCornerProtector(static_cast<float>(w) - 26.0f, static_cast<float>(h) - 26.0f, false, false);

        // 2. Full-Width Recessed Front Control Faceplate (component x=24..956, y=46..204)
        const juce::Rectangle<float> plate(24.0f + ox, 46.0f + oy, 932.0f, 158.0f);
        juce::ColourGradient plateG(
            juce::Colour(0xff1d2026), plate.getX(), plate.getY(),
            juce::Colour(0xff131519), plate.getX(), plate.getBottom(), false);
        g.setGradientFill(plateG);
        g.fillRoundedRectangle(plate, 5.0f);
        g.setColour(juce::Colour(0xff08090b));
        g.drawRoundedRectangle(plate, 5.0f, 1.6f);
        g.setColour(juce::Colour(0x26ffffff));
        g.drawHorizontalLine(static_cast<int>(plate.getY() + 1.0f), plate.getX() + 4.0f, plate.getRight() - 4.0f);

        const juce::Colour ink(0xffe9ecef);
        const juce::Colour lineCol(0xff9ea6ae);

        // Vertical section divider lines across front faceplate
        for (float dx : { 96.0f, 266.0f, 412.0f, 567.0f, 719.0f, 775.0f, 833.0f, 895.0f })
        {
            g.setColour(lineCol.withAlpha(0.65f));
            g.drawVerticalLine(juce::roundToInt(dx + ox), plate.getY() + 8.0f, plate.getBottom() - 8.0f);
        }

        // --- Section 1: 刀 KATANA ARTIST + Chrome INPUT Jack ---
        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
        g.drawText(juce::String::fromUTF8("\xe5\x88\x80"),
                   static_cast<int>(26.0f + ox), static_cast<int>(52.0f + oy), 22, 18,
                   juce::Justification::centred, false);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawFittedText("KATANA", static_cast<int>(45.0f + ox), static_cast<int>(53.0f + oy), 48, 16,
                         juce::Justification::centredLeft, 1, 0.82f);

        const juce::Rectangle<float> artistBox(30.0f + ox, 72.0f + oy, 60.0f, 13.0f);
        g.fillRoundedRectangle(artistBox, 1.5f);
        g.setColour(juce::Colour(0xff14161a));
        g.setFont(juce::Font(juce::FontOptions(8.8f).withStyle("Bold")));
        g.drawText("A R T I S T", artistBox.toNearestInt(), juce::Justification::centred, false);

        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions(8.2f).withStyle("Bold")));
        g.drawText("INPUT", static_cast<int>(36.0f + ox), static_cast<int>(110.0f + oy), 48, 11,
                   juce::Justification::centred, false);

        // Chrome hex 1/4" INPUT jack socket at (60, 150)
        {
            const float jx = 60.0f + ox;
            const float jy = 152.0f + oy;
            g.setColour(juce::Colour(0x88000000));
            g.fillEllipse(jx - 16.0f, jy - 16.0f + 2.0f, 32.0f, 32.0f);

            juce::ColourGradient washerG(juce::Colour(0xffe5ebf3), jx - 15.0f, jy - 15.0f,
                                         juce::Colour(0xff6b7482), jx + 15.0f, jy + 15.0f, false);
            g.setGradientFill(washerG);
            g.fillEllipse(jx - 15.0f, jy - 15.0f, 30.0f, 30.0f);
            g.setColour(juce::Colour(0xff232830));
            g.drawEllipse(jx - 15.0f, jy - 15.0f, 30.0f, 30.0f, 1.0f);

            juce::Path hex;
            for (int k = 0; k < 6; ++k)
            {
                const float a  = static_cast<float>(k) * (std::numbers::pi_v<float> / 3.0f);
                const float px = jx + 11.5f * std::cos(a);
                const float py = jy + 11.5f * std::sin(a);
                if (k == 0)
                    hex.startNewSubPath(px, py);
                else
                    hex.lineTo(px, py);
            }
            hex.closeSubPath();
            g.setColour(juce::Colour(0xffb8c2d0));
            g.fillPath(hex);
            g.setColour(juce::Colour(0xff38404d));
            g.strokePath(hex, juce::PathStrokeType(1.1f));

            g.setColour(juce::Colour(0xff080a0d));
            g.fillEllipse(jx - 6.2f, jy - 6.2f, 12.4f, 12.4f);
            g.setColour(juce::Colour(0xffcfd7e3));
            g.drawEllipse(jx - 7.0f, jy - 7.0f, 14.0f, 14.0f, 1.2f);
        }

        // Helper for top control captions & bottom section titles
        auto drawSmallLabel = [&](const char* txt, float cx, float y, float wBox = 56.0f)
        {
            g.setColour(ink);
            g.setFont(juce::Font(juce::FontOptions(7.8f).withStyle("Bold")));
            g.drawFittedText(txt, juce::roundToInt(cx - wBox * 0.5f + ox), juce::roundToInt(y + oy),
                             juce::roundToInt(wBox), 10, juce::Justification::centred, 1, 0.78f);
        };

        auto drawSectionFooter = [&](const char* title, float x0, float x1)
        {
            const float y = 190.0f + oy;
            g.setColour(ink);
            g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
            const float tw = static_cast<float>(juce::String(title).length()) * 5.6f + 10.0f;
            const float cx = 0.5f * (x0 + x1) + ox;
            g.drawText(title, juce::roundToInt(cx - tw * 0.5f), juce::roundToInt(y - 5.0f),
                       juce::roundToInt(tw), 11, juce::Justification::centred, false);

            g.setColour(lineCol.withAlpha(0.75f));
            if (cx - tw * 0.5f > x0 + ox + 6.0f)
                g.drawLine(x0 + ox + 4.0f, y, cx - tw * 0.5f - 2.0f, y, 0.9f);
            if (cx + tw * 0.5f < x1 + ox - 6.0f)
                g.drawLine(cx + tw * 0.5f + 2.0f, y, x1 + ox - 4.0f, y, 0.9f);
        };

        // --- Section 2: AMPLIFIER ---
        drawSmallLabel("VARIATION", 122.0f, 58.0f);
        drawSmallLabel("AMP TYPE",  142.0f, 104.0f);
        drawSmallLabel("GAIN",      187.0f, 104.0f);
        drawSmallLabel("BLOOM",     238.0f, 58.0f);
        drawSmallLabel("VOLUME",    237.0f, 104.0f);

        // AMP TYPE radial markings (ACOUSTIC, CLEAN, PUSHED, CRUNCH, LEAD, BROWN)
        g.setColour(ink.withAlpha(0.85f));
        g.setFont(juce::Font(juce::FontOptions(5.8f).withStyle("Bold")));
        g.drawFittedText("ACOUSTIC", static_cast<int>(98.0f + ox),  static_cast<int>(113.0f + oy), 36, 8, juce::Justification::centredLeft,  1, 0.72f);
        g.drawFittedText("CLEAN",    static_cast<int>(97.0f + ox),  static_cast<int>(125.0f + oy), 25, 8, juce::Justification::centredRight, 1, 0.72f);
        g.drawFittedText("PUSHED",   static_cast<int>(97.0f + ox),  static_cast<int>(137.0f + oy), 25, 8, juce::Justification::centredRight, 1, 0.72f);
        g.drawFittedText("CRUNCH",   static_cast<int>(97.0f + ox),  static_cast<int>(149.0f + oy), 25, 8, juce::Justification::centredRight, 1, 0.72f);
        g.drawFittedText("LEAD",     static_cast<int>(99.0f + ox),  static_cast<int>(161.0f + oy), 25, 8, juce::Justification::centredRight, 1, 0.72f);
        g.drawFittedText("BROWN",    static_cast<int>(128.0f + ox), static_cast<int>(165.0f + oy), 28, 8, juce::Justification::centred,      1, 0.72f);
        drawSectionFooter("AMPLIFIER", 98.0f, 265.0f);

        // --- Section 3: EQUALIZER ---
        drawSmallLabel("CONTOUR", 340.0f, 58.0f);
        drawSmallLabel("BASS",    294.0f, 104.0f, 44.0f);
        drawSmallLabel("MIDDLE",  340.0f, 104.0f, 44.0f);
        drawSmallLabel("TREBLE",  386.0f, 104.0f, 44.0f);
        drawSectionFooter("EQUALIZER", 268.0f, 411.0f);

        // --- Section 4: EFFECTS ---
        drawSmallLabel("BOOSTER", 428.0f, 58.0f, 34.0f);
        drawSmallLabel("MOD",     456.0f, 58.0f, 26.0f);
        drawSmallLabel("FX",      481.0f, 58.0f, 22.0f);
        drawSmallLabel("DELAY",   507.0f, 58.0f, 30.0f);
        drawSmallLabel("REVERB",  544.0f, 58.0f, 36.0f);
        drawSmallLabel("BOOSTER/MOD", 442.0f, 169.0f, 52.0f);
        drawSmallLabel("FX/DELAY",    494.0f, 169.0f, 46.0f);
        drawSmallLabel("TAP",         518.0f, 156.0f, 24.0f);
        drawSmallLabel("REVERB",      544.0f, 169.0f, 40.0f);
        drawSectionFooter("EFFECTS", 414.0f, 566.0f);

        // --- Section 5: TONE SETTING (Top) + RESONANCE / PRESENCE / MASTER (Bottom) ---
        drawSectionFooter("TONE SETTING", 570.0f, 717.0f); // Wait: draw TONE SETTING header at top!
        // Overwrite footer for Section 5 and draw TONE SETTING bracket at top (y=53)
        g.setColour(juce::Colour(0xff171a1f));
        g.fillRect(static_cast<int>(569.0f + ox), static_cast<int>(184.0f + oy), 148, 14);

        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions(7.6f).withStyle("Bold")));
        g.drawText("TONE SETTING", static_cast<int>(606.0f + ox), static_cast<int>(50.0f + oy), 76, 9,
                   juce::Justification::centred, false);
        g.setColour(lineCol.withAlpha(0.75f));
        g.drawLine(572.0f + ox, 54.5f + oy, 606.0f + ox, 54.5f + oy, 0.9f);
        g.drawLine(682.0f + ox, 54.5f + oy, 715.0f + ox, 54.5f + oy, 0.9f);

        static constexpr const char* kToneNames[6] = { "BANK", "CH1", "CH2", "CH3", "CH4", "PANEL" };
        for (int t = 0; t < 6; ++t)
        {
            const float bx = 571.0f + static_cast<float>(t) * 24.5f + ox;
            const juce::Rectangle<float> lblBox(bx, 62.0f + oy, 21.5f, 11.5f);
            if (t >= 1)
            {
                g.setColour(ink);
                g.fillRoundedRectangle(lblBox, 1.5f);
                g.setColour(juce::Colour(0xff13161b));
            }
            else
            {
                g.setColour(ink);
            }
            g.setFont(juce::Font(juce::FontOptions(6.8f).withStyle("Bold")));
            g.drawFittedText(kToneNames[t], lblBox.toNearestInt(), juce::Justification::centred, 1, 0.75f);
        }

        drawSmallLabel("RESONANCE", 593.0f, 108.0f, 48.0f);
        drawSmallLabel("PRESENCE",  643.0f, 108.0f, 48.0f);
        drawSmallLabel("MASTER",    693.0f, 108.0f, 44.0f);

        // --- Section 6: SOLO ---
        drawSmallLabel("SOLO",        747.0f, 58.0f, 36.0f);
        drawSmallLabel("TAP",         752.0f, 101.0f, 22.0f);
        drawSmallLabel("DELAY/LEVEL", 747.0f, 169.0f, 54.0f);
        drawSectionFooter("SOLO", 720.0f, 774.0f);

        // --- Section 7: LINE OUT & AIR FEEL ---
        drawSmallLabel("LINE OUT", 804.0f, 58.0f, 48.0f);
        drawSmallLabel("AIR FEEL", 804.0f, 108.0f, 48.0f);
        g.setFont(juce::Font(juce::FontOptions(6.0f).withStyle("Bold")));
        g.drawText("CUSTOM", static_cast<int>(776.0f + ox), static_cast<int>(166.0f + oy), 26, 8, juce::Justification::centredLeft, false);
        g.drawText("REC",    static_cast<int>(777.0f + ox), static_cast<int>(120.0f + oy), 20, 8, juce::Justification::centredLeft, false);
        g.drawText("BLEND",  static_cast<int>(810.0f + ox), static_cast<int>(120.0f + oy), 24, 8, juce::Justification::centredRight, false);
        g.drawText("LIVE",   static_cast<int>(812.0f + ox), static_cast<int>(166.0f + oy), 22, 8, juce::Justification::centredRight, false);
        drawSectionFooter("LINE OUT", 776.0f, 832.0f);

        // --- Section 8: GLOBAL EQ & POWER CONTROL ---
        drawSmallLabel("GLOBAL EQ",     864.0f, 58.0f, 54.0f);
        drawSmallLabel("POWER CONTROL", 864.0f, 108.0f, 58.0f);
        g.setFont(juce::Font(juce::FontOptions(6.0f).withStyle("Bold")));
        g.drawText("STANDBY", static_cast<int>(835.0f + ox), static_cast<int>(168.0f + oy), 30, 8, juce::Justification::centredLeft, false);
        g.drawText("0.5W",    static_cast<int>(835.0f + ox), static_cast<int>(120.0f + oy), 22, 8, juce::Justification::centredLeft, false);
        g.drawText("HALF",    static_cast<int>(870.0f + ox), static_cast<int>(120.0f + oy), 24, 8, juce::Justification::centredRight, false);
        g.drawText("MAX",     static_cast<int>(872.0f + ox), static_cast<int>(168.0f + oy), 22, 8, juce::Justification::centredRight, false);

        // --- Section 9: CAB RESONANCE & POWER ---
        drawSmallLabel("CAB",       924.0f, 54.0f, 46.0f);
        drawSmallLabel("RESONANCE", 924.0f, 62.0f, 50.0f);
        g.setFont(juce::Font(juce::FontOptions(6.4f).withStyle("Bold")));
        g.drawText("VINTAGE", static_cast<int>(909.0f + ox), static_cast<int>(76.0f + oy),  38, 9, juce::Justification::centredLeft, false);
        g.drawText("MODERN",  static_cast<int>(909.0f + ox), static_cast<int>(87.5f + oy), 38, 9, juce::Justification::centredLeft, false);
        g.drawText("DEEP",    static_cast<int>(909.0f + ox), static_cast<int>(99.0f + oy), 38, 9, juce::Justification::centredLeft, false);
        drawSmallLabel("POWER", 924.0f, 118.0f, 44.0f);

        // 3. Lower Orthophonic Woven Grille Cloth + Silver Piping + 4 Corner Screws + Center BOSS 刀 Crest
        const juce::Rectangle<float> grille(24.0f + ox, 212.0f + oy, 932.0f, 412.0f);
        juce::ColourGradient grilleBg(
            juce::Colour(0xff23272e), grille.getX(), grille.getY(),
            juce::Colour(0xff14171c), grille.getX(), grille.getBottom(), false);
        g.setGradientFill(grilleBg);
        g.fillRoundedRectangle(grille, 4.0f);

        // Cross-woven charcoal/silver cloth threads
        for (int gy = static_cast<int>(grille.getY()) + 4; gy < static_cast<int>(grille.getBottom()) - 4; gy += 3)
        {
            g.setColour(juce::Colour((gy % 6 == 0) ? 0x24ffffff : 0x33000000));
            g.drawHorizontalLine(gy, grille.getX() + 2.0f, grille.getRight() - 2.0f);
        }
        for (int gx = static_cast<int>(grille.getX()) + 3; gx < static_cast<int>(grille.getRight()) - 3; gx += 3)
        {
            g.setColour(juce::Colour((gx % 6 == 0) ? 0x1cffffff : 0x26000000));
            g.drawVerticalLine(gx, grille.getY() + 4.0f, grille.getBottom() - 4.0f);
        }

        // Top and bottom brushed silver/chrome horizontal trim strips
        for (float ty : { grille.getY(), grille.getBottom() - 3.5f })
        {
            juce::ColourGradient trimG(
                juce::Colour(0xffe2e8f2), grille.getX(), ty,
                juce::Colour(0xff7f8896), grille.getRight(), ty + 3.5f, false);
            trimG.addColour(0.5, juce::Colour(0xffc5cedb));
            g.setGradientFill(trimG);
            g.fillRect(grille.getX(), ty, grille.getWidth(), 3.5f);
        }

        // 4 Silver Corner Screws with Washers on the Grille Cloth
        for (auto pt : { juce::Point<float>(grille.getX() + 16.0f, grille.getY() + 16.0f),
                         juce::Point<float>(grille.getRight() - 16.0f, grille.getY() + 16.0f),
                         juce::Point<float>(grille.getX() + 16.0f, grille.getBottom() - 16.0f),
                         juce::Point<float>(grille.getRight() - 16.0f, grille.getBottom() - 16.0f) })
        {
            g.setColour(juce::Colour(0x88000000));
            g.fillEllipse(pt.x - 6.0f, pt.y - 6.0f + 1.5f, 12.0f, 12.0f);
            g.setColour(juce::Colour(0xffc9d2de));
            g.fillEllipse(pt.x - 5.5f, pt.y - 5.5f, 11.0f, 11.0f);
            g.setColour(juce::Colour(0xff2b313a));
            g.drawEllipse(pt.x - 5.5f, pt.y - 5.5f, 11.0f, 11.0f, 1.0f);
            g.drawLine(pt.x - 3.0f, pt.y, pt.x + 3.0f, pt.y, 1.2f);
            g.drawLine(pt.x, pt.y - 3.0f, pt.x, pt.y + 3.0f, 1.2f);
        }

        // Center Metallic BOSS Badge + 刀 Katana Artist Shield Emblem (y = 228..354)
        {
            const float cx = 490.0f + ox;
            const juce::Rectangle<float> bossPlate(cx - 72.0f, 228.0f + oy, 144.0f, 44.0f);
            g.setColour(juce::Colour(0xaa000000));
            g.fillRoundedRectangle(bossPlate.translated(0.0f, 2.5f), 5.0f);
            g.setColour(juce::Colour(0xff101318));
            g.fillRoundedRectangle(bossPlate, 5.0f);
            g.setColour(juce::Colour(0xffcfd7e3));
            g.drawRoundedRectangle(bossPlate, 5.0f, 1.6f);

            juce::ColourGradient bossTextG(
                juce::Colour(0xfff5f8fc), cx, bossPlate.getY() + 6.0f,
                juce::Colour(0xff8e98a8), cx, bossPlate.getBottom() - 6.0f, false);
            g.setGradientFill(bossTextG);
            g.setFont(juce::Font(juce::FontOptions(30.0f).withStyle("Bold")));
            g.drawText("BOSS", bossPlate.toNearestInt(), juce::Justification::centred, false);

            // Katana 刀 Hexagonal Shield Crest right below BOSS
            const float sy = 282.0f + oy;
            juce::Path shield;
            shield.startNewSubPath(cx - 32.0f, sy);
            shield.lineTo(cx + 32.0f, sy);
            shield.lineTo(cx + 38.0f, sy + 28.0f);
            shield.lineTo(cx,         sy + 64.0f);
            shield.lineTo(cx - 38.0f, sy + 28.0f);
            shield.closeSubPath();

            g.setColour(juce::Colour(0xaa000000));
            g.fillPath(shield, juce::AffineTransform::translation(0.0f, 2.5f));
            g.setColour(juce::Colour(0xff111419));
            g.fillPath(shield);
            g.setColour(juce::Colour(0xffd0d8e4));
            g.strokePath(shield, juce::PathStrokeType(2.0f));

            g.setColour(juce::Colour(0xfff0f4fa));
            g.setFont(juce::Font(juce::FontOptions(28.0f).withStyle("Bold")));
            g.drawText(juce::String::fromUTF8("\xe5\x88\x80"),
                       juce::roundToInt(cx - 26.0f), juce::roundToInt(sy + 4.0f), 52, 34,
                       juce::Justification::centred, false);

            g.setColour(juce::Colour(0xffb8c4d4));
            g.setFont(juce::Font(juce::FontOptions(7.5f).withStyle("Bold")));
            g.drawText("ARTIST", juce::roundToInt(cx - 24.0f), juce::roundToInt(sy + 38.0f), 48, 10,
                       juce::Justification::centred, false);
        }

        return img;
    }

    static juce::Image renderJC120HeadImage()
    {
        constexpr int w       = 952;
        constexpr int h       = 322;
        constexpr float scale = 2.0f;

        juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));

        const juce::Rectangle<float> outer(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        juce::ColourGradient tolexGrad(
            juce::Colour(0xff252930), outer.getX(), outer.getY(),
            juce::Colour(0xff0f1216), outer.getX(), outer.getBottom(), false);
        g.setGradientFill(tolexGrad);
        g.fillRoundedRectangle(outer, 14.0f);
        g.setColour(juce::Colour(0xff424a57));
        g.drawRoundedRectangle(outer.reduced(0.8f), 14.0f, 1.6f);

        const juce::Rectangle<float> grille(16.0f, 14.0f, static_cast<float>(w) - 32.0f, 76.0f);
        g.setColour(juce::Colour(0xff14171c));
        g.fillRoundedRectangle(grille, 6.0f);
        g.setColour(juce::Colour(0xffb8c2d0));
        g.drawRoundedRectangle(grille, 6.0f, 1.5f);

        const juce::Rectangle<float> badge(356.0f, 26.0f, 240.0f, 50.0f);
        g.setColour(juce::Colour(0xff14171c));
        g.fillRoundedRectangle(badge, 5.0f);
        g.setColour(juce::Colour(0xffc9d2de));
        g.drawRoundedRectangle(badge, 5.0f, 1.4f);

        g.setColour(juce::Colour(0xffff8a3d));
        g.setFont(juce::Font(juce::FontOptions(18.0f).withStyle("Bold")));
        g.drawText("Roland", badge.withTrimmedBottom(20.0f).toNearestInt(), juce::Justification::centred, false);
        g.setColour(juce::Colour(0xffe6edf7));
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("JAZZ CHORUS JC-120", badge.withTrimmedTop(24.0f).toNearestInt(), juce::Justification::centred, false);

        const juce::Rectangle<float> plate(16.0f, 98.0f, static_cast<float>(w) - 32.0f, 206.0f);
        juce::ColourGradient pg(
            juce::Colour(0xffd8dfe8), plate.getX(), plate.getY(),
            juce::Colour(0xff9da7b4), plate.getX(), plate.getBottom(), false);
        pg.addColour(0.5, juce::Colour(0xffc2cbd6));
        g.setGradientFill(pg);
        g.fillRoundedRectangle(plate, 8.0f);
        g.setColour(juce::Colour(0xff323944));
        g.drawRoundedRectangle(plate, 8.0f, 1.6f);

        return img;
    }

    static juce::Image renderAC22LXHeadImage()
    {
        constexpr int w       = 952;
        constexpr int h       = 322;
        constexpr float scale = 2.0f;

        juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));

        // Dark espresso-brown acoustic cabinet tolex with champagne gold trim
        const juce::Rectangle<float> outer(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        juce::ColourGradient tolexGrad(
            juce::Colour(0xff2c221b), outer.getX(), outer.getY(),
            juce::Colour(0xff140f0b), outer.getX(), outer.getBottom(), false);
        g.setGradientFill(tolexGrad);
        g.fillRoundedRectangle(outer, 14.0f);
        g.setColour(juce::Colour(0xff8e7043));
        g.drawRoundedRectangle(outer.reduced(0.8f), 14.0f, 1.8f);

        // Woven warm brown/gold acoustic grille cloth strip
        const juce::Rectangle<float> grille(16.0f, 14.0f, static_cast<float>(w) - 32.0f, 76.0f);
        juce::ColourGradient grG(
            juce::Colour(0xff231b15), grille.getX(), grille.getY(),
            juce::Colour(0xff16110d), grille.getX(), grille.getBottom(), false);
        g.setGradientFill(grG);
        g.fillRoundedRectangle(grille, 6.0f);
        for (int gx = 20; gx < w - 20; gx += 4)
        {
            g.setColour(juce::Colour((gx % 8 == 0) ? 0x22e8c980 : 0x28000000));
            g.drawVerticalLine(gx, grille.getY() + 2.0f, grille.getBottom() - 2.0f);
        }
        g.setColour(juce::Colour(0xffd4b26f));
        g.drawRoundedRectangle(grille, 6.0f, 1.5f);

        // Center BOSS AC-22LX Air Feel Champagne/Gold Badge
        const juce::Rectangle<float> badge(336.0f, 24.0f, 280.0f, 54.0f);
        g.setColour(juce::Colour(0xff17120e));
        g.fillRoundedRectangle(badge, 6.0f);
        g.setColour(juce::Colour(0xffe5c378));
        g.drawRoundedRectangle(badge, 6.0f, 1.6f);

        g.setColour(juce::Colour(0xfff4d998));
        g.setFont(juce::Font(juce::FontOptions(19.0f).withStyle("Bold")));
        g.drawText("BOSS   AC-22LX", badge.withTrimmedBottom(22.0f).toNearestInt(), juce::Justification::centred, false);
        g.setColour(juce::Colour(0xffcbb282));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("STEREO ACOUSTIC AMPLIFIER  \xe2\x80\xa2  AIR FEEL", badge.withTrimmedTop(26.0f).toNearestInt(),
                   juce::Justification::centred, false);

        // Recessed Dark Anodized Acoustic Control Plate with Champagne Gold Border & Divider
        const juce::Rectangle<float> plate(16.0f, 98.0f, static_cast<float>(w) - 32.0f, 206.0f);
        juce::ColourGradient pg(
            juce::Colour(0xff231d18), plate.getX(), plate.getY(),
            juce::Colour(0xff14110e), plate.getX(), plate.getBottom(), false);
        g.setGradientFill(pg);
        g.fillRoundedRectangle(plate, 8.0f);
        g.setColour(juce::Colour(0xffc8a662));
        g.drawRoundedRectangle(plate, 8.0f, 1.5f);

        g.setColour(juce::Colour(0x66c8a662));
        g.drawVerticalLine(502, plate.getY() + 14.0f, plate.getBottom() - 14.0f);
        g.drawVerticalLine(782, plate.getY() + 14.0f, plate.getBottom() - 14.0f);

        return img;
    }

    static juce::Image renderSingerProHeadImage()
    {
        constexpr int w       = 952;
        constexpr int h       = 322;
        constexpr float scale = 2.0f;

        juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));

        // Warm walnut/amber wood-framed acoustic stage combo enclosure
        const juce::Rectangle<float> outer(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        juce::ColourGradient woodGrad(
            juce::Colour(0xff4a2e1b), outer.getX(), outer.getY(),
            juce::Colour(0xff21130a), outer.getX(), outer.getBottom(), false);
        g.setGradientFill(woodGrad);
        g.fillRoundedRectangle(outer, 14.0f);
        g.setColour(juce::Colour(0xffb88346));
        g.drawRoundedRectangle(outer.reduced(0.8f), 14.0f, 1.8f);

        const juce::Rectangle<float> grille(16.0f, 14.0f, static_cast<float>(w) - 32.0f, 76.0f);
        g.setColour(juce::Colour(0xff161311));
        g.fillRoundedRectangle(grille, 6.0f);
        g.setColour(juce::Colour(0xffd9a45b));
        g.drawRoundedRectangle(grille, 6.0f, 1.5f);

        const juce::Rectangle<float> badge(326.0f, 24.0f, 300.0f, 54.0f);
        g.setColour(juce::Colour(0xff12100e));
        g.fillRoundedRectangle(badge, 6.0f);
        g.setColour(juce::Colour(0xffeab86a));
        g.drawRoundedRectangle(badge, 6.0f, 1.6f);

        g.setColour(juce::Colour(0xffffd48a));
        g.setFont(juce::Font(juce::FontOptions(18.0f).withStyle("Bold")));
        g.drawText("BOSS  Acoustic Singer", badge.withTrimmedBottom(22.0f).toNearestInt(), juce::Justification::centred, false);
        g.setColour(juce::Colour(0xffd8be8e));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("BI-AMP ACOUSTIC STAGE AMPLIFIER  \xe2\x80\xa2  PRO", badge.withTrimmedTop(26.0f).toNearestInt(),
                   juce::Justification::centred, false);

        const juce::Rectangle<float> plate(16.0f, 98.0f, static_cast<float>(w) - 32.0f, 206.0f);
        juce::ColourGradient pg(
            juce::Colour(0xff1d1a18), plate.getX(), plate.getY(),
            juce::Colour(0xff12100e), plate.getX(), plate.getBottom(), false);
        g.setGradientFill(pg);
        g.fillRoundedRectangle(plate, 8.0f);
        g.setColour(juce::Colour(0xffc99650));
        g.drawRoundedRectangle(plate, 8.0f, 1.5f);

        g.setColour(juce::Colour(0x66c99650));
        g.drawVerticalLine(152, plate.getY() + 14.0f, plate.getBottom() - 14.0f);
        g.drawVerticalLine(622, plate.getY() + 14.0f, plate.getBottom() - 14.0f);
        g.drawVerticalLine(768, plate.getY() + 14.0f, plate.getBottom() - 14.0f);

        return img;
    }

    static juce::Image renderKatanaBassHeadImage()
    {
        constexpr int w       = 952;
        constexpr int h       = 322;
        constexpr float scale = 2.0f;

        juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));

        // Dark graphite / black bass cabinet enclosure with brushed silver trim
        const juce::Rectangle<float> outer(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
        juce::ColourGradient cabGrad(
            juce::Colour(0xff232830), outer.getX(), outer.getY(),
            juce::Colour(0xff0f1216), outer.getX(), outer.getBottom(), false);
        g.setGradientFill(cabGrad);
        g.fillRoundedRectangle(outer, 14.0f);
        g.setColour(juce::Colour(0xff7d8a9c));
        g.drawRoundedRectangle(outer.reduced(0.8f), 14.0f, 1.8f);

        // Dark silver-weave bass grille strip
        const juce::Rectangle<float> grille(16.0f, 14.0f, static_cast<float>(w) - 32.0f, 76.0f);
        g.setColour(juce::Colour(0xff12151a));
        g.fillRoundedRectangle(grille, 6.0f);
        for (int gx = 20; gx < w - 20; gx += 4)
        {
            g.setColour(juce::Colour((gx % 8 == 0) ? 0x22a8b8cc : 0x28000000));
            g.drawVerticalLine(gx, grille.getY() + 2.0f, grille.getBottom() - 2.0f);
        }
        g.setColour(juce::Colour(0xff9aa8bc));
        g.drawRoundedRectangle(grille, 6.0f, 1.5f);

        // Center BOSS KATANA-BASS Silver/Emerald Badge
        const juce::Rectangle<float> badge(326.0f, 24.0f, 300.0f, 54.0f);
        g.setColour(juce::Colour(0xff101318));
        g.fillRoundedRectangle(badge, 6.0f);
        g.setColour(juce::Colour(0xffc8d4e3));
        g.drawRoundedRectangle(badge, 6.0f, 1.6f);

        g.setColour(juce::Colour(0xffeaf1fa));
        g.setFont(juce::Font(juce::FontOptions(18.5f).withStyle("Bold")));
        g.drawText(juce::String::fromUTF8("\xe5\x88\x80  KATANA-BASS"), badge.withTrimmedBottom(22.0f).toNearestInt(),
                   juce::Justification::centred, false);
        g.setColour(juce::Colour(0xff6ce0a6));
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawText("160W CLASS-AB BASS AMPLIFIER  \xe2\x80\xa2  4-BAND EQ & BLEND", badge.withTrimmedTop(26.0f).toNearestInt(),
                   juce::Justification::centred, false);

        // Recessed Dark Graphite / Silver Anodized Control Plate
        const juce::Rectangle<float> plate(16.0f, 98.0f, static_cast<float>(w) - 32.0f, 206.0f);
        juce::ColourGradient pg(
            juce::Colour(0xff1c2128), plate.getX(), plate.getY(),
            juce::Colour(0xff101318), plate.getX(), plate.getBottom(), false);
        g.setGradientFill(pg);
        g.fillRoundedRectangle(plate, 8.0f);
        g.setColour(juce::Colour(0xff8e9bad));
        g.drawRoundedRectangle(plate, 8.0f, 1.5f);

        g.setColour(juce::Colour(0x558e9bad));
        g.drawVerticalLine(242, plate.getY() + 14.0f, plate.getBottom() - 14.0f);
        g.drawVerticalLine(438, plate.getY() + 14.0f, plate.getBottom() - 14.0f);
        g.drawVerticalLine(812, plate.getY() + 14.0f, plate.getBottom() - 14.0f);

        return img;
    }

    BossBD2SimAudioProcessor& audioProcessor;
    BD2LookAndFeel& lookAndFeel;
    KatanaKnobLookAndFeel katanaLaf;

    juce::TextButton katanaModelBtn     { "KATANA GEN 3" };
    juce::TextButton jc120ModelBtn      { "JC-120" };
    juce::TextButton ac22lxModelBtn     { "AC-22LX" };
    juce::TextButton singerProModelBtn  { "SINGER PRO" };
    juce::TextButton katanaBassModelBtn { "KATANA-BASS" };
    juce::TextButton ampEnableBtn       { "AMP: ON" };
    juce::TextButton brightBtn          { "BRIGHT: OFF" };

    juce::Slider ampTypeSlider;
    juce::Slider gainSlider;
    juce::Slider volumeSlider;
    juce::Slider bassSlider;
    juce::Slider midSlider;
    juce::Slider trebleSlider;
    juce::Slider reverbKnobSlider;
    juce::Slider resonanceSlider;
    juce::Slider presenceSlider;
    juce::Slider masterSlider;
    juce::Slider airFeelSlider;
    juce::Slider powerCtrlSlider;
    juce::Slider acResonanceSlider;
    juce::Slider antiFeedbackSlider;
    juce::Slider bassBlendSlider;
    juce::Slider bassHiMidSlider;

    KatanaConcentricKnob boosterModKnob;
    KatanaConcentricKnob fxDelayKnob;
    KatanaConcentricKnob soloConcentricKnob;

    juce::Slider lowCutSlider;
    juce::Slider highCutSlider;
    juce::TextButton cabEnableBtn { "CAB: OFF" };
    juce::TextButton fxLoopBtn    { "FX LOOP: OFF" };
    juce::TextButton loadIrBtn    { "Load .wav" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ampEnableAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> brightAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ampTypeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> trebleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbKnobAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> resonanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> presenceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> airFeelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> powerCtrlAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> acResonanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> antiFeedbackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bassBlendAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bassHiMidAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highCutAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cabEnableAttachment;

    std::unique_ptr<juce::FileChooser> irChooser;

    juce::Image katanaComboCache;
    juce::Image jc120HeadCache;
    juce::Image ac22lxHeadCache;
    juce::Image singerProHeadCache;
    juce::Image katanaBassHeadCache;

    bool cachedAmpEnabled   = false;
    int cachedAmpModel      = -1;
    int cachedVoicing       = 0;
    bool cachedVariation    = false;
    bool cachedBloom        = false;
    bool cachedBright       = false;
    int cachedContour       = 0;
    int cachedPowerControl  = 3;
    int cachedCabResonance  = 0;
    bool cachedBoosterOn    = false;
    bool cachedModOn        = false;
    bool cachedFxOn         = false;
    bool cachedDelayOn      = false;
    bool cachedReverbOn     = false;
    bool cachedSoloOn       = false;
    bool cachedLineOutOn    = false;
    int cachedAirFeel       = 1;
    bool cachedGlobalEqOn   = false;
    int cachedToneSetting   = 0;
    int cachedAcAirFeel     = 1;
    float cachedAcResonance = 0.50f;
    float cachedAntiFeedback = 0.00f;
    int cachedBassType      = 1;
    int cachedBassShape     = 0;
    float cachedBassBlend   = 0.25f;
    float cachedBassHiMid   = 0.50f;
    bool cachedCabEnabled   = false;
    int cachedCabModel      = -1;
    int cachedFxLoopMode    = -1;
    float cachedLowCutHz    = 80.0f;
    float cachedHighCutHz   = 11000.0f;
    double lastFxTapMs      = 0.0;
    double lastSoloTapMs    = 0.0;
    juce::String cachedIrName;
    juce::String liveReadoutText;
};

} // namespace BossBD2Sim::UI
