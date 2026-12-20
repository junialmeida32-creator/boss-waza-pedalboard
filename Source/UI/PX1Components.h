#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <functional>
#include <numbers>

namespace BossBD2Sim::UI
{

struct PX1ModelInfo
{
    const char* code;
    const char* splashName;
    const char* shortName;
    int numDials;
    const char* p1Name;
    const char* p2Name;
    const char* p3Name;
};

inline constexpr std::array<PX1ModelInfo, 9> kPX1ModelCatalog {{
    { "OD-1", "OverDrive",   "OverDrive",   2, "VOLUME", "DRIVE",      ""       },
    { "PH-1", "Phaser",      "Phaser",      3, "VELOC.", "PROFUND.",   "RESSON." },
    { "BF-2", "Flanger",     "Flanger",     3, "MANUAL", "PROFUND.",   "VELOC."  },
    { "VB-2", "Vibrato",     "Vibrato",     3, "VELOC.", "PROFUND.",   "SUBIDA"  },
    { "PN-2", "Tremolo/Pan", "Tremolo/Pan", 3, "VELOC.", "PROFUND.",   "PAN"     },
    { "SG-1", "Slow Gear",   "Slow Gear",   3, "SENSIB.", "ATAQUE",    "VOLUME"  },
    { "TW-1", "T Wah",       "T-Wah",       3, "SENSIB.", "PICO",      "DIRE\xc3\x87\xc3\x83O" },
    { "OC-2", "Octave",      "Octave",      3, "DIRETO", "OITAVA 1",   "OITAVA 2" },
    { "DS-1", "Distortion",  "Distortion",  3, "TOM",    "VOLUME",     "DIST."   }
}};

/**
 * Push-Encoder Slider for the Boss PX-1:
 *  - Normal drag: standard precision
 *  - Shift+drag or Cmd+drag: fast "push and turn" sweep
 *  - Double-click or right-click: triggers the aligned LCD footer action (< PAGE, MENU, PAGE >)
 */
class PX1EncoderSlider final : public juce::Slider
{
public:
    std::function<void()> onPushAction;
    std::function<void(bool)> onActivityChanged;

    void mouseEnter(const juce::MouseEvent& e) override
    {
        juce::Slider::mouseEnter(e);
        if (onActivityChanged)
            onActivityChanged(true);
    }

    void mouseExit(const juce::MouseEvent& e) override
    {
        juce::Slider::mouseExit(e);
        if (onActivityChanged)
            onActivityChanged(false);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isRightButtonDown())
        {
            if (onPushAction)
                onPushAction();
            return;
        }

        const bool fastMode = e.mods.isShiftDown() || e.mods.isCommandDown();
        setMouseDragSensitivity(fastMode ? 75 : 260);
        juce::Slider::mouseDown(e);

        if (onActivityChanged)
            onActivityChanged(true);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const bool fastMode = e.mods.isShiftDown() || e.mods.isCommandDown();
        setMouseDragSensitivity(fastMode ? 75 : 260);
        juce::Slider::mouseDrag(e);
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        if (onPushAction)
            onPushAction();
    }
};

/**
 * Proactive 4-screen OLED/LCD Display Component for the Boss PX-1 Plugout FX.
 *
 * States:
 *  - Splash (A): Clean Boss model logo ("OverDrive / OD-1") at rest
 *  - Dials  (B): 2 or 3 vector parameter dials + inverted active label + [< PAGE | MENU | PAGE >]
 *  - Menu   (C): Split-screen model browser ([MENU] SELECT EFFECT) + [< | EXIT | LOAD >]
 *  - Swap   (D): CTL / SWAP SETTING A/B favorite memory + PRE/POST routing toggle
 */
class PX1DisplayComponent final : public juce::Component,
                                  private juce::Timer
{
public:
    enum class Screen
    {
        Splash = 0,
        Dials  = 1,
        Menu   = 2,
        Swap   = 3
    };

    struct FavoriteSlot
    {
        int modelIndex = 0;
        float p1       = 0.50f;
        float p2       = 0.50f;
        float p3       = 0.50f;
    };

    std::function<void(int)> onSelectModel;
    std::function<void(int, float, float, float)> onApplySwapSlot;
    std::function<void()> onTogglePosition;

    PX1DisplayComponent()
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        // Default Favorite A: OD-1 OverDrive, Favorite B: PH-1 Phaser
        slotA = { 0, 0.55f, 0.45f, 0.50f };
        slotB = { 1, 0.35f, 0.68f, 0.52f };
        startTimerHz(15);
    }

    ~PX1DisplayComponent() override
    {
        stopTimer();
    }

    void syncState(int modelIdx, float p1, float p2, float p3, int posIdx, bool bypassed)
    {
        const int clamped = juce::jlimit(0, 8, modelIdx);
        const bool changed = (clamped != currentModel)
                          || std::abs(p1 - param1) > 0.002f
                          || std::abs(p2 - param2) > 0.002f
                          || std::abs(p3 - param3) > 0.002f
                          || (posIdx != currentPosition)
                          || (bypassed != isBypassed);

        currentModel    = clamped;
        param1          = p1;
        param2          = p2;
        param3          = p3;
        currentPosition = posIdx;
        isBypassed      = bypassed;

        if (changed)
            repaint();
    }

    void notifyKnobActivity(int knobIndex, bool isActive)
    {
        highlightedKnob = isActive ? knobIndex : -1;
        lastInteractionMs = juce::Time::getMillisecondCounter();

        if (isActive)
        {
            if (screen == Screen::Splash)
                screen = Screen::Dials;
            else if (screen == Screen::Menu && knobIndex == 2)
            {
                // Right knob scrolls menu preview when in Menu screen
                menuCursor = juce::jlimit(0, 8, juce::roundToInt(param3 * 8.0f));
            }
        }
        repaint();
    }

    void triggerFooterButton(int buttonIdx) // 0=Left, 1=Center, 2=Right
    {
        lastInteractionMs = juce::Time::getMillisecondCounter();

        if (screen == Screen::Splash)
        {
            screen = (buttonIdx == 1) ? Screen::Menu : Screen::Dials;
            menuCursor = currentModel;
            repaint();
            return;
        }

        if (screen == Screen::Dials)
        {
            if (buttonIdx == 1)
            {
                screen     = Screen::Menu;
                menuCursor = currentModel;
            }
            else
            {
                screen = Screen::Swap;
            }
        }
        else if (screen == Screen::Menu)
        {
            if (buttonIdx == 0)
            {
                menuCursor = (menuCursor + 8) % 9;
            }
            else if (buttonIdx == 1)
            {
                screen = Screen::Dials;
            }
            else
            {
                if (onSelectModel)
                    onSelectModel(menuCursor);
                screen = Screen::Dials;
            }
        }
        else // Screen::Swap
        {
            if (buttonIdx == 1)
            {
                screen     = Screen::Menu;
                menuCursor = currentModel;
            }
            else
            {
                screen = Screen::Dials;
            }
        }

        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        const float s     = bounds.getWidth() / 264.0f;

        // 1. Two-layer housing: glossy black outer bezel (#0A0B0E) + inner dark navy LCD (#080B1E)
        g.setColour(juce::Colour(0xff0a0b0e));
        g.fillRoundedRectangle(bounds, 8.0f * s);
        g.setColour(juce::Colour(0xff2c313a));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f * s, 1.0f * s);

        const auto lcd = bounds.reduced(6.0f * s);
        g.setColour(juce::Colour(0xff080b1e));
        g.fillRoundedRectangle(lcd, 4.5f * s);
        g.setColour(juce::Colour(0xff1f2a44));
        g.drawRoundedRectangle(lcd, 4.5f * s, 1.0f * s);

        const juce::Colour pureWhite(0xffffffff);
        const juce::Colour iceBlue(0xffcfe8ff);

        if (screen == Screen::Splash)
        {
            paintSplashScreen(g, lcd, s, pureWhite, iceBlue);
        }
        else if (screen == Screen::Dials)
        {
            paintDialsScreen(g, lcd, s, pureWhite, iceBlue);
        }
        else if (screen == Screen::Menu)
        {
            paintMenuScreen(g, lcd, s, pureWhite, iceBlue);
        }
        else
        {
            paintSwapScreen(g, lcd, s, pureWhite, iceBlue);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        lastInteractionMs = juce::Time::getMillisecondCounter();

        if (e.mods.isRightButtonDown())
        {
            juce::PopupMenu menu;
            for (int i = 0; i < 9; ++i)
            {
                const auto& m = kPX1ModelCatalog[static_cast<size_t>(i)];
                menu.addItem(i + 1, juce::String(m.code) + "  " + m.shortName, true, i == currentModel);
            }
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                               [this](int result)
                               {
                                   if (result > 0 && onSelectModel)
                                   {
                                       onSelectModel(result - 1);
                                       screen = Screen::Dials;
                                       repaint();
                                   }
                               });
            return;
        }

        const auto lcd    = getLocalBounds().toFloat().reduced(4.0f * (static_cast<float>(getWidth()) / 264.0f));
        const float relX  = (e.position.x - lcd.getX()) / std::max(1.0f, lcd.getWidth());
        const float relY  = (e.position.y - lcd.getY()) / std::max(1.0f, lcd.getHeight());
        const bool isCompact = (getWidth() < 165);

        if (screen == Screen::Splash)
        {
            screen     = Screen::Dials;
            menuCursor = currentModel;
            repaint();
            return;
        }

        // Footer bar click (bottom 24%)
        if (relY >= 0.74f)
        {
            if (screen == Screen::Menu && isCompact)
            {
                // 2 wide buttons in compact Menu: [ EXIT ] | [ LOAD ]
                triggerFooterButton(relX < 0.50f ? 1 : 2);
            }
            else
            {
                const int btn = (relX < 0.34f) ? 0 : (relX < 0.66f ? 1 : 2);
                triggerFooterButton(btn);
            }
            return;
        }

        if (screen == Screen::Menu)
        {
            if (isCompact)
            {
                if (relX < 0.25f)
                    menuCursor = (menuCursor + 8) % 9;
                else if (relX > 0.75f)
                    menuCursor = (menuCursor + 1) % 9;
                else
                {
                    if (onSelectModel)
                        onSelectModel(menuCursor);
                    screen = Screen::Dials;
                }
                repaint();
                return;
            }

            // Left list click (3 large visible rows: prev, selected, next)
            if (relX < 0.42f && relY > 0.20f)
            {
                const int row = juce::jlimit(0, 2, static_cast<int>((relY - 0.20f) / 0.18f));
                menuCursor    = (menuCursor + (row - 1) + 9) % 9;
                repaint();
            }
            else if (relX >= 0.42f && relY > 0.20f)
            {
                // Click on right preview card loads the model
                if (onSelectModel)
                    onSelectModel(menuCursor);
                screen = Screen::Dials;
                repaint();
            }
        }
        else if (screen == Screen::Swap)
        {
            if (relY > 0.26f && relY < 0.72f)
            {
                if (relX < 0.38f)
                {
                    // Save current to Slot A
                    slotA = { currentModel, param1, param2, param3 };
                }
                else if (relX > 0.62f)
                {
                    // Save current to Slot B
                    slotB = { currentModel, param1, param2, param3 };
                }
                else
                {
                    // Center: SWAP A <-> B
                    usingSlotB = !usingSlotB;
                    const auto& target = usingSlotB ? slotB : slotA;
                    if (onApplySwapSlot)
                        onApplySwapSlot(target.modelIndex, target.p1, target.p2, target.p3);
                }
                if (relY > 0.56f && relX > 0.25f && relX < 0.75f && onTogglePosition)
                {
                    onTogglePosition();
                }
                repaint();
            }
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (screen == Screen::Menu)
        {
            const auto lcd   = getLocalBounds().toFloat().reduced(4.0f * (static_cast<float>(getWidth()) / 264.0f));
            const float relX = (e.position.x - lcd.getX()) / std::max(1.0f, lcd.getWidth());
            const float relY = (e.position.y - lcd.getY()) / std::max(1.0f, lcd.getHeight());
            if (relX < 0.44f && relY > 0.24f && relY < 0.74f)
            {
                if (onSelectModel)
                    onSelectModel(menuCursor);
                screen = Screen::Dials;
                repaint();
            }
        }
    }

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        lastInteractionMs = juce::Time::getMillisecondCounter();
        if (screen == Screen::Splash || screen == Screen::Dials)
        {
            screen     = Screen::Menu;
            menuCursor = currentModel;
        }
        if (wheel.deltaY > 0.01f)
            menuCursor = (menuCursor + 8) % 9;
        else if (wheel.deltaY < -0.01f)
            menuCursor = (menuCursor + 1) % 9;
        repaint();
    }

private:
    void timerCallback() override
    {
        if (screen == Screen::Dials && highlightedKnob < 0)
        {
            const auto now = juce::Time::getMillisecondCounter();
            if (now - lastInteractionMs > 2500)
            {
                screen = Screen::Splash;
                repaint();
            }
        }
    }

    void paintFooterBar(juce::Graphics& g,
                        juce::Rectangle<float> lcd,
                        float s,
                        const char* leftTxt,
                        const char* midTxt,
                        const char* rightTxt,
                        juce::Colour fg) const
    {
        const float barH = 20.0f * s;
        const auto bar   = lcd.withTop(lcd.getBottom() - barH).reduced(2.0f * s, 1.5f * s);
        const float w3   = bar.getWidth() / 3.0f;

        const char* labels[3] = { leftTxt, midTxt, rightTxt };
        g.setFont(juce::Font(juce::FontOptions(11.0f * s).withStyle("Bold")));
        for (int i = 0; i < 3; ++i)
        {
            const auto cell = juce::Rectangle<float>(bar.getX() + static_cast<float>(i) * w3 + 1.5f * s,
                                                     bar.getY(), w3 - 3.0f * s, bar.getHeight()).toNearestInt();
            g.setColour(fg.withAlpha(0.60f));
            g.drawRoundedRectangle(cell.toFloat(), 2.5f * s, 1.0f);
            g.setColour(fg);
            g.drawFittedText(juce::String::fromUTF8(labels[i]), cell, juce::Justification::centred, 1, 0.72f);
        }
    }

    void paintSplashScreen(juce::Graphics& g,
                           juce::Rectangle<float> lcd,
                           float s,
                           juce::Colour pureWhite,
                           juce::Colour /*iceBlue*/) const
    {
        const auto& info = kPX1ModelCatalog[static_cast<size_t>(currentModel)];

        // Large pure-white Boss geometric-style effect name centered (matching hardware photo)
        g.setColour(pureWhite);
        g.setFont(juce::Font(juce::FontOptions(38.0f * s).withStyle("Bold")).withHorizontalScale(1.06f));
        g.drawFittedText(info.splashName,
                         lcd.reduced(6.0f * s, 8.0f * s).translated(0.0f, -8.0f * s).toNearestInt(),
                         juce::Justification::centred, 1, 0.70f);

        // Model code in bottom-right corner ("OD-1")
        g.setColour(pureWhite);
        g.setFont(juce::Font(juce::FontOptions(17.5f * s).withStyle("Bold")).withHorizontalScale(1.05f));
        g.drawText(info.code,
                   lcd.reduced(9.0f * s, 4.0f * s).toNearestInt(),
                   juce::Justification::bottomRight, false);
    }

    void paintDialsScreen(juce::Graphics& g,
                          juce::Rectangle<float> lcd,
                          float s,
                          juce::Colour pureWhite,
                          juce::Colour iceBlue) const
    {
        const auto& info = kPX1ModelCatalog[static_cast<size_t>(currentModel)];
        const int n      = info.numDials;

        const char* names[3] = { info.p1Name, info.p2Name, info.p3Name };
        const float vals[3]  = { param1, param2, param3 };

        const float areaTop = lcd.getY() + 3.0f * s;
        const float areaH   = lcd.getHeight() - 25.0f * s;
        const float colW    = lcd.getWidth() / static_cast<float>(n);

        for (int i = 0; i < n; ++i)
        {
            const float cx     = lcd.getX() + colW * (static_cast<float>(i) + 0.5f);
            const bool active  = (highlightedKnob == i);
            const auto lblRect = juce::Rectangle<float>(cx - (colW * 0.46f), areaTop, colW * 0.92f, 16.0f * s);

            if (active)
            {
                g.setColour(pureWhite);
                g.fillRoundedRectangle(lblRect, 2.5f * s);
                g.setColour(juce::Colour(0xff080c1a));
            }
            else
            {
                g.setColour(iceBlue);
            }

            g.setFont(juce::Font(juce::FontOptions(12.0f * s).withStyle("Bold")));
            const juce::String txt = active
                                         ? juce::String(juce::roundToInt(vals[i] * 100.0f))
                                         : juce::String::fromUTF8(names[i]);
            g.drawFittedText(txt, lblRect.toNearestInt(), juce::Justification::centred, 1, 0.72f);

            // Vector circular dial
            const float dialR = std::min(16.0f * s, areaH * 0.34f);
            const float dialY = areaTop + 18.0f * s + dialR;
            const auto dialRect = juce::Rectangle<float>(cx - dialR, dialY - dialR, dialR * 2.0f, dialR * 2.0f);

            g.setColour(active ? pureWhite : iceBlue.withAlpha(0.90f));
            g.drawEllipse(dialRect, 1.7f * s);

            const float ang = -2.35619f + vals[i] * 4.71238f;
            g.drawLine(cx, dialY, cx + std::sin(ang) * (dialR * 0.82f), dialY - std::cos(ang) * (dialR * 0.82f), 1.9f * s);
        }

        paintFooterBar(g, lcd, s, "< P\xc3\x81G.", "MENU", "P\xc3\x81G. >", pureWhite);
    }

    void paintMenuScreen(juce::Graphics& g,
                         juce::Rectangle<float> lcd,
                         float s,
                         juce::Colour pureWhite,
                         juce::Colour /*iceBlue*/) const
    {
        const juce::Colour secCol(0xff9fb8d6);
        const bool isCompact = (getWidth() < 165);

        if (isCompact)
        {
            // Compact CHAIN mode (< 165 px): clean header, big < CODE / Name >, and 2-button footer [ EXIT ] [ LOAD ]
            const auto hdr = lcd.reduced(3.0f * s, 2.0f * s).withHeight(13.0f * s).toNearestInt();
            g.setColour(secCol);
            g.setFont(juce::Font(juce::FontOptions(10.5f * s).withStyle("Bold")));
            g.drawFittedText("ESCOLHER EFEITO", hdr, juce::Justification::centred, 1, 0.75f);

            const auto body = lcd.withTrimmedTop(15.0f * s).withTrimmedBottom(22.0f * s).reduced(2.0f * s, 1.0f * s);
            const auto leftArrow  = body.withWidth(body.getWidth() * 0.22f).toNearestInt();
            const auto rightArrow = body.withLeft(body.getRight() - body.getWidth() * 0.22f).toNearestInt();
            const auto centerBox  = body.withTrimmedLeft(body.getWidth() * 0.22f).withTrimmedRight(body.getWidth() * 0.22f);

            g.setColour(pureWhite);
            g.setFont(juce::Font(juce::FontOptions(18.0f * s).withStyle("Bold")));
            g.drawText("<", leftArrow, juce::Justification::centred, false);
            g.drawText(">", rightArrow, juce::Justification::centred, false);

            const auto& focused = kPX1ModelCatalog[static_cast<size_t>(menuCursor)];
            g.setFont(juce::Font(juce::FontOptions(22.0f * s).withStyle("Bold")));
            g.drawFittedText(focused.code, centerBox.withTrimmedBottom(centerBox.getHeight() * 0.40f).toNearestInt(),
                             juce::Justification::centred, 1, 0.75f);
            g.setColour(secCol);
            g.setFont(juce::Font(juce::FontOptions(12.0f * s).withStyle("Bold")));
            g.drawFittedText(focused.shortName, centerBox.withTrimmedTop(centerBox.getHeight() * 0.56f).toNearestInt(),
                             juce::Justification::centred, 1, 0.75f);

            // 2-button footer: [ EXIT ] | [ LOAD ]
            const float barH = 20.0f * s;
            const auto bar   = lcd.withTop(lcd.getBottom() - barH).reduced(3.0f * s, 1.5f * s);
            const float w2   = bar.getWidth() * 0.5f;
            const char* btns[2] = { "SAIR", "CARREGAR" };
            g.setFont(juce::Font(juce::FontOptions(12.0f * s).withStyle("Bold")));
            for (int i = 0; i < 2; ++i)
            {
                const auto cell = juce::Rectangle<float>(bar.getX() + static_cast<float>(i) * w2 + 1.5f * s,
                                                         bar.getY(), w2 - 3.0f * s, bar.getHeight()).toNearestInt();
                g.setColour(pureWhite.withAlpha(0.65f));
                g.drawRoundedRectangle(cell.toFloat(), 2.5f * s, 1.0f);
                g.setColour(pureWhite);
                g.drawFittedText(btns[i], cell, juce::Justification::centred, 1, 0.75f);
            }
            return;
        }

        // Full 2-column layout (individual PX-1 view, width >= 165 px)
        const auto hdr   = lcd.reduced(4.0f * s, 2.0f * s).withHeight(13.0f * s);
        const auto badge = hdr.withWidth(44.0f * s).toNearestInt();
        g.setColour(pureWhite);
        g.fillRoundedRectangle(badge.toFloat(), 2.0f);
        g.setColour(juce::Colour(0xff080c1a));
        g.setFont(juce::Font(juce::FontOptions(9.5f * s).withStyle("Bold")));
        g.drawText("MENU", badge, juce::Justification::centred, false);

        g.setColour(secCol);
        g.setFont(juce::Font(juce::FontOptions(10.0f * s).withStyle("Bold")));
        g.drawText("ESCOLHER EFEITO", hdr.withTrimmedLeft(50.0f * s).toNearestInt(), juce::Justification::centredLeft, false);

        const auto body     = lcd.withTrimmedTop(16.0f * s).withTrimmedBottom(22.0f * s).reduced(4.0f * s, 1.0f * s);
        const auto leftCol  = body.withWidth(body.getWidth() * 0.40f);
        const auto rightCol = body.withTrimmedLeft(body.getWidth() * 0.43f).toNearestInt();

        // 3 visible items centered on selection: [prev, selected, next]
        const int indices[3] = { (menuCursor + 8) % 9, menuCursor, (menuCursor + 1) % 9 };
        const float rowH     = leftCol.getHeight() / 3.0f;
        g.setFont(juce::Font(juce::FontOptions(12.5f * s).withStyle("Bold")));

        for (int r = 0; r < 3; ++r)
        {
            const int idx  = indices[r];
            const auto row = juce::Rectangle<float>(leftCol.getX(), leftCol.getY() + static_cast<float>(r) * rowH,
                                                    leftCol.getWidth(), rowH - 1.5f).toNearestInt();
            const bool sel = (r == 1);
            if (sel)
            {
                g.setColour(pureWhite);
                g.fillRoundedRectangle(row.toFloat(), 2.0f);
                g.setColour(juce::Colour(0xff080c1a));
            }
            else
            {
                g.setColour(juce::Colour(0xffa8c2e0));
            }
            g.drawText(kPX1ModelCatalog[static_cast<size_t>(idx)].code,
                       row.reduced(5, 0),
                       juce::Justification::centredLeft, false);
        }

        // Right highlight card with generous 4 px internal padding
        g.setColour(pureWhite);
        g.drawRoundedRectangle(rightCol.toFloat(), 3.0f, 1.4f);
        const auto cardInner = rightCol.reduced(4, 4);
        const auto& focused  = kPX1ModelCatalog[static_cast<size_t>(menuCursor)];

        g.setColour(pureWhite);
        g.setFont(juce::Font(juce::FontOptions(22.0f * s).withStyle("Bold")));
        g.drawFittedText(focused.code, cardInner.withTrimmedBottom(cardInner.getHeight() * 0.42f),
                         juce::Justification::centred, 1, 0.75f);

        g.setColour(secCol);
        g.setFont(juce::Font(juce::FontOptions(11.0f * s).withStyle("Bold")));
        g.drawFittedText(focused.shortName, cardInner.withTrimmedTop(cardInner.getHeight() * 0.56f),
                         juce::Justification::centred, 1, 0.72f);

        paintFooterBar(g, lcd, s, "<", "SAIR", "CARREGAR >", pureWhite);
    }

    void paintSwapScreen(juce::Graphics& g,
                         juce::Rectangle<float> lcd,
                         float s,
                         juce::Colour pureWhite,
                         juce::Colour iceBlue) const
    {
        const auto hdr = lcd.reduced(4.0f * s, 2.5f * s).withHeight(15.0f * s);
        g.setColour(pureWhite);
        g.setFont(juce::Font(juce::FontOptions(10.5f * s).withStyle("Bold")));
        g.drawText("AJUSTE CTL / TROCA", hdr.toNearestInt(), juce::Justification::centred, false);

        const auto body = lcd.withTrimmedTop(19.0f * s).withTrimmedBottom(22.0f * s).reduced(4.0f * s, 1.0f * s);
        const float w3  = body.getWidth() / 3.0f;

        auto drawSlotBox = [&](int slotIdx, const FavoriteSlot& fav, bool active)
        {
            const auto r = juce::Rectangle<float>(body.getX() + static_cast<float>(slotIdx) * w3 + 2.0f * s,
                                                  body.getY(), w3 - 4.0f * s, body.getHeight() * 0.62f);
            g.setColour(active ? pureWhite : iceBlue.withAlpha(0.50f));
            g.drawRoundedRectangle(r, 2.5f * s, active ? 1.6f * s : 1.0f * s);
            g.setFont(juce::Font(juce::FontOptions(12.0f * s).withStyle("Bold")));
            g.drawText(kPX1ModelCatalog[static_cast<size_t>(fav.modelIndex)].code,
                       r.toNearestInt(), juce::Justification::centred, false);
        };

        drawSlotBox(0, slotA, !usingSlotB);
        drawSlotBox(2, slotB, usingSlotB);

        const auto midBox = juce::Rectangle<float>(body.getX() + w3 + 2.0f * s, body.getY(),
                                                   w3 - 4.0f * s, body.getHeight() * 0.62f);
        g.setColour(pureWhite);
        g.fillRoundedRectangle(midBox, 2.5f * s);
        g.setColour(juce::Colour(0xff080c1a));
        g.setFont(juce::Font(juce::FontOptions(10.5f * s).withStyle("Bold")));
        g.drawText("TROCAR A<->B", midBox.toNearestInt(), juce::Justification::centred, false);

        const auto posBox = body.withTop(body.getY() + body.getHeight() * 0.66f);
        g.setColour(iceBlue);
        g.setFont(juce::Font(juce::FontOptions(11.0f * s).withStyle("Bold")));
        g.drawText(juce::String("POS.: ") + (currentPosition == 0 ? "ANTES DO DRIVE" : "DEPOIS DO DRIVE"),
                   posBox.toNearestInt(), juce::Justification::centred, false);

        paintFooterBar(g, lcd, s, "< P\xc3\x81G.", "MENU", "P\xc3\x81G. >", pureWhite);
    }

    Screen screen         = Screen::Splash;
    int currentModel      = 0;
    int menuCursor        = 0;
    int highlightedKnob   = -1;
    int currentPosition   = 1;
    bool isBypassed       = true;
    float param1          = 0.50f;
    float param2          = 0.50f;
    float param3          = 0.50f;
    bool usingSlotB       = false;
    FavoriteSlot slotA;
    FavoriteSlot slotB;
    juce::uint32 lastInteractionMs = 0;
};

} // namespace BossBD2Sim::UI
