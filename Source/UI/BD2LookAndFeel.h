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
        RT2ConcentricInner  = 5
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

private:
    void ensureCapTextureCached(int capDiameterPx);
    void ensureSilverCapTextureCached(int capDiameterPx);
    void drawBossWazaKnob(juce::Graphics& g,
                          juce::Rectangle<float> bounds,
                          float angle,
                          bool silverCap = false);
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

    juce::Image champagneCapCache;
    int cachedCapDiameter = 0;

    juce::Image silverCapCache;
    int cachedSilverCapDiameter = 0;
};

} // namespace BossBD2Sim::UI
