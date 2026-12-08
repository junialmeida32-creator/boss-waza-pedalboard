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
        const auto bounds = getLocalBounds().toFloat().reduced(2.0f);
        if (bounds.getWidth() <= 18.0f || bounds.getHeight() <= 18.0f)
            return;

        if (chromeMetalStyle)
        {
            const float sz = std::min(bounds.getWidth(), bounds.getHeight());
            const auto cx  = bounds.getCentreX();
            const auto cy  = bounds.getCentreY();
            const float pressY = shouldDrawButtonAsDown ? 1.5f : 0.0f;

            // Drop shadow
            g.setColour(juce::Colour(0x88000000));
            g.fillEllipse(cx - sz * 0.44f, cy - sz * 0.44f + 3.0f, sz * 0.88f, sz * 0.88f);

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

        if (bounds.getWidth() <= 40.0f || bounds.getHeight() <= 40.0f)
            return;

        const float pressOffsetY = shouldDrawButtonAsDown ? 1.8f : 0.0f;
        const auto rubberBounds  = bounds.translated(0.0f, pressOffsetY);
        const float s            = rubberBounds.getWidth() / 292.0f;
        const float cornerR      = std::max(4.0f, 8.5f * s);

        // 1. Pure flat-vector matte-charcoal rubber pad (#454648 — exact 1:1 Pinterest BOSS pad)
        g.setColour(shouldDrawButtonAsHighlighted && !shouldDrawButtonAsDown
                        ? juce::Colour(0xff4c4e52)
                        : juce::Colour(0xff454648));
        g.fillRoundedRectangle(rubberBounds, cornerR);

        // 2. Iconic hollow-outlined vector [b] BOSS logo spanning ~82% of pad width in upper portion
        {
            const float padW    = rubberBounds.getWidth();
            const float padH    = rubberBounds.getHeight();
            const float logoW   = padW * 0.80f;
            const float logoH   = std::min(padH * 0.27f, logoW * 0.255f);
            const float startX  = rubberBounds.getCentreX() - logoW * 0.5f;
            const float startY  = rubberBounds.getY() + padH * (showWazaBadge ? 0.16f : 0.18f);
            const float strokeW = std::max(0.85f, 1.95f * s);

            // Subtle dark outline matching embossed rubber silhouette (#2B2C2E)
            const juce::Colour lineCol(0xff2b2c2e);
            const juce::PathStrokeType stroke(strokeW, juce::PathStrokeType::mitered, juce::PathStrokeType::square);
            g.setColour(lineCol);

            // (a) BOSS [b] square geometric emblem (outer square + inner frame + bold 'b' stem & counter)
            const float embSz = logoH;
            const float embX  = startX;
            const float embY  = startY;
            g.drawRect(embX, embY, embSz, embSz, strokeW);

            const float pad1 = embSz * 0.105f;
            g.drawRect(embX + pad1, embY + pad1, embSz - pad1 * 2.0f, embSz - pad1 * 2.0f, strokeW * 0.90f);

            // Inner iconic 'b' shape (hollow outlined stem + U-loop)
            {
                const float bx = embX + embSz * 0.21f;
                const float by = embY + embSz * 0.18f;
                const float bw = embSz * 0.58f;
                const float bh = embSz * 0.64f;
                const float stemW = bw * 0.28f;
                const float barH  = bh * 0.24f;
                const float rOut  = bw * 0.42f;

                juce::Path bOuter;
                bOuter.startNewSubPath(bx, by);
                bOuter.lineTo(bx + stemW, by);
                bOuter.lineTo(bx + stemW, by + bh * 0.34f);
                bOuter.lineTo(bx + bw - rOut, by + bh * 0.34f);
                bOuter.quadraticTo(bx + bw, by + bh * 0.34f, bx + bw, by + bh * 0.34f + rOut * 0.72f);
                bOuter.lineTo(bx + bw, by + bh - rOut * 0.72f);
                bOuter.quadraticTo(bx + bw, by + bh, bx + bw - rOut, by + bh);
                bOuter.lineTo(bx + rOut * 0.6f, by + bh);
                bOuter.quadraticTo(bx, by + bh, bx, by + bh - rOut * 0.6f);
                bOuter.closeSubPath();
                g.strokePath(bOuter, juce::PathStrokeType(strokeW * 0.90f));

                // Inner counter of 'b'
                const float inX = bx + stemW;
                const float inY = by + bh * 0.34f + barH * 0.85f;
                const float inW = bw - stemW - stemW * 0.85f;
                const float inH = bh * 0.66f - barH * 1.7f;
                if (inW > 2.0f && inH > 2.0f)
                    g.drawRoundedRectangle(inX, inY, inW, inH, std::min(inW, inH) * 0.32f, strokeW * 0.85f);
            }

            // (b) Exact wide geometric hollow-outlined "BOSS" wordmark right next to emblem
            const float wordX = embX + embSz + logoW * 0.032f;
            const float wordW = logoW - embSz - logoW * 0.032f;
            const float gap   = wordW * 0.030f;
            const float lw    = (wordW - gap * 3.0f) * 0.25f;
            const float lh    = logoH;
            const float t     = lh * 0.265f; // thick geometric bar thickness
            const float cr    = lh * 0.19f;  // outer rounded corner radius
            const float ir    = lh * 0.07f;  // inner corner radius

            const juce::PathStrokeType wordStroke(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::butt);

            // Letter 'B'
            {
                const float lx = wordX;
                const float ly = startY;
                const float midY = ly + lh * 0.50f;
                const float notchX = lx + lw - cr * 0.35f;
                juce::Path outer;
                outer.startNewSubPath(lx, ly);
                outer.lineTo(lx + lw - cr, ly);
                outer.quadraticTo(lx + lw, ly, lx + lw, ly + cr);
                outer.lineTo(lx + lw, midY - cr * 0.55f);
                outer.quadraticTo(lx + lw, midY, notchX, midY);
                outer.quadraticTo(lx + lw, midY, lx + lw, midY + cr * 0.55f);
                outer.lineTo(lx + lw, ly + lh - cr);
                outer.quadraticTo(lx + lw, ly + lh, lx + lw - cr, ly + lh);
                outer.lineTo(lx, ly + lh);
                outer.closeSubPath();
                g.strokePath(outer, wordStroke);

                // Two inner counters of 'B'
                const float cX = lx + t;
                const float cW = lw - t * 2.05f;
                const float cH = (lh - t * 2.65f) * 0.5f;
                if (cW > 1.5f && cH > 1.2f)
                {
                    g.drawRoundedRectangle(cX, ly + t * 0.88f, cW, cH, ir, strokeW * 0.90f);
                    g.drawRoundedRectangle(cX, midY + t * 0.44f, cW, cH, ir, strokeW * 0.90f);
                }
            }

            // Letter 'O'
            {
                const float lx = wordX + lw + gap;
                const float ly = startY;
                g.drawRoundedRectangle(lx, ly, lw, lh, cr, strokeW);
                const float cW = lw - t * 2.0f;
                const float cH = lh - t * 1.85f;
                if (cW > 1.5f && cH > 1.5f)
                    g.drawRoundedRectangle(lx + t, ly + t * 0.925f, cW, cH, ir * 1.1f, strokeW * 0.90f);
            }

            // Helper for wide iconic BOSS 'S' (hollow outlined polygon)
            auto drawBossS = [&](float lx, float ly)
            {
                const float bTopY = ly + t * 0.88f;
                const float mTopY = ly + lh * 0.50f - t * 0.44f;
                const float mBotY = ly + lh * 0.50f + t * 0.44f;
                const float bBotY = ly + lh - t * 0.88f;
                const float crS   = cr * 0.92f;

                juce::Path sp;
                // Trace clockwise around the outer/inner outline of the 'S'
                sp.startNewSubPath(lx + lw, ly);
                sp.lineTo(lx + lw, bTopY);
                sp.lineTo(lx + t, bTopY);
                sp.lineTo(lx + t, mTopY);
                sp.lineTo(lx + lw - crS, mTopY);
                sp.quadraticTo(lx + lw, mTopY, lx + lw, mTopY + crS);
                sp.lineTo(lx + lw, ly + lh - crS);
                sp.quadraticTo(lx + lw, ly + lh, lx + lw - crS, ly + lh);
                sp.lineTo(lx, ly + lh);
                sp.lineTo(lx, bBotY);
                sp.lineTo(lx + lw - t, bBotY);
                sp.lineTo(lx + lw - t, mBotY);
                sp.lineTo(lx + crS, mBotY);
                sp.quadraticTo(lx, mBotY, lx, mBotY - crS);
                sp.lineTo(lx, ly + crS);
                sp.quadraticTo(lx, ly, lx + crS, ly);
                sp.closeSubPath();
                g.strokePath(sp, wordStroke);
            };

            drawBossS(wordX + (lw + gap) * 2.0f, startY);
            drawBossS(wordX + (lw + gap) * 3.0f, startY);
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
            g.drawText("WAZA CRAFT",
                       juce::Rectangle<float>(cx - lineW * 0.5f, badgeCy - 9.5f * s, lineW, 19.0f * s).toNearestInt(),
                       juce::Justification::centred,
                       false);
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
