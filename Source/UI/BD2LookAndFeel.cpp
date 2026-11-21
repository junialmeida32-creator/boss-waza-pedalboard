#include "BD2LookAndFeel.h"

#include <cmath>
#include <cstdint>
#include <numbers>

namespace BossBD2Sim::UI
{

BD2LookAndFeel::BD2LookAndFeel()
{
    setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::white);
    setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff141619));
}

void BD2LookAndFeel::ensureCapTextureCached(int capDiameterPx)
{
    const int targetSize = std::max(32, capDiameterPx * 2); // 2x Retina
    if (champagneCapCache.isValid() && cachedCapDiameter == targetSize)
        return;

    cachedCapDiameter = targetSize;
    champagneCapCache = juce::Image(juce::Image::ARGB, targetSize, targetSize, true);

    const float c = static_cast<float>(targetSize) * 0.5f;
    const float r = c - 1.0f;

    std::uint32_t rng = 0x9E3779B9u;

    for (int py = 0; py < targetSize; ++py)
    {
        for (int px = 0; px < targetSize; ++px)
        {
            const float dx   = static_cast<float>(px) - c;
            const float dy   = static_cast<float>(py) - c;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > r)
                continue;

            const float theta = std::atan2(dy, dx);

            // Conical anisotropic ("hourglass") brushed champagne/gold reflection
            // Bright lobes around ~ -60 deg (top-left light) and +120 deg (bottom-right)
            const float aniso = 0.5f + 0.5f * std::cos(2.0f * (theta + 0.85f));
            const float sheen = std::pow(aniso, 1.8f);

            // Subtle radial brushed metal micro-grain
            rng = rng * 1664525u + 1013904223u;
            const float noise = (static_cast<float>(rng & 0xFFu) / 255.0f - 0.5f) * 0.04f;

            // Circular brushed rings
            const float ring = std::sin(dist * 0.55f) * 0.02f;

            const float lum = std::clamp(0.62f + 0.30f * sheen + noise + ring, 0.25f, 0.98f);

            // Champagne / warm gold tint
            const auto red   = static_cast<juce::uint8>(std::clamp(lum * 242.0f, 0.0f, 255.0f));
            const auto green = static_cast<juce::uint8>(std::clamp(lum * 220.0f, 0.0f, 255.0f));
            const auto blue  = static_cast<juce::uint8>(std::clamp(lum * 168.0f, 0.0f, 255.0f));

            champagneCapCache.setPixelAt(px, py, juce::Colour(red, green, blue));
        }
    }
}

void BD2LookAndFeel::ensureSilverCapTextureCached(int capDiameterPx)
{
    const int targetSize = std::max(32, capDiameterPx * 2); // 2x Retina
    if (silverCapCache.isValid() && cachedSilverCapDiameter == targetSize)
        return;

    cachedSilverCapDiameter = targetSize;
    silverCapCache = juce::Image(juce::Image::ARGB, targetSize, targetSize, true);

    const float c = static_cast<float>(targetSize) * 0.5f;
    const float r = c - 1.0f;

    std::uint32_t rng = 0x7F4A7C15u;

    for (int py = 0; py < targetSize; ++py)
    {
        for (int px = 0; px < targetSize; ++px)
        {
            const float dx   = static_cast<float>(px) - c;
            const float dy   = static_cast<float>(py) - c;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > r)
                continue;

            const float theta = std::atan2(dy, dx);
            const float aniso = 0.5f + 0.5f * std::cos(2.0f * (theta + 0.85f));
            const float sheen = std::pow(aniso, 1.75f);

            rng = rng * 1664525u + 1013904223u;
            const float noise = (static_cast<float>(rng & 0xFFu) / 255.0f - 0.5f) * 0.035f;
            const float ring  = std::sin(dist * 0.55f) * 0.018f;

            // Cool brushed silver aluminum (#9CA4AE -> #CDD5DD -> #F4F8FC)
            const float t = std::clamp(0.48f + 0.48f * sheen + noise + ring, 0.0f, 1.0f);
            const auto red   = static_cast<juce::uint8>(std::clamp(156.0f + t * (244.0f - 156.0f), 0.0f, 255.0f));
            const auto green = static_cast<juce::uint8>(std::clamp(164.0f + t * (248.0f - 164.0f), 0.0f, 255.0f));
            const auto blue  = static_cast<juce::uint8>(std::clamp(172.0f + t * (252.0f - 172.0f), 0.0f, 255.0f));

            silverCapCache.setPixelAt(px, py, juce::Colour(red, green, blue));
        }
    }
}

void BD2LookAndFeel::drawRotarySlider(juce::Graphics& g,
                                      int x,
                                      int y,
                                      int width,
                                      int height,
                                      float sliderPosProportional,
                                      float rotaryStartAngle,
                                      float rotaryEndAngle,
                                      juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(2.0f);
    const float angle = rotaryStartAngle
                      + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    const int styleInt = static_cast<int>(slider.getProperties().getWithDefault("px1KnobStyle", 0));
    if (styleInt == static_cast<int>(KnobStyle::PX1BlueLarge))
        drawPX1BlueKnob(g, bounds, angle, false);
    else if (styleInt == static_cast<int>(KnobStyle::PX1BlueSmallKnurled))
        drawPX1BlueKnob(g, bounds, angle, true);
    else if (styleInt == static_cast<int>(KnobStyle::BossBlackSilverCap))
        drawBossWazaKnob(g, bounds, angle, true);
    else
        drawBossWazaKnob(g, bounds, angle, false);
}

void BD2LookAndFeel::drawPX1BlueKnob(juce::Graphics& g,
                                     juce::Rectangle<float> bounds,
                                     float angle,
                                     bool knurledSmall)
{
    const float diameter = std::min(bounds.getWidth(), bounds.getHeight()) - 4.0f;
    if (diameter <= 6.0f)
        return;

    const float radius = diameter * 0.5f;
    const auto centre  = bounds.getCentre();

    // 1. Realistic drop shadow on pearl-white chassis
    {
        const auto shadowBounds = juce::Rectangle<float>(
            centre.x - radius,
            centre.y - radius + 4.5f,
            diameter,
            diameter);

        juce::ColourGradient shadowGrad(
            juce::Colour(0x88041830), centre.x, centre.y + 4.5f,
            juce::Colour(0x00041830), centre.x, centre.y + radius + 7.5f,
            true);
        g.setGradientFill(shadowGrad);
        g.fillEllipse(shadowBounds.expanded(4.5f));
    }

    // 2. Cobalt/Royal blue plastic skirt: 6-lobe scalloped (large) OR vertically knurled cylinder (small)
    juce::Path skirtPath;
    {
        const int kSteps    = knurledSmall ? 180 : 120;
        const int kLobes    = knurledSmall ? 32 : 6;
        const float baseR   = radius * 0.94f;
        const float lobeAmp = radius * (knurledSmall ? 0.028f : 0.068f);

        for (int i = 0; i <= kSteps; ++i)
        {
            const float t     = static_cast<float>(i) / static_cast<float>(kSteps);
            const float theta = t * 2.0f * std::numbers::pi_v<float>;
            const float mod   = std::cos(static_cast<float>(kLobes) * (theta - angle));
            const float r     = baseR - lobeAmp * (0.5f - 0.5f * mod);

            const float px = centre.x + r * std::sin(theta);
            const float py = centre.y - r * std::cos(theta);
            if (i == 0)
                skirtPath.startNewSubPath(px, py);
            else
                skirtPath.lineTo(px, py);
        }
        skirtPath.closeSubPath();

        // Vibrant cobalt/royal blue gradient (#3D9AEF -> #0E67BC -> #042042)
        juce::ColourGradient blueGrad(
            juce::Colour(0xff3d9aef), centre.x - radius * 0.45f, centre.y - radius * 0.55f,
            juce::Colour(0xff042042), centre.x + radius * 0.45f, centre.y + radius * 0.60f,
            false);
        blueGrad.addColour(0.28, juce::Colour(0xff2582d6));
        blueGrad.addColour(0.55, juce::Colour(0xff0e67bc));
        blueGrad.addColour(0.78, juce::Colour(0xff063468));
        g.setGradientFill(blueGrad);
        g.fillPath(skirtPath);

        g.setColour(juce::Colour(0x559cd0ff));
        g.strokePath(skirtPath, juce::PathStrokeType(1.0f));
    }

    // 3. Inner blue cylindrical body + chamfered ring
    const float innerBodyR = radius * (knurledSmall ? 0.86f : 0.77f);
    const auto innerBounds = juce::Rectangle<float>(
        centre.x - innerBodyR, centre.y - innerBodyR, innerBodyR * 2.0f, innerBodyR * 2.0f);

    {
        juce::ColourGradient innerGrad(
            juce::Colour(0xff2582d6), innerBounds.getX(), innerBounds.getY(),
            juce::Colour(0xff063468), innerBounds.getRight(), innerBounds.getBottom(),
            false);
        innerGrad.addColour(0.5, juce::Colour(0xff0a539e));
        g.setGradientFill(innerGrad);
        g.fillEllipse(innerBounds);

        g.setColour(juce::Colour(0x45ffffff));
        g.drawEllipse(innerBounds, 0.9f);
    }

    // 4. Cool brushed silver aluminum top cap (2x Retina cached, 46% on large / 64% on small knurled, clean without notch)
    const float capR      = radius * (knurledSmall ? 0.64f : 0.46f);
    const auto capBounds  = juce::Rectangle<float>(centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
    const int capPx       = std::max(16, static_cast<int>(std::ceil(capR * 2.0f)));
    ensureSilverCapTextureCached(capPx);

    {
        juce::Graphics::ScopedSaveState save(g);
        juce::Path clipCircle;
        clipCircle.addEllipse(capBounds);
        g.reduceClipRegion(clipCircle);

        g.setColour(juce::Colours::white);
        g.drawImage(silverCapCache, capBounds, juce::RectanglePlacement::stretchToFit);

        // Thin brushed silver chamfer ring
        g.setColour(juce::Colour(0x88ffffff));
        g.drawEllipse(capBounds.reduced(0.6f), 1.0f);
        g.setColour(juce::Colour(0x66063468));
        g.drawEllipse(capBounds, 0.9f);
    }
}

void BD2LookAndFeel::drawBossWazaKnob(juce::Graphics& g,
                                      juce::Rectangle<float> bounds,
                                      float angle,
                                      bool silverCap)
{
    const float diameter = std::min(bounds.getWidth(), bounds.getHeight()) - 4.0f;
    if (diameter <= 6.0f)
        return;

    const float radius = diameter * 0.5f;
    const auto centre  = bounds.getCentre();

    // 1. Soft studio drop shadow underneath the knob
    {
        const auto shadowBounds = juce::Rectangle<float>(
            centre.x - radius,
            centre.y - radius + 5.5f,
            diameter,
            diameter);

        juce::ColourGradient shadowGrad(
            juce::Colour(0xaa000000), centre.x, centre.y + 5.5f,
            juce::Colour(0x00000000), centre.x, centre.y + radius + 8.0f,
            true);
        g.setGradientFill(shadowGrad);
        g.fillEllipse(shadowBounds.expanded(5.0f));
    }

    // 2. Scalloped 6-lobe glossy black Boss skirt
    juce::Path skirtPath;
    {
        constexpr int kSteps = 120;
        constexpr int kLobes = 6;
        const float baseR    = radius * 0.94f;
        const float lobeAmp  = radius * 0.065f;

        for (int i = 0; i <= kSteps; ++i)
        {
            const float t     = static_cast<float>(i) / static_cast<float>(kSteps);
            const float theta = t * 2.0f * std::numbers::pi_v<float>;
            // Concave scalloped lobes rotated with the knob angle
            const float mod   = std::cos(static_cast<float>(kLobes) * (theta - angle));
            const float r     = baseR - lobeAmp * (0.5f - 0.5f * mod);

            const float px = centre.x + r * std::sin(theta);
            const float py = centre.y - r * std::cos(theta);

            if (i == 0)
                skirtPath.startNewSubPath(px, py);
            else
                skirtPath.lineTo(px, py);
        }
        skirtPath.closeSubPath();

        juce::ColourGradient skirtGrad(
            juce::Colour(0xff2c3037), centre.x - radius * 0.4f, centre.y - radius * 0.55f,
            juce::Colour(0xff090a0c), centre.x + radius * 0.45f, centre.y + radius * 0.6f,
            false);
        skirtGrad.addColour(0.45, juce::Colour(0xff15171b));
        g.setGradientFill(skirtGrad);
        g.fillPath(skirtPath);

        // Specular rim highlight on top edge of scalloped skirt
        g.setColour(juce::Colour(0x40ffffff));
        g.strokePath(skirtPath, juce::PathStrokeType(1.1f));
    }

    // 3. Inner cylindrical black body + chamfered ring
    const float innerBodyR = radius * 0.78f;
    const auto innerBounds = juce::Rectangle<float>(
        centre.x - innerBodyR,
        centre.y - innerBodyR,
        innerBodyR * 2.0f,
        innerBodyR * 2.0f);

    {
        juce::ColourGradient innerGrad(
            juce::Colour(0xff24282e), centre.x - innerBodyR * 0.5f, centre.y - innerBodyR * 0.5f,
            juce::Colour(0xff0b0c0f), centre.x + innerBodyR * 0.6f, centre.y + innerBodyR * 0.6f,
            false);
        g.setGradientFill(innerGrad);
        g.fillEllipse(innerBounds);

        g.setColour(juce::Colour(0x55000000));
        g.drawEllipse(innerBounds, 1.2f);
    }

    // 4. Cached 2x Retina Brushed Metallic Center Cap (Champagne/Gold or Cold Silver)
    const float capRadius = radius * 0.58f;
    const auto capBounds = juce::Rectangle<float>(
        centre.x - capRadius,
        centre.y - capRadius,
        capRadius * 2.0f,
        capRadius * 2.0f);

    const int capDiamPx = static_cast<int>(std::ceil(capRadius * 2.0f));
    if (silverCap)
        ensureSilverCapTextureCached(capDiamPx);
    else
        ensureCapTextureCached(capDiamPx);

    {
        juce::Graphics::ScopedSaveState saveState(g);
        juce::Path clipCircle;
        clipCircle.addEllipse(capBounds);
        g.reduceClipRegion(clipCircle);

        g.drawImage(silverCap ? silverCapCache : champagneCapCache,
                    capBounds,
                    juce::RectanglePlacement::stretchToFit);

        // Subtle metallic ring highlight
        g.setColour(silverCap ? juce::Colour(0x66e8f2f8) : juce::Colour(0x66fff6dc));
        g.drawEllipse(capBounds.reduced(0.8f), 1.0f);
    }

    g.setColour(juce::Colour(0x99000000));
    g.drawEllipse(capBounds, 1.1f);

    // 5. High-contrast thick white indicator line on the black rim
    {
        const float pointerInnerR = capRadius * 0.92f;
        const float pointerOuterR = radius * 0.91f;
        const float thickness     = std::max(2.6f, radius * 0.085f);

        const float sinA = std::sin(angle);
        const float cosA = -std::cos(angle);

        const juce::Line<float> pointerLine(
            centre.x + pointerInnerR * sinA,
            centre.y + pointerInnerR * cosA,
            centre.x + pointerOuterR * sinA,
            centre.y + pointerOuterR * cosA);

        g.setColour(juce::Colour(0x77000000));
        g.drawLine(juce::Line<float>(pointerLine.getStart().translated(0.0f, 0.9f),
                                     pointerLine.getEnd().translated(0.0f, 0.9f)),
                   thickness + 0.8f);

        g.setColour(juce::Colours::white);
        g.drawLine(pointerLine, thickness);
    }
}

void BD2LookAndFeel::drawButtonText(juce::Graphics& g,
                                    juce::TextButton& button,
                                    bool /*shouldDrawButtonAsHighlighted*/,
                                    bool /*shouldDrawButtonAsDown*/)
{
    const auto text = button.getButtonText();
    const auto col  = button.findColour(button.getToggleState()
                                            ? juce::TextButton::textColourOnId
                                            : juce::TextButton::textColourOffId)
                          .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f);
    g.setColour(col);

    if (text == "-" || text == "+" || text == "<" || text == ">")
    {
        const float cx = static_cast<float>(button.getWidth()) * 0.5f;
        const float cy = static_cast<float>(button.getHeight()) * 0.5f;
        juce::Path p;

        if (text == "-" || text == "+")
        {
            p.startNewSubPath(cx - 3.5f, cy);
            p.lineTo(cx + 3.5f, cy);
            if (text == "+")
            {
                p.startNewSubPath(cx, cy - 3.5f);
                p.lineTo(cx, cy + 3.5f);
            }
        }
        else if (text == "<")
        {
            p.startNewSubPath(cx + 2.0f, cy - 3.5f);
            p.lineTo(cx - 2.0f, cy);
            p.lineTo(cx + 2.0f, cy + 3.5f);
        }
        else // ">"
        {
            p.startNewSubPath(cx - 2.0f, cy - 3.5f);
            p.lineTo(cx + 2.0f, cy);
            p.lineTo(cx - 2.0f, cy + 3.5f);
        }

        g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        return;
    }

    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawFittedText(text,
                     button.getLocalBounds().reduced(2, 1),
                     juce::Justification::centred,
                     1,
                     0.60f);
}

} // namespace BossBD2Sim::UI
