#pragma once

#include "../DSP/PedalID.h"
#include "PtBR.h"
#include "PX1Components.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>
#include <vector>

namespace BossBD2Sim::UI
{

// Docked editor shown under the board when a pedal is clicked: the pedal's knobs at a
// comfortable size, its mode selectors and an on/off switch, without leaving the board.
// Controls are bound straight to the APVTS, so they stay in sync with the pedal drawings.
class BoardQuickEditor final : public juce::Component,
                               private juce::Timer
{
public:
    explicit BoardQuickEditor(juce::AudioProcessorValueTreeState& state)
        : apvts(state)
    {
        auto styleButton = [](juce::TextButton& b, juce::Colour bg, juce::Colour ink)
        {
            b.setColour(juce::TextButton::buttonColourId, bg);
            b.setColour(juce::TextButton::buttonOnColourId, bg);
            b.setColour(juce::TextButton::textColourOffId, ink);
            b.setColour(juce::TextButton::textColourOnId, ink);
            b.setWantsKeyboardFocus(false);
            b.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        };

        styleButton(closeBtn, juce::Colour(0xff222832), juce::Colour(0xffc9d2de));
        closeBtn.setButtonText("X");
        closeBtn.setTooltip("Fechar o editor");
        closeBtn.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible(closeBtn);

        styleButton(soloBtn, juce::Colour(0xff1e3754), juce::Colour(0xffd2e8ff));
        soloBtn.setButtonText("ABRIR SOZINHO");
        soloBtn.setTooltip(juce::String::fromUTF8 ("Abre este pedal em tela cheia, com todos os controles do original."));
        soloBtn.onClick = [this] { if (onOpenSolo) onOpenSolo(pedal); };
        addAndMakeVisible(soloBtn);

        powerBtn.setTooltip("Liga ou desliga o pedal (o mesmo que pisar no footswitch).");
        powerBtn.onClick = [this] { togglePower(); };
        addAndMakeVisible(powerBtn);
    }

    ~BoardQuickEditor() override
    {
        clearControls();
    }

    std::function<void()> onClose;
    std::function<void(BossBD2Sim::PedalID)> onOpenSolo;
    // Buttons under the display that stand for the pedal's own display buttons (IR-200 MENU/EXIT,
    // NAM-1 capture browser). The board editor runs them; source is the button that was pressed.
    std::function<void(BossBD2Sim::PedalID, int action, juce::Component& source)> onDisplayAction;

    [[nodiscard]] BossBD2Sim::PedalID getPedal() const noexcept { return pedal; }

    // Pedals with a screen show it in the editor too. The region is in the pedal artwork's
    // own 440 x 764 coordinates; the board editor paints the live display into
    // getDisplayArea(), which this component leaves unpainted.
    static juce::Rectangle<float> displayRegionFor(BossBD2Sim::PedalID id) noexcept
    {
        using P = BossBD2Sim::PedalID;
        switch (id)
        {
            case P::TU3W:  return { 50.0f, 80.0f, 340.0f, 222.0f };
            case P::PX1:   return { 82.0f, 378.0f, 276.0f, 94.0f };
            case P::IR200: return { 31.0f, 115.0f, 242.0f, 88.0f };
            case P::NAM:   return { 58.0f, 105.0f, 324.0f, 98.0f };
            default:       return {};
        }
    }

    [[nodiscard]] bool hasDisplay() const noexcept { return !displayArea.isEmpty(); }
    [[nodiscard]] static bool pedalHasDisplay(BossBD2Sim::PedalID id) noexcept { return !displayRegionFor(id).isEmpty(); }
    // Pedals with a screen use a taller panel so the display can be shown big.
    [[nodiscard]] bool wantsTallLayout() const noexcept { return pedalHasDisplay(pedal); }
    [[nodiscard]] juce::Rectangle<int> getDisplayArea() const noexcept { return displayArea; }
    [[nodiscard]] juce::Rectangle<float> getDisplaySource() const noexcept { return regionForCurrent(); }

    // Every other pedal shows its own control panel, enlarged: the board paints that part of
    // the pedal (artwork and its real knobs, switches, faders, LEDs) into getDisplayArea(), and
    // this editor turns clicks and drags there into changes on the pedal's own controls.
    struct PanelTarget
    {
        juce::Component* comp = nullptr;   // a slider, button or combo box on the board pedal
        juce::Rectangle<float> art;        // where it sits, in the pedal artwork's coordinates
    };
    void setPanel(juce::Rectangle<float> artRegion, std::vector<PanelTarget> targets)
    {
        if (pedalHasDisplay(pedal))
            return;
        if (artRegion == panelRegion && targets.size() == panelTargets.size())
        {
            panelTargets = std::move(targets);
            return;
        }
        panelRegion  = artRegion;
        panelTargets = std::move(targets);
        resized();
        repaint();
    }
    [[nodiscard]] bool isPanelMode() const noexcept { return !pedalHasDisplay(pedal) && !panelRegion.isEmpty(); }

    void showPedal(BossBD2Sim::PedalID id)
    {
        if (id == pedal && !knobs.empty())
            return;

        clearControls();
        pedal = id;
        panelRegion = {};
        panelTargets.clear();
        dragTarget = nullptr;
        meta  = BossBD2Sim::getPedalMetadata(id);

        for (const auto& spec : getSpecs(id))
        {
            auto* param = apvts.getParameter(spec.paramId);
            if (param == nullptr)
                continue;

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(param))
            {
                auto c = std::make_unique<ChoiceControl>();
                c->label = juce::String::fromUTF8(spec.label);
                for (int i = 0; i < choice->choices.size(); ++i)
                    c->box.addItem(BossBD2Sim::ptbr::choice(choice->choices[i]), i + 1);
                c->box.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff11151b));
                c->box.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff2f3742));
                c->box.setColour(juce::ComboBox::textColourId, juce::Colour(0xffe8eef6));
                c->box.setColour(juce::ComboBox::arrowColourId, juce::Colour(0xff9aa6b8));
                c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, spec.paramId, c->box);
                addAndMakeVisible(c->box);
                choices.push_back(std::move(c));
            }
            else
            {
                auto k = std::make_unique<KnobControl>();
                k->label = juce::String::fromUTF8(spec.label);
                k->param = param;
                k->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
                k->slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                k->slider.setRotaryParameters(juce::degreesToRadians(225.0f), juce::degreesToRadians(495.0f), true);
                k->slider.setLookAndFeel(&knobLnf);
                k->slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
                k->slider.setDoubleClickReturnValue(true, param->convertFrom0to1(param->getDefaultValue()));
                k->slider.setTooltip(k->label + juce::String::fromUTF8(" · arraste para cima ou para baixo, duplo clique volta ao padrão"));
                k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, spec.paramId, k->slider);
                k->slider.onValueChange = [this] { repaint(); };
                addAndMakeVisible(k->slider);
                knobs.push_back(std::move(k));
            }
        }

        buildDisplayButtons();
        refreshPower();
        refreshPx1Labels();
        resized();
        repaint();
    }

    void setVisible(bool shouldBeVisible) override
    {
        juce::Component::setVisible(shouldBeVisible);
        if (shouldBeVisible)
            startTimerHz(10);
        else
            stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        const auto b      = getLocalBounds().toFloat();
        const auto accent = meta != nullptr ? juce::Colour(meta->accentArgb) : juce::Colour(0xff5b9aff);

        if (hasDisplay())
        {
            // Frame around the live display, then keep its inside free for the board to paint.
            g.excludeClipRegion(displayArea);
            g.setColour(juce::Colour(0xff0b0e13));
            g.fillRoundedRectangle(displayArea.toFloat().expanded(4.0f), 8.0f);
            g.setColour(accent.withAlpha(0.45f));
            g.drawRoundedRectangle(displayArea.toFloat().expanded(4.0f), 8.0f, 1.0f);
        }

        g.setColour(juce::Colour(0xaa000000));
        g.fillRoundedRectangle(b.translated(0.0f, 3.0f), 12.0f);
        g.setColour(juce::Colour(0xff181c24));
        g.fillRoundedRectangle(b, 12.0f);
        g.setColour(accent.withAlpha(0.55f));
        g.drawRoundedRectangle(b.reduced(0.5f), 12.0f, 1.2f);

        if (meta == nullptr)
            return;

        g.setColour(accent.brighter(0.4f));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(juce::String::fromUTF8(BossBD2Sim::categoryDisplayName(meta->category)), 18, 12, 190, 14, juce::Justification::centredLeft, false);

        g.setColour(juce::Colours::white);
        if (hasDisplay())
        {
            g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
            g.drawText(meta->shortName, displayArea.getRight() - 120, 8, 120, 18, juce::Justification::centredRight, false);
        }
        else
        {
            g.setFont(juce::Font(juce::FontOptions(24.0f).withStyle("Bold")));
            g.drawText(meta->shortName, 18, 28, 190, 28, juce::Justification::centredLeft, false);

            g.setColour(juce::Colour(0xffaab5c4));
            g.setFont(juce::Font(juce::FontOptions(11.5f)));
            g.drawFittedText(juce::String::fromUTF8(meta->subtitle), 18, 58, 190, 30, juce::Justification::topLeft, 2, 0.85f);
        }

        if (isPanelMode())
            paintPanelValues(g);

        // Knob captions and values
        for (const auto& k : knobs)
        {
            if (isPanelMode())
                break;
            const auto r = k->slider.getBounds();
            g.setColour(juce::Colour(0xffc9d2de));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            const int lw = std::min(r.getWidth() + 28, knobCellW - 4);
            g.drawFittedText(k->label, r.getCentreX() - lw / 2, r.getBottom() + 2, lw, 14, juce::Justification::centred, 1, 0.6f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
            g.drawText(formatValue(*k), r.getX() - 14, r.getBottom() + 16, r.getWidth() + 28, 16, juce::Justification::centred, false);
        }

        for (const auto& c : choices)
        {
            const auto r = c->box.getBounds();
            g.setColour(juce::Colour(0xff9aa6b8));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText(c->label, r.getX(), r.getY() - 15, r.getWidth(), 13, juce::Justification::centredLeft, false);
        }

        if (knobs.empty() && choices.empty())
        {
            g.setColour(juce::Colour(0xff9aa6b8));
            g.setFont(juce::Font(juce::FontOptions(13.0f)));
            g.drawText(juce::String::fromUTF8("Este pedal se ajusta pelo próprio display. Use \"Abrir sozinho\"."),
                       230, 0, getWidth() - 400, getHeight(), juce::Justification::centredLeft, false);
        }
    }

    void resized() override
    {
        displayArea = {};
        layoutTall(regionForCurrent());
    }

    // The IR-200 EQ page's graph, in the pedal artwork's coordinates (matches the board drawing).
    static juce::Rectangle<float> ir200EqGraphArt() noexcept { return { 44.0f, 147.3f, 216.0f, 44.7f }; }

    // Maps a rectangle in pedal artwork coordinates to where the board paints it in the display.
    [[nodiscard]] juce::Rectangle<float> artToDisplay(juce::Rectangle<float> r) const noexcept
    {
        const auto src = regionForCurrent();
        const auto da  = displayArea.toFloat();
        if (src.isEmpty() || da.isEmpty())
            return {};
        const float sc = std::min(da.getWidth() / src.getWidth(), da.getHeight() / src.getHeight());
        const auto origin = da.getCentre() - src.getCentre() * sc;
        return { origin.x + r.getX() * sc, origin.y + r.getY() * sc, r.getWidth() * sc, r.getHeight() * sc };
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        if (isPanelMode())
        {
            auto* t = panelTargetAt(e.getPosition().toFloat());
            setMouseCursor(t == nullptr ? juce::MouseCursor::NormalCursor
                           : dynamic_cast<juce::Slider*>(t) != nullptr ? juce::MouseCursor::UpDownResizeCursor
                                                                       : juce::MouseCursor::PointingHandCursor);
            if (t != hoverTarget)
            {
                hoverTarget = t;
                repaint();
            }
            return;
        }
        setMouseCursor(eqBandAt(e.getPosition().toFloat()) >= 0 ? juce::MouseCursor::UpDownResizeCursor
                                                                 : (pedal == BossBD2Sim::PedalID::IR200 && displayArea.contains(e.getPosition())
                                                                        ? juce::MouseCursor::PointingHandCursor
                                                                        : juce::MouseCursor::NormalCursor));
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (isPanelMode())
        {
            dragTarget = panelTargetAt(e.getPosition().toFloat());
            if (auto* sl = dynamic_cast<juce::Slider*>(dragTarget))
                dragStartValue = sl->getValue();
            return;
        }
        if (pedal != BossBD2Sim::PedalID::IR200 || !displayArea.contains(e.getPosition()))
            return;

        // On the EQ page the graph is a control: drag a band up or down (bass / middle / treble
        // by where you grab it). Anywhere else on the screen a tap flips pages, like MENU.
        eqDragBand = eqBandAt(e.getPosition().toFloat());
        if (eqDragBand >= 0)
        {
            if (auto* k = eqKnob(eqDragBand))
            {
                eqDragStartValue = k->slider.getValue();
                k->param->beginChangeGesture();
            }
            else
                eqDragBand = -1;
            return;
        }
        if (onDisplayAction)
            onDisplayAction(pedal, 0, *this);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (isPanelMode())
        {
            if (auto* sl = dynamic_cast<juce::Slider*>(dragTarget))
            {
                // Faders follow the mouse over their own length; knobs take 180 px for the full turn.
                const bool linear = sl->getSliderStyle() == juce::Slider::LinearVertical;
                const float span  = linear ? std::max(30.0f, panelRectFor(dragTarget).getHeight() * 0.8f) : 180.0f;
                const double sens = e.mods.isShiftDown() ? 0.25 : 1.0;
                const double range = sl->getMaximum() - sl->getMinimum();
                const double delta = -static_cast<double>(e.getDistanceFromDragStartY()) / span * range * sens;
                sl->setValue(juce::jlimit(sl->getMinimum(), sl->getMaximum(), dragStartValue + delta));
                repaint();
            }
            return;
        }
        if (eqDragBand < 0)
            return;
        if (auto* k = eqKnob(eqDragBand))
        {
            // One graph height of travel sweeps the whole range; fine adjustment with Shift.
            const float graphH = std::max(20.0f, artToDisplay(ir200EqGraphArt()).getHeight());
            const double range = k->slider.getMaximum() - k->slider.getMinimum();
            const double sens  = e.mods.isShiftDown() ? 0.25 : 1.0;
            const double delta = -static_cast<double>(e.getDistanceFromDragStartY()) / graphH * range * sens;
            k->slider.setValue(juce::jlimit(k->slider.getMinimum(), k->slider.getMaximum(), eqDragStartValue + delta));
        }
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (isPanelMode())
        {
            if (dragTarget != nullptr && !e.mouseWasDraggedSinceMouseDown() && e.getNumberOfClicks() < 2)
            {
                if (auto* b = dynamic_cast<juce::Button*>(dragTarget))
                    b->triggerClick();
                else if (auto* cb = dynamic_cast<juce::ComboBox*>(dragTarget))
                    cb->showPopup();
            }
            dragTarget = nullptr;
            repaint();
            return;
        }
        if (eqDragBand >= 0)
            if (auto* k = eqKnob(eqDragBand))
                k->param->endChangeGesture();
        eqDragBand = -1;
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (isPanelMode())
        {
            // Double click puts a knob or fader back to its default, as on the board.
            if (auto* sl = dynamic_cast<juce::Slider*>(panelTargetAt(e.getPosition().toFloat())))
                if (sl->isDoubleClickReturnEnabled())
                    sl->setValue(sl->getDoubleClickReturnValue());
            return;
        }
        // Double click on a band puts it back flat, like the knobs.
        const int band = eqBandAt(e.getPosition().toFloat());
        if (auto* k = band >= 0 ? eqKnob(band) : nullptr)
            k->slider.setValue(k->param->convertFrom0to1(k->param->getDefaultValue()));
    }

    // Which IR-200 page the screen shows; the board editor owns it.
    std::function<int()> getDisplayPage;

private:
    [[nodiscard]] juce::Rectangle<float> regionForCurrent() const noexcept
    {
        const auto d = displayRegionFor(pedal);
        return d.isEmpty() ? panelRegion : d;
    }

    [[nodiscard]] juce::Rectangle<float> panelRectFor(const juce::Component* c) const
    {
        for (const auto& t : panelTargets)
            if (t.comp == c)
                return artToDisplay(t.art);
        return {};
    }

    // Topmost target under the point (small controls win over big ones they sit on).
    [[nodiscard]] juce::Component* panelTargetAt(juce::Point<float> pt) const
    {
        juce::Component* best = nullptr;
        float bestArea = 1.0e9f;
        for (const auto& t : panelTargets)
        {
            const auto r = artToDisplay(t.art).expanded(3.0f);
            if (r.contains(pt) && r.getWidth() * r.getHeight() < bestArea)
            {
                best = t.comp;
                bestArea = r.getWidth() * r.getHeight();
            }
        }
        return best;
    }

    // Name and value of every control, listed beside the panel so values stay readable.
    void paintPanelValues(juce::Graphics& g) const
    {
        const int x0   = displayArea.getRight() + 24;
        const int colX = getWidth() - 166;
        const int w    = std::min(280, colX - 16 - x0);
        if (w < 60 || knobs.empty())
            return;
        const int n     = static_cast<int>(knobs.size());
        const int lineH = juce::jlimit(18, 30, (getHeight() - 44) / std::max(1, n));
        int y = 34 + std::max(0, (getHeight() - 44 - lineH * n) / 2);
        for (const auto& k : knobs)
        {
            const bool active = hoverTarget != nullptr && k->slider.isEnabled() && isTargetFor(k->slider);
            g.setColour(active ? juce::Colour(0x22ffffff) : juce::Colours::transparentBlack);
            g.fillRoundedRectangle(static_cast<float>(x0 - 6), static_cast<float>(y), static_cast<float>(w + 12), static_cast<float>(lineH - 2), 4.0f);
            g.setColour(juce::Colour(0xff9aa6b8));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawFittedText(k->label, x0, y, w / 2 + 10, lineH - 2, juce::Justification::centredLeft, 1, 0.7f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(std::min(15.0f, static_cast<float>(lineH) * 0.62f)).withStyle("Bold")));
            g.drawFittedText(formatValue(*k), x0 + w / 2, y, w / 2, lineH - 2, juce::Justification::centredRight, 1, 0.7f);
            y += lineH;
        }
    }

    // Whether the hovered panel control drives this knob's parameter (same value range and value).
    [[nodiscard]] bool isTargetFor(const juce::Slider& ks) const
    {
        if (auto* sl = dynamic_cast<const juce::Slider*>(hoverTarget))
            return std::abs(sl->getValue() - ks.getValue()) < 1.0e-6
                && std::abs(sl->getMaximum() - ks.getMaximum()) < 1.0e-6;
        return false;
    }

    // 0 = bass, 1 = middle, 2 = treble under the point, or -1 when it is not on the EQ graph.
    int eqBandAt(juce::Point<float> pt) const
    {
        if (pedal != BossBD2Sim::PedalID::IR200 || !getDisplayPage || getDisplayPage() != 1)
            return -1;
        const auto graph = artToDisplay(ir200EqGraphArt()).expanded(4.0f, 8.0f);
        if (!graph.contains(pt))
            return -1;
        const float u = (pt.x - graph.getX()) / graph.getWidth();
        return u < 0.36f ? 0 : (u < 0.64f ? 1 : 2);
    }

    // Tall panel: big display on the left with its buttons underneath, knobs in a grid in the
    // middle, selectors and on/off/solo in the right column.
    void layoutTall(juce::Rectangle<float> src)
    {
        const int h = getHeight();
        if (src.isEmpty())
        {
            layoutControls(230);
            return;
        }
        const float aspect = src.getWidth() / src.getHeight();
        const int btnRowH  = displayBtns.empty() ? 0 : 36;
        const int maxW     = isPanelMode() ? 500 : 400;
        int dispH = h - 46 - btnRowH;
        int dispW = juce::roundToInt(aspect * static_cast<float>(dispH));
        if (dispW > maxW)
        {
            dispW = maxW;
            dispH = juce::roundToInt(static_cast<float>(dispW) / aspect);
        }
        const int top = 32 + ((h - 46 - btnRowH) - dispH) / 2;
        displayArea = { 22, top, dispW, dispH };

        if (!displayBtns.empty())
        {
            float total = 0.0f;
            for (auto& b : displayBtns)
                total += static_cast<float>(b->getButtonText().length() + 4);
            const int gap = 6;
            const float avail = static_cast<float>(dispW - gap * (static_cast<int>(displayBtns.size()) - 1));
            float x = static_cast<float>(displayArea.getX());
            for (auto& b : displayBtns)
            {
                const float bw = avail * static_cast<float>(b->getButtonText().length() + 4) / total;
                b->setBounds(juce::roundToInt(x), displayArea.getBottom() + 10, juce::roundToInt(bw), 26);
                x += bw + static_cast<float>(gap);
            }
        }

        if (isPanelMode())
        {
            // The pedal's own controls are in the panel; the right column keeps the selectors,
            // on/off and solo, and the values are listed between the two.
            for (auto& k : knobs)
                k->slider.setVisible(false);
            layoutRightColumn();
            return;
        }
        for (auto& k : knobs)
            k->slider.setVisible(true);
        layoutControls(displayArea.getRight() + 26);
    }

    // Right column: selectors on top, on/off and solo at the bottom.
    void layoutRightColumn()
    {
        const int w = getWidth();
        const int h = getHeight();
        const int colX = w - 166;
        closeBtn.setBounds(w - 40, 10, 28, 24);
        // Three or more selectors: the two buttons share the bottom row so nothing overlaps.
        const bool manyChoices = choices.size() >= 3;
        if (manyChoices)
        {
            powerBtn.setBounds(colX, h - 38, 75, 28);
            soloBtn.setBounds(colX + 79, h - 38, 75, 28);
            soloBtn.setButtonText("SOZINHO");
        }
        else
        {
            powerBtn.setBounds(colX, h - 72, 154, 28);
            soloBtn.setBounds(colX, h - 38, 154, 28);
            soloBtn.setButtonText("ABRIR SOZINHO");
        }
        int cy = 48;
        const int step = manyChoices ? juce::jmin(46, (h - 46 - 48) / static_cast<int>(choices.size())) : 46;
        for (auto& c : choices)
        {
            c->box.setBounds(colX, cy, 154, 26);
            cy += step;
        }
    }

    // Knob grid from areaX to the right column; selectors, on/off and solo in the right column.
    void layoutControls(int areaX)
    {
        const int w = getWidth();
        const int h = getHeight();
        const int colX = w - 166;
        layoutRightColumn();

        // Knob grid between the display and the right column
        const int n = static_cast<int>(knobs.size());
        if (n == 0)
            return;
        const int areaW = colX - 14 - areaX;
        const int cols  = n <= 4 ? n : (n + 1) / 2;
        const int rows  = (n + cols - 1) / cols;
        const int cellW = std::min(120, areaW / cols);
        const int cellH = (h - 16) / rows;
        const int dia   = juce::jlimit(34, 74, std::min(cellW - 24, cellH - 44));
        knobCellW       = cellW;
        for (int i = 0; i < n; ++i)
        {
            const int r       = i / cols;
            const int inRow   = std::min(cols, n - r * cols);
            const int c       = i % cols;
            const int rowX    = areaX + (areaW - cellW * inRow) / 2;
            const int blockY  = 10 + r * cellH + (cellH - (dia + 32)) / 2;
            knobs[static_cast<std::size_t>(i)]->slider.setBounds(rowX + c * cellW + (cellW - dia) / 2, blockY, dia, dia);
        }
    }

    // The buttons depend on the pedal: IR-200 pages and ambience, NAM-1 captures, gate and EQ.
    void buildDisplayButtons()
    {
        using P = BossBD2Sim::PedalID;
        struct Def { const char* text; const char* tip; const char* paramId; };
        std::vector<Def> defs;
        if (pedal == P::IR200)
            defs = { { "MENU", "Próxima tela do display (principal, curva de EQ, IR duplo, ambiência). Tocar no display faz o mesmo.", nullptr },
                     { "SAIR", "Volta para a tela principal do display.", nullptr },
                     { "AMBIÊNCIA", "Alterna o tipo de ambiência: sala, estúdio e salão.", nullptr } };
        else if (pedal == P::NAM)
            defs = { { "<", "Captura .nam anterior.", nullptr },
                     { "CAPTURAS .NAM", "Escolher ou carregar uma captura .nam.", nullptr },
                     { ">", "Próxima captura .nam.", nullptr },
                     { "GATE", "Liga ou desliga o noise gate de entrada.", "nam_gate_enabled" },
                     { "EQ", "Liga ou desliga o equalizador depois da captura.", "nam_eq_enabled" } };

        for (int i = 0; i < static_cast<int>(defs.size()); ++i)
        {
            const auto& d = defs[static_cast<std::size_t>(i)];
            auto b = std::make_unique<juce::TextButton>(juce::String::fromUTF8(d.text));
            b->setTooltip(juce::String::fromUTF8(d.tip));
            b->setWantsKeyboardFocus(false);
            b->setMouseCursor(juce::MouseCursor::PointingHandCursor);
            b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff222a36));
            b->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff1f5c39));
            b->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffdfe7f2));
            b->setColour(juce::TextButton::textColourOnId, juce::Colour(0xffc6ffe0));
            if (d.paramId != nullptr && apvts.getParameter(d.paramId) != nullptr)
            {
                b->setClickingTogglesState(true);
                displayBtnAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, d.paramId, *b));
            }
            else
            {
                auto* raw = b.get();
                b->onClick = [this, i, raw] { if (onDisplayAction) onDisplayAction(pedal, i, *raw); };
            }
            addAndMakeVisible(*b);
            displayBtns.push_back(std::move(b));
        }
    }

    struct Spec
    {
        const char* paramId;
        const char* label;
    };

    struct KnobControl
    {
        juce::String label;
        juce::RangedAudioParameter* param = nullptr;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    KnobControl* eqKnob(int band) const
    {
        static constexpr const char* kIds[3] = { "ir200_bass", "ir200_middle", "ir200_treble" };
        auto* target = apvts.getParameter(kIds[juce::jlimit(0, 2, band)]);
        for (const auto& k : knobs)
            if (k->param == target && target != nullptr)
                return k.get();
        return nullptr;
    }

    struct ChoiceControl
    {
        juce::String label;
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    // Same flat rotary as the rest of the app's chrome, sized up, with a value arc.
    struct QuickKnobLnf final : public juce::LookAndFeel_V4
    {
        juce::Colour accent { 0xff5b9aff };

        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float pos, float startAngle, float endAngle, juce::Slider&) override
        {
            const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
            const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
            const float r  = static_cast<float>(std::min(width, height)) * 0.5f - 4.0f;
            const float angle = startAngle + pos * (endAngle - startAngle);

            juce::Path track;
            track.addCentredArc(cx, cy, r + 2.0f, r + 2.0f, 0.0f, startAngle, endAngle, true);
            g.setColour(juce::Colour(0xff262c36));
            g.strokePath(track, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            juce::Path value;
            value.addCentredArc(cx, cy, r + 2.0f, r + 2.0f, 0.0f, startAngle, angle, true);
            g.setColour(accent);
            g.strokePath(value, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            const float kr = r - 4.0f;
            juce::ColourGradient cap(juce::Colour(0xff4a4f58), cx - kr * 0.4f, cy - kr * 0.5f,
                                     juce::Colour(0xff15171b), cx + kr * 0.5f, cy + kr * 0.7f, false);
            g.setGradientFill(cap);
            g.fillEllipse(cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);
            g.setColour(juce::Colour(0x22ffffff));
            g.drawEllipse(cx - kr, cy - kr, kr * 2.0f, kr * 2.0f, 1.0f);

            juce::Path pointer;
            pointer.addRoundedRectangle(-2.0f, -kr + 4.0f, 4.0f, kr * 0.45f, 2.0f);
            g.setColour(juce::Colours::white);
            g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
        }
    };

    static std::vector<Spec> getSpecs(BossBD2Sim::PedalID id)
    {
        using P = BossBD2Sim::PedalID;
        switch (id)
        {
            case P::TU3W:  return { { "tu3wRefPitch", "AFINAÇÃO (Hz)" }, { "tu3wTuningMode", "MODO" }, { "tu3wDisplayMode", "TELA" } };
            case P::XS1:   return { { "xs1_balance", "EQUILÍBRIO" }, { "xs1_shift", "INTERVALO" }, { "xs1_direction", "DIREÇÃO" }, { "xs1_switch_mode", "PEDAL" } };
            case P::MO2:   return { { "mo2_balance", "EQUILÍBRIO" }, { "mo2_tone", "TOM" }, { "mo2_detune", "DESAFINAÇÃO" }, { "mo2_mode", "MODO" } };
            case P::CP1X:  return { { "cp1xLevel", "VOLUME" }, { "cp1xAttack", "ATAQUE" }, { "cp1xRatio", "TAXA" }, { "cp1xComp", "COMPRESSÃO" } };
            case P::BP1W:  return { { "bp1wLevel", "VOLUME" }, { "bp1wGain", "GANHO" }, { "bp1wMode", "VOZ" } };
            case P::BD2W:  return { { "level", "VOLUME" }, { "tone", "TOM" }, { "gain", "GANHO" }, { "wazaMode", "MODO" } };
            case P::PX1:   return { { "px1_p1", "P1" }, { "px1_p2", "P2" }, { "px1_p3", "P3" }, { "px1_model", "EFEITO" } };
            case P::CE2W:  return { { "ce2wRate", "VELOCIDADE" }, { "ce2wDepth", "PROFUNDIDADE" }, { "ce2wMode", "MODO" } };
            case P::DC2W:  return { { "dc2w_mode", "TIMBRE" }, { "dc2w_button", "MODO" } };
            case P::RT2:   return { { "rt2_level", "VOLUME" }, { "rt2_drive", "DISTORÇÃO" }, { "rt2_slow", "LENTO" }, { "rt2_fast", "RÁPIDO" }, { "rt2_mode", "MODO" } };
            case P::DM2W:  return { { "dm2wRepeatRate", "TEMPO" }, { "dm2wEcho", "ECO" }, { "dm2wIntensity", "REPETIÇÕES" }, { "dm2wMode", "MODO" } };
            case P::RV6:   return { { "rv6_e_level", "MISTURA" }, { "rv6_tone", "TOM" }, { "rv6_time", "DURAÇÃO" }, { "rv6_mode", "MODO" } };
            case P::AC2:   return { { "ac2_level", "VOLUME" }, { "ac2_top", "BRILHO" }, { "ac2_body", "CORPO" }, { "ac2_mode", "MODO" } };
            case P::BC1X:  return { { "bc1x_level", "VOLUME" }, { "bc1x_release", "SOLTURA" }, { "bc1x_ratio", "TAXA" }, { "bc1x_threshold", "LIMIAR" } };
            case P::BB1X:  return { { "bb1x_level", "VOLUME" }, { "bb1x_blend", "MISTURA" }, { "bb1x_low", "GRAVES" }, { "bb1x_high", "AGUDOS" }, { "bb1x_drive", "DISTORÇÃO" } };
            case P::OC2:   return { { "oc2_direct_level", "DIRETO" }, { "oc2_oct1_level", "OITAVA 1" }, { "oc2_oct2_level", "OITAVA 2" } };
            case P::GEB7:  return { { "geb7_b50", "50" }, { "geb7_b120", "120" }, { "geb7_b400", "400" }, { "geb7_b500", "500" },
                                    { "geb7_b800", "800" }, { "geb7_b4500", "4.5k" }, { "geb7_b10000", "10k" }, { "geb7_level", "VOLUME" } };
            case P::CEB3:  return { { "ceb3_e_level", "MISTURA" }, { "ceb3_low_filter", "FILTRO GRAVE" }, { "ceb3_rate", "VELOCIDADE" }, { "ceb3_depth", "PROFUNDIDADE" } };
            case P::NS1X:  return { { "ns1x_threshold", "LIMIAR" }, { "ns1x_decay", "DECAIMENTO" }, { "ns1x_damp", "AMORTECER" }, { "ns1x_mode", "MODO" } };
            case P::GE7:   return { { "ge7_b100", "100" }, { "ge7_b200", "200" }, { "ge7_b400", "400" }, { "ge7_b800", "800" },
                                    { "ge7_b1600", "1.6k" }, { "ge7_b3200", "3.2k" }, { "ge7_b6400", "6.4k" }, { "ge7_level", "VOLUME" } };
            case P::IR2:   return { { "ir2_gain", "GANHO" }, { "ir2_bass", "GRAVES" }, { "ir2_middle", "MÉDIOS" }, { "ir2_treble", "AGUDOS" },
                                    { "ir2_ambience", "AMBIÊNCIA" }, { "ir2_level", "VOLUME" }, { "ir2_type", "AMP/CAIXA" } };
            case P::OD1:   return { { "od1_level", "VOLUME" }, { "od1_drive", "DISTORÇÃO" } };
            case P::SD1:   return { { "sd1_level", "VOLUME" }, { "sd1_tone", "TOM" }, { "sd1_drive", "DISTORÇÃO" } };
            case P::SD1W:  return { { "sd1w_level", "VOLUME" }, { "sd1w_tone", "TOM" }, { "sd1w_drive", "DISTORÇÃO" } };
            case P::IR200: return { { "ir200_gain", "GANHO" }, { "ir200_bass", "GRAVES" }, { "ir200_middle", "MÉDIOS" }, { "ir200_treble", "AGUDOS" },
                                    { "ir200_ambience", "AMBIÊNCIA" }, { "ir200_ir_mix", "MISTURA IR" }, { "ir200_level", "VOLUME" }, { "ir200_amp_type", "AMP" } };
            case P::NAM:   return { { "nam_input_db", "ENTRADA" }, { "nam_bass", "GRAVES" }, { "nam_mid", "MÉDIOS" }, { "nam_treble", "AGUDOS" }, { "nam_output_db", "SAÍDA" } };
            case P::Empty:
            case P::Count:
            default:       return {};
        }
    }

    static juce::String formatValue(const KnobControl& k)
    {
        if (k.param == nullptr)
            return {};
        const auto range = k.param->getNormalisableRange();
        const float v    = static_cast<float>(k.slider.getValue());
        // Graphic EQ faders: +/-15 dB around the centre, like the pedal's scale.
        if (k.param->getParameterID().startsWith("ge7_") || k.param->getParameterID().startsWith("geb7_"))
        {
            const float db = (v - 0.5f) * 30.0f;
            return (db > 0.05f ? "+" : "") + juce::String(db, 1) + " dB";
        }
        // 0..1 knobs read like the pedal's own 0..10 scale; others use the parameter's text (dB, Hz).
        if (juce::approximatelyEqual (range.start, 0.0f) && juce::approximatelyEqual (range.end, 1.0f))
            return juce::String(v * 10.0f, 1);
        return k.param->getText(k.param->convertTo0to1(v), 8) + (k.param->getLabel().isNotEmpty() ? " " + k.param->getLabel() : juce::String());
    }

    [[nodiscard]] bool isOn() const
    {
        if (meta == nullptr)
            return false;
        if (const auto* p = apvts.getRawParameterValue(meta->bypassParamId))
        {
            const float v = p->load(std::memory_order_relaxed);
            return (pedal == BossBD2Sim::PedalID::NAM) ? (v >= 0.5f) : (v < 0.5f);
        }
        return false;
    }

    void togglePower()
    {
        if (meta == nullptr)
            return;
        if (auto* p = apvts.getParameter(meta->bypassParamId))
        {
            const float next = p->getValue() < 0.5f ? 1.0f : 0.0f;
            p->beginChangeGesture();
            p->setValueNotifyingHost(next);
            p->endChangeGesture();
        }
        refreshPower();
    }

    void refreshPower()
    {
        const bool on = isOn();
        const auto accent = meta != nullptr ? juce::Colour(meta->accentArgb) : juce::Colour(0xff5b9aff);
        knobLnf.accent = on ? accent : juce::Colour(0xff4a525e);
        powerBtn.setButtonText(on ? "LIGADO" : "DESLIGADO");
        powerBtn.setColour(juce::TextButton::buttonColourId, on ? juce::Colour(0xff1f5c39) : juce::Colour(0xff2a2f38));
        powerBtn.setColour(juce::TextButton::textColourOffId, on ? juce::Colour(0xffc6ffe0) : juce::Colour(0xffaab4c2));
        lastOn = on;
    }

    void timerCallback() override
    {
        if (isOn() != lastOn)
        {
            refreshPower();
            repaint();
        }
        refreshPx1Labels();
    }

    // The PX-1's three knobs change meaning with the selected effect.
    void refreshPx1Labels()
    {
        if (pedal != BossBD2Sim::PedalID::PX1 || knobs.size() < 3)
            return;
        const auto* p = apvts.getRawParameterValue("px1_model");
        const int model = p != nullptr ? juce::jlimit(0, 8, juce::roundToInt(p->load(std::memory_order_relaxed))) : 0;
        const auto& info = kPX1ModelCatalog[static_cast<std::size_t>(model)];
        const char* names[3] = { info.p1Name, info.p2Name, info.p3Name };
        bool changed = false;
        for (std::size_t i = 0; i < 3; ++i)
        {
            const auto label = juce::String::fromUTF8(names[i]).isEmpty() ? juce::String("-") : juce::String::fromUTF8(names[i]);
            if (knobs[i]->label != label)
            {
                knobs[i]->label = label;
                changed = true;
            }
            knobs[i]->slider.setEnabled(i < 2 || info.numDials >= 3);
        }
        if (changed)
            repaint();
    }

    void clearControls()
    {
        for (auto& k : knobs)
        {
            k->attachment.reset();
            k->slider.setLookAndFeel(nullptr);
        }
        knobs.clear();
        for (auto& c : choices)
            c->attachment.reset();
        choices.clear();
        displayBtnAttachments.clear();
        displayBtns.clear();
    }

    juce::AudioProcessorValueTreeState& apvts;
    BossBD2Sim::PedalID pedal = BossBD2Sim::PedalID::Empty;
    const BossBD2Sim::PedalMetadata* meta = nullptr;
    QuickKnobLnf knobLnf;
    std::vector<std::unique_ptr<KnobControl>> knobs;
    std::vector<std::unique_ptr<ChoiceControl>> choices;
    juce::TextButton closeBtn, soloBtn, powerBtn;
    std::vector<std::unique_ptr<juce::TextButton>> displayBtns;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> displayBtnAttachments;
    juce::Rectangle<int> displayArea;
    int knobCellW = 100;
    int eqDragBand = -1;
    juce::Rectangle<float> panelRegion;
    std::vector<PanelTarget> panelTargets;
    juce::Component* dragTarget  = nullptr;
    juce::Component* hoverTarget = nullptr;
    double dragStartValue = 0.0;
    double eqDragStartValue = 0.0;
    bool lastOn = false;
};

} // namespace BossBD2Sim::UI
