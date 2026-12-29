#pragma once

#include "ControlHelp.h"

#include "../DSP/PedalID.h"
#include "ExtraPedalUI.h"
#include "PtBR.h"
#include "BD2LookAndFeel.h"
#include "BossHandelFont.h"
#include "GraphicEQSliderBank.h"
#include "JLogo.h"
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
        closeBtn.setTooltip(juce::String::fromUTF8("FECHAR\nFechar o editor."));
        closeBtn.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible(closeBtn);

        styleButton(soloBtn, juce::Colour(0xff1e3754), juce::Colour(0xffd2e8ff));
        soloBtn.setButtonText("ABRIR SOZINHO");
        soloBtn.setTooltip(juce::String::fromUTF8("ABRIR SOZINHO\nAbre este pedal em tela cheia, com todos os controles do original."));
        soloBtn.onClick = [this] { if (onOpenSolo) onOpenSolo(pedal); };
        addAndMakeVisible(soloBtn);

        powerBtn.setTooltip(juce::String::fromUTF8("PEDAL\nLiga ou desliga o pedal, como pisar no botão dele."));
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
            case P::RC5:   return { kLooperLcd[0] - 1.0f, kLooperLcd[1] - 1.0f, kLooperLcd[2] + 2.0f, kLooperLcd[3] + 2.0f };
            case P::EX4:   return { kEx4Lcd[0] - 1.0f, kEx4Lcd[1] - 1.0f, kEx4Lcd[2] + 2.0f, kEx4Lcd[3] + 2.0f };
            default:       return {};
        }
    }

    [[nodiscard]] bool hasDisplay() const noexcept { return !displayArea.isEmpty(); }
    [[nodiscard]] static bool pedalHasDisplay(BossBD2Sim::PedalID id) noexcept { return !displayRegionFor(id).isEmpty(); }
    // Pedals with a screen use a taller panel so the display can be shown big.
    [[nodiscard]] bool wantsTallLayout() const noexcept { return pedalHasDisplay(pedal); }
    [[nodiscard]] juce::Rectangle<int> getDisplayArea() const noexcept { return displayArea; }
    [[nodiscard]] juce::Rectangle<float> getDisplaySource() const noexcept { return regionForCurrent(); }

    // Every other pedal is shown as its own faceplate: the editor takes the pedal's colour,
    // with its name printed as on the pedal, the indicator LED, its knobs laid out across the
    // panel (meters and the EQ faders where the pedal has them).
    [[nodiscard]] bool isFaceMode() const noexcept { return meta != nullptr && !pedalHasDisplay(pedal); }

    // Gain-reduction meter value for CP-1X / BC-1X / NS-1X, in the board meter's units.
    std::function<float()> getMeterValue;
    // Block of the EX-4 that is under its knobs.
    std::function<int()> getSelectedBlock;

    void showPedal(BossBD2Sim::PedalID id)
    {
        const int block = id == BossBD2Sim::PedalID::EX4 && getSelectedBlock ? getSelectedBlock() : 0;
        if (id == pedal && !knobs.empty() && block == ex4Block)
            return;
        ex4Block = block;

        clearControls();
        pedal = id;
        meta  = BossBD2Sim::getPedalMetadata(id);
        const auto face = faceFor(id);

        for (const auto& spec : id == BossBD2Sim::PedalID::EX4 ? getEx4Specs(ex4Block) : getSpecs(id))
        {
            auto* param = apvts.getParameter(spec.paramId);
            if (param == nullptr)
                continue;

            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(param))
            {
                auto c = std::make_unique<ChoiceControl>();
                c->label = juce::String::fromUTF8(spec.label);
                for (int i = 0; i < choice->choices.size(); ++i)
                    c->box.addItem(BossBD2Sim::ptbr::choiceFor(spec.paramId, choice->choices[i]), i + 1);
                c->box.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff11151b));
                c->box.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff2f3742));
                c->box.setColour(juce::ComboBox::textColourId, juce::Colour(0xffe8eef6));
                c->box.setColour(juce::ComboBox::arrowColourId, juce::Colour(0xff9aa6b8));
                c->attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, spec.paramId, c->box);
                c->box.setTooltip(ControlHelp::tipFor(spec.paramId));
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
                k->slider.setLookAndFeel(isFaceMode() ? static_cast<juce::LookAndFeel*>(&faceLnf) : &knobLnf);
                BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(k->slider, face.knob);
                k->slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
                k->slider.setDoubleClickReturnValue(true, param->convertFrom0to1(param->getDefaultValue()));
                {
                    auto tip = ControlHelp::tipFor(spec.paramId);
                    if (tip.isEmpty())
                        tip = k->label;
                    k->slider.setTooltip(tip + juce::String::fromUTF8(" Duplo clique volta ao padrão."));
                    k->slider.getProperties().set("paramId", juce::String(spec.paramId));
                }
                k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, spec.paramId, k->slider);
                k->slider.onValueChange = [this] { repaint(); };
                addAndMakeVisible(k->slider);
                knobs.push_back(std::move(k));
            }
        }

        // The equalizers keep their faders: a fader bank on the pedal's dark fader panel.
        if (id == BossBD2Sim::PedalID::GE7 || id == BossBD2Sim::PedalID::GEB7)
        {
            const bool bass = id == BossBD2Sim::PedalID::GEB7;
            eqBank = bass ? std::make_unique<GraphicEQSliderBank>(apvts,
                                std::array<const char*, 8> { "geb7_b50", "geb7_b120", "geb7_b400", "geb7_b500", "geb7_b800", "geb7_b4500", "geb7_b10000", "geb7_level" },
                                std::array<const char*, 8> { "50", "120", "400", "500", "800", "4.5k", "10k", "Volume" }, true)
                          : std::make_unique<GraphicEQSliderBank>(apvts,
                                std::array<const char*, 8> { "ge7_b100", "ge7_b200", "ge7_b400", "ge7_b800", "ge7_b1600", "ge7_b3200", "ge7_b6400", "ge7_level" },
                                std::array<const char*, 8> { "100", "200", "400", "800", "1.6k", "3.2k", "6.4k", "Volume" }, false);
            eqBank->setAccent(juce::Colour(0xffff7a45));
            addAndMakeVisible(*eqBank);
            for (auto& k : knobs)
                k->slider.setVisible(false);
        }

        // A pedal with no knobs (DC-2W) gets its mode selector as a row of buttons on the face.
        if (isFaceMode() && knobs.empty() && !choices.empty())
        {
            faceModeChoice = choices.back().get();
            faceModeChoice->box.setVisible(false);
            auto* param = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(getSpecs(id).back().paramId));
            for (int i = 0; param != nullptr && i < param->choices.size(); ++i)
            {
                auto b = std::make_unique<juce::TextButton>(BossBD2Sim::ptbr::choice(param->choices[i]));
                b->setWantsKeyboardFocus(false);
                b->setMouseCursor(juce::MouseCursor::PointingHandCursor);
                b->setClickingTogglesState(false);
                b->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff26282c));
                b->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xfff2f3f5));
                b->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe8eaee));
                b->setColour(juce::TextButton::textColourOnId, juce::Colour(0xff17191d));
                b->onClick = [this, i] { faceModeChoice->box.setSelectedItemIndex(i, juce::sendNotificationSync); refreshFaceModeButtons(); };
                addAndMakeVisible(*b);
                faceModeBtns.push_back(std::move(b));
            }
            refreshFaceModeButtons();
        }

        buildDisplayButtons();
        refreshPower();
        refreshPx1Labels();
        ex4Type = -1;
        refreshEx4Knobs();
        resized();
        repaint();
    }

    void setVisible(bool shouldBeVisible) override
    {
        juce::Component::setVisible(shouldBeVisible);
        if (shouldBeVisible)
            startTimerHz(24);
        else
            stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        if (isFaceMode())
        {
            paintFace(g);
            return;
        }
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


        // Knob captions and values
        for (const auto& k : knobs)
        {
            if (k->label.isEmpty())
                continue;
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
        if (isFaceMode())
            layoutFace();
        else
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
        setMouseCursor(eqBandAt(e.getPosition().toFloat()) >= 0 ? juce::MouseCursor::UpDownResizeCursor
                                                                 : (pedal == BossBD2Sim::PedalID::IR200 && displayArea.contains(e.getPosition())
                                                                        ? juce::MouseCursor::PointingHandCursor
                                                                        : juce::MouseCursor::NormalCursor));
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (pedal == BossBD2Sim::PedalID::EX4 && displayArea.contains(e.getPosition()) && onDisplayAction)
        {
            const auto lcd = artToDisplay({ kEx4Lcd[0], kEx4Lcd[1], kEx4Lcd[2], kEx4Lcd[3] });
            const auto pt  = (e.position - lcd.getPosition()) * (kEx4Lcd[2] / std::max(1.0f, lcd.getWidth()));
            if (const int hit = ex4TouchAt(pt, Ex4Model(apvts).structure()); hit >= 0)
                onDisplayAction(pedal, hit, hit == kEx4TouchName && displayBtns.size() > 4 ? static_cast<juce::Component&>(*displayBtns[4]) : *this);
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
            onDisplayAction(pedal, pedal == BossBD2Sim::PedalID::RC5 ? 4 : 0, *this); // the looper opens its menu
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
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

    void mouseUp(const juce::MouseEvent&) override
    {
        if (eqDragBand >= 0)
            if (auto* k = eqKnob(eqDragBand))
                k->param->endChangeGesture();
        eqDragBand = -1;
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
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
        return displayRegionFor(pedal);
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

    // How a pedal looks on its faceplate: body colour (as drawn on the board), the name printed
    // on it, the knob style it uses and the gain-reduction meter it has, if any.
    struct Face
    {
        juce::Colour body { 0xff3a3f47 };
        const char* name = "";
        BossBD2Sim::UI::BD2LookAndFeel::KnobStyle knob = BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap;
        int meterLeds = 0;
    };
    static Face faceFor(BossBD2Sim::PedalID id) noexcept
    {
        using P  = BossBD2Sim::PedalID;
        using KS = BossBD2Sim::UI::BD2LookAndFeel::KnobStyle;
        switch (id)
        {
            case P::XS1:  return { juce::Colour(0xff2682c8), "Transpositor Polifônico", KS::BossFlatBlackRed };
            case P::MO2:  return { juce::Colour(0xff72a9e0), "Multi Harmônicos", KS::BossFlatSilver };
            case P::CP1X: return { juce::Colour(0xff0b74b8), "Compressor", KS::BossFlatSilver, 11 };
            case P::BP1W: return { juce::Colour(0xffd8cfbd), "Booster / Pré-amp", KS::BossBlackSilverCap };
            case P::BD2W: return { juce::Colour(0xff0e6ac2), "Drive de Blues", KS::BossWazaStandard };
            case P::CE2W: return { juce::Colour(0xff2e8394), "Chorus", KS::BossBlackSilverCap };
            case P::DC2W: return { juce::Colour(0xffb28ce8), "Dimension C", KS::BossBlackSilverCap };
            case P::RT2:  return { juce::Colour(0xffd8ceb8), "Caixa Rotativa", KS::BossBlackSilverCap };
            case P::DM2W: return { juce::Colour(0xffd8404f), "Delay", KS::BossBlackSilverCap };
            case P::RV6:  return { juce::Colour(0xff8d949c), "Reverb", KS::BossFlatBlackRed };
            case P::AC2:  return { juce::Colour(0xffe6a422), "Simulador de Violão", KS::BossFlatSilver };
            case P::BC1X: return { juce::Colour(0xff178e5f), "Comp. de Baixo", KS::BossFlatSilver, 14 };
            case P::BB1X: return { juce::Colour(0xff2d3036), "Drive de Baixo", KS::BossBlackSilverCap };
            case P::OC2:  return { juce::Colour(0xff7a4d31), "Oitavador", KS::BossBlackSilverCap };
            case P::GEB7: return { juce::Colour(0xff9aa0a8), "Equalizador de Baixo", KS::BossBlackSilverCap };
            case P::CEB3: return { juce::Colour(0xff5e85a8), "Chorus de Baixo", KS::BossFlatSilver };
            case P::NS1X: return { juce::Colour(0xffe2e1dc), "Supressor de Ruído", KS::BossFlatSilver, 11 };
            case P::GE7:  return { juce::Colour(0xffd4d1c8), "Equalizador", KS::BossBlackSilverCap };
            case P::IR2:  return { juce::Colour(0xff56606b), "Amp e Caixa", KS::BossBlackSilverCap };
            case P::OD1:  return { juce::Colour(0xfff2ce36), "OverDrive", KS::BossBlackSilverCap };
            case P::SD1:  return { juce::Colour(0xfff2ce36), "Super OverDrive", KS::BossBlackSilverCap };
            case P::SD1W: return { juce::Colour(0xfff2ce36), "Super OverDrive", KS::BossBlackSilverCap };
            default:      break;
        }
        if (const auto* x = BossBD2Sim::getExtraPedalSpec(id))
            return { juce::Colour(x->body), x->fullName,
                     x->knob == BossBD2Sim::ExtraKnob::FlatSilver ? KS::BossFlatSilver
                     : x->knob == BossBD2Sim::ExtraKnob::FlatBlackRed ? KS::BossFlatBlackRed : KS::BossBlackSilverCap };
        return {};
    }
    void refreshFaceModeButtons()
    {
        if (faceModeChoice == nullptr)
            return;
        const int sel = faceModeChoice->box.getSelectedItemIndex();
        for (int i = 0; i < static_cast<int>(faceModeBtns.size()); ++i)
            faceModeBtns[static_cast<std::size_t>(i)]->setToggleState(i == sel, juce::dontSendNotification);
    }

    [[nodiscard]] juce::Colour faceInk() const noexcept
    {
        return faceFor(pedal).body.getPerceivedBrightness() > 0.62f ? juce::Colour(0xff17191d) : juce::Colour(0xfff4f6f8);
    }

    // Faceplate layout: name block on the left, knobs spread over the middle (labels above,
    // values below), meter under them, selectors and buttons in the right column.
    void layoutFace()
    {
        layoutRightColumn();
        const int w = getWidth(), h = getHeight();
        const int ax0 = 236, ax1 = w - 186;
        const auto face = faceFor(pedal);
        faceMeterArea = {};
        faceEqArea    = {};
        faceKnobArea  = { ax0, 34, ax1 - ax0, h - 44 };

        if (eqBank != nullptr)
        {
            faceEqArea = juce::Rectangle<int>(ax0, 34, ax1 - ax0, h - 48).withSizeKeepingCentre(std::min(ax1 - ax0, 560), h - 48);
            eqBank->setBounds(faceEqArea.reduced(16, 10));
            return;
        }
        if (face.meterLeds > 0)
        {
            const int mw = face.meterLeds * 20 + 16;
            faceMeterArea = { (ax0 + ax1 - mw) / 2, h - 34, mw, 22 };
        }
        if (!faceModeBtns.empty())
        {
            const int nb = static_cast<int>(faceModeBtns.size());
            const int bw = std::min(96, (ax1 - ax0) / nb - 12);
            const int x0 = (ax0 + ax1 - (bw + 12) * nb + 12) / 2;
            for (int i = 0; i < nb; ++i)
                faceModeBtns[static_cast<std::size_t>(i)]->setBounds(x0 + i * (bw + 12), h / 2 - 22, bw, 52);
        }
        const int n = static_cast<int>(knobs.size());
        if (n == 0)
            return;
        const int areaW  = ax1 - ax0;
        const int cellW  = std::min(150, areaW / n);
        const int top    = 58;
        const int bottom = (faceMeterArea.isEmpty() ? h - 30 : faceMeterArea.getY() - 22);
        const int dia    = juce::jlimit(40, 96, std::min(cellW - 30, bottom - top));
        knobCellW = cellW;
        const int rowX = ax0 + (areaW - cellW * n) / 2;
        for (int i = 0; i < n; ++i)
            knobs[static_cast<std::size_t>(i)]->slider.setBounds(rowX + i * cellW + (cellW - dia) / 2, top + (bottom - top - dia) / 2, dia, dia);
    }

    void paintFace(juce::Graphics& g)
    {
        const auto b    = getLocalBounds().toFloat();
        const auto face = faceFor(pedal);
        const auto ink  = faceInk();
        const bool on   = isOn();

        // Body: painted metal in the pedal's colour with a soft top light and a bevel.
        g.setColour(juce::Colour(0xaa000000));
        g.fillRoundedRectangle(b.translated(0.0f, 3.0f), 12.0f);
        juce::ColourGradient body(face.body.brighter(0.10f), 0.0f, b.getY(), face.body.darker(0.18f), 0.0f, b.getBottom(), false);
        g.setGradientFill(body);
        g.fillRoundedRectangle(b, 12.0f);
        juce::ColourGradient sheen(juce::Colour(0x1effffff), b.getX(), b.getY(), juce::Colour(0x00ffffff), b.getX() + b.getWidth() * 0.45f, b.getBottom(), false);
        g.setGradientFill(sheen);
        g.fillRoundedRectangle(b, 12.0f);
        g.setColour(juce::Colour(0x50ffffff));
        g.drawRoundedRectangle(b.reduced(1.5f), 11.0f, 1.0f);
        g.setColour(juce::Colour(0x90000000));
        g.drawRoundedRectangle(b.reduced(0.5f), 12.0f, 1.0f);

        // Name block, printed as on the pedal.
        const float nameW = 196.0f;
        g.setColour(ink.withAlpha(0.6f));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(juce::String::fromUTF8(BossBD2Sim::categoryDisplayName(meta->category)), 22, 14, 200, 14, juce::Justification::centredLeft, false);
        const auto name = juce::String::fromUTF8(face.name);
        float capH = 30.0f;
        float y    = 44.0f;
        const float oneLine = std::min(30.0f, 30.0f * nameW / std::max(1.0f, HandelFont::measureWidth(name, 30.0f)));
        if (oneLine < 19.0f && name.containsChar(' '))
        {
            // Two lines, broken at the space that balances them, both at the same size.
            juce::String l1, l2;
            float best = 1.0e9f;
            for (int i = name.indexOfChar(' '); i >= 0; i = name.indexOfChar(i + 1, ' '))
            {
                const auto a = name.substring(0, i), c = name.substring(i + 1);
                const float wMax = std::max(HandelFont::measureWidth(a, 25.0f), HandelFont::measureWidth(c, 25.0f));
                if (wMax < best) { best = wMax; l1 = a; l2 = c; }
            }
            capH = 25.0f * std::min(1.0f, nameW / best);
            HandelFont::drawText(g, l1, 22.0f, y, capH, ink);
            y += capH * 1.35f;
            HandelFont::drawText(g, l2, 22.0f, y, capH, ink);
        }
        else
        {
            HandelFont::drawText(g, name, 22.0f, y + (30.0f - oneLine) * 0.5f, oneLine, ink, juce::Justification::centredLeft, nameW);
        }
        y += capH * 1.45f;
        HandelFont::drawText(g, meta->shortName, 22.0f, y, 17.0f, ink, juce::Justification::centredRight, nameW);
        JLogo::drawEmblem(g, { 22.0f, static_cast<float>(getHeight()) - 72.0f, 26.0f, 26.0f }, ink.withAlpha(0.8f), false, 1.2f);
        g.setColour(ink.withAlpha(0.7f));
        g.setFont(juce::Font(juce::FontOptions(11.0f)));
        g.drawFittedText(juce::String::fromUTF8(meta->subtitle), 22, getHeight() - 40, 200, 28, juce::Justification::bottomLeft, 2, 0.85f);

        // Indicator LED at the top of the control area.
        {
            const juce::Point<float> led(static_cast<float>(faceKnobArea.getCentreX()), 19.0f);
            const auto lc = juce::Colour(0xffff2a1f);
            g.setColour(juce::Colour(0x70000000));
            g.fillEllipse(led.x - 7.5f, led.y - 7.0f, 15.0f, 15.0f);
            if (on)
            {
                juce::ColourGradient glow(lc.withAlpha(0.55f), led.x, led.y, lc.withAlpha(0.0f), led.x + 16.0f, led.y, true);
                g.setGradientFill(glow);
                g.fillEllipse(led.x - 16.0f, led.y - 16.0f, 32.0f, 32.0f);
            }
            juce::ColourGradient lens(on ? lc.brighter(0.5f) : juce::Colour(0xff5a1712), led.x - 2.0f, led.y - 2.0f,
                                      on ? lc.darker(0.2f) : juce::Colour(0xff250806), led.x + 4.0f, led.y + 4.0f, true);
            g.setGradientFill(lens);
            g.fillEllipse(led.x - 5.5f, led.y - 5.5f, 11.0f, 11.0f);
            g.setColour(juce::Colour(0x90ffffff));
            g.fillEllipse(led.x - 3.0f, led.y - 3.6f, 3.0f, 2.0f);
            g.setColour(ink.withAlpha(0.75f));
            g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
            g.drawText("INDICADOR", juce::Rectangle<float>(led.x + 12.0f, led.y - 6.0f, 80.0f, 12.0f), juce::Justification::centredLeft, false);
        }

        // Fader panel for the equalizers, dark as on the pedals.
        if (!faceEqArea.isEmpty())
        {
            const auto r = faceEqArea.toFloat();
            g.setColour(juce::Colour(0x50ffffff));
            g.fillRoundedRectangle(r.translated(0.0f, 1.0f), 8.0f);
            juce::ColourGradient panel(juce::Colour(0xff2a2c30), 0.0f, r.getY(), juce::Colour(0xff141518), 0.0f, r.getBottom(), false);
            g.setGradientFill(panel);
            g.fillRoundedRectangle(r, 8.0f);
            g.setColour(juce::Colour(0xa0000000));
            g.drawRoundedRectangle(r, 8.0f, 1.0f);
        }

        // Knob labels above, values below, in the pedal's ink.
        if (eqBank == nullptr)
            for (const auto& k : knobs)
            {
                const auto r = k->slider.getBounds();
                const int lw = knobCellW - 6;
                g.setColour(ink);
                g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
                g.drawFittedText(k->label, r.getCentreX() - lw / 2, r.getY() - 20, lw, 14, juce::Justification::centred, 1, 0.6f);
                g.setColour(ink.withAlpha(0.8f));
                g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
                g.drawText(formatValue(*k), r.getCentreX() - lw / 2, r.getBottom() + 4, lw, 14, juce::Justification::centred, false);
            }

        // Gain-reduction meter: a dark strip of LEDs lighting from the right, as on the pedal.
        if (!faceMeterArea.isEmpty())
        {
            const auto r = faceMeterArea.toFloat();
            g.setColour(juce::Colour(0xff0d0e10));
            g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
            g.setColour(juce::Colour(0x40ffffff));
            g.drawRoundedRectangle(r.reduced(0.5f), r.getHeight() * 0.5f, 1.0f);
            const int n = face.meterLeds;
            const float v = (on && getMeterValue) ? getMeterValue() : 0.0f;
            const float norm = juce::jlimit(0.0f, 1.0f, v / 14.0f);
            const int lit = juce::jlimit(0, n, juce::roundToInt(std::pow(norm, 0.72f) * static_cast<float>(n)));
            for (int i = 0; i < n; ++i)
            {
                const float cx = r.getX() + 18.0f + static_cast<float>(i) * 20.0f - 2.0f;
                const float cy = r.getCentreY();
                const auto c = i == 0 ? juce::Colour(0xffff3228) : (i <= 3 ? juce::Colour(0xffff9f1c) : juce::Colour(0xff2eff6e));
                const bool isLit = i >= n - lit;
                if (isLit)
                {
                    g.setColour(c.withAlpha(0.45f));
                    g.fillEllipse(cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);
                }
                g.setColour(isLit ? c : c.withAlpha(0.22f));
                g.fillEllipse(cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
            }
        }

        if (faceModeChoice != nullptr)
        {
            g.setColour(ink.withAlpha(0.85f));
            g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
            const auto r0 = faceModeBtns.front()->getBounds().getUnion(faceModeBtns.back()->getBounds());
            g.drawText(faceModeChoice->label, r0.getX(), r0.getY() - 22, r0.getWidth(), 16, juce::Justification::centred, false);
        }
        for (const auto& c : choices)
        {
            if (!c->box.isVisible())
                continue;
            const auto r = c->box.getBounds();
            g.setColour(ink.withAlpha(0.85f));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText(c->label, r.getX(), r.getY() - 15, r.getWidth(), 13, juce::Justification::centredLeft, false);
        }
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
        const int maxW     = 400;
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
            // (one-character arrow buttons count as a short word)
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
        const bool multi = pedal == BossBD2Sim::PedalID::EX4; // 3 + 3 as on the pedal, volume on the right
        const int cellW = std::min(120, areaW / cols);
        const int cellH = (h - 16) / rows;
        const int dia   = juce::jlimit(34, 74, std::min(cellW - 24, cellH - 44));
        knobCellW       = cellW;
        for (int i = 0; i < n; ++i)
        {
            const int r       = multi ? (i < 3 || i == 6 ? 0 : 1) : i / cols;
            const int inRow   = multi ? cols : std::min(cols, n - r * cols);
            const int c       = multi ? (i == 6 ? 3 : i % 3) : i % cols;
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
                     { "AMBIÊNCIA", "Alterna o tipo de ambiência: sala, estúdio e salão.", nullptr },
                     { "\xe2\x96\xbc", "Memória anterior (como o footswitch \xe2\x96\xbc do pedal).", nullptr },
                     { "\xe2\x96\xb2", "Próxima memória (como o footswitch \xe2\x96\xb2 do pedal).", nullptr } };
        else if (pedal == P::NAM)
            defs = { { "<", "Captura .nam anterior.", nullptr },
                     { "CAPTURAS .NAM", "Escolher ou carregar uma captura .nam.", nullptr },
                     { ">", "Próxima captura .nam.", nullptr },
                     { "GATE", "Liga ou desliga o noise gate de entrada.", "nam_gate_enabled" },
                     { "EQ", "Liga ou desliga o equalizador depois da captura.", "nam_eq_enabled" } };

        else if (pedal == P::RC5)
            defs = { { "GRAVAR/TOCAR", "Grava, toca e sobrepõe, como pisar no pedal.", nullptr },
                     { "PARAR", "Para o loop.", nullptr },
                     { "DESFAZER", "Tira a última camada, ou traz de volta.", nullptr },
                     { "APAGAR", "Apaga o loop inteiro.", nullptr },
                     { "MEMÓRIAS", "As 99 memórias e todos os ajustes do pedal.", nullptr } };

        else if (pedal == P::EX4)
            defs = { { "FX1", "Escolhe o bloco 1. Outro toque liga ou desliga.", nullptr },
                     { "FX2", "Escolhe o bloco 2. Outro toque liga ou desliga.", nullptr },
                     { "FX3", "Escolhe o bloco 3. Outro toque liga ou desliga.", nullptr },
                     { "FX4", "Escolhe o bloco 4. Outro toque liga ou desliga.", nullptr },
                     { "TROCAR EFEITO", "Abre a lista de efeitos para o bloco escolhido.", nullptr } };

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
            case P::RC5:   return { { "rc5_level", "NÍVEL DO LOOP" }, { "rc5_rhythm_level", "NÍVEL DO RITMO" }, { "rc5_tempo", "TEMPO" }, { "rc5_reverb", "REVERB DO RITMO" },
                                    { "rc5_rhythm", "RITMO" }, { "rc5_beat_pattern", "LEVADA" }, { "rc5_kit", "KIT" } };
            default:       break;
        }
        std::vector<Spec> specs;
        if (const auto* x = BossBD2Sim::getExtraPedalSpec(id))
            for (int i = 0; i < x->numParams; ++i)
                if (const auto& q = x->params[static_cast<std::size_t>(i)]; q.kind != BossBD2Sim::ExtraParamKind::Button)
                    specs.push_back({ q.id, q.label });
        return specs;
    }

    juce::String formatValue(const KnobControl& k) const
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
        if (const auto text = extraValueText(apvts, k.param->getParameterID(), v); text.isNotEmpty())
            return text;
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
        if (pedal == BossBD2Sim::PedalID::EX4)
        {
            showPedal(pedal); // another block may have been chosen on the pedal
            refreshEx4Knobs();
        }
        refreshFaceModeButtons();
        if (isFaceMode() && getMeterValue && !faceMeterArea.isEmpty())
            repaint(faceMeterArea.expanded(6));
    }

    // One block of the EX-4 at a time: its six knobs, then the pedal's volume and structure.
    static std::vector<Spec> getEx4Specs(int block)
    {
        static constexpr const char* kIds[4][6] = {
            { "ex4_b1_p1", "ex4_b1_p2", "ex4_b1_p3", "ex4_b1_p4", "ex4_b1_p5", "ex4_b1_p6" },
            { "ex4_b2_p1", "ex4_b2_p2", "ex4_b2_p3", "ex4_b2_p4", "ex4_b2_p5", "ex4_b2_p6" },
            { "ex4_b3_p1", "ex4_b3_p2", "ex4_b3_p3", "ex4_b3_p4", "ex4_b3_p5", "ex4_b3_p6" },
            { "ex4_b4_p1", "ex4_b4_p2", "ex4_b4_p3", "ex4_b4_p4", "ex4_b4_p5", "ex4_b4_p6" }
        };
        std::vector<Spec> specs;
        for (const char* id : kIds[juce::jlimit(0, 3, block)])
            specs.push_back({ id, "" });
        specs.push_back({ "ex4_level", "VOLUME GERAL" });
        specs.push_back({ "ex4_structure", "LIGAÇÃO DOS BLOCOS" });
        return specs;
    }

    // The effect in the block names its knobs; those it does not use disappear.
    void refreshEx4Knobs()
    {
        if (pedal != BossBD2Sim::PedalID::EX4 || knobs.size() < 7)
            return;
        const Ex4Model model(apvts);
        for (int b = 0; b < BossBD2Sim::kNumFxBlocks && b < static_cast<int>(displayBtns.size()); ++b)
        {
            auto& btn       = *displayBtns[static_cast<std::size_t>(b)];
            const auto tint = fxGroupColour(model.type(b).group);
            const bool on   = model.isOn(b);
            btn.setColour(juce::TextButton::buttonColourId, on ? tint.withMultipliedBrightness(0.85f) : juce::Colour(0xff222a36));
            btn.setColour(juce::TextButton::textColourOffId, on ? juce::Colour(0xff101318) : juce::Colour(0xffaab4c2));
        }
        if (std::exchange(ex4Type, model.typeIndex(ex4Block)) == model.typeIndex(ex4Block))
            return;
        for (int i = 0; i < BossBD2Sim::kFxKnobs; ++i)
        {
            auto& k       = *knobs[static_cast<std::size_t>(i)];
            const auto& q = model.knob(ex4Block, i);
            k.label       = q.label != nullptr ? juce::String::fromUTF8(q.label) : juce::String();
            k.slider.setVisible(q.label != nullptr);
            k.slider.setDoubleClickReturnValue(true, q.def);
            k.slider.setTooltip(ex4KnobTip(model, ex4Block, i) + juce::String::fromUTF8(" Duplo clique volta ao padrão."));
        }
        resized();
        repaint();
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
        faceModeBtns.clear();
        faceModeChoice = nullptr;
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
        eqBank.reset();
        faceModeBtns.clear();
        faceModeChoice = nullptr;
    }

    juce::AudioProcessorValueTreeState& apvts;
    BossBD2Sim::PedalID pedal = BossBD2Sim::PedalID::Empty;
    int ex4Block = 0, ex4Type = -1;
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
    BossBD2Sim::UI::BD2LookAndFeel faceLnf;
    std::unique_ptr<GraphicEQSliderBank> eqBank;
    juce::Rectangle<int> faceKnobArea, faceMeterArea, faceEqArea;
    ChoiceControl* faceModeChoice = nullptr;
    std::vector<std::unique_ptr<juce::TextButton>> faceModeBtns;
    double eqDragStartValue = 0.0;
    bool lastOn = false;
};

} // namespace BossBD2Sim::UI
