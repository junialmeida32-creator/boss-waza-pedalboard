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

    juce::Rectangle<int> getTooltipBounds(const juce::String& tipText,
                                          juce::Point<int> screenPos,
                                          juce::Rectangle<int> parentArea) override
    {
        juce::AttributedString s;
        s.setJustification(juce::Justification::centredLeft);
        s.append(tipText, juce::Font(juce::FontOptions(12.0f).withStyle("Medium")), juce::Colour(0xffedf3fc));
        juce::TextLayout tl;
        tl.createLayout(s, 310.0f);
        const int w = static_cast<int>(std::ceil(tl.getWidth())) + 22;
        const int h = static_cast<int>(std::ceil(tl.getHeight())) + 14;
        juce::Rectangle<int> b(screenPos.x + 10, screenPos.y + 18, w, h);
        return b.constrainedWithin(parentArea.reduced(6));
    }

    void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        const auto bounds = juce::Rectangle<float>(0.5f, 0.5f,
                                                   static_cast<float>(width) - 1.0f,
                                                   static_cast<float>(height) - 1.0f);
        g.setColour(juce::Colour(0xf212161f));
        g.fillRoundedRectangle(bounds, 7.0f);
        g.setColour(juce::Colour(0xff46566e));
        g.drawRoundedRectangle(bounds, 7.0f, 1.1f);

        juce::AttributedString s;
        s.setJustification(juce::Justification::centredLeft);
        s.append(text, juce::Font(juce::FontOptions(12.0f).withStyle("Medium")), juce::Colour(0xffedf3fc));
        juce::TextLayout tl;
        tl.createLayout(s, static_cast<float>(width - 22));
        tl.draw(g, juce::Rectangle<float>(11.0f, 7.0f,
                                          static_cast<float>(width - 22),
                                          static_cast<float>(height - 14)));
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
