#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace BossBD2Sim::UI
{

/**
 * @brief Custom 100% vector + 2x cached-texture LookAndFeel for the Boss BD-2w Waza Craft.
 *
 * Renders:
 *  - Scalloped 6-lobe glossy black Boss knob skirt with specular edge highlights
 *  - Cached 2x Retina brushed champagne/gold metallic center cap with conical anisotropic reflection
 *  - High-contrast white pointer line on the black rim
 */
class BD2LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    enum class KnobStyle : int
    {
        BossWazaStandard    = 0,
        PX1BlueLarge        = 1,
        PX1BlueSmallKnurled = 2,
        BossBlackSilverCap  = 3,
        RT2ConcentricOuter  = 4,
        RT2ConcentricInner  = 5,
        BossFlatSilver      = 6,
        BossFlatBlackRed    = 7
    };

    BD2LookAndFeel();
    ~BD2LookAndFeel() override = default;

    static void setKnobStyle(juce::Slider& slider, KnobStyle style)
    {
        slider.getProperties().set("px1KnobStyle", static_cast<int>(style));
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x,
                          int y,
                          int width,
                          int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void getIdealPopupMenuItemSize(const juce::String& text,
                                   bool isSeparator,
                                   int standardMenuItemHeight,
                                   int& idealWidth,
                                   int& idealHeight) override
    {
        LookAndFeel_V4::getIdealPopupMenuItemSize(text, isSeparator, standardMenuItemHeight, idealWidth, idealHeight);
        if (!isSeparator && (text.contains("[slot ") || text.contains(juce::String::fromUTF8("[fora da pedaleira]"))))
        {
            idealHeight = std::max(idealHeight, 44);
            idealWidth  = std::max(idealWidth + 28, 310);
        }
    }

    void drawBossWazaKnob(juce::Graphics& g,
                          juce::Rectangle<float> bounds,
                          float angle,
                          bool silverCap = false);
    void drawBossFlatSilverKnob(juce::Graphics& g,
                                juce::Rectangle<float> bounds,
                                float angle);
    void drawBossFlatBlackRedKnob(juce::Graphics& g,
                                  juce::Rectangle<float> bounds,
                                  float angle);
    void drawRT2ConcentricOuter(juce::Graphics& g,
                                juce::Rectangle<float> bounds,
                                float angle);
    void drawRT2ConcentricInner(juce::Graphics& g,
                                juce::Rectangle<float> bounds,
                                float angle);
    void drawPX1BlueKnob(juce::Graphics& g,
                         juce::Rectangle<float> bounds,
                         float angle,
                         bool knurledSmall);

    // Balloons (tooltips) and menus share one look: a small panel of dark brushed metal, like
    // the case's hardware, with a thin light top edge and a soft fade-in.
    static void drawCasePanel(juce::Graphics& g, juce::Rectangle<float> r, float radius)
    {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfa2a2e35), 0.0f, r.getY(),
                                               juce::Colour(0xfa16181c), 0.0f, r.getBottom(), false));
        g.fillRoundedRectangle(r, radius);
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path clip;
            clip.addRoundedRectangle(r, radius);
            g.reduceClipRegion(clip);
            g.setColour(juce::Colour(0x0bffffff));
            for (float y = r.getY() + 2.0f; y < r.getBottom(); y += 3.0f)
                g.drawHorizontalLine(juce::roundToInt(y), r.getX(), r.getRight());
            g.setColour(juce::Colour(0x40ffffff));
            g.drawHorizontalLine(juce::roundToInt(r.getY() + 1.0f), r.getX() + radius, r.getRight() - radius);
        }
        g.setColour(juce::Colour(0xff08090b));
        g.drawRoundedRectangle(r, radius, 1.0f);
        g.setColour(juce::Colour(0x1effffff));
        g.drawRoundedRectangle(r.reduced(1.0f), radius - 1.0f, 1.0f);
    }

    // Tooltip text is "TITLE\nBody\nAgora: value": a heading, what the control does, and its
    // current value. Single-line tips are drawn as plain body text.
    // Bounds of the control being explained, in the tooltip parent's pixels (set by the editor's
    // tooltip window just before it asks for the tip's bounds).
    juce::Rectangle<int> tipAnchor;
    juce::Rectangle<int> tipArea; // the app window, so tips stay inside it

    static juce::TextLayout makeTipLayout(const juce::String& tipText, float maxW)
    {
        auto lines = juce::StringArray::fromLines(tipText);
        juce::AttributedString s;
        s.setJustification(juce::Justification::topLeft);
        s.setLineSpacing(2.0f);
        for (int i = 0; i < lines.size(); ++i)
        {
            const bool title = (i == 0 && lines.size() > 1);
            const bool value = lines[i].startsWith("Agora:");
            const auto font  = title ? juce::Font(juce::FontOptions(11.5f).withStyle("Bold"))
                                     : juce::Font(juce::FontOptions(12.5f).withStyle(value ? "Bold" : "Regular"));
            const auto col   = title ? juce::Colour(0xff8fc3ff) : value ? juce::Colour(0xffffd27a) : juce::Colour(0xffeef2f7);
            s.append(lines[i] + (i < lines.size() - 1 ? "\n" : ""), font, col);
        }
        juce::TextLayout tl;
        tl.createLayout(s, maxW);
        return tl;
    }

    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText,
                                          juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override
    {
        const auto tl = makeTipLayout(tipText, 270.0f);
        const int w = static_cast<int>(std::ceil(tl.getWidth())) + 30;
        const int h = static_cast<int>(std::ceil(tl.getHeight())) + 20;

        // Anchored to the control under the mouse: centred under it, or above when there's no room.
        if (tipArea.contains(screenPos) && tipArea.getWidth() > w + 20 && tipArea.getHeight() > h + 20)
            parentArea = parentArea.getIntersection(tipArea);
        juce::Rectangle<int> b(screenPos.x + 12, screenPos.y + 20, w, h);
        {
            const auto cb = tipAnchor;
            if (cb.expanded(4).contains(screenPos) && cb.getWidth() < 400 && cb.getHeight() < 300)
            {
                b = juce::Rectangle<int>(w, h).withCentre(juce::Point<int>(cb.getCentreX(), 0)).withY(cb.getBottom() + 8);
                if (b.getBottom() > parentArea.getBottom() - 6)
                    b = b.withY(cb.getY() - h - 8);
            }
        }
        return b.constrainedWithin(parentArea.reduced(6));
    }

    void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        const auto bounds = juce::Rectangle<float>(0.5f, 0.5f,
                                                   static_cast<float>(width) - 1.0f,
                                                   static_cast<float>(height) - 1.0f);
        g.fillAll(juce::Colours::transparentBlack);
        drawCasePanel(g, bounds, 8.0f);

        g.setColour(juce::Colour(0xff4c9dff));
        g.fillRoundedRectangle(7.0f, 9.0f, 3.0f, static_cast<float>(height) - 18.0f, 1.5f);

        const auto tl = makeTipLayout(text, static_cast<float>(width - 30));
        tl.draw(g, juce::Rectangle<float>(18.0f, 10.0f, static_cast<float>(width - 30), static_cast<float>(height - 20)));
    }

    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override
    {
        g.fillAll(juce::Colours::transparentBlack);
        drawCasePanel(g, juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f), 7.0f);
    }

    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                           const juce::String& text, const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override
    {
        if (isSeparator)
        {
            g.setColour(juce::Colour(0x24ffffff));
            g.fillRect(area.reduced(10, 0).withSizeKeepingCentre(area.getWidth() - 20, 1));
            return;
        }
        juce::Colour white(juce::Colours::white);
        if (isHighlighted && isActive)
        {
            const auto hr = area.toFloat().reduced(4.0f, 1.0f);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a7be0), 0.0f, hr.getY(),
                                                   juce::Colour(0xff2457a8), 0.0f, hr.getBottom(), false));
            g.fillRoundedRectangle(hr, 5.0f);
        }
        LookAndFeel_V4::drawPopupMenuItem(g, area, false, isActive, false, isTicked, hasSubMenu, text,
                                          shortcutKeyText, icon, (isHighlighted && isActive) ? &white : textColour);
    }

    void drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& sectionName) override
    {
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        const auto t  = sectionName.toUpperCase();
        const int tw  = juce::GlyphArrangement::getStringWidthInt(g.getCurrentFont(), t) + 16;
        const auto r  = juce::Rectangle<float>(8.0f, static_cast<float>(area.getY()) + 4.0f,
                                               static_cast<float>(std::min(tw, area.getWidth() - 16)),
                                               static_cast<float>(area.getHeight()) - 7.0f);
        g.setColour(juce::Colour(0xff0f1114));
        g.fillRoundedRectangle(r, 3.0f);
        g.setColour(juce::Colour(0xff8fb8ea));
        g.drawText(t, r.reduced(8.0f, 0.0f).toNearestInt(), juce::Justification::centredLeft, false);
    }

    void preparePopupMenuWindow(juce::Component& window) override
    {
        // Open with a short fade instead of popping in.
        window.setAlpha(0.0f);
        juce::Component::SafePointer<juce::Component> safe(&window);
        for (int i = 1; i <= 6; ++i)
            juce::Timer::callAfterDelay(16 * i, [safe, i] { if (safe != nullptr) safe->setAlpha(static_cast<float>(i) / 6.0f); });
    }

private:
    void ensureCapTextureCached(int capDiameterPx);
    void ensureSilverCapTextureCached(int capDiameterPx);

    juce::Image champagneCapCache;
    int cachedCapDiameter = 0;

    juce::Image silverCapCache;
    int cachedSilverCapDiameter = 0;
};

} // namespace BossBD2Sim::UI
