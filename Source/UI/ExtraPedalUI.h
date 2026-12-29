#pragma once

#include "../DSP/BossRC5.h"
#include "../DSP/ExtraPedalSpecs.h"
#include "BD2LookAndFeel.h"
#include "FootswitchButton.h"
#include "JLogo.h"
#include "PtBR.h"

#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>
#include <numbers>
#include <vector>

/**
 * Screen side of the table-driven pedals (DSP/ExtraPedalSpecs.h): every control of one pedal lives in
 * an ExtraPedalView that covers the pedal's artwork. Coordinates are the artwork's 440 x 764 pixels.
 */
namespace BossBD2Sim::UI
{

inline constexpr float kArtTop = 22.0f; // offset between the spec's y and the artwork

/** Value as shown to the person, or empty when the plain 0..10 scale is the right one. */
inline juce::String extraValueText(const juce::String& paramId, float v)
{
    const auto* q = BossBD2Sim::findExtraParam(paramId.toRawUTF8());
    if (q == nullptr)
        return {};
    const juce::String unit(q->unit);
    auto hz = [](double f) { return f >= 1000.0 ? juce::String(f / 1000.0, 1).replaceCharacter('.', ',') + " kHz" : juce::String(juce::roundToInt(f)) + " Hz"; };
    if (q->kind == ExtraParamKind::Treadle)
        return juce::String(juce::roundToInt(v * 100.0f)) + "%";
    if (unit == "ST")
        return juce::roundToInt(v) == 0 ? juce::String("0") : (v > 0.0f ? "+" : "") + juce::String(juce::roundToInt(v)) + (std::abs(juce::roundToInt(v)) == 1 ? " semitom" : " semitons");
    if (unit == "cent")
        return juce::String(juce::roundToInt(v)) + " cents";
    if (unit == "BPM")
        return juce::String(juce::roundToInt(v)) + " BPM";
    if (unit == "notch")
        return v < 0.005f ? juce::String("desligado") : hz(70.0 * std::pow(500.0 / 70.0, static_cast<double>(v)));
    if (unit == "midhz")
        return hz(240.0 * std::pow(26.25, static_cast<double>(v)));
    return {};
}

/** Mirror-chrome control plate of the X series. */
inline void drawChromePlate(juce::Graphics& g, juce::Rectangle<float> r, float corner = 8.0f)
{
    juce::Graphics::ScopedSaveState ss(g);
    juce::Path plate;
    plate.addRoundedRectangle(r, corner);
    juce::ColourGradient base(juce::Colour(0xfffbfcfd), r.getX(), r.getY(), juce::Colour(0xffb9bfc6), r.getX(), r.getBottom(), false);
    base.addColour(0.12, juce::Colour(0xffe3e7eb));
    base.addColour(0.30, juce::Colour(0xfff4f6f8));
    base.addColour(0.52, juce::Colour(0xffc3c9cf));
    base.addColour(0.60, juce::Colour(0xffa9b0b8));
    base.addColour(0.64, juce::Colour(0xffe9ecef));
    base.addColour(0.84, juce::Colour(0xffd3d8dd));
    g.setGradientFill(base);
    g.fillPath(plate);
    g.saveState();
    g.reduceClipRegion(plate);
    // Slanted reflections, as on a polished plate under stage light
    struct Streak { float x, w, a; };
    for (const Streak s : { Streak { 0.06f, 0.16f, 0.55f }, Streak { 0.26f, 0.04f, 0.45f }, Streak { 0.62f, 0.22f, 0.42f }, Streak { 0.90f, 0.03f, 0.5f } })
    {
        const float x = r.getX() + s.x * r.getWidth(), w = s.w * r.getWidth(), lean = r.getHeight() * 0.42f;
        juce::Path p;
        p.addQuadrilateral(x + lean, r.getY(), x + w + lean, r.getY(), x + w, r.getBottom(), x, r.getBottom());
        juce::ColourGradient sheen(juce::Colours::white.withAlpha(0.0f), x, 0.0f, juce::Colours::white.withAlpha(0.0f), x + w + lean, 0.0f, false);
        sheen.addColour(0.5, juce::Colours::white.withAlpha(s.a));
        g.setGradientFill(sheen);
        g.fillPath(p);
    }
    g.restoreState();
    g.setColour(juce::Colour(0xff6d747c));
    g.drawRoundedRectangle(r.reduced(0.5f), corner, 1.2f);
    g.setColour(juce::Colour(0xd0ffffff));
    g.drawRoundedRectangle(r.reduced(2.0f), corner - 1.5f, 1.0f);
}

/** Expression pedal seen from above; pos 0 = heel down, 1 = toe down. */
inline void drawTreadle(juce::Graphics& g, juce::Rectangle<float> r, float pos)
{
    const float u = r.getWidth() / 292.0f;
    g.setColour(juce::Colour(0xff0c0d0f));
    g.fillRoundedRectangle(r, 9.0f * u);

    // The end that is down looks a little smaller and darker.
    const auto body  = r.reduced(9.0f * u, 7.0f * u);
    const float toe  = pos * 15.0f * u, heel = (1.0f - pos) * 15.0f * u;
    const float top  = body.getY() + pos * 7.0f * u, bot = body.getBottom() - (1.0f - pos) * 7.0f * u;
    juce::Path plate;
    plate.startNewSubPath(body.getX() + toe, top);
    plate.lineTo(body.getRight() - toe, top);
    plate.lineTo(body.getRight() - heel, bot);
    plate.lineTo(body.getX() + heel, bot);
    plate.closeSubPath();
    const auto rounded = plate.createPathWithRoundedCorners(9.0f * u);
    const auto lit = juce::Colour(0xff5b5e64), dark = juce::Colour(0xff2b2d31);
    g.setGradientFill(juce::ColourGradient(lit.interpolatedWith(dark, pos), 0.0f, top, dark.interpolatedWith(lit, pos), 0.0f, bot, false));
    g.fillPath(rounded);
    g.setColour(juce::Colour(0x38ffffff));
    g.strokePath(rounded, juce::PathStrokeType(1.0f * u));

    constexpr int kRidges = 11;
    for (int i = 1; i < kRidges; ++i)
    {
        const float t     = static_cast<float>(i) / kRidges;
        const float y     = top + (bot - top) * t;
        const float inset = toe + (heel - toe) * t + 16.0f * u;
        g.setColour(juce::Colour(0x70000000));
        g.fillRoundedRectangle(body.getX() + inset, y, body.getWidth() - 2.0f * inset, 4.0f * u, 2.0f * u);
        g.setColour(juce::Colour(0x1effffff));
        g.fillRect(body.getX() + inset, y + 4.0f * u, body.getWidth() - 2.0f * inset, 1.0f * u);
    }
    const float d = 62.0f * u;
    const auto badge = juce::Rectangle<float>(d, d).withCentre({ r.getCentreX(), (top + bot) * 0.5f });
    g.setColour(juce::Colour(0xff3d3f44));
    g.fillEllipse(badge.expanded(5.0f * u));
    JLogo::drawEmblem(g, badge.reduced(7.0f * u), juce::Colour(0xff1b1c1f), true, std::max(0.8f, 2.0f * u));
}

struct LooperScreen
{
    DSP::BossRC5::State state = DSP::BossRC5::State::Empty;
    float position = 0.0f, seconds = 0.0f, bpm = 120.0f;
    bool undone = false, canUndo = false, drums = false, on = true;
    int beat = -1;
    juce::String pattern;

    bool operator==(const LooperScreen&) const = default;
};

inline juce::Colour looperColour(DSP::BossRC5::State s) noexcept
{
    using S = DSP::BossRC5::State;
    switch (s)
    {
        case S::Recording:
        case S::Closing:     return juce::Colour(0xffff4438);
        case S::Playing:     return juce::Colour(0xff35e06a);
        case S::Overdubbing: return juce::Colour(0xffffc62e);
        case S::Stopped:     return juce::Colour(0xffe9eef5);
        case S::Empty:       break;
    }
    return juce::Colour(0xff4aa3ff);
}

inline constexpr float kLooperLcd[4] = { 72.0f, 66.0f + kArtTop, 226.0f, 96.0f }; // artwork pixels

inline void drawLooperScreen(juce::Graphics& g, juce::Rectangle<float> r, const LooperScreen& v)
{
    using S = DSP::BossRC5::State;
    const float u    = r.getWidth() / 226.0f;
    const auto light = v.on ? looperColour(v.state) : juce::Colour(0xff3a4350);
    g.setColour(juce::Colour(0xff050608));
    g.fillRoundedRectangle(r.expanded(4.0f * u), 7.0f * u);
    g.setGradientFill(juce::ColourGradient(light.withMultipliedBrightness(0.34f), 0.0f, r.getY(), light.withMultipliedBrightness(0.16f), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.0f * u);

    static constexpr const char* kNames[] = { "VAZIO", "GRAVANDO", "FECHANDO", "TOCANDO", "SOBREPONDO", "PARADO" };
    auto font = [u](float h) { return juce::Font(juce::FontOptions(h * u).withStyle("Bold")); };
    const auto in = r.reduced(9.0f * u, 6.0f * u);
    g.setColour(light.interpolatedWith(juce::Colours::white, 0.35f));
    g.setFont(font(17.0f));
    g.drawText(v.on ? kNames[static_cast<int>(v.state)] : "DESLIGADO", in.withHeight(20.0f * u), juce::Justification::centredLeft, false);
    const int sec = static_cast<int>(v.seconds);
    if (v.state != S::Empty)
        g.drawText(juce::String(sec / 60) + ":" + juce::String(sec % 60).paddedLeft('0', 2) + "," + juce::String(static_cast<int>(v.seconds * 10.0f) % 10),
                   in.withHeight(20.0f * u), juce::Justification::centredRight, false);

    // Phrase bar: fills with the position; while recording it breathes in full.
    const auto bar = juce::Rectangle<float>(in.getX(), in.getY() + 28.0f * u, in.getWidth(), 14.0f * u);
    g.setColour(light.withAlpha(0.20f));
    g.fillRoundedRectangle(bar, 3.0f * u);
    const bool recording = v.state == S::Recording || v.state == S::Closing;
    const float fill     = recording ? 1.0f : v.position;
    if (v.on && fill > 0.0f && v.state != S::Empty)
    {
        g.setColour(light.withAlpha(recording ? 0.75f : 0.95f));
        g.fillRoundedRectangle(bar.withWidth(std::max(3.0f * u, bar.getWidth() * fill)), 3.0f * u);
    }

    g.setFont(font(11.0f));
    g.setColour(light.interpolatedWith(juce::Colours::white, 0.5f).withAlpha(v.drums ? 1.0f : 0.6f));
    const auto line = juce::Rectangle<float>(in.getX(), in.getBottom() - 32.0f * u, in.getWidth(), 14.0f * u);
    g.drawText(v.pattern, line, juce::Justification::centredLeft, true);
    g.drawText(juce::String(juce::roundToInt(v.bpm)) + " BPM", line, juce::Justification::centredRight, false);
    const auto hint = line.translated(0.0f, 17.0f * u);
    if (v.drums && v.on)
        for (int b = 0; b < 4; ++b)
        {
            g.setColour(juce::Colours::white.withAlpha(b == v.beat ? 1.0f : 0.25f));
            g.fillEllipse(hint.getX() + static_cast<float>(b) * 13.0f * u, hint.getY() + 2.0f * u, 8.0f * u, 8.0f * u);
        }
    if (v.canUndo)
    {
        g.setColour(light.interpolatedWith(juce::Colours::white, 0.5f));
        g.drawText(v.undone ? "CAMADA DESFEITA" : "DESFAZER PRONTO", hint, juce::Justification::centredRight, false);
    }
}

/** The treadle as a control: drag up for toe, down for heel. */
class TreadleControl final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit TreadleControl(juce::RangedAudioParameter& p)
        : param(p), attachment(p, [this](float v) { value = v; repaint(); })
    {
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        attachment.sendInitialUpdate();
    }
    void paint(juce::Graphics& g) override { drawTreadle(g, getLocalBounds().toFloat(), value); }
    void mouseDown(const juce::MouseEvent&) override { start = value; attachment.beginGesture(); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        const float travel = std::max(40.0f, static_cast<float>(getHeight()) * 0.8f);
        set(start - static_cast<float>(e.getDistanceFromDragStartY()) / travel);
    }
    void mouseUp(const juce::MouseEvent&) override { attachment.endGesture(); }
    void mouseDoubleClick(const juce::MouseEvent&) override { attachment.setValueAsCompleteGesture(param.convertFrom0to1(param.getDefaultValue())); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        attachment.setValueAsCompleteGesture(juce::jlimit(0.0f, 1.0f, value + w.deltaY * 0.5f));
    }

private:
    void set(float v) { attachment.setValueAsPartOfGesture(juce::jlimit(0.0f, 1.0f, v)); }
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    float value = 0.0f, start = 0.0f;
};

class ExtraPedalView final : public juce::Component
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;

    ExtraPedalView(APVTS& state, const ExtraPedalSpec& s, juce::LookAndFeel& lnf, DSP::BossRC5& rc,
                   const std::function<void(juce::Component&, const juce::String&)>& tag,
                   const std::function<void(juce::Slider&, double)>& configureKnob)
        : spec(s), apvts(state), looper(rc)
    {
        using KS = BD2LookAndFeel::KnobStyle;
        setInterceptsMouseClicks(false, true); // the pedal's body still belongs to the board

        for (int i = 0; i < spec.numParams; ++i)
        {
            const auto& q = spec.params[static_cast<std::size_t>(i)];
            auto* param   = apvts.getParameter(q.id);
            if (q.size > 0.0f)
            {
                auto k = std::make_unique<Knob>(q);
                configureKnob(k->slider, q.def);
                BD2LookAndFeel::setKnobStyle(k->slider, spec.knob == ExtraKnob::FlatSilver ? KS::BossFlatSilver
                                                        : spec.knob == ExtraKnob::FlatBlackRed ? KS::BossFlatBlackRed
                                                                                               : KS::BossBlackSilverCap);
                k->attachment = std::make_unique<APVTS::SliderAttachment>(apvts, q.id, k->slider);
                if (q.kind == ExtraParamKind::Choice)
                    k->slider.onValueChange = [this] { repaint(); };
                tag(k->slider, q.id);
                addAndMakeVisible(k->slider);
                knobs.push_back(std::move(k));
            }
            else if (q.kind == ExtraParamKind::Treadle)
            {
                treadle = std::make_unique<TreadleControl>(*param);
                tag(*treadle, q.id);
                keepBoardStill(*treadle);
                addAndMakeVisible(*treadle);
            }
        }

        if (spec.shape == ExtraBody::Looper)
        {
            footswitch.setMomentaryMode(true);
            footswitch.onMomentaryPressChanged = [this](bool down) { press(DSP::BossRC5::Switch, down); };
            tag(footswitch, "rc5_switch");
            keepBoardStill(footswitch);
            addButton("PARAR", "rc5_stop", DSP::BossRC5::Stop, tag);
            addButton("DESFAZER", "rc5_undo", DSP::BossRC5::Undo, tag);
            addButton("APAGAR", "rc5_clear", DSP::BossRC5::Clear, tag);
            drums.setButtonText("BATERIA");
            styleButton(drums);
            drums.setClickingTogglesState(true);
            drumsAttachment = std::make_unique<APVTS::ButtonAttachment>(apvts, "rc5_rhythm", drums);
            tag(drums, "rc5_rhythm");
            keepBoardStill(drums);
            addAndMakeVisible(drums);
            power.setClickingTogglesState(true);
            powerAttachment = std::make_unique<APVTS::ButtonAttachment>(apvts, spec.bypassId, power);
            tag(power, spec.bypassId);
            power.setMouseCursor(juce::MouseCursor::PointingHandCursor);
            addAndMakeVisible(power);
        }
        else
        {
            footswitch.setChromeMetalStyle(spec.shape == ExtraBody::Treadle);
            powerAttachment = std::make_unique<APVTS::ButtonAttachment>(apvts, spec.bypassId, footswitch);
            tag(footswitch, spec.bypassId);
        }
        if (spec.id == PedalID::XS100)
        {
            styleButton(jump);
            jump.setButtonText("SALTO");
            jumpAttachment = std::make_unique<juce::ParameterAttachment>(*apvts.getParameter("xs100_jump"), [](float) {});
            jump.onStateChange = [this]
            {
                if (std::exchange(jumpDown, jump.isDown()) != jump.isDown())
                    jumpAttachment->setValueAsCompleteGesture(jump.isDown() ? 1.0f : 0.0f);
            };
            tag(jump, "xs100_jump");
            keepBoardStill(jump);
            addAndMakeVisible(jump);
        }
        footswitch.setShowWazaBadge(false);
        addAndMakeVisible(footswitch);
        for (auto* c : getChildren())
            c->setLookAndFeel(&lnf);
    }

    ~ExtraPedalView() override
    {
        for (auto* c : getChildren())
            c->setLookAndFeel(nullptr);
    }

    void resized() override
    {
        const float s = static_cast<float>(getWidth()) / 440.0f;
        auto put = [s](juce::Component& c, float x, float y, float w, float h)
        {
            c.setBounds((juce::Rectangle<float>(x, y + kArtTop, w, h) * s).toNearestInt());
        };
        for (auto& k : knobs)
            put(k->slider, k->q.x, k->q.y, k->q.size, k->q.size);
        if (spec.shape == ExtraBody::Compact)
            put(footswitch, 74.0f, 434.0f, 292.0f, 238.0f);
        else if (spec.shape == ExtraBody::Treadle)
        {
            put(*treadle, 74.0f, 434.0f, 292.0f, 182.0f);
            put(footswitch, 192.0f, 620.0f, 56.0f, 56.0f);
            put(jump, 84.0f, 630.0f, 92.0f, 36.0f);
        }
        else
        {
            for (std::size_t i = 0; i < buttons.size(); ++i)
                put(*buttons[i], 74.0f + 99.0f * static_cast<float>(i), 434.0f, 94.0f, 38.0f);
            put(footswitch, 74.0f, 480.0f, 292.0f, 192.0f);
            put(drums, 306.0f, 122.0f, 66.0f, 38.0f);
            put(power, 306.0f, 62.0f, 66.0f, 46.0f);
        }
    }

    void paint(juce::Graphics& g) override
    {
        // The chosen position of each selector is printed live under its knob.
        const float s = static_cast<float>(getWidth()) / 440.0f;
        g.addTransform(juce::AffineTransform::scale(s));
        g.setColour(juce::Colour(plateInk(spec)));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        for (auto& k : knobs)
            if (k->q.kind == ExtraParamKind::Choice)
                if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(k->q.id)))
                    g.drawFittedText(ptbr::choice(c->choices[juce::roundToInt(k->slider.getValue())]),
                                     juce::Rectangle<float>(k->q.x - 14.0f, k->q.y + kArtTop + k->q.size - 1.0f, k->q.size + 28.0f, 13.0f).toNearestInt(),
                                     juce::Justification::centred, 1, 0.6f);
    }

    /** Ink of whatever the knob labels are printed on. */
    static std::uint32_t plateInk(const ExtraPedalSpec& s) noexcept
    {
        return s.plate == 0u ? s.ink : s.plate == kChromePlate ? 0xff101418u : 0xfff2f5f8u;
    }

    /** What the pedal says about itself on its own screen. */
    [[nodiscard]] juce::String readout() const
    {
        juce::StringArray parts;
        for (const auto& k : knobs)
        {
            if (parts.size() == 4)
                break;
            auto text = extraValueText(k->q.id, static_cast<float>(k->slider.getValue()));
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(k->q.id)))
                text = ptbr::choice(c->getCurrentChoiceName());
            else if (text.isEmpty())
                text = juce::String(juce::roundToInt(k->slider.getValue() * 100.0)) + "%";
            parts.add(juce::String::fromUTF8(k->q.label) + ": " + text);
        }
        return parts.joinIntoString("  |  ");
    }

    [[nodiscard]] static bool keepsBoardStill(const juce::Component& c) { return c.getProperties().contains("playedByFoot"); }

    /** One press of a looper function, turning the pedal on first if needed. */
    void press(DSP::BossRC5::Button b, bool down)
    {
        auto* bypass = apvts.getParameter(spec.bypassId);
        if (down && bypass->getValue() >= 0.5f)
        {
            bypass->setValueNotifyingHost(0.0f);
            juce::Timer::callAfterDelay(60, [safe = juce::Component::SafePointer(this), b]
            {
                if (safe != nullptr)
                {
                    safe->looper.setButton(b, true);
                    safe->looper.setButton(b, false);
                }
            });
            return;
        }
        looper.setButton(b, down);
    }

    const ExtraPedalSpec& spec;

private:
    struct Knob
    {
        explicit Knob(const ExtraParamSpec& p) : q(p) {}
        const ExtraParamSpec& q;
        juce::Slider slider;
        std::unique_ptr<APVTS::SliderAttachment> attachment;
    };
    /** Small rubber button whose lettering shrinks with the pedal. */
    struct FootButton final : public juce::TextButton
    {
        std::function<void(bool)> onPress;
        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            const auto r  = getLocalBounds().toFloat().reduced(0.5f);
            const float c = r.getHeight() * 0.22f;
            auto fill     = findColour(getToggleState() ? buttonOnColourId : buttonColourId);
            fill          = down ? fill.darker(0.4f) : over ? fill.brighter(0.15f) : fill;
            g.setGradientFill(juce::ColourGradient(fill.brighter(0.18f), 0.0f, r.getY(), fill.darker(0.25f), 0.0f, r.getBottom(), false));
            g.fillRoundedRectangle(r, c);
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.drawRoundedRectangle(r, c, 1.0f);
            g.setColour(findColour(textColourOffId));
            g.setFont(juce::Font(juce::FontOptions(r.getHeight() * (getButtonText().length() > 6 && r.getWidth() < r.getHeight() * 2.0f ? 0.28f : 0.36f)).withStyle("Bold")));
            g.drawFittedText(getButtonText(), getLocalBounds().reduced(1), juce::Justification::centred, 1, 0.7f);
        }
        void mouseDown(const juce::MouseEvent& e) override { juce::TextButton::mouseDown(e); if (onPress) onPress(true); }
        void mouseUp(const juce::MouseEvent& e) override { juce::TextButton::mouseUp(e); if (onPress) onPress(false); }
    };
    struct PowerArea final : public juce::ToggleButton
    {
        void paintButton(juce::Graphics& g, bool over, bool) override
        {
            if (over)
            {
                g.setColour(juce::Colour(0x30ffffff));
                g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
            }
        }
    };

    static void styleButton(juce::TextButton& b)
    {
        b.setWantsKeyboardFocus(false);
        b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2c30));
        b.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff1f7a45));
        b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffeef1f5));
        b.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    }
    void addButton(const char* text, const char* paramId, DSP::BossRC5::Button b,
                   const std::function<void(juce::Component&, const juce::String&)>& tag)
    {
        auto btn = std::make_unique<FootButton>();
        btn->setButtonText(text);
        styleButton(*btn);
        btn->onPress = [this, b](bool down) { press(b, down); };
        tag(*btn, paramId);
        keepBoardStill(*btn);
        addAndMakeVisible(*btn);
        buttons.push_back(std::move(btn));
    }
    /** Controls played in real time must not move away by opening the editor under the board. */
    static void keepBoardStill(juce::Component& c) { c.getProperties().set("playedByFoot", true); }

    APVTS& apvts;
    DSP::BossRC5& looper;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<std::unique_ptr<FootButton>> buttons;
    std::unique_ptr<TreadleControl> treadle;
    FootswitchButton footswitch;
    FootButton drums, jump;
    PowerArea power;
    bool jumpDown = false;
    std::unique_ptr<juce::ParameterAttachment> jumpAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> powerAttachment, drumsAttachment;
};

} // namespace BossBD2Sim::UI
