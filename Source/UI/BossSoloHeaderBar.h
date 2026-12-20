#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "BossHandelFont.h"
#include <cmath>
#include <functional>

namespace BossBD2Sim::UI
{

// Official Roland Cloud "BOSS Effects Pedals" Top Control Bar for the Solo Stage Column
// Seamlessly integrated into the dark #151821 -> #11141a vertical Solo frame (416 px wide):
// - Top-left: [b] BOSS Effects Pedals
// - Left: Black OLED pedal model + preset display with ▲/▼ steppers
// - Bottom-left: IN / OUT dark flat rotary knobs with live mint-green horizontal level meters
// - Right: 5-row integrated dark-slate tactile stack: ≡ Menu, ↱ Copy A↔B, A | B Compare, ↶ | ↷ Undo/Redo, PRO EDIT
class BossSoloHeaderBar : public juce::Component
{
public:
    std::function<void()> onPrevPedal;
    std::function<void()> onNextPedal;
    std::function<void()> onPedalTitleClick;
    std::function<void()> onPrevPreset;
    std::function<void()> onNextPreset;
    std::function<void()> onPresetTitleClick;
    std::function<void()> onMenuClick;
    std::function<void()> onCopyAB;
    std::function<void(int)> onSelectSlotAB; // 0 = A, 1 = B
    std::function<void()> onUndo;
    std::function<void()> onRedo;
    std::function<void()> onToggleProEdit;

    BossSoloHeaderBar(juce::AudioProcessorValueTreeState& apvtsRef)
    {
        auto configureFlatKnob = [this](juce::Slider& s, const juce::String& tip)
        {
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            s.setDoubleClickReturnValue(true, 0.0);
            s.setLookAndFeel(&knobLnf);
            s.setTooltip(tip);
            addAndMakeVisible(s);
        };

        configureFlatKnob(inKnob,  juce::String::fromUTF8 ("Input Trim (dB) — Ajusta o nível de entrada do pedal (duplo clique = 0 dB)."));
        configureFlatKnob(outKnob, juce::String::fromUTF8 ("Output Gain (dB) — Ajusta o nível de saída do pedal (duplo clique = 0 dB)."));

        inAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvtsRef, "inputTrim",  inKnob);
        outAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvtsRef, "outputGain", outKnob);

        auto configureBtn = [this](IconButton& b, IconButton::Kind k, const juce::String& tip, std::function<void()> cb)
        {
            b.kind = k;
            b.setTooltip(tip);
            b.onClick = std::move(cb);
            addAndMakeVisible(b);
        };

        configureBtn(pedalUpBtn,   IconButton::Kind::TriUp,    "Pedal Anterior",     [this] { if (onPrevPedal) onPrevPedal(); });
        configureBtn(pedalDownBtn, IconButton::Kind::TriDown,  juce::String::fromUTF8 ("Próximo Pedal"),      [this] { if (onNextPedal) onNextPedal(); });
        configureBtn(presetUpBtn,  IconButton::Kind::MiniUp,   "Preset Anterior",    [this] { if (onPrevPreset) onPrevPreset(); });
        configureBtn(presetDownBtn,IconButton::Kind::MiniDown, juce::String::fromUTF8 ("Próximo Preset"),     [this] { if (onNextPreset) onNextPreset(); });

        configureBtn(menuBtn,      IconButton::Kind::Menu,     "Menu do Pedal (Board, Trocar Pedal, Library)", [this] { if (onMenuClick) onMenuClick(); });
        configureBtn(copyAbBtn,    IconButton::Kind::CopyAB,   juce::String::fromUTF8 ("Copiar A ↔ B — Copia os ajustes do slot atual para o outro slot."), [this] { if (onCopyAB) onCopyAB(); });
        configureBtn(slotABtn,     IconButton::Kind::SlotA,    "Comparar Slot A",    [this] { if (onSelectSlotAB) onSelectSlotAB(0); });
        configureBtn(slotBBtn,     IconButton::Kind::SlotB,    "Comparar Slot B",    [this] { if (onSelectSlotAB) onSelectSlotAB(1); });
        configureBtn(undoBtn,      IconButton::Kind::Undo,     "Desfazer (Undo)",    [this] { if (onUndo) onUndo(); });
        configureBtn(redoBtn,      IconButton::Kind::Redo,     "Refazer (Redo)",     [this] { if (onRedo) onRedo(); });
        configureBtn(proEditBtn,   IconButton::Kind::ProEdit,  juce::String::fromUTF8 ("Pro Edit — Abre/fecha a barra de controles avançados (Stereo, Sync, Amp)."), [this] { if (onToggleProEdit) onToggleProEdit(); });

        slotABtn.isActive = true;
    }

    ~BossSoloHeaderBar() override
    {
        inKnob.setLookAndFeel(nullptr);
        outKnob.setLookAndFeel(nullptr);
    }

    void setPedalInfo(const juce::String& modelCode, const juce::String& pedalSubtitle)
    {
        if (pedalModel != modelCode || pedalSub != pedalSubtitle)
        {
            pedalModel = modelCode;
            pedalSub   = pedalSubtitle;
            repaint();
        }
    }

    void setPresetInfo(int index1Based, const juce::String& name)
    {
        const juce::String formatted = juce::String(index1Based) + ": " + name.toUpperCase();
        if (presetText != formatted)
        {
            presetText = formatted;
            repaint();
        }
    }

    void setCompareSlot(int activeSlot)
    {
        const bool aOn = (activeSlot == 0);
        if (slotABtn.isActive != aOn || slotBBtn.isActive != !aOn)
        {
            slotABtn.isActive = aOn;
            slotBBtn.isActive = !aOn;
            slotABtn.repaint();
            slotBBtn.repaint();
        }
    }

    void setUndoRedoAvailability(bool canUndo, bool canRedo)
    {
        if (undoBtn.isEnabledState != canUndo || redoBtn.isEnabledState != canRedo)
        {
            undoBtn.isEnabledState = canUndo;
            redoBtn.isEnabledState = canRedo;
            undoBtn.repaint();
            redoBtn.repaint();
        }
    }

    void setProEditActive(bool active)
    {
        if (proEditBtn.isActive != active)
        {
            proEditBtn.isActive = active;
            proEditBtn.repaint();
        }
    }

    void setLevels(float inLinear, float outLinear)
    {
        auto toNorm = [](float lin) noexcept -> float
        {
            const float db = juce::Decibels::gainToDecibels(std::max(1.0e-5f, lin), -60.0f);
            return juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 54.0f);
        };

        const float targetIn  = toNorm(inLinear);
        const float targetOut = toNorm(outLinear);

        inMeterNorm  = (targetIn  > inMeterNorm)  ? (inMeterNorm  * 0.35f + targetIn  * 0.65f) : (inMeterNorm  * 0.84f + targetIn  * 0.16f);
        outMeterNorm = (targetOut > outMeterNorm) ? (outMeterNorm * 0.35f + targetOut * 0.65f) : (outMeterNorm * 0.84f + targetOut * 0.16f);

        if (std::abs(inMeterNorm - lastPaintedIn) > 0.008f || std::abs(outMeterNorm - lastPaintedOut) > 0.008f)
        {
            lastPaintedIn  = inMeterNorm;
            lastPaintedOut = outMeterNorm;
            repaint(meterStripBounds);
        }
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        const auto pt = e.getPosition();
        if (pedalTitleHitRect.contains(pt))
        {
            if (onPedalTitleClick) onPedalTitleClick();
        }
        else if (presetTitleHitRect.contains(pt))
        {
            if (onPresetTitleClick) onPresetTitleClick();
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // 1. Seamlessly blended dark header cap matching the Solo vertical column (#171b24 -> #131720)
        juce::ColourGradient bgGrad(juce::Colour(0xff191d27), 0.0f, 0.0f,
                                    juce::Colour(0xff131720), 0.0f, bounds.getHeight(), false);
        g.setGradientFill(bgGrad);
        g.fillRoundedRectangle(bounds, 6.0f);

        // Subtle bottom divider separating header controls from the pedal stage below
        g.setColour(juce::Colour(0xff232a38));
        g.drawHorizontalLine(getHeight() - 1, 6.0f, bounds.getWidth() - 6.0f);

        // 2. Top-left "[b] BOSS Effects Pedals" brand signature
        drawBrandHeader(g, 10.0f, 6.0f, 13.5f);

        // 3. Recessed Black OLED Display (Model + Subtitle + Preset)
        const auto lcd = lcdRect.toFloat();
        g.setColour(juce::Colour(0xff090b0f));
        g.fillRoundedRectangle(lcd, 3.0f);
        g.setColour(juce::Colour(0xff252c3b));
        g.drawRoundedRectangle(lcd, 3.0f, 1.0f);

        const float divY = lcd.getY() + 36.0f;
        g.setColour(juce::Colour(0xff1c222e));
        g.drawHorizontalLine(juce::roundToInt(divY), lcd.getX() + 4.0f, lcd.getRight() - 4.0f);

        HandelFont::drawText(g, pedalModel,
                             lcd.getX() + 9.0f, lcd.getY() + 4.0f, 13.5f,
                             juce::Colour(0xfff4f7fc), juce::Justification::centredLeft,
                             lcd.getWidth() - 32.0f);

        HandelFont::drawText(g, pedalSub,
                             lcd.getX() + 9.0f, lcd.getY() + 20.5f, 10.8f,
                             juce::Colour(0xffced6e5), juce::Justification::centredLeft,
                             lcd.getWidth() - 32.0f);

        g.setColour(juce::Colour(0xffcfd8e8));
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 9.8f, juce::Font::bold)));
        g.drawText(presetText,
                   juce::roundToInt(lcd.getX() + 9.0f), juce::roundToInt(divY + 2.0f),
                   juce::roundToInt(lcd.getWidth() - 30.0f), 16,
                   juce::Justification::centredLeft, true);

        // 4. IN / OUT labels + live mint-green meters
        g.setColour(juce::Colour(0xff9aa5b8));
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 8.8f, juce::Font::bold)));
        g.drawText("IN",  10, 92, 18, 14, juce::Justification::centredLeft, false);
        g.drawText("OUT", 164, 92, 26, 14, juce::Justification::centredLeft, false);

        auto drawMeter = [&](juce::Rectangle<float> r, float norm)
        {
            g.setColour(juce::Colour(0xff090b10));
            g.fillRoundedRectangle(r, 2.0f);
            g.setColour(juce::Colour(0xff232a38));
            g.drawRoundedRectangle(r, 2.0f, 0.8f);

            const float fillW = (r.getWidth() - 2.0f) * juce::jlimit(0.0f, 1.0f, norm);
            if (fillW > 1.0f)
            {
                const juce::Colour barCol = (norm > 0.92f) ? juce::Colour(0xffff5252)
                                                           : juce::Colour(0xff2be8b5);
                g.setColour(barCol);
                g.fillRoundedRectangle(r.getX() + 1.0f, r.getY() + 1.0f, fillW, r.getHeight() - 2.0f, 1.5f);
            }
        };

        drawMeter(inMeterRect.toFloat(),  inMeterNorm);
        drawMeter(outMeterRect.toFloat(), outMeterNorm);
    }

    void resized() override
    {
        const int w = getWidth();
        const int rightColW = 76;
        const int rightX = w - rightColW - 10;
        const int lcdW = rightX - 18;

        lcdRect            = { 10, 24, lcdW, 56 };
        pedalTitleHitRect  = { 10, 24, lcdW - 22, 36 };
        presetTitleHitRect = { 10, 60, lcdW - 22, 20 };

        pedalUpBtn.setBounds(lcdRect.getRight() - 20, lcdRect.getY() + 3, 18, 15);
        pedalDownBtn.setBounds(lcdRect.getRight() - 20, lcdRect.getY() + 19, 18, 15);
        presetUpBtn.setBounds(lcdRect.getRight() - 18, lcdRect.getY() + 37, 16, 9);
        presetDownBtn.setBounds(lcdRect.getRight() - 18, lcdRect.getY() + 46, 16, 9);

        // IN / OUT knobs & meters row (y = 86..110)
        inKnob.setBounds(28, 87, 24, 24);
        inMeterRect = { 56, 96, 98, 6 };

        outKnob.setBounds(190, 87, 24, 24);
        outMeterRect = { 218, 96, lcdRect.getRight() - 218, 6 };
        meterStripBounds = { 54, 92, lcdRect.getRight() - 52, 14 };

        // Right 5-row tactile button stack (exact Roland Cloud layout, dark-slate integrated palette)
        const int halfW = (rightColW - 2) / 2;
        menuBtn.setBounds(rightX, 6, rightColW, 17);
        copyAbBtn.setBounds(rightX, 25, rightColW, 17);
        slotABtn.setBounds(rightX, 44, halfW, 17);
        slotBBtn.setBounds(rightX + halfW + 2, 44, rightColW - halfW - 2, 17);
        undoBtn.setBounds(rightX, 63, halfW, 17);
        redoBtn.setBounds(rightX + halfW + 2, 63, rightColW - halfW - 2, 17);
        proEditBtn.setBounds(rightX, 88, rightColW, 21);
    }

private:
    struct FlatDarkKnobLnf : public juce::LookAndFeel_V4
    {
        void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                              juce::Slider&) override
        {
            const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
            const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
            const float r  = static_cast<float>(std::min(width, height)) * 0.44f;

            g.setColour(juce::Colour(0xff090b10));
            g.fillEllipse(cx - r - 1.0f, cy - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);

            juce::ColourGradient capGrad(juce::Colour(0xff2c3342), cx - r * 0.5f, cy - r * 0.6f,
                                         juce::Colour(0xff161a24), cx + r * 0.5f, cy + r * 0.7f, false);
            g.setGradientFill(capGrad);
            g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);

            g.setColour(juce::Colour(0xff3e485c));
            g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.9f);

            const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
            const float px = cx + std::sin(angle) * (r * 0.72f);
            const float py = cy - std::cos(angle) * (r * 0.72f);
            const float ix = cx + std::sin(angle) * (r * 0.22f);
            const float iy = cy - std::cos(angle) * (r * 0.22f);

            g.setColour(juce::Colour(0xffd7deeb));
            g.drawLine(ix, iy, px, py, 1.5f);
        }
    };

    class IconButton : public juce::Button
    {
    public:
        enum class Kind { Menu, CopyAB, SlotA, SlotB, Undo, Redo, ProEdit, TriUp, TriDown, MiniUp, MiniDown };
        Kind kind = Kind::Menu;
        bool isActive = false;
        bool isEnabledState = true;

        IconButton() : juce::Button({}) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

        void paintButton(juce::Graphics& g, bool highlighted, bool down) override
        {
            const auto r = getLocalBounds().toFloat();

            if (kind == Kind::TriUp || kind == Kind::TriDown || kind == Kind::MiniUp || kind == Kind::MiniDown)
            {
                const float cx = r.getCentreX();
                const float cy = r.getCentreY();
                const bool isMini = (kind == Kind::MiniUp || kind == Kind::MiniDown);
                const float hw = isMini ? 3.0f : 3.8f;
                const float hh = isMini ? 2.2f : 3.0f;
                const bool up = (kind == Kind::TriUp || kind == Kind::MiniUp);

                juce::Path tri;
                if (up)
                {
                    tri.startNewSubPath(cx, cy - hh);
                    tri.lineTo(cx + hw, cy + hh);
                    tri.lineTo(cx - hw, cy + hh);
                }
                else
                {
                    tri.startNewSubPath(cx - hw, cy - hh);
                    tri.lineTo(cx + hw, cy - hh);
                    tri.lineTo(cx, cy + hh);
                }
                tri.closeSubPath();
                g.setColour(highlighted ? juce::Colour(0xffffffff) : juce::Colour(0xff8c96a8));
                g.fillPath(tri);
                return;
            }

            // Integrated dark-slate tactile button matching #11141a / #171b24 Solo frame
            juce::Colour topCol = isActive ? juce::Colour(0xff1e3552) : juce::Colour(0xff232834);
            juce::Colour botCol = isActive ? juce::Colour(0xff16283f) : juce::Colour(0xff191d27);
            if (down)
            {
                topCol = topCol.darker(0.20f);
                botCol = botCol.darker(0.20f);
            }
            else if (highlighted)
            {
                topCol = topCol.brighter(0.14f);
                botCol = botCol.brighter(0.12f);
            }

            juce::ColourGradient grad(topCol, 0.0f, r.getY(), botCol, 0.0f, r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 3.0f);

            g.setColour(isActive ? juce::Colour(0xff3d8be0) : juce::Colour(0xff2e3646));
            g.drawRoundedRectangle(r.reduced(0.4f), 3.0f, 0.9f);

            const float alpha = isEnabledState ? 1.0f : 0.30f;
            const juce::Colour fg = isActive ? juce::Colour(0xff6bc0ff) : juce::Colour(0xffd2dbe9).withAlpha(alpha);
            g.setColour(fg);

            const float cx = r.getCentreX();
            const float cy = r.getCentreY();

            switch (kind)
            {
                case Kind::Menu:
                {
                    for (int i = -1; i <= 1; ++i)
                        g.fillRect(cx - 7.0f, cy + static_cast<float>(i) * 3.4f - 0.8f, 14.0f, 1.5f);
                    break;
                }
                case Kind::CopyAB:
                {
                    juce::Path p;
                    p.startNewSubPath(cx - 10.0f, cy + 2.2f);
                    p.lineTo(cx - 10.0f, cy - 1.2f);
                    p.quadraticTo(cx - 10.0f, cy - 3.0f, cx - 7.8f, cy - 3.0f);
                    p.lineTo(cx + 7.2f, cy - 3.0f);
                    p.quadraticTo(cx + 9.5f, cy - 3.0f, cx + 9.5f, cy - 0.8f);
                    p.lineTo(cx + 9.5f, cy + 2.0f);
                    g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    juce::Path head;
                    head.startNewSubPath(cx + 6.8f, cy + 0.4f);
                    head.lineTo(cx + 9.5f, cy + 3.4f);
                    head.lineTo(cx + 12.2f, cy + 0.4f);
                    g.strokePath(head, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case Kind::SlotA:
                    g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.0f, juce::Font::bold)));
                    g.drawText("A", getLocalBounds(), juce::Justification::centred, false);
                    break;
                case Kind::SlotB:
                    g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.0f, juce::Font::bold)));
                    g.drawText("B", getLocalBounds(), juce::Justification::centred, false);
                    break;
                case Kind::Undo:
                case Kind::Redo:
                {
                    const float dir = (kind == Kind::Undo) ? -1.0f : 1.0f;
                    juce::Path p;
                    p.startNewSubPath(cx - dir * 4.8f, cy + 2.8f);
                    p.lineTo(cx + dir * 2.4f, cy + 2.8f);
                    p.quadraticTo(cx + dir * 5.6f, cy + 2.8f, cx + dir * 5.6f, cy - 0.2f);
                    p.quadraticTo(cx + dir * 5.6f, cy - 2.8f, cx + dir * 1.8f, cy - 2.8f);
                    p.lineTo(cx - dir * 4.0f, cy - 2.8f);
                    g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    juce::Path head;
                    head.startNewSubPath(cx - dir * 1.6f, cy - 5.0f);
                    head.lineTo(cx - dir * 4.6f, cy - 2.8f);
                    head.lineTo(cx - dir * 1.6f, cy - 0.6f);
                    g.strokePath(head, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                    break;
                }
                case Kind::ProEdit:
                    g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 9.2f, juce::Font::bold)));
                    g.drawText("PRO EDIT", getLocalBounds(), juce::Justification::centred, false);
                    break;
                case Kind::TriUp:
                case Kind::TriDown:
                case Kind::MiniUp:
                case Kind::MiniDown:
                    break;
            }
        }
    };

    static void drawBrandHeader(juce::Graphics& g, float x, float y, float h)
    {
        const float boxW = h * 0.96f;
        const juce::Rectangle<float> box(x, y + 1.0f, boxW, h - 2.0f);
        g.setColour(juce::Colour(0xffdde3ee));
        g.drawRoundedRectangle(box, 1.5f, 1.2f);
        g.drawRoundedRectangle(box.reduced(2.4f), 1.0f, 1.0f);

        HandelFont::drawText(g, "BOSS", x + boxW + 4.5f, y + 1.0f, h - 2.0f,
                             juce::Colour(0xffedf2fa), juce::Justification::centredLeft, 54.0f);

        HandelFont::drawText(g, "Effects Pedals", x + boxW + 60.0f, y + 2.5f, h - 4.5f,
                             juce::Colour(0xffb5c0d2), juce::Justification::centredLeft, 120.0f);
    }

    FlatDarkKnobLnf knobLnf;
    juce::Slider inKnob, outKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAttachment;

    IconButton pedalUpBtn, pedalDownBtn, presetUpBtn, presetDownBtn;
    IconButton menuBtn, copyAbBtn, slotABtn, slotBBtn, undoBtn, redoBtn, proEditBtn;

    juce::Rectangle<int> lcdRect, pedalTitleHitRect, presetTitleHitRect;
    juce::Rectangle<int> inMeterRect, outMeterRect, meterStripBounds;

    juce::String pedalModel { "TU-3W" };
    juce::String pedalSub   { "Chromatic Tuner" };
    juce::String presetText { "1: INIT (CLEAN BOARD)" };

    float inMeterNorm    = 0.0f;
    float outMeterNorm   = 0.0f;
    float lastPaintedIn  = -1.0f;
    float lastPaintedOut = -1.0f;
};

} // namespace BossBD2Sim::UI
