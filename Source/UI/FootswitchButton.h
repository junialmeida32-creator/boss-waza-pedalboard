#pragma once

#include <cstdint>
#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace BossBD2Sim::UI
{

/**
 * @brief Photorealistic Boss Waza Craft rubber treadle footswitch.
 *
 * Matches the Boss BD-2w reference photo:
 *  - Matte black textured rubber pad (#1D1F22) with chamfered inner border
 *  - Upper half: embossed Boss geometric emblem + wide geometric BOSS lettering
 *  - Lower half: recessed dark plaque with brush-style "技" and "WAZA CRAFT"
 *    framed by thin silver-gray horizontal lines above and below
 *  - 2 px press travel and shadow reduction on click
 */
class FootswitchButton final : public juce::ToggleButton
{
public:
    FootswitchButton()
    {
        setClickingTogglesState(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(false);
    }

    void setShowWazaBadge(bool shouldShow) noexcept
    {
        if (showWazaBadge != shouldShow)
        {
            showWazaBadge = shouldShow;
            repaint();
        }
    }

    void setTopThirdBossLogo(bool topThird) noexcept
    {
        if (topThirdBossLogo != topThird)
        {
            topThirdBossLogo = topThird;
            repaint();
        }
    }

    void setMomentaryMode(bool isMomentary) noexcept
    {
        if (momentaryMode != isMomentary)
        {
            momentaryMode = isMomentary;
            setClickingTogglesState(!momentaryMode);
        }
    }

    std::function<void(bool)> onMomentaryPressChanged;

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (momentaryMode && e.mods.isLeftButtonDown())
        {
            if (onMomentaryPressChanged)
                onMomentaryPressChanged(true);
        }
        juce::ToggleButton::mouseDown(e);
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (momentaryMode)
        {
            if (onMomentaryPressChanged)
                onMomentaryPressChanged(false);
        }
        juce::ToggleButton::mouseUp(e);
    }

    ~FootswitchButton() override = default;

    void resized() override
    {
        rubberCache = {};
    }

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        if (bounds.getWidth() <= 40.0f || bounds.getHeight() <= 40.0f)
            return;

        ensureRubberTextureCached(bounds);

        const float pressOffsetY = shouldDrawButtonAsDown ? 2.0f : 0.0f;
        const float shadowAlpha  = shouldDrawButtonAsDown ? 0.25f : 0.65f;
        const float shadowOffset = shouldDrawButtonAsDown ? 2.0f : 4.0f;

        const auto plateBounds = bounds.translated(0.0f, pressOffsetY);

        // 1. Recessed shadow around the rubber treadle
        g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, shadowAlpha));
        g.fillRoundedRectangle(plateBounds.translated(0.0f, shadowOffset), 6.0f);

        // 2. Outer dark bevel edge
        g.setColour(juce::Colour(0xff0b0d10));
        g.fillRoundedRectangle(plateBounds, 6.0f);

        // 3. Matte black rubber pad (#1D1F22) with cached micro-grain
        const auto rubberBounds = plateBounds.reduced(2.5f, 2.5f);
        {
            juce::Graphics::ScopedSaveState save(g);
            juce::Path clip;
            clip.addRoundedRectangle(rubberBounds, 4.5f);
            g.reduceClipRegion(clip);

            g.drawImage(rubberCache, rubberBounds, juce::RectanglePlacement::stretchToFit);

            if (shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown)
            {
                g.setColour(juce::Colour(0x08ffffff));
                g.fillRect(rubberBounds);
            }
        }

        // Subtle chamfered highlight/shadow on rubber edge
        g.setColour(juce::Colour(0x20ffffff));
        g.drawRoundedRectangle(rubberBounds.reduced(0.5f), 4.5f, 0.9f);
        g.setColour(juce::Colour(0xaa000000));
        g.drawRoundedRectangle(rubberBounds, 4.5f, 1.0f);

        // 4. Upper half (or top third for PX-1): Embossed Boss emblem + wide BOSS lettering
        const float s = rubberBounds.getWidth() / 276.0f;
        {
            const auto upperHalf = topThirdBossLogo
                                       ? rubberBounds.withTrimmedBottom(rubberBounds.getHeight() * 0.62f)
                                       : rubberBounds.withTrimmedBottom(rubberBounds.getHeight() * 0.50f);
            const float cx       = upperHalf.getCentreX();
            const float cy       = upperHalf.getCentreY() + (topThirdBossLogo ? 1.0f * s : 2.0f * s);

            const float fontSz  = (topThirdBossLogo ? 33.0f : 30.0f) * s;
            const auto bossFont = juce::Font(juce::FontOptions("Arial Black", fontSz, juce::Font::bold)).withHorizontalScale(topThirdBossLogo ? 1.22f : 1.16f);
            juce::GlyphArrangement ga;
            ga.addLineOfText(bossFont, "BOSS", 0.0f, 0.0f);
            const float textW   = ga.getBoundingBox(0, -1, true).getWidth();
            const float embSize = (topThirdBossLogo ? 27.0f : 25.0f) * s;
            const float gap     = 8.0f * s;
            const float totalW  = embSize + gap + textW;
            const float startX  = cx - totalW * 0.5f;

            auto drawBossLogo = [&](float offsetY, juce::Colour col)
            {
                g.setColour(col);

                // Classic Boss square emblem (outer rounded square + inner 'b' loop)
                const float embX = startX;
                const float embY = cy - embSize * 0.5f + offsetY * s;
                g.drawRoundedRectangle(embX, embY, embSize, embSize, 3.8f * s, 3.0f * s);

                // Inner stem & loop
                g.fillRoundedRectangle(embX + 6.2f * s, embY + 4.2f * s, 3.2f * s, 16.0f * s, 1.0f * s);
                g.drawRoundedRectangle(embX + 6.2f * s, embY + 10.0f * s, 12.5f * s, 10.0f * s, 2.8f * s, 2.8f * s);

                // Wide geometric BOSS lettering centered together with emblem
                g.setFont(bossFont);
                g.drawText("BOSS",
                           juce::Rectangle<float>(startX + embSize + gap, cy - 19.0f * s + offsetY * s, textW + 4.0f * s, 38.0f * s).toNearestInt(),
                           juce::Justification::centredLeft,
                           false);
            };

            drawBossLogo(-1.1f, juce::Colour(0x26ffffff)); // top bevel light
            drawBossLogo(1.3f, juce::Colour(0xbb040507));  // bottom shadow
            drawBossLogo(0.0f, juce::Colour(0xff1a1c1f));  // embossed matte black
        }

        // 5. Lower half: Recessed Waza Craft badge ("技 WAZA CRAFT" with top & bottom lines)
        if (showWazaBadge)
        {
            const auto lowerHalf = rubberBounds.withTrimmedTop(rubberBounds.getHeight() * 0.52f);
            const auto badgeRect = lowerHalf.reduced(16.0f * s, 14.0f * s).translated(0.0f, -3.0f * s);

            // Recessed dark plaque
            g.setColour(juce::Colour(0xff121316));
            g.fillRoundedRectangle(badgeRect, 3.0f * s);
            g.setColour(juce::Colour(0xbb000000));
            g.drawRoundedRectangle(badgeRect, 3.0f * s, 1.5f * s);
            g.setColour(juce::Colour(0x20ffffff));
            g.drawRoundedRectangle(badgeRect.reduced(1.0f * s), 2.5f * s, 0.8f * s);

            const juce::Colour silverMetallic(0xffa9b0b8);
            g.setColour(silverMetallic);

            // Brush-style Kanji "技" on the left
            const auto kanjiRect = badgeRect.withWidth(38.0f * s).translated(5.0f * s, 0.0f);
            g.setFont(juce::Font(juce::FontOptions("Hiragino Mincho ProN", 31.0f * s, juce::Font::bold)));
            g.drawText(juce::String::fromUTF8("\xe6\x8a\x80"),
                       kanjiRect.toNearestInt(),
                       juce::Justification::centred,
                       false);

            // "WAZA CRAFT" framed by thin horizontal lines above and below
            const auto textRect = badgeRect.withTrimmedLeft(44.0f * s).withTrimmedRight(8.0f * s);
            const float lineX1  = textRect.getX() + 1.0f * s;
            const float lineX2  = textRect.getRight() - 1.0f * s;
            const float topY    = badgeRect.getCentreY() - 11.5f * s;
            const float botY    = badgeRect.getCentreY() + 11.5f * s;

            g.setColour(silverMetallic.withAlpha(0.75f));
            g.drawLine(lineX1, topY, lineX2, topY, 1.0f * s);
            g.drawLine(lineX1, botY, lineX2, botY, 1.0f * s);

            g.setColour(silverMetallic);
            g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 14.0f * s, juce::Font::bold)).withHorizontalScale(1.02f));
            g.drawFittedText("WAZA CRAFT",
                             textRect.toNearestInt(),
                             juce::Justification::centred,
                             1,
                             0.70f);
        }
    }

private:
    bool showWazaBadge    = true;
    bool topThirdBossLogo = false;
    bool momentaryMode    = false;
    void ensureRubberTextureCached(juce::Rectangle<float> targetBounds)
    {
        const int w = std::max(64, static_cast<int>(std::ceil(targetBounds.getWidth() * 2.0f)));
        const int h = std::max(64, static_cast<int>(std::ceil(targetBounds.getHeight() * 2.0f)));

        if (rubberCache.isValid() && rubberCache.getWidth() == w && rubberCache.getHeight() == h)
            return;

        rubberCache = juce::Image(juce::Image::ARGB, w, h, true);
        std::uint32_t rng = 0x517cc1b7u;

        for (int y = 0; y < h; ++y)
        {
            const float vGrad = 1.0f - (static_cast<float>(y) / static_cast<float>(h)) * 0.12f;
            for (int x = 0; x < w; ++x)
            {
                rng = rng * 1664525u + 1013904223u;
                const float grain = (static_cast<float>(rng & 0xFFu) / 255.0f - 0.5f) * 7.0f;

                const auto r = static_cast<juce::uint8>(std::clamp(29.0f * vGrad + grain, 14.0f, 45.0f));
                const auto gr = static_cast<juce::uint8>(std::clamp(31.0f * vGrad + grain, 16.0f, 47.0f));
                const auto b = static_cast<juce::uint8>(std::clamp(34.0f * vGrad + grain, 18.0f, 50.0f));
                rubberCache.setPixelAt(x, y, juce::Colour(r, gr, b));
            }
        }
    }

    juce::Image rubberCache;
};

} // namespace BossBD2Sim::UI
