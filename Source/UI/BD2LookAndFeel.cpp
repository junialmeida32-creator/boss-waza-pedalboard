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

    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1b1f26));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffe4e9f0));
    setColour(juce::PopupMenu::headerTextColourId, juce::Colour(0xff7fa8d8));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff2c5ea8));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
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
    else if (styleInt == static_cast<int>(KnobStyle::RT2ConcentricOuter))
        drawRT2ConcentricOuter(g, bounds, angle);
    else if (styleInt == static_cast<int>(KnobStyle::RT2ConcentricInner))
        drawRT2ConcentricInner(g, bounds, angle);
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

void BD2LookAndFeel::drawRT2ConcentricOuter(juce::Graphics& g,
                                            juce::Rectangle<float> bounds,
                                            float angle)
{
    const float diameter = std::min(bounds.getWidth(), bounds.getHeight()) - 4.0f;
    if (diameter <= 6.0f)
        return;

    const float radius = diameter * 0.5f;
    const auto centre  = bounds.getCentre();

    // 1. Drop shadow under outer concentric ring
    {
        juce::ColourGradient shadowGrad(
            juce::Colour(0xa8000000), centre.x, centre.y + 4.5f,
            juce::Colour(0x00000000), centre.x, centre.y + radius + 7.0f,
            true);
        g.setGradientFill(shadowGrad);
        g.fillEllipse(centre.x - radius - 4.0f, centre.y - radius + 1.5f,
                      (radius + 4.0f) * 2.0f, (radius + 4.0f) * 2.0f);
    }

    // 2. Scalloped 6-lobe glossy black outer ring
    {
        juce::Path skirtPath;
        constexpr int kSteps = 120;
        constexpr int kLobes = 6;
        const float baseR    = radius * 0.94f;
        const float lobeAmp  = radius * 0.068f;

        for (int i = 0; i <= kSteps; ++i)
        {
            const float t     = static_cast<float>(i) / static_cast<float>(kSteps);
            const float theta = t * 2.0f * std::numbers::pi_v<float>;
            const float mod   = std::cos(static_cast<float>(kLobes) * (theta - angle));
            const float r     = baseR - lobeAmp * (0.5f - 0.5f * mod);

            const float px = centre.x + r * std::sin(theta);
            const float py = centre.y - r * std::cos(theta);
            if (i == 0) skirtPath.startNewSubPath(px, py);
            else        skirtPath.lineTo(px, py);
        }
        skirtPath.closeSubPath();

        juce::ColourGradient skirtGrad(
            juce::Colour(0xff2d3138), centre.x - radius * 0.4f, centre.y - radius * 0.55f,
            juce::Colour(0xff08090b), centre.x + radius * 0.45f, centre.y + radius * 0.6f,
            false);
        skirtGrad.addColour(0.45, juce::Colour(0xff14161a));
        g.setGradientFill(skirtGrad);
        g.fillPath(skirtPath);

        g.setColour(juce::Colour(0x46ffffff));
        g.strokePath(skirtPath, juce::PathStrokeType(1.1f));
    }

    // 3. Dark recessed inner collar separating outer ring from inner knob
    {
        const float collarR = radius * 0.69f;
        const juce::Rectangle<float> collarBounds(centre.x - collarR, centre.y - collarR, collarR * 2.0f, collarR * 2.0f);
        juce::ColourGradient collarGrad(
            juce::Colour(0xff101216), centre.x - collarR * 0.4f, centre.y - collarR * 0.4f,
            juce::Colour(0xff060709), centre.x + collarR * 0.5f, centre.y + collarR * 0.5f,
            false);
        g.setGradientFill(collarGrad);
        g.fillEllipse(collarBounds);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawEllipse(collarBounds, 0.9f);
    }

    // 4. Crisp silver-white outer ring pointer tick (visible between inner cap & outer scalloped rim)
    {
        const float innerR    = radius * 0.68f;
        const float outerR    = radius * 0.92f;
        const float thickness = std::max(2.2f, radius * 0.068f);
        const float sinA      = std::sin(angle);
        const float cosA      = -std::cos(angle);
        const juce::Line<float> tick(
            centre.x + innerR * sinA, centre.y + innerR * cosA,
            centre.x + outerR * sinA, centre.y + outerR * cosA);

        g.setColour(juce::Colour(0x88000000));
        g.drawLine(tick.getStart().x, tick.getStart().y + 0.8f,
                   tick.getEnd().x, tick.getEnd().y + 0.8f,
                   thickness + 0.7f);
        g.setColour(juce::Colour(0xffeef2f8));
        g.drawLine(tick, thickness);
    }
}

void BD2LookAndFeel::drawRT2ConcentricInner(juce::Graphics& g,
                                            juce::Rectangle<float> bounds,
                                            float angle)
{
    const float diameter = std::min(bounds.getWidth(), bounds.getHeight()) - 2.0f;
    if (diameter <= 6.0f)
        return;

    const float radius = diameter * 0.5f;
    const auto centre  = bounds.getCentre();

    // 1. Soft shadow cast by elevated upper stacked knob onto outer collar
    {
        const float shR = radius * 0.98f;
        juce::ColourGradient shGrad(
            juce::Colour(0xb0000000), centre.x, centre.y + 3.0f,
            juce::Colour(0x00000000), centre.x, centre.y + shR + 5.0f,
            true);
        g.setGradientFill(shGrad);
        g.fillEllipse(centre.x - shR - 2.0f, centre.y - shR + 1.0f,
                      (shR + 2.0f) * 2.0f, (shR + 2.0f) * 2.0f);
    }

    // 2. Narrow glossy black fluted bevel skirt around silver cap
    {
        const float ringR = radius * 0.95f;
        const juce::Rectangle<float> ringBounds(centre.x - ringR, centre.y - ringR, ringR * 2.0f, ringR * 2.0f);
        juce::ColourGradient ringGrad(
            juce::Colour(0xff2c3038), centre.x - ringR * 0.5f, centre.y - ringR * 0.5f,
            juce::Colour(0xff08090c), centre.x + ringR * 0.6f, centre.y + ringR * 0.6f,
            false);
        g.setGradientFill(ringGrad);
        g.fillEllipse(ringBounds);
        g.setColour(juce::Colour(0x45ffffff));
        g.drawEllipse(ringBounds.reduced(0.5f), 0.9f);
    }

    // 3. Elevated brushed-silver metallic top cap
    const float capRadius = radius * 0.72f;
    const auto capBounds  = juce::Rectangle<float>(centre.x - capRadius, centre.y - capRadius,
                                                   capRadius * 2.0f, capRadius * 2.0f);
    ensureSilverCapTextureCached(static_cast<int>(std::ceil(capRadius * 2.0f)));
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path clip;
        clip.addEllipse(capBounds);
        g.reduceClipRegion(clip);
        g.drawImage(silverCapCache, capBounds, juce::RectanglePlacement::stretchToFit);
        g.setColour(juce::Colour(0x78e8f2f8));
        g.drawEllipse(capBounds.reduced(0.7f), 0.9f);
    }
    g.setColour(juce::Colour(0xaa000000));
    g.drawEllipse(capBounds, 1.0f);

    // 4. High-contrast white pointer notch extending onto the silver cap top
    {
        const float innerR    = capRadius * 0.25f;
        const float outerR    = radius * 0.93f;
        const float thickness = std::max(2.4f, radius * 0.09f);
        const float sinA      = std::sin(angle);
        const float cosA      = -std::cos(angle);
        const juce::Line<float> ptr(
            centre.x + innerR * sinA, centre.y + innerR * cosA,
            centre.x + outerR * sinA, centre.y + outerR * cosA);

        g.setColour(juce::Colour(0x66000000));
        g.drawLine(ptr, thickness + 1.0f);
        g.setColour(juce::Colours::white);
        g.drawLine(ptr, thickness);
    }
}

void BD2LookAndFeel::drawButtonBackground(juce::Graphics& g,
                                          juce::Button& button,
                                          const juce::Colour& backgroundColour,
                                          bool shouldDrawButtonAsHighlighted,
                                          bool shouldDrawButtonAsDown)
{
    if (static_cast<bool>(button.getProperties().getWithDefault("dc2wPushBtn", false)))
    {
        const auto bounds = button.getLocalBounds().toFloat();
        const float w     = bounds.getWidth();
        const float h     = bounds.getHeight();
        if (w <= 2.0f || h <= 2.0f)
            return;

        const float slotCorner = std::min(3.5f, w * 0.14f);

        // Dark recessed push-button housing slot
        g.setColour(juce::Colour(0xff08090c));
        g.fillRoundedRectangle(bounds, slotCorner);
        g.setColour(juce::Colour(0x35ffffff));
        g.drawRoundedRectangle(bounds.reduced(0.4f), slotCorner, 0.8f);

        // Tall brushed-silver metallic push switch cap
        const float inset = std::max(1.5f, w * 0.085f);
        const auto cap    = bounds.reduced(inset);
        const float capCorner = std::max(1.2f, slotCorner - 0.8f);

        const float pressShift = shouldDrawButtonAsDown ? -0.10f : (shouldDrawButtonAsHighlighted ? 0.06f : 0.0f);
        const auto topSilver   = juce::Colour(0xfff0f2f5).brighter(pressShift);
        const auto botSilver   = juce::Colour(0xffb4bac2).brighter(pressShift);

        juce::ColourGradient silverGrad(
            topSilver, cap.getX(), cap.getY(),
            botSilver, cap.getX(), cap.getBottom(),
            false);
        silverGrad.addColour(0.45, juce::Colour(0xffdde1e7).brighter(pressShift));
        g.setGradientFill(silverGrad);
        g.fillRoundedRectangle(cap, capCorner);

        // 3D bevel: bright top/left rim & dark bottom/right rim
        g.setColour(juce::Colour(0xb8ffffff));
        g.drawHorizontalLine(juce::roundToInt(cap.getY() + 0.5f), cap.getX() + 1.0f, cap.getRight() - 1.0f);
        g.drawVerticalLine(juce::roundToInt(cap.getX() + 0.5f), cap.getY() + 1.0f, cap.getBottom() - 1.0f);

        g.setColour(juce::Colour(0x88000000));
        g.drawHorizontalLine(juce::roundToInt(cap.getBottom() - 0.8f), cap.getX() + 1.0f, cap.getRight() - 1.0f);
        g.drawRoundedRectangle(cap, capCorner, 0.8f);

        // Small recessed rectangular LED indicator window near top center
        const float winW = std::max(4.0f, cap.getWidth() * 0.40f);
        const float winH = std::max(3.0f, cap.getHeight() * 0.13f);
        const juce::Rectangle<float> winRect(
            cap.getCentreX() - winW * 0.5f,
            cap.getY() + cap.getHeight() * 0.16f,
            winW, winH);

        g.setColour(juce::Colour(0xff101216));
        g.fillRoundedRectangle(winRect.expanded(0.8f), 1.0f);

        if (button.getToggleState())
        {
            juce::ColourGradient redGlow(
                juce::Colour(0x88ff2e28), winRect.getCentreX(), winRect.getCentreY(),
                juce::Colour(0x00ff2e28), winRect.getCentreX(), winRect.getCentreY() + winW * 0.9f,
                true);
            g.setGradientFill(redGlow);
            g.fillEllipse(winRect.expanded(winH * 1.4f, winH * 1.1f));

            g.setColour(juce::Colour(0xffee2220));
            g.fillRoundedRectangle(winRect, 0.8f);
            g.setColour(juce::Colour(0xccffa8a4));
            g.fillRect(winRect.getX() + 0.8f, winRect.getY() + 0.5f, winRect.getWidth() - 1.6f, std::max(0.8f, winH * 0.25f));
        }
        else
        {
            g.setColour(juce::Colour(0xff1b1d22));
            g.fillRoundedRectangle(winRect, 0.8f);
        }
        return;
    }

    juce::LookAndFeel_V4::drawButtonBackground(g, button, backgroundColour,
                                               shouldDrawButtonAsHighlighted,
                                               shouldDrawButtonAsDown);
}

void BD2LookAndFeel::drawButtonText(juce::Graphics& g,
                                    juce::TextButton& button,
                                    bool /*shouldDrawButtonAsHighlighted*/,
                                    bool /*shouldDrawButtonAsDown*/)
{
    if (static_cast<bool>(button.getProperties().getWithDefault("dc2wPushBtn", false)))
        return;

    const auto text = button.getButtonText();
    const auto col  = button.findColour(button.getToggleState()
                                            ? juce::TextButton::textColourOnId
                                            : juce::TextButton::textColourOffId)
                          .withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.5f);
    g.setColour(col);

    if (text == "-" || text == "+" || text == "<" || text == ">" || text == "...")
    {
        const float cx = static_cast<float>(button.getWidth()) * 0.5f;
        const float cy = static_cast<float>(button.getHeight()) * 0.5f;
        juce::Path p;

        if (text == "...")
        {
            constexpr float r = 1.45f;
            for (float dx : { -4.8f, 0.0f, 4.8f })
                g.fillEllipse(cx + dx - r, cy - r, r * 2.0f, r * 2.0f);
            return;
        }
        else if (text == "-" || text == "+")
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

    if (static_cast<bool>(button.getProperties().getWithDefault("dropdownArrow", false)))
    {
        const auto area    = button.getLocalBounds().reduced(8, 2);
        const auto textArea = area.withTrimmedRight(14);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText(text, textArea, juce::Justification::centredLeft, 1, 0.70f);

        const float cx = static_cast<float>(area.getRight() - 5);
        const float cy = static_cast<float>(area.getCentreY());
        juce::Path chev;
        chev.startNewSubPath(cx - 3.5f, cy - 1.8f);
        chev.lineTo(cx, cy + 2.0f);
        chev.lineTo(cx + 3.5f, cy - 1.8f);
        g.strokePath(chev, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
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
