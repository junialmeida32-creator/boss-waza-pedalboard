#pragma once

#include "JLogo.h"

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
 *  - Upper half: the J emblem embossed in the rubber
 *  - Lower half: recessed dark plaque with brush-style "技" and "JP CUSTOM"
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

    /** Near-black rubber instead of the usual charcoal (loop station). */
    void setBlackRubber(bool isBlack) noexcept { blackRubber = isBlack; }

    void setMomentaryMode(bool isMomentary) noexcept
    {
        if (momentaryMode != isMomentary)
        {
            momentaryMode = isMomentary;
            setClickingTogglesState(!momentaryMode);
        }
    }

    void setChromeMetalStyle(bool isChrome) noexcept
    {
        if (chromeMetalStyle != isChrome)
        {
            chromeMetalStyle = isChrome;
            repaint();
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
        // Small chrome switches (pedals with the editor open) are still drawn: they have no
        // printed twin in the artwork, so skipping them made a footswitch vanish.
        const auto bounds = getLocalBounds().toFloat().reduced(getWidth() < 30 ? 0.5f : 2.0f);
        if (bounds.getWidth() <= 6.0f || bounds.getHeight() <= 6.0f)
            return;

        if (chromeMetalStyle)
        {
            const float sz = std::min(bounds.getWidth(), bounds.getHeight());
            const auto cx  = bounds.getCentreX();
            const auto cy  = bounds.getCentreY();
            const float pressY = shouldDrawButtonAsDown ? 1.5f : 0.0f;

            // Drop shadow
            g.setColour(juce::Colour(0x88000000));
            g.fillEllipse(cx - sz * 0.44f, cy - sz * 0.44f + std::min(3.0f, sz * 0.08f), sz * 0.88f, sz * 0.88f);

            // Outer black/dark-steel mounting collar
            g.setColour(juce::Colour(0xff101318));
            g.fillEllipse(cx - sz * 0.43f, cy - sz * 0.43f, sz * 0.86f, sz * 0.86f);

            // Chrome hex/round washer
            juce::ColourGradient washerGrad(juce::Colour(0xffe9eef5), cx - sz * 0.25f, cy - sz * 0.25f,
                                            juce::Colour(0xff6b7482), cx + sz * 0.25f, cy + sz * 0.25f, false);
            g.setGradientFill(washerGrad);
            g.fillEllipse(cx - sz * 0.37f, cy - sz * 0.37f, sz * 0.74f, sz * 0.74f);
            g.setColour(juce::Colour(0x99000000));
            g.drawEllipse(cx - sz * 0.37f, cy - sz * 0.37f, sz * 0.74f, sz * 0.74f, 1.0f);

            // Inner threaded collar
            g.setColour(juce::Colour(0xff2c313a));
            g.fillEllipse(cx - sz * 0.27f, cy - sz * 0.27f, sz * 0.54f, sz * 0.54f);

            // Brushed chrome plunger cap
            const float capR = sz * 0.23f;
            const float py   = cy + pressY;
            juce::ColourGradient capGrad(
                shouldDrawButtonAsHighlighted ? juce::Colour(0xfffafcff) : juce::Colour(0xffeef2f7), cx - capR * 0.5f, py - capR * 0.5f,
                juce::Colour(0xff77808f), cx + capR * 0.5f, py + capR * 0.5f, false);
            g.setGradientFill(capGrad);
            g.fillEllipse(cx - capR, py - capR, capR * 2.0f, capR * 2.0f);
            g.setColour(juce::Colour(0x77ffffff));
            g.drawEllipse(cx - capR + 0.8f, py - capR + 0.8f, (capR - 0.8f) * 2.0f, (capR - 0.8f) * 2.0f, 1.0f);
            return;
        }

        if (bounds.getWidth() <= 18.0f || bounds.getHeight() <= 18.0f)
            return;
        if (bounds.getWidth() <= 40.0f || bounds.getHeight() <= 40.0f)
            return;

        const float pressOffsetY = shouldDrawButtonAsDown ? 1.8f : 0.0f;
        const auto rubberBounds  = bounds.translated(0.0f, pressOffsetY);
        const float s            = rubberBounds.getWidth() / 292.0f;
        const float cornerR      = std::max(4.0f, 8.5f * s);

        // 1. Pure flat-vector matte-charcoal rubber pad (#454648 — exact 1:1 Pinterest BOSS pad)
        const bool lifted = shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown;
        g.setColour(blackRubber ? juce::Colour(lifted ? 0xff27292cu : 0xff1f2123u) : juce::Colour(lifted ? 0xff4c4e52u : 0xff454648u));
        g.fillRoundedRectangle(rubberBounds, cornerR);

        // 2. The app's J emblem moulded into the rubber (hollow embossed lines), centred in the upper part
        {
            const float padW = rubberBounds.getWidth();
            const float padH = rubberBounds.getHeight();
            const float d    = std::min(padH * 0.42f, padW * 0.46f);
            const float cy   = rubberBounds.getY() + padH * (showWazaBadge ? 0.30f : 0.34f);
            const auto  box  = juce::Rectangle<float>(d, d).withCentre({ rubberBounds.getCentreX(), cy });
            const float lw   = std::max(0.85f, 1.95f * s);
            JLogo::drawEmblem(g, box.translated(0.0f, lw * 0.6f), juce::Colour(0x30ffffff), true, lw);
            JLogo::drawEmblem(g, box, juce::Colour(blackRubber ? 0xff0b0c0du : 0xff2b2c2eu), true, lw);
        }

        // 3. Minimal flat-vector Waza Craft imprint on lower half (only on Waza models, clean monochrome)
        if (showWazaBadge)
        {
            const float padH    = rubberBounds.getHeight();
            const float lineW   = rubberBounds.getWidth() * 0.62f;
            const float cx      = rubberBounds.getCentreX();
            const float badgeCy = rubberBounds.getY() + padH * 0.72f;
            const juce::Colour wazaInk(0xff2c2e31);

            g.setColour(wazaInk.withAlpha(0.85f));
            g.fillRect(cx - lineW * 0.5f, badgeCy - 11.5f * s, lineW, std::max(0.8f, 1.3f * s));
            g.fillRect(cx - lineW * 0.5f, badgeCy + 10.5f * s, lineW, std::max(0.8f, 1.3f * s));

            g.setColour(wazaInk);
            g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", std::max(7.0f, 13.0f * s), juce::Font::bold)));
            g.drawText("JP CUSTOM",
                       juce::Rectangle<float>(cx - lineW * 0.5f, badgeCy - 9.5f * s, lineW, 19.0f * s).toNearestInt(),
                       juce::Justification::centred,
                       false);
        }
    }

private:
    bool showWazaBadge    = true;
    bool topThirdBossLogo = false;
    bool momentaryMode    = false;
    bool blackRubber      = false;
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
            const float vGrad = 1.0f - (static_cast<float>(y) / static_cast<float>(h)) * 0.14f;
            // Subtle micro-ribbed horizontal matte rubber treadle texture
            const float rib = ((y % 4) == 0) ? -2.2f : (((y % 4) == 1) ? 1.4f : 0.0f);
            for (int x = 0; x < w; ++x)
            {
                rng = rng * 1664525u + 1013904223u;
                const float grain = (static_cast<float>(rng & 0xFFu) / 255.0f - 0.5f) * 6.5f + rib;

                const auto r  = static_cast<juce::uint8>(std::clamp(29.0f * vGrad + grain, 12.0f, 46.0f));
                const auto gr = static_cast<juce::uint8>(std::clamp(31.0f * vGrad + grain, 14.0f, 48.0f));
                const auto b  = static_cast<juce::uint8>(std::clamp(34.0f * vGrad + grain, 16.0f, 52.0f));
                rubberCache.setPixelAt(x, y, juce::Colour(r, gr, b));
            }
        }
    }

    bool chromeMetalStyle = false;
    juce::Image rubberCache;
};

} // namespace BossBD2Sim::UI
