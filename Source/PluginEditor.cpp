#include "PluginEditor.h"
#include "StandaloneMuteBridge.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace
{

void styleUtilityButton(juce::TextButton& btn,
                        juce::Colour bg = juce::Colour(0xff262b33),
                        juce::Colour txt = juce::Colour(0xffd5dbe3))
{
    btn.setColour(juce::TextButton::buttonColourId, bg);
    btn.setColour(juce::TextButton::buttonOnColourId, bg.brighter(0.15f));
    btn.setColour(juce::TextButton::textColourOffId, txt);
    btn.setColour(juce::TextButton::textColourOnId, txt);
    btn.setWantsKeyboardFocus(false);
    btn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void drawThreeReferenceDots(juce::Graphics& g,
                            juce::Point<float> centre,
                            float radius,
                            juce::Colour dotColour)
{
    g.setColour(dotColour);
    for (float angle : { -2.35619f, 0.0f, 2.35619f })
    {
        const float px = centre.x + radius * std::sin(angle);
        const float py = centre.y - radius * std::cos(angle);
        g.fillEllipse(px - 2.6f, py - 2.6f, 5.2f, 5.2f);
    }
}

void drawRoundedLeftArrow(juce::Graphics& g, float tipX, float tailX, float cy)
{
    juce::Path p;
    p.startNewSubPath(tipX + 7.5f, cy - 5.2f);
    p.lineTo(tipX, cy);
    p.lineTo(tipX + 7.5f, cy + 5.2f);

    juce::Path shaft;
    shaft.startNewSubPath(tipX + 1.5f, cy);
    shaft.lineTo(tailX, cy);

    const juce::PathStrokeType stroke(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.strokePath(p, stroke);
    g.strokePath(shaft, stroke);
}

void drawIoBadgeBox(juce::Graphics& g,
                    juce::Rectangle<float> box,
                    const juce::String& letter,
                    juce::Colour bgCol,
                    juce::Colour textCol)
{
    g.setColour(bgCol);
    g.fillRoundedRectangle(box, 2.5f);
    g.setColour(textCol);
    g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
    g.drawText(letter, box.toNearestInt(), juce::Justification::centred, false);
}

void drawConcentricKnobLegendIcon(juce::Graphics& g, float cx, float cy, juce::Colour inkCol)
{
    g.setColour(inkCol);
    g.drawEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f, 1.3f);
    g.drawLine(cx, cy - 6.0f, cx, cy + 6.0f, 1.3f);
    g.drawLine(cx - 8.5f, cy, cx - 4.0f, cy, 1.2f);
    g.drawLine(cx + 4.0f, cy, cx + 8.5f, cy, 1.2f);
}

void drawStereoDualIoSilkscreen(juce::Graphics& g,
                                juce::Colour inkCol,
                                juce::Colour badgeTextCol,
                                float yOffset)
{
    g.setColour(inkCol);
    g.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));

    // Row A (top)
    drawRoundedLeftArrow(g, 62.0f, 78.0f, 325.0f + yOffset);
    g.drawFittedText("OUTPUT", 81, 317 + static_cast<int>(yOffset), 60, 16, juce::Justification::centredLeft, 1, 0.90f);
    drawIoBadgeBox(g, { 143.0f, 317.0f + yOffset, 18.5f, 16.5f }, "A", inkCol, badgeTextCol);

    g.setColour(inkCol);
    g.drawFittedText("INPUT", 266, 317 + static_cast<int>(yOffset), 55, 16, juce::Justification::centredRight, 1, 0.90f);
    drawIoBadgeBox(g, { 325.0f, 317.0f + yOffset, 18.5f, 16.5f }, "A", inkCol, badgeTextCol);
    drawRoundedLeftArrow(g, 348.0f, 364.0f, 325.0f + yOffset);

    g.setColour(inkCol);
    g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    g.drawText("(MONO)", 110, 332 + static_cast<int>(yOffset), 52, 11, juce::Justification::centred, false);
    g.drawText("(MONO)", 286, 332 + static_cast<int>(yOffset), 52, 11, juce::Justification::centred, false);

    // Row B (bottom)
    g.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
    drawRoundedLeftArrow(g, 62.0f, 78.0f, 350.5f + yOffset);
    g.drawFittedText("OUTPUT", 81, 342 + static_cast<int>(yOffset), 60, 16, juce::Justification::centredLeft, 1, 0.90f);
    drawIoBadgeBox(g, { 143.0f, 342.5f + yOffset, 18.5f, 16.5f }, "B", inkCol, badgeTextCol);

    g.setColour(inkCol);
    g.drawFittedText("INPUT", 266, 342 + static_cast<int>(yOffset), 55, 16, juce::Justification::centredRight, 1, 0.90f);
    drawIoBadgeBox(g, { 325.0f, 342.5f + yOffset, 18.5f, 16.5f }, "B", inkCol, badgeTextCol);
    drawRoundedLeftArrow(g, 348.0f, 364.0f, 350.5f + yOffset);
    g.setColour(inkCol);
}

float getBossGlyphAdvance(juce::juce_wchar c, float capH) noexcept
{
    switch (c)
    {
        case ' ': return capH * 0.45f;
        case '.': return capH * 0.22f;
        case '-': return capH * 0.48f;
        case '/': return capH * 0.56f;
        case 'i':
        case 'l': return capH * 0.16f;
        case 'j': return capH * 0.34f;
        case 'I': return capH * 0.24f;
        case '1': return capH * 0.46f;
        case 'f':
        case 't': return capH * 0.50f;
        case 'r': return capH * 0.52f;
        case 'k':
        case 'x':
        case 'z': return capH * 0.72f;
        case 'v': return capH * 0.74f;
        case 's': return capH * 0.76f;
        case 'a':
        case 'b':
        case 'c':
        case 'd':
        case 'e':
        case 'g':
        case 'h':
        case 'n':
        case 'o':
        case 'p':
        case 'q':
        case 'u':
        case 'y': return capH * 0.78f;
        case 'E':
        case 'F':
        case 'J':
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
        case 'B':
        case 'G':
        case 'H':
        case 'K':
        case 'N':
        case 'R':
        case 'U':
        case 'X':
        case 'Y':
        case 'A':
        case 'S': return capH * 0.86f;
        case 'C':
        case 'D':
        case 'Q': return capH * 0.88f;
        case 'O': return capH * 0.90f;
        case 'M': return capH * 0.96f;
        case 'W':
        case 'w': return capH * 1.05f;
        case 'm': return capH * 1.12f;
        default:  return capH * 0.75f;
    }
}

float measureBossGeometricTextWidth(const juce::String& text, float capH) noexcept
{
    const float gap = capH * 0.22f;
    float total     = 0.0f;
    for (int i = 0; i < text.length(); ++i)
    {
        total += getBossGlyphAdvance(text[i], capH);
        if (i + 1 < text.length())
            total += gap;
    }
    return total;
}

void drawBossGlyph(juce::Graphics& g,
                   juce::juce_wchar c,
                   float x0,
                   float y,
                   float capH,
                   float strokeW)
{
    const float w    = getBossGlyphAdvance(c, capH);
    const float bot  = y + capH;
    const float mid  = y + capH * 0.50f;
    const float xh   = y + capH * 0.30f;
    const float xmid = xh + (bot - xh) * 0.48f;
    const juce::PathStrokeType stroke(strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path p;
    switch (c)
    {
        case ' ':
            return;
        case '-':
            p.startNewSubPath(x0, mid);
            p.lineTo(x0 + w, mid);
            break;
        case 'A':
            p.startNewSubPath(x0, bot);
            p.lineTo(x0 + w * 0.50f, y);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0 + w * 0.18f, y + capH * 0.65f);
            p.lineTo(x0 + w * 0.82f, y + capH * 0.65f);
            break;
        case 'S':
        {
            const float r = capH * 0.14f;
            p.startNewSubPath(x0 + w, y + r);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, mid - r * 0.5f);
            p.lineTo(x0 + r, mid);
            p.lineTo(x0 + w - r, mid);
            p.lineTo(x0 + w, mid + r * 0.5f);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r);
            break;
        }
        case 'c':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0 + w, xh + r);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + r, xh);
            p.lineTo(x0, xh + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            break;
        }
        case 'C':
        {
            const float r = capH * 0.16f;
            p.startNewSubPath(x0 + w, y + r);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            break;
        }
        case 'D':
        {
            const float r = capH * 0.28f;
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0, bot);
            p.closeSubPath();
            break;
        }
        case 'E':
        {
            const float r = capH * 0.13f;
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0, mid);
            p.lineTo(x0 + w * 0.86f, mid);
            break;
        }
        case 'M':
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, y);
            p.lineTo(x0 + w * 0.50f, y + capH * 0.62f);
            p.lineTo(x0 + w, y);
            p.lineTo(x0 + w, bot);
            break;
        case 'O':
            p.addRoundedRectangle(x0, y, w, capH, capH * 0.20f);
            break;
        case 'R':
        {
            const float r = capH * 0.15f;
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, y);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w, mid - r * 0.4f);
            p.lineTo(x0 + w - r, mid);
            p.lineTo(x0, mid);
            p.startNewSubPath(x0 + w * 0.52f, mid);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'T':
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w, y);
            p.startNewSubPath(x0 + w * 0.50f, y);
            p.lineTo(x0 + w * 0.50f, bot);
            break;
        case '2':
        {
            const float r = capH * 0.14f;
            p.startNewSubPath(x0, y + r);
            p.lineTo(x0 + r, y);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w, mid - r * 0.5f);
            p.lineTo(x0 + w - r, mid);
            p.lineTo(x0 + r, mid);
            p.lineTo(x0, mid + r * 0.7f);
            p.lineTo(x0, bot);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'a':
        {
            const float r = capH * 0.11f;
            p.startNewSubPath(x0 + 0.06f * w, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r);
            p.lineTo(x0, xmid + r);
            p.lineTo(x0 + r, xmid);
            p.lineTo(x0 + w, xmid);
            break;
        }
        case 'b':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0, bot);
            break;
        }
        case 'e':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0 + w - r * 0.5f, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r);
            p.lineTo(x0, xh + r);
            p.lineTo(x0 + r, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, xmid);
            p.lineTo(x0, xmid);
            break;
        }
        case 'i':
        {
            const float cx   = x0 + w * 0.5f;
            const float dotD = strokeW * 1.15f;
            g.fillEllipse(cx - dotD * 0.5f, y, dotD, dotD);
            p.startNewSubPath(cx, xh);
            p.lineTo(cx, bot);
            break;
        }
        case 'l':
            p.startNewSubPath(x0 + w * 0.5f, y);
            p.lineTo(x0 + w * 0.5f, bot);
            break;
        case 'm':
        {
            const float r = capH * 0.11f;
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0 + w * 0.50f, xh);
            p.lineTo(x0 + w * 0.50f, bot);
            break;
        }
        case 'n':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'o':
            p.addRoundedRectangle(x0, xh, w, bot - xh, capH * 0.15f);
            break;
        case 'r':
        {
            const float r = capH * 0.10f;
            p.startNewSubPath(x0, xh);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0, xh + r);
            p.lineTo(x0 + r, xh);
            p.lineTo(x0 + w, xh);
            break;
        }
        case 's':
        {
            const float r = capH * 0.10f;
            p.startNewSubPath(x0 + w, xh + r * 0.8f);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + r, xh);
            p.lineTo(x0, xh + r);
            p.lineTo(x0, xmid - r * 0.5f);
            p.lineTo(x0 + r, xmid);
            p.lineTo(x0 + w - r, xmid);
            p.lineTo(x0 + w, xmid + r * 0.6f);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r * 0.8f);
            break;
        }
        case 't':
        {
            const float r  = capH * 0.10f;
            const float sx = x0 + w * 0.34f;
            p.startNewSubPath(sx, y + capH * 0.06f);
            p.lineTo(sx, bot - r);
            p.lineTo(sx + r, bot);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w * 0.88f, xh);
            break;
        }
        case 'u':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0, xh);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, xh);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'V':
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w * 0.50f, bot);
            p.lineTo(x0 + w, y);
            break;
        case '6':
        {
            const float r    = capH * 0.14f;
            const float mid6 = y + capH * 0.48f;
            p.startNewSubPath(x0 + w * 0.92f, y + r * 0.6f);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, mid6 + r);
            p.lineTo(x0 + w - r, mid6);
            p.lineTo(x0, mid6);
            break;
        }
        case 'v':
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w * 0.50f, bot);
            p.lineTo(x0 + w, xh);
            break;
        case 'w':
        {
            const float r  = capH * 0.11f;
            const float mx = x0 + w * 0.50f;
            p.startNewSubPath(x0, xh);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(mx - r * 0.6f, bot);
            p.lineTo(mx, bot - r);
            p.lineTo(mx, xh + capH * 0.06f);
            p.startNewSubPath(mx, bot - r);
            p.lineTo(mx + r * 0.6f, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, xh);
            break;
        }
        case 'y':
        {
            const float r = capH * 0.11f;
            p.startNewSubPath(x0, xh);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + w, bot + capH * 0.22f);
            p.lineTo(x0 + w - r, bot + capH * 0.30f);
            p.lineTo(x0 + r, bot + capH * 0.30f);
            break;
        }
        case '.':
        {
            const float dotD = strokeW * 1.15f;
            g.fillEllipse(x0 + w * 0.5f - dotD * 0.5f, bot - dotD * 0.65f, dotD, dotD);
            return;
        }
        case '/':
            p.startNewSubPath(x0 + w * 0.10f, bot);
            p.lineTo(x0 + w * 0.90f, y);
            break;
        case 'B':
        {
            const float r = capH * 0.14f;
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, y);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w, mid - r * 0.4f);
            p.lineTo(x0 + w - r, mid);
            p.lineTo(x0, mid);
            p.startNewSubPath(x0 + w - r, mid);
            p.lineTo(x0 + w, mid + r * 0.4f);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0, bot);
            break;
        }
        case 'F':
        {
            const float r = capH * 0.13f;
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0, mid);
            p.lineTo(x0 + w * 0.84f, mid);
            break;
        }
        case 'G':
        {
            const float r = capH * 0.16f;
            p.startNewSubPath(x0 + w, y + r);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, mid + capH * 0.04f);
            p.lineTo(x0 + w * 0.54f, mid + capH * 0.04f);
            break;
        }
        case 'H':
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0, mid);
            p.lineTo(x0 + w, mid);
            break;
        case 'I':
            p.startNewSubPath(x0 + w * 0.5f, y);
            p.lineTo(x0 + w * 0.5f, bot);
            break;
        case 'J':
        {
            const float r = capH * 0.14f;
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r);
            break;
        }
        case 'K':
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0 + w * 0.12f, mid);
            p.lineTo(x0 + w, bot);
            break;
        case 'L':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'N':
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, y);
            p.lineTo(x0 + w, bot);
            p.lineTo(x0 + w, y);
            break;
        case 'P':
        {
            const float r = capH * 0.15f;
            p.startNewSubPath(x0, bot);
            p.lineTo(x0, y);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w, mid - r * 0.4f);
            p.lineTo(x0 + w - r, mid);
            p.lineTo(x0, mid);
            break;
        }
        case 'Q':
            p.addRoundedRectangle(x0, y, w, capH, capH * 0.20f);
            p.startNewSubPath(x0 + w * 0.58f, mid + capH * 0.16f);
            p.lineTo(x0 + w * 1.02f, bot + capH * 0.08f);
            break;
        case 'U':
        {
            const float r = capH * 0.16f;
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, y);
            break;
        }
        case 'W':
        {
            const float r  = capH * 0.12f;
            const float mx = x0 + w * 0.50f;
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(mx - r * 0.6f, bot);
            p.lineTo(mx, bot - r);
            p.lineTo(mx, y + capH * 0.24f);
            p.startNewSubPath(mx, bot - r);
            p.lineTo(mx + r * 0.6f, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, y);
            break;
        }
        case 'X':
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0, bot);
            break;
        case 'Y':
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w * 0.50f, mid);
            p.lineTo(x0 + w, y);
            p.startNewSubPath(x0 + w * 0.50f, mid);
            p.lineTo(x0 + w * 0.50f, bot);
            break;
        case 'Z':
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w, y);
            p.lineTo(x0, bot);
            p.lineTo(x0 + w, bot);
            break;
        case 'd':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + r, xh);
            p.lineTo(x0, xh + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'f':
        {
            const float r  = capH * 0.10f;
            const float sx = x0 + w * 0.34f;
            p.startNewSubPath(x0 + w, y);
            p.lineTo(sx + r, y);
            p.lineTo(sx, y + r);
            p.lineTo(sx, bot);
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w * 0.88f, xh);
            break;
        }
        case 'g':
        {
            const float r = capH * 0.12f;
            p.addRoundedRectangle(x0, xh, w, bot - xh, r);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + w, bot + capH * 0.22f);
            p.lineTo(x0 + w - r, bot + capH * 0.30f);
            p.lineTo(x0 + r, bot + capH * 0.30f);
            break;
        }
        case 'h':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'j':
        {
            const float r    = capH * 0.10f;
            const float cx   = x0 + w * 0.72f;
            const float dotD = strokeW * 1.15f;
            g.fillEllipse(cx - dotD * 0.5f, y, dotD, dotD);
            p.startNewSubPath(cx, xh);
            p.lineTo(cx, bot + capH * 0.20f);
            p.lineTo(cx - r, bot + capH * 0.28f);
            p.lineTo(x0, bot + capH * 0.28f);
            break;
        }
        case 'k':
            p.startNewSubPath(x0, y);
            p.lineTo(x0, bot);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + w * 0.14f, xmid);
            p.lineTo(x0 + w, bot);
            break;
        case 'p':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0, xh);
            p.lineTo(x0, bot + capH * 0.28f);
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w - r, xh);
            p.lineTo(x0 + w, xh + r);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0, bot);
            break;
        }
        case 'q':
        {
            const float r = capH * 0.12f;
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + w, bot + capH * 0.28f);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0 + r, xh);
            p.lineTo(x0, xh + r);
            p.lineTo(x0, bot - r);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w, bot);
            break;
        }
        case 'x':
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w, bot);
            p.startNewSubPath(x0 + w, xh);
            p.lineTo(x0, bot);
            break;
        case 'z':
            p.startNewSubPath(x0, xh);
            p.lineTo(x0 + w, xh);
            p.lineTo(x0, bot);
            p.lineTo(x0 + w, bot);
            break;
        case '0':
            p.addRoundedRectangle(x0, y, w, capH, capH * 0.20f);
            break;
        case '1':
            p.startNewSubPath(x0 + w * 0.18f, y + capH * 0.18f);
            p.lineTo(x0 + w * 0.56f, y);
            p.lineTo(x0 + w * 0.56f, bot);
            break;
        case '3':
        {
            const float r = capH * 0.14f;
            p.startNewSubPath(x0, y + r * 0.7f);
            p.lineTo(x0 + r, y);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w, mid - r * 0.4f);
            p.lineTo(x0 + w - r, mid);
            p.lineTo(x0 + w * 0.28f, mid);
            p.startNewSubPath(x0 + w - r, mid);
            p.lineTo(x0 + w, mid + r * 0.4f);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r * 0.7f);
            break;
        }
        case '4':
            p.startNewSubPath(x0 + w * 0.74f, bot);
            p.lineTo(x0 + w * 0.74f, y);
            p.lineTo(x0, y + capH * 0.65f);
            p.lineTo(x0 + w, y + capH * 0.65f);
            break;
        case '5':
        {
            const float r = capH * 0.14f;
            p.startNewSubPath(x0 + w, y);
            p.lineTo(x0, y);
            p.lineTo(x0, mid - capH * 0.04f);
            p.lineTo(x0 + w - r, mid - capH * 0.04f);
            p.lineTo(x0 + w, mid + r * 0.5f);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0, bot - r);
            break;
        }
        case '7':
            p.startNewSubPath(x0, y);
            p.lineTo(x0 + w, y);
            p.lineTo(x0 + w * 0.34f, bot);
            break;
        case '8':
        {
            const float r = capH * 0.14f;
            p.addRoundedRectangle(x0, y, w, capH * 0.50f, r);
            p.addRoundedRectangle(x0, mid, w, capH * 0.50f, r);
            break;
        }
        case '9':
        {
            const float r    = capH * 0.14f;
            const float mid9 = y + capH * 0.52f;
            p.startNewSubPath(x0 + w * 0.08f, bot - r * 0.6f);
            p.lineTo(x0 + r, bot);
            p.lineTo(x0 + w - r, bot);
            p.lineTo(x0 + w, bot - r);
            p.lineTo(x0 + w, y + r);
            p.lineTo(x0 + w - r, y);
            p.lineTo(x0 + r, y);
            p.lineTo(x0, y + r);
            p.lineTo(x0, mid9 - r);
            p.lineTo(x0 + r, mid9);
            p.lineTo(x0 + w, mid9);
            break;
        }
        default:
            return;
    }

    g.strokePath(p, stroke);
}

void drawBossGeometricText(juce::Graphics& g,
                           const juce::String& text,
                           float x,
                           float y,
                           float capH,
                           float strokeW,
                           juce::Colour inkCol,
                           juce::Justification align = juce::Justification::centredLeft,
                           float boxW = 0.0f)
{
    g.setColour(inkCol);
    const float totalW = measureBossGeometricTextWidth(text, capH);
    const float gap    = capH * 0.22f;

    float curX = x;
    if (align.testFlags(juce::Justification::horizontallyCentred))
        curX = x + (boxW - totalW) * 0.5f;
    else if (align.testFlags(juce::Justification::right))
        curX = x + boxW - totalW;

    for (int i = 0; i < text.length(); ++i)
    {
        drawBossGlyph(g, text[i], curX, y, capH, strokeW);
        curX += getBossGlyphAdvance(text[i], capH) + gap;
    }
}

void drawBossBD2wTypography(juce::Graphics& g, juce::Colour yellow, float yOffset)
{
    g.setColour(yellow);
    const juce::PathStrokeType mainStroke(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // "Blues"
    {
        const float y   = 355.0f + yOffset;
        const float h   = 23.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        {
            juce::Path p;
            p.startNewSubPath(86.0f, y);
            p.lineTo(103.0f, y);
            p.lineTo(106.0f, y + 3.0f);
            p.lineTo(106.0f, mid - 2.0f);
            p.lineTo(103.0f, mid);
            p.lineTo(86.0f, mid);
            p.startNewSubPath(86.0f, mid);
            p.lineTo(104.0f, mid);
            p.lineTo(107.0f, mid + 3.0f);
            p.lineTo(107.0f, bot - 3.0f);
            p.lineTo(104.0f, bot);
            p.lineTo(86.0f, bot);
            p.closeSubPath();
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(116.0f, y);
            p.lineTo(116.0f, bot);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(125.0f, y + 7.5f);
            p.lineTo(125.0f, bot - 3.0f);
            p.lineTo(128.0f, bot);
            p.lineTo(141.0f, bot);
            p.lineTo(144.0f, bot - 3.0f);
            p.lineTo(144.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(171.0f, bot);
            p.lineTo(156.0f, bot);
            p.lineTo(153.0f, bot - 3.0f);
            p.lineTo(153.0f, y + 10.5f);
            p.lineTo(156.0f, y + 7.5f);
            p.lineTo(168.0f, y + 7.5f);
            p.lineTo(171.0f, y + 10.5f);
            p.lineTo(171.0f, y + 15.0f);
            p.lineTo(153.0f, y + 15.0f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(197.0f, y + 7.5f);
            p.lineTo(182.0f, y + 7.5f);
            p.lineTo(179.0f, y + 10.0f);
            p.lineTo(179.0f, y + 13.0f);
            p.lineTo(182.0f, y + 15.0f);
            p.lineTo(194.0f, y + 15.0f);
            p.lineTo(197.0f, y + 17.5f);
            p.lineTo(197.0f, bot - 2.5f);
            p.lineTo(194.0f, bot);
            p.lineTo(179.0f, bot);
            g.strokePath(p, mainStroke);
        }
    }

    // "Driver"
    {
        const float y   = 383.0f + yOffset;
        const float h   = 22.0f;
        const float bot = y + h;

        {
            juce::Path p;
            p.startNewSubPath(162.0f, y);
            p.lineTo(178.0f, y);
            p.lineTo(183.0f, y + 5.0f);
            p.lineTo(183.0f, bot - 5.0f);
            p.lineTo(178.0f, bot);
            p.lineTo(162.0f, bot);
            p.closeSubPath();
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(192.0f, bot);
            p.lineTo(192.0f, y + 10.0f);
            p.lineTo(195.0f, y + 7.0f);
            p.lineTo(204.0f, y + 7.0f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(212.0f, y + 7.0f);
            p.lineTo(212.0f, bot);
            g.strokePath(p, mainStroke);
            g.fillRoundedRectangle(209.8f, y - 0.5f, 4.4f, 4.4f, 1.0f);
        }
        {
            juce::Path p;
            p.startNewSubPath(221.0f, y + 7.0f);
            p.lineTo(230.0f, bot);
            p.lineTo(239.0f, y + 7.0f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(264.0f, bot);
            p.lineTo(249.0f, bot);
            p.lineTo(246.0f, bot - 3.0f);
            p.lineTo(246.0f, y + 10.0f);
            p.lineTo(249.0f, y + 7.0f);
            p.lineTo(261.0f, y + 7.0f);
            p.lineTo(264.0f, y + 10.0f);
            p.lineTo(264.0f, y + 14.5f);
            p.lineTo(246.0f, y + 14.5f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(273.0f, bot);
            p.lineTo(273.0f, y + 10.0f);
            p.lineTo(276.0f, y + 7.0f);
            p.lineTo(285.0f, y + 7.0f);
            g.strokePath(p, mainStroke);
        }
    }

    // "BD-2w"
    {
        const float y   = 412.0f + yOffset;
        const float h   = 13.5f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        {
            juce::Path p;
            p.startNewSubPath(248.0f, y);
            p.lineTo(258.0f, y);
            p.lineTo(260.0f, y + 2.0f);
            p.lineTo(260.0f, mid - 1.0f);
            p.lineTo(258.0f, mid);
            p.lineTo(248.0f, mid);
            p.startNewSubPath(248.0f, mid);
            p.lineTo(259.0f, mid);
            p.lineTo(261.0f, mid + 2.0f);
            p.lineTo(261.0f, bot - 2.0f);
            p.lineTo(259.0f, bot);
            p.lineTo(248.0f, bot);
            p.closeSubPath();
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(267.0f, y);
            p.lineTo(276.0f, y);
            p.lineTo(279.0f, y + 3.0f);
            p.lineTo(279.0f, bot - 3.0f);
            p.lineTo(276.0f, bot);
            p.lineTo(267.0f, bot);
            p.closeSubPath();
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(285.0f, mid);
            p.lineTo(291.0f, mid);
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(297.0f, y + 1.5f);
            p.lineTo(299.0f, y);
            p.lineTo(307.0f, y);
            p.lineTo(309.0f, y + 2.0f);
            p.lineTo(309.0f, mid - 0.5f);
            p.lineTo(307.0f, mid + 1.0f);
            p.lineTo(299.0f, mid + 1.0f);
            p.lineTo(297.0f, mid + 3.0f);
            p.lineTo(297.0f, bot);
            p.lineTo(309.0f, bot);
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(315.0f, y + 3.5f);
            p.lineTo(315.0f, bot - 1.5f);
            p.lineTo(317.0f, bot);
            p.lineTo(321.5f, bot);
            p.lineTo(323.0f, mid + 1.0f);
            p.lineTo(324.5f, bot);
            p.lineTo(329.0f, bot);
            p.lineTo(331.0f, bot - 1.5f);
            p.lineTo(331.0f, y + 3.5f);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossCE2wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // "Chorus"
    {
        const float y   = 368.0f + yOffset;
        const float h   = 25.0f;
        const float bot = y + h;

        {
            juce::Path p;
            p.startNewSubPath(123.0f, y);
            p.lineTo(102.0f, y);
            p.lineTo(98.0f, y + 4.0f);
            p.lineTo(98.0f, bot - 4.0f);
            p.lineTo(102.0f, bot);
            p.lineTo(123.0f, bot);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(136.0f, y);
            p.lineTo(136.0f, bot);
            p.startNewSubPath(136.0f, y + 9.0f);
            p.lineTo(156.0f, y + 9.0f);
            p.lineTo(159.0f, y + 12.0f);
            p.lineTo(159.0f, bot);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.addRoundedRectangle(171.0f, y + 9.0f, 24.0f, h - 9.0f, 3.5f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(208.0f, bot);
            p.lineTo(208.0f, y + 12.0f);
            p.lineTo(211.0f, y + 9.0f);
            p.lineTo(226.0f, y + 9.0f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(238.0f, y + 9.0f);
            p.lineTo(238.0f, bot - 3.0f);
            p.lineTo(241.0f, bot);
            p.lineTo(259.0f, bot);
            p.lineTo(262.0f, bot - 3.0f);
            p.lineTo(262.0f, y + 9.0f);
            g.strokePath(p, mainStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(297.0f, y + 9.0f);
            p.lineTo(278.0f, y + 9.0f);
            p.lineTo(275.0f, y + 11.5f);
            p.lineTo(275.0f, y + 14.5f);
            p.lineTo(278.0f, y + 16.5f);
            p.lineTo(294.0f, y + 16.5f);
            p.lineTo(297.0f, y + 19.0f);
            p.lineTo(297.0f, bot - 2.5f);
            p.lineTo(294.0f, bot);
            p.lineTo(275.0f, bot);
            g.strokePath(p, mainStroke);
        }
    }

    // "CE-2w"
    {
        const float y   = 404.0f + yOffset;
        const float h   = 14.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        {
            juce::Path p;
            p.startNewSubPath(248.0f, y);
            p.lineTo(236.0f, y);
            p.lineTo(234.0f, y + 2.5f);
            p.lineTo(234.0f, bot - 2.5f);
            p.lineTo(236.0f, bot);
            p.lineTo(248.0f, bot);
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(268.0f, y);
            p.lineTo(255.0f, y);
            p.lineTo(255.0f, bot);
            p.lineTo(268.0f, bot);
            p.startNewSubPath(255.0f, mid);
            p.lineTo(266.0f, mid);
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(274.0f, mid);
            p.lineTo(280.0f, mid);
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(286.0f, y + 1.5f);
            p.lineTo(288.0f, y);
            p.lineTo(296.0f, y);
            p.lineTo(298.0f, y + 2.0f);
            p.lineTo(298.0f, mid - 0.5f);
            p.lineTo(296.0f, mid + 1.0f);
            p.lineTo(288.0f, mid + 1.0f);
            p.lineTo(286.0f, mid + 3.0f);
            p.lineTo(286.0f, bot);
            p.lineTo(298.0f, bot);
            g.strokePath(p, smallStroke);
        }
        {
            juce::Path p;
            p.startNewSubPath(305.0f, y + 3.5f);
            p.lineTo(305.0f, bot - 1.5f);
            p.lineTo(307.0f, bot);
            p.lineTo(311.5f, bot);
            p.lineTo(313.0f, mid + 1.0f);
            p.lineTo(314.5f, bot);
            p.lineTo(319.0f, bot);
            p.lineTo(321.0f, bot - 1.5f);
            p.lineTo(321.0f, y + 3.5f);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossDM2wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // "Delay" centered across middle (x = 108 .. 322, y = 365)
    {
        const float y   = 365.0f + yOffset;
        const float h   = 26.0f;
        const float bot = y + h;

        // D
        {
            juce::Path p;
            p.startNewSubPath(112.0f, y);
            p.lineTo(131.0f, y);
            p.lineTo(137.0f, y + 6.0f);
            p.lineTo(137.0f, bot - 6.0f);
            p.lineTo(131.0f, bot);
            p.lineTo(112.0f, bot);
            p.closeSubPath();
            g.strokePath(p, mainStroke);
        }
        // e
        {
            juce::Path p;
            p.startNewSubPath(173.0f, bot);
            p.lineTo(153.0f, bot);
            p.lineTo(149.0f, bot - 3.5f);
            p.lineTo(149.0f, y + 11.5f);
            p.lineTo(153.0f, y + 8.0f);
            p.lineTo(169.0f, y + 8.0f);
            p.lineTo(173.0f, y + 11.5f);
            p.lineTo(173.0f, y + 17.0f);
            p.lineTo(149.0f, y + 17.0f);
            g.strokePath(p, mainStroke);
        }
        // l
        {
            juce::Path p;
            p.startNewSubPath(185.0f, y);
            p.lineTo(185.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // a
        {
            juce::Path p;
            p.startNewSubPath(199.0f, y + 8.0f);
            p.lineTo(217.0f, y + 8.0f);
            p.lineTo(220.0f, y + 11.0f);
            p.lineTo(220.0f, bot);
            p.lineTo(201.0f, bot);
            p.lineTo(197.0f, bot - 3.0f);
            p.lineTo(197.0f, y + 19.0f);
            p.lineTo(201.0f, y + 16.0f);
            p.lineTo(220.0f, y + 16.0f);
            g.strokePath(p, mainStroke);
        }
        // y
        {
            juce::Path p;
            p.startNewSubPath(233.0f, y + 8.0f);
            p.lineTo(233.0f, bot - 2.0f);
            p.lineTo(236.0f, bot);
            p.lineTo(256.0f, bot);
            p.startNewSubPath(256.0f, y + 8.0f);
            p.lineTo(256.0f, bot + 5.0f);
            p.lineTo(253.0f, bot + 8.0f);
            p.lineTo(236.0f, bot + 8.0f);
            g.strokePath(p, mainStroke);
        }
    }

    // "DM-2w" right-aligned below "Delay"
    {
        const float y   = 405.0f + yOffset;
        const float h   = 14.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        // D
        {
            juce::Path p;
            p.startNewSubPath(234.0f, y);
            p.lineTo(243.0f, y);
            p.lineTo(246.0f, y + 3.0f);
            p.lineTo(246.0f, bot - 3.0f);
            p.lineTo(243.0f, bot);
            p.lineTo(234.0f, bot);
            p.closeSubPath();
            g.strokePath(p, smallStroke);
        }
        // M
        {
            juce::Path p;
            p.startNewSubPath(253.0f, bot);
            p.lineTo(253.0f, y);
            p.lineTo(260.0f, mid + 2.0f);
            p.lineTo(267.0f, y);
            p.lineTo(267.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // -
        {
            juce::Path p;
            p.startNewSubPath(274.0f, mid);
            p.lineTo(280.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // 2
        {
            juce::Path p;
            p.startNewSubPath(286.0f, y + 1.5f);
            p.lineTo(288.0f, y);
            p.lineTo(296.0f, y);
            p.lineTo(298.0f, y + 2.0f);
            p.lineTo(298.0f, mid - 0.5f);
            p.lineTo(296.0f, mid + 1.0f);
            p.lineTo(288.0f, mid + 1.0f);
            p.lineTo(286.0f, mid + 3.0f);
            p.lineTo(286.0f, bot);
            p.lineTo(298.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // w
        {
            juce::Path p;
            p.startNewSubPath(305.0f, y + 3.5f);
            p.lineTo(305.0f, bot - 1.5f);
            p.lineTo(307.0f, bot);
            p.lineTo(311.5f, bot);
            p.lineTo(313.0f, mid + 1.0f);
            p.lineTo(314.5f, bot);
            p.lineTo(319.0f, bot);
            p.lineTo(321.0f, bot - 1.5f);
            p.lineTo(321.0f, y + 3.5f);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossTU3wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // Line 1: "Chromatic" (left-shifted, y = 348 + yOffset)
    {
        const float y   = 348.0f + yOffset;
        const float h   = 23.0f;
        const float bot = y + h;

        // C
        {
            juce::Path p;
            p.startNewSubPath(112.0f, y);
            p.lineTo(94.0f, y);
            p.lineTo(90.0f, y + 4.0f);
            p.lineTo(90.0f, bot - 4.0f);
            p.lineTo(94.0f, bot);
            p.lineTo(112.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // h
        {
            juce::Path p;
            p.startNewSubPath(123.0f, y);
            p.lineTo(123.0f, bot);
            p.startNewSubPath(123.0f, y + 8.0f);
            p.lineTo(140.0f, y + 8.0f);
            p.lineTo(143.0f, y + 11.0f);
            p.lineTo(143.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path p;
            p.startNewSubPath(154.0f, bot);
            p.lineTo(154.0f, y + 10.0f);
            p.lineTo(157.0f, y + 7.5f);
            p.lineTo(169.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(178.0f, y + 7.5f, 20.0f, h - 7.5f, 3.0f);
            g.strokePath(p, mainStroke);
        }
        // m
        {
            juce::Path p;
            p.startNewSubPath(209.0f, bot);
            p.lineTo(209.0f, y + 7.5f);
            p.lineTo(222.0f, y + 7.5f);
            p.lineTo(224.0f, y + 10.0f);
            p.lineTo(224.0f, bot);
            p.startNewSubPath(224.0f, y + 7.5f);
            p.lineTo(237.0f, y + 7.5f);
            p.lineTo(239.0f, y + 10.0f);
            p.lineTo(239.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // a
        {
            juce::Path p;
            p.startNewSubPath(250.0f, y + 7.5f);
            p.lineTo(266.0f, y + 7.5f);
            p.lineTo(269.0f, y + 10.0f);
            p.lineTo(269.0f, bot);
            p.lineTo(252.0f, bot);
            p.lineTo(249.0f, bot - 2.5f);
            p.lineTo(249.0f, y + 17.0f);
            p.lineTo(252.0f, y + 14.5f);
            p.lineTo(269.0f, y + 14.5f);
            g.strokePath(p, mainStroke);
        }
        // t
        {
            juce::Path p;
            p.startNewSubPath(282.0f, y + 2.0f);
            p.lineTo(282.0f, bot - 2.5f);
            p.lineTo(285.0f, bot);
            p.lineTo(295.0f, bot);
            p.startNewSubPath(276.0f, y + 8.0f);
            p.lineTo(293.0f, y + 8.0f);
            g.strokePath(p, mainStroke);
        }
        // i
        {
            juce::Path p;
            p.startNewSubPath(305.0f, y + 7.5f);
            p.lineTo(305.0f, bot);
            g.strokePath(p, mainStroke);
            g.fillEllipse(303.0f, y + 0.5f, 4.2f, 4.2f);
        }
        // c
        {
            juce::Path p;
            p.startNewSubPath(333.0f, y + 7.5f);
            p.lineTo(318.0f, y + 7.5f);
            p.lineTo(315.0f, y + 10.0f);
            p.lineTo(315.0f, bot - 2.5f);
            p.lineTo(318.0f, bot);
            p.lineTo(333.0f, bot);
            g.strokePath(p, mainStroke);
        }
    }

    // Line 2: "Tuner" (right-shifted, y = 378 + yOffset)
    {
        const float y   = 378.0f + yOffset;
        const float h   = 23.0f;
        const float bot = y + h;

        // T
        {
            juce::Path p;
            p.startNewSubPath(178.0f, y);
            p.lineTo(202.0f, y);
            p.startNewSubPath(190.0f, y);
            p.lineTo(190.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // u
        {
            juce::Path p;
            p.startNewSubPath(211.0f, y + 7.5f);
            p.lineTo(211.0f, bot - 2.5f);
            p.lineTo(214.0f, bot);
            p.lineTo(229.0f, bot);
            p.lineTo(232.0f, bot - 2.5f);
            p.lineTo(232.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // n
        {
            juce::Path p;
            p.startNewSubPath(243.0f, bot);
            p.lineTo(243.0f, y + 7.5f);
            p.lineTo(260.0f, y + 7.5f);
            p.lineTo(263.0f, y + 10.5f);
            p.lineTo(263.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // e
        {
            juce::Path p;
            p.startNewSubPath(294.0f, bot);
            p.lineTo(276.0f, bot);
            p.lineTo(273.0f, bot - 3.0f);
            p.lineTo(273.0f, y + 10.5f);
            p.lineTo(276.0f, y + 7.5f);
            p.lineTo(291.0f, y + 7.5f);
            p.lineTo(294.0f, y + 10.5f);
            p.lineTo(294.0f, y + 15.0f);
            p.lineTo(273.0f, y + 15.0f);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path p;
            p.startNewSubPath(305.0f, bot);
            p.lineTo(305.0f, y + 10.0f);
            p.lineTo(308.0f, y + 7.5f);
            p.lineTo(321.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
    }

    // Line 3: "TU-3w" right-aligned below "Tuner"
    {
        const float y   = 411.0f + yOffset;
        const float h   = 13.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        // T
        {
            juce::Path p;
            p.startNewSubPath(248.0f, y);
            p.lineTo(262.0f, y);
            p.startNewSubPath(255.0f, y);
            p.lineTo(255.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // U
        {
            juce::Path p;
            p.startNewSubPath(268.0f, y);
            p.lineTo(268.0f, bot - 2.0f);
            p.lineTo(270.0f, bot);
            p.lineTo(279.0f, bot);
            p.lineTo(281.0f, bot - 2.0f);
            p.lineTo(281.0f, y);
            g.strokePath(p, smallStroke);
        }
        // -
        {
            juce::Path p;
            p.startNewSubPath(287.0f, mid);
            p.lineTo(293.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // 3
        {
            juce::Path p;
            p.startNewSubPath(299.0f, y);
            p.lineTo(309.0f, y);
            p.lineTo(311.0f, y + 2.0f);
            p.lineTo(311.0f, mid - 1.0f);
            p.lineTo(309.0f, mid);
            p.lineTo(301.0f, mid);
            p.startNewSubPath(309.0f, mid);
            p.lineTo(311.0f, mid + 1.5f);
            p.lineTo(311.0f, bot - 2.0f);
            p.lineTo(309.0f, bot);
            p.lineTo(299.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // w
        {
            juce::Path p;
            p.startNewSubPath(318.0f, y + 3.5f);
            p.lineTo(318.0f, bot - 1.5f);
            p.lineTo(320.0f, bot);
            p.lineTo(323.5f, bot);
            p.lineTo(325.0f, mid + 1.0f);
            p.lineTo(326.5f, bot);
            p.lineTo(330.0f, bot);
            p.lineTo(332.0f, bot - 1.5f);
            p.lineTo(332.0f, y + 3.5f);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossBP1wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // Line 1: "Booster/" (left-shifted, y = 348 + yOffset)
    {
        const float y   = 348.0f + yOffset;
        const float h   = 23.0f;
        const float mid = y + h * 0.48f;
        const float bot = y + h;

        // B
        {
            juce::Path p;
            p.startNewSubPath(96.0f, y);
            p.lineTo(114.0f, y);
            p.lineTo(118.0f, y + 3.0f);
            p.lineTo(118.0f, mid - 2.0f);
            p.lineTo(114.0f, mid);
            p.lineTo(96.0f, mid);
            p.startNewSubPath(96.0f, y);
            p.lineTo(96.0f, bot);
            p.lineTo(115.0f, bot);
            p.lineTo(119.0f, bot - 3.0f);
            p.lineTo(119.0f, mid + 2.0f);
            p.lineTo(114.0f, mid);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(129.0f, y + 7.5f, 20.0f, h - 7.5f, 3.0f);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(158.0f, y + 7.5f, 20.0f, h - 7.5f, 3.0f);
            g.strokePath(p, mainStroke);
        }
        // s
        {
            juce::Path p;
            p.startNewSubPath(206.0f, y + 7.5f);
            p.lineTo(189.0f, y + 7.5f);
            p.lineTo(187.0f, y + 10.0f);
            p.lineTo(187.0f, y + 13.0f);
            p.lineTo(189.0f, y + 15.0f);
            p.lineTo(204.0f, y + 15.0f);
            p.lineTo(206.0f, y + 17.5f);
            p.lineTo(206.0f, bot - 2.0f);
            p.lineTo(204.0f, bot);
            p.lineTo(187.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // t
        {
            juce::Path p;
            p.startNewSubPath(220.0f, y + 2.0f);
            p.lineTo(220.0f, bot - 2.5f);
            p.lineTo(223.0f, bot);
            p.lineTo(234.0f, bot);
            p.startNewSubPath(214.0f, y + 8.0f);
            p.lineTo(232.0f, y + 8.0f);
            g.strokePath(p, mainStroke);
        }
        // e
        {
            juce::Path p;
            p.startNewSubPath(263.0f, bot);
            p.lineTo(245.0f, bot);
            p.lineTo(242.0f, bot - 3.0f);
            p.lineTo(242.0f, y + 10.5f);
            p.lineTo(245.0f, y + 7.5f);
            p.lineTo(260.0f, y + 7.5f);
            p.lineTo(263.0f, y + 10.5f);
            p.lineTo(263.0f, y + 15.0f);
            p.lineTo(242.0f, y + 15.0f);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path p;
            p.startNewSubPath(273.0f, bot);
            p.lineTo(273.0f, y + 10.0f);
            p.lineTo(276.0f, y + 7.5f);
            p.lineTo(289.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // /
        {
            juce::Path p;
            p.startNewSubPath(308.0f, y + 1.0f);
            p.lineTo(295.0f, bot + 1.0f);
            g.strokePath(p, mainStroke);
        }
    }

    // Line 2: "Preamp" (right-shifted, y = 378 + yOffset)
    {
        const float y   = 378.0f + yOffset;
        const float h   = 23.0f;
        const float mid = y + h * 0.52f;
        const float bot = y + h;

        // P
        {
            juce::Path p;
            p.startNewSubPath(156.0f, bot);
            p.lineTo(156.0f, y);
            p.lineTo(175.0f, y);
            p.lineTo(178.0f, y + 3.0f);
            p.lineTo(178.0f, mid - 1.0f);
            p.lineTo(175.0f, mid + 2.0f);
            p.lineTo(156.0f, mid + 2.0f);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path p;
            p.startNewSubPath(188.0f, bot);
            p.lineTo(188.0f, y + 10.0f);
            p.lineTo(191.0f, y + 7.5f);
            p.lineTo(203.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // e
        {
            juce::Path p;
            p.startNewSubPath(232.0f, bot);
            p.lineTo(214.0f, bot);
            p.lineTo(211.0f, bot - 3.0f);
            p.lineTo(211.0f, y + 10.5f);
            p.lineTo(214.0f, y + 7.5f);
            p.lineTo(229.0f, y + 7.5f);
            p.lineTo(232.0f, y + 10.5f);
            p.lineTo(232.0f, y + 15.0f);
            p.lineTo(211.0f, y + 15.0f);
            g.strokePath(p, mainStroke);
        }
        // a
        {
            juce::Path p;
            p.startNewSubPath(243.0f, y + 7.5f);
            p.lineTo(259.0f, y + 7.5f);
            p.lineTo(262.0f, y + 10.0f);
            p.lineTo(262.0f, bot);
            p.lineTo(245.0f, bot);
            p.lineTo(242.0f, bot - 2.5f);
            p.lineTo(242.0f, y + 17.0f);
            p.lineTo(245.0f, y + 14.5f);
            p.lineTo(262.0f, y + 14.5f);
            g.strokePath(p, mainStroke);
        }
        // m
        {
            juce::Path p;
            p.startNewSubPath(273.0f, bot);
            p.lineTo(273.0f, y + 7.5f);
            p.lineTo(286.0f, y + 7.5f);
            p.lineTo(288.0f, y + 10.0f);
            p.lineTo(288.0f, bot);
            p.startNewSubPath(288.0f, y + 7.5f);
            p.lineTo(301.0f, y + 7.5f);
            p.lineTo(303.0f, y + 10.0f);
            p.lineTo(303.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // p
        {
            juce::Path p;
            p.startNewSubPath(314.0f, bot + 6.0f);
            p.lineTo(314.0f, y + 7.5f);
            p.lineTo(331.0f, y + 7.5f);
            p.lineTo(334.0f, y + 10.0f);
            p.lineTo(334.0f, bot - 2.5f);
            p.lineTo(331.0f, bot);
            p.lineTo(314.0f, bot);
            g.strokePath(p, mainStroke);
        }
    }

    // Line 3: "BP-1w" right-aligned below "Preamp"
    {
        const float y   = 411.0f + yOffset;
        const float h   = 13.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        // B
        {
            juce::Path p;
            p.startNewSubPath(252.0f, y);
            p.lineTo(261.0f, y);
            p.lineTo(263.0f, y + 2.0f);
            p.lineTo(263.0f, mid - 1.0f);
            p.lineTo(261.0f, mid);
            p.lineTo(252.0f, mid);
            p.startNewSubPath(252.0f, y);
            p.lineTo(252.0f, bot);
            p.lineTo(261.0f, bot);
            p.lineTo(263.0f, bot - 2.0f);
            p.lineTo(263.0f, mid + 1.0f);
            p.lineTo(261.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // P
        {
            juce::Path p;
            p.startNewSubPath(270.0f, bot);
            p.lineTo(270.0f, y);
            p.lineTo(279.0f, y);
            p.lineTo(281.0f, y + 2.0f);
            p.lineTo(281.0f, mid);
            p.lineTo(279.0f, mid + 1.5f);
            p.lineTo(270.0f, mid + 1.5f);
            g.strokePath(p, smallStroke);
        }
        // -
        {
            juce::Path p;
            p.startNewSubPath(288.0f, mid);
            p.lineTo(294.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // 1
        {
            juce::Path p;
            p.startNewSubPath(301.0f, y + 2.0f);
            p.lineTo(304.0f, y);
            p.lineTo(304.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // w
        {
            juce::Path p;
            p.startNewSubPath(312.0f, y + 3.5f);
            p.lineTo(312.0f, bot - 1.5f);
            p.lineTo(314.0f, bot);
            p.lineTo(318.0f, bot);
            p.lineTo(319.5f, mid + 1.0f);
            p.lineTo(321.0f, bot);
            p.lineTo(325.0f, bot);
            p.lineTo(327.0f, bot - 1.5f);
            p.lineTo(327.0f, y + 3.5f);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossCP1XTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // "Compressor" centered across middle (y = 358 + yOffset)
    {
        const float y   = 358.0f + yOffset;
        const float h   = 23.0f;
        const float bot = y + h;

        // C
        {
            juce::Path p;
            p.startNewSubPath(106.0f, y);
            p.lineTo(88.0f, y);
            p.lineTo(84.0f, y + 4.0f);
            p.lineTo(84.0f, bot - 4.0f);
            p.lineTo(88.0f, bot);
            p.lineTo(106.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(115.0f, y + 7.5f, 20.0f, h - 7.5f, 3.0f);
            g.strokePath(p, mainStroke);
        }
        // m
        {
            juce::Path p;
            p.startNewSubPath(145.0f, bot);
            p.lineTo(145.0f, y + 7.5f);
            p.lineTo(158.0f, y + 7.5f);
            p.lineTo(160.0f, y + 10.0f);
            p.lineTo(160.0f, bot);
            p.startNewSubPath(160.0f, y + 7.5f);
            p.lineTo(173.0f, y + 7.5f);
            p.lineTo(175.0f, y + 10.0f);
            p.lineTo(175.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // p
        {
            juce::Path p;
            p.startNewSubPath(185.0f, bot + 6.0f);
            p.lineTo(185.0f, y + 7.5f);
            p.lineTo(202.0f, y + 7.5f);
            p.lineTo(205.0f, y + 10.0f);
            p.lineTo(205.0f, bot - 2.5f);
            p.lineTo(202.0f, bot);
            p.lineTo(185.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path p;
            p.startNewSubPath(215.0f, bot);
            p.lineTo(215.0f, y + 10.0f);
            p.lineTo(218.0f, y + 7.5f);
            p.lineTo(230.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // e
        {
            juce::Path p;
            p.startNewSubPath(258.0f, bot);
            p.lineTo(240.0f, bot);
            p.lineTo(237.0f, bot - 3.0f);
            p.lineTo(237.0f, y + 10.5f);
            p.lineTo(240.0f, y + 7.5f);
            p.lineTo(255.0f, y + 7.5f);
            p.lineTo(258.0f, y + 10.5f);
            p.lineTo(258.0f, y + 15.0f);
            p.lineTo(237.0f, y + 15.0f);
            g.strokePath(p, mainStroke);
        }
        // s
        {
            juce::Path p;
            p.startNewSubPath(286.0f, y + 7.5f);
            p.lineTo(269.0f, y + 7.5f);
            p.lineTo(267.0f, y + 10.0f);
            p.lineTo(267.0f, y + 13.0f);
            p.lineTo(269.0f, y + 15.0f);
            p.lineTo(284.0f, y + 15.0f);
            p.lineTo(286.0f, y + 17.5f);
            p.lineTo(286.0f, bot - 2.0f);
            p.lineTo(284.0f, bot);
            p.lineTo(267.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // s
        {
            juce::Path p;
            p.startNewSubPath(314.0f, y + 7.5f);
            p.lineTo(297.0f, y + 7.5f);
            p.lineTo(295.0f, y + 10.0f);
            p.lineTo(295.0f, y + 13.0f);
            p.lineTo(297.0f, y + 15.0f);
            p.lineTo(312.0f, y + 15.0f);
            p.lineTo(314.0f, y + 17.5f);
            p.lineTo(314.0f, bot - 2.0f);
            p.lineTo(312.0f, bot);
            p.lineTo(295.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(323.0f, y + 7.5f, 19.0f, h - 7.5f, 3.0f);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path p;
            p.startNewSubPath(351.0f, bot);
            p.lineTo(351.0f, y + 10.0f);
            p.lineTo(354.0f, y + 7.5f);
            p.lineTo(364.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
    }

    // "CP-1X" right-aligned below "Compressor"
    {
        const float y   = 397.0f + yOffset;
        const float h   = 15.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        // C
        {
            juce::Path p;
            p.startNewSubPath(281.0f, y);
            p.lineTo(269.0f, y);
            p.lineTo(267.0f, y + 2.5f);
            p.lineTo(267.0f, bot - 2.5f);
            p.lineTo(269.0f, bot);
            p.lineTo(281.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // P
        {
            juce::Path p;
            p.startNewSubPath(288.0f, bot);
            p.lineTo(288.0f, y);
            p.lineTo(298.0f, y);
            p.lineTo(300.0f, y + 2.0f);
            p.lineTo(300.0f, mid);
            p.lineTo(298.0f, mid + 1.5f);
            p.lineTo(288.0f, mid + 1.5f);
            g.strokePath(p, smallStroke);
        }
        // -
        {
            juce::Path p;
            p.startNewSubPath(307.0f, mid);
            p.lineTo(313.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // 1
        {
            juce::Path p;
            p.startNewSubPath(320.0f, y + 2.0f);
            p.lineTo(323.0f, y);
            p.lineTo(323.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // X
        {
            juce::Path p;
            p.startNewSubPath(331.0f, y);
            p.lineTo(344.0f, bot);
            p.startNewSubPath(344.0f, y);
            p.lineTo(331.0f, bot);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossPX1Typography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // Wide Boss geometric "Plugout FX" (y = 330 + yOffset, clear breathing room below 3D step)
    {
        const float y   = 330.0f + yOffset;
        const float h   = 23.0f;
        const float mid = y + h * 0.52f;
        const float bot = y + h;

        // P
        {
            juce::Path p;
            p.startNewSubPath(82.0f, bot);
            p.lineTo(82.0f, y);
            p.lineTo(101.0f, y);
            p.lineTo(104.0f, y + 3.0f);
            p.lineTo(104.0f, mid - 1.0f);
            p.lineTo(101.0f, mid + 2.0f);
            p.lineTo(82.0f, mid + 2.0f);
            g.strokePath(p, mainStroke);
        }
        // l
        {
            juce::Path p;
            p.startNewSubPath(114.0f, y);
            p.lineTo(114.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // u
        {
            juce::Path p;
            p.startNewSubPath(125.0f, y + 7.5f);
            p.lineTo(125.0f, bot - 2.5f);
            p.lineTo(128.0f, bot);
            p.lineTo(143.0f, bot);
            p.lineTo(146.0f, bot - 2.5f);
            p.lineTo(146.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // g
        {
            juce::Path p;
            p.addRoundedRectangle(156.0f, y + 7.5f, 20.0f, h - 7.5f, 3.0f);
            p.startNewSubPath(176.0f, y + 7.5f);
            p.lineTo(176.0f, bot + 5.0f);
            p.lineTo(173.0f, bot + 7.5f);
            p.lineTo(157.0f, bot + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(186.0f, y + 7.5f, 20.0f, h - 7.5f, 3.0f);
            g.strokePath(p, mainStroke);
        }
        // u
        {
            juce::Path p;
            p.startNewSubPath(216.0f, y + 7.5f);
            p.lineTo(216.0f, bot - 2.5f);
            p.lineTo(219.0f, bot);
            p.lineTo(234.0f, bot);
            p.lineTo(237.0f, bot - 2.5f);
            p.lineTo(237.0f, y + 7.5f);
            g.strokePath(p, mainStroke);
        }
        // t
        {
            juce::Path p;
            p.startNewSubPath(250.0f, y + 2.0f);
            p.lineTo(250.0f, bot - 2.5f);
            p.lineTo(253.0f, bot);
            p.lineTo(263.0f, bot);
            p.startNewSubPath(244.0f, y + 8.0f);
            p.lineTo(261.0f, y + 8.0f);
            g.strokePath(p, mainStroke);
        }
        // F
        {
            juce::Path p;
            p.startNewSubPath(284.0f, bot);
            p.lineTo(284.0f, y);
            p.lineTo(304.0f, y);
            p.startNewSubPath(284.0f, mid);
            p.lineTo(300.0f, mid);
            g.strokePath(p, mainStroke);
        }
        // X
        {
            juce::Path p;
            p.startNewSubPath(315.0f, y);
            p.lineTo(337.0f, bot);
            p.startNewSubPath(337.0f, y);
            p.lineTo(315.0f, bot);
            g.strokePath(p, mainStroke);
        }
    }

    // "PX-1" right-aligned below "Plugout FX" (y = 360 + yOffset)
    {
        const float y   = 360.0f + yOffset;
        const float h   = 13.0f;
        const float mid = y + h * 0.5f;
        const float bot = y + h;

        // P
        {
            juce::Path p;
            p.startNewSubPath(272.0f, bot);
            p.lineTo(272.0f, y);
            p.lineTo(282.0f, y);
            p.lineTo(284.0f, y + 2.0f);
            p.lineTo(284.0f, mid);
            p.lineTo(282.0f, mid + 1.5f);
            p.lineTo(272.0f, mid + 1.5f);
            g.strokePath(p, smallStroke);
        }
        // X
        {
            juce::Path p;
            p.startNewSubPath(292.0f, y);
            p.lineTo(304.0f, bot);
            p.startNewSubPath(304.0f, y);
            p.lineTo(292.0f, bot);
            g.strokePath(p, smallStroke);
        }
        // -
        {
            juce::Path p;
            p.startNewSubPath(311.0f, mid);
            p.lineTo(317.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // 1
        {
            juce::Path p;
            p.startNewSubPath(324.0f, y + 2.0f);
            p.lineTo(327.0f, y);
            p.lineTo(327.0f, bot);
            g.strokePath(p, smallStroke);
        }
    }
}

void drawBossXS1Typography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    g.setColour(inkColour);
    const juce::PathStrokeType mainStroke(4.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const juce::PathStrokeType smallStroke(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // Line 1: "Poly" (Boss wide geometric rounded-square style)
    {
        const float y   = 354.0f + yOffset;
        const float h   = 25.0f;
        const float mid = y + h * 0.54f;
        const float bot = y + h;
        const float xh  = y + 8.0f;

        // P
        {
            juce::Path p;
            p.startNewSubPath(106.0f, bot);
            p.lineTo(106.0f, y);
            p.lineTo(126.0f, y);
            p.lineTo(129.0f, y + 3.0f);
            p.lineTo(129.0f, mid - 1.5f);
            p.lineTo(126.0f, mid + 1.5f);
            p.lineTo(106.0f, mid + 1.5f);
            g.strokePath(p, mainStroke);
        }
        // o
        {
            juce::Path p;
            p.addRoundedRectangle(138.0f, xh, 21.0f, bot - xh, 4.0f);
            g.strokePath(p, mainStroke);
        }
        // l
        {
            juce::Path p;
            p.startNewSubPath(168.0f, y);
            p.lineTo(168.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // y
        {
            juce::Path p;
            p.startNewSubPath(177.0f, xh);
            p.lineTo(177.0f, bot - 3.0f);
            p.lineTo(180.0f, bot);
            p.lineTo(197.0f, bot);
            g.strokePath(p, mainStroke);

            juce::Path tail;
            tail.startNewSubPath(197.0f, xh);
            tail.lineTo(197.0f, bot + 5.5f);
            tail.lineTo(194.0f, bot + 8.0f);
            tail.lineTo(180.0f, bot + 8.0f);
            g.strokePath(tail, mainStroke);
        }
    }

    // Line 2: "Shifter" (shifted right, matching hardware layout)
    {
        const float y   = 385.0f + yOffset;
        const float h   = 25.0f;
        const float mid = y + h * 0.50f;
        const float bot = y + h;
        const float xh  = y + 8.0f;

        // S
        {
            juce::Path p;
            p.startNewSubPath(178.0f, y + 2.5f);
            p.lineTo(175.0f, y);
            p.lineTo(158.0f, y);
            p.lineTo(155.0f, y + 3.0f);
            p.lineTo(155.0f, mid - 1.5f);
            p.lineTo(158.0f, mid + 1.0f);
            p.lineTo(175.0f, mid + 1.0f);
            p.lineTo(178.0f, mid + 3.5f);
            p.lineTo(178.0f, bot - 3.0f);
            p.lineTo(175.0f, bot);
            p.lineTo(158.0f, bot);
            p.lineTo(155.0f, bot - 2.5f);
            g.strokePath(p, mainStroke);
        }
        // h
        {
            juce::Path stem;
            stem.startNewSubPath(188.0f, y);
            stem.lineTo(188.0f, bot);
            g.strokePath(stem, mainStroke);

            juce::Path arch;
            arch.startNewSubPath(188.0f, xh);
            arch.lineTo(205.0f, xh);
            arch.lineTo(208.0f, xh + 3.0f);
            arch.lineTo(208.0f, bot);
            g.strokePath(arch, mainStroke);
        }
        // i
        {
            juce::Path dot;
            dot.addEllipse(216.5f, y + 0.5f, 3.8f, 3.8f);
            g.fillPath(dot);

            juce::Path stem;
            stem.startNewSubPath(218.5f, xh);
            stem.lineTo(218.5f, bot);
            g.strokePath(stem, mainStroke);
        }
        // f
        {
            juce::Path p;
            p.startNewSubPath(240.0f, y);
            p.lineTo(232.5f, y);
            p.lineTo(230.0f, y + 2.5f);
            p.lineTo(230.0f, bot);
            g.strokePath(p, mainStroke);

            juce::Path bar;
            bar.startNewSubPath(225.5f, xh);
            bar.lineTo(238.0f, xh);
            g.strokePath(bar, mainStroke);
        }
        // t
        {
            juce::Path p;
            p.startNewSubPath(248.0f, y + 2.0f);
            p.lineTo(248.0f, bot - 2.5f);
            p.lineTo(250.5f, bot);
            p.lineTo(258.0f, bot);
            g.strokePath(p, mainStroke);

            juce::Path bar;
            bar.startNewSubPath(243.0f, xh);
            bar.lineTo(256.5f, xh);
            g.strokePath(bar, mainStroke);
        }
        // e
        {
            juce::Path p;
            p.startNewSubPath(266.0f, xh + 8.5f);
            p.lineTo(286.0f, xh + 8.5f);
            p.lineTo(286.0f, xh + 3.0f);
            p.lineTo(283.0f, xh);
            p.lineTo(269.0f, xh);
            p.lineTo(266.0f, xh + 3.0f);
            p.lineTo(266.0f, bot - 3.0f);
            p.lineTo(269.0f, bot);
            p.lineTo(284.0f, bot);
            g.strokePath(p, mainStroke);
        }
        // r
        {
            juce::Path stem;
            stem.startNewSubPath(295.0f, xh);
            stem.lineTo(295.0f, bot);
            g.strokePath(stem, mainStroke);

            juce::Path arm;
            arm.startNewSubPath(295.0f, xh + 3.0f);
            arm.lineTo(298.0f, xh);
            arm.lineTo(308.0f, xh);
            g.strokePath(arm, mainStroke);
        }
    }

    // Line 3: "XS-1" (right-aligned under "Shifter")
    {
        const float y   = 418.0f + yOffset;
        const float h   = 15.0f;
        const float mid = y + h * 0.50f;
        const float bot = y + h;

        // X
        {
            juce::Path p1;
            p1.startNewSubPath(246.0f, y);
            p1.lineTo(261.0f, bot);
            g.strokePath(p1, smallStroke);

            juce::Path p2;
            p2.startNewSubPath(261.0f, y);
            p2.lineTo(246.0f, bot);
            g.strokePath(p2, smallStroke);
        }
        // S
        {
            juce::Path p;
            p.startNewSubPath(284.0f, y + 1.5f);
            p.lineTo(282.0f, y);
            p.lineTo(271.0f, y);
            p.lineTo(269.0f, y + 2.0f);
            p.lineTo(269.0f, mid - 0.5f);
            p.lineTo(271.0f, mid + 1.0f);
            p.lineTo(282.0f, mid + 1.0f);
            p.lineTo(284.0f, mid + 2.5f);
            p.lineTo(284.0f, bot - 2.0f);
            p.lineTo(282.0f, bot);
            p.lineTo(271.0f, bot);
            p.lineTo(269.0f, bot - 1.5f);
            g.strokePath(p, smallStroke);
        }
        // -
        {
            juce::Path p;
            p.startNewSubPath(291.0f, mid);
            p.lineTo(298.0f, mid);
            g.strokePath(p, smallStroke);
        }
        // 1
        {
            juce::Path p;
            p.startNewSubPath(305.0f, y + 2.0f);
            p.lineTo(308.0f, y);
            p.lineTo(308.0f, bot);
            g.strokePath(p, smallStroke);
        }
    }
}

enum class PedalVisualType
{
    TU3w,
    XS1,
    CP1X,
    BP1w,
    BD2w,
    PX1,
    CE2w,
    DM2w,
    DC2w,
    RT2,
    MO2,
    RV6,
    AC2,
    BC1X,
    BB1X,
    OC2,
    GEB7,
    CEB3,
    NS1X,
    GE7
};

struct ChassisTheme
{
    juce::Colour topHighlight;
    juce::Colour midBody;
    juce::Colour bottomShadow;
    juce::Colour upperTop;
    juce::Colour upperBot;
    juce::Colour silkscreen;
    PedalVisualType type;
};

juce::Image renderSteppedPedalImage(const ChassisTheme& theme)
{
    constexpr int w       = 440;
    constexpr int h       = 764;
    constexpr float scale = 2.0f;
    constexpr float yOff  = 22.0f;

    juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));

    // Transparent background (studio background is painted by PluginEditor::paint)

    // Stepped Boss compact pedal silhouette
    juce::Path chassisPath;
    {
        chassisPath.startNewSubPath(86.0f, 54.0f + yOff);
        chassisPath.lineTo(354.0f, 54.0f + yOff);
        chassisPath.quadraticTo(364.0f, 54.0f + yOff, 364.0f, 64.0f + yOff);
        chassisPath.lineTo(364.0f, 290.0f + yOff);
        chassisPath.lineTo(382.0f, 314.0f + yOff);
        chassisPath.lineTo(382.0f, 676.0f + yOff);
        chassisPath.quadraticTo(382.0f, 686.0f + yOff, 372.0f, 686.0f + yOff);
        chassisPath.lineTo(68.0f, 686.0f + yOff);
        chassisPath.quadraticTo(58.0f, 686.0f + yOff, 58.0f, 676.0f + yOff);
        chassisPath.lineTo(58.0f, 314.0f + yOff);
        chassisPath.lineTo(76.0f, 290.0f + yOff);
        chassisPath.lineTo(76.0f, 64.0f + yOff);
        chassisPath.quadraticTo(76.0f, 54.0f + yOff, 86.0f, 54.0f + yOff);
        chassisPath.closeSubPath();
    }

    // Soft studio drop shadow
    for (int i = 0; i < 6; ++i)
    {
        const float offset = static_cast<float>(i) * 3.5f;
        const float alpha  = 0.16f - static_cast<float>(i) * 0.022f;
        g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, alpha));
        g.fillPath(chassisPath, juce::AffineTransform::translation(0.0f, 8.0f + offset)
                                    .scaled(1.0f + offset * 0.002f, 1.0f + offset * 0.001f, 220.0f, 370.0f + yOff));
    }

    // Side 1/4" jacks (chrome for PX-1: 2 left, 3 right; dark for classic Waza pedals)
    auto drawSideJack = [&](float x, float y, bool isLeft, bool chromeStyle)
    {
        const juce::Rectangle<float> collar(isLeft ? x + 6.0f : x, y, 8.0f, 26.0f);
        const juce::Rectangle<float> nut(isLeft ? x : x + 6.0f, y + 4.0f, 8.0f, 18.0f);

        g.setColour(juce::Colour(chromeStyle ? 0xff7b838e : 0xff0f1114));
        g.fillRoundedRectangle(collar, 2.0f);

        juce::ColourGradient nutGrad(
            juce::Colour(chromeStyle ? 0xffe4e9ef : 0xff525862), nut.getX(), nut.getY(),
            juce::Colour(chromeStyle ? 0xff707884 : 0xff15171b), nut.getX(), nut.getBottom(),
            false);
        g.setGradientFill(nutGrad);
        g.fillRoundedRectangle(nut, 2.0f);
        g.setColour(juce::Colour(0x44ffffff));
        g.drawRoundedRectangle(nut, 2.0f, 0.8f);
    };

    auto drawThumbscrew = [&](bool silver)
    {
        const juce::Rectangle<float> screwRect(204.0f, 684.0f + yOff, 32.0f, 22.0f);
        g.setColour(juce::Colour(silver ? 0x77000000 : 0x88000000));
        g.fillRoundedRectangle(screwRect.translated(0.0f, 3.0f), 4.0f);

        juce::ColourGradient screwGrad(
            juce::Colour(silver ? 0xff77808d : 0xff2c3037), screwRect.getX(), screwRect.getY(),
            juce::Colour(silver ? 0xff67707c : 0xff14161a), screwRect.getRight(), screwRect.getY(),
            false);
        screwGrad.addColour(0.32, juce::Colour(silver ? 0xffedf1f7 : 0xff4a505a));
        screwGrad.addColour(0.58, juce::Colour(silver ? 0xffb8c0ca : 0xff22252b));
        g.setGradientFill(screwGrad);
        g.fillRoundedRectangle(screwRect, 4.0f);

        for (float kx = screwRect.getX() + 4.0f; kx < screwRect.getRight() - 3.0f; kx += 3.0f)
        {
            g.setColour(juce::Colour(silver ? 0x55000000 : 0x77000000));
            g.drawVerticalLine(static_cast<int>(kx), screwRect.getY() + 2.0f, screwRect.getBottom() - 2.0f);
        }
        g.setColour(juce::Colour(silver ? 0xaa000000 : 0xbb000000));
        g.drawRoundedRectangle(screwRect, 4.0f, 1.0f);
    };

    if (theme.type == PedalVisualType::PX1)
    {
        // PX-1 hardware: 2 chrome jacks on left, 3 chrome jacks on right
        drawSideJack(44.0f, 300.0f + yOff, true, true);
        drawSideJack(44.0f, 336.0f + yOff, true, true);
        drawSideJack(382.0f, 294.0f + yOff, false, true);
        drawSideJack(382.0f, 326.0f + yOff, false, true);
        drawSideJack(382.0f, 358.0f + yOff, false, true);

        // Discrete rounded black thumbscrew tip at bottom center
        const juce::Rectangle<float> blackTip(208.0f, 684.0f + yOff, 24.0f, 16.0f);
        g.setColour(juce::Colour(0x66000000));
        g.fillRoundedRectangle(blackTip.translated(0.0f, 2.0f), 6.0f);
        juce::ColourGradient tipGrad(
            juce::Colour(0xff383c44), blackTip.getX(), blackTip.getY(),
            juce::Colour(0xff101216), blackTip.getX(), blackTip.getBottom(),
            false);
        g.setGradientFill(tipGrad);
        g.fillRoundedRectangle(blackTip, 6.0f);
        g.setColour(juce::Colour(0x33ffffff));
        g.drawRoundedRectangle(blackTip, 6.0f, 0.8f);
    }
    else if (theme.type == PedalVisualType::XS1)
    {
        // XS-1 hardware: 1 chrome jack on left (OUTPUT), 2 chrome jacks on right (INPUT + CTL/EXP)
        drawSideJack(44.0f, 302.0f + yOff, true, true);
        drawSideJack(382.0f, 294.0f + yOff, false, true);
        drawSideJack(382.0f, 354.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::DC2w || theme.type == PedalVisualType::RV6)
    {
        // DC-2W & RV-6 hardware: dual chrome stereo outputs + dual chrome stereo inputs
        drawSideJack(44.0f,  300.0f + yOff, true, true);
        drawSideJack(44.0f,  336.0f + yOff, true, true);
        drawSideJack(382.0f, 300.0f + yOff, false, true);
        drawSideJack(382.0f, 336.0f + yOff, false, true);
        drawThumbscrew(theme.type == PedalVisualType::DC2w);
    }
    else if (theme.type == PedalVisualType::RT2)
    {
        // RT-2 hardware: dual chrome stereo outputs + dual inputs + upper-right SPEED jack + black screw
        drawSideJack(44.0f,  300.0f + yOff, true, true);
        drawSideJack(44.0f,  336.0f + yOff, true, true);
        drawSideJack(364.0f, 224.0f + yOff, false, true);
        drawSideJack(382.0f, 300.0f + yOff, false, true);
        drawSideJack(382.0f, 336.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::MO2 || theme.type == PedalVisualType::AC2 || theme.type == PedalVisualType::BB1X || theme.type == PedalVisualType::CEB3)
    {
        // MO-2, AC-2, BB-1X & CEB-3 hardware: dual outputs on left + single input on right + black screw
        const bool isChrome = (theme.type == PedalVisualType::MO2 || theme.type == PedalVisualType::BB1X || theme.type == PedalVisualType::CEB3);
        drawSideJack(44.0f,  300.0f + yOff, true, isChrome);
        drawSideJack(44.0f,  336.0f + yOff, true, isChrome);
        drawSideJack(382.0f, 312.0f + yOff, false, isChrome);
        drawThumbscrew(false);
    }
    else
    {
        drawSideJack(44.0f, 300.0f + yOff, true, false);
        drawSideJack(382.0f, 300.0f + yOff, false, false);
        drawThumbscrew(true);
    }

    // Main metallic body fill
    {
        juce::ColourGradient bodyGrad(
            theme.topHighlight, 220.0f, 54.0f + yOff,
            theme.bottomShadow, 220.0f, 686.0f + yOff,
            false);
        bodyGrad.addColour(0.45, theme.midBody);
        g.setGradientFill(bodyGrad);
        g.fillPath(chassisPath);

        g.setColour(juce::Colour(0x55ffffff));
        g.strokePath(chassisPath, juce::PathStrokeType(1.5f));
        g.setColour(juce::Colour(0xbb040810));
        g.strokePath(chassisPath, juce::PathStrokeType(1.0f));
    }

    // Upper recessed panel
    {
        const juce::Rectangle<float> upperPanel(82.0f, 62.0f + yOff, 276.0f, 228.0f);
        juce::ColourGradient upperGrad(
            theme.upperTop, upperPanel.getX(), upperPanel.getY(),
            theme.upperBot, upperPanel.getX(), upperPanel.getBottom(),
            false);
        g.setGradientFill(upperGrad);
        g.fillRoundedRectangle(upperPanel, 7.0f);

        juce::ColourGradient innerShadow(
            juce::Colour(0x55000000), upperPanel.getX(), upperPanel.getY(),
            juce::Colour(0x00000000), upperPanel.getX(), upperPanel.getY() + 16.0f,
            false);
        g.setGradientFill(innerShadow);
        g.fillRoundedRectangle(upperPanel, 7.0f);

        g.setColour(juce::Colour(0x88000000));
        g.drawRoundedRectangle(upperPanel, 7.0f, 1.2f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawRoundedRectangle(upperPanel.expanded(0.8f), 7.5f, 0.8f);
    }

    // Horizontal step crease across middle shoulder
    {
        const float stepY = 314.0f + yOff;
        juce::ColourGradient shoulderGrad(
            juce::Colour(0x66000000), 220.0f, 290.0f + yOff,
            juce::Colour(0x28ffffff), 220.0f, stepY,
            false);
        g.setGradientFill(shoulderGrad);
        g.fillRect(62.0f, 292.0f + yOff, 316.0f, 22.0f);

        g.setColour(juce::Colour(0x88ffffff));
        g.fillRect(60.0f, stepY, 320.0f, 2.0f);

        juce::ColourGradient stepShadow(
            juce::Colour(0xaa000000), 220.0f, stepY + 2.0f,
            juce::Colour(0x00000000), 220.0f, stepY + 12.0f,
            false);
        g.setGradientFill(stepShadow);
        g.fillRect(60.0f, stepY + 2.0f, 320.0f, 10.0f);
    }

    // Metallic micro-grain
    {
        juce::Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(chassisPath);

        std::uint32_t rng = 0x13572468u;
        for (int py = 54 + static_cast<int>(yOff); py < 686 + static_cast<int>(yOff); py += 2)
        {
            for (int px = 58; px < 382; px += 2)
            {
                rng = rng * 1664525u + 1013904223u;
                const auto v = static_cast<juce::uint8>((rng >> 24) & 0xFFu);
                g.setColour(juce::Colour(v, v, v).withAlpha(0.022f));
                g.fillRect(px, py, 2, 2);
            }
        }
    }

    // Silkscreen Graphics
    g.setColour(theme.silkscreen);
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("CHECK", 185, 65 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, false);

    if (theme.type == PedalVisualType::TU3w)
    {
        // Glossy black Waza tuner bezel with 4 corner hex screws
        const juce::Rectangle<float> displayBox(64.0f, 64.0f + yOff, 312.0f, 206.0f);
        juce::ColourGradient bezelGrad(
            juce::Colour(0xff14171c), displayBox.getX(), displayBox.getY(),
            juce::Colour(0xff090b0e), displayBox.getX(), displayBox.getBottom(),
            false);
        g.setGradientFill(bezelGrad);
        g.fillRoundedRectangle(displayBox, 8.0f);
        g.setColour(juce::Colour(0xff3e4550));
        g.drawRoundedRectangle(displayBox, 8.0f, 1.4f);

        // 4 corner hex bolts on tuner bezel
        for (auto pt : { juce::Point<float>(80.0f, 80.0f + yOff), juce::Point<float>(360.0f, 80.0f + yOff),
                         juce::Point<float>(80.0f, 254.0f + yOff), juce::Point<float>(360.0f, 254.0f + yOff) })
        {
            g.setColour(juce::Colour(0xff2c323b));
            g.fillEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
            g.setColour(juce::Colour(0xff0a0c0f));
            g.fillEllipse(pt.x - 3.2f, pt.y - 3.2f, 6.4f, 6.4f);
            g.setColour(juce::Colour(0x44ffffff));
            g.drawEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f, 0.8f);
        }

        // Top CHECK label (to the right of top CHECK LED) & -50 / 0 / +50 scale
        g.setColour(juce::Colour(0xffe6ecf5));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 216, 72 + static_cast<int>(yOff), 48, 14, juce::Justification::centredLeft, false);

        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("-50", 72, 106 + static_cast<int>(yOff), 30, 14, juce::Justification::centredLeft, false);
        g.drawText("0", 210, 96 + static_cast<int>(yOff), 20, 12, juce::Justification::centred, false);
        g.drawText("+50", 336, 106 + static_cast<int>(yOff), 32, 14, juce::Justification::centredRight, false);

        // Curved translucent LED meter housing arc
        juce::Path arcShell;
        arcShell.addCentredArc(220.0f, 330.0f + yOff, 212.0f, 212.0f, 0.0f, -0.62f, 0.62f, true);
        g.setColour(juce::Colour(0x33ffffff));
        g.strokePath(arcShell, juce::PathStrokeType(20.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xff1b2028));
        g.strokePath(arcShell, juce::PathStrokeType(16.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Mode labels under the curved arc
        g.setColour(juce::Colour(0xffdde3ec));
        g.setFont(juce::Font(juce::FontOptions(8.2f).withStyle("Bold")));
        g.drawText("3 2 b BASS  6 5 4 3 2 b GUITAR  2 b CHROMATIC",
                   80, 146 + static_cast<int>(yOff), 280, 14, juce::Justification::centred, false);

        // Button labels & PITCH footer
        g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        g.drawText("STREAM / CENT", 86, 168 + static_cast<int>(yOff), 90, 12, juce::Justification::centred, false);
        g.setFont(juce::Font(juce::FontOptions(7.8f).withStyle("Plain")));
        g.drawText("(PRESS & HOLD)", 86, 179 + static_cast<int>(yOff), 90, 11, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        g.drawText("MODE", 268, 174 + static_cast<int>(yOff), 66, 12, juce::Justification::centred, false);
        g.drawText("-#", 242, 224 + static_cast<int>(yOff), 20, 12, juce::Justification::centred, false);

        // Two physical black buttons on bezel (right side visual; left side has interactive button)
        g.setColour(juce::Colour(0xff232730));
        g.fillRoundedRectangle(274.0f, 194.0f + yOff, 54.0f, 24.0f, 4.0f);
        g.setColour(juce::Colour(0xff4a5260));
        g.drawRoundedRectangle(274.0f, 194.0f + yOff, 54.0f, 24.0f, 4.0f, 1.0f);

        g.setColour(juce::Colour(0xffdde3ec));
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText("v  ---------  PITCH  ---------  ^", 104, 248 + static_cast<int>(yOff), 232, 14, juce::Justification::centred, false);

        // Middle body jacks: OUTPUT, BYPASS (left), INPUT (right)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 304.0f + yOff);
        g.drawText("OUTPUT", 87, 297 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 326.0f + yOff);
        g.drawText("BYPASS", 87, 319 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);

        g.drawText("INPUT", 296, 305 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 312.0f + yOff);

        drawBossTU3wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::BP1w)
    {
        // Exact BP-1W layout: NAT above switch (with center dot), RE & CE below switch (with dots)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText("NAT", 190, 144 + static_cast<int>(yOff), 60, 14, juce::Justification::centred, false);
        g.fillEllipse(218.5f, 161.0f + yOff, 3.0f, 3.0f);

        g.fillEllipse(202.5f, 195.0f + yOff, 3.0f, 3.0f);
        g.fillEllipse(234.5f, 195.0f + yOff, 3.0f, 3.0f);
        g.drawText("RE", 186, 200 + static_cast<int>(yOff), 34, 14, juce::Justification::centred, false);
        g.drawText("CE", 220, 200 + static_cast<int>(yOff), 34, 14, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText("LEVEL", 84, 192 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);
        g.drawText("GAIN", 262, 192 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);

        // 2 bottom dots under each knob (matching reference photo)
        for (float kx : { 131.0f, 309.0f })
        {
            const float ky = 126.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 50.0f;
                const float dy = ky - std::cos(angle) * 50.0f;
                g.fillEllipse(dx - 2.4f, dy - 2.4f, 4.8f, 4.8f);
            }
        }

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossBP1wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::CP1X)
    {
        // X-Series brushed metallic chrome control plate (4 knobs in one horizontal row)
        const juce::Rectangle<float> chromePlate(64.0f, 62.0f + yOff, 312.0f, 212.0f);
        juce::ColourGradient chromeGrad(
            juce::Colour(0xffc9cfd6), chromePlate.getX(), chromePlate.getY(),
            juce::Colour(0xff899099), chromePlate.getRight(), chromePlate.getBottom(),
            false);
        chromeGrad.addColour(0.35, juce::Colour(0xffa7aeb8));
        chromeGrad.addColour(0.65, juce::Colour(0xffc2c8d1));
        g.setGradientFill(chromeGrad);
        g.fillRoundedRectangle(chromePlate, 10.0f);
        g.setColour(juce::Colour(0x99162030));
        g.drawRoundedRectangle(chromePlate, 10.0f, 1.4f);

        // White silkscreen on chrome plate (exact match to CP-1X photo)
        const juce::Colour plateInk(0xfff5f8fc);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("CHECK", 180, 65 + static_cast<int>(yOff), 80, 14, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("LEVEL",  66,  102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, false);
        g.drawText("ATTACK", 143, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, false);
        g.drawText("RATIO",  220, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, false);
        g.drawText("COMP",   297, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, false);

        // Reference dots around the 4 inline knobs
        for (float kx : { 101.0f, 178.0f, 255.0f, 332.0f })
        {
            const float ky = 154.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.0f;
                const float dy = ky - std::cos(angle) * 35.0f;
                g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
            }
        }

        // Gain Reduction 11-LED pill bezel (-40 to -1 dB)
        const juce::Rectangle<float> meterBezel(122.0f, 222.0f + yOff, 196.0f, 22.0f);
        g.setColour(juce::Colour(0xff0d1015));
        g.fillRoundedRectangle(meterBezel, 11.0f);
        g.setColour(juce::Colour(0x99ffffff));
        g.drawRoundedRectangle(meterBezel, 11.0f, 1.0f);

        // Exact dB scale labels under the meter (-40  -30   -15  -6  -1 dB)
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("-40",   122, 247 + static_cast<int>(yOff), 26, 12, juce::Justification::centred, false);
        g.drawText("-30",   156, 247 + static_cast<int>(yOff), 26, 12, juce::Justification::centred, false);
        g.drawText("-15",   216, 247 + static_cast<int>(yOff), 26, 12, juce::Justification::centred, false);
        g.drawText("-6",    248, 247 + static_cast<int>(yOff), 22, 12, juce::Justification::centred, false);
        g.drawText("-1 dB", 274, 247 + static_cast<int>(yOff), 38, 12, juce::Justification::centred, false);

        // Lower body silkscreen
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossCP1XTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::PX1)
    {
        // Clean PX-1 hardware: NO top OLED, NO OUTPUT/INPUT arrows on front, NO knob text on chassis
        // Only CHECK in Boss blue at top + Plugout FX / PX-1 below middle step
        drawBossPX1Typography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::BD2w)
    {
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("S", 184, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredRight, false);
        g.drawText("C", 238, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredLeft, false);

        g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
        g.drawText("LEVEL", 84, 206 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);
        g.drawText("GAIN", 262, 206 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);
        drawThreeReferenceDots(g, { 131.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        g.drawText("TONE", 185, 164 + static_cast<int>(yOff), 70, 16, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossBD2wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::CE2w)
    {
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("S   CE-1   V", 174, 112 + static_cast<int>(yOff), 92, 14, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText("RATE", 84, 224 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);
        g.drawText("DEPTH", 262, 224 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);
        drawThreeReferenceDots(g, { 131.0f, 166.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 166.0f + yOff }, 52.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossCE2wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::XS1)
    {
        // Left knob: BALANCE + 3 reference dots + TOGGLE / MOMENT labels below micro-switch
        drawThreeReferenceDots(g, { 142.0f, 146.0f + yOff }, 48.0f, theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText("BALANCE", 94, 200 + static_cast<int>(yOff), 96, 15, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(8.2f).withStyle("Bold")));
        g.drawText("TOGGLE", 84, 241 + static_cast<int>(yOff), 48, 11, juce::Justification::centredRight, false);
        g.drawText("MOMENT", 150, 241 + static_cast<int>(yOff), 52, 11, juce::Justification::centredLeft, false);

        // Right knob: SHIFT 10-position SEMITONE (1..7) + filled silver OCT (1..3) scale
        {
            const float sx = 294.0f;
            const float sy = 146.0f + yOff;
            const float arcR = 49.0f;

            // Thin white SEMITONE arc (positions 0..6: -135 deg to +45 deg)
            juce::Path semiArc;
            const float aStart = juce::degreesToRadians(-135.0f);
            const float aSemiEnd = juce::degreesToRadians(48.0f);
            semiArc.addCentredArc(sx, sy, arcR, arcR, 0.0f, aStart, aSemiEnd, true);
            g.setColour(theme.silkscreen);
            g.strokePath(semiArc, juce::PathStrokeType(1.3f));

            // Thick silver-gray filled OCT arc (positions 7..9: +66 deg to +140 deg)
            juce::Path octArc;
            const float aOctStart = juce::degreesToRadians(64.0f);
            const float aOctEnd   = juce::degreesToRadians(142.0f);
            octArc.addCentredArc(sx, sy, arcR + 2.0f, arcR + 2.0f, 0.0f, aOctStart, aOctEnd, true);
            g.setColour(juce::Colour(0xffc4cad0));
            g.strokePath(octArc, juce::PathStrokeType(12.5f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

            // Angled SEMITONE label along top-left arc (around -55 deg, no overlap with '5')
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.setColour(theme.silkscreen);
                g.setFont(juce::Font(juce::FontOptions(7.6f).withStyle("Bold")));
                const float ang = juce::degreesToRadians(-52.0f);
                const float lx  = sx + (arcR + 13.0f) * std::sin(ang);
                const float ly  = sy - (arcR + 13.0f) * std::cos(ang);
                g.addTransform(juce::AffineTransform::rotation(ang, lx, ly));
                g.drawText("SEMITONE", juce::roundToInt(lx - 26.0f), juce::roundToInt(ly - 5.0f), 52, 10, juce::Justification::centred, false);
            }

            // Angled OCT label at bottom-right tip (around +136 deg)
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.setColour(theme.silkscreen);
                g.setFont(juce::Font(juce::FontOptions(7.8f).withStyle("Bold")));
                const float ang = juce::degreesToRadians(142.0f);
                const float lx  = sx + (arcR + 11.0f) * std::sin(ang);
                const float ly  = sy - (arcR + 11.0f) * std::cos(ang);
                g.addTransform(juce::AffineTransform::rotation(ang - juce::degreesToRadians(90.0f), lx, ly));
                g.drawText("OCT", juce::roundToInt(lx - 14.0f), juce::roundToInt(ly - 5.0f), 28, 10, juce::Justification::centred, false);
            }

            // 10 position numbers: 1..7 in white along thin arc, 1..3 in dark inside silver arc
            static constexpr const char* kSemiNums[7] = { "1", "2", "3", "4", "5", "6", "7" };
            static constexpr const char* kOctNums[3]  = { "1", "2", "3" };
            for (int i = 0; i < 10; ++i)
            {
                const float deg   = -135.0f + static_cast<float>(i) * 30.0f;
                const float rad   = juce::degreesToRadians(deg);
                const float numR  = (i < 7) ? (arcR + 8.5f) : (arcR + 2.0f);
                const float nx    = sx + numR * std::sin(rad);
                const float ny    = sy - numR * std::cos(rad);
                g.setColour(i < 7 ? theme.silkscreen : juce::Colour(0xff14171c));
                g.setFont(juce::Font(juce::FontOptions(i < 7 ? 9.0f : 9.2f).withStyle("Bold")));
                g.drawText(i < 7 ? kSemiNums[i] : kOctNums[i - 7],
                           juce::roundToInt(nx - 6.0f), juce::roundToInt(ny - 6.0f), 12, 12,
                           juce::Justification::centred, false);
            }
        }

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText("SHIFT", 246, 200 + static_cast<int>(yOff), 96, 15, juce::Justification::centred, false);

        // 3-way switch labels: ▼ (left), DETUNE (center below), ▲ (right)
        {
            const float swCy = 231.0f + yOff;
            juce::Path triDown;
            triDown.addTriangle(256.0f, swCy - 3.0f, 265.0f, swCy - 3.0f, 260.5f, swCy + 4.0f);
            g.fillPath(triDown);

            juce::Path triUp;
            triUp.addTriangle(323.0f, swCy + 4.0f, 332.0f, swCy + 4.0f, 327.5f, swCy - 3.0f);
            g.fillPath(triUp);

            g.setFont(juce::Font(juce::FontOptions(8.2f).withStyle("Bold")));
            g.drawText("DETUNE", 268, 241 + static_cast<int>(yOff), 52, 11, juce::Justification::centred, false);
        }

        // Blue central strip: OUTPUT <-, INPUT <-, CTL/EXP <- and Poly Shifter XS-1 logo
        const juce::Colour stripCol(0xffe6eef5);
        g.setColour(stripCol);
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);

        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("INPUT", 304, 321 + static_cast<int>(yOff), 46, 13, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 327.5f + yOff);

        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("CTL/EXP", 292, 339 + static_cast<int>(yOff), 58, 13, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 345.5f + yOff);

        // Central Boss geometric rounded typography: "Poly" / "Shifter" / "XS-1"
        drawBossXS1Typography(g, stripCol, yOff);
    }
    else if (theme.type == PedalVisualType::DM2w)
    {
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("S", 184, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredRight, false);
        g.drawText("C", 238, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredLeft, false);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("REPEAT RATE", 80, 206 + static_cast<int>(yOff), 102, 16, juce::Justification::centred, false);
        g.drawText("INTENSITY", 258, 206 + static_cast<int>(yOff), 102, 16, juce::Justification::centred, false);
        drawThreeReferenceDots(g, { 131.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
        g.drawText("ECHO", 185, 164 + static_cast<int>(yOff), 70, 16, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossDM2wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::RV6)
    {
        // RV-6 widened charcoal-black recessed control plate with crisp white ink
        const juce::Rectangle<float> rvPlate(68.0f, 62.0f + yOff, 304.0f, 224.0f);
        juce::ColourGradient rvPlateGrad(
            juce::Colour(0xff23272e), rvPlate.getX(), rvPlate.getY(),
            juce::Colour(0xff13161b), rvPlate.getX(), rvPlate.getBottom(),
            false);
        g.setGradientFill(rvPlateGrad);
        g.fillRoundedRectangle(rvPlate, 7.0f);

        juce::ColourGradient rvPlateShadow(
            juce::Colour(0x55000000), rvPlate.getX(), rvPlate.getY(),
            juce::Colour(0x00000000), rvPlate.getX(), rvPlate.getY() + 14.0f,
            false);
        g.setGradientFill(rvPlateShadow);
        g.fillRoundedRectangle(rvPlate, 7.0f);

        g.setColour(juce::Colour(0x99000000));
        g.drawRoundedRectangle(rvPlate, 7.0f, 1.2f);
        g.setColour(juce::Colour(0x38ffffff));
        g.drawRoundedRectangle(rvPlate.expanded(0.8f), 7.5f, 0.8f);

        const juce::Colour rvInk = theme.silkscreen;
        g.setColour(rvInk);
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText("CHECK", 180, 65 + static_cast<int>(yOff), 80, 14, juce::Justification::centred, false);

        // 4 inline knob headers above E.LEVEL / TONE / TIME / MODE
        g.setFont(juce::Font(juce::FontOptions(11.2f).withStyle("Bold")));
        g.drawFittedText("E.LEVEL", 76,  117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("TONE",    148, 117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("TIME",    220, 117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("MODE",    292, 117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.88f);

        // Reference dots around E.LEVEL / TONE / TIME knobs
        for (float kx : { 109.0f, 181.0f, 253.0f })
        {
            const float ky = 181.0f + yOff;
            for (float angle : { -2.35619f, 0.0f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.5f;
                const float dy = ky - std::cos(angle) * 35.5f;
                g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
            }
        }

        // 5-position radial tick marks around MODE rotary switch (-135, -67.5, 0, +67.5, +135 deg)
        {
            const float mx = 325.0f;
            const float my = 181.0f + yOff;
            for (int m = 0; m < 5; ++m)
            {
                const float deg = -135.0f + static_cast<float>(m) * 67.5f;
                const float rad = juce::degreesToRadians(deg);
                const float rIn = 33.5f;
                const float rOut = 38.5f;
                g.drawLine(mx + rIn * std::sin(rad), my - rIn * std::cos(rad),
                           mx + rOut * std::sin(rad), my - rOut * std::cos(rad), 1.7f);
            }
        }

        // 5-Mode bottom bezel strip on upper dark panel
        const juce::Rectangle<float> modeStrip(78.0f, 240.0f + yOff, 284.0f, 34.0f);
        g.setColour(juce::Colour(0xff0d1014));
        g.fillRoundedRectangle(modeStrip, 4.5f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawRoundedRectangle(modeStrip, 4.5f, 0.8f);

        static constexpr const char* kRv6ModeShort[5] = { "ROOM", "HALL", "PLATE", "SPRING", "SHIMMER" };
        g.setFont(juce::Font(juce::FontOptions(9.4f).withStyle("Bold")));
        const float cellW = modeStrip.getWidth() / 5.0f;
        for (int m = 0; m < 5; ++m)
        {
            g.setColour(rvInk.withAlpha(0.78f));
            g.drawFittedText(kRv6ModeShort[m],
                             juce::roundToInt(modeStrip.getX() + static_cast<float>(m) * cellW + 1.0f),
                             juce::roundToInt(modeStrip.getY() + 4.0f),
                             juce::roundToInt(cellW - 2.0f),
                             16,
                             juce::Justification::centred,
                             1,
                             0.78f);
        }

        // Titanium central strip (high-contrast dark ink): dual stereo I/O + Reverb / RV-6
        const juce::Colour stripInk(0xff0b0c0f);
        drawStereoDualIoSilkscreen(g, stripInk, juce::Colour(0xff8a939c), yOff);

        drawBossGeometricText(g, "Reverb", 76.0f, 370.0f + yOff, 24.0f, 4.7f, stripInk, juce::Justification::centred, 288.0f);
        drawBossGeometricText(g, "RV-6",   220.0f, 404.0f + yOff, 14.5f, 3.2f, stripInk, juce::Justification::centredRight, 134.0f);
    }
    else if (theme.type == PedalVisualType::DC2w)
    {
        // Upper matte black panel (crisp white ink): numbered boxes [1][2][3][4], bars + MODE SELECTOR, S / SDD-320
        g.setColour(theme.silkscreen);
        constexpr float boxCenters[4] = { 122.0f, 187.0f, 253.0f, 318.0f };
        for (int i = 0; i < 4; ++i)
        {
            const juce::Rectangle<float> numBox(boxCenters[i] - 12.5f, 107.0f + yOff, 25.0f, 25.0f);
            g.drawRoundedRectangle(numBox, 2.2f, 1.8f);
            g.setFont(juce::Font(juce::FontOptions(16.0f).withStyle("Bold")));
            g.drawText(juce::String(i + 1), numBox.toNearestInt(), juce::Justification::centred, false);
        }

        // Flanking white horizontal bars + MODE SELECTOR caption
        g.fillRect(96.0f, 211.0f + yOff, 46.0f, 6.5f);
        g.fillRect(298.0f, 211.0f + yOff, 46.0f, 6.5f);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawFittedText("MODE SELECTOR", 142, 206 + static_cast<int>(yOff), 156, 16, juce::Justification::centred, 1, 0.90f);

        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText("S", 166, 235 + static_cast<int>(yOff), 30, 16, juce::Justification::centredRight, false);
        g.drawText("SDD-320", 242, 235 + static_cast<int>(yOff), 78, 16, juce::Justification::centredLeft, false);

        // Lavender central strip (high-contrast dark black ink): dual stereo I/O + Dimension C DC-2w
        const juce::Colour stripInk(0xff0b0c0f);
        drawStereoDualIoSilkscreen(g, stripInk, juce::Colour(0xffb89df0), yOff);

        drawBossGeometricText(g, "Dimension C", 76.0f, 370.0f + yOff, 23.5f, 4.6f, stripInk, juce::Justification::centred, 288.0f);
        drawBossGeometricText(g, "DC-2w", 220.0f, 403.0f + yOff, 14.5f, 3.2f, stripInk, juce::Justification::centredRight, 134.0f);
    }
    else if (theme.type == PedalVisualType::RT2)
    {
        // Upper matte black panel (crisp white ink): dual concentric labels, MODE I II III, SPEED <-
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("LEVEL", 78,  75 + static_cast<int>(yOff), 44, 13, juce::Justification::centredRight, 1, 0.88f);
        drawConcentricKnobLegendIcon(g, 132.0f, 81.5f + yOff, theme.silkscreen);
        g.drawFittedText("DRIVE", 142, 75 + static_cast<int>(yOff), 46, 13, juce::Justification::centredLeft, 1, 0.88f);

        g.drawFittedText("FAST",  254, 75 + static_cast<int>(yOff), 44, 13, juce::Justification::centredRight, 1, 0.88f);
        drawConcentricKnobLegendIcon(g, 308.0f, 81.5f + yOff, theme.silkscreen);
        g.drawFittedText("SLOW",  318, 75 + static_cast<int>(yOff), 46, 13, juce::Justification::centredLeft, 1, 0.88f);

        // Min/max reference dots below each outer concentric ring
        for (float kx : { 132.0f, 308.0f })
        {
            const float ky = 146.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 51.0f;
                const float dy = ky - std::cos(angle) * 51.0f;
                g.fillEllipse(dx - 2.6f, dy - 2.6f, 5.2f, 5.2f);
            }
        }

        // Lower-left MODE switch + Roman numerals I II III
        g.setFont(juce::Font(juce::FontOptions(10.8f).withStyle("Bold")));
        g.drawText("MODE", 96, 205 + static_cast<int>(yOff), 72, 14, juce::Justification::centred, false);
        g.setFont(juce::Font(juce::FontOptions("Times New Roman", 12.5f, juce::Font::bold)));
        g.drawText("I",   105, 244 + static_cast<int>(yOff), 18, 13, juce::Justification::centred, false);
        g.drawText("II",  123, 244 + static_cast<int>(yOff), 18, 13, juce::Justification::centred, false);
        g.drawText("III", 141, 244 + static_cast<int>(yOff), 18, 13, juce::Justification::centred, false);

        // Lower-right SPEED <- jack indicator below interactive Speed button
        g.setFont(juce::Font(juce::FontOptions(12.8f).withStyle("Bold")));
        g.drawFittedText("SPEED", 258, 252 + static_cast<int>(yOff), 64, 15, juce::Justification::centredRight, 1, 0.90f);
        drawRoundedLeftArrow(g, 326.0f, 346.0f, 259.5f + yOff);

        // Champagne central strip (high-contrast dark black ink): dual stereo I/O + staggered Rotary Ensemble RT-2
        const juce::Colour stripInk(0xff0b0c0f);
        drawStereoDualIoSilkscreen(g, stripInk, juce::Colour(0xffd2c9b4), yOff);

        drawBossGeometricText(g, "Rotary",   82.0f,  366.0f + yOff, 20.5f, 4.5f, stripInk);
        drawBossGeometricText(g, "Ensemble", 156.0f, 389.0f + yOff, 20.5f, 4.5f, stripInk);
        drawBossGeometricText(g, "RT-2",     220.0f, 414.0f + yOff, 14.0f, 3.2f, stripInk, juce::Justification::centredRight, 136.0f);

        g.setColour(stripInk);
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawFittedText("SLOW/FAST: HOLD", 76, 413 + static_cast<int>(yOff), 144, 15, juce::Justification::centredLeft, 1, 0.90f);
    }
    else if (theme.type == PedalVisualType::MO2)
    {
        // Full-width brushed champagne-silver metal faceplate (matching Photo 1)
        const juce::Rectangle<float> metalPlate(68.0f, 62.0f + yOff, 304.0f, 220.0f);
        {
            juce::ColourGradient plateGrad(
                juce::Colour(0xffdfdbd4), metalPlate.getX(), metalPlate.getY(),
                juce::Colour(0xffc0bab0), metalPlate.getX(), metalPlate.getBottom(),
                false);
            plateGrad.addColour(0.45, juce::Colour(0xffd2cdc5));
            g.setGradientFill(plateGrad);
            g.fillRoundedRectangle(metalPlate, 9.0f);

            juce::Graphics::ScopedSaveState ss(g);
            juce::Path plateClip;
            plateClip.addRoundedRectangle(metalPlate, 9.0f);
            g.reduceClipRegion(plateClip);
            for (int py = juce::roundToInt(metalPlate.getY()); py < juce::roundToInt(metalPlate.getBottom()); py += 2)
            {
                g.setColour((py % 4 == 0) ? juce::Colour(0x0affffff) : juce::Colour(0x08000000));
                g.drawHorizontalLine(py, metalPlate.getX(), metalPlate.getRight());
            }

            // Inner specular top edge & recessed border
            g.setColour(juce::Colour(0x45ffffff));
            g.drawRoundedRectangle(metalPlate.reduced(1.0f), 8.5f, 1.0f);
        }
        g.setColour(juce::Colour(0x9908121d));
        g.drawRoundedRectangle(metalPlate, 9.0f, 1.3f);

        // Redraw crisp CHECK label on top of metal faceplate
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("CHECK", 180, 66 + static_cast<int>(yOff), 80, 15, juce::Justification::centred, false);

        // Knob labels above the 4 edge-to-edge 68x68 champagne-cap knobs (centers 110, 183, 256, 329)
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawFittedText("BALANCE", 74,  120 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("TONE",    147, 120 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.90f);
        g.drawFittedText("DETUNE",  220, 120 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("MODE",    293, 102 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.90f);

        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("1", 300, 128 + static_cast<int>(yOff), 16, 13, juce::Justification::centred, false);
        g.drawText("2", 322, 121 + static_cast<int>(yOff), 16, 13, juce::Justification::centred, false);
        g.drawText("3", 344, 128 + static_cast<int>(yOff), 16, 13, juce::Justification::centred, false);

        // Min/max dots below BALANCE, TONE, DETUNE (centered around cx=110, 183, 256, cy=180)
        for (float kx : { 110.0f, 183.0f, 256.0f })
        {
            const float ky = 180.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 38.0f;
                const float dy = ky - std::cos(angle) * 38.0f;
                g.fillEllipse(dx - 2.8f, dy - 2.8f, 5.6f, 5.6f);
            }
        }
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("DIR", 72,  217 + static_cast<int>(yOff), 34, 15, juce::Justification::centred, false);
        g.drawText("EFX", 116, 217 + static_cast<int>(yOff), 34, 15, juce::Justification::centred, false);

        // Bright sky-steel blue central strip: OUTPUT [B] / OUTPUT [A] (MONO) / INPUT
        const juce::Colour badgeText(0xff6fb2d8);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(14.5f).withStyle("Bold")));

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 325.5f + yOff);
        g.drawFittedText("OUTPUT", 81, 317 + static_cast<int>(yOff), 61, 17, juce::Justification::centredLeft, 1, 0.90f);
        drawIoBadgeBox(g, { 144.0f, 317.0f + yOff, 19.0f, 17.0f }, "B", theme.silkscreen, badgeText);

        g.setColour(theme.silkscreen);
        g.drawFittedText("INPUT", 278, 317 + static_cast<int>(yOff), 62, 17, juce::Justification::centredRight, 1, 0.90f);
        drawRoundedLeftArrow(g, 346.0f, 364.0f, 325.5f + yOff);

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText("OUTPUT", 81, 340 + static_cast<int>(yOff), 61, 17, juce::Justification::centredLeft, 1, 0.90f);
        drawIoBadgeBox(g, { 144.0f, 340.0f + yOff, 19.0f, 17.0f }, "A", theme.silkscreen, badgeText);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("(MONO)", 166, 343 + static_cast<int>(yOff), 58, 14, juce::Justification::centredLeft, false);

        // Bolder staggered Multi Overtone MO-2 logo
        drawBossGeometricText(g, "Multi",    78.0f,  363.0f + yOff, 22.5f, 4.7f, theme.silkscreen);
        drawBossGeometricText(g, "Overtone", 122.0f, 388.0f + yOff, 22.5f, 4.7f, theme.silkscreen);
        drawBossGeometricText(g, "MO-2",     220.0f, 413.0f + yOff, 15.0f, 3.3f, theme.silkscreen, juce::Justification::centredRight, 136.0f);
    }
    else if (theme.type == PedalVisualType::AC2)
    {
        // AC-2 Acoustic Simulator: black recessed control plate
        const juce::Rectangle<float> acPlate(68.0f, 62.0f + yOff, 304.0f, 224.0f);
        g.setColour(juce::Colour(0xff14161a));
        g.fillRoundedRectangle(acPlate, 7.0f);
        g.setColour(juce::Colour(0x88000000));
        g.drawRoundedRectangle(acPlate, 7.0f, 1.2f);
        g.setColour(juce::Colour(0x38ffffff));
        g.drawRoundedRectangle(acPlate.expanded(0.8f), 7.5f, 0.8f);

        const juce::Colour acPlateInk(0xfff4f7fb);
        const juce::Colour acInk = theme.silkscreen;
        g.setColour(acPlateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 180, 62 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, false);

        // 4 inline knob headers above LEVEL / BODY / TOP / MODE
        g.setFont(juce::Font(juce::FontOptions(11.8f).withStyle("Bold")));
        g.drawFittedText("LEVEL", 76,  117 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.90f);
        g.drawFittedText("BODY",  148, 117 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.90f);
        g.drawFittedText("TOP",   220, 117 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.90f);
        g.drawFittedText("MODE",  292, 102 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.90f);

        // 4 MODE radial tick labels around MODE rotary switch (STANDARD, JUMBO, ENHANCE, PIEZO)
        {
            const float mx = 325.0f;
            const float my = 181.0f + yOff;
            for (int m = 0; m < 4; ++m)
            {
                const float deg  = -120.0f + static_cast<float>(m) * 80.0f;
                const float rad  = juce::degreesToRadians(deg);
                const float rIn  = 33.5f;
                const float rOut = 38.5f;
                g.drawLine(mx + rIn * std::sin(rad), my - rIn * std::cos(rad),
                           mx + rOut * std::sin(rad), my - rOut * std::cos(rad), 1.8f);
            }
            g.setFont(juce::Font(juce::FontOptions(7.6f).withStyle("Bold")));
            g.drawText("STANDARD", 274, 218 + static_cast<int>(yOff), 48, 11, juce::Justification::centredLeft, false);
            g.drawText("JUMBO",    274, 130 + static_cast<int>(yOff), 42, 11, juce::Justification::centredLeft, false);
            g.drawText("ENHANCE",  322, 130 + static_cast<int>(yOff), 46, 11, juce::Justification::centredRight, false);
            g.drawText("PIEZO",    326, 218 + static_cast<int>(yOff), 42, 11, juce::Justification::centredRight, false);
        }

        // Reference dots around LEVEL / TOP / BODY knobs
        for (float kx : { 109.0f, 181.0f, 253.0f })
        {
            const float ky = 181.0f + yOff;
            for (float angle : { -2.35619f, 0.0f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.5f;
                const float dy = ky - std::cos(angle) * 35.5f;
                g.fillEllipse(dx - 2.2f, dy - 2.2f, 4.4f, 4.4f);
            }
        }

        // Central amber step strip: <- E.G. OUT / <- OUTPUT (left), INPUT <- (right), Acoustic Simulator / AC-2
        g.setColour(acInk);
        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 62.0f, 78.0f, 325.0f + yOff);
        g.drawFittedText("E.G. OUT", 82, 317 + static_cast<int>(yOff), 82, 16, juce::Justification::centredLeft, 1, 0.88f);

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText("OUTPUT", 82, 340 + static_cast<int>(yOff), 82, 16, juce::Justification::centredLeft, 1, 0.88f);

        g.drawFittedText("INPUT", 282, 326 + static_cast<int>(yOff), 60, 16, juce::Justification::centredRight, 1, 0.90f);
        drawRoundedLeftArrow(g, 348.0f, 364.0f, 334.0f + yOff);

        drawBossGeometricText(g, "Acoustic",  78.0f,  363.0f + yOff, 22.0f, 4.5f, acInk);
        drawBossGeometricText(g, "Simulator", 114.0f, 388.0f + yOff, 22.0f, 4.5f, acInk);
        drawBossGeometricText(g, "AC-2",      220.0f, 413.0f + yOff, 15.0f, 3.3f, acInk, juce::Justification::centredRight, 136.0f);
    }
    else if (theme.type == PedalVisualType::BC1X)
    {
        // X-Series brushed metallic chrome/silver control plate (4 knobs + 12-LED Gain Reduction meter)
        const juce::Rectangle<float> chromePlate(64.0f, 62.0f + yOff, 312.0f, 212.0f);
        juce::ColourGradient chromeGrad(
            juce::Colour(0xffced4dc), chromePlate.getX(), chromePlate.getY(),
            juce::Colour(0xff8e96a0), chromePlate.getRight(), chromePlate.getBottom(),
            false);
        chromeGrad.addColour(0.35, juce::Colour(0xffacb4be));
        chromeGrad.addColour(0.65, juce::Colour(0xffc6ccd5));
        g.setGradientFill(chromeGrad);
        g.fillRoundedRectangle(chromePlate, 10.0f);
        g.setColour(juce::Colour(0x990b2416));
        g.drawRoundedRectangle(chromePlate, 10.0f, 1.4f);

        const juce::Colour plateInk(0xff101418);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawFittedText("LEVEL",     66,  102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);
        g.drawFittedText("RELEASE",   143, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);
        g.drawFittedText("RATIO",     220, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);
        g.drawFittedText("THRESHOLD", 295, 102 + static_cast<int>(yOff), 74, 14, juce::Justification::centred, 1, 0.82f);

        for (float kx : { 101.0f, 178.0f, 255.0f, 332.0f })
        {
            const float ky = 154.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.0f;
                const float dy = ky - std::cos(angle) * 35.0f;
                g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
            }
        }

        // Gain Reduction LED pill bezel (-40 to -1 dB)
        const juce::Rectangle<float> meterBezel(112.0f, 222.0f + yOff, 216.0f, 22.0f);
        g.setColour(juce::Colour(0xff0d1015));
        g.fillRoundedRectangle(meterBezel, 11.0f);
        g.setColour(juce::Colour(0x99ffffff));
        g.drawRoundedRectangle(meterBezel, 11.0f, 1.0f);

        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(8.8f).withStyle("Bold")));
        g.drawText("-40",   112, 209 + static_cast<int>(yOff), 28, 11, juce::Justification::centred, false);
        g.drawText("-30",   150, 209 + static_cast<int>(yOff), 28, 11, juce::Justification::centred, false);
        g.drawText("-15",   216, 209 + static_cast<int>(yOff), 28, 11, juce::Justification::centred, false);
        g.drawText("-6",    254, 209 + static_cast<int>(yOff), 24, 11, juce::Justification::centred, false);
        g.drawText("-1 dB", 286, 209 + static_cast<int>(yOff), 38, 11, juce::Justification::centred, false);
        g.setFont(juce::Font(juce::FontOptions(9.2f).withStyle("Bold")));
        g.drawText("GAIN REDUCTION", 112, 248 + static_cast<int>(yOff), 216, 13, juce::Justification::centred, false);

        // Lower emerald body silkscreen (no Waza badge, no pill in step)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Bass Comp", 78.0f,  366.0f + yOff, 23.0f, 4.4f, theme.silkscreen);
        drawBossGeometricText(g, "BC-1X",     220.0f, 405.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }
    else if (theme.type == PedalVisualType::NS1X)
    {
        // NS-1X Noise Suppressor: pearl-white chassis + brushed silver plate (4 knobs + LED reduction bar + IN/4CM key toggle)
        const juce::Rectangle<float> chromePlate(64.0f, 62.0f + yOff, 312.0f, 212.0f);
        juce::ColourGradient chromeGrad(
            juce::Colour(0xffd8dce2), chromePlate.getX(), chromePlate.getY(),
            juce::Colour(0xff9aa1ab), chromePlate.getRight(), chromePlate.getBottom(),
            false);
        chromeGrad.addColour(0.35, juce::Colour(0xffb6bcc5));
        chromeGrad.addColour(0.65, juce::Colour(0xffcdd2d9));
        g.setGradientFill(chromeGrad);
        g.fillRoundedRectangle(chromePlate, 10.0f);
        g.setColour(juce::Colour(0x99262a30));
        g.drawRoundedRectangle(chromePlate, 10.0f, 1.4f);

        const juce::Colour plateInk(0xff101418);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, false);

        // 4 knobs: DAMP, THRESHOLD, DECAY, MODE (MODE label below 4th knob)
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawFittedText("DAMP",      66,  102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);
        g.drawFittedText("THRESHOLD", 139, 102 + static_cast<int>(yOff), 78, 14, juce::Justification::centred, 1, 0.80f);
        g.drawFittedText("DECAY",     220, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);

        for (float kx : { 101.0f, 178.0f, 255.0f })
        {
            const float ky = 154.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.0f;
                const float dy = ky - std::cos(angle) * 35.0f;
                g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
            }
        }

        // MODE stair-step labels above 4th knob (GATE, REDUCTION, MUTE) + MODE below
        {
            const float mx = 332.0f;
            const float my = 154.0f + yOff;
            g.setFont(juce::Font(juce::FontOptions(7.6f).withStyle("Bold")));
            g.drawText("REDUCTION", 300, 86 + static_cast<int>(yOff), 64, 10, juce::Justification::centred, false);
            g.drawText("GATE",      284, 102 + static_cast<int>(yOff), 34, 10, juce::Justification::centredLeft, false);
            g.drawText("MUTE",      344, 102 + static_cast<int>(yOff), 30, 10, juce::Justification::centredRight, false);

            // Thin stair-step pointer lines to 3 positions
            g.drawLine(mx, 97.0f + yOff, mx, my - 35.0f, 1.0f);
            g.drawLine(298.0f, 113.0f + yOff, mx - 25.0f, my - 24.0f, 1.0f);
            g.drawLine(362.0f, 113.0f + yOff, mx + 25.0f, my - 24.0f, 1.0f);

            g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
            g.drawFittedText("MODE", 297, 198 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);
        }

        // REDUCTION 11-LED bar centered under first 3 knobs
        const juce::Rectangle<float> meterBezel(80.0f, 222.0f + yOff, 196.0f, 22.0f);
        g.setColour(juce::Colour(0xff0d1015));
        g.fillRoundedRectangle(meterBezel, 11.0f);
        g.setColour(juce::Colour(0x99ffffff));
        g.drawRoundedRectangle(meterBezel, 11.0f, 1.0f);

        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("REDUCTION", 80, 247 + static_cast<int>(yOff), 196, 12, juce::Justification::centred, false);

        // Dual side jacks: left <- SEND (top) & <- OUTPUT (bottom); right RETURN <- (top) & INPUT <- (bottom)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 323.0f + yOff);
        g.drawText("SEND", 87, 316 + static_cast<int>(yOff), 58, 14, juce::Justification::centredLeft, false);
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 344.0f + yOff);
        g.drawText("OUTPUT", 87, 337 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);

        g.drawText("RETURN", 290, 316 + static_cast<int>(yOff), 58, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 323.0f + yOff);
        g.drawText("INPUT", 296, 337 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 344.0f + yOff);

        drawBossGeometricText(g, "Noise",      78.0f,  362.0f + yOff, 21.0f, 4.1f, theme.silkscreen);
        drawBossGeometricText(g, "Suppressor", 112.0f, 386.0f + yOff, 21.0f, 4.1f, theme.silkscreen);
        drawBossGeometricText(g, "NS-1X",      220.0f, 412.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }
    else if (theme.type == PedalVisualType::BB1X)
    {
        // X-Series brushed metallic chrome/silver control plate (4 knobs: LEVEL, BLEND, LOW/HIGH concentric, DRIVE)
        const juce::Rectangle<float> chromePlate(64.0f, 62.0f + yOff, 312.0f, 212.0f);
        juce::ColourGradient chromeGrad(
            juce::Colour(0xffd2d8e0), chromePlate.getX(), chromePlate.getY(),
            juce::Colour(0xff8c949e), chromePlate.getRight(), chromePlate.getBottom(),
            false);
        chromeGrad.addColour(0.35, juce::Colour(0xffaeb6c0));
        chromeGrad.addColour(0.65, juce::Colour(0xffc8ced7));
        g.setGradientFill(chromeGrad);
        g.fillRoundedRectangle(chromePlate, 10.0f);
        g.setColour(juce::Colour(0xaa0b0d11));
        g.drawRoundedRectangle(chromePlate, 10.0f, 1.4f);
        // Subtle 1X blue accent stripe inside chrome plate
        g.setColour(juce::Colour(0x882c7be5));
        g.fillRoundedRectangle(chromePlate.getX() + 14.0f, chromePlate.getBottom() - 6.0f,
                               chromePlate.getWidth() - 28.0f, 2.2f, 1.1f);

        const juce::Colour plateInk(0xff101318);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, false);

        // 1st knob concentric LEVEL/BLEND, followed by LOW, HIGH, DRIVE
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("LEVEL", 60,  102 + static_cast<int>(yOff), 36, 14, juce::Justification::centredRight, 1, 0.85f);
        drawConcentricKnobLegendIcon(g, 101.0f, 109.0f + yOff, plateInk);
        g.drawFittedText("BLEND", 107, 102 + static_cast<int>(yOff), 38, 14, juce::Justification::centredLeft, 1, 0.85f);
        g.drawFittedText("LOW",   143, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("HIGH",  220, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("DRIVE", 297, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.88f);

        for (float kx : { 101.0f, 178.0f, 255.0f, 332.0f })
        {
            const float ky = 154.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.5f;
                const float dy = ky - std::cos(angle) * 35.5f;
                g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
            }
        }

        // Lower graphite/black body silkscreen (no Waza badge, no pill in step)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 325.0f + yOff);
        g.drawFittedText("LINE OUT", 87, 317 + static_cast<int>(yOff), 74, 15, juce::Justification::centredLeft, 1, 0.88f);
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 346.0f + yOff);
        g.drawFittedText("OUTPUT", 87, 338 + static_cast<int>(yOff), 64, 15, juce::Justification::centredLeft, 1, 0.88f);

        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Bass Driver", 78.0f,  366.0f + yOff, 22.5f, 4.4f, theme.silkscreen);
        drawBossGeometricText(g, "BB-1X",       220.0f, 405.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }
    else if (theme.type == PedalVisualType::OC2)
    {
        // OC-2 Octave: classic metallic brown chassis with 3 knobs (OCT 2, OCT 1, DIRECT LEVEL)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 180, 64 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawFittedText("OCT 2",  72,  56 + static_cast<int>(yOff), 96, 14, juce::Justification::centred, 1, 0.90f);
        g.drawFittedText("OCT 1",  272, 56 + static_cast<int>(yOff), 96, 14, juce::Justification::centred, 1, 0.90f);
        g.drawFittedText("DIRECT LEVEL", 160, 144 + static_cast<int>(yOff), 120, 14, juce::Justification::centred, 1, 0.85f);

        drawThreeReferenceDots(g, { 120.0f, 142.0f + yOff }, 48.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 320.0f, 142.0f + yOff }, 48.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 220.0f, 225.0f + yOff }, 42.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Octave", 82.0f,  366.0f + yOff, 24.0f, 4.6f, theme.silkscreen);
        drawBossGeometricText(g, "OC-2",   220.0f, 405.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }
    else if (theme.type == PedalVisualType::GEB7)
    {
        // GEB-7 Bass Equalizer: light metallic grey chassis with recessed matte-black fader panel
        const juce::Rectangle<float> eqPlate(70.0f, 64.0f + yOff, 300.0f, 222.0f);
        g.setColour(juce::Colour(0xff111317));
        g.fillRoundedRectangle(eqPlate, 6.0f);
        g.setColour(juce::Colour(0x88000000));
        g.drawRoundedRectangle(eqPlate, 6.0f, 1.4f);

        g.setColour(juce::Colour(0xfff0f4fa));
        g.setFont(juce::Font(juce::FontOptions(8.4f).withStyle("Bold")));
        g.drawText("+15", 73, 106 + static_cast<int>(yOff), 22, 11, juce::Justification::centredLeft, false);
        g.drawText("0",   73, 187 + static_cast<int>(yOff), 22, 11, juce::Justification::centredLeft, false);
        g.drawText("-15", 73, 266 + static_cast<int>(yOff), 22, 11, juce::Justification::centredLeft, false);

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Bass",      78.0f,  362.0f + yOff, 21.0f, 4.1f, theme.silkscreen);
        g.setColour(theme.silkscreen.withAlpha(0.82f));
        for (int lineIdx = 0; lineIdx < 4; ++lineIdx)
        {
            const float ly = 365.0f + yOff + static_cast<float>(lineIdx) * 4.8f;
            g.fillRect(158.0f, ly, 198.0f, 1.6f);
        }
        drawBossGeometricText(g, "Equalizer", 112.0f, 386.0f + yOff, 21.0f, 4.1f, theme.silkscreen);
        drawBossGeometricText(g, "GEB-7",     220.0f, 412.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }
    else if (theme.type == PedalVisualType::GE7)
    {
        // GE-7 Equalizer: taupe-grey chassis with recessed matte-black fader panel
        const juce::Rectangle<float> eqPlate(70.0f, 64.0f + yOff, 300.0f, 222.0f);
        g.setColour(juce::Colour(0xff14161a));
        g.fillRoundedRectangle(eqPlate, 6.0f);
        g.setColour(juce::Colour(0x88000000));
        g.drawRoundedRectangle(eqPlate, 6.0f, 1.4f);

        g.setColour(juce::Colour(0xfff0f4fa));
        g.setFont(juce::Font(juce::FontOptions(8.4f).withStyle("Bold")));
        g.drawText("+15", 73, 106 + static_cast<int>(yOff), 22, 11, juce::Justification::centredLeft, false);
        g.drawText("0",   73, 187 + static_cast<int>(yOff), 22, 11, juce::Justification::centredLeft, false);
        g.drawText("-15", 73, 266 + static_cast<int>(yOff), 22, 11, juce::Justification::centredLeft, false);

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawText("OUTPUT", 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, false);
        g.drawText("INPUT", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Equalizer", 78.0f,  368.0f + yOff, 23.0f, 4.4f, theme.silkscreen, juce::Justification::centred, 284.0f);
        drawBossGeometricText(g, "GE-7",      220.0f, 405.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }
    else if (theme.type == PedalVisualType::CEB3)
    {
        // CEB-3 Bass Chorus: slate-blue chassis with 4 silver-cap knobs (E.LEVEL, LOW FILTER, RATE, DEPTH)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("CHECK", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
        g.drawFittedText("E.LEVEL",    66,  112 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.85f);
        g.drawFittedText("LOW FILTER", 141, 112 + static_cast<int>(yOff), 74, 14, juce::Justification::centred, 1, 0.80f);
        g.drawFittedText("RATE",       220, 112 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.88f);
        g.drawFittedText("DEPTH",      297, 112 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.88f);

        for (float kx : { 101.0f, 178.0f, 255.0f, 332.0f })
        {
            const float ky = 176.0f + yOff;
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 35.5f;
                const float dy = ky - std::cos(angle) * 35.5f;
                g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
            }
        }
        g.setFont(juce::Font(juce::FontOptions(7.6f).withStyle("Bold")));
        g.drawText("CUT",  140, 212 + static_cast<int>(yOff), 32, 10, juce::Justification::centredLeft, false);
        g.drawText("FLAT", 184, 212 + static_cast<int>(yOff), 34, 10, juce::Justification::centredRight, false);

        const juce::Colour badgeText(0xff4a6982);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 62.0f, 78.0f, 325.5f + yOff);
        g.drawFittedText("OUTPUT", 81, 317 + static_cast<int>(yOff), 58, 17, juce::Justification::centredLeft, 1, 0.90f);
        drawIoBadgeBox(g, { 140.0f, 317.0f + yOff, 18.0f, 17.0f }, "B", theme.silkscreen, badgeText);

        g.setColour(theme.silkscreen);
        g.drawFittedText("INPUT", 278, 325 + static_cast<int>(yOff), 62, 17, juce::Justification::centredRight, 1, 0.90f);
        drawRoundedLeftArrow(g, 346.0f, 364.0f, 333.5f + yOff);

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText("OUTPUT", 81, 340 + static_cast<int>(yOff), 58, 17, juce::Justification::centredLeft, 1, 0.90f);
        drawIoBadgeBox(g, { 140.0f, 340.0f + yOff, 18.0f, 17.0f }, "A", theme.silkscreen, badgeText);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("(MONO)", 161, 343 + static_cast<int>(yOff), 56, 13, juce::Justification::centredLeft, false);

        drawBossGeometricText(g, "Bass",   78.0f,  362.0f + yOff, 21.0f, 4.1f, theme.silkscreen);
        g.setColour(theme.silkscreen.withAlpha(0.82f));
        for (int lineIdx = 0; lineIdx < 4; ++lineIdx)
        {
            const float ly = 365.0f + yOff + static_cast<float>(lineIdx) * 4.8f;
            g.fillRect(158.0f, ly, 198.0f, 1.6f);
        }
        drawBossGeometricText(g, "Chorus", 112.0f, 386.0f + yOff, 21.0f, 4.1f, theme.silkscreen);
        drawBossGeometricText(g, "CEB-3",  220.0f, 412.0f + yOff, 17.5f, 3.5f, theme.silkscreen, juce::Justification::centredRight, 138.0f);
    }

    return img;
}

void drawCheckLed(juce::Graphics& g,
                  float cx,
                  float cy,
                  bool isBypassed,
                  bool /*compactNoBlackRing*/ = true,
                  juce::Colour activeLedColour = juce::Colour(0xffff3a2f))
{
    const float ledR = 5.2f;
    const auto ledBounds = juce::Rectangle<float>(cx - ledR, cy - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour(juce::Colour(0x44000000));
    g.fillEllipse(ledBounds.expanded(0.9f));

    if (!isBypassed)
    {
        juce::ColourGradient glow(
            activeLedColour.withAlpha(0.86f), cx, cy,
            activeLedColour.withAlpha(0.0f), cx, cy + 22.0f,
            true);
        g.setGradientFill(glow);
        g.fillEllipse(ledBounds.expanded(15.0f));

        juce::ColourGradient lens(
            activeLedColour.interpolatedWith(juce::Colours::white, 0.55f), cx - 2.0f, cy - 2.0f,
            activeLedColour.darker(0.32f), cx + 3.0f, cy + 3.0f,
            false);
        g.setGradientFill(lens);
        g.fillEllipse(ledBounds);

        g.setColour(juce::Colour(0xddffffff));
        g.fillEllipse(cx - 3.0f, cy - 3.2f, 2.8f, 2.0f);
    }
    else
    {
        const bool isGreenDominant = activeLedColour.getGreen() > activeLedColour.getRed();
        g.setColour(juce::Colour(isGreenDominant ? 0xff1d2620 : 0xff2c1414));
        g.fillEllipse(ledBounds);
        g.setColour(juce::Colour(0x22ffffff));
        g.fillEllipse(cx - 3.0f, cy - 3.2f, 2.2f, 1.6f);
    }

    g.setColour(juce::Colour(0x99000000));
    g.drawEllipse(ledBounds, 1.0f);
}

void drawReadoutPill(juce::Graphics& g, float cx, float y, const juce::String& text, juce::Colour borderCol)
{
    if (text.isEmpty())
        return;

    const juce::Rectangle<float> pillRect(cx - 64.0f, y, 128.0f, 17.0f);
    g.setColour(juce::Colour(0xd9061224));
    g.fillRoundedRectangle(pillRect, 8.5f);
    g.setColour(borderCol.withAlpha(0.55f));
    g.drawRoundedRectangle(pillRect, 8.5f, 1.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawText(text, pillRect.toNearestInt(), juce::Justification::centred, false);
}

} // namespace

BossBD2AudioProcessorEditor::BossBD2AudioProcessorEditor(BossBD2SimAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      geb7SliderBank(p.getAPVTS(),
                     { "geb7_b50", "geb7_b120", "geb7_b400", "geb7_b500", "geb7_b800", "geb7_b4500", "geb7_b10000", "geb7_level" },
                     { "50", "120", "400", "500", "800", "4.5k", "10k", "Level" },
                     true),
      ge7SliderBank(p.getAPVTS(),
                    { "ge7_b100", "ge7_b200", "ge7_b400", "ge7_b800", "ge7_b1600", "ge7_b3200", "ge7_b6400", "ge7_level" },
                    { "100", "200", "400", "800", "1.6k", "3.2k", "6.4k", "Level" },
                    false),
      ampCabPanel(p, lookAndFeel)
{
    setLookAndFeel(&lookAndFeel);

    // --- Top Header: Row 1 (36 px) ---
    styleUtilityButton(routeChainBtn, juce::Colour(0xff2c6f4a), juce::Colours::white);
    styleUtilityButton(ampViewBtn, juce::Colour(0xff262b33), juce::Colour(0xffd5dbe3));
    styleUtilityButton(pedalPrevBtn);
    styleUtilityButton(pedalSelectBtn, juce::Colour(0xff22262e), juce::Colour(0xffe4e9f0));
    pedalSelectBtn.getProperties().set("dropdownArrow", true);
    styleUtilityButton(pedalNextBtn);
    styleUtilityButton(topBypassBtn);
    styleUtilityButton(oversamplingBtn);
    styleUtilityButton(libraryToggleBtn, juce::Colour(0xff1e3754), juce::Colour(0xffd2e8ff));

    auto setRouting = [this](int modeIdx)
    {
        ampViewOpen = false;
        if (modeIdx != static_cast<int>(BossBD2Sim::PedalRoute::AllChain) && libraryOpen)
            setLibraryDrawerOpen(false);
        if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
    };

    routeChainBtn.onClick = [setRouting]
    {
        setRouting(static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    };

    ampViewBtn.onClick = [this]
    {
        if (libraryOpen)
            setLibraryDrawerOpen(false);
        ampViewOpen = !ampViewOpen;
        if (ampViewOpen && lastRoutingMode != static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
                param->setValueNotifyingHost(param->convertTo0to1(
                    static_cast<float>(static_cast<int>(BossBD2Sim::PedalRoute::AllChain))));
        }
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
    };

    pedalPrevBtn.onClick = [this, setRouting]
    {
        constexpr int n = static_cast<int>(BossBD2Sim::PedalRoute::NumPedals);
        if (lastRoutingMode >= n)
            setRouting(n - 1);
        else
            setRouting((juce::jlimit(0, n - 1, lastRoutingMode) + n - 1) % n);
    };

    pedalNextBtn.onClick = [this, setRouting]
    {
        constexpr int n = static_cast<int>(BossBD2Sim::PedalRoute::NumPedals);
        if (lastRoutingMode >= n)
            setRouting(0);
        else
            setRouting((juce::jlimit(0, n - 1, lastRoutingMode) + 1) % n);
    };

    pedalSelectBtn.onClick = [this] { showPedalSelectorMenu(); };

    libraryToggleBtn.onClick = [this]
    {
        ampViewOpen = false;
        if (lastRoutingMode != static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(BossBD2Sim::PedalRoute::AllChain))));
            setLibraryDrawerOpen(true, -1, false);
        }
        else
        {
            setLibraryDrawerOpen(!libraryOpen, -1, false);
        }
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
    };

    topBypassBtn.onClick = [this]
    {
        static constexpr const char* kBypassParamIds[static_cast<int>(BossBD2Sim::PedalRoute::NumPedals)] = {
            "tu3wBypass", "xs1_bypass", "cp1xBypass", "mo2_bypass", "bp1wBypass",
            "bypass", "px1_bypass", "ce2wBypass", "dc2w_bypass", "rt2_bypass", "dm2wBypass", "rv6_bypass", "ac2_bypass",
            "bc1x_bypass", "bb1x_bypass", "oc2_bypass", "geb7_bypass", "ceb3_bypass", "ns1x_bypass", "ge7_bypass"
        };
        const int r = juce::jlimit(0, static_cast<int>(BossBD2Sim::PedalRoute::NumPedals) - 1, lastRoutingMode);
        if (auto* param = audioProcessor.getAPVTS().getParameter(kBypassParamIds[r]))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };

    oversamplingBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("oversamplingMode"))
        {
            const int cur  = juce::roundToInt(param->convertFrom0to1(param->getValue()));
            const int next = (cur + 2) % 3;
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
        }
    };

    styleUtilityButton(navPrevPedalBtn, juce::Colour(0x881b2028), juce::Colour(0xffd0dce8));
    styleUtilityButton(navNextPedalBtn, juce::Colour(0x881b2028), juce::Colour(0xffd0dce8));
    navPrevPedalBtn.onClick = [this, setRouting]
    {
        constexpr int n = static_cast<int>(BossBD2Sim::PedalRoute::NumPedals);
        const int cur   = juce::jlimit(0, n - 1, lastRoutingMode);
        setRouting((cur + n - 1) % n);
    };
    navNextPedalBtn.onClick = [this, setRouting]
    {
        constexpr int n = static_cast<int>(BossBD2Sim::PedalRoute::NumPedals);
        const int cur   = juce::jlimit(0, n - 1, lastRoutingMode);
        setRouting((cur + 1) % n);
    };
    addChildComponent(navPrevPedalBtn);
    addChildComponent(navNextPedalBtn);

    muteLoopbackBtn.setClickingTogglesState(false);
    muteLoopbackBtn.onClick = [this]
    {
        if (BossBD2Sim::StandaloneMuteBridge::isAvailable())
        {
            const bool currentlyMuted = BossBD2Sim::StandaloneMuteBridge::getMuted();
            BossBD2Sim::StandaloneMuteBridge::setMuted(!currentlyMuted);
            updateMuteLoopbackButton(true);
        }
    };

    addAndMakeVisible(routeChainBtn);
    addAndMakeVisible(ampViewBtn);
    addAndMakeVisible(pedalPrevBtn);
    addAndMakeVisible(pedalSelectBtn);
    addAndMakeVisible(pedalNextBtn);
    addAndMakeVisible(topBypassBtn);
    addAndMakeVisible(oversamplingBtn);
    addAndMakeVisible(libraryToggleBtn);
    addChildComponent(muteLoopbackBtn);
    muteLoopbackBtn.setVisible(BossBD2Sim::StandaloneMuteBridge::isAvailable());
    updateMuteLoopbackButton(true);

    // Modular 2x4 board slot overlays & collapsible Library overlay
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        auto emptyCard = std::make_unique<BossBD2Sim::UI::EmptySlotCard>(s);
        emptyCard->onClicked = [this](int slotIdx)
        {
            setLibraryDrawerOpen(true, slotIdx, true);
        };
        addChildComponent(*emptyCard);
        emptySlotCards[static_cast<std::size_t>(s)] = std::move(emptyCard);

        auto hoverBar = std::make_unique<BossBD2Sim::UI::SlotHoverBar>(s);
        hoverBar->onSolo = [this, setRouting](int slotIdx)
        {
            const auto slots = audioProcessor.getPresetManager().getCurrentSlots();
            const int routeIdx = BossBD2Sim::pedalIdToRouteIndex(slots[static_cast<std::size_t>(slotIdx)]);
            if (routeIdx >= 0)
                setRouting(routeIdx);
        };
        hoverBar->onMoveClicked = [this](int slotIdx)
        {
            showSlotMoveMenu(slotIdx);
        };
        hoverBar->onRemove = [this](int slotIdx)
        {
            audioProcessor.getPresetManager().removePedalFromSlot(slotIdx);
            hoveredSlot = -1;
            updatePedalLayoutAndVisibility();
            updateUtilityBarLabels();
        };
        addChildComponent(*hoverBar);
        slotHoverBars[static_cast<std::size_t>(s)] = std::move(hoverBar);
    }

    libraryDrawer.onCloseRequested = [this] { setLibraryDrawerOpen(false); };
    libraryDrawer.onPedalClicked   = [this](BossBD2Sim::PedalID id)
    {
        auto& pm = audioProcessor.getPresetManager();
        int dst  = libraryTargetSlot;
        if (dst < 0 || dst >= BossBD2Sim::kNumModularSlots)
            dst = pm.findFirstEmptySlot();
        if (dst < 0)
            dst = BossBD2Sim::kNumModularSlots - 1;

        pm.assignPedalToSlot(dst, id);
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();

        if (closeLibraryOnSelect)
            setLibraryDrawerOpen(false);
        else
            libraryDrawer.refreshSlotStatus(pm.getCurrentSlots(), libraryTargetSlot);
    };
    addChildComponent(libraryDrawer);
    addChildComponent(ampCabPanel);

    // --- Top Header: Row 2 (40 px — Proactive Presets + Quick AMP/CAB/FX LOOP pills + Trim) ---
    styleUtilityButton(presetPrevBtn);
    styleUtilityButton(presetNameBtn, juce::Colour(0xff22262e), juce::Colour(0xffeef2f8));
    presetNameBtn.getProperties().set("dropdownArrow", true);
    styleUtilityButton(presetNextBtn);
    styleUtilityButton(presetSaveBtn);
    styleUtilityButton(presetMenuBtn);
    styleUtilityButton(ampTogglePillBtn);
    styleUtilityButton(cabTogglePillBtn);
    styleUtilityButton(fxLoopPillBtn);
    styleUtilityButton(trimDownBtn);
    styleUtilityButton(trimUpBtn);

    ampTogglePillBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("amp_enabled"))
            param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
        updateUtilityBarLabels();
    };
    cabTogglePillBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("cab_enabled"))
            param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
        updateUtilityBarLabels();
    };
    fxLoopPillBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("fx_loop_mode"))
            param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
        updateUtilityBarLabels();
    };

    presetPrevBtn.onClick = [this]
    {
        auto& pm = audioProcessor.getPresetManager();
        pm.refreshUserPresets();
        const auto all = pm.getAllPresets();
        if (all.empty())
            return;
        const int n    = static_cast<int>(all.size());
        const int cur  = pm.getCurrentCombinedIndex();
        const int prev = (cur - 1 + n) % n;
        pm.loadPresetByCombinedIndex(prev, true);
        updateUtilityBarLabels();
    };

    presetNextBtn.onClick = [this]
    {
        auto& pm = audioProcessor.getPresetManager();
        pm.refreshUserPresets();
        const auto all = pm.getAllPresets();
        if (all.empty())
            return;
        const int n    = static_cast<int>(all.size());
        const int cur  = pm.getCurrentCombinedIndex();
        const int next = (cur + 1) % n;
        pm.loadPresetByCombinedIndex(next, true);
        updateUtilityBarLabels();
    };

    presetNameBtn.onClick = [this] { showPresetSelectorMenu(); };

    presetSaveBtn.onClick = [this]
    {
        auto& pm = audioProcessor.getPresetManager();
        if (!pm.isCurrentPresetFactory() && pm.getCurrentPresetFile().existsAsFile())
        {
            if (pm.saveCurrentUserPreset())
            {
                saveFeedbackTicks = 36;
                updateUtilityBarLabels();
            }
        }
        else
        {
            openSavePresetAsDialog();
        }
    };

    presetMenuBtn.onClick = [this] { showPresetActionsMenu(); };

    inputTrimSlider.setSliderStyle(juce::Slider::LinearVertical);
    inputTrimSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    inputTrimSlider.setDoubleClickReturnValue(true, 0.0);
    inputTrimSlider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    inputTrimSlider.setColour(juce::Slider::trackColourId, juce::Colours::transparentBlack);
    inputTrimSlider.setColour(juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
    inputTrimSlider.setColour(juce::Slider::thumbColourId, juce::Colours::transparentBlack);

    trimDownBtn.onClick = [this]
    {
        inputTrimSlider.setValue(std::max(-12.0, inputTrimSlider.getValue() - 0.5), juce::sendNotificationSync);
    };
    trimUpBtn.onClick = [this]
    {
        inputTrimSlider.setValue(std::min(12.0, inputTrimSlider.getValue() + 0.5), juce::sendNotificationSync);
    };

    addAndMakeVisible(presetPrevBtn);
    addAndMakeVisible(presetNameBtn);
    addAndMakeVisible(presetNextBtn);
    addAndMakeVisible(presetSaveBtn);
    addAndMakeVisible(presetMenuBtn);
    addAndMakeVisible(ampTogglePillBtn);
    addAndMakeVisible(cabTogglePillBtn);
    addAndMakeVisible(fxLoopPillBtn);
    addAndMakeVisible(trimDownBtn);
    addAndMakeVisible(inputTrimSlider);
    addAndMakeVisible(trimUpBtn);

    // --- Chassis physical mode switches (BP-1W & CE-2w) ---
    bp1wModeSwitch.onModeSelected = [this](int modeIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("bp1wMode"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
        bp1wModeSwitch.setModeIndex(modeIdx);
    };
    ce2wModeSwitch.onModeSelected = [this](int modeIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("ce2wMode"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
        ce2wModeSwitch.setModeIndex(modeIdx);
    };

    // --- TU-3W Controls ---
    styleUtilityButton(tu3wStreamBtn, juce::Colour(0xff23272e));
    tu3wStreamBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("tu3wDisplayMode"))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };
    addAndMakeVisible(tu3wStreamBtn);
    addAndMakeVisible(tu3wFootswitchButton);

    // --- XS-1 Poly Shifter Controls ---
    configureKnob(xs1BalanceSlider, 0.50);
    configureKnob(xs1ShiftSlider, 7.0);
    xs1ShiftSlider.setRange(0.0, 9.0, 1.0);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(xs1BalanceSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(xs1ShiftSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(xs1BalanceSlider);
    addAndMakeVisible(xs1ShiftSlider);
    addAndMakeVisible(xs1SwitchModeSwitch);
    xs1DirectionSwitch.onModeSelected = [this](int idx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("xs1_direction"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(juce::jlimit(0, 2, idx))));
        xs1DirectionSwitch.setModeIndex(idx);
    };
    addAndMakeVisible(xs1DirectionSwitch);
    xs1FootswitchButton.setShowWazaBadge(false);
    xs1FootswitchButton.setTopThirdBossLogo(true);
    xs1FootswitchButton.onMomentaryPressChanged = [this](bool isPressed)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("xs1_bypass"))
            param->setValueNotifyingHost(isPressed ? 0.0f : 1.0f);
    };
    addAndMakeVisible(xs1FootswitchButton);

    // --- CP-1X Controls ---
    configureKnob(cp1xLevelSlider, 0.50);
    configureKnob(cp1xAttackSlider, 0.45);
    configureKnob(cp1xRatioSlider, 0.40);
    configureKnob(cp1xCompSlider, 0.50);
    addAndMakeVisible(cp1xLevelSlider);
    addAndMakeVisible(cp1xAttackSlider);
    addAndMakeVisible(cp1xRatioSlider);
    addAndMakeVisible(cp1xCompSlider);
    cp1xFootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(cp1xFootswitchButton);

    // --- BP-1W Controls ---
    configureKnob(bp1wLevelSlider, 0.50);
    configureKnob(bp1wGainSlider, 0.45);
    addAndMakeVisible(bp1wLevelSlider);
    addAndMakeVisible(bp1wGainSlider);
    addAndMakeVisible(bp1wModeSwitch);
    addAndMakeVisible(bp1wFootswitchButton);

    // --- BD-2w Controls ---
    configureKnob(levelSlider, 0.5);
    configureKnob(gainSlider, 0.5);
    configureKnob(toneSlider, 0.5);
    addAndMakeVisible(levelSlider);
    addAndMakeVisible(gainSlider);
    addAndMakeVisible(toneSlider);
    addAndMakeVisible(wazaSwitch);
    addAndMakeVisible(footswitchButton);

    // --- PX-1 Plugout FX Controls (Top bar PRE/POST + Central 4-screen OLED + 3 Blue Push-Encoders) ---
    styleUtilityButton(px1PositionBtn, juce::Colour(0xff232a34), juce::Colour(0xffcfe8ff));
    auto togglePx1PrePost = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("px1_position"))
        {
            const bool wantPost = param->getValue() < 0.5f;
            param->setValueNotifyingHost(wantPost ? 1.0f : 0.0f);

            auto& pm          = audioProcessor.getPresetManager();
            const int pxSlot  = pm.findPedalSlot(BossBD2Sim::PedalID::PX1);
            const int bd2Slot = pm.findPedalSlot(BossBD2Sim::PedalID::BD2W);
            if (pxSlot >= 0 && bd2Slot >= 0)
            {
                if ((wantPost && pxSlot < bd2Slot) || (!wantPost && pxSlot > bd2Slot))
                    pm.swapSlots(pxSlot, bd2Slot);
            }
            updatePedalLayoutAndVisibility();
            updateUtilityBarLabels();
        }
    };
    px1PositionBtn.onClick = togglePx1PrePost;
    addAndMakeVisible(px1PositionBtn);

    px1Display.onSelectModel = [this](int modelIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("px1_model"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(juce::jlimit(0, 8, modelIdx))));
    };
    px1Display.onApplySwapSlot = [this](int modelIdx, float p1, float p2, float p3)
    {
        auto applyP = [this](const char* id, float val)
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter(id))
                param->setValueNotifyingHost(param->convertTo0to1(val));
        };
        applyP("px1_model", static_cast<float>(juce::jlimit(0, 8, modelIdx)));
        applyP("px1_p1", p1);
        applyP("px1_p2", p2);
        applyP("px1_p3", p3);
    };
    px1Display.onTogglePosition = togglePx1PrePost;
    addAndMakeVisible(px1Display);

    configureKnob(px1P1Slider, 0.55);
    configureKnob(px1P2Slider, 0.45);
    configureKnob(px1P3Slider, 0.50);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(px1P1Slider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::PX1BlueLarge);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(px1P2Slider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::PX1BlueLarge);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(px1P3Slider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::PX1BlueSmallKnurled);

    px1P1Slider.onPushAction      = [this] { px1Display.triggerFooterButton(0); };
    px1P2Slider.onPushAction      = [this] { px1Display.triggerFooterButton(2); };
    px1P3Slider.onPushAction      = [this] { px1Display.triggerFooterButton(1); };
    px1P1Slider.onActivityChanged = [this](bool a) { px1Display.notifyKnobActivity(0, a); };
    px1P2Slider.onActivityChanged = [this](bool a) { px1Display.notifyKnobActivity(1, a); };
    px1P3Slider.onActivityChanged = [this](bool a) { px1Display.notifyKnobActivity(2, a); };

    px1FootswitchButton.setShowWazaBadge(false);
    px1FootswitchButton.setTopThirdBossLogo(true);

    addAndMakeVisible(px1P1Slider);
    addAndMakeVisible(px1P2Slider);
    addAndMakeVisible(px1P3Slider);
    addAndMakeVisible(px1FootswitchButton);

    // --- CE-2w Controls ---
    configureKnob(ce2wRateSlider, 0.38);
    configureKnob(ce2wDepthSlider, 0.55);
    addAndMakeVisible(ce2wRateSlider);
    addAndMakeVisible(ce2wDepthSlider);
    addAndMakeVisible(ce2wModeSwitch);
    addAndMakeVisible(ce2wFootswitchButton);

    // --- DM-2w Controls ---
    configureKnob(dm2wRepeatRateSlider, 0.45);
    configureKnob(dm2wIntensitySlider, 0.38);
    configureKnob(dm2wEchoSlider, 0.50);
    addAndMakeVisible(dm2wRepeatRateSlider);
    addAndMakeVisible(dm2wIntensitySlider);
    addAndMakeVisible(dm2wEchoSlider);
    addAndMakeVisible(dm2wModeSwitch);
    addAndMakeVisible(dm2wFootswitchButton);

    // --- DC-2W Dimension C Controls ---
    addAndMakeVisible(dc2wModeSwitch);
    for (int i = 0; i < 4; ++i)
    {
        auto& btn = dc2wModeBtns[static_cast<std::size_t>(i)];
        btn.setButtonText("");
        btn.getProperties().set("dc2wPushBtn", true);
        btn.setLookAndFeel(&lookAndFeel);
        btn.setClickingTogglesState(false);
        btn.setWantsKeyboardFocus(false);
        btn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        btn.onClick = [this, i]
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter("dc2w_button"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(i)));
        };
        addAndMakeVisible(btn);
    }
    dc2wFootswitchButton.setShowWazaBadge(true);
    addAndMakeVisible(dc2wFootswitchButton);

    // --- RT-2 Rotary Ensemble Controls (Concentric Dual Pots: DRIVE outer / LEVEL inner, SLOW outer / FAST inner) ---
    configureKnob(rt2LevelSlider, 0.55);
    configureKnob(rt2DriveSlider, 0.30);
    configureKnob(rt2SlowSlider, 0.35);
    configureKnob(rt2FastSlider, 0.65);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rt2DriveSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricOuter);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rt2LevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricInner);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rt2SlowSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricOuter);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rt2FastSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricInner);
    addAndMakeVisible(rt2DriveSlider);
    addAndMakeVisible(rt2LevelSlider);
    addAndMakeVisible(rt2SlowSlider);
    addAndMakeVisible(rt2FastSlider);
    rt2ModeSwitch.onModeSelected = [this](int idx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("rt2_mode"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(juce::jlimit(0, 2, idx))));
        rt2ModeSwitch.setModeIndex(idx);
    };
    addAndMakeVisible(rt2ModeSwitch);
    styleUtilityButton(rt2SpeedBtn, juce::Colour(0xff183548), juce::Colour(0xff6ee2ff));
    rt2SpeedBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("rt2_speed"))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };
    addAndMakeVisible(rt2SpeedBtn);
    rt2FootswitchButton.setShowWazaBadge(false);
    rt2FootswitchButton.setTopThirdBossLogo(true);
    addAndMakeVisible(rt2FootswitchButton);

    // --- MO-2 Multi Overtone Controls (Modulation Suite) ---
    configureKnob(mo2BalanceSlider, 0.50);
    configureKnob(mo2ToneSlider,    0.55);
    configureKnob(mo2DetuneSlider,  0.45);
    configureKnob(mo2ModeSlider,    1.0);
    mo2ModeSlider.setRange(0.0, 2.0, 1.0);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2BalanceSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossWazaStandard);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2ToneSlider,    BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossWazaStandard);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2DetuneSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossWazaStandard);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2ModeSlider,    BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossWazaStandard);
    addAndMakeVisible(mo2BalanceSlider);
    addAndMakeVisible(mo2ToneSlider);
    addAndMakeVisible(mo2DetuneSlider);
    addAndMakeVisible(mo2ModeSlider);
    mo2FootswitchButton.setShowWazaBadge(false);
    mo2FootswitchButton.setTopThirdBossLogo(true);
    addAndMakeVisible(mo2FootswitchButton);

    // --- RV-6 Digital Reverb Controls ---
    configureKnob(rv6ELevelSlider, 0.38);
    configureKnob(rv6ToneSlider,   0.55);
    configureKnob(rv6TimeSlider,   0.48);
    configureKnob(rv6ModeSlider,   1.0);
    rv6ModeSlider.setRange(0.0, 4.0, 1.0);
    rv6ModeSlider.setRotaryParameters(1.25f * std::numbers::pi_v<float>,
                                      2.75f * std::numbers::pi_v<float>,
                                      true);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6ELevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6ToneSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6TimeSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6ModeSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(rv6ELevelSlider);
    addAndMakeVisible(rv6ToneSlider);
    addAndMakeVisible(rv6TimeSlider);
    addAndMakeVisible(rv6ModeSlider);
    rv6FootswitchButton.setShowWazaBadge(false);
    rv6FootswitchButton.setTopThirdBossLogo(true);
    addAndMakeVisible(rv6FootswitchButton);

    // --- AC-2 Acoustic Simulator Controls ---
    configureKnob(ac2LevelSlider, 0.55);
    configureKnob(ac2TopSlider,   0.55);
    configureKnob(ac2BodySlider,  0.55);
    configureKnob(ac2ModeSlider,  0.0);
    ac2ModeSlider.setRange(0.0, 3.0, 1.0);
    ac2ModeSlider.setRotaryParameters(1.33f * std::numbers::pi_v<float>,
                                      2.67f * std::numbers::pi_v<float>,
                                      true);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2LevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2TopSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2BodySlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2ModeSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(ac2LevelSlider);
    addAndMakeVisible(ac2TopSlider);
    addAndMakeVisible(ac2BodySlider);
    addAndMakeVisible(ac2ModeSlider);
    ac2FootswitchButton.setShowWazaBadge(false);
    ac2FootswitchButton.setTopThirdBossLogo(true);
    addAndMakeVisible(ac2FootswitchButton);

    // --- BC-1X Bass Comp Controls ---
    configureKnob(bc1xLevelSlider,     0.55);
    configureKnob(bc1xReleaseSlider,   0.45);
    configureKnob(bc1xRatioSlider,     0.45);
    configureKnob(bc1xThresholdSlider, 0.50);
    for (auto* ks : { &bc1xLevelSlider, &bc1xReleaseSlider, &bc1xRatioSlider, &bc1xThresholdSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*ks, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*ks);
    }
    bc1xFootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(bc1xFootswitchButton);

    // --- BB-1X Bass Driver Controls (1st knob concentric LEVEL/BLEND, followed by LOW, HIGH, DRIVE) ---
    configureKnob(bb1xLevelSlider, 0.55);
    configureKnob(bb1xBlendSlider, 0.55);
    configureKnob(bb1xLowSlider,   0.50);
    configureKnob(bb1xHighSlider,  0.50);
    configureKnob(bb1xDriveSlider, 0.45);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bb1xBlendSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricOuter);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bb1xLevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricInner);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bb1xLowSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bb1xHighSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bb1xDriveSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(bb1xBlendSlider);
    addAndMakeVisible(bb1xLevelSlider);
    addAndMakeVisible(bb1xLowSlider);
    addAndMakeVisible(bb1xHighSlider);
    addAndMakeVisible(bb1xDriveSlider);
    bb1xFootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(bb1xFootswitchButton);

    // --- OC-2 Octave Controls ---
    configureKnob(oc2Oct2Slider,   0.35);
    configureKnob(oc2Oct1Slider,   0.65);
    configureKnob(oc2DirectSlider, 0.70);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(oc2Oct2Slider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(oc2Oct1Slider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(oc2DirectSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(oc2Oct2Slider);
    addAndMakeVisible(oc2Oct1Slider);
    addAndMakeVisible(oc2DirectSlider);
    oc2FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(oc2FootswitchButton);

    // --- GEB-7 Bass Equalizer Controls ---
    addAndMakeVisible(geb7SliderBank);
    geb7FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(geb7FootswitchButton);

    // --- CEB-3 Bass Chorus Controls ---
    configureKnob(ceb3ELevelSlider,    0.55);
    configureKnob(ceb3LowFilterSlider, 0.35);
    configureKnob(ceb3RateSlider,      0.38);
    configureKnob(ceb3DepthSlider,     0.55);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3ELevelSlider,    BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3LowFilterSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3RateSlider,      BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3DepthSlider,     BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(ceb3ELevelSlider);
    addAndMakeVisible(ceb3LowFilterSlider);
    addAndMakeVisible(ceb3RateSlider);
    addAndMakeVisible(ceb3DepthSlider);
    ceb3FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(ceb3FootswitchButton);

    // --- GE-7 Equalizer Controls (reuses GraphicEQSliderBank) ---
    addAndMakeVisible(ge7SliderBank);
    ge7FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(ge7FootswitchButton);

    // --- NS-1X Noise Suppressor Controls ---
    configureKnob(ns1xThresholdSlider, 0.5);
    configureKnob(ns1xDecaySlider,     0.5);
    configureKnob(ns1xDampSlider,      0.5);
    configureKnob(ns1xModeSlider,      0.0);
    for (auto* ks : { &ns1xThresholdSlider, &ns1xDecaySlider, &ns1xDampSlider, &ns1xModeSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*ks, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*ks);
    }
    ns1xKeyButton.setClickingTogglesState(true);
    ns1xKeyButton.setButtonText("KEY: IN");
    ns1xKeyButton.onStateChange = [this] { ns1xKeyButton.setButtonText(ns1xKeyButton.getToggleState() ? "KEY: 4CM" : "KEY: IN"); };
    styleUtilityButton(ns1xKeyButton, juce::Colour(0xff22262e), juce::Colour(0xffe8ecf2));
    addAndMakeVisible(ns1xKeyButton);
    ns1xFootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(ns1xFootswitchButton);

    auto& apvts = audioProcessor.getAPVTS();
    tu3wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "tu3wBypass", tu3wFootswitchButton);

    xs1BalanceAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "xs1_balance", xs1BalanceSlider);
    xs1ShiftAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "xs1_shift", xs1ShiftSlider);
    xs1SwitchModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "xs1_switch_mode", xs1SwitchModeSwitch);
    xs1BypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "xs1_bypass", xs1FootswitchButton);

    cp1xLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xLevel", cp1xLevelSlider);
    cp1xAttackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xAttack", cp1xAttackSlider);
    cp1xRatioAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xRatio", cp1xRatioSlider);
    cp1xCompAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xComp", cp1xCompSlider);
    cp1xBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "cp1xBypass", cp1xFootswitchButton);

    bp1wLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bp1wLevel", bp1wLevelSlider);
    bp1wGainAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bp1wGain", bp1wGainSlider);
    bp1wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bp1wBypass", bp1wFootswitchButton);

    levelAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "level", levelSlider);
    gainAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gain", gainSlider);
    toneAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "tone", toneSlider);
    inputTrimAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "inputTrim", inputTrimSlider);
    wazaModeAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "wazaMode", wazaSwitch);
    bypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", footswitchButton);

    px1P1Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "px1_p1", px1P1Slider);
    px1P2Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "px1_p2", px1P2Slider);
    px1P3Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "px1_p3", px1P3Slider);
    px1BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "px1_bypass", px1FootswitchButton);

    ce2wRateAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ce2wRate", ce2wRateSlider);
    ce2wDepthAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ce2wDepth", ce2wDepthSlider);
    ce2wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ce2wBypass", ce2wFootswitchButton);

    dm2wRepeatRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dm2wRepeatRate", dm2wRepeatRateSlider);
    dm2wIntensityAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dm2wIntensity", dm2wIntensitySlider);
    dm2wEchoAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dm2wEcho", dm2wEchoSlider);
    dm2wModeAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dm2wMode", dm2wModeSwitch);
    dm2wBypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dm2wBypass", dm2wFootswitchButton);

    dc2wModeAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dc2w_mode", dc2wModeSwitch);
    dc2wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dc2w_bypass", dc2wFootswitchButton);

    rt2LevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_level", rt2LevelSlider);
    rt2DriveAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_drive", rt2DriveSlider);
    rt2SlowAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_slow", rt2SlowSlider);
    rt2FastAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_fast", rt2FastSlider);
    rt2BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "rt2_bypass", rt2FootswitchButton);

    mo2BalanceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_balance", mo2BalanceSlider);
    mo2ToneAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_tone", mo2ToneSlider);
    mo2DetuneAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_detune", mo2DetuneSlider);
    mo2ModeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_mode", mo2ModeSlider);
    mo2BypassAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "mo2_bypass", mo2FootswitchButton);

    rv6ELevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_e_level", rv6ELevelSlider);
    rv6ToneAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_tone", rv6ToneSlider);
    rv6TimeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_time", rv6TimeSlider);
    rv6ModeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_mode", rv6ModeSlider);
    rv6BypassAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "rv6_bypass", rv6FootswitchButton);

    ac2LevelAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_level", ac2LevelSlider);
    ac2TopAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_top", ac2TopSlider);
    ac2BodyAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_body", ac2BodySlider);
    ac2ModeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_mode", ac2ModeSlider);
    ac2BypassAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ac2_bypass", ac2FootswitchButton);

    bc1xLevelAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_level", bc1xLevelSlider);
    bc1xReleaseAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_release", bc1xReleaseSlider);
    bc1xRatioAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_ratio", bc1xRatioSlider);
    bc1xThresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_threshold", bc1xThresholdSlider);
    bc1xBypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bc1x_bypass", bc1xFootswitchButton);

    bb1xLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_level", bb1xLevelSlider);
    bb1xBlendAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_blend", bb1xBlendSlider);
    bb1xLowAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_low", bb1xLowSlider);
    bb1xHighAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_high", bb1xHighSlider);
    bb1xDriveAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_drive", bb1xDriveSlider);
    bb1xBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bb1x_bypass", bb1xFootswitchButton);

    oc2Oct2Attachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "oc2_oct2_level", oc2Oct2Slider);
    oc2Oct1Attachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "oc2_oct1_level", oc2Oct1Slider);
    oc2DirectAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "oc2_direct_level", oc2DirectSlider);
    oc2BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "oc2_bypass", oc2FootswitchButton);

    geb7BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "geb7_bypass", geb7FootswitchButton);

    ceb3ELevelAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_e_level", ceb3ELevelSlider);
    ceb3LowFilterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_low_filter", ceb3LowFilterSlider);
    ceb3RateAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_rate", ceb3RateSlider);
    ceb3DepthAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_depth", ceb3DepthSlider);
    ceb3BypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ceb3_bypass", ceb3FootswitchButton);

    ge7BypassAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ge7_bypass", ge7FootswitchButton);
    ns1xThresholdAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_threshold", ns1xThresholdSlider);
    ns1xDecayAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_decay", ns1xDecaySlider);
    ns1xDampAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_damp", ns1xDampSlider);
    ns1xModeAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_mode", ns1xModeSlider);
    ns1xKeyAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ns1x_key_source", ns1xKeyButton);
    ns1xBypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ns1x_bypass", ns1xFootswitchButton);

    buildChassisCaches();
    setWantsKeyboardFocus(true);
    addMouseListener(this, true);
    setResizable(false, false);
    setSize(980, 720);
    lastSlotIds = audioProcessor.getPresetManager().getCurrentSlots();
    updatePedalLayoutAndVisibility();
    updateUtilityBarLabels();

    startTimerHz(30);
}

BossBD2AudioProcessorEditor::~BossBD2AudioProcessorEditor()
{
    stopTimer();
    removeMouseListener(this);

    if (activeSaveDialog != nullptr)
    {
        activeSaveDialog->exitModalState(0);
        activeSaveDialog = nullptr;
    }

    levelSlider.setLookAndFeel(nullptr);
    gainSlider.setLookAndFeel(nullptr);
    toneSlider.setLookAndFeel(nullptr);
    xs1BalanceSlider.setLookAndFeel(nullptr);
    xs1ShiftSlider.setLookAndFeel(nullptr);
    xs1SwitchModeSwitch.setLookAndFeel(nullptr);
    xs1FootswitchButton.setLookAndFeel(nullptr);
    inputTrimSlider.setLookAndFeel(nullptr);
    wazaSwitch.setLookAndFeel(nullptr);
    footswitchButton.setLookAndFeel(nullptr);

    ce2wRateSlider.setLookAndFeel(nullptr);
    ce2wDepthSlider.setLookAndFeel(nullptr);
    ce2wFootswitchButton.setLookAndFeel(nullptr);

    dm2wRepeatRateSlider.setLookAndFeel(nullptr);
    dm2wIntensitySlider.setLookAndFeel(nullptr);
    dm2wEchoSlider.setLookAndFeel(nullptr);
    dm2wModeSwitch.setLookAndFeel(nullptr);
    dm2wFootswitchButton.setLookAndFeel(nullptr);
    dc2wModeSwitch.setLookAndFeel(nullptr);
    for (auto& b : dc2wModeBtns)
        b.setLookAndFeel(nullptr);
    dc2wFootswitchButton.setLookAndFeel(nullptr);
    rt2LevelSlider.setLookAndFeel(nullptr);
    rt2DriveSlider.setLookAndFeel(nullptr);
    rt2SlowSlider.setLookAndFeel(nullptr);
    rt2FastSlider.setLookAndFeel(nullptr);
    rt2FootswitchButton.setLookAndFeel(nullptr);
    mo2BalanceSlider.setLookAndFeel(nullptr);
    mo2ToneSlider.setLookAndFeel(nullptr);
    mo2DetuneSlider.setLookAndFeel(nullptr);
    mo2ModeSlider.setLookAndFeel(nullptr);
    mo2FootswitchButton.setLookAndFeel(nullptr);
    rv6ELevelSlider.setLookAndFeel(nullptr);
    rv6ToneSlider.setLookAndFeel(nullptr);
    rv6TimeSlider.setLookAndFeel(nullptr);
    rv6ModeSlider.setLookAndFeel(nullptr);
    rv6FootswitchButton.setLookAndFeel(nullptr);
    ac2LevelSlider.setLookAndFeel(nullptr);
    ac2TopSlider.setLookAndFeel(nullptr);
    ac2BodySlider.setLookAndFeel(nullptr);
    ac2ModeSlider.setLookAndFeel(nullptr);
    ac2FootswitchButton.setLookAndFeel(nullptr);
    bc1xLevelSlider.setLookAndFeel(nullptr);
    bc1xReleaseSlider.setLookAndFeel(nullptr);
    bc1xRatioSlider.setLookAndFeel(nullptr);
    bc1xThresholdSlider.setLookAndFeel(nullptr);
    bc1xFootswitchButton.setLookAndFeel(nullptr);
    bb1xLevelSlider.setLookAndFeel(nullptr);
    bb1xBlendSlider.setLookAndFeel(nullptr);
    bb1xLowSlider.setLookAndFeel(nullptr);
    bb1xHighSlider.setLookAndFeel(nullptr);
    bb1xDriveSlider.setLookAndFeel(nullptr);
    bb1xFootswitchButton.setLookAndFeel(nullptr);
    oc2Oct2Slider.setLookAndFeel(nullptr);
    oc2Oct1Slider.setLookAndFeel(nullptr);
    oc2DirectSlider.setLookAndFeel(nullptr);
    oc2FootswitchButton.setLookAndFeel(nullptr);
    geb7FootswitchButton.setLookAndFeel(nullptr);
    ceb3ELevelSlider.setLookAndFeel(nullptr);
    ceb3LowFilterSlider.setLookAndFeel(nullptr);
    ceb3RateSlider.setLookAndFeel(nullptr);
    ceb3DepthSlider.setLookAndFeel(nullptr);
    ceb3FootswitchButton.setLookAndFeel(nullptr);
    ge7FootswitchButton.setLookAndFeel(nullptr);
    ns1xThresholdSlider.setLookAndFeel(nullptr);
    ns1xDecaySlider.setLookAndFeel(nullptr);
    ns1xDampSlider.setLookAndFeel(nullptr);
    ns1xModeSlider.setLookAndFeel(nullptr);
    ns1xKeyButton.setLookAndFeel(nullptr);
    ns1xFootswitchButton.setLookAndFeel(nullptr);

    setLookAndFeel(nullptr);
}

void BossBD2AudioProcessorEditor::configureKnob(juce::Slider& slider, double defaultValue)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setDoubleClickReturnValue(true, defaultValue);
    slider.setLookAndFeel(&lookAndFeel);
    slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void BossBD2AudioProcessorEditor::updateMuteLoopbackButton(bool force)
{
    if (!BossBD2Sim::StandaloneMuteBridge::isAvailable())
    {
        muteLoopbackBtn.setVisible(false);
        return;
    }

    const bool muted              = BossBD2Sim::StandaloneMuteBridge::getMuted();
    const juce::String targetLabel = muted ? "IN: MUTED" : "IN: LIVE";

    if (force || muted != lastStandaloneMuted || muteLoopbackBtn.getButtonText() != targetLabel)
    {
        lastStandaloneMuted = muted;
        muteLoopbackBtn.setButtonText(targetLabel);
        styleUtilityButton(muteLoopbackBtn,
                           muted ? juce::Colour(0xff4a2a18) : juce::Colour(0xff1b3a29),
                           muted ? juce::Colour(0xffffcf86) : juce::Colour(0xff80ffaa));
        muteLoopbackBtn.setVisible(true);
    }
}

juce::Rectangle<int> BossBD2AudioProcessorEditor::getModularSlotRect(int slotIndex) const noexcept
{
    const int s   = juce::jlimit(0, BossBD2Sim::kNumModularSlots - 1, slotIndex);
    const int row = (s < 4) ? 0 : 1;
    const int col = (s < 4) ? (3 - s) : (7 - s); // R -> L signal flow
    const int x   = 90 + col * 214;               // 158 px card + 56 px gap
    const int y   = (row == 0) ? 102 : 414;       // 280 px card + 32 px gap
    return { x, y, 158, 280 };
}

int BossBD2AudioProcessorEditor::findSlotAtPoint(juce::Point<int> pt) const noexcept
{
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        if (getModularSlotRect(s).expanded(6, 6).contains(pt))
            return s;
    }
    return -1;
}

const juce::Image& BossBD2AudioProcessorEditor::getChassisCacheForPedal(BossBD2Sim::PedalID id) const noexcept
{
    switch (id)
    {
        case BossBD2Sim::PedalID::TU3W: return tu3wChassisCache;
        case BossBD2Sim::PedalID::XS1:  return xs1ChassisCache;
        case BossBD2Sim::PedalID::CP1X: return cp1xChassisCache;
        case BossBD2Sim::PedalID::MO2:  return mo2ChassisCache;
        case BossBD2Sim::PedalID::BP1W: return bp1wChassisCache;
        case BossBD2Sim::PedalID::BD2W: return bd2wChassisCache;
        case BossBD2Sim::PedalID::PX1:  return px1ChassisCache;
        case BossBD2Sim::PedalID::CE2W: return ce2wChassisCache;
        case BossBD2Sim::PedalID::DC2W: return dc2wChassisCache;
        case BossBD2Sim::PedalID::RT2:  return rt2ChassisCache;
        case BossBD2Sim::PedalID::DM2W: return dm2wChassisCache;
        case BossBD2Sim::PedalID::RV6:  return rv6ChassisCache;
        case BossBD2Sim::PedalID::AC2:  return ac2ChassisCache;
        case BossBD2Sim::PedalID::BC1X: return bc1xChassisCache;
        case BossBD2Sim::PedalID::BB1X: return bb1xChassisCache;
        case BossBD2Sim::PedalID::OC2:  return oc2ChassisCache;
        case BossBD2Sim::PedalID::GEB7: return geb7ChassisCache;
        case BossBD2Sim::PedalID::CEB3: return ceb3ChassisCache;
        case BossBD2Sim::PedalID::NS1X: return ns1xChassisCache;
        case BossBD2Sim::PedalID::GE7:  return ge7ChassisCache;
        case BossBD2Sim::PedalID::Empty:
        case BossBD2Sim::PedalID::Count:
        default:
            return bd2wChassisCache;
    }
}

void BossBD2AudioProcessorEditor::setLibraryDrawerOpen(bool open, int targetSlot, bool closeAfterSelect)
{
    libraryOpen          = open;
    libraryTargetSlot    = targetSlot;
    closeLibraryOnSelect = closeAfterSelect;

    if (libraryOpen)
    {
        libraryDrawer.refreshSlotStatus(audioProcessor.getPresetManager().getCurrentSlots(), libraryTargetSlot);
        libraryDrawer.setVisible(true);
        libraryDrawer.toFront(false);
    }
    else
    {
        libraryDrawer.setVisible(false);
        libraryTargetSlot    = -1;
        closeLibraryOnSelect = false;
    }

    styleUtilityButton(libraryToggleBtn,
                       libraryOpen ? juce::Colour(0xff2666a8) : juce::Colour(0xff1e3754),
                       libraryOpen ? juce::Colours::white : juce::Colour(0xffd2e8ff));
    resized();
    repaint();
}

void BossBD2AudioProcessorEditor::showSlotMoveMenu(int srcSlotIdx)
{
    auto& pm         = audioProcessor.getPresetManager();
    const auto slots = pm.getCurrentSlots();
    const auto srcId = slots[static_cast<std::size_t>(juce::jlimit(0, 7, srcSlotIdx))];
    const auto* srcMeta = BossBD2Sim::getPedalMetadata(srcId);
    const juce::String srcLabel = srcMeta != nullptr ? srcMeta->shortName : "Pedal";

    juce::PopupMenu menu;
    menu.addSectionHeader("MOVE / SWAP " + srcLabel + " (SLOT " + juce::String(srcSlotIdx + 1) + ")");
    for (int dst = 0; dst < BossBD2Sim::kNumModularSlots; ++dst)
    {
        if (dst == srcSlotIdx)
            continue;
        const auto dstId    = slots[static_cast<std::size_t>(dst)];
        const auto* dstMeta = BossBD2Sim::getPedalMetadata(dstId);
        const juce::String dstDesc = (dstMeta != nullptr) ? ("Swap with " + juce::String(dstMeta->shortName)) : "Move to Empty Slot";
        menu.addItem(dst + 1, "Slot " + juce::String(dst + 1) + "  —  " + dstDesc);
    }

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(slotHoverBars[static_cast<std::size_t>(srcSlotIdx)].get()),
                       [safeThis, srcSlotIdx](int result)
                       {
                           if (safeThis == nullptr || result <= 0)
                               return;
                           safeThis->audioProcessor.getPresetManager().swapSlots(srcSlotIdx, result - 1);
                           safeThis->updatePedalLayoutAndVisibility();
                           safeThis->updateUtilityBarLabels();
                       });
}

void BossBD2AudioProcessorEditor::mouseMove(const juce::MouseEvent& e)
{
    const bool isChain = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    if (!isChain || ampViewOpen)
    {
        if (hoveredSlot != -1)
        {
            hoveredSlot = -1;
            for (auto& bar : slotHoverBars)
                bar->setVisible(false);
        }
        return;
    }

    const auto pt = e.getEventRelativeTo(this).getPosition();
    if (libraryOpen && libraryDrawer.getBounds().contains(pt))
        return;

    const auto slots = audioProcessor.getPresetManager().getCurrentSlots();
    const int candidate = findSlotAtPoint(pt);
    const int nextHover = (candidate >= 0 && slots[static_cast<std::size_t>(candidate)] != BossBD2Sim::PedalID::Empty)
                              ? candidate
                              : -1;

    if (nextHover != hoveredSlot)
    {
        hoveredSlot = nextHover;
        for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
        {
            const bool show = (s == hoveredSlot);
            slotHoverBars[static_cast<std::size_t>(s)]->setVisible(show);
            if (show)
                slotHoverBars[static_cast<std::size_t>(s)]->toFront(false);
        }
    }
}

void BossBD2AudioProcessorEditor::mouseExit(const juce::MouseEvent& e)
{
    if (e.eventComponent == this && !isMouseOver(true) && hoveredSlot != -1)
    {
        hoveredSlot = -1;
        for (auto& bar : slotHoverBars)
            bar->setVisible(false);
    }
}

void BossBD2AudioProcessorEditor::syncTopLevelWindowTitle()
{
    if (windowTitleSynced)
        return;

    const juce::String targetTitle = juce::String(JucePlugin_Name) + " v" + juce::String(JucePlugin_VersionString);
    if (auto* topWin = findParentComponentOfClass<juce::TopLevelWindow>())
    {
        topWin->setName(targetTitle);
        windowTitleSynced = true;
    }
    else if (auto* peer = getPeer())
    {
        peer->setTitle(targetTitle);
        windowTitleSynced = true;
    }
}

void BossBD2AudioProcessorEditor::parentHierarchyChanged()
{
    syncTopLevelWindowTitle();
}

void BossBD2AudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (startupBannerTicks > 0 && getStartupBannerRect().contains(e.getPosition()))
    {
        startupBannerTicks = 0;
        repaint(getStartupBannerRect().expanded(10));
        return;
    }

    pendingDragSlot = -1;

    if (libraryOpen && e.x < getWidth() - 260 && e.y >= 76)
    {
        // Clicking empty deck outside slots dismisses the library overlay
        const int clickedSlot = findSlotAtPoint(e.getPosition());
        if (clickedSlot < 0 || audioProcessor.getPresetManager().getCurrentSlots()[static_cast<std::size_t>(clickedSlot)] != BossBD2Sim::PedalID::Empty)
        {
            if (clickedSlot < 0)
            {
                setLibraryDrawerOpen(false);
                return;
            }
        }
    }

    const bool isChain = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    if (!ampViewOpen && isChain && e.originalComponent == this && e.y >= 76)
    {
        const int s = findSlotAtPoint(e.getPosition());
        if (s >= 0 && audioProcessor.getPresetManager().getCurrentSlots()[static_cast<std::size_t>(s)] != BossBD2Sim::PedalID::Empty)
        {
            pendingDragSlot  = s;
            pendingDragStart = e.getPosition();
        }
    }
}

void BossBD2AudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (pendingDragSlot >= 0 && e.originalComponent == this
        && e.getPosition().getDistanceFrom(pendingDragStart) > 6)
    {
        const auto slots = audioProcessor.getPresetManager().getCurrentSlots();
        const auto id    = slots[static_cast<std::size_t>(pendingDragSlot)];
        const auto& img  = getChassisCacheForPedal(id);

        juce::ScaledImage thumb;
        if (img.isValid())
        {
            juce::Image scaled(juce::Image::ARGB, 120, 208, true);
            juce::Graphics sg(scaled);
            sg.setOpacity(0.84f);
            sg.drawImageWithin(img, 0, 0, 120, 208, juce::RectanglePlacement::centred);
            thumb = juce::ScaledImage(scaled);
        }

        const int src = pendingDragSlot;
        pendingDragSlot = -1;
        startDragging("slot:" + juce::String(src), this, thumb, false);
    }
}

bool BossBD2AudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey && libraryOpen)
    {
        setLibraryDrawerOpen(false);
        return true;
    }
    return false;
}

bool BossBD2AudioProcessorEditor::isInterestedInDragSource(const SourceDetails& details)
{
    const auto desc = details.description.toString();
    return desc.startsWith("slot:") || desc.startsWith("lib:");
}

void BossBD2AudioProcessorEditor::itemDragMove(const SourceDetails& details)
{
    const int slot = (details.localPosition.y >= 76
                      && (!libraryOpen || details.localPosition.x < getWidth() - 260))
                         ? findSlotAtPoint(details.localPosition)
                         : -1;

    if (slot != dragHoverSlot)
    {
        dragHoverSlot = slot;
        for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
            emptySlotCards[static_cast<std::size_t>(s)]->setDragHighlighted(s == dragHoverSlot);
        repaint();
    }
}

void BossBD2AudioProcessorEditor::itemDragExit(const SourceDetails&)
{
    if (dragHoverSlot != -1)
    {
        dragHoverSlot = -1;
        for (auto& card : emptySlotCards)
            card->setDragHighlighted(false);
        repaint();
    }
}

void BossBD2AudioProcessorEditor::itemDropped(const SourceDetails& details)
{
    const int dstSlot = findSlotAtPoint(details.localPosition);
    dragHoverSlot = -1;
    for (auto& card : emptySlotCards)
        card->setDragHighlighted(false);

    if (dstSlot < 0)
    {
        repaint();
        return;
    }

    auto& pm        = audioProcessor.getPresetManager();
    const auto desc = details.description.toString();
    if (desc.startsWith("slot:"))
    {
        const int srcSlot = desc.fromFirstOccurrenceOf("slot:", false, false).getIntValue();
        pm.swapSlots(srcSlot, dstSlot);
    }
    else if (desc.startsWith("lib:"))
    {
        const int rawId = desc.fromFirstOccurrenceOf("lib:", false, false).getIntValue();
        if (rawId > 0 && rawId < static_cast<int>(BossBD2Sim::PedalID::Count))
            pm.assignPedalToSlot(dstSlot, static_cast<BossBD2Sim::PedalID>(rawId));
    }

    hoveredSlot = -1;
    for (auto& bar : slotHoverBars)
        bar->setVisible(false);

    updatePedalLayoutAndVisibility();
    updateUtilityBarLabels();
    if (libraryOpen)
        libraryDrawer.refreshSlotStatus(pm.getCurrentSlots(), libraryTargetSlot);
}

void BossBD2AudioProcessorEditor::updatePedalLayoutAndVisibility()
{
    using PR  = BossBD2Sim::PedalRoute;
    using PID = BossBD2Sim::PedalID;

    const auto* routeP = audioProcessor.getAPVTS().getRawParameterValue("pedalRouting");
    const int routing  = (routeP != nullptr)
                           ? juce::jlimit(0, static_cast<int>(PR::AllChain),
                                          juce::roundToInt(routeP->load(std::memory_order_relaxed)))
                           : static_cast<int>(PR::AllChain);

    const bool isChain = (routing == static_cast<int>(PR::AllChain));
    const auto& pm     = audioProcessor.getPresetManager();
    const auto slots   = pm.getCurrentSlots();
    lastSlotIds        = slots;

    auto isMounted = [&slots](PID id) noexcept -> bool
    {
        return std::find(slots.begin(), slots.end(), id) != slots.end();
    };

    const bool showTu3 = !ampViewOpen && ((isChain && isMounted(PID::TU3W)) || (routing == static_cast<int>(PR::TU3w)));
    const bool showXs1 = !ampViewOpen && ((isChain && isMounted(PID::XS1))  || (routing == static_cast<int>(PR::XS1)));
    const bool showCp1 = !ampViewOpen && ((isChain && isMounted(PID::CP1X)) || (routing == static_cast<int>(PR::CP1X)));
    const bool showMo2 = !ampViewOpen && ((isChain && isMounted(PID::MO2))  || (routing == static_cast<int>(PR::MO2)));
    const bool showBp1 = !ampViewOpen && ((isChain && isMounted(PID::BP1W)) || (routing == static_cast<int>(PR::BP1w)));
    const bool showBd2 = !ampViewOpen && ((isChain && isMounted(PID::BD2W)) || (routing == static_cast<int>(PR::BD2w)));
    const bool showPx1 = !ampViewOpen && ((isChain && isMounted(PID::PX1))  || (routing == static_cast<int>(PR::PX1)));
    const bool showCe2 = !ampViewOpen && ((isChain && isMounted(PID::CE2W)) || (routing == static_cast<int>(PR::CE2w)));
    const bool showDc2 = !ampViewOpen && ((isChain && isMounted(PID::DC2W)) || (routing == static_cast<int>(PR::DC2w)));
    const bool showRt2 = !ampViewOpen && ((isChain && isMounted(PID::RT2))  || (routing == static_cast<int>(PR::RT2)));
    const bool showDm2  = !ampViewOpen && ((isChain && isMounted(PID::DM2W)) || (routing == static_cast<int>(PR::DM2w)));
    const bool showRv6  = !ampViewOpen && ((isChain && isMounted(PID::RV6))  || (routing == static_cast<int>(PR::RV6)));
    const bool showAc2  = !ampViewOpen && ((isChain && isMounted(PID::AC2))  || (routing == static_cast<int>(PR::AC2)));
    const bool showBc1x = !ampViewOpen && ((isChain && isMounted(PID::BC1X)) || (routing == static_cast<int>(PR::BC1X)));
    const bool showBb1x = !ampViewOpen && ((isChain && isMounted(PID::BB1X)) || (routing == static_cast<int>(PR::BB1X)));
    const bool showOc2  = !ampViewOpen && ((isChain && isMounted(PID::OC2))  || (routing == static_cast<int>(PR::OC2)));
    const bool showGeb7 = !ampViewOpen && ((isChain && isMounted(PID::GEB7)) || (routing == static_cast<int>(PR::GEB7)));
    const bool showNs1x = !ampViewOpen && ((isChain && isMounted(PID::NS1X)) || (routing == static_cast<int>(PR::NS1X)));
    const bool showGe7  = !ampViewOpen && ((isChain && isMounted(PID::GE7)) || (routing == static_cast<int>(PR::GE7)));
    const bool showCeb3 = !ampViewOpen && ((isChain && isMounted(PID::CEB3)) || (routing == static_cast<int>(PR::CEB3)));

    if (getWidth() != 980 || getHeight() != 720)
        setSize(980, 720);

    ampCabPanel.setVisible(ampViewOpen);
    if (ampViewOpen)
        ampCabPanel.syncFromProcessor(true);

    navPrevPedalBtn.setVisible(!isChain && !ampViewOpen);
    navNextPedalBtn.setVisible(!isChain && !ampViewOpen);

    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const bool empty = (slots[static_cast<std::size_t>(s)] == PID::Empty);
        emptySlotCards[static_cast<std::size_t>(s)]->setVisible(!ampViewOpen && isChain && empty);
        if (ampViewOpen || !isChain || empty || s != hoveredSlot)
            slotHoverBars[static_cast<std::size_t>(s)]->setVisible(false);
    }

    // DC-2W Dimension C
    dc2wModeSwitch.setVisible(showDc2);
    for (auto& b : dc2wModeBtns)
        b.setVisible(showDc2);
    dc2wFootswitchButton.setVisible(showDc2);

    // RT-2 Rotary Ensemble
    rt2LevelSlider.setVisible(showRt2);
    rt2DriveSlider.setVisible(showRt2);
    rt2SlowSlider.setVisible(showRt2);
    rt2FastSlider.setVisible(showRt2);
    rt2ModeSwitch.setVisible(showRt2);
    rt2SpeedBtn.setVisible(showRt2);
    rt2FootswitchButton.setVisible(showRt2);

    // MO-2 Multi Overtone
    mo2BalanceSlider.setVisible(showMo2);
    mo2ToneSlider.setVisible(showMo2);
    mo2DetuneSlider.setVisible(showMo2);
    mo2ModeSlider.setVisible(showMo2);
    mo2FootswitchButton.setVisible(showMo2);

    // TU-3W
    tu3wStreamBtn.setVisible(showTu3);
    tu3wFootswitchButton.setVisible(showTu3);

    // XS-1
    xs1BalanceSlider.setVisible(showXs1);
    xs1ShiftSlider.setVisible(showXs1);
    xs1SwitchModeSwitch.setVisible(showXs1);
    xs1DirectionSwitch.setVisible(showXs1);
    xs1FootswitchButton.setVisible(showXs1);

    // CP-1X
    cp1xLevelSlider.setVisible(showCp1);
    cp1xAttackSlider.setVisible(showCp1);
    cp1xRatioSlider.setVisible(showCp1);
    cp1xCompSlider.setVisible(showCp1);
    cp1xFootswitchButton.setVisible(showCp1);

    // BP-1W
    bp1wLevelSlider.setVisible(showBp1);
    bp1wGainSlider.setVisible(showBp1);
    bp1wModeSwitch.setVisible(showBp1);
    bp1wFootswitchButton.setVisible(showBp1);

    // BD-2w
    levelSlider.setVisible(showBd2);
    gainSlider.setVisible(showBd2);
    toneSlider.setVisible(showBd2);
    wazaSwitch.setVisible(showBd2);
    footswitchButton.setVisible(showBd2);

    // PX-1
    px1PositionBtn.setVisible(true);
    px1Display.setVisible(showPx1);
    px1P1Slider.setVisible(showPx1);
    px1P2Slider.setVisible(showPx1);
    px1P3Slider.setVisible(showPx1);
    px1FootswitchButton.setVisible(showPx1);

    // CE-2w
    ce2wRateSlider.setVisible(showCe2);
    ce2wDepthSlider.setVisible(showCe2);
    ce2wModeSwitch.setVisible(showCe2);
    ce2wFootswitchButton.setVisible(showCe2);

    // DM-2w
    dm2wRepeatRateSlider.setVisible(showDm2);
    dm2wIntensitySlider.setVisible(showDm2);
    dm2wEchoSlider.setVisible(showDm2);
    dm2wModeSwitch.setVisible(showDm2);
    dm2wFootswitchButton.setVisible(showDm2);

    // RV-6 Digital Reverb
    rv6ELevelSlider.setVisible(showRv6);
    rv6ToneSlider.setVisible(showRv6);
    rv6TimeSlider.setVisible(showRv6);
    rv6ModeSlider.setVisible(showRv6);
    rv6FootswitchButton.setVisible(showRv6);

    // AC-2 Acoustic Simulator
    ac2LevelSlider.setVisible(showAc2);
    ac2TopSlider.setVisible(showAc2);
    ac2BodySlider.setVisible(showAc2);
    ac2ModeSlider.setVisible(showAc2);
    ac2FootswitchButton.setVisible(showAc2);

    // BC-1X Bass Comp
    bc1xLevelSlider.setVisible(showBc1x);
    bc1xReleaseSlider.setVisible(showBc1x);
    bc1xRatioSlider.setVisible(showBc1x);
    bc1xThresholdSlider.setVisible(showBc1x);
    bc1xFootswitchButton.setVisible(showBc1x);

    // BB-1X Bass Driver
    bb1xLevelSlider.setVisible(showBb1x);
    bb1xBlendSlider.setVisible(showBb1x);
    bb1xHighSlider.setVisible(showBb1x);
    bb1xLowSlider.setVisible(showBb1x);
    bb1xDriveSlider.setVisible(showBb1x);
    bb1xFootswitchButton.setVisible(showBb1x);

    // OC-2 Octave
    oc2Oct2Slider.setVisible(showOc2);
    oc2Oct1Slider.setVisible(showOc2);
    oc2DirectSlider.setVisible(showOc2);
    oc2FootswitchButton.setVisible(showOc2);

    // GEB-7 Bass Equalizer
    geb7SliderBank.setVisible(showGeb7);
    geb7FootswitchButton.setVisible(showGeb7);

    // CEB-3 Bass Chorus
    ceb3ELevelSlider.setVisible(showCeb3);
    ceb3LowFilterSlider.setVisible(showCeb3);
    ceb3RateSlider.setVisible(showCeb3);
    ceb3DepthSlider.setVisible(showCeb3);
    ceb3FootswitchButton.setVisible(showCeb3);
    ge7SliderBank.setVisible(showGe7);
    ge7FootswitchButton.setVisible(showGe7);
    ns1xThresholdSlider.setVisible(showNs1x);
    ns1xDecaySlider.setVisible(showNs1x);
    ns1xDampSlider.setVisible(showNs1x);
    ns1xModeSlider.setVisible(showNs1x);
    ns1xKeyButton.setVisible(showNs1x);
    ns1xFootswitchButton.setVisible(showNs1x);

    // Persistent Row 1 & Row 2 header controls (always visible)
    routeChainBtn.setVisible(true);
    ampViewBtn.setVisible(true);
    pedalPrevBtn.setVisible(true);
    pedalSelectBtn.setVisible(true);
    pedalNextBtn.setVisible(true);
    oversamplingBtn.setVisible(true);
    libraryToggleBtn.setVisible(true);
    presetPrevBtn.setVisible(true);
    presetNameBtn.setVisible(true);
    presetNextBtn.setVisible(true);
    presetSaveBtn.setVisible(true);
    presetMenuBtn.setVisible(true);
    ampTogglePillBtn.setVisible(true);
    cabTogglePillBtn.setVisible(true);
    fxLoopPillBtn.setVisible(true);
    trimDownBtn.setVisible(true);
    inputTrimSlider.setVisible(true);
    trimUpBtn.setVisible(true);

    topBypassBtn.setVisible(!isChain && !ampViewOpen);

    resized();
    if (libraryOpen)
        libraryDrawer.toFront(false);
    repaint();
}

void BossBD2AudioProcessorEditor::showPedalSelectorMenu()
{
    using PR = BossBD2Sim::PedalRoute;

    auto makeLedIcon = [](bool active) -> std::unique_ptr<juce::Drawable>
    {
        auto d = std::make_unique<juce::DrawablePath>();
        juce::Path circle;
        circle.addEllipse(0.0f, 0.0f, 9.0f, 9.0f);
        d->setPath(circle);
        d->setFill(active ? juce::Colour(0xff34e27a) : juce::Colour(0xff424a56));
        d->setStrokeFill(active ? juce::Colour(0xffb8ffcf) : juce::Colour(0xff5e6775));
        d->setStrokeThickness(1.0f);
        return d;
    };

    const auto& apvts = audioProcessor.getAPVTS();
    auto& pm          = audioProcessor.getPresetManager();
    const int emptySlot = pm.findFirstEmptySlot();

    auto isActive = [&apvts](const char* bypassParamId) -> bool
    {
        if (const auto* p = apvts.getRawParameterValue(bypassParamId))
            return p->load(std::memory_order_relaxed) < 0.5f;
        return false;
    };

    auto addPedalEntry = [&](juce::PopupMenu& m, BossBD2Sim::PedalID pid)
    {
        const auto* meta   = BossBD2Sim::getPedalMetadata(pid);
        if (meta == nullptr)
            return;

        const int routeIdx = BossBD2Sim::pedalIdToRouteIndex(pid);
        const int slotIdx  = pm.findPedalSlot(pid);
        const bool active  = isActive(meta->bypassParamId);

        if (slotIdx >= 0)
        {
            const juce::String text = juce::String(meta->fullName) + "   [Slot " + juce::String(slotIdx + 1) + "]";
            m.addItem(juce::PopupMenu::Item(text)
                          .setID(100 + routeIdx)
                          .setTicked(lastRoutingMode == routeIdx)
                          .setImage(makeLedIcon(active)));
        }
        else
        {
            juce::PopupMenu sub;
            sub.addItem(100 + routeIdx, "Open Solo Preview");
            if (emptySlot >= 0)
                sub.addItem(200 + routeIdx, "Mount in Empty Slot " + juce::String(emptySlot + 1));
            else
                sub.addItem(300 + routeIdx, "Mount in Slot 8 (Swap)");
            sub.addItem(400 + routeIdx, "Open Library to Choose Slot...");

            const juce::String text = juce::String(meta->fullName) + "   [Unmounted]";
            juce::PopupMenu::Item subItem(text);
            subItem.subMenu = std::make_unique<juce::PopupMenu>(std::move(sub));
            subItem.setTicked(lastRoutingMode == routeIdx)
                   .setImage(makeLedIcon(false));
            m.addItem(std::move(subItem));
        }
    };

    juce::PopupMenu menu;
    menu.addItem(juce::PopupMenu::Item("BOARD (8 SLOTS)")
                     .setID(1)
                     .setTicked(!ampViewOpen && lastRoutingMode == static_cast<int>(PR::AllChain)));
    menu.addItem(juce::PopupMenu::Item("AMP & CAB STAGE (Guitar / Acoustic / Bass)")
                     .setID(2)
                     .setTicked(ampViewOpen));

    menu.addSectionHeader("UTILITY & PITCH");
    addPedalEntry(menu, BossBD2Sim::PedalID::TU3W);
    addPedalEntry(menu, BossBD2Sim::PedalID::XS1);
    addPedalEntry(menu, BossBD2Sim::PedalID::MO2);
    addPedalEntry(menu, BossBD2Sim::PedalID::NS1X);

    menu.addSectionHeader("ACOUSTIC");
    addPedalEntry(menu, BossBD2Sim::PedalID::AC2);

    menu.addSectionHeader("BASS");
    addPedalEntry(menu, BossBD2Sim::PedalID::BC1X);
    addPedalEntry(menu, BossBD2Sim::PedalID::BB1X);
    addPedalEntry(menu, BossBD2Sim::PedalID::OC2);
    addPedalEntry(menu, BossBD2Sim::PedalID::GEB7);
    addPedalEntry(menu, BossBD2Sim::PedalID::CEB3);

    menu.addSectionHeader("DYNAMICS & DRIVE");
    addPedalEntry(menu, BossBD2Sim::PedalID::CP1X);
    addPedalEntry(menu, BossBD2Sim::PedalID::GE7);
    addPedalEntry(menu, BossBD2Sim::PedalID::BP1W);
    addPedalEntry(menu, BossBD2Sim::PedalID::BD2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::PX1);

    menu.addSectionHeader("MODULATION");
    addPedalEntry(menu, BossBD2Sim::PedalID::CE2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::DC2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::RT2);

    menu.addSectionHeader("DELAY & REVERB");
    addPedalEntry(menu, BossBD2Sim::PedalID::DM2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::RV6);

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(pedalSelectBtn),
                       [safeThis](int result)
                       {
                           if (safeThis == nullptr || result <= 0)
                               return;

                           auto& mgr = safeThis->audioProcessor.getPresetManager();
                           if (result == 2)
                           {
                               safeThis->ampViewOpen = true;
                               if (safeThis->libraryOpen)
                                   safeThis->setLibraryDrawerOpen(false);
                               if (auto* param = safeThis->audioProcessor.getAPVTS().getParameter("pedalRouting"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(PR::AllChain))));
                           }
                           else if (result == 1)
                           {
                               safeThis->ampViewOpen = false;
                               if (auto* param = safeThis->audioProcessor.getAPVTS().getParameter("pedalRouting"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(PR::AllChain))));
                           }
                           else if (result >= 100 && result < 200)
                           {
                               safeThis->ampViewOpen = false;
                               const int modeIdx = result - 100;
                               if (safeThis->libraryOpen)
                                   safeThis->setLibraryDrawerOpen(false);
                               if (auto* param = safeThis->audioProcessor.getAPVTS().getParameter("pedalRouting"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
                           }
                           else if (result >= 200 && result < 300)
                           {
                               safeThis->ampViewOpen = false;
                               const auto pid = BossBD2Sim::routeIndexToPedalID(result - 200);
                               const int slot = mgr.findFirstEmptySlot();
                               if (slot >= 0)
                                   mgr.assignPedalToSlot(slot, pid);
                               if (auto* param = safeThis->audioProcessor.getAPVTS().getParameter("pedalRouting"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(PR::AllChain))));
                           }
                           else if (result >= 300 && result < 400)
                           {
                               safeThis->ampViewOpen = false;
                               const auto pid = BossBD2Sim::routeIndexToPedalID(result - 300);
                               mgr.assignPedalToSlot(BossBD2Sim::kNumModularSlots - 1, pid);
                               if (auto* param = safeThis->audioProcessor.getAPVTS().getParameter("pedalRouting"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(PR::AllChain))));
                           }
                           else if (result >= 400 && result < 500)
                           {
                               safeThis->ampViewOpen = false;
                               if (auto* param = safeThis->audioProcessor.getAPVTS().getParameter("pedalRouting"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(PR::AllChain))));
                               safeThis->setLibraryDrawerOpen(true, -1, false);
                           }

                           safeThis->updatePedalLayoutAndVisibility();
                           safeThis->updateUtilityBarLabels();
                       });
}

void BossBD2AudioProcessorEditor::showPresetSelectorMenu()
{
    auto& pm = audioProcessor.getPresetManager();
    pm.refreshUserPresets();

    const auto& users   = pm.getUserPresets();
    const auto& factory = pm.getFactoryPresets();

    juce::PopupMenu menu;

    if (!users.empty())
    {
        menu.addSectionHeader("USER PRESETS");
        for (std::size_t i = 0; i < users.size(); ++i)
        {
            const bool isCurrent = !pm.isCurrentPresetFactory() && pm.getCurrentPresetFile() == users[i].file;
            menu.addItem(1000 + static_cast<int>(i), users[i].name, true, isCurrent);
        }
    }

    static constexpr const char* kFactorySections[9][2] = {
        { "Studio Utilities",      "STUDIO UTILITIES" },
        { "Bass Rigs",              "BASS RIGS" },
        { "Acoustic Rigs",          "ACOUSTIC RIGS" },
        { "Complete Rigs (Amp On)", "COMPLETE RIGS (AMP ON)" },
        { "Clean & Dynamics",       "CLEAN & DYNAMICS" },
        { "Blues & Drive",          "BLUES & DRIVE" },
        { "Modulation & Rotary",    "MODULATION & ROTARY" },
        { "Pitch & Overtone",       "PITCH & OVERTONE" },
        { "Delay & Reverb",         "DELAY & REVERB" }
    };

    for (const auto& sec : kFactorySections)
    {
        bool addedHeader = false;
        for (const auto& fp : factory)
        {
            if (fp.category == sec[0])
            {
                if (!addedHeader)
                {
                    menu.addSectionHeader(sec[1]);
                    addedHeader = true;
                }
                const bool isCurrent = pm.isCurrentPresetFactory() && pm.getCurrentFactoryProgramIndex() == fp.factoryIndex;
                menu.addItem(2000 + fp.factoryIndex, fp.name, true, isCurrent);
            }
        }
    }

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetNameBtn),
                       [safeThis](int result)
                       {
                           if (safeThis == nullptr || result <= 0)
                               return;
                           auto& mgr = safeThis->audioProcessor.getPresetManager();
                           if (result >= 2000)
                           {
                               mgr.loadFactoryPreset(result - 2000, true);
                           }
                           else if (result >= 1000)
                           {
                               const auto& usr = mgr.getUserPresets();
                               const std::size_t idx = static_cast<std::size_t>(result - 1000);
                               if (idx < usr.size())
                                   mgr.loadPreset(usr[idx], true);
                           }
                           safeThis->saveFeedbackTicks = 0;
                           safeThis->updateUtilityBarLabels();
                       });
}

void BossBD2AudioProcessorEditor::showPresetActionsMenu()
{
    auto& pm = audioProcessor.getPresetManager();
    const bool dirty       = pm.isDirty();
    const bool canDelete   = !pm.isCurrentPresetFactory() && pm.getCurrentPresetFile().existsAsFile();

    juce::PopupMenu menu;
    menu.addItem(1, "Save As...");
    menu.addItem(2, "Revert to Saved", dirty);
    menu.addItem(3, "Init (Clean Board)");
    menu.addSeparator();
    menu.addItem(4, "Delete User Preset", canDelete);
    menu.addItem(5, "Open Presets Folder in Finder");

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetMenuBtn),
                       [safeThis](int result)
                       {
                           if (safeThis == nullptr || result <= 0)
                               return;
                           auto& mgr = safeThis->audioProcessor.getPresetManager();
                           switch (result)
                           {
                               case 1:
                                   safeThis->openSavePresetAsDialog();
                                   break;
                               case 2:
                                   mgr.revertToSaved(true);
                                   safeThis->saveFeedbackTicks = 0;
                                   safeThis->updateUtilityBarLabels();
                                   break;
                               case 3:
                                   mgr.loadInitPreset(true);
                                   safeThis->saveFeedbackTicks = 0;
                                   safeThis->updateUtilityBarLabels();
                                   break;
                               case 4:
                                   mgr.deleteCurrentUserPreset();
                                   safeThis->saveFeedbackTicks = 0;
                                   safeThis->updateUtilityBarLabels();
                                   break;
                               case 5:
                               {
                                   const auto dir = mgr.getUserPresetsDirectory();
                                   dir.createDirectory();
                                   dir.revealToUser();
                                   break;
                               }
                               default:
                                   break;
                           }
                       });
}

void BossBD2AudioProcessorEditor::openSavePresetAsDialog()
{
    if (activeSaveDialog != nullptr)
    {
        activeSaveDialog->exitModalState(0);
        activeSaveDialog = nullptr;
    }

    auto& pm = audioProcessor.getPresetManager();
    juce::String initialName = pm.getCurrentPresetName();
    if (pm.isCurrentPresetFactory())
        initialName << " Custom";

    auto* aw = new juce::AlertWindow("Save Preset As",
                                     "Enter a name for this user preset:",
                                     juce::AlertWindow::NoIcon,
                                     this);
    aw->setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff1b1f26));
    aw->setColour(juce::AlertWindow::textColourId, juce::Colour(0xffe6ecf5));
    aw->setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff3e4858));
    aw->addTextEditor("presetName", initialName, "Preset Name:");
    aw->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    activeSaveDialog = aw;
    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    juce::Component::SafePointer<juce::AlertWindow> safeAw(aw);

    aw->enterModalState(true,
                        juce::ModalCallbackFunction::create([safeThis, safeAw](int result)
                        {
                            if (safeThis == nullptr || safeAw == nullptr)
                                return;

                            if (result == 1)
                            {
                                const auto name = safeAw->getTextEditorContents("presetName").trim();
                                if (name.isNotEmpty() && safeThis->audioProcessor.getPresetManager().saveUserPreset(name))
                                {
                                    safeThis->saveFeedbackTicks = 36;
                                    safeThis->updateUtilityBarLabels();
                                }
                            }
                            safeThis->activeSaveDialog = nullptr;
                        }),
                        true);
}

juce::String BossBD2AudioProcessorEditor::getActiveReadoutText(int pedalIdx) const
{
    auto fmt = [](const juce::String& label, const juce::Slider& s)
    {
        return label + ": " + juce::String(juce::roundToInt(s.getValue() * 100.0)) + "%";
    };

    if (pedalIdx == 0)
    {
        return {};
    }
    else if (pedalIdx == 1)
    {
        if (cp1xLevelSlider.isMouseOverOrDragging())
            return fmt("LEVEL", cp1xLevelSlider);
        if (cp1xAttackSlider.isMouseOverOrDragging())
            return fmt("ATTACK", cp1xAttackSlider);
        if (cp1xRatioSlider.isMouseOverOrDragging())
            return fmt("RATIO", cp1xRatioSlider);
        if (cp1xCompSlider.isMouseOverOrDragging())
            return fmt("COMP", cp1xCompSlider);
    }
    else if (pedalIdx == 2)
    {
        if (bp1wLevelSlider.isMouseOverOrDragging())
            return fmt("LEVEL", bp1wLevelSlider);
        if (bp1wGainSlider.isMouseOverOrDragging())
            return fmt("GAIN", bp1wGainSlider);
    }
    else if (pedalIdx == 3)
    {
        if (levelSlider.isMouseOverOrDragging())
            return fmt("LEVEL", levelSlider);
        if (gainSlider.isMouseOverOrDragging())
            return fmt("GAIN", gainSlider);
        if (toneSlider.isMouseOverOrDragging())
            return fmt("TONE", toneSlider);
    }
    else if (pedalIdx == 4)
    {
        const auto& meta = BossBD2Sim::UI::kPX1ModelCatalog[static_cast<size_t>(juce::jlimit(0, 8, lastPx1Model))];
        if (px1P1Slider.isMouseOverOrDragging())
            return fmt(meta.p1Name, px1P1Slider);
        if (px1P2Slider.isMouseOverOrDragging())
            return fmt(meta.p2Name, px1P2Slider);
        if (px1P3Slider.isMouseOverOrDragging() && meta.numDials >= 3)
            return fmt(meta.p3Name, px1P3Slider);
    }
    else if (pedalIdx == 5)
    {
        if (ce2wRateSlider.isMouseOverOrDragging())
            return fmt("RATE", ce2wRateSlider);
        if (ce2wDepthSlider.isMouseOverOrDragging())
            return fmt("DEPTH", ce2wDepthSlider);
    }
    else
    {
        if (dm2wRepeatRateSlider.isMouseOverOrDragging())
        {
            const float maxMs = (lastDm2Mode == 1) ? 800.0f : 300.0f;
            const int ms = juce::roundToInt(20.0 + dm2wRepeatRateSlider.getValue() * (maxMs - 20.0));
            return "RATE: " + juce::String(ms) + " ms";
        }
        if (dm2wIntensitySlider.isMouseOverOrDragging())
            return fmt("INTENSITY", dm2wIntensitySlider);
        if (dm2wEchoSlider.isMouseOverOrDragging())
            return fmt("ECHO", dm2wEchoSlider);
    }

    return {};
}

void BossBD2AudioProcessorEditor::updateUtilityBarLabels()
{
    const auto& apvts = audioProcessor.getAPVTS();

    if (const auto* routeP = apvts.getRawParameterValue("pedalRouting"))
    {
        using PR = BossBD2Sim::PedalRoute;
        const int r = juce::jlimit(0, static_cast<int>(PR::AllChain),
                                   juce::roundToInt(routeP->load(std::memory_order_relaxed)));
        const bool isChain = (r == static_cast<int>(PR::AllChain));

        styleUtilityButton(routeChainBtn,
                           (isChain && !ampViewOpen) ? juce::Colour(0xff2c6f4a) : juce::Colour(0xff262b33),
                           (isChain && !ampViewOpen) ? juce::Colours::white : juce::Colour(0xffc8d0dc));
        styleUtilityButton(ampViewBtn,
                           ampViewOpen ? juce::Colour(0xff8c331e) : juce::Colour(0xff262b33),
                           ampViewOpen ? juce::Colours::white : juce::Colour(0xffc8d0dc));

        if (r != lastRoutingMode)
        {
            lastRoutingMode = r;

            static constexpr const char* kSoloLabels[static_cast<int>(PR::NumPedals)] = {
                "Solo: TU-3W Tuner",
                "Solo: XS-1 Shifter",
                "Solo: CP-1X Comp",
                "Solo: MO-2 Overtone",
                "Solo: BP-1W Booster",
                "Solo: BD-2w Drive",
                "Solo: PX-1 Plugout",
                "Solo: CE-2w Chorus",
                "Solo: DC-2W Dim C",
                "Solo: RT-2 Rotary",
                "Solo: DM-2w Delay",
                "Solo: RV-6 Reverb",
                "Solo: AC-2 Acoustic",
                "Solo: BC-1X Bass Comp",
                "Solo: BB-1X Bass Driver",
                "Solo: OC-2 Octave",
                "Solo: GEB-7 Bass EQ",
                "Solo: CEB-3 Bass Chorus",
                "Solo: NS-1X Suppressor",
                "Solo: GE-7 Equalizer"
            };
            pedalSelectBtn.setButtonText(isChain ? "Select Pedal..."
                                                 : kSoloLabels[juce::jlimit(0, static_cast<int>(PR::NumPedals) - 1, r)]);
            styleUtilityButton(pedalSelectBtn,
                               isChain ? juce::Colour(0xff22262e) : juce::Colour(0xff1e3554),
                               isChain ? juce::Colour(0xffc9d2de) : juce::Colour(0xffebf4ff));

            updatePedalLayoutAndVisibility();
        }
    }

    // Sync header quick-access pills for AMP, CAB and FX LOOP
    {
        const auto* ampEnP = apvts.getRawParameterValue("amp_enabled");
        const auto* cabEnP = apvts.getRawParameterValue("cab_enabled");
        const auto* fxLpP  = apvts.getRawParameterValue("fx_loop_mode");

        const bool ampOn   = (ampEnP != nullptr) && (ampEnP->load(std::memory_order_relaxed) >= 0.5f);
        const bool cabOn   = (cabEnP != nullptr) && (cabEnP->load(std::memory_order_relaxed) >= 0.5f);
        const int fxLoop   = (fxLpP  != nullptr) ? juce::jlimit(0, 1, juce::roundToInt(fxLpP->load(std::memory_order_relaxed))) : 0;

        ampTogglePillBtn.setButtonText(ampOn ? "AMP: ON" : "AMP: OFF");
        styleUtilityButton(ampTogglePillBtn,
                           ampOn ? juce::Colour(0xff235e3a) : juce::Colour(0xff262b33),
                           ampOn ? juce::Colour(0xffd6ffe6) : juce::Colour(0xffa8b2c0));

        cabTogglePillBtn.setButtonText(cabOn ? "CAB: ON" : "CAB: OFF");
        styleUtilityButton(cabTogglePillBtn,
                           cabOn ? juce::Colour(0xff1e5641) : juce::Colour(0xff262b33),
                           cabOn ? juce::Colour(0xffd6ffe6) : juce::Colour(0xffa8b2c0));

        fxLoopPillBtn.setButtonText(fxLoop == 1 ? "FX LOOP: ROW 2" : "FX LOOP: OFF");
        styleUtilityButton(fxLoopPillBtn,
                           fxLoop == 1 ? juce::Colour(0xff6b4816) : juce::Colour(0xff262b33),
                           fxLoop == 1 ? juce::Colour(0xffffe2a8) : juce::Colour(0xffa8b2c0));

        if (ampOn != lastAmpEnabled || cabOn != lastCabEnabled || fxLoop != lastFxLoopMode)
        {
            lastAmpEnabled = ampOn;
            lastCabEnabled = cabOn;
            lastFxLoopMode = fxLoop;
            repaint();
        }
    }

    if (ampViewOpen)
        ampCabPanel.syncFromProcessor(false);

    auto& pm         = audioProcessor.getPresetManager();
    const auto slots = pm.getCurrentSlots();
    if (slots != lastSlotIds)
    {
        lastSlotIds = slots;
        updatePedalLayoutAndVisibility();
        if (libraryOpen)
            libraryDrawer.refreshSlotStatus(slots, libraryTargetSlot);
    }

    const bool dirty     = pm.isDirty();
    const bool firstSync = lastPresetDisplayText.isEmpty();

    if (saveFeedbackTicks > 0)
    {
        --saveFeedbackTicks;
        if (saveFeedbackTicks == 35 || firstSync)
        {
            presetSaveBtn.setButtonText("SAVED");
            styleUtilityButton(presetSaveBtn, juce::Colour(0xff1f5c39), juce::Colour(0xffc6ffe0));
        }
        else if (saveFeedbackTicks == 0)
        {
            presetSaveBtn.setButtonText("SAVE");
            styleUtilityButton(presetSaveBtn,
                               dirty ? juce::Colour(0xff7a5216) : juce::Colour(0xff262b33),
                               dirty ? juce::Colour(0xffffe59e) : juce::Colour(0xffc8d0dc));
        }
    }
    else if (dirty != lastPresetDirty || firstSync)
    {
        presetSaveBtn.setButtonText("SAVE");
        styleUtilityButton(presetSaveBtn,
                           dirty ? juce::Colour(0xff7a5216) : juce::Colour(0xff262b33),
                           dirty ? juce::Colour(0xffffe59e) : juce::Colour(0xffc8d0dc));
    }

    const juce::String targetPresetText = pm.getCurrentPresetName() + (dirty ? " *" : "");
    if (targetPresetText != lastPresetDisplayText || dirty != lastPresetDirty)
    {
        lastPresetDisplayText = targetPresetText;
        lastPresetDirty       = dirty;
        presetNameBtn.setButtonText(targetPresetText);
    }

    if (const auto* trimP = apvts.getRawParameterValue("inputTrim"))
    {
        const float trim = trimP->load(std::memory_order_relaxed);
        if (std::abs(trim - lastTrimDb) > 0.01f)
        {
            lastTrimDb = trim;
            repaint(766, 40, 62, 32);
        }
    }

    const int activeCount = pm.countActivePedals();
    if (activeCount != lastActivePedalCount)
    {
        lastActivePedalCount = activeCount;
        repaint(858, 40, 116, 32);
    }

    updateMuteLoopbackButton(false);

    if (const auto* osP = apvts.getRawParameterValue("oversamplingMode"))
    {
        const int osIdx = juce::jlimit(0, 2, juce::roundToInt(osP->load(std::memory_order_relaxed)));
        if (osIdx != lastOversamplingMode)
        {
            lastOversamplingMode = osIdx;
            static constexpr const char* kOsNames[3] = { "OS: 1x", "OS: 2x", "OS: 4x" };
            oversamplingBtn.setButtonText(kOsNames[osIdx]);
        }
    }

    if (const auto* bpModeP = apvts.getRawParameterValue("bp1wMode"))
    {
        const int bpMode = juce::jlimit(0, 2, juce::roundToInt(bpModeP->load(std::memory_order_relaxed)));
        if (bpMode != lastBp1Mode)
        {
            lastBp1Mode = bpMode;
            bp1wModeSwitch.setModeIndex(bpMode);
        }
    }

    if (const auto* tuDispP = apvts.getRawParameterValue("tu3wDisplayMode"))
    {
        const int disp = juce::jlimit(0, 1, juce::roundToInt(tuDispP->load(std::memory_order_relaxed)));
        if (disp != lastTu3DisplayMode)
        {
            lastTu3DisplayMode = disp;
            tu3wStreamBtn.setButtonText(disp == 1 ? "STREAM" : "CENT");
        }
    }

    if (const auto* pxModelP = apvts.getRawParameterValue("px1_model"))
    {
        const int m = juce::jlimit(0, 8, juce::roundToInt(pxModelP->load(std::memory_order_relaxed)));
        if (m != lastPx1Model)
        {
            lastPx1Model = m;
            repaint();
        }
    }

    if (const auto* pxPosP = apvts.getRawParameterValue("px1_position"))
    {
        const int pos = juce::jlimit(0, 1, juce::roundToInt(pxPosP->load(std::memory_order_relaxed)));
        if (pos != lastPx1Position)
        {
            lastPx1Position = pos;
            px1PositionBtn.setButtonText(pos == 0 ? "PX-1: PRE" : "PX-1: POST");
            resized();
            repaint();
        }
    }

    if (const auto* ceModeP = apvts.getRawParameterValue("ce2wMode"))
    {
        const int ceMode = juce::jlimit(0, 2, juce::roundToInt(ceModeP->load(std::memory_order_relaxed)));
        if (ceMode != lastCe2Mode)
        {
            lastCe2Mode = ceMode;
            ce2wModeSwitch.setModeIndex(ceMode);
        }
    }

    if (const auto* dmModeP = apvts.getRawParameterValue("dm2wMode"))
    {
        const int dmMode = juce::jlimit(0, 1, juce::roundToInt(dmModeP->load(std::memory_order_relaxed)));
        if (dmMode != lastDm2Mode)
            lastDm2Mode = dmMode;
    }

    if (const auto* xsDirP = apvts.getRawParameterValue("xs1_direction"))
    {
        const int d = juce::jlimit(0, 2, juce::roundToInt(xsDirP->load(std::memory_order_relaxed)));
        if (d != lastXs1Direction)
        {
            lastXs1Direction = d;
            xs1DirectionSwitch.setModeIndex(d);
        }
    }

    if (const auto* xsSwP = apvts.getRawParameterValue("xs1_switch_mode"))
    {
        const int sm = juce::jlimit(0, 1, juce::roundToInt(xsSwP->load(std::memory_order_relaxed)));
        if (sm != lastXs1SwitchMode)
        {
            lastXs1SwitchMode = sm;
            xs1FootswitchButton.setMomentaryMode(sm == 1);
        }
    }

    const auto* tu3BypP = apvts.getRawParameterValue("tu3wBypass");
    const auto* xs1BypP = apvts.getRawParameterValue("xs1_bypass");
    const auto* cp1BypP = apvts.getRawParameterValue("cp1xBypass");
    const auto* bp1BypP = apvts.getRawParameterValue("bp1wBypass");
    const auto* bd2BypP = apvts.getRawParameterValue("bypass");
    const auto* px1BypP = apvts.getRawParameterValue("px1_bypass");
    const auto* ce2BypP = apvts.getRawParameterValue("ce2wBypass");
    const auto* dm2BypP  = apvts.getRawParameterValue("dm2wBypass");
    const auto* rv6BypP  = apvts.getRawParameterValue("rv6_bypass");
    const auto* ac2BypP  = apvts.getRawParameterValue("ac2_bypass");
    const auto* bc1xBypP = apvts.getRawParameterValue("bc1x_bypass");
    const auto* bb1xBypP = apvts.getRawParameterValue("bb1x_bypass");
    const auto* oc2BypP  = apvts.getRawParameterValue("oc2_bypass");
    const auto* geb7BypP = apvts.getRawParameterValue("geb7_bypass");
    const auto* ceb3BypP = apvts.getRawParameterValue("ceb3_bypass");
    const auto* ns1xBypP = apvts.getRawParameterValue("ns1x_bypass");
    const auto* ge7BypP  = apvts.getRawParameterValue("ge7_bypass");
    const bool tu3Byp    = (tu3BypP  != nullptr) && (tu3BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool xs1Byp    = (xs1BypP  != nullptr) && (xs1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool cp1Byp    = (cp1BypP  != nullptr) && (cp1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool bp1Byp    = (bp1BypP  != nullptr) && (bp1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool bd2Byp    = (bd2BypP  != nullptr) && (bd2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool px1Byp    = (px1BypP  != nullptr) && (px1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ce2Byp    = (ce2BypP  != nullptr) && (ce2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool dm2Byp    = (dm2BypP  != nullptr) && (dm2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool rv6Byp    = (rv6BypP  != nullptr) && (rv6BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ac2Byp    = (ac2BypP  != nullptr) && (ac2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool bc1xByp   = (bc1xBypP != nullptr) && (bc1xBypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool bb1xByp   = (bb1xBypP != nullptr) && (bb1xBypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool oc2Byp    = (oc2BypP  != nullptr) && (oc2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool geb7Byp   = (geb7BypP != nullptr) && (geb7BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ceb3Byp   = (ceb3BypP != nullptr) && (ceb3BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ns1xByp   = (ns1xBypP != nullptr) && (ns1xBypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ge7Byp    = (ge7BypP != nullptr) && (ge7BypP->load(std::memory_order_relaxed) >= 0.5f);

    if (tu3Byp != lastTu3Bypassed || xs1Byp != lastXs1Bypassed
        || cp1Byp != lastCp1Bypassed || bp1Byp != lastBp1Bypassed
        || bd2Byp != lastBd2Bypassed || px1Byp != lastPx1Bypassed
        || ce2Byp != lastCe2Bypassed || dm2Byp != lastDm2Bypassed
        || rv6Byp != lastRv6Bypassed || ac2Byp != lastAc2Bypassed
        || bc1xByp != lastBc1xBypassed || bb1xByp != lastBb1xBypassed
        || oc2Byp != lastOc2Bypassed || geb7Byp != lastGeb7Bypassed || ceb3Byp != lastCeb3Bypassed
        || ns1xByp != lastNs1xBypassed || ge7Byp != lastGe7Bypassed)
    {
        lastTu3Bypassed  = tu3Byp;
        lastXs1Bypassed  = xs1Byp;
        lastCp1Bypassed  = cp1Byp;
        lastBp1Bypassed  = bp1Byp;
        lastBd2Bypassed  = bd2Byp;
        lastPx1Bypassed  = px1Byp;
        lastCe2Bypassed  = ce2Byp;
        lastDm2Bypassed  = dm2Byp;
        lastRv6Bypassed  = rv6Byp;
        lastAc2Bypassed  = ac2Byp;
        lastBc1xBypassed = bc1xByp;
        lastBb1xBypassed = bb1xByp;
        lastOc2Bypassed  = oc2Byp;
        lastGeb7Bypassed = geb7Byp;
        lastCeb3Bypassed = ceb3Byp;
        lastNs1xBypassed = ns1xByp;
        lastGe7Bypassed  = ge7Byp;
        repaint();
    }

    const auto* dcModeP = apvts.getRawParameterValue("dc2w_mode");
    const auto* dcBtnP  = apvts.getRawParameterValue("dc2w_button");
    const auto* dcBypP  = apvts.getRawParameterValue("dc2w_bypass");
    const int dcMode    = (dcModeP != nullptr) ? juce::jlimit(0, 1, juce::roundToInt(dcModeP->load(std::memory_order_relaxed))) : 0;
    const int dcBtn     = (dcBtnP  != nullptr) ? juce::jlimit(0, 3, juce::roundToInt(dcBtnP->load(std::memory_order_relaxed)))  : 1;
    const bool dcByp    = (dcBypP  != nullptr) && (dcBypP->load(std::memory_order_relaxed) >= 0.5f);

    if (dcMode != lastDc2wMode || dcBtn != lastDc2wButton || dcByp != lastDc2wBypassed)
    {
        lastDc2wMode     = dcMode;
        lastDc2wButton   = dcBtn;
        lastDc2wBypassed = dcByp;
        for (int i = 0; i < 4; ++i)
        {
            dc2wModeBtns[static_cast<std::size_t>(i)].setToggleState(i == dcBtn, juce::dontSendNotification);
            dc2wModeBtns[static_cast<std::size_t>(i)].repaint();
        }
        lastReadoutDc2w = juce::String(dcMode == 1 ? "SDD-320" : "DC-2") + " | MODE " + juce::String(dcBtn + 1);
        repaint();
    }

    const auto* rtModeP  = apvts.getRawParameterValue("rt2_mode");
    const auto* rtSpeedP = apvts.getRawParameterValue("rt2_speed");
    const auto* rtBypP   = apvts.getRawParameterValue("rt2_bypass");
    const int rtMode     = (rtModeP  != nullptr) ? juce::jlimit(0, 2, juce::roundToInt(rtModeP->load(std::memory_order_relaxed))) : 0;
    const bool rtFast    = (rtSpeedP != nullptr) && (rtSpeedP->load(std::memory_order_relaxed) >= 0.5f);
    const bool rtByp     = (rtBypP   != nullptr) && (rtBypP->load(std::memory_order_relaxed) >= 0.5f);

    if (rtMode != lastRt2Mode || rtFast != lastRt2SpeedFast || rtByp != lastRt2Bypassed)
    {
        lastRt2Mode      = rtMode;
        lastRt2SpeedFast = rtFast;
        lastRt2Bypassed  = rtByp;
        rt2ModeSwitch.setModeIndex(rtMode);
        rt2SpeedBtn.setButtonText(rtFast ? "FAST" : "SLOW");
        styleUtilityButton(rt2SpeedBtn,
                           rtFast ? juce::Colour(0xff5b2a14) : juce::Colour(0xff183548),
                           rtFast ? juce::Colour(0xffffb870) : juce::Colour(0xff6ee2ff));
        repaint();
    }

    const int mo2Mode = juce::jlimit(0, 2, juce::roundToInt(
        audioProcessor.getAPVTS().getRawParameterValue("mo2_mode")->load()));
    const bool mo2Byp = audioProcessor.getAPVTS().getRawParameterValue("mo2_bypass")->load() > 0.5f;
    if (mo2Mode != lastMo2Mode || mo2Byp != lastMo2Bypassed)
    {
        lastMo2Mode     = mo2Mode;
        lastMo2Bypassed = mo2Byp;
        repaint();
    }

    const int rv6Mode = juce::jlimit(0, 4, juce::roundToInt(
        audioProcessor.getAPVTS().getRawParameterValue("rv6_mode")->load(std::memory_order_relaxed)));
    if (rv6Mode != lastRv6Mode)
    {
        lastRv6Mode = rv6Mode;
        repaint();
    }

    const int ac2Mode = juce::jlimit(0, 3, juce::roundToInt(
        audioProcessor.getAPVTS().getRawParameterValue("ac2_mode")->load(std::memory_order_relaxed)));
    if (ac2Mode != lastAc2Mode)
    {
        lastAc2Mode = ac2Mode;
        repaint();
    }

    using PR = BossBD2Sim::PedalRoute;
    const bool viewedBypassed = (lastRoutingMode == static_cast<int>(PR::TU3w)) ? tu3Byp
                              : (lastRoutingMode == static_cast<int>(PR::XS1))  ? xs1Byp
                              : (lastRoutingMode == static_cast<int>(PR::CP1X)) ? cp1Byp
                              : (lastRoutingMode == static_cast<int>(PR::MO2))  ? mo2Byp
                              : (lastRoutingMode == static_cast<int>(PR::BP1w)) ? bp1Byp
                              : (lastRoutingMode == static_cast<int>(PR::PX1))  ? px1Byp
                              : (lastRoutingMode == static_cast<int>(PR::CE2w)) ? ce2Byp
                              : (lastRoutingMode == static_cast<int>(PR::DC2w)) ? dcByp
                              : (lastRoutingMode == static_cast<int>(PR::RT2))  ? rtByp
                              : (lastRoutingMode == static_cast<int>(PR::DM2w)) ? dm2Byp
                              : (lastRoutingMode == static_cast<int>(PR::RV6))  ? rv6Byp
                              : (lastRoutingMode == static_cast<int>(PR::AC2))  ? ac2Byp
                              : (lastRoutingMode == static_cast<int>(PR::BC1X)) ? bc1xByp
                              : (lastRoutingMode == static_cast<int>(PR::BB1X)) ? bb1xByp
                              : (lastRoutingMode == static_cast<int>(PR::OC2))  ? oc2Byp
                              : (lastRoutingMode == static_cast<int>(PR::GEB7)) ? geb7Byp
                              : (lastRoutingMode == static_cast<int>(PR::CEB3)) ? ceb3Byp
                              : (lastRoutingMode == static_cast<int>(PR::NS1X)) ? ns1xByp
                              : (lastRoutingMode == static_cast<int>(PR::GE7))  ? ge7Byp
                                                                                : bd2Byp;
    styleUtilityButton(topBypassBtn,
                       viewedBypassed ? juce::Colour(0xff6b2222) : juce::Colour(0xff262b33),
                       viewedBypassed ? juce::Colour(0xffffd6d6) : juce::Colour(0xffd5dbe3));
    topBypassBtn.setButtonText(viewedBypassed ? "BYPASSED" : "ACTIVE");
}

void BossBD2AudioProcessorEditor::timerCallback()
{
    syncTopLevelWindowTitle();

    if (startupBannerTicks > 0)
    {
        --startupBannerTicks;
        if (startupBannerTicks <= 15)
            repaint(getStartupBannerRect().expanded(10));
    }

    updateUtilityBarLabels();

    if (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
    {
        const auto relMouse = getMouseXYRelative();
        const bool inBounds = getLocalBounds().contains(relMouse) && isMouseOver(true);
        const bool onDrawer = libraryOpen && libraryDrawer.getBounds().contains(relMouse);
        const int cand      = (inBounds && !onDrawer && relMouse.y >= 76) ? findSlotAtPoint(relMouse) : -1;
        const int nextHover = (cand >= 0 && lastSlotIds[static_cast<std::size_t>(cand)] != BossBD2Sim::PedalID::Empty) ? cand : -1;
        if (nextHover != hoveredSlot)
        {
            hoveredSlot = nextHover;
            for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
            {
                const bool show = (s == hoveredSlot);
                slotHoverBars[static_cast<std::size_t>(s)]->setVisible(show);
                if (show)
                    slotHoverBars[static_cast<std::size_t>(s)]->toFront(false);
            }
        }
    }

    px1Display.syncState(std::max(0, lastPx1Model),
                         static_cast<float>(px1P1Slider.getValue()),
                         static_cast<float>(px1P2Slider.getValue()),
                         static_cast<float>(px1P3Slider.getValue()),
                         std::max(0, lastPx1Position),
                         lastPx1Bypassed);

    const float grDb       = audioProcessor.getCp1xGainReductionDb();
    const int tuNote       = audioProcessor.getTu3wNoteIndex();
    const float tuCents    = audioProcessor.getTu3wCents();
    const bool tuSig       = audioProcessor.getTu3wHasSignal();
    const juce::String r0  = getActiveReadoutText(0);
    const juce::String r1  = getActiveReadoutText(1);
    const juce::String r2  = getActiveReadoutText(2);
    const juce::String r3  = getActiveReadoutText(3);
    const juce::String r4  = getActiveReadoutText(4);
    const juce::String r5  = getActiveReadoutText(5);
    const juce::String r6  = getActiveReadoutText(6);

    juce::String rXs1;
    if (xs1BalanceSlider.isMouseOverOrDragging() || xs1ShiftSlider.isMouseOverOrDragging())
    {
        if (xs1BalanceSlider.isMouseOverOrDragging())
            rXs1 = "BAL " + juce::String(juce::roundToInt(xs1BalanceSlider.getValue() * 100.0)) + "%";
        else
        {
            static constexpr const char* kShiftLabels[10] = { "1 ST", "2 ST", "3 ST", "4 ST", "5 ST", "6 ST", "7 ST", "1 OCT", "2 OCT", "3 OCT" };
            const int sIdx = juce::jlimit(0, 9, juce::roundToInt(xs1ShiftSlider.getValue()));
            const char* prefix = (lastXs1Direction == 0) ? "-" : (lastXs1Direction == 2 ? "+" : "DET ");
            rXs1 = juce::String(prefix) + kShiftLabels[sIdx];
        }
    }

    const float hornP = audioProcessor.getRt2HornPhase();
    const float drumP = audioProcessor.getRt2DrumPhase();
    juce::String rRt2;
    if (rt2LevelSlider.isMouseOverOrDragging())
        rRt2 = "LEVEL: " + juce::String(juce::roundToInt(rt2LevelSlider.getValue() * 100.0)) + "%";
    else if (rt2DriveSlider.isMouseOverOrDragging())
        rRt2 = "DRIVE: " + juce::String(juce::roundToInt(rt2DriveSlider.getValue() * 100.0)) + "%";
    else if (rt2SlowSlider.isMouseOverOrDragging())
        rRt2 = "SLOW: " + juce::String(juce::roundToInt(rt2SlowSlider.getValue() * 100.0)) + "%";
    else if (rt2FastSlider.isMouseOverOrDragging())
        rRt2 = "FAST: " + juce::String(juce::roundToInt(rt2FastSlider.getValue() * 100.0)) + "%";
    else
    {
        static constexpr const char* kRtModes[3] = { "MODE I", "MODE II", "MODE III" };
        rRt2 = juce::String(kRtModes[juce::jlimit(0, 2, lastRt2Mode)]) + (lastRt2SpeedFast ? " | FAST" : " | SLOW");
    }

    juce::String rMo2;
    if (mo2BalanceSlider.isMouseOverOrDragging())
        rMo2 = "BAL: " + juce::String(juce::roundToInt(mo2BalanceSlider.getValue() * 100.0)) + "%";
    else if (mo2ToneSlider.isMouseOverOrDragging())
        rMo2 = "TONE: " + juce::String(juce::roundToInt(mo2ToneSlider.getValue() * 100.0)) + "%";
    else if (mo2DetuneSlider.isMouseOverOrDragging())
        rMo2 = "DETUNE: " + juce::String(juce::roundToInt(mo2DetuneSlider.getValue() * 100.0)) + "%";
    else if (mo2ModeSlider.isMouseOverOrDragging())
        rMo2 = "MODE " + juce::String(juce::jlimit(0, 2, juce::roundToInt(mo2ModeSlider.getValue())) + 1);
    else
        rMo2 = "MODE " + juce::String(juce::jlimit(0, 2, lastMo2Mode) + 1);

    const bool mo2Changed   = (rMo2 != lastReadoutMo2);
    if (mo2Changed)
        lastReadoutMo2 = rMo2;

    static constexpr const char* kRv6ModeNames[5] = { "ROOM", "HALL", "PLATE", "SPRING", "SHIMMER" };
    juce::String rRv6;
    if (rv6ELevelSlider.isMouseOverOrDragging())
        rRv6 = "E.LEVEL: " + juce::String(juce::roundToInt(rv6ELevelSlider.getValue() * 100.0)) + "%";
    else if (rv6ToneSlider.isMouseOverOrDragging())
        rRv6 = "TONE: " + juce::String(juce::roundToInt(rv6ToneSlider.getValue() * 100.0)) + "%";
    else if (rv6TimeSlider.isMouseOverOrDragging())
        rRv6 = "TIME: " + juce::String(juce::roundToInt(rv6TimeSlider.getValue() * 100.0)) + "%";
    else if (rv6ModeSlider.isMouseOverOrDragging())
        rRv6 = juce::String("MODE: ") + kRv6ModeNames[juce::jlimit(0, 4, juce::roundToInt(rv6ModeSlider.getValue()))];
    else
        rRv6 = juce::String("MODE: ") + kRv6ModeNames[juce::jlimit(0, 4, lastRv6Mode)];

    const bool rv6Changed   = (rRv6 != lastReadoutRv6);
    if (rv6Changed)
        lastReadoutRv6 = rRv6;

    static constexpr const char* kAc2ModeNames[4] = { "STANDARD", "JUMBO", "ENHANCE", "PIEZO" };
    juce::String rAc2;
    if (ac2LevelSlider.isMouseOverOrDragging())
        rAc2 = "LEVEL: " + juce::String(juce::roundToInt(ac2LevelSlider.getValue() * 100.0)) + "%";
    else if (ac2TopSlider.isMouseOverOrDragging())
        rAc2 = "TOP: " + juce::String(juce::roundToInt(ac2TopSlider.getValue() * 100.0)) + "%";
    else if (ac2BodySlider.isMouseOverOrDragging())
        rAc2 = "BODY: " + juce::String(juce::roundToInt(ac2BodySlider.getValue() * 100.0)) + "%";
    else if (ac2ModeSlider.isMouseOverOrDragging())
        rAc2 = juce::String("MODE: ") + kAc2ModeNames[juce::jlimit(0, 3, juce::roundToInt(ac2ModeSlider.getValue()))];
    else
        rAc2 = juce::String("MODE: ") + kAc2ModeNames[juce::jlimit(0, 3, lastAc2Mode)];

    const bool ac2Changed   = (rAc2 != lastReadoutAc2);
    if (ac2Changed)
        lastReadoutAc2 = rAc2;

    const float bc1xGrDb = audioProcessor.getBc1xGainReductionDb();
    juce::String rBc1x;
    if (bc1xLevelSlider.isMouseOverOrDragging())
        rBc1x = "LEVEL: " + juce::String(juce::roundToInt(bc1xLevelSlider.getValue() * 100.0)) + "%";
    else if (bc1xReleaseSlider.isMouseOverOrDragging())
        rBc1x = "RELEASE: " + juce::String(juce::roundToInt(bc1xReleaseSlider.getValue() * 100.0)) + "%";
    else if (bc1xRatioSlider.isMouseOverOrDragging())
        rBc1x = "RATIO: " + juce::String(juce::roundToInt(bc1xRatioSlider.getValue() * 100.0)) + "%";
    else if (bc1xThresholdSlider.isMouseOverOrDragging())
        rBc1x = "THRESHOLD: " + juce::String(juce::roundToInt(bc1xThresholdSlider.getValue() * 100.0)) + "%";
    const bool bc1xChanged = (rBc1x != lastReadoutBc1x);
    if (bc1xChanged)
        lastReadoutBc1x = rBc1x;

    juce::String rBb1x;
    if (bb1xLevelSlider.isMouseOverOrDragging())
        rBb1x = "LEVEL: " + juce::String(juce::roundToInt(bb1xLevelSlider.getValue() * 100.0)) + "%";
    else if (bb1xBlendSlider.isMouseOverOrDragging())
        rBb1x = "BLEND: " + juce::String(juce::roundToInt(bb1xBlendSlider.getValue() * 100.0)) + "%";
    else if (bb1xLowSlider.isMouseOverOrDragging())
        rBb1x = "LOW: " + juce::String(juce::roundToInt(bb1xLowSlider.getValue() * 100.0)) + "%";
    else if (bb1xHighSlider.isMouseOverOrDragging())
        rBb1x = "HIGH: " + juce::String(juce::roundToInt(bb1xHighSlider.getValue() * 100.0)) + "%";
    else if (bb1xDriveSlider.isMouseOverOrDragging())
        rBb1x = "DRIVE: " + juce::String(juce::roundToInt(bb1xDriveSlider.getValue() * 100.0)) + "%";
    const bool bb1xChanged = (rBb1x != lastReadoutBb1x);
    if (bb1xChanged)
        lastReadoutBb1x = rBb1x;

    juce::String rOc2;
    if (oc2Oct2Slider.isMouseOverOrDragging())
        rOc2 = "OCT 2: " + juce::String(juce::roundToInt(oc2Oct2Slider.getValue() * 100.0)) + "%";
    else if (oc2Oct1Slider.isMouseOverOrDragging())
        rOc2 = "OCT 1: " + juce::String(juce::roundToInt(oc2Oct1Slider.getValue() * 100.0)) + "%";
    else if (oc2DirectSlider.isMouseOverOrDragging())
        rOc2 = "DIRECT LEVEL: " + juce::String(juce::roundToInt(oc2DirectSlider.getValue() * 100.0)) + "%";
    const bool oc2Changed = (rOc2 != lastReadoutOc2);
    if (oc2Changed)
        lastReadoutOc2 = rOc2;

    const juce::String rGeb7 = geb7SliderBank.getActiveReadout();
    const bool geb7Changed   = (rGeb7 != lastReadoutGeb7);
    if (geb7Changed)
        lastReadoutGeb7 = rGeb7;

    juce::String rCeb3;
    if (ceb3ELevelSlider.isMouseOverOrDragging())
        rCeb3 = "E.LEVEL: " + juce::String(juce::roundToInt(ceb3ELevelSlider.getValue() * 100.0)) + "%";
    else if (ceb3LowFilterSlider.isMouseOverOrDragging())
        rCeb3 = "LOW FILTER: " + juce::String(juce::roundToInt(80.0f * std::pow(10.0f, static_cast<float>(ceb3LowFilterSlider.getValue())))) + " Hz";
    else if (ceb3RateSlider.isMouseOverOrDragging())
        rCeb3 = "RATE: " + juce::String(juce::roundToInt(ceb3RateSlider.getValue() * 100.0)) + "%";
    else if (ceb3DepthSlider.isMouseOverOrDragging())
        rCeb3 = "DEPTH: " + juce::String(juce::roundToInt(ceb3DepthSlider.getValue() * 100.0)) + "%";
    const bool ceb3Changed = (rCeb3 != lastReadoutCeb3);
    if (ceb3Changed)
        lastReadoutCeb3 = rCeb3;

    juce::String rNs1x;
    if (ns1xThresholdSlider.isMouseOverOrDragging())
        rNs1x = "THRESHOLD: " + juce::String(ns1xThresholdSlider.getValue(), 1) + " dB";
    else if (ns1xDecaySlider.isMouseOverOrDragging())
        rNs1x = "DECAY: " + juce::String(juce::roundToInt(ns1xDecaySlider.getValue())) + " ms";
    else if (ns1xDampSlider.isMouseOverOrDragging())
        rNs1x = "DAMP: " + juce::String(ns1xDampSlider.getValue(), 1) + " dB";
    else if (ns1xModeSlider.isMouseOverOrDragging())
    {
        static constexpr const char* kNs1xModes[3] = { "REDUCTION", "GATE", "MUTE" };
        rNs1x = juce::String("MODE: ") + kNs1xModes[juce::jlimit(0, 2, juce::roundToInt(ns1xModeSlider.getValue()))];
    }
    const bool ns1xChanged = (rNs1x != lastReadoutNs1x);
    if (ns1xChanged)
        lastReadoutNs1x = rNs1x;
    const float ns1xRawRed = (audioProcessor.getNs1xReductionDb());

    const juce::String rGe7 = ge7SliderBank.getActiveReadout();
    const bool ge7Changed   = (rGe7 != lastReadoutGe7);
    if (ge7Changed)
        lastReadoutGe7 = rGe7;

    const bool meterActive  = (grDb > 0.02f || lastCp1GrDb > 0.02f || bc1xGrDb > 0.02f || lastBc1xGrDb > 0.02f);
    const bool tunerChanged = (tuNote != lastTu3Note || tuSig != lastTu3HasSignal || std::abs(tuCents - lastTu3Cents) > 0.5f);
    const bool rt2Animating = ((lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::RT2)
                                || lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
                               && !lastRt2Bypassed
                               && (std::abs(hornP - lastRt2HornPhase) > 0.002f || std::abs(drumP - lastRt2DrumPhase) > 0.002f));

    if (meterActive || tunerChanged || rt2Animating || rRt2 != lastReadoutRt2 || mo2Changed || rv6Changed || ac2Changed
        || bc1xChanged || bb1xChanged || oc2Changed || geb7Changed || ceb3Changed || ns1xChanged || ge7Changed
        || ns1xRawRed > 0.05f || lastNs1xRedDb > 0.05f
        || r0 != lastReadoutTu3 || rXs1 != lastReadoutXs1 || r1 != lastReadoutCp1 || r2 != lastReadoutBp1
        || r3 != lastReadoutBd2 || r4 != lastReadoutPx1 || r5 != lastReadoutCe2 || r6 != lastReadoutDm2)
    {
        lastCp1GrDb    = lastCp1GrDb * 0.35f + grDb * 0.65f;
        if (lastCp1GrDb < 0.02f && grDb < 0.02f)
            lastCp1GrDb = 0.0f;
        lastNs1xRedDb  = lastNs1xRedDb * 0.35f + ns1xRawRed * 0.65f;
        if (lastNs1xRedDb < 0.05f && ns1xRawRed < 0.05f)
            lastNs1xRedDb = 0.0f;
        lastBc1xGrDb   = lastBc1xGrDb * 0.35f + bc1xGrDb * 0.65f;
        if (lastBc1xGrDb < 0.02f && bc1xGrDb < 0.02f)
            lastBc1xGrDb = 0.0f;
        lastTu3Note      = tuNote;
        lastTu3Cents     = tuCents;
        lastTu3HasSignal = tuSig;
        lastRt2HornPhase = hornP;
        lastRt2DrumPhase = drumP;
        lastReadoutRt2   = rRt2;
        lastReadoutTu3   = r0;
        lastReadoutXs1   = rXs1;
        lastReadoutCp1   = r1;
        lastReadoutBp1   = r2;
        lastReadoutBd2   = r3;
        lastReadoutPx1   = r4;
        lastReadoutCe2   = r5;
        lastReadoutDm2   = r6;
        repaint();
    }
}

void BossBD2AudioProcessorEditor::buildChassisCaches()
{
    tu3wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff2c313a),
        .midBody      = juce::Colour(0xff1e2228),
        .bottomShadow = juce::Colour(0xff101216),
        .upperTop     = juce::Colour(0xff262b33),
        .upperBot     = juce::Colour(0xff171a20),
        .silkscreen   = juce::Colour(0xfff0f4fa),
        .type         = PedalVisualType::TU3w
    });

    xs1ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff4ca1de),
        .midBody      = juce::Colour(0xff3482c5),
        .bottomShadow = juce::Colour(0xff1d5a94),
        .upperTop     = juce::Colour(0xff181a1e),
        .upperBot     = juce::Colour(0xff131518),
        .silkscreen   = juce::Colour(0xfff2f5f8),
        .type         = PedalVisualType::XS1
    });

    cp1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff2d68bd),
        .midBody      = juce::Colour(0xff1b4d96),
        .bottomShadow = juce::Colour(0xff0f2f63),
        .upperTop     = juce::Colour(0xff235aa8),
        .upperBot     = juce::Colour(0xff153d7a),
        .silkscreen   = juce::Colour(0xfff5f8fc),
        .type         = PedalVisualType::CP1X
    });

    bp1wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffeef1f4),
        .midBody      = juce::Colour(0xffd7dce2),
        .bottomShadow = juce::Colour(0xffb2b8bf),
        .upperTop     = juce::Colour(0xffe4e8ec),
        .upperBot     = juce::Colour(0xffccd2d8),
        .silkscreen   = juce::Colour(0xff111317),
        .type         = PedalVisualType::BP1w
    });

    px1ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffeceeef),
        .midBody      = juce::Colour(0xffd8dcde),
        .bottomShadow = juce::Colour(0xffb4bac0),
        .upperTop     = juce::Colour(0xffe5e8ea),
        .upperBot     = juce::Colour(0xffced3d7),
        .silkscreen   = juce::Colour(0xff006bb6),
        .type         = PedalVisualType::PX1
    });

    bd2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff226bc4),
        .midBody      = juce::Colour(0xff1654a3),
        .bottomShadow = juce::Colour(0xff0d3870),
        .upperTop     = juce::Colour(0xff1b5cb0),
        .upperBot     = juce::Colour(0xff114182),
        .silkscreen   = juce::Colour(0xffffe324),
        .type         = PedalVisualType::BD2w
    });

    ce2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff42b3d6),
        .midBody      = juce::Colour(0xff2a8fb0),
        .bottomShadow = juce::Colour(0xff185e78),
        .upperTop     = juce::Colour(0xff349ec2),
        .upperBot     = juce::Colour(0xff217391),
        .silkscreen   = juce::Colour(0xfff7fbff),
        .type         = PedalVisualType::CE2w
    });

    dm2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffd62d34),
        .midBody      = juce::Colour(0xffaa1c22),
        .bottomShadow = juce::Colour(0xff6b0e12),
        .upperTop     = juce::Colour(0xffb82128),
        .upperBot     = juce::Colour(0xff851318),
        .silkscreen   = juce::Colour(0xff121417),
        .type         = PedalVisualType::DM2w
    });

    dc2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffc4a6f2),
        .midBody      = juce::Colour(0xffa682e3),
        .bottomShadow = juce::Colour(0xff7b57bc),
        .upperTop     = juce::Colour(0xff1a1b1f),
        .upperBot     = juce::Colour(0xff121316),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::DC2w
    });

    rt2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffdbd2bc),
        .midBody      = juce::Colour(0xffbfb59d),
        .bottomShadow = juce::Colour(0xff8c826c),
        .upperTop     = juce::Colour(0xff18191d),
        .upperBot     = juce::Colour(0xff101114),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::RT2
    });

    mo2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff7ec0e4),
        .midBody      = juce::Colour(0xff5498c4),
        .bottomShadow = juce::Colour(0xff2b6491),
        .upperTop     = juce::Colour(0xffdfdbd4),
        .upperBot     = juce::Colour(0xffc0bab0),
        .silkscreen   = juce::Colour(0xff08121d),
        .type         = PedalVisualType::MO2
    });

    rv6ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff929aa2),
        .midBody      = juce::Colour(0xff6b737c),
        .bottomShadow = juce::Colour(0xff424850),
        .upperTop     = juce::Colour(0xff23272d),
        .upperBot     = juce::Colour(0xff14171c),
        .silkscreen   = juce::Colour(0xfff2f5f8),
        .type         = PedalVisualType::RV6
    });

    ac2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffE8A817),
        .midBody      = juce::Colour(0xffD89812),
        .bottomShadow = juce::Colour(0xffC4880D),
        .upperTop     = juce::Colour(0xff14161a),
        .upperBot     = juce::Colour(0xff0d0f12),
        .silkscreen   = juce::Colour(0xff0b0c0f),
        .type         = PedalVisualType::AC2
    });

    bc1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff149263),
        .midBody      = juce::Colour(0xff0E7C53),
        .bottomShadow = juce::Colour(0xff085437),
        .upperTop     = juce::Colour(0xff0E7C53),
        .upperBot     = juce::Colour(0xff085437),
        .silkscreen   = juce::Colour(0xfff4f8fc),
        .type         = PedalVisualType::BC1X
    });

    bb1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff2B2F36),
        .midBody      = juce::Colour(0xff1E2126),
        .bottomShadow = juce::Colour(0xff121417),
        .upperTop     = juce::Colour(0xff1E2126),
        .upperBot     = juce::Colour(0xff121417),
        .silkscreen   = juce::Colour(0xfff2f6fc),
        .type         = PedalVisualType::BB1X
    });

    oc2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff764A2E),
        .midBody      = juce::Colour(0xff633C24),
        .bottomShadow = juce::Colour(0xff4A2B18),
        .upperTop     = juce::Colour(0xff593520),
        .upperBot     = juce::Colour(0xff422615),
        .silkscreen   = juce::Colour(0xfff5e6d3),
        .type         = PedalVisualType::OC2
    });

    geb7ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffC9CBCF),
        .midBody      = juce::Colour(0xffBDBFC2),
        .bottomShadow = juce::Colour(0xff9EA1A6),
        .upperTop     = juce::Colour(0xffB6B8BC),
        .upperBot     = juce::Colour(0xff9EA1A6),
        .silkscreen   = juce::Colour(0xff1b1e23),
        .type         = PedalVisualType::GEB7
    });

    ceb3ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff688BA8),
        .midBody      = juce::Colour(0xff587A96),
        .bottomShadow = juce::Colour(0xff3E5A72),
        .upperTop     = juce::Colour(0xff4F6F8A),
        .upperBot     = juce::Colour(0xff3E5A72),
        .silkscreen   = juce::Colour(0xfff4f8fc),
        .type         = PedalVisualType::CEB3
    });

    ns1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffF0EFEA),
        .midBody      = juce::Colour(0xffE8E7E2),
        .bottomShadow = juce::Colour(0xffCFCFC8),
        .upperTop     = juce::Colour(0xffE8E7E2),
        .upperBot     = juce::Colour(0xffCFCFC8),
        .silkscreen   = juce::Colour(0xff1b1e23),
        .type         = PedalVisualType::NS1X
    });

    ge7ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffCCC8BF),
        .midBody      = juce::Colour(0xffC2BDB4),
        .bottomShadow = juce::Colour(0xffA39E95),
        .upperTop     = juce::Colour(0xffBDB8AF),
        .upperBot     = juce::Colour(0xffA39E95),
        .silkscreen   = juce::Colour(0xff1b1e23),
        .type         = PedalVisualType::GE7
    });
}

void BossBD2AudioProcessorEditor::paint(juce::Graphics& g)
{
    if (!bd2wChassisCache.isValid())
        buildChassisCaches();

    // 1. Dark studio pedalboard background
    {
        juce::ColourGradient studioBg(
            juce::Colour(0xff2a2f36), static_cast<float>(getWidth()) * 0.5f, static_cast<float>(getHeight()) * 0.38f,
            juce::Colour(0xff15181c), 0.0f, static_cast<float>(getHeight()),
            true);
        g.setGradientFill(studioBg);
        g.fillAll();
    }

    using PR  = BossBD2Sim::PedalRoute;
    using PID = BossBD2Sim::PedalID;
    const bool isChain    = (lastRoutingMode == static_cast<int>(PR::AllChain));
    constexpr float kTopH = 76.0f;
    const float pedScale  = isChain ? 0.42f : 0.90f;
    const float singleX   = (static_cast<float>(getWidth()) - 440.0f * pedScale) * 0.5f;
    const float singleOriginY = kTopH + (644.0f - 650.0f * pedScale) * 0.5f - 68.0f * pedScale;

    auto slotPedalOrigin = [&](int slotIdx) -> juce::Point<float>
    {
        const auto rect = getModularSlotRect(slotIdx);
        return {
            static_cast<float>(rect.getCentreX()) - 220.0f * pedScale,
            static_cast<float>(rect.getY()) - 72.0f * pedScale
        };
    };

    const auto& slots = lastSlotIds;

    // 2. Unified 2x4 Modular Pedalboard artwork + Patch cables when in CHAIN mode
    if (isChain && !ampViewOpen)
    {
        const juce::Rectangle<float> boardRect(14.0f, kTopH + 6.0f,
                                               static_cast<float>(getWidth()) - 28.0f,
                                               static_cast<float>(getHeight()) - kTopH - 14.0f);
        juce::ColourGradient deckGrad(
            juce::Colour(0xff2a303a), boardRect.getCentreX(), boardRect.getY() + 180.0f,
            juce::Colour(0xff14181e), boardRect.getX(), boardRect.getBottom(),
            true);
        g.setGradientFill(deckGrad);
        g.fillRoundedRectangle(boardRect, 14.0f);

        // Anodized horizontal aluminum rails for Top Row (Slots 3..0) & Bottom Row (Slots 7..4)
        constexpr float railYs[4] = { 160.0f, 304.0f, 472.0f, 616.0f };
        for (float ry : railYs)
        {
            juce::ColourGradient railGrad(
                juce::Colour(0xff383f4a), 0.0f, ry,
                juce::Colour(0xff1e2229), 0.0f, ry + 22.0f,
                false);
            g.setGradientFill(railGrad);
            g.fillRoundedRectangle(boardRect.getX() + 12.0f, ry, boardRect.getWidth() - 24.0f, 22.0f, 4.0f);
            g.setColour(juce::Colour(0x28ffffff));
            g.drawHorizontalLine(static_cast<int>(ry + 1.0f), boardRect.getX() + 14.0f, boardRect.getRight() - 14.0f);
        }

        // Outer metallic frame & corner hex bolts
        g.setColour(juce::Colour(0xff434b57));
        g.drawRoundedRectangle(boardRect, 14.0f, 2.0f);
        for (auto pt : { juce::Point<float>(28.0f, kTopH + 20.0f), juce::Point<float>(boardRect.getRight() - 14.0f, kTopH + 20.0f),
                         juce::Point<float>(28.0f, boardRect.getBottom() - 14.0f), juce::Point<float>(boardRect.getRight() - 14.0f, boardRect.getBottom() - 14.0f) })
        {
            g.setColour(juce::Colour(0xff6b7482));
            g.fillEllipse(pt.x - 4.0f, pt.y - 4.0f, 8.0f, 8.0f);
            g.setColour(juce::Colour(0xff14171c));
            g.drawEllipse(pt.x - 4.0f, pt.y - 4.0f, 8.0f, 8.0f, 1.0f);
        }

        auto drawPatchCable = [&](float x1, float x2, float jackY, bool curved)
        {
            juce::Path cable;
            cable.startNewSubPath(x1, jackY);
            if (curved)
            {
                cable.cubicTo(x1 - 10.0f, jackY + 18.0f,
                              x2 + 10.0f, jackY + 18.0f,
                              x2, jackY);
            }
            else
            {
                cable.lineTo(x2, jackY);
            }

            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cable, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cable, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0x33ffffff));
            g.strokePath(cable, juce::PathStrokeType(0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };

        auto drawGrommet = [&](float gx, float gy)
        {
            g.setColour(juce::Colour(0xff0b0d10));
            g.fillEllipse(gx - 9.0f, gy - 9.0f, 18.0f, 18.0f);
            g.setColour(juce::Colour(0xff3c434e));
            g.drawEllipse(gx - 9.0f, gy - 9.0f, 18.0f, 18.0f, 1.5f);
            g.setColour(juce::Colour(0xff050608));
            g.fillEllipse(gx - 5.0f, gy - 5.0f, 10.0f, 10.0f);
        };

        const float r0JackY = slotPedalOrigin(0).y + 322.0f * pedScale;
        const float r1JackY = slotPedalOrigin(4).y + 322.0f * pedScale;

        // Straight physical-bypass patch cable segment through any Empty slot
        for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
        {
            if (slots[static_cast<std::size_t>(s)] == PID::Empty)
            {
                const auto orig   = slotPedalOrigin(s);
                const float jackY = (s < 4) ? r0JackY : r1JackY;
                drawPatchCable(orig.x + 382.0f * pedScale, orig.x + 44.0f * pedScale, jackY, false);
            }
        }

        // Row 0 horizontal patch cables (Slot 0 -> Slot 1 -> Slot 2 -> Slot 3, R -> L)
        for (int s = 0; s < 3; ++s)
        {
            const auto rightOrig = slotPedalOrigin(s);     // upstream (more right)
            const auto leftOrig  = slotPedalOrigin(s + 1); // downstream (more left)
            drawPatchCable(leftOrig.x + 382.0f * pedScale, rightOrig.x + 44.0f * pedScale, r0JackY, true);
        }

        // Row 1 horizontal patch cables (Slot 4 -> Slot 5 -> Slot 6 -> Slot 7, R -> L)
        for (int s = 4; s < 7; ++s)
        {
            const auto rightOrig = slotPedalOrigin(s);
            const auto leftOrig  = slotPedalOrigin(s + 1);
            drawPatchCable(leftOrig.x + 382.0f * pedScale, rightOrig.x + 44.0f * pedScale, r1JackY, true);
        }

        // Input grommet -> Slot 0 (top-right), Row 0 Slot 3 -> grommet -> Row 1 Slot 4, Slot 7 -> output grommet
        {
            const float s0InX  = slotPedalOrigin(0).x + 382.0f * pedScale;
            const float grom0X = 934.0f;
            const float grom0Y = r0JackY - 36.0f;
            drawGrommet(grom0X, grom0Y);
            juce::Path cEntry;
            cEntry.startNewSubPath(grom0X, grom0Y);
            cEntry.cubicTo(grom0X, r0JackY - 12.0f, s0InX + 18.0f, r0JackY - 6.0f, s0InX, r0JackY);
            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cEntry, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cEntry, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            const float s3OutX = slotPedalOrigin(3).x + 44.0f * pedScale;
            const float grom1X = 46.0f;
            const float grom1Y = r0JackY + 46.0f;
            drawGrommet(grom1X, grom1Y);

            juce::Path cOut;
            cOut.startNewSubPath(s3OutX, r0JackY);
            cOut.cubicTo(s3OutX - 20.0f, r0JackY + 8.0f, grom1X, r0JackY + 22.0f, grom1X, grom1Y);
            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cOut, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cOut, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            const float s4InX  = slotPedalOrigin(4).x + 382.0f * pedScale;
            const float grom2X = 934.0f;
            const float grom2Y = r1JackY - 46.0f;
            drawGrommet(grom2X, grom2Y);

            if (lastFxLoopMode == 1)
            {
                // Highlight inter-row send/return grommets and draw discrete AMP SEND / AMP RETURN labels
                g.setColour(juce::Colour(0xffffb347));
                g.drawEllipse(grom1X - 10.5f, grom1Y - 10.5f, 21.0f, 21.0f, 1.5f);
                g.drawEllipse(grom2X - 10.5f, grom2Y - 10.5f, 21.0f, 21.0f, 1.5f);

                const juce::Rectangle<float> sendPill(18.0f, grom1Y + 13.0f, 68.0f, 15.0f);
                g.setColour(juce::Colour(0xe6291c0c));
                g.fillRoundedRectangle(sendPill, 4.0f);
                g.setColour(juce::Colour(0xffd89638));
                g.drawRoundedRectangle(sendPill, 4.0f, 1.0f);
                g.setColour(juce::Colour(0xffffe2a8));
                g.setFont(juce::Font(juce::FontOptions(8.8f).withStyle("Bold")));
                g.drawText("AMP SEND", sendPill.toNearestInt(), juce::Justification::centred, false);

                const juce::Rectangle<float> retPill(888.0f, grom2Y - 28.0f, 76.0f, 15.0f);
                g.setColour(juce::Colour(0xe6291c0c));
                g.fillRoundedRectangle(retPill, 4.0f);
                g.setColour(juce::Colour(0xffd89638));
                g.drawRoundedRectangle(retPill, 4.0f, 1.0f);
                g.setColour(juce::Colour(0xffffe2a8));
                g.drawText("AMP RETURN", retPill.toNearestInt(), juce::Justification::centred, false);
            }

            juce::Path cIn;
            cIn.startNewSubPath(grom2X, grom2Y);
            cIn.cubicTo(grom2X, r1JackY - 18.0f, s4InX + 16.0f, r1JackY - 6.0f, s4InX, r1JackY);
            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cIn, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cIn, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            const float s7OutX = slotPedalOrigin(7).x + 44.0f * pedScale;
            const float grom3X = 46.0f;
            const float grom3Y = r1JackY + 38.0f;
            drawGrommet(grom3X, grom3Y);

            juce::Path cExit;
            cExit.startNewSubPath(s7OutX, r1JackY);
            cExit.cubicTo(s7OutX - 20.0f, r1JackY + 6.0f, grom3X, r1JackY + 18.0f, grom3X, grom3Y);
            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cExit, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cExit, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 9V DC power daisy-chain hints at top of occupied slots
        for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
        {
            if (slots[static_cast<std::size_t>(s)] != PID::Empty)
            {
                const auto rect    = getModularSlotRect(s);
                const float cx     = static_cast<float>(rect.getCentreX());
                const float topY   = static_cast<float>(rect.getY());
                g.setColour(juce::Colour(0xff101216));
                g.fillRect(cx - 2.5f, topY - 12.0f, 5.0f, 14.0f);
                g.setColour(juce::Colour(0xff2b313a));
                g.fillRoundedRectangle(cx - 5.0f, topY - 9.0f, 10.0f, 7.0f, 2.0f);
            }
        }
    }

    // 3. Draw active pedal(s)
    auto drawTu3wDisplay = [&](float xOffset, float y0)
    {
        const float s   = pedScale;
        const float yOff = 22.0f;

        const bool tunerActive = !lastTu3Bypassed;
        const bool inTune = tunerActive && lastTu3HasSignal && std::abs(lastTu3Cents) < 4.5f;
        const bool flat   = tunerActive && lastTu3HasSignal && (lastTu3Cents < -4.5f);
        const bool sharp  = tunerActive && lastTu3HasSignal && (lastTu3Cents > 4.5f);

        // Top blue triangular arrows (> on left, < on right)
        auto drawArrow = [&](float cx, float cy, bool pointRight, bool lit)
        {
            juce::Path p;
            const float w = 13.0f * s;
            const float h = 7.5f * s;
            if (pointRight)
            {
                p.addTriangle(cx - w * 0.5f, cy - h, cx - w * 0.5f, cy + h, cx + w * 0.6f, cy);
            }
            else
            {
                p.addTriangle(cx + w * 0.5f, cy - h, cx + w * 0.5f, cy + h, cx - w * 0.6f, cy);
            }
            g.setColour(lit ? juce::Colour(0xff1e88ff) : juce::Colour(0x281e88ff));
            g.fillPath(p);
        };
        drawArrow(xOffset + 148.0f * s, y0 + (82.0f + yOff) * s, true,  inTune || flat);
        drawArrow(xOffset + 292.0f * s, y0 + (82.0f + yOff) * s, false, inTune || sharp);

        // Curved 21-segment LED arc (centered at x=220, y=330+yOff, radius=212)
        constexpr int numSegs = 21;
        int activeSeg = -1;
        if (tunerActive && lastTu3HasSignal)
            activeSeg = juce::jlimit(0, numSegs - 1, juce::roundToInt(((lastTu3Cents + 50.0f) / 100.0f) * (numSegs - 1)));

        const float arcCx = xOffset + 220.0f * s;
        const float arcCy = y0 + (330.0f + yOff) * s;
        const float arcR  = 212.0f * s;
        for (int i = 0; i < numSegs; ++i)
        {
            const float angle = -0.58f + (static_cast<float>(i) / static_cast<float>(numSegs - 1)) * 1.16f;
            const float lx    = arcCx + std::sin(angle) * arcR;
            const float ly    = arcCy - std::cos(angle) * arcR;
            const bool isCenter = (i == 10);
            const bool lit      = (i == activeSeg) || (!tunerActive && false);

            juce::Colour baseCol = isCenter ? juce::Colour(0xff2dff6e) : juce::Colour(0xffff3b30);
            g.setColour(lit ? baseCol : juce::Colour(0x26ffffff));
            g.fillRoundedRectangle(lx - 3.5f * s, ly - 6.0f * s, 7.0f * s, 12.0f * s, 1.5f * s);
            if (lit)
            {
                g.setColour(baseCol.withAlpha(0.45f));
                g.fillRoundedRectangle(lx - 5.5f * s, ly - 8.0f * s, 11.0f * s, 16.0f * s, 2.5f * s);
            }
        }

        // 7-segment Blue LED Note Display in center (between buttons)
        static constexpr const char* kNotes[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        static constexpr bool kHasSharp[12]     = { false, true, false, true, false, false, true, false, true, false, true, false };
        const bool hasNote = tunerActive && lastTu3HasSignal && lastTu3Note >= 0 && lastTu3Note < 12;
        const juce::String noteLetter = hasNote ? juce::String(kNotes[lastTu3Note]).substring(0, 1) : "-";
        const bool isSharp            = hasNote && kHasSharp[lastTu3Note];

        const float dispX = xOffset + 186.0f * s;
        const float dispY = y0 + (168.0f + yOff) * s;
        const float dispW = 68.0f * s;
        const float dispH = 66.0f * s;

        if (!tunerActive)
        {
            g.setColour(juce::Colour(0x281e88ff));
            g.setFont(juce::Font(juce::FontOptions(11.0f * s).withStyle("Bold")));
            g.drawText("OFF", juce::Rectangle<float>(dispX, dispY, dispW, dispH).toNearestInt(),
                       juce::Justification::centred, false);
            return;
        }

        const juce::Colour segBlue(0xff1e8eff);
        g.setColour(segBlue.withAlpha(0.25f));
        g.fillEllipse(dispX + 6.0f * s, dispY + 6.0f * s, dispW - 12.0f * s, dispH - 12.0f * s);

        g.setColour(segBlue);
        g.setFont(juce::Font(juce::FontOptions(52.0f * s).withStyle("Bold")));
        g.drawText(noteLetter, juce::Rectangle<float>(dispX, dispY, dispW, dispH).toNearestInt(),
                   juce::Justification::centred, false);

        if (isSharp)
        {
            g.fillEllipse(xOffset + 247.0f * s, y0 + (214.0f + yOff) * s, 6.0f * s, 6.0f * s);
        }
    };

    auto drawCp1xGainMeter = [&](float xOffset, float y0, float grValDb, bool isByp,
                                 int numLeds = 11, float meterStartX = 131.0f, float meterStep = 16.5f)
    {
        const float s      = pedScale;
        const float startX = xOffset + meterStartX * s;
        const float y      = y0 + (222.0f + 22.0f + 6.0f) * s;
        const float dotD   = 10.0f * s;
        const float step   = meterStep * s;

        // Boss CP-1X / BC-1X meter lights up from right (-1 dB) to left (-40 dB) as compression increases
        const float normGr = juce::jlimit(0.0f, 1.0f, grValDb / 14.0f);
        const int litCount = isByp
                                 ? 0
                                 : juce::jlimit(0, numLeds, juce::roundToInt(std::pow(normGr, 0.72f) * numLeds));

        for (int i = 0; i < numLeds; ++i)
        {
            const float lx = startX + static_cast<float>(i) * step;
            const bool lit = (i >= (numLeds - litCount));
            juce::Colour c = (i == 0) ? juce::Colour(0xffff3228)
                           : (i <= 3) ? juce::Colour(0xffff9f1c)
                                      : juce::Colour(0xff2eff6e);
            g.setColour(lit ? c : c.withAlpha(0.24f));
            g.fillEllipse(lx, y, dotD, dotD);
            if (lit)
            {
                g.setColour(c.withAlpha(0.55f));
                g.fillEllipse(lx - 2.0f * s, y - 2.0f * s, dotD + 4.0f * s, dotD + 4.0f * s);
            }
        }
    };

    auto drawRt2RotorDisplay = [&](float xOffset, float y0)
    {
        const float s  = pedScale;
        const float cx = xOffset + 220.0f * s;
        const float cy = y0 + (186.0f + 22.0f) * s;
        const float r  = 43.0f * s;
        const float innerR = r * 0.88f;

        // Outer machined glossy dark bezel & frosted optical dome base
        g.setColour(juce::Colour(0xff06070a));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff383e48));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.4f * s);
        g.setColour(juce::Colour(0x55000000));
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f * s);

        juce::ColourGradient domeBg(
            juce::Colour(0xff131928), cx, cy,
            juce::Colour(0xff05070c), cx, cy + innerR,
            true);
        g.setGradientFill(domeBg);
        g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path domeClip;
            domeClip.addEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
            g.reduceClipRegion(domeClip);

            if (!lastRt2Bypassed)
            {
                const float hornAng = lastRt2HornPhase * 2.0f * std::numbers::pi_v<float>;
                const float drumAng = lastRt2DrumPhase * 2.0f * std::numbers::pi_v<float>;

                auto drawRotorSpot = [&](float ang, float offsetFrac, float bloomFrac,
                                         juce::Colour coreCol, juce::Colour midCol)
                {
                    const float sx = cx + std::sin(ang) * (innerR * offsetFrac);
                    const float sy = cy - std::cos(ang) * (innerR * offsetFrac);
                    const float br = r * bloomFrac;

                    juce::ColourGradient bloom(
                        midCol.withAlpha(0.88f), sx, sy,
                        midCol.withAlpha(0.0f), sx + br, sy,
                        true);
                    bloom.addColour(0.32, coreCol.withAlpha(0.92f));
                    g.setGradientFill(bloom);
                    g.fillEllipse(sx - br, sy - br, br * 2.0f, br * 2.0f);

                    const float cr = br * 0.24f;
                    g.setColour(coreCol.interpolatedWith(juce::Colours::white, 0.45f).withAlpha(0.95f));
                    g.fillEllipse(sx - cr, sy - cr, cr * 2.0f, cr * 2.0f);
                };

                // 2 opposite Bass Drum blue glows (drumAng & drumAng + pi)
                drawRotorSpot(drumAng,                             0.48f, 0.64f, juce::Colour(0xff38a6ff), juce::Colour(0xff165ee0));
                drawRotorSpot(drumAng + std::numbers::pi_v<float>, 0.48f, 0.64f, juce::Colour(0xff38a6ff), juce::Colour(0xff165ee0));

                // 2 opposite Treble Horn red-magenta glows (hornAng & hornAng + pi)
                drawRotorSpot(hornAng,                             0.38f, 0.56f, juce::Colour(0xffff2e58), juce::Colour(0xffcc1042));
                drawRotorSpot(hornAng + std::numbers::pi_v<float>, 0.38f, 0.56f, juce::Colour(0xffff2e58), juce::Colour(0xffcc1042));
            }

            // Frosted optical dome specular reflection on upper edge
            juce::ColourGradient sheen(
                juce::Colour(0x3affffff), cx - innerR * 0.35f, cy - innerR * 0.85f,
                juce::Colour(0x00ffffff), cx, cy + innerR * 0.15f,
                false);
            g.setGradientFill(sheen);
            g.fillEllipse(cx - innerR * 0.85f, cy - innerR * 0.92f, innerR * 1.70f, innerR * 1.10f);
        }
    };

    auto drawRv6ModeStrip = [&](float xOffset, float yOffset)
    {
        const float s      = pedScale;
        const float yOff   = 22.0f;
        const float stripX = xOffset + 78.0f * s;
        const float stripY = yOffset + (240.0f + yOff) * s;
        const float stripW = 284.0f * s;
        const float cellW  = stripW / 5.0f;
        const int activeM  = juce::jlimit(0, 4, lastRv6Mode);

        const float cellX = stripX + static_cast<float>(activeM) * cellW;
        const float padX  = 3.0f * s;
        const juce::Rectangle<float> barRect(cellX + padX, stripY + 23.0f * s, cellW - padX * 2.0f, 5.5f * s);

        if (!lastRv6Bypassed)
        {
            g.setColour(juce::Colour(0xff44c4ff));
            g.fillRoundedRectangle(barRect, 2.5f * s);
            g.setColour(juce::Colour(0x66ffffff));
            g.fillRoundedRectangle(barRect.reduced(4.0f * s, 1.5f * s), 1.5f * s);
        }
        else
        {
            g.setColour(juce::Colour(0xff3e4652));
            g.fillRoundedRectangle(barRect, 2.5f * s);
        }
    };

    auto drawPedalSlot = [&](const juce::Image& cache, float xOffset, float yOffset, bool isBypassed,
                             float ledY, float ledX = 220.0f, bool compactLed = false,
                             juce::Colour activeLedCol = juce::Colour(0xffff3a2f))
    {
        g.setColour(juce::Colours::white);
        g.drawImage(cache,
                    juce::Rectangle<float>(xOffset, yOffset, 440.0f * pedScale, 764.0f * pedScale),
                    juce::RectanglePlacement::stretchToFit);

        drawCheckLed(g, xOffset + ledX * pedScale, yOffset + ledY * pedScale, isBypassed, compactLed, activeLedCol);
        g.setColour(juce::Colours::white);
    };

    const juce::Colour rt2LedCol = lastRt2SpeedFast ? juce::Colour(0xffff3a2f) : juce::Colour(0xff2dff6e);

    auto drawPedalById = [&](PID id, float px, float py)
    {
        switch (id)
        {
            case PID::TU3W:
                drawPedalSlot(tu3wChassisCache, px, py, lastTu3Bypassed, 101.0f, 202.0f);
                drawTu3wDisplay(px, py);
                break;
            case PID::XS1:
                drawPedalSlot(xs1ChassisCache, px, py, lastXs1Bypassed, 108.0f);
                break;
            case PID::CP1X:
                drawPedalSlot(cp1xChassisCache, px, py, lastCp1Bypassed, 104.0f);
                drawCp1xGainMeter(px, py, lastCp1GrDb, lastCp1Bypassed);
                break;
            case PID::MO2:
                drawPedalSlot(mo2ChassisCache, px, py, lastMo2Bypassed, 108.0f);
                break;
            case PID::BP1W:
                drawPedalSlot(bp1wChassisCache, px, py, lastBp1Bypassed, 110.0f);
                break;
            case PID::BD2W:
                drawPedalSlot(bd2wChassisCache, px, py, lastBd2Bypassed, 110.0f);
                break;
            case PID::PX1:
                drawPedalSlot(px1ChassisCache, px, py, lastPx1Bypassed, 112.0f, 220.0f, true);
                break;
            case PID::CE2W:
                drawPedalSlot(ce2wChassisCache, px, py, lastCe2Bypassed, 110.0f);
                break;
            case PID::DC2W:
                drawPedalSlot(dc2wChassisCache, px, py, lastDc2wBypassed, 110.0f);
                break;
            case PID::RT2:
                drawPedalSlot(rt2ChassisCache, px, py, lastRt2Bypassed, 108.0f, 220.0f, false, rt2LedCol);
                drawRt2RotorDisplay(px, py);
                break;
            case PID::DM2W:
                drawPedalSlot(dm2wChassisCache, px, py, lastDm2Bypassed, 110.0f);
                break;
            case PID::RV6:
                drawPedalSlot(rv6ChassisCache, px, py, lastRv6Bypassed, 104.0f);
                drawRv6ModeStrip(px, py);
                break;
            case PID::AC2:
                drawPedalSlot(ac2ChassisCache, px, py, lastAc2Bypassed, 104.0f);
                break;
            case PID::BC1X:
                drawPedalSlot(bc1xChassisCache, px, py, lastBc1xBypassed, 105.0f);
                drawCp1xGainMeter(px, py, lastBc1xGrDb, lastBc1xBypassed, 14, 120.0f, 14.5f);
                break;
            case PID::BB1X:
                drawPedalSlot(bb1xChassisCache, px, py, lastBb1xBypassed, 105.0f);
                break;
            case PID::OC2:
                drawPedalSlot(oc2ChassisCache, px, py, lastOc2Bypassed, 106.0f);
                break;
            case PID::GEB7:
                drawPedalSlot(geb7ChassisCache, px, py, lastGeb7Bypassed, 100.0f, 330.0f);
                break;
            case PID::CEB3:
                drawPedalSlot(ceb3ChassisCache, px, py, lastCeb3Bypassed, 105.0f);
                break;
            case PID::NS1X:
                drawPedalSlot(ns1xChassisCache, px, py, lastNs1xBypassed, 105.0f);
                drawCp1xGainMeter(px, py, std::min(lastNs1xRedDb, 60.0f) / 4.3f, lastNs1xBypassed, 11, 89.0f, 16.5f);
                break;
            case PID::GE7:
                drawPedalSlot(ge7ChassisCache, px, py, lastGe7Bypassed, 100.0f, 330.0f);
                break;
            case PID::Empty:
            case PID::Count:
            default:
                break;
        }
    };

    if (!ampViewOpen)
    {
        if (isChain)
        {
            for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
            {
                const auto id = slots[static_cast<std::size_t>(s)];
                if (id != PID::Empty)
                {
                    const auto orig = slotPedalOrigin(s);
                    drawPedalById(id, orig.x, orig.y);
                }
            }
        }
        else
        {
            const auto soloId = BossBD2Sim::routeIndexToPedalID(lastRoutingMode);
            drawPedalById(soloId, singleX, singleOriginY);

            juce::String soloReadout;
            juce::Colour soloBorder(0xff6b7482);
            switch (soloId)
            {
                case PID::TU3W: soloReadout = lastReadoutTu3;  soloBorder = juce::Colour(0xffffffff); break;
                case PID::XS1:  soloReadout = lastReadoutXs1;  soloBorder = juce::Colour(0xff4ca1de); break;
                case PID::CP1X: soloReadout = lastReadoutCp1;  soloBorder = juce::Colour(0xff67c2ff); break;
                case PID::MO2:  soloReadout = lastReadoutMo2;  soloBorder = juce::Colour(0xff6aa9cf); break;
                case PID::BP1W: soloReadout = lastReadoutBp1;  soloBorder = juce::Colour(0xffd6ccba); break;
                case PID::BD2W: soloReadout = lastReadoutBd2;  soloBorder = juce::Colour(0xfff5dc28); break;
                case PID::PX1:  soloReadout = lastReadoutPx1;  soloBorder = juce::Colour(0xff006bb6); break;
                case PID::CE2W: soloReadout = lastReadoutCe2;  soloBorder = juce::Colour(0xffffffff); break;
                case PID::DC2W: soloReadout = lastReadoutDc2w; soloBorder = juce::Colour(0xffc4a6f2); break;
                case PID::RT2:  soloReadout = lastReadoutRt2;  soloBorder = juce::Colour(0xffdbd2bc); break;
                case PID::DM2W: soloReadout = lastReadoutDm2;  soloBorder = juce::Colour(0xfff5dc28); break;
                case PID::RV6:  soloReadout = lastReadoutRv6;  soloBorder = juce::Colour(0xff929aa2); break;
                case PID::AC2:  soloReadout = lastReadoutAc2;  soloBorder = juce::Colour(0xffe5a72e); break;
                case PID::BC1X: soloReadout = lastReadoutBc1x; soloBorder = juce::Colour(0xff2bb872); break;
                case PID::BB1X: soloReadout = lastReadoutBb1x; soloBorder = juce::Colour(0xff8c96a4); break;
                case PID::OC2:  soloReadout = lastReadoutOc2;  soloBorder = juce::Colour(0xff9e633d); break;
                case PID::GEB7: soloReadout = lastReadoutGeb7; soloBorder = juce::Colour(0xff8d949e); break;
                case PID::CEB3: soloReadout = lastReadoutCeb3; soloBorder = juce::Colour(0xff7da4c4); break;
                case PID::NS1X: soloReadout = lastReadoutNs1x; soloBorder = juce::Colour(0xffc9ccd2); break;
                case PID::GE7:  soloReadout = lastReadoutGe7;  soloBorder = juce::Colour(0xffd0cdc4); break;
                case PID::Empty:
                case PID::Count:
                default:
                    break;
            }
            drawReadoutPill(g, static_cast<float>(getWidth()) * 0.5f, 697.0f, soloReadout, soloBorder);
        }
    }

    // 4. Redesigned Top Header (76 px: Row 1 = 36 px Navigation/Routing, Row 2 = 40 px Presets/Output)
    {
        g.setColour(juce::Colour(0xff1b1f25));
        g.fillRect(0, 0, getWidth(), 36);
        g.setColour(juce::Colour(0xff16191e));
        g.fillRect(0, 36, getWidth(), 40);
        g.setColour(juce::Colour(0xff2a303a));
        g.drawHorizontalLine(36, 0.0f, static_cast<float>(getWidth()));
        g.setColour(juce::Colour(0xff38404d));
        g.drawHorizontalLine(75, 0.0f, static_cast<float>(getWidth()));

        g.setColour(juce::Colour(0xff95a0b0));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("PEDAL:", 190, 6, 42, 24, juce::Justification::centredLeft, false);

        g.drawText("PRESET:", 10, 43, 46, 26, juce::Justification::centredLeft, false);
        g.drawText("TRIM:", 706, 43, 36, 26, juce::Justification::centredRight, false);

        const juce::String sign    = (lastTrimDb > 0.05f) ? "+" : "";
        const juce::String trimStr = sign + juce::String(lastTrimDb, 1) + " dB";
        g.setColour(juce::Colour(0xffe0e6ef));
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText(trimStr, 770, 43, 54, 26, juce::Justification::centred, false);

        // Active pedals badge (Row 2 far right)
        const int activeCount = std::max(0, lastActivePedalCount);
        const juce::Rectangle<float> activeBadge(864.0f, 43.0f, 106.0f, 26.0f);
        g.setColour(juce::Colour(0xff20252e));
        g.fillRoundedRectangle(activeBadge, 5.0f);
        g.setColour(activeCount > 0 ? juce::Colour(0xff366e4e) : juce::Colour(0xff333a45));
        g.drawRoundedRectangle(activeBadge, 5.0f, 1.0f);

        const float dotX = activeBadge.getX() + 10.0f;
        const float dotY = activeBadge.getCentreY() - 3.5f;
        g.setColour(activeCount > 0 ? juce::Colour(0xff34e27a) : juce::Colour(0xff525b68));
        g.fillEllipse(dotX, dotY, 7.0f, 7.0f);

        g.setColour(activeCount > 0 ? juce::Colour(0xffd6f7e3) : juce::Colour(0xff9aa4b2));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("ACTIVE: " + juce::String(activeCount) + "/8",
                   juce::Rectangle<int>(static_cast<int>(activeBadge.getX()) + 20, 43, 82, 26),
                   juce::Justification::centredLeft, false);
    }
}

void BossBD2AudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    if (dragHoverSlot >= 0 && dragHoverSlot < BossBD2Sim::kNumModularSlots)
    {
        const auto r = getModularSlotRect(dragHoverSlot).toFloat();
        g.setColour(juce::Colour(0x284ca1ff));
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(juce::Colour(0xff66b8ff));
        g.drawRoundedRectangle(r, 10.0f, 2.4f);
    }

    if (libraryOpen)
    {
        const int drawerX = getWidth() - 260;
        g.setColour(juce::Colour(0x46080b10));
        g.fillRect(0, 76, drawerX, getHeight() - 76);

        juce::ColourGradient drawerShadow(
            juce::Colour(0x00000000), static_cast<float>(drawerX - 24), 0.0f,
            juce::Colour(0x88000000), static_cast<float>(drawerX), 0.0f,
            false);
        g.setGradientFill(drawerShadow);
        g.fillRect(drawerX - 24, 76, 24, getHeight() - 76);
    }

    // Permanent subtle version badge in the bottom-right corner frame (BOARD / SOLO / AMP)
    {
        const juce::String verBadge = juce::String(JucePlugin_Name) + "  v" + juce::String(JucePlugin_VersionString);
        const juce::Rectangle<float> badgeRect(static_cast<float>(getWidth() - 216),
                                               static_cast<float>(getHeight() - 20),
                                               204.0f, 16.0f);
        g.setColour(juce::Colour(0xb80d1015));
        g.fillRoundedRectangle(badgeRect, 4.0f);
        g.setColour(juce::Colour(0x445a6778));
        g.drawRoundedRectangle(badgeRect, 4.0f, 0.8f);
        g.setColour(juce::Colour(0xff9aa6b8));
        g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
        g.drawText(verBadge, badgeRect.toNearestInt(), juce::Justification::centred, false);
    }

    // Non-blocking startup version banner overlay (~2.5 s visible + ~0.5 s fade-out, click-to-dismiss)
    if (startupBannerTicks > 0)
    {
        const float alpha = juce::jlimit(0.0f, 1.0f, static_cast<float>(startupBannerTicks) / 15.0f);
        const auto r      = getStartupBannerRect().toFloat();

        g.setColour(juce::Colour(0xff000000).withAlpha(0.55f * alpha));
        g.fillRoundedRectangle(r.translated(0.0f, 4.0f), 10.0f);

        juce::ColourGradient cardGrad(
            juce::Colour(0xff1c222c).withAlpha(0.95f * alpha), r.getX(), r.getY(),
            juce::Colour(0xff0f1319).withAlpha(0.96f * alpha), r.getX(), r.getBottom(),
            false);
        g.setGradientFill(cardGrad);
        g.fillRoundedRectangle(r, 10.0f);

        g.setColour(juce::Colour(0xffd4af37).withAlpha(0.82f * alpha));
        g.drawRoundedRectangle(r, 10.0f, 1.5f);
        g.setColour(juce::Colour(0xffffffff).withAlpha(0.14f * alpha));
        g.drawRoundedRectangle(r.reduced(2.0f), 8.5f, 0.8f);

        const juce::String titleLine = "BOSS WAZA PEDALBOARD \xe2\x80\x94 v" + juce::String(JucePlugin_VersionString);
#ifdef BOSS_BUILD_CODENAME
        const juce::String subLine   = juce::String::fromUTF8(BOSS_BUILD_CODENAME);
#else
        const juce::String subLine   = "Katana Artist Gen 3 \xe2\x80\xa2 Modular Board \xe2\x80\xa2 FX Loop";
#endif

        g.setColour(juce::Colour(0xfff5f8fc).withAlpha(alpha));
        g.setFont(juce::Font(juce::FontOptions(14.5f).withStyle("Bold")));
        g.drawText(titleLine,
                   juce::Rectangle<int>(static_cast<int>(r.getX()) + 14, static_cast<int>(r.getY()) + 9,
                                        static_cast<int>(r.getWidth()) - 28, 22),
                   juce::Justification::centred, false);

        g.setColour(juce::Colour(0xffe0be5b).withAlpha(0.95f * alpha));
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawText(subLine,
                   juce::Rectangle<int>(static_cast<int>(r.getX()) + 14, static_cast<int>(r.getY()) + 33,
                                        static_cast<int>(r.getWidth()) - 28, 20),
                   juce::Justification::centred, false);
    }
}

void BossBD2AudioProcessorEditor::resized()
{
    const bool isChain    = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    const bool hasMuteBtn = BossBD2Sim::StandaloneMuteBridge::isAvailable();

    // Row 1 (0..36 px): BOARD (8 SLOTS) + AMP + PEDAL selector + Bypass + PX-1 / OS / Standalone Mute / LIBRARY
    routeChainBtn.setBounds(10, 6, 118, 24);
    ampViewBtn.setBounds(132, 6, 52, 24);
    pedalPrevBtn.setBounds(234, 6, 22, 24);
    pedalSelectBtn.setBounds(258, 6, 166, 24);
    pedalNextBtn.setBounds(426, 6, 22, 24);
    topBypassBtn.setBounds(454, 6, 78, 24);

    if (hasMuteBtn)
    {
        px1PositionBtn.setBounds(602, 6, 84, 24);
        oversamplingBtn.setBounds(690, 6, 60, 24);
        muteLoopbackBtn.setBounds(754, 6, 84, 24);
        updateMuteLoopbackButton(false);
    }
    else
    {
        px1PositionBtn.setBounds(690, 6, 84, 24);
        oversamplingBtn.setBounds(778, 6, 60, 24);
    }
    libraryToggleBtn.setBounds(844, 6, 126, 24);

    // Row 2 (36..76 px): PRESET selector + SAVE + (...) + Quick AMP/CAB/FX LOOP pills + TRIM
    presetPrevBtn.setBounds(58, 43, 22, 26);
    presetNameBtn.setBounds(82, 43, 210, 26);
    presetNextBtn.setBounds(294, 43, 22, 26);
    presetSaveBtn.setBounds(320, 43, 54, 26);
    presetMenuBtn.setBounds(376, 43, 26, 26);

    ampTogglePillBtn.setBounds(412, 43, 78, 26);
    cabTogglePillBtn.setBounds(494, 43, 78, 26);
    fxLoopPillBtn.setBounds(576, 43, 126, 26);

    trimDownBtn.setBounds(744, 43, 24, 26);
    inputTrimSlider.setBounds(770, 42, 54, 28);
    trimUpBtn.setBounds(826, 43, 24, 26);

    navPrevPedalBtn.setBounds(36, 366, 44, 64);
    navNextPedalBtn.setBounds(900, 366, 44, 64);

    ampCabPanel.setBounds(0, 76, getWidth(), getHeight() - 76);

    // Modular 2x4 overlay slot cards, hover bars, and Library drawer
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const auto rect = getModularSlotRect(s);
        emptySlotCards[static_cast<std::size_t>(s)]->setBounds(rect);
        slotHoverBars[static_cast<std::size_t>(s)]->setBounds(rect.getCentreX() - 48, rect.getY() - 3, 96, 22);
    }
    libraryDrawer.setBounds(getWidth() - 260, 76, 260, getHeight() - 76);

    constexpr float kTopH = 76.0f;
    const float s         = isChain ? 0.42f : 0.90f;
    const float singleX   = (static_cast<float>(getWidth()) - 440.0f * s) * 0.5f;
    const float singleOriginY = kTopH + (644.0f - 650.0f * s) * 0.5f - 68.0f * s;

    const auto& pm = audioProcessor.getPresetManager();
    auto originFor = [&](BossBD2Sim::PedalID id) -> juce::Point<float>
    {
        if (!isChain)
            return { singleX, singleOriginY };

        const int slotIdx = pm.findPedalSlot(id);
        if (slotIdx < 0)
            return { -2000.0f, -2000.0f };

        const auto rect = getModularSlotRect(slotIdx);
        return {
            static_cast<float>(rect.getCentreX()) - 220.0f * s,
            static_cast<float>(rect.getY()) - 72.0f * s
        };
    };

    constexpr float yOff = 22.0f;
    auto placeScaled = [&](juce::Component& comp, float baseX, float baseY, float x, float y, float w, float h)
    {
        comp.setBounds(juce::roundToInt(baseX + x * s),
                       juce::roundToInt(baseY + (y + yOff) * s),
                       juce::roundToInt(w * s),
                       juce::roundToInt(h * s));
    };

    const auto tu3Orig = originFor(BossBD2Sim::PedalID::TU3W);
    const auto xs1Orig = originFor(BossBD2Sim::PedalID::XS1);
    const auto cp1Orig = originFor(BossBD2Sim::PedalID::CP1X);
    const auto mo2Orig = originFor(BossBD2Sim::PedalID::MO2);
    const auto bp1Orig = originFor(BossBD2Sim::PedalID::BP1W);
    const auto bd2Orig = originFor(BossBD2Sim::PedalID::BD2W);
    const auto px1Orig = originFor(BossBD2Sim::PedalID::PX1);
    const auto ce2Orig = originFor(BossBD2Sim::PedalID::CE2W);
    const auto dc2Orig = originFor(BossBD2Sim::PedalID::DC2W);
    const auto rt2Orig = originFor(BossBD2Sim::PedalID::RT2);
    const auto dm2Orig  = originFor(BossBD2Sim::PedalID::DM2W);
    const auto rv6Orig  = originFor(BossBD2Sim::PedalID::RV6);
    const auto ac2Orig  = originFor(BossBD2Sim::PedalID::AC2);
    const auto bc1xOrig = originFor(BossBD2Sim::PedalID::BC1X);
    const auto bb1xOrig = originFor(BossBD2Sim::PedalID::BB1X);
    const auto oc2Orig  = originFor(BossBD2Sim::PedalID::OC2);
    const auto geb7Orig = originFor(BossBD2Sim::PedalID::GEB7);
    const auto ceb3Orig = originFor(BossBD2Sim::PedalID::CEB3);
    const auto ns1xOrig = originFor(BossBD2Sim::PedalID::NS1X);
    const auto ge7Orig  = originFor(BossBD2Sim::PedalID::GE7);

    const float tu3X  = tu3Orig.x,  tu3Y  = tu3Orig.y;
    const float xs1X  = xs1Orig.x,  xs1Y  = xs1Orig.y;
    const float cp1X  = cp1Orig.x,  cp1Y  = cp1Orig.y;
    const float mo2X  = mo2Orig.x,  mo2Y  = mo2Orig.y;
    const float bp1X  = bp1Orig.x,  bp1Y  = bp1Orig.y;
    const float bd2X  = bd2Orig.x,  bd2Y  = bd2Orig.y;
    const float px1X  = px1Orig.x,  px1Y  = px1Orig.y;
    const float ce2X  = ce2Orig.x,  ce2Y  = ce2Orig.y;
    const float dc2X  = dc2Orig.x,  dc2Y  = dc2Orig.y;
    const float rt2X  = rt2Orig.x,  rt2Y  = rt2Orig.y;
    const float dm2X  = dm2Orig.x,  dm2Y  = dm2Orig.y;
    const float rv6X  = rv6Orig.x,  rv6Y  = rv6Orig.y;
    const float ac2X  = ac2Orig.x,  ac2Y  = ac2Orig.y;
    const float bc1xX = bc1xOrig.x, bc1xY = bc1xOrig.y;
    const float bb1xX = bb1xOrig.x, bb1xY = bb1xOrig.y;
    const float oc2X  = oc2Orig.x,  oc2Y  = oc2Orig.y;
    const float geb7X = geb7Orig.x, geb7Y = geb7Orig.y;
    const float ceb3X = ceb3Orig.x, ceb3Y = ceb3Orig.y;
    const float ns1xX = ns1xOrig.x, ns1xY = ns1xOrig.y;
    const float ge7X  = ge7Orig.x,  ge7Y  = ge7Orig.y;

    // XS-1 Poly Shifter Pedal Controls
    placeScaled(xs1BalanceSlider,     xs1X, xs1Y, 91.0f,  95.0f,  102.0f, 102.0f);
    placeScaled(xs1ShiftSlider,       xs1X, xs1Y, 243.0f, 95.0f,  102.0f, 102.0f);
    placeScaled(xs1SwitchModeSwitch,  xs1X, xs1Y, 126.0f, 224.0f, 32.0f, 15.0f);
    placeScaled(xs1DirectionSwitch,   xs1X, xs1Y, 270.0f, 224.0f, 48.0f, 16.0f);
    placeScaled(xs1FootswitchButton,  xs1X, xs1Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // MO-2 Multi Overtone Pedal Controls
    placeScaled(mo2BalanceSlider,     mo2X, mo2Y,  76.0f, 146.0f,  68.0f,  68.0f);
    placeScaled(mo2ToneSlider,        mo2X, mo2Y, 149.0f, 146.0f,  68.0f,  68.0f);
    placeScaled(mo2DetuneSlider,      mo2X, mo2Y, 222.0f, 146.0f,  68.0f,  68.0f);
    placeScaled(mo2ModeSlider,        mo2X, mo2Y, 295.0f, 146.0f,  68.0f,  68.0f);
    placeScaled(mo2FootswitchButton,  mo2X, mo2Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // PX-1 Plugout FX Pedal Controls
    placeScaled(px1P1Slider,         px1X, px1Y, 68.0f,  102.0f, 114.0f, 114.0f);
    placeScaled(px1P2Slider,         px1X, px1Y, 258.0f, 102.0f, 114.0f, 114.0f);
    placeScaled(px1P3Slider,         px1X, px1Y, 178.0f, 184.0f, 84.0f,  84.0f);
    placeScaled(px1Display,          px1X, px1Y, 82.0f,  378.0f, 276.0f, 94.0f);
    placeScaled(px1FootswitchButton, px1X, px1Y, 74.0f,  480.0f, 292.0f, 194.0f);

    // TU-3W Pedal Controls
    placeScaled(tu3wStreamBtn,        tu3X, tu3Y, 110.0f, 194.0f, 54.0f, 24.0f);
    placeScaled(tu3wFootswitchButton, tu3X, tu3Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // CP-1X Pedal Controls
    placeScaled(cp1xLevelSlider,      cp1X, cp1Y, 67.0f,  120.0f, 68.0f, 68.0f);
    placeScaled(cp1xAttackSlider,     cp1X, cp1Y, 144.0f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xRatioSlider,      cp1X, cp1Y, 221.0f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xCompSlider,       cp1X, cp1Y, 298.0f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xFootswitchButton, cp1X, cp1Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // BP-1W Pedal Controls
    placeScaled(bp1wModeSwitch,       bp1X, bp1Y, 196.0f, 171.0f, 48.0f, 16.0f);
    placeScaled(bp1wLevelSlider,      bp1X, bp1Y, 84.0f,  79.0f,  94.0f, 94.0f);
    placeScaled(bp1wGainSlider,       bp1X, bp1Y, 262.0f, 79.0f,  94.0f, 94.0f);
    placeScaled(bp1wFootswitchButton, bp1X, bp1Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // BD-2w Pedal Controls
    placeScaled(wazaSwitch,           bd2X, bd2Y, 204.0f, 104.0f, 32.0f, 15.0f);
    placeScaled(levelSlider,          bd2X, bd2Y, 84.0f,  102.0f, 94.0f, 94.0f);
    placeScaled(gainSlider,           bd2X, bd2Y, 262.0f, 102.0f, 94.0f, 94.0f);
    placeScaled(toneSlider,           bd2X, bd2Y, 185.0f, 182.0f, 70.0f, 70.0f);
    placeScaled(footswitchButton,     bd2X, bd2Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // CE-2w Pedal Controls
    placeScaled(ce2wModeSwitch,       ce2X, ce2Y, 196.0f, 130.0f, 48.0f, 16.0f);
    placeScaled(ce2wRateSlider,       ce2X, ce2Y, 84.0f,  119.0f, 94.0f, 94.0f);
    placeScaled(ce2wDepthSlider,      ce2X, ce2Y, 262.0f, 119.0f, 94.0f, 94.0f);
    placeScaled(ce2wFootswitchButton, ce2X, ce2Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // DC-2W Dimension C Pedal Controls (4 Tall Metallic Push Buttons + S/SDD-320 Slide Switch)
    placeScaled(dc2wModeSwitch,       dc2X, dc2Y, 204.0f, 236.0f, 32.0f, 15.0f);
    {
        static constexpr float kDc2BtnXs[4] = { 107.0f, 172.0f, 238.0f, 303.0f };
        for (int i = 0; i < 4; ++i)
            placeScaled(dc2wModeBtns[static_cast<std::size_t>(i)], dc2X, dc2Y,
                        kDc2BtnXs[i], 144.0f, 30.0f, 54.0f);
    }
    placeScaled(dc2wFootswitchButton, dc2X, dc2Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // RT-2 Rotary Ensemble Pedal Controls (Concentric Dual Knobs + Mode I/II/III + Speed)
    placeScaled(rt2DriveSlider,       rt2X, rt2Y,  84.0f,  98.0f, 96.0f, 96.0f);
    placeScaled(rt2LevelSlider,       rt2X, rt2Y, 105.0f, 119.0f, 54.0f, 54.0f);
    placeScaled(rt2SlowSlider,        rt2X, rt2Y, 260.0f,  98.0f, 96.0f, 96.0f);
    placeScaled(rt2FastSlider,        rt2X, rt2Y, 281.0f, 119.0f, 54.0f, 54.0f);
    placeScaled(rt2ModeSwitch,        rt2X, rt2Y, 108.0f, 224.0f, 48.0f, 16.0f);
    if (isChain)
    {
        const float cx = rt2X + 304.0f * s;
        const float cy = rt2Y + (237.0f + yOff) * s;
        const int w    = std::max(36, juce::roundToInt(72.0f * s));
        const int h    = std::max(14, juce::roundToInt(22.0f * s));
        rt2SpeedBtn.setBounds(juce::roundToInt(cx) - w / 2, juce::roundToInt(cy) - h / 2, w, h);
    }
    else
    {
        placeScaled(rt2SpeedBtn,      rt2X, rt2Y, 268.0f, 226.0f, 72.0f, 22.0f);
    }
    placeScaled(rt2FootswitchButton,  rt2X, rt2Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // DM-2w Pedal Controls
    placeScaled(dm2wModeSwitch,       dm2X, dm2Y, 204.0f, 104.0f, 32.0f, 15.0f);
    placeScaled(dm2wRepeatRateSlider, dm2X, dm2Y, 84.0f,  102.0f, 94.0f, 94.0f);
    placeScaled(dm2wIntensitySlider,  dm2X, dm2Y, 262.0f, 102.0f, 94.0f, 94.0f);
    placeScaled(dm2wEchoSlider,       dm2X, dm2Y, 185.0f, 182.0f, 70.0f, 70.0f);
    placeScaled(dm2wFootswitchButton, dm2X, dm2Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // RV-6 Digital Reverb Pedal Controls
    placeScaled(rv6ELevelSlider,      rv6X, rv6Y,  76.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6ToneSlider,        rv6X, rv6Y, 148.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6TimeSlider,        rv6X, rv6Y, 220.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6ModeSlider,        rv6X, rv6Y, 292.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6FootswitchButton,  rv6X, rv6Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // AC-2 Acoustic Simulator Pedal Controls (LEVEL, BODY, TOP, MODE)
    placeScaled(ac2LevelSlider,       ac2X, ac2Y,  76.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2BodySlider,        ac2X, ac2Y, 148.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2TopSlider,         ac2X, ac2Y, 220.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2ModeSlider,        ac2X, ac2Y, 292.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2FootswitchButton,  ac2X, ac2Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // BC-1X Bass Comp Pedal Controls (matches CP-1X 4-knob X-series layout)
    placeScaled(bc1xLevelSlider,      bc1xX, bc1xY,  67.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xReleaseSlider,    bc1xX, bc1xY, 144.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xRatioSlider,      bc1xX, bc1xY, 221.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xThresholdSlider,  bc1xX, bc1xY, 298.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xFootswitchButton, bc1xX, bc1xY,  74.0f, 434.0f, 292.0f, 238.0f);

    // BB-1X Bass Driver Pedal Controls (1st knob concentric LEVEL/BLEND, followed by LOW, HIGH, DRIVE)
    placeScaled(bb1xBlendSlider,      bb1xX, bb1xY,  66.0f, 119.0f,  70.0f,  70.0f);
    placeScaled(bb1xLevelSlider,      bb1xX, bb1xY,  81.0f, 134.0f,  40.0f,  40.0f);
    placeScaled(bb1xLowSlider,        bb1xX, bb1xY, 144.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bb1xHighSlider,       bb1xX, bb1xY, 221.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bb1xDriveSlider,      bb1xX, bb1xY, 298.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(bb1xFootswitchButton, bb1xX, bb1xY,  74.0f, 434.0f, 292.0f, 238.0f);

    // OC-2 Octave Pedal Controls (OCT 2, OCT 1, DIRECT LEVEL)
    placeScaled(oc2Oct2Slider,        oc2X,  oc2Y,   76.0f,  98.0f,  88.0f,  88.0f);
    placeScaled(oc2Oct1Slider,        oc2X,  oc2Y,  276.0f,  98.0f,  88.0f,  88.0f);
    placeScaled(oc2DirectSlider,      oc2X,  oc2Y,  183.0f, 188.0f,  74.0f,  74.0f);
    placeScaled(oc2FootswitchButton,  oc2X,  oc2Y,   74.0f, 434.0f, 292.0f, 238.0f);

    // GEB-7 Bass Equalizer Pedal Controls (7 bands + LEVEL vertical slider bank)
    placeScaled(geb7SliderBank,       geb7X, geb7Y,  92.0f,  92.0f, 272.0f, 212.0f);
    placeScaled(geb7FootswitchButton, geb7X, geb7Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // CEB-3 Bass Chorus Pedal Controls (E.LEVEL, LOW FILTER, RATE, DEPTH)
    placeScaled(ceb3ELevelSlider,     ceb3X, ceb3Y,  67.0f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3LowFilterSlider,  ceb3X, ceb3Y, 144.0f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3RateSlider,       ceb3X, ceb3Y, 221.0f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3DepthSlider,      ceb3X, ceb3Y, 298.0f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3FootswitchButton, ceb3X, ceb3Y,  74.0f, 434.0f, 292.0f, 238.0f);

    placeScaled(ge7SliderBank,        ge7X, ge7Y,    92.0f,  92.0f, 272.0f, 212.0f);
    placeScaled(ge7FootswitchButton,  ge7X, ge7Y,    74.0f, 434.0f, 292.0f, 238.0f);

    // NS-1X Noise Suppressor Controls (DAMP, THRESHOLD, DECAY, MODE; KEY pill outside metal plate)
    placeScaled(ns1xDampSlider,       ns1xX, ns1xY,  67.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xThresholdSlider,  ns1xX, ns1xY, 144.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xDecaySlider,      ns1xX, ns1xY, 221.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xModeSlider,       ns1xX, ns1xY, 298.0f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xKeyButton,        ns1xX, ns1xY,  74.0f, 412.0f,  64.0f,  18.0f);
    placeScaled(ns1xFootswitchButton, ns1xX, ns1xY,  74.0f, 434.0f, 292.0f, 238.0f);
}
