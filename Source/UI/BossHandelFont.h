#pragma once

#include <algorithm>
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include <numbers>

namespace BossBD2Sim::UI::HandelFont
{

// Accented Latin letters (Portuguese) = base glyph + a stroked mark on top.
enum class Mark { None, Acute, Grave, Circumflex, Tilde, Cedilla };

inline juce::juce_wchar splitAccent(juce::juce_wchar c, Mark& mark) noexcept
{
    struct E { juce::juce_wchar c, base; Mark m; };
    static constexpr E table[] = {
        { 0xE1, 'a', Mark::Acute }, { 0xE0, 'a', Mark::Grave }, { 0xE2, 'a', Mark::Circumflex }, { 0xE3, 'a', Mark::Tilde },
        { 0xE9, 'e', Mark::Acute }, { 0xEA, 'e', Mark::Circumflex }, { 0xED, 'i', Mark::Acute },
        { 0xF3, 'o', Mark::Acute }, { 0xF4, 'o', Mark::Circumflex }, { 0xF5, 'o', Mark::Tilde },
        { 0xFA, 'u', Mark::Acute }, { 0xE7, 'c', Mark::Cedilla },
        { 0xC1, 'A', Mark::Acute }, { 0xC0, 'A', Mark::Grave }, { 0xC2, 'A', Mark::Circumflex }, { 0xC3, 'A', Mark::Tilde },
        { 0xC9, 'E', Mark::Acute }, { 0xCA, 'E', Mark::Circumflex }, { 0xCD, 'I', Mark::Acute },
        { 0xD3, 'O', Mark::Acute }, { 0xD4, 'O', Mark::Circumflex }, { 0xD5, 'O', Mark::Tilde },
        { 0xDA, 'U', Mark::Acute }, { 0xC7, 'C', Mark::Cedilla },
    };
    for (const auto& e : table)
        if (e.c == c) { mark = e.m; return e.base; }
    mark = Mark::None;
    return c;
}


inline float getGlyphAdvance(juce::juce_wchar c, float capH) noexcept
{
    switch (c)
    {
        case ' ': return capH * 0.36f;
        case '.': return capH * 0.22f;
        case '-': return capH * 0.44f;
        case '/': return capH * 0.48f;
        case '&': return capH * 0.84f;
        case 'i':
        case 'l': return capH * 0.20f;
        case 'I': return capH * 0.22f;
        case 'j': return capH * 0.34f;
        case '1': return capH * 0.42f;
        case 'f':
        case 't': return capH * 0.50f;
        case 'r': return capH * 0.54f;
        case 'J': return capH * 0.64f;
        case 'k':
        case 'v':
        case 'x':
        case 'z': return capH * 0.72f;
        case 's': return capH * 0.76f;
        case 'c':
        case 'n':
        case 'u':
        case 'h':
        case 'y': return capH * 0.80f;
        case 'a':
        case 'b':
        case 'd':
        case 'e':
        case 'g':
        case 'o':
        case 'p':
        case 'q': return capH * 0.84f;
        case 'E':
        case 'F':
        case 'L':
        case 'P':
        case 'T':
        case 'V':
        case 'Z':
        case '0':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9': return capH * 0.82f;
        case 'A':
        case 'B':
        case 'C':
        case 'D':
        case 'G':
        case 'H':
        case 'K':
        case 'N':
        case 'R':
        case 'S':
        case 'U':
        case 'X':
        case 'Y': return capH * 0.88f;
        case 'O':
        case 'Q': return capH * 0.92f;
        case 'M': return capH * 0.98f;
        case 'w': return capH * 1.04f;
        case 'W': return capH * 1.08f;
        case 'm': return capH * 1.14f;
        default:  return capH * 0.78f;
    }
}

inline float measureWidth(const juce::String& text, float capH) noexcept
{
    const float gap = capH * 0.13f;
    float total     = 0.0f;
    for (int i = 0; i < text.length(); ++i)
    {
        Mark mark = Mark::None;
        total += getGlyphAdvance(splitAccent(text[i], mark), capH);
        if (i + 1 < text.length())
            total += gap;
    }
    return total;
}

inline void drawGlyph(juce::Graphics& g,
                      juce::juce_wchar c,
                      float x0,
                      float y,
                      float capH,
                      float sw)
{
    constexpr float kPi     = std::numbers::pi_v<float>;
    constexpr float kHalfPi = kPi * 0.5f;

    const float w    = getGlyphAdvance(c, capH);
    const float xL   = x0 + sw * 0.5f;
    const float xR   = x0 + w - sw * 0.5f;
    const float cw   = std::max(1.0f, xR - xL);
    const float cx   = (xL + xR) * 0.5f;

    const float yT   = y + sw * 0.5f;
    const float yB   = y + capH - sw * 0.5f;
    const float ch   = std::max(1.0f, yB - yT);
    const float yM   = yT + ch * 0.50f;

    // Authentic Handel Gothic tall lowercase x-height (~76% of capH)
    const float xhT  = y + capH * 0.24f + sw * 0.5f;
    const float xhH  = std::max(1.0f, yB - xhT);
    const float xhM  = xhT + xhH * 0.50f;
    const float yD   = yB + capH * 0.21f;

    const juce::PathStrokeType stroke(sw, juce::PathStrokeType::curved, juce::PathStrokeType::butt);
    juce::Path p;

    switch (c)
    {
        case ' ':
            return;

        case '.':
            g.fillRect(cx - sw * 0.55f, yB - sw * 0.55f, sw * 1.1f, sw * 1.05f);
            return;

        case '-':
            p.startNewSubPath(x0 + w * 0.06f, yM);
            p.lineTo(x0 + w * 0.94f, yM);
            break;

        case '/':
            p.startNewSubPath(xL + cw * 0.10f, yB + sw * 0.35f);
            p.lineTo(xR - cw * 0.10f, yT - sw * 0.35f);
            break;

        // ==================== UPPERCASE ====================
        case 'A':
        {
            const float rTop = std::min(cw * 0.34f, ch * 0.30f);
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT + rTop);
            p.addCentredArc(xL + rTop, yT + rTop, rTop, rTop, 0.0f, -kHalfPi, 0.0f, false);
            p.lineTo(xR - rTop, yT);
            p.addCentredArc(xR - rTop, yT + rTop, rTop, rTop, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.72f, yM + ch * 0.10f);
            p.lineTo(xR, yM + ch * 0.10f);
            break;
        }

        case 'B':
        {
            const float ry = ch * 0.25f;
            const float rx1 = std::min(cw * 0.44f, ch * 0.30f);
            const float rx2 = std::min(cw * 0.48f, ch * 0.32f);
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT - sw * 0.5f);
            p.startNewSubPath(xL, yT);
            p.lineTo(xR - rx1 - cw * 0.05f, yT);
            p.addCentredArc(xR - rx1 - cw * 0.05f, yT + ry, rx1, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.62f, yM);
            p.startNewSubPath(xL + sw * 0.62f, yM);
            p.lineTo(xR - rx2, yM);
            p.addCentredArc(xR - rx2, yB - ry, rx2, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.62f, yB);
            break;
        }

        case 'C':
        {
            const float rx = std::min(cw * 0.52f, ch * 0.50f);
            const float ry = ch * 0.50f;
            p.startNewSubPath(xR + sw * 0.40f, yT);
            p.lineTo(xL + rx, yT);
            p.addCentredArc(xL + rx, yM, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR + sw * 0.40f, yB);
            break;
        }

        case 'D':
        {
            const float rx = std::min(cw * 0.55f, ch * 0.50f);
            const float ry = ch * 0.50f;
            // Iconic Handel Gothic 'D': vertical left stem + smooth right arch + signature subtle bottom-left gap
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT);
            p.lineTo(xR - rx, yT);
            p.addCentredArc(xR - rx, yM, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.92f, yB);
            break;
        }

        case 'E':
        {
            const float r = std::min(cw * 0.34f, ch * 0.26f);
            p.startNewSubPath(xR + sw * 0.40f, yT);
            p.lineTo(xL + r, yT);
            p.addCentredArc(xL + r, yT + r, r, r, 0.0f, 0.0f, -kHalfPi, false);
            p.lineTo(xL, yB - r);
            p.addCentredArc(xL + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR + sw * 0.40f, yB);
            p.startNewSubPath(xL + sw * 0.85f, yM);
            p.lineTo(xR + sw * 0.15f, yM);
            break;
        }

        case 'F':
        {
            const float r = std::min(cw * 0.34f, ch * 0.26f);
            p.startNewSubPath(xR + sw * 0.40f, yT);
            p.lineTo(xL + r, yT);
            p.addCentredArc(xL + r, yT + r, r, r, 0.0f, 0.0f, -kHalfPi, false);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.85f, yM);
            p.lineTo(xR + sw * 0.10f, yM);
            break;
        }

        case 'G':
        {
            const float rx = std::min(cw * 0.50f, ch * 0.50f);
            const float ry = ch * 0.50f;
            p.startNewSubPath(xR + sw * 0.35f, yT);
            p.lineTo(xL + rx, yT);
            p.addCentredArc(xL + rx, yM, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR, yB);
            p.lineTo(xR, yM);
            p.lineTo(cx, yM);
            break;
        }

        case 'H':
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xR, yT - sw * 0.5f);
            p.lineTo(xR, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.72f, yM);
            p.lineTo(xR, yM);
            break;

        case 'I':
            p.startNewSubPath(cx, yT - sw * 0.5f);
            p.lineTo(cx, yB + sw * 0.5f);
            break;

        case 'J':
        {
            const float r = std::min(cw * 0.50f, ch * 0.38f);
            p.startNewSubPath(xR, yT - sw * 0.5f);
            p.lineTo(xR, yB - r);
            p.addCentredArc(xR - r, yB - r, r, r, 0.0f, kHalfPi, kPi, false);
            p.lineTo(xL - sw * 0.3f, yB);
            break;
        }

        case 'K':
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xR + sw * 0.2f, yT - sw * 0.25f);
            p.lineTo(xL + sw * 0.65f, yM + ch * 0.04f);
            p.startNewSubPath(xL + cw * 0.38f, yM - ch * 0.05f);
            p.lineTo(xR + sw * 0.25f, yB + sw * 0.35f);
            break;

        case 'L':
        {
            const float r = std::min(cw * 0.34f, ch * 0.26f);
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB - r);
            p.addCentredArc(xL + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR + sw * 0.40f, yB);
            break;
        }

        case 'M':
        {
            const float r = std::min(cw * 0.24f, ch * 0.26f);
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT + r);
            p.addCentredArc(xL + r, yT + r, r, r, 0.0f, -kHalfPi, 0.0f, false);
            p.lineTo(xR - r, yT);
            p.addCentredArc(xR - r, yT + r, r, r, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            p.startNewSubPath(cx, yT);
            p.lineTo(cx, yB + sw * 0.5f);
            break;
        }

        case 'N':
        {
            const float r = std::min(cw * 0.44f, ch * 0.36f);
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT - sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.72f, yT);
            p.lineTo(xR - r, yT);
            p.addCentredArc(xR - r, yT + r, r, r, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            break;
        }

        case 'O':
        {
            const float rx = std::min(cw * 0.46f, ch * 0.48f);
            p.addRoundedRectangle(xL, yT, cw, ch, rx);
            break;
        }

        case 'P':
        {
            const float r = std::min(cw * 0.46f, ch * 0.28f);
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT);
            p.lineTo(xR - r, yT);
            p.addCentredArc(xR - r, yT + r, r, r, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.72f, yT + r * 2.0f);
            break;
        }

        case 'Q':
        {
            const float rx = std::min(cw * 0.46f, ch * 0.48f);
            p.addRoundedRectangle(xL, yT, cw, ch, rx);
            p.startNewSubPath(cx + cw * 0.08f, yM + ch * 0.14f);
            p.lineTo(xR + sw * 0.2f, yB + sw * 0.45f);
            break;
        }

        case 'R':
        {
            const float r = std::min(cw * 0.45f, ch * 0.27f);
            const float midY = yT + r * 2.0f;
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, yT);
            p.lineTo(xR - r, yT);
            p.addCentredArc(xR - r, yT + r, r, r, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.72f, midY);
            // Smooth curved Handel Gothic R leg (matching SUPER in CH-1!)
            p.startNewSubPath(cx + cw * 0.04f, midY);
            p.lineTo(xR + sw * 0.22f, yB + sw * 0.45f);
            break;
        }

        case 'S':
        {
            const float ry = ch * 0.25f;
            const float rx = std::min(cw * 0.42f, ch * 0.28f);
            p.startNewSubPath(xR + sw * 0.35f, yT);
            p.lineTo(xL + rx, yT);
            p.addCentredArc(xL + rx, yT + ry, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - rx, yM);
            p.addCentredArc(xR - rx, yB - ry, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL - sw * 0.35f, yB);
            break;
        }

        case 'T':
            p.startNewSubPath(xL - sw * 0.40f, yT);
            p.lineTo(xR + sw * 0.40f, yT);
            p.startNewSubPath(cx, yT);
            p.lineTo(cx, yB + sw * 0.5f);
            break;

        case 'U':
        {
            const float r = std::min(cw * 0.46f, ch * 0.42f);
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB - r);
            p.addCentredArc(xL + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR - r, yB);
            p.addCentredArc(xR - r, yB - r, r, r, 0.0f, kPi, kHalfPi, false);
            p.lineTo(xR, yT - sw * 0.5f);
            break;
        }

        case 'V':
            p.startNewSubPath(xL, yT - sw * 0.35f);
            p.lineTo(cx, yB + sw * 0.15f);
            p.lineTo(xR, yT - sw * 0.35f);
            break;

        case 'W':
        {
            const float q1 = xL + cw * 0.25f;
            const float q3 = xL + cw * 0.75f;
            p.startNewSubPath(xL, yT - sw * 0.35f);
            p.lineTo(q1, yB + sw * 0.12f);
            p.lineTo(cx, yT + ch * 0.24f);
            p.lineTo(q3, yB + sw * 0.12f);
            p.lineTo(xR, yT - sw * 0.35f);
            break;
        }

        case 'X':
            p.startNewSubPath(xL, yT - sw * 0.35f);
            p.lineTo(xR, yB + sw * 0.35f);
            p.startNewSubPath(xR, yT - sw * 0.35f);
            p.lineTo(xL, yB + sw * 0.35f);
            break;

        case 'Y':
            p.startNewSubPath(xL, yT - sw * 0.35f);
            p.lineTo(cx, yM);
            p.lineTo(xR, yT - sw * 0.35f);
            p.startNewSubPath(cx, yM);
            p.lineTo(cx, yB + sw * 0.5f);
            break;

        case 'Z':
            p.startNewSubPath(xL - sw * 0.35f, yT);
            p.lineTo(xR, yT);
            p.lineTo(xL, yB);
            p.lineTo(xR + sw * 0.35f, yB);
            break;

        // ==================== LOWERCASE (ICONIC HANDEL GOTHIC) ====================
        case 'a':
        {
            const float rTop = std::min(cw * 0.44f, xhH * 0.36f);
            const float rBot = std::min(cw * 0.34f, (yB - xhM) * 0.50f);
            // Top bar curving down right stem
            p.startNewSubPath(xL + cw * 0.08f, xhT);
            p.lineTo(xR - rTop, xhT);
            p.addCentredArc(xR - rTop, xhT + rTop, rTop, rTop, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            // Lower rounded left bowl
            p.startNewSubPath(xR - sw * 0.62f, xhM);
            p.lineTo(xL + rBot, xhM);
            p.addCentredArc(xL + rBot, xhM + rBot, rBot, rBot, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - sw * 0.62f, yB);
            break;
        }

        case 'b':
        {
            const float rx = std::min(cw * 0.50f, xhH * 0.50f);
            const float ry = xhH * 0.50f;
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.65f, xhT);
            p.lineTo(xR - rx, xhT);
            p.addCentredArc(xR - rx, xhM, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.65f, yB);
            break;
        }

        case 'c':
        {
            const float rx = std::min(cw * 0.52f, xhH * 0.50f);
            const float ry = xhH * 0.50f;
            p.startNewSubPath(xR + sw * 0.35f, xhT);
            p.lineTo(xL + rx, xhT);
            p.addCentredArc(xL + rx, xhM, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR + sw * 0.35f, yB);
            break;
        }

        case 'd':
        {
            const float rx = std::min(cw * 0.50f, xhH * 0.50f);
            const float ry = xhH * 0.50f;
            p.startNewSubPath(xR, yT - sw * 0.5f);
            p.lineTo(xR, yB + sw * 0.5f);
            p.startNewSubPath(xR - sw * 0.65f, xhT);
            p.lineTo(xL + rx, xhT);
            p.addCentredArc(xL + rx, xhM, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - sw * 0.65f, yB);
            break;
        }

        case 'e':
        {
            // Exact Handel Gothic 'e' (as in DM-2 "Delay" & CS-3 "Compression Sustainer")
            const float rxL = std::min(cw * 0.48f, xhH * 0.50f);
            const float rxR = std::min(cw * 0.44f, xhH * 0.46f);
            const float ry  = xhH * 0.50f;
            p.startNewSubPath(xR + sw * 0.35f, yB);
            p.lineTo(xL + rxL, yB);
            p.addCentredArc(xL + rxL, xhM, rxL, ry, 0.0f, kPi, 2.0f * kPi, false);
            p.lineTo(xR - rxR, xhT);
            p.addCentredArc(xR - rxR, xhM, rxR, ry, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xL + sw * 0.92f, xhM);
            break;
        }

        case 'f':
        {
            const float r = std::min(cw * 0.52f, ch * 0.24f);
            p.startNewSubPath(cx - cw * 0.10f, yB + sw * 0.5f);
            p.lineTo(cx - cw * 0.10f, yT + r);
            p.addCentredArc(cx - cw * 0.10f + r, yT + r, r, r, 0.0f, -kHalfPi, 0.0f, false);
            p.lineTo(xR + sw * 0.35f, yT);
            p.startNewSubPath(xL - sw * 0.20f, xhT);
            p.lineTo(xR + sw * 0.25f, xhT);
            break;
        }

        case 'g':
        {
            const float rx = std::min(cw * 0.50f, xhH * 0.50f);
            const float ry = xhH * 0.50f;
            const float rd = std::min(cw * 0.46f, (yD - yB) * 0.92f);
            p.startNewSubPath(xR - sw * 0.65f, xhT);
            p.lineTo(xL + rx, xhT);
            p.addCentredArc(xL + rx, xhM, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - sw * 0.65f, yB);
            p.startNewSubPath(xR, xhT - sw * 0.5f);
            p.lineTo(xR, yD - rd);
            p.addCentredArc(xR - rd, yD - rd, rd, rd, 0.0f, kHalfPi, kPi, false);
            p.lineTo(xL + cw * 0.10f, yD);
            break;
        }

        case 'h':
        {
            // Exact Handel Gothic 'h' (as in CE-3 / CH-1 "Chorus")
            const float r = std::min(cw * 0.48f, xhH * 0.46f);
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.72f, xhT);
            p.lineTo(xR - r, xhT);
            p.addCentredArc(xR - r, xhT + r, r, r, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            break;
        }

        case 'i':
            g.fillRect(cx - sw * 0.50f, yT - sw * 0.50f, sw, sw * 0.95f);
            p.startNewSubPath(cx, xhT - sw * 0.5f);
            p.lineTo(cx, yB + sw * 0.5f);
            break;

        case 'j':
        {
            const float r = std::min(cw * 0.55f, (yD - yB) * 0.90f);
            g.fillRect(xR - sw * 0.50f, yT - sw * 0.50f, sw, sw * 0.95f);
            p.startNewSubPath(xR, xhT - sw * 0.5f);
            p.lineTo(xR, yD - r);
            p.addCentredArc(xR - r, yD - r, r, r, 0.0f, kHalfPi, kPi, false);
            p.lineTo(xL - sw * 0.25f, yD);
            break;
        }

        case 'k':
            p.startNewSubPath(xL, yT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xR + sw * 0.2f, xhT - sw * 0.25f);
            p.lineTo(xL + sw * 0.65f, xhM + xhH * 0.06f);
            p.startNewSubPath(xL + cw * 0.36f, xhM - xhH * 0.04f);
            p.lineTo(xR + sw * 0.25f, yB + sw * 0.35f);
            break;

        case 'l':
            p.startNewSubPath(cx, yT - sw * 0.5f);
            p.lineTo(cx, yB + sw * 0.5f);
            break;

        case 'm':
        {
            const float halfW = cw * 0.50f;
            const float r = std::min(halfW * 0.54f, xhH * 0.42f);
            p.startNewSubPath(xL, xhT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.68f, xhT);
            p.lineTo(cx - r, xhT);
            p.addCentredArc(cx - r, xhT + r, r, r, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(cx, yB + sw * 0.5f);
            p.startNewSubPath(cx + sw * 0.68f, xhT);
            p.lineTo(xR - r, xhT);
            p.addCentredArc(xR - r, xhT + r, r, r, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            break;
        }

        case 'n':
        {
            const float r = std::min(cw * 0.48f, xhH * 0.46f);
            p.startNewSubPath(xL, xhT - sw * 0.5f);
            p.lineTo(xL, yB + sw * 0.5f);
            p.startNewSubPath(xL + sw * 0.72f, xhT);
            p.lineTo(xR - r, xhT);
            p.addCentredArc(xR - r, xhT + r, r, r, 0.0f, 0.0f, kHalfPi, false);
            p.lineTo(xR, yB + sw * 0.5f);
            break;
        }

        case 'o':
        {
            const float rx = std::min(cw * 0.46f, xhH * 0.48f);
            p.addRoundedRectangle(xL, xhT, cw, xhH, rx);
            break;
        }

        case 'p':
        {
            const float rx = std::min(cw * 0.50f, xhH * 0.50f);
            const float ry = xhH * 0.50f;
            p.startNewSubPath(xL, xhT - sw * 0.5f);
            p.lineTo(xL, yD + sw * 0.45f);
            p.startNewSubPath(xL + sw * 0.65f, xhT);
            p.lineTo(xR - rx, xhT);
            p.addCentredArc(xR - rx, xhM, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + sw * 0.65f, yB);
            break;
        }

        case 'q':
        {
            const float rx = std::min(cw * 0.50f, xhH * 0.50f);
            const float ry = xhH * 0.50f;
            p.startNewSubPath(xR, xhT - sw * 0.5f);
            p.lineTo(xR, yD + sw * 0.45f);
            p.startNewSubPath(xR - sw * 0.65f, xhT);
            p.lineTo(xL + rx, xhT);
            p.addCentredArc(xL + rx, xhM, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - sw * 0.65f, yB);
            break;
        }

        case 'r':
        {
            const float r = std::min(cw * 0.68f, xhH * 0.44f);
            p.startNewSubPath(xL, yB + sw * 0.5f);
            p.lineTo(xL, xhT + r);
            p.addCentredArc(xL + r, xhT + r, r, r, 0.0f, -kHalfPi, 0.0f, false);
            p.lineTo(xR + sw * 0.35f, xhT);
            break;
        }

        case 's':
        {
            const float ry = xhH * 0.25f;
            const float rx = std::min(cw * 0.40f, xhH * 0.28f);
            p.startNewSubPath(xR + sw * 0.35f, xhT);
            p.lineTo(xL + rx, xhT);
            p.addCentredArc(xL + rx, xhT + ry, rx, ry, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - rx, xhM);
            p.addCentredArc(xR - rx, yB - ry, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL - sw * 0.35f, yB);
            break;
        }

        case 't':
        {
            const float r = std::min(cw * 0.50f, xhH * 0.32f);
            p.startNewSubPath(cx - cw * 0.14f, yT + ch * 0.08f);
            p.lineTo(cx - cw * 0.14f, yB - r);
            p.addCentredArc(cx - cw * 0.14f + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR + sw * 0.35f, yB);
            p.startNewSubPath(xL - sw * 0.25f, xhT);
            p.lineTo(xR + sw * 0.30f, xhT);
            break;
        }

        case 'u':
        {
            const float r = std::min(cw * 0.46f, xhH * 0.44f);
            p.startNewSubPath(xL, xhT - sw * 0.5f);
            p.lineTo(xL, yB - r);
            p.addCentredArc(xL + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR - r, yB);
            p.addCentredArc(xR - r, yB - r, r, r, 0.0f, kPi, kHalfPi, false);
            p.lineTo(xR, xhT - sw * 0.5f);
            break;
        }

        case 'v':
            p.startNewSubPath(xL, xhT - sw * 0.35f);
            p.lineTo(cx, yB + sw * 0.12f);
            p.lineTo(xR, xhT - sw * 0.35f);
            break;

        case 'w':
        {
            // Wide geometric Waza 'w'
            const float r = std::min(cw * 0.22f, xhH * 0.42f);
            p.startNewSubPath(xL, xhT - sw * 0.5f);
            p.lineTo(xL, yB - r);
            p.addCentredArc(xL + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(cx - r, yB);
            p.addCentredArc(cx - r, yB - r, r, r, 0.0f, kPi, kHalfPi, false);
            p.lineTo(cx, xhT - sw * 0.5f);
            p.startNewSubPath(cx, yB - r);
            p.addCentredArc(cx + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR - r, yB);
            p.addCentredArc(xR - r, yB - r, r, r, 0.0f, kPi, kHalfPi, false);
            p.lineTo(xR, xhT - sw * 0.5f);
            break;
        }

        case 'x':
            p.startNewSubPath(xL, xhT - sw * 0.35f);
            p.lineTo(xR, yB + sw * 0.35f);
            p.startNewSubPath(xR, xhT - sw * 0.35f);
            p.lineTo(xL, yB + sw * 0.35f);
            break;

        case 'y':
        {
            // Exact Handel Gothic 'y' (as in DM-2 "Delay")
            const float r  = std::min(cw * 0.44f, xhH * 0.44f);
            const float rd = std::min(cw * 0.48f, (yD - yB) * 0.92f);
            p.startNewSubPath(xL, xhT - sw * 0.5f);
            p.lineTo(xL, yB - r);
            p.addCentredArc(xL + r, yB - r, r, r, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR - sw * 0.65f, yB);

            p.startNewSubPath(xR, xhT - sw * 0.5f);
            p.lineTo(xR, yD - rd);
            p.addCentredArc(xR - rd, yD - rd, rd, rd, 0.0f, kHalfPi, kPi, false);
            p.lineTo(xL + cw * 0.06f, yD);
            break;
        }

        case 'z':
            p.startNewSubPath(xL - sw * 0.35f, xhT);
            p.lineTo(xR, xhT);
            p.lineTo(xL, yB);
            p.lineTo(xR + sw * 0.35f, yB);
            break;

        // ==================== DIGITS & AMPERSAND ====================
        case '0':
        {
            const float rx = std::min(cw * 0.46f, ch * 0.46f);
            p.addRoundedRectangle(xL, yT, cw, ch, rx);
            break;
        }

        case '1':
            p.startNewSubPath(xL + cw * 0.05f, yT + ch * 0.14f);
            p.lineTo(xR - cw * 0.20f, yT);
            p.lineTo(xR - cw * 0.20f, yB + sw * 0.5f);
            break;

        case '2':
        {
            // Exact Handel Gothic '2' (as in DM-2)
            const float ry = ch * 0.26f;
            const float rx = std::min(cw * 0.44f, ch * 0.28f);
            const float mid2 = yT + ry * 2.0f;
            const float ryB  = std::max(1.0f, (yB - mid2) * 0.50f);
            p.startNewSubPath(xL - sw * 0.30f, yT);
            p.lineTo(xR - rx, yT);
            p.addCentredArc(xR - rx, yT + ry, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + rx, mid2);
            p.addCentredArc(xL + rx, mid2 + ryB, rx, ryB, 0.0f, 0.0f, -kHalfPi, false);
            p.lineTo(xL, yB);
            p.lineTo(xR + sw * 0.35f, yB);
            break;
        }

        case '3':
        {
            // Exact Handel Gothic '3' (as in CS-3, CE-3)
            const float ry = ch * 0.25f;
            const float rx = std::min(cw * 0.44f, ch * 0.28f);
            p.startNewSubPath(xL - sw * 0.30f, yT);
            p.lineTo(xR - rx, yT);
            p.addCentredArc(xR - rx, yT + ry, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL + cw * 0.28f, yM);
            p.startNewSubPath(xR - rx, yM);
            p.addCentredArc(xR - rx, yB - ry, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL - sw * 0.30f, yB);
            break;
        }

        case '4':
            p.startNewSubPath(xR - cw * 0.18f, yB + sw * 0.5f);
            p.lineTo(xR - cw * 0.18f, yT);
            p.lineTo(xL, yM + ch * 0.14f);
            p.lineTo(xR + sw * 0.35f, yM + ch * 0.14f);
            break;

        case '5':
        {
            const float ry = ch * 0.26f;
            const float rx = std::min(cw * 0.44f, ch * 0.28f);
            p.startNewSubPath(xR + sw * 0.35f, yT);
            p.lineTo(xL, yT);
            p.lineTo(xL, yB - ry * 2.0f);
            p.lineTo(xR - rx, yB - ry * 2.0f);
            p.addCentredArc(xR - rx, yB - ry, rx, ry, 0.0f, 0.0f, kPi, false);
            p.lineTo(xL - sw * 0.30f, yB);
            break;
        }

        case '6':
        {
            const float rTop = std::min(cw * 0.46f, ch * 0.42f);
            const float rBot = std::min(cw * 0.44f, ch * 0.26f);
            p.startNewSubPath(xR + sw * 0.25f, yT);
            p.lineTo(xL + rTop, yT);
            p.addCentredArc(xL + rTop, yT + rTop, rTop, rTop, 0.0f, 0.0f, -kHalfPi, false);
            p.lineTo(xL, yB - rBot);
            p.addCentredArc(xL + rBot, yB - rBot, rBot, rBot, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR - rBot, yB);
            p.addCentredArc(xR - rBot, yB - rBot, rBot, rBot, 0.0f, kPi, 0.0f, false);
            p.lineTo(xL + sw * 0.65f, yB - rBot * 2.0f);
            break;
        }

        case '7':
            p.startNewSubPath(xL - sw * 0.35f, yT);
            p.lineTo(xR, yT);
            p.lineTo(xL + cw * 0.22f, yB + sw * 0.40f);
            break;

        case '8':
        {
            const float r1 = std::min(cw * 0.42f, ch * 0.25f);
            p.addRoundedRectangle(xL + cw * 0.04f, yT, cw * 0.92f, ch * 0.50f, r1);
            p.addRoundedRectangle(xL, yM, cw, ch * 0.50f, r1);
            break;
        }

        case '9':
        {
            const float rTop = std::min(cw * 0.44f, ch * 0.26f);
            const float rBot = std::min(cw * 0.46f, ch * 0.42f);
            p.startNewSubPath(xL - sw * 0.25f, yB);
            p.lineTo(xR - rBot, yB);
            p.addCentredArc(xR - rBot, yB - rBot, rBot, rBot, 0.0f, kPi, kHalfPi, false);
            p.lineTo(xR, yT + rTop);
            p.addCentredArc(xR - rTop, yT + rTop, rTop, rTop, 0.0f, kHalfPi, 0.0f, false);
            p.lineTo(xL + rTop, yT);
            p.addCentredArc(xL + rTop, yT + rTop, rTop, rTop, 0.0f, 0.0f, -kPi, false);
            p.lineTo(xR - sw * 0.65f, yT + rTop * 2.0f);
            break;
        }

        case '&':
        {
            const float r1 = std::min(cw * 0.32f, ch * 0.22f);
            const float r2 = std::min(cw * 0.36f, ch * 0.26f);
            p.startNewSubPath(xR + sw * 0.15f, yB + sw * 0.25f);
            p.lineTo(xL + cw * 0.18f, yT + r1 * 1.4f);
            p.addCentredArc(xL + cw * 0.18f + r1, yT + r1, r1, r1, 0.0f, -kHalfPi, kHalfPi, false);
            p.lineTo(xL + r2, yB - r2 * 1.6f);
            p.addCentredArc(xL + r2, yB - r2, r2, r2, 0.0f, -kHalfPi, -kPi, false);
            p.lineTo(xR - r2 * 0.4f, yB);
            p.lineTo(xR + sw * 0.15f, yM + ch * 0.06f);
            break;
        }

        default:
            return;
    }

    g.strokePath(p, stroke);
}

inline void drawMark(juce::Graphics& g, Mark mark, bool lower, float x0, float w, float y, float capH, float sw)
{
    if (mark == Mark::None)
        return;
    const float cx  = x0 + w * 0.5f;
    // Lowercase letters have a tall x-height (~76% of capH); caps sit at the top of the box.
    const float top = lower ? (y + capH * 0.24f) : y;
    const float mw  = std::max(capH * 0.20f, w * 0.30f);
    const float mb  = top - sw * 0.9f;          // bottom of the mark
    const float mt  = mb - capH * 0.20f;        // top of the mark
    const float msw = std::max(1.2f, sw * 0.75f);
    juce::Path p;
    switch (mark)
    {
        case Mark::Acute:      p.startNewSubPath(cx - mw * 0.35f, mb); p.lineTo(cx + mw * 0.45f, mt); break;
        case Mark::Grave:      p.startNewSubPath(cx + mw * 0.35f, mb); p.lineTo(cx - mw * 0.45f, mt); break;
        case Mark::Circumflex: p.startNewSubPath(cx - mw * 0.6f, mb); p.lineTo(cx, mt); p.lineTo(cx + mw * 0.6f, mb); break;
        case Mark::Tilde:
            p.startNewSubPath(cx - mw * 0.7f, mb);
            p.cubicTo(cx - mw * 0.35f, mt - capH * 0.04f, cx + mw * 0.05f, mb + capH * 0.04f, cx + mw * 0.7f, mt);
            break;
        case Mark::Cedilla:
        {
            const float yb = y + capH;
            p.startNewSubPath(cx, yb);
            p.lineTo(cx, yb + capH * 0.10f);
            p.lineTo(cx + mw * 0.35f, yb + capH * 0.16f);
            p.lineTo(cx - mw * 0.25f, yb + capH * 0.24f);
            break;
        }
        case Mark::None: break;
    }
    g.strokePath(p, juce::PathStrokeType(msw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

inline void drawText(juce::Graphics& g,
                     const juce::String& text,
                     float x,
                     float y,
                     float capH,
                     juce::Colour inkCol,
                     juce::Justification align = juce::Justification::centredLeft,
                     float boxW = 0.0f)
{
    g.setColour(inkCol);
    float fitCapH = capH;
    float totalW  = measureWidth(text, fitCapH);
    if (boxW > 0.0f && totalW > boxW)
    {
        const float ratio = boxW / totalW;
        fitCapH *= ratio;
        y       += (capH - fitCapH) * 0.5f;
        totalW   = measureWidth(text, fitCapH);
    }

    const float sw  = std::max(2.0f, fitCapH * 0.172f);
    const float gap = fitCapH * 0.135f;

    float curX = x;
    if (align.testFlags(juce::Justification::horizontallyCentred))
        curX = x + (boxW - totalW) * 0.5f;
    else if (align.testFlags(juce::Justification::right))
        curX = x + boxW - totalW;

    for (int i = 0; i < text.length(); ++i)
    {
        Mark mark = Mark::None;
        const auto base = splitAccent(text[i], mark);
        const float adv = getGlyphAdvance(base, fitCapH);
        drawGlyph(g, base, curX, y, fitCapH, sw);
        drawMark(g, mark, juce::CharacterFunctions::isLowerCase(base), curX, adv, y, fitCapH, sw);
        curX += adv + gap;
    }
}

} // namespace BossBD2Sim::UI::HandelFont
