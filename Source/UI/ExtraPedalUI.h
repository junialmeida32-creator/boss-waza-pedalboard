#pragma once

#include "../DSP/BossRC5.h"
#include "../DSP/ExtraPedalSpecs.h"
#include "BD2LookAndFeel.h"
#include "Ex4Panel.h"
#include "FootswitchButton.h"
#include "JLogo.h"
#include "LooperUI.h"
#include "PtBR.h"

#include <array>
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
    if (unit == "200")
        return juce::String(juce::roundToInt(v * 200.0f));
    if (unit == "int")
        return juce::String(juce::roundToInt(v));
    if (unit == "BPM")
        return juce::String(juce::roundToInt(v)) + " BPM";
    if (unit == "notch")
        return v < 0.005f ? juce::String("desligado") : hz(70.0 * std::pow(500.0 / 70.0, static_cast<double>(v)));
    if (unit == "dlytime")
        return delayTimeText(v);
    if (unit == "midhz")
        return hz(240.0 * std::pow(26.25, static_cast<double>(v)));
    return {};
}

/** The same, for knobs whose meaning depends on other parameters (the EX-4's blocks). */
inline juce::String extraValueText(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId, float v)
{
    if (paramId.startsWith("ex4_"))
        return Ex4Model(apvts).valueText(paramId, v);
    return extraValueText(paramId, v);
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

    ExtraPedalView(APVTS& state, const ExtraPedalSpec& s, juce::LookAndFeel& lnf, DSP::BossRC5& rc, Presets::LoopMemories& memories, Presets::Ex4Memories& ex4Memories, Presets::Ex4Pedals& ex4Pedals,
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
            footswitch.setBlackRubber(true);
            footswitch.onMomentaryPressChanged = [this](bool down) { press(DSP::BossRC5::Switch, down); };
            tag(footswitch, "rc5_switch");
            keepBoardStill(footswitch);
            loopPanel = std::make_unique<LooperControls>(apvts, looper, memories, tag);
            addAndMakeVisible(*loopPanel);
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
        if (spec.shape == ExtraBody::Multi)
        {
            ex4 = std::make_unique<Ex4Controller>(apvts, ex4Memories, ex4Pedals);
            ex4->onAskName = [this](const juce::String& now, std::function<void(const juce::String&)> then) { askName(now, std::move(then)); };
            ex4->refresh();
            ex4Panel = std::make_unique<Ex4Panel>(*ex4, Ex4Panel::Place::Pedal);
            addAndMakeVisible(*ex4Panel);
        }
        footswitch.setShowWazaBadge(false);
        addChildComponent(footswitch);
        footswitch.setVisible(spec.shape != ExtraBody::Multi);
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
        if (spec.shape == ExtraBody::Multi)
        {
            ex4Panel->setBounds(getLocalBounds());
            return;
        }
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
            put(footswitch, kLooperPad[0], kLooperPad[1], kLooperPad[2], kLooperPad[3]);
            loopPanel->setBounds(getLocalBounds());
            put(power, 176.0f, 304.0f, 88.0f, 40.0f);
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
        if (spec.shape == ExtraBody::Multi)
            return ex4->readout();
        if (spec.shape == ExtraBody::Looper)
            return loopPanel->readout();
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

    /** The EX-4's display and controls (EX-4 only). */
    [[nodiscard]] Ex4Controller* getEx4() const noexcept { return ex4.get(); }
    [[nodiscard]] Ex4Panel* getEx4Panel() const noexcept { return ex4Panel.get(); }

    /** The loop station's display and buttons (RC-5 only). */
    [[nodiscard]] LooperControls* getLoopPanel() const noexcept { return loopPanel.get(); }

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
    void askName(const juce::String& now, std::function<void(const juce::String&)> then)
    {
        auto* aw = new juce::AlertWindow("Nome", "Escreva o nome:", juce::AlertWindow::NoIcon, getTopLevelComponent());
        aw->setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff1b1f26));
        aw->setColour(juce::AlertWindow::textColourId, juce::Colour(0xffe6ecf5));
        aw->setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff3e4858));
        aw->addTextEditor("name", now);
        aw->getTextEditor("name")->setInputRestrictions(24);
        aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true, juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer(this), box = juce::Component::SafePointer(aw), then = std::move(then)](int result)
        {
            if (result == 1 && safe != nullptr && box != nullptr)
                then(box->getTextEditorContents("name"));
        }), true);
    }

    /** Controls played in real time must not move away by opening the editor under the board. */
    static void keepBoardStill(juce::Component& c) { c.getProperties().set("playedByFoot", true); }

    APVTS& apvts;
    DSP::BossRC5& looper;
    std::unique_ptr<Ex4Controller> ex4;
    std::unique_ptr<Ex4Panel> ex4Panel;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::unique_ptr<LooperControls> loopPanel;
    std::unique_ptr<TreadleControl> treadle;
    FootswitchButton footswitch;
    FootButton jump;
    PowerArea power;
    bool jumpDown = false;
    std::unique_ptr<juce::ParameterAttachment> jumpAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> powerAttachment;
};

} // namespace BossBD2Sim::UI
