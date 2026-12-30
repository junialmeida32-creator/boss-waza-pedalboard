#include "PluginEditor.h"
#include "ResourcePaths.h"
#include "StandaloneMuteBridge.h"
#include "UI/ControlHelp.h"
#include "UI/BossHandelFont.h"
#include "UI/CaseTextures.h"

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
    // Bold crisp Pinterest-style rounded left arrow (matches DM-2 / CE-3 / CH-1 / CS-3)
    juce::Path p;
    p.startNewSubPath(tipX + 8.5f, cy - 6.2f);
    p.lineTo(tipX, cy);
    p.lineTo(tipX + 8.5f, cy + 6.2f);

    juce::Path shaft;
    shaft.startNewSubPath(tipX + 1.8f, cy);
    shaft.lineTo(tailX, cy);

    const juce::PathStrokeType stroke(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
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
    drawRoundedLeftArrow(g, 68.0f, 84.0f, 323.0f + yOffset);
    g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 315 + static_cast<int>(yOffset), 58, 16, juce::Justification::centredLeft, 1, 0.5f);
    drawIoBadgeBox(g, { 147.0f, 315.0f + yOffset, 18.0f, 16.0f }, "A", inkCol, badgeTextCol);

    g.setColour(inkCol);
    g.drawFittedText("ENTRADA", 268, 315 + static_cast<int>(yOffset), 54, 16, juce::Justification::centredRight, 1, 0.5f);
    drawIoBadgeBox(g, { 326.0f, 315.0f + yOffset, 18.0f, 16.0f }, "A", inkCol, badgeTextCol);
    g.setColour(inkCol);
    drawRoundedLeftArrow(g, 350.0f, 366.0f, 323.0f + yOffset);

    g.setColour(inkCol);
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("(MONO)", 110, 330 + static_cast<int>(yOffset), 52, 11, juce::Justification::centred, false);
    g.drawText("(MONO)", 286, 330 + static_cast<int>(yOffset), 52, 11, juce::Justification::centred, false);

    // Row B (bottom)
    g.setFont(juce::Font(juce::FontOptions(14.0f).withStyle("Bold")));
    drawRoundedLeftArrow(g, 68.0f, 84.0f, 347.0f + yOffset);
    g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 339 + static_cast<int>(yOffset), 58, 16, juce::Justification::centredLeft, 1, 0.5f);
    drawIoBadgeBox(g, { 147.0f, 339.0f + yOffset, 18.0f, 16.0f }, "B", inkCol, badgeTextCol);

    g.setColour(inkCol);
    g.drawFittedText("ENTRADA", 268, 339 + static_cast<int>(yOffset), 54, 16, juce::Justification::centredRight, 1, 0.5f);
    drawIoBadgeBox(g, { 326.0f, 339.0f + yOffset, 18.0f, 16.0f }, "B", inkCol, badgeTextCol);
    g.setColour(inkCol);
    drawRoundedLeftArrow(g, 350.0f, 366.0f, 347.0f + yOffset);
    g.setColour(inkCol);
}

void drawBossGeometricText(juce::Graphics& g,
                           const juce::String& text,
                           float x,
                           float y,
                           float capH,
                           float /*strokeW*/,
                           juce::Colour inkCol,
                           juce::Justification align = juce::Justification::centredLeft,
                           float boxW = 0.0f)
{
    BossBD2Sim::UI::HandelFont::drawText(g, text, x, y, capH, inkCol, align, boxW);
}

void drawBossBD2wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Drive de Blues", 70.0f, 350.0f + yOffset, 33.0f, inkColour, juce::Justification::centred, 300.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-BL",        74.0f, 396.0f + yOffset, 21.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossCE2wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Chorus", 70.0f, 345.0f + yOffset, 43.0f, inkColour, juce::Justification::centred, 300.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-CH",  74.0f, 397.0f + yOffset, 21.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossDM2wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Delay", 70.0f, 345.0f + yOffset, 43.0f, inkColour, juce::Justification::centred, 300.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-DL", 74.0f, 397.0f + yOffset, 21.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossTU3wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Afinador", 76.0f, 345.0f + yOffset, 23.0f, inkColour, juce::Justification::centredLeft, 288.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, juce::String::fromUTF8("Cromático"),     96.0f, 372.0f + yOffset, 24.0f, inkColour, juce::Justification::centredLeft, 268.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-AF",     74.0f, 400.0f + yOffset, 19.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossBP1wTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Booster /", 76.0f, 345.0f + yOffset, 23.0f, inkColour, juce::Justification::centredLeft, 288.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, juce::String::fromUTF8("Pré-amp"),   106.0f, 372.0f + yOffset, 24.0f, inkColour, juce::Justification::centredLeft, 258.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-BT",     74.0f, 400.0f + yOffset, 19.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossCP1XTypography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Compressor", 70.0f, 349.0f + yOffset, 34.0f, inkColour, juce::Justification::centred, 300.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-CP",      74.0f, 396.0f + yOffset, 21.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossPX1Typography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Plugout FX", 74.0f, 318.0f + yOffset, 26.0f, inkColour, juce::Justification::centred, 292.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-VT",       74.0f, 350.0f + yOffset, 17.5f, inkColour, juce::Justification::centredRight, 290.0f);
}

void drawBossXS1Typography(juce::Graphics& g, juce::Colour inkColour, float yOffset)
{
    BossBD2Sim::UI::HandelFont::drawText(g, "Transpositor", 78.0f, 345.0f + yOffset, 23.0f, inkColour, juce::Justification::centredLeft, 286.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, juce::String::fromUTF8("Polifônico"), 98.0f, 372.0f + yOffset, 24.0f, inkColour, juce::Justification::centredLeft, 266.0f);
    BossBD2Sim::UI::HandelFont::drawText(g, "J-TP",    74.0f, 400.0f + yOffset, 19.0f, inkColour, juce::Justification::centredRight, 290.0f);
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
    GE7,
    IR2,
    OD1,
    SD1,
    SD1w,
    IR200,
    Extra // drawn from ExtraPedalSpec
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
    const BossBD2Sim::ExtraPedalSpec* extra = nullptr;
};

juce::Image renderSteppedPedalImage(const ChassisTheme& theme)
{
    constexpr int w       = 440;
    constexpr int h       = 764;
    // The table-driven pedals are many: 2x is still sharper than the largest size on screen.
    const float scale    = theme.extra != nullptr ? 2.0f : 3.0f;
    constexpr float yOff = 22.0f;

    juce::Image img(juce::Image::ARGB, static_cast<int>(w * scale), static_cast<int>(h * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));

    // Transparent background (studio background is painted by PluginEditor::paint)

    // 1. Exact Pinterest Full-Bleed Colored Rounded Card (the card background IS the flat pedal color!)
    const juce::Rectangle<float> cardRect(12.0f, 44.0f + yOff, 416.0f, 678.0f);
    const juce::Colour flatBody = theme.midBody;
    {
        g.setColour(flatBody);
        g.fillRoundedRectangle(cardRect, 24.0f);
    }

    // 2. Clean contrasting upper control plate (aligned pixel-for-pixel with rubber footswitch column)
    {
        const bool hasContrastingPlate =
            (theme.type == PedalVisualType::XS1  || theme.type == PedalVisualType::DC2w ||
             theme.type == PedalVisualType::RT2);
        if (hasContrastingPlate)
        {
            const juce::Rectangle<float> upperPanel(74.0f, 58.0f + yOff, 292.0f, 224.0f);
            g.setColour(theme.upperTop);
            g.fillRoundedRectangle(upperPanel, 8.0f);
        }
    }

    // 3. Iconic clean trapezoidal horizontal step crease across middle shoulder (exact Pinterest DM-2/CE-3/CH-1/CS-3)
    {
        const float stepTop = 290.0f + yOff;
        const float stepBot = 310.0f + yOff;
        juce::Path stepBand;
        stepBand.startNewSubPath(70.0f, stepTop);
        stepBand.lineTo(370.0f, stepTop);
        stepBand.lineTo(386.0f, stepBot);
        stepBand.lineTo(54.0f, stepBot);
        stepBand.closeSubPath();

        g.setColour(flatBody.darker(0.14f));
        g.fillPath(stepBand);
    }

    // 4. Exact Pinterest Flat-Vector Chrome Side Jacks with Dark Inner Recess Notches
    auto drawSideJack = [&](float edgeX, float cy, bool isLeft, bool /*chromeStyle*/)
    {
        // Dark semicircular recess notch nestled cleanly at outer shoulder edge (zero overlap with arrows!)
        const float notchH = 26.0f;
        const float notchW = 7.0f;
        g.setColour(juce::Colour(0xff232528));
        if (isLeft)
            g.fillRoundedRectangle(edgeX - 0.5f, cy - notchH * 0.5f, notchW, notchH, 3.5f);
        else
            g.fillRoundedRectangle(edgeX - notchW + 0.5f, cy - notchH * 0.5f, notchW, notchH, 3.5f);

        // Tall clean white/silver washer flange right against the edge
        const float flangeW = 4.2f;
        const float flangeH = 38.0f;
        const float fx = isLeft ? (edgeX - flangeW) : edgeX;
        g.setColour(juce::Colour(0xfff4f6f8));
        g.fillRoundedRectangle(fx, cy - flangeH * 0.5f, flangeW, flangeH, 1.5f);

        // Horizontal-banded metallic silver 1/4" jack barrel extending outward into colored card margin
        const float barrelW = 9.0f;
        const float barrelH = 28.0f;
        const float bx = isLeft ? (fx - barrelW + 0.5f) : (fx + flangeW - 0.5f);
        const juce::Rectangle<float> barrel(bx, cy - barrelH * 0.5f, barrelW, barrelH);
        juce::ColourGradient metalGrad(
            juce::Colour(0xffe8ecf0), barrel.getX(), barrel.getY(),
            juce::Colour(0xff8e949c), barrel.getX(), barrel.getBottom(),
            false);
        metalGrad.addColour(0.22, juce::Colour(0xffffffff));
        metalGrad.addColour(0.50, juce::Colour(0xff4c5056));
        metalGrad.addColour(0.76, juce::Colour(0xffd2d6dc));
        g.setGradientFill(metalGrad);
        g.fillRoundedRectangle(barrel, 2.5f);
        g.setColour(juce::Colour(0x5522252a));
        g.drawRoundedRectangle(barrel, 2.5f, 0.8f);
    };

    // 5. Iconic flat-vector trapezoidal ridged thumbscrew at bottom center (inside card bottom!)
    // The X series has a bright one, to go with its chrome plate.
    const bool chromeSeries = theme.type == PedalVisualType::CP1X || theme.type == PedalVisualType::BC1X
                              || theme.type == PedalVisualType::NS1X || theme.type == PedalVisualType::BB1X
                              || (theme.extra != nullptr && theme.extra->plate == BossBD2Sim::kChromePlate);
    auto drawThumbscrew = [&](bool)
    {
        const float topY = 684.0f + yOff;
        const float botY = 708.0f + yOff;
        juce::Path trap;
        trap.startNewSubPath(195.0f, topY);
        trap.lineTo(245.0f, topY);
        trap.lineTo(240.0f, botY);
        trap.lineTo(200.0f, botY);
        trap.closeSubPath();

        if (chromeSeries)
        {
            juce::ColourGradient steel(juce::Colour(0xfff6f8fa), 195.0f, topY, juce::Colour(0xffb4bac1), 245.0f, botY, false);
            steel.addColour(0.45, juce::Colour(0xffd9dde2));
            g.setGradientFill(steel);
        }
        else
        {
            g.setColour(juce::Colour(0xff484a4e));
        }
        g.fillPath(trap);

        // Clean parallel vertical knurl ridges
        g.setColour(chromeSeries ? juce::Colour(0xff8b929a) : juce::Colour(0xff2c2e32));
        for (int r = 0; r < 8; ++r)
        {
            const float t  = (static_cast<float>(r) + 0.5f) / 8.0f;
            const float xT = 199.0f + t * 42.0f;
            const float xB = 203.0f + t * 34.0f;
            g.drawLine(xT, topY + 2.5f, xB, botY - 2.5f, 1.8f);
        }
        g.setColour(chromeSeries ? juce::Colour(0xff767d85) : juce::Colour(0xff2a2c30));
        g.strokePath(trap, juce::PathStrokeType(1.1f));
    };

    if (theme.type == PedalVisualType::PX1)
    {
        drawSideJack(52.0f, 326.0f + yOff, true, true);
        drawSideJack(52.0f, 362.0f + yOff, true, true);
        drawSideJack(388.0f, 322.0f + yOff, false, true);
        drawSideJack(388.0f, 358.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::XS1)
    {
        drawSideJack(52.0f,  326.0f + yOff, true, true);
        drawSideJack(388.0f, 322.0f + yOff, false, true);
        drawSideJack(388.0f, 360.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::DC2w || theme.type == PedalVisualType::RV6)
    {
        drawSideJack(52.0f,  322.0f + yOff, true, true);
        drawSideJack(52.0f,  358.0f + yOff, true, true);
        drawSideJack(388.0f, 322.0f + yOff, false, true);
        drawSideJack(388.0f, 358.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::RT2)
    {
        drawSideJack(52.0f,  322.0f + yOff, true, true);
        drawSideJack(52.0f,  358.0f + yOff, true, true);
        drawSideJack(374.0f, 250.0f + yOff, false, true);
        drawSideJack(388.0f, 322.0f + yOff, false, true);
        drawSideJack(388.0f, 358.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::TU3w)
    {
        drawSideJack(52.0f,  318.0f + yOff, true, true);
        drawSideJack(52.0f,  352.0f + yOff, true, true);
        drawSideJack(388.0f, 326.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.type == PedalVisualType::MO2 || theme.type == PedalVisualType::AC2 || theme.type == PedalVisualType::BB1X || theme.type == PedalVisualType::CEB3)
    {
        drawSideJack(52.0f,  322.0f + yOff, true, true);
        drawSideJack(52.0f,  358.0f + yOff, true, true);
        drawSideJack(388.0f, 326.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else if (theme.extra != nullptr && theme.extra->stereoOut)
    {
        drawSideJack(52.0f,  322.0f + yOff, true, true);
        drawSideJack(52.0f,  356.0f + yOff, true, true);
        drawSideJack(388.0f, 328.0f + yOff, false, true);
        drawThumbscrew(false);
    }
    else
    {
        drawSideJack(52.0f,  328.0f + yOff, true, true);
        drawSideJack(388.0f, 328.0f + yOff, false, true);
        drawThumbscrew(false);
    }

    // Silkscreen Graphics (crisp Helvetica Neue Bold CHECK label with generous breathing room above LED)
    g.setColour(theme.silkscreen);
    g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 12.0f, juce::Font::bold)));
    if (theme.type != PedalVisualType::OC2 && theme.type != PedalVisualType::CEB3) // these print their own, with no plate over this one
        g.drawFittedText("INDICADOR", 180, 60 + static_cast<int>(yOff), 80, 14, juce::Justification::centred, 1, 0.5f);

    if (theme.type == PedalVisualType::TU3w)
    {
        // Clean flat-vector matte-charcoal tuner bezel
        const juce::Rectangle<float> displayBox(68.0f, 58.0f + yOff, 304.0f, 214.0f);
        g.setColour(juce::Colour(0xff14161a));
        g.fillRoundedRectangle(displayBox, 8.0f);

        // 4 corner hex socket screws in recessed wells
        for (auto pt : { juce::Point<float>(83.0f, 74.0f + yOff), juce::Point<float>(357.0f, 74.0f + yOff),
                         juce::Point<float>(83.0f, 254.0f + yOff), juce::Point<float>(357.0f, 254.0f + yOff) })
        {
            g.setColour(juce::Colour(0xff090b0e));
            g.fillEllipse(pt.x - 8.0f, pt.y - 8.0f, 16.0f, 16.0f);
            g.setColour(juce::Colour(0xff2c323b));
            g.fillEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f);
            g.setColour(juce::Colour(0xff0e1014));
            g.fillEllipse(pt.x - 3.0f, pt.y - 3.0f, 6.0f, 6.0f);
            g.setColour(juce::Colour(0x3affffff));
            g.drawEllipse(pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f, 0.8f);
        }

        // Top CHECK label (to the right of top CHECK LED) & -50 / 0 / +50 scale
        g.setColour(juce::Colour(0xffedf1f7));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 213, 69 + static_cast<int>(yOff), 48, 14, juce::Justification::centredLeft, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText("-50", 78, 102 + static_cast<int>(yOff), 28, 13, juce::Justification::centredLeft, false);
        g.drawText("0", 210, 90 + static_cast<int>(yOff), 20, 12, juce::Justification::centred, false);
        g.drawText("+50", 334, 102 + static_cast<int>(yOff), 28, 13, juce::Justification::centredRight, false);

        // Curved translucent LED meter lens with frosted rim & segment dividers
        const float arcCx = 220.0f;
        const float arcCy = 326.0f + yOff;
        const float arcR  = 212.0f;
        juce::Path arcShell;
        arcShell.addCentredArc(arcCx, arcCy, arcR, arcR, 0.0f, -0.60f, 0.60f, true);
        g.setColour(juce::Colour(0x40cdd6e2));
        g.strokePath(arcShell, juce::PathStrokeType(21.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xff151920));
        g.strokePath(arcShell, juce::PathStrokeType(17.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path arcInnerHighlight;
        arcInnerHighlight.addCentredArc(arcCx, arcCy - 6.5f, arcR, arcR, 0.0f, -0.56f, 0.56f, true);
        g.setColour(juce::Colour(0x28ffffff));
        g.strokePath(arcInnerHighlight, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // 20 vertical segment dividers inside the translucent curved lens
        g.setColour(juce::Colour(0x55d8e0eb));
        for (int i = 0; i < 20; ++i)
        {
            const float angle = -0.551f + static_cast<float>(i) * (1.102f / 19.0f);
            const float x1 = arcCx + std::sin(angle) * (arcR - 7.5f);
            const float y1 = arcCy - std::cos(angle) * (arcR - 7.5f);
            const float x2 = arcCx + std::sin(angle) * (arcR + 7.5f);
            const float y2 = arcCy - std::cos(angle) * (arcR + 7.5f);
            g.drawLine(x1, y1, x2, y2, 1.0f);
        }

        // Curved mode labels under the translucent arc: "3 2 b BASS  6 5 4 3 2 b GUITAR  2 b CHROMATIC"
        g.setColour(juce::Colour(0xffe6ecf5));
        struct ArcModeMark { float angle; const char* text; float fontSize; };
        static constexpr ArcModeMark kModeMarks[] = {
            { -0.49f, "3",         7.6f },
            { -0.44f, "2",         7.6f },
            { -0.39f, "b",         7.6f },
            { -0.30f, "BAIXO",     7.0f },
            { -0.19f, "6",         7.6f },
            { -0.14f, "5",         7.6f },
            { -0.09f, "4",         7.6f },
            { -0.04f, "3",         7.6f },
            {  0.01f, "2",         7.6f },
            {  0.06f, "b",         7.6f },
            {  0.17f, "GUITARRA",  6.2f },
            {  0.27f, "2",         7.6f },
            {  0.32f, "b",         7.6f },
            {  0.45f, "CROM\xC3\x81TICO", 7.4f }
        };
        for (const auto& m : kModeMarks)
        {
            juce::Graphics::ScopedSaveState ss(g);
            const float rLabel = arcR - 18.5f;
            const float lx = arcCx + std::sin(m.angle) * rLabel;
            const float ly = arcCy - std::cos(m.angle) * rLabel;
            g.addTransform(juce::AffineTransform::rotation(m.angle, lx, ly));
            g.setFont(juce::Font(juce::FontOptions(m.fontSize).withStyle("Bold")));
            g.drawText(juce::String::fromUTF8(m.text), juce::roundToInt(lx - 28.0f), juce::roundToInt(ly - 6.0f), 56, 12, juce::Justification::centred, false);
        }

        // Left button label: STREAM/CENT + sun icon + (PRESS & HOLD)
        g.setColour(juce::Colour(0xffe6ecf5));
        g.setFont(juce::Font(juce::FontOptions(8.4f).withStyle("Bold")));
        g.drawFittedText("FLUXO/CENT", 88, 165 + static_cast<int>(yOff), 84, 11, juce::Justification::centred, 1, 0.5f);
        // Sun icon for High-Brightness
        {
            const float sx = 96.0f, sy = 181.5f + yOff;
            g.drawEllipse(sx - 2.3f, sy - 2.3f, 4.6f, 4.6f, 1.0f);
            for (int r = 0; r < 8; ++r)
            {
                const float a = static_cast<float>(r) * 0.785398f;
                g.drawLine(sx + std::cos(a) * 3.3f, sy + std::sin(a) * 3.3f,
                           sx + std::cos(a) * 4.8f, sy + std::sin(a) * 4.8f, 0.9f);
            }
        }
        g.setFont(juce::Font(juce::FontOptions(7.2f).withStyle("Bold")));
        g.drawFittedText("(APERTE E SEGURE)", 101, 176 + static_cast<int>(yOff), 74, 11, juce::Justification::centredLeft, 1, 0.5f);

        // Right button label: MODE
        g.setFont(juce::Font(juce::FontOptions(8.8f).withStyle("Bold")));
        g.drawFittedText("MODO", 272, 172 + static_cast<int>(yOff), 60, 12, juce::Justification::centred, 1, 0.5f);

        // "-#" indicator next to 7-segment display
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText("-#", 242, 224 + static_cast<int>(yOff), 20, 12, juce::Justification::centred, false);

        // Bottom PITCH calibration bar: ▼ ─── PITCH ─── ▲
        {
            const float py = 250.0f + yOff;
            juce::Path triDown;
            triDown.addTriangle(130.0f, py - 3.0f, 138.0f, py - 3.0f, 134.0f, py + 4.0f);
            g.fillPath(triDown);
            g.fillRect(144.0f, py - 0.8f, 42.0f, 1.6f);
            g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
            g.drawFittedText(juce::String::fromUTF8("AFINAÇÃO"), 188, static_cast<int>(py - 6.0f), 64, 12, juce::Justification::centred, 1, 0.5f);
            g.fillRect(254.0f, py - 0.8f, 42.0f, 1.6f);
            juce::Path triUp;
            triUp.addTriangle(302.0f, py + 4.0f, 310.0f, py + 4.0f, 306.0f, py - 3.0f);
            g.fillPath(triUp);
        }

        // Middle body jacks: OUTPUT, BYPASS (left), INPUT (right)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 300.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 293 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 326.0f + yOff);
        g.drawFittedText("DESVIO", 87, 319 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);

        g.drawFittedText("ENTRADA", 296, 303 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 310.0f + yOff);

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
        g.drawFittedText("VOLUME", 84, 192 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("GANHO", 262, 192 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);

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
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossBP1wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::CP1X)
    {
        // Mirror-chrome control plate, as on the whole X series
        BossBD2Sim::UI::drawChromePlate(g, { 66.0f, 58.0f + yOff, 308.0f, 224.0f });

        const juce::Colour plateInk(0xff101418);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.5f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 180, 61 + static_cast<int>(yOff), 80, 13, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawFittedText("VOLUME",  70,  102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("ATAQUE", 147, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("TAXA",  224, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText(juce::String::fromUTF8("COMPRESSÃO"),   301, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);

        // Reference dots around the 4 inline knobs (symmetric centers: 104.5, 181.5, 258.5, 335.5)
        for (float kx : { 104.5f, 181.5f, 258.5f, 335.5f })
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
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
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
        g.drawFittedText("VOLUME", 84, 206 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("GANHO", 262, 206 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        drawThreeReferenceDots(g, { 131.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        g.drawFittedText("TOM", 185, 164 + static_cast<int>(yOff), 70, 16, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossBD2wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::CE2w)
    {
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("S   CE-1   V", 174, 112 + static_cast<int>(yOff), 92, 14, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawFittedText("VELOCIDADE", 84, 224 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("PROFUNDIDADE", 262, 224 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        drawThreeReferenceDots(g, { 131.0f, 166.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 166.0f + yOff }, 52.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossCE2wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::XS1)
    {
        // Left knob: BALANCE + 3 reference dots + TOGGLE / MOMENT labels below micro-switch (center 144)
        drawThreeReferenceDots(g, { 144.0f, 146.0f + yOff }, 48.0f, theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawFittedText(juce::String::fromUTF8("EQUILÍBRIO"), 96, 200 + static_cast<int>(yOff), 96, 15, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(8.2f).withStyle("Bold")));
        g.drawFittedText("ALTERNA", 86, 241 + static_cast<int>(yOff), 48, 11, juce::Justification::centredRight, 1, 0.5f);
        g.drawFittedText("MOMENTO", 152, 241 + static_cast<int>(yOff), 52, 11, juce::Justification::centredLeft, 1, 0.5f);

        // Right knob: SHIFT 10-position SEMITONE (1..7) + filled silver OCT (1..3) scale (center 296)
        {
            const float sx = 296.0f;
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
                g.drawFittedText("SEMITOM", juce::roundToInt(lx - 26.0f), juce::roundToInt(ly - 5.0f), 52, 10, juce::Justification::centred, 1, 0.5f);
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
                g.drawFittedText("OIT.", juce::roundToInt(lx - 14.0f), juce::roundToInt(ly - 5.0f), 28, 10, juce::Justification::centred, 1, 0.5f);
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
        g.drawFittedText("INTERVALO", 246, 200 + static_cast<int>(yOff), 96, 15, juce::Justification::centred, 1, 0.5f);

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
            g.drawFittedText("DESAFINAR", 268, 241 + static_cast<int>(yOff), 52, 11, juce::Justification::centred, 1, 0.5f);
        }

        // Blue central strip: OUTPUT <-, INPUT <-, CTL/EXP <- and Poly Shifter XS-1 logo
        const juce::Colour stripCol(0xffe6eef5);
        g.setColour(stripCol);
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("ENTRADA", 304, 321 + static_cast<int>(yOff), 46, 13, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 327.5f + yOff);

        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("CTL/EXP", 292, 339 + static_cast<int>(yOff), 58, 13, juce::Justification::centredRight, false);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 345.5f + yOff);

        // Central Boss geometric rounded typography: "Poly" / "Shifter" / "J-TP"
        drawBossXS1Typography(g, stripCol, yOff);
    }
    else if (theme.type == PedalVisualType::DM2w)
    {
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawText("S", 184, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredRight, false);
        g.drawText("C", 238, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredLeft, false);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawFittedText("TEMPO", 80, 206 + static_cast<int>(yOff), 102, 16, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText(juce::String::fromUTF8("REPETIÇÕES"), 258, 206 + static_cast<int>(yOff), 102, 16, juce::Justification::centred, 1, 0.5f);
        drawThreeReferenceDots(g, { 131.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions(12.5f).withStyle("Bold")));
        g.drawFittedText("ECO", 185, 164 + static_cast<int>(yOff), 70, 16, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossDM2wTypography(g, theme.silkscreen, yOff);
    }
    else if (theme.type == PedalVisualType::RV6)
    {
        // Clean flat-vector matte-charcoal control plate (exact Pinterest aesthetic)
        const juce::Rectangle<float> rvPlate(68.0f, 58.0f + yOff, 304.0f, 224.0f);
        g.setColour(juce::Colour(0xff2b2d30));
        g.fillRoundedRectangle(rvPlate, 8.0f);

        const juce::Colour rvInk = theme.silkscreen;
        g.setColour(rvInk);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.5f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 180, 61 + static_cast<int>(yOff), 80, 13, juce::Justification::centred, 1, 0.5f);

        // 4 inline knob headers above E.LEVEL / TONE / TIME / MODE (symmetric centers: 112, 184, 256, 328)
        g.setFont(juce::Font(juce::FontOptions(11.2f).withStyle("Bold")));
        g.drawFittedText("MISTURA", 79,  117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("TOM",    151, 117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("TEMPO",    223, 117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("MODO",    295, 117 + static_cast<int>(yOff), 66, 14, juce::Justification::centred, 1, 0.5f);

        // Reference dots around E.LEVEL / TONE / TIME knobs
        for (float kx : { 112.0f, 184.0f, 256.0f })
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
            const float mx = 328.0f;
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

        static constexpr const char* kRv6ModeShort[5] = { "SALA", "SAL\xC3\x83O", "PLACA", "MOLA", "SHIMMER" };
        g.setFont(juce::Font(juce::FontOptions(9.4f).withStyle("Bold")));
        const float cellW = modeStrip.getWidth() / 5.0f;
        for (int m = 0; m < 5; ++m)
        {
            g.setColour(rvInk.withAlpha(0.78f));
            g.drawFittedText(juce::String::fromUTF8(kRv6ModeShort[m]),
                             juce::roundToInt(modeStrip.getX() + static_cast<float>(m) * cellW + 1.0f),
                             juce::roundToInt(modeStrip.getY() + 4.0f),
                             juce::roundToInt(cellW - 2.0f),
                             16,
                             juce::Justification::centred,
                             1,
                             0.78f);
        }

        // Titanium central strip (high-contrast dark ink): dual stereo I/O + Reverb / RV-6
        const juce::Colour stripInk(0xff232528);
        drawStereoDualIoSilkscreen(g, stripInk, juce::Colour(0xff8c939b), yOff);

        drawBossGeometricText(g, "Reverb", 74.0f, 360.0f + yOff, 34.0f, 5.2f, stripInk, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-RV",   74.0f, 399.0f + yOff, 19.0f, 3.2f, stripInk, juce::Justification::centredRight, 290.0f);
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
        g.drawFittedText("SELETOR DE MODO", 142, 206 + static_cast<int>(yOff), 156, 16, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        g.drawText("S", 166, 235 + static_cast<int>(yOff), 30, 16, juce::Justification::centredRight, false);
        g.drawText("SDD-320", 242, 235 + static_cast<int>(yOff), 78, 16, juce::Justification::centredLeft, false);

        // Lavender central strip (high-contrast dark black ink): dual stereo I/O + Dimension C DC-2w
        const juce::Colour stripInk(0xff232528);
        drawStereoDualIoSilkscreen(g, stripInk, juce::Colour(0xffb28ce8), yOff);

        drawBossGeometricText(g, "Dimension C", 74.0f, 362.0f + yOff, 29.0f, 4.6f, stripInk, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-DM",       74.0f, 399.0f + yOff, 19.0f, 3.2f, stripInk, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::RT2)
    {
        // Upper matte black panel (crisp white ink): dual concentric labels, MODE I II III, SPEED <-
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("VOLUME", 78,  75 + static_cast<int>(yOff), 44, 13, juce::Justification::centredRight, 1, 0.5f);
        drawConcentricKnobLegendIcon(g, 132.0f, 81.5f + yOff, theme.silkscreen);
        g.drawFittedText("DRIVE", 142, 75 + static_cast<int>(yOff), 46, 13, juce::Justification::centredLeft, 1, 0.88f);

        g.drawFittedText(juce::String::fromUTF8("RÁPIDO"),  254, 75 + static_cast<int>(yOff), 44, 13, juce::Justification::centredRight, 1, 0.5f);
        drawConcentricKnobLegendIcon(g, 308.0f, 81.5f + yOff, theme.silkscreen);
        g.drawFittedText("LENTO",  318, 75 + static_cast<int>(yOff), 46, 13, juce::Justification::centredLeft, 1, 0.5f);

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
        g.drawFittedText("MODO", 96, 205 + static_cast<int>(yOff), 72, 14, juce::Justification::centred, 1, 0.5f);
        g.setFont(juce::Font(juce::FontOptions("Times New Roman", 12.5f, juce::Font::bold)));
        g.drawText("I",   105, 244 + static_cast<int>(yOff), 18, 13, juce::Justification::centred, false);
        g.drawText("II",  123, 244 + static_cast<int>(yOff), 18, 13, juce::Justification::centred, false);
        g.drawText("III", 141, 244 + static_cast<int>(yOff), 18, 13, juce::Justification::centred, false);

        // Lower-right SPEED <- jack indicator below interactive Speed button
        g.setFont(juce::Font(juce::FontOptions(12.8f).withStyle("Bold")));
        g.drawFittedText("VELOCIDADE", 258, 252 + static_cast<int>(yOff), 64, 15, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 326.0f, 346.0f, 259.5f + yOff);

        // Champagne central strip (high-contrast dark black ink): dual stereo I/O + staggered Rotary Ensemble RT-2
        const juce::Colour stripInk(0xff232528);
        drawStereoDualIoSilkscreen(g, stripInk, juce::Colour(0xffd8ceb8), yOff);

        drawBossGeometricText(g, "Caixa",   76.0f,  362.0f + yOff, 21.0f, 4.0f, stripInk);
        drawBossGeometricText(g, "Rotativa", 132.0f, 384.0f + yOff, 21.0f, 4.0f, stripInk, juce::Justification::centredLeft, 232.0f);
        drawBossGeometricText(g, "J-RT",     74.0f,  408.0f + yOff, 17.5f, 3.1f, stripInk, juce::Justification::centredRight, 290.0f);

        g.setColour(stripInk);
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawFittedText(juce::String::fromUTF8("LENTO/RÁPIDO: SEGURE"), 76, 413 + static_cast<int>(yOff), 144, 15, juce::Justification::centredLeft, 1, 0.5f);
    }
    else if (theme.type == PedalVisualType::MO2)
    {
        // Clean flat-vector champagne-silver control faceplate
        const juce::Rectangle<float> metalPlate(68.0f, 58.0f + yOff, 304.0f, 224.0f);
        g.setColour(juce::Colour(0xffdcd9d2));
        g.fillRoundedRectangle(metalPlate, 8.0f);

        // Redraw crisp CHECK label on top of metal faceplate
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.5f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 180, 61 + static_cast<int>(yOff), 80, 13, juce::Justification::centred, 1, 0.5f);

        // Knob labels above the 4 edge-to-edge 68x68 champagne-cap knobs (centers 110, 183, 256, 329)
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        g.drawFittedText(juce::String::fromUTF8("EQUILÍBRIO"), 74,  120 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("TOM",    147, 120 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("DESAFINAR",  220, 120 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("MODO",    293, 102 + static_cast<int>(yOff), 72, 15, juce::Justification::centred, 1, 0.5f);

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
        g.drawFittedText("EFEITO", 116, 217 + static_cast<int>(yOff), 34, 15, juce::Justification::centred, 1, 0.5f);

        // Bright sky-steel blue central strip: OUTPUT [B] / OUTPUT [A] (MONO) / INPUT
        const juce::Colour badgeText(0xff6fb2d8);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(14.5f).withStyle("Bold")));

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 325.5f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 81, 317 + static_cast<int>(yOff), 61, 17, juce::Justification::centredLeft, 1, 0.5f);
        drawIoBadgeBox(g, { 144.0f, 317.0f + yOff, 19.0f, 17.0f }, "B", theme.silkscreen, badgeText);

        g.setColour(theme.silkscreen);
        g.drawFittedText("ENTRADA", 278, 317 + static_cast<int>(yOff), 62, 17, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 346.0f, 364.0f, 325.5f + yOff);

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 81, 340 + static_cast<int>(yOff), 61, 17, juce::Justification::centredLeft, 1, 0.5f);
        drawIoBadgeBox(g, { 144.0f, 340.0f + yOff, 19.0f, 17.0f }, "A", theme.silkscreen, badgeText);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("(MONO)", 166, 343 + static_cast<int>(yOff), 58, 14, juce::Justification::centredLeft, false);

        // Bolder staggered Multi Overtone MO-2 logo
        drawBossGeometricText(g, "Multi",    76.0f,  358.0f + yOff, 22.0f, 4.1f, theme.silkscreen);
        drawBossGeometricText(g, juce::String::fromUTF8("Harmônicos"), 118.0f, 380.0f + yOff, 22.0f, 4.1f, theme.silkscreen, juce::Justification::centredLeft, 246.0f);
        drawBossGeometricText(g, "J-HM",     74.0f,  404.0f + yOff, 18.0f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::AC2)
    {
        // AC-2 Acoustic Simulator: clean flat-vector matte-charcoal control plate
        const juce::Rectangle<float> acPlate(68.0f, 58.0f + yOff, 304.0f, 224.0f);
        g.setColour(juce::Colour(0xff2b2d30));
        g.fillRoundedRectangle(acPlate, 8.0f);

        const juce::Colour acPlateInk(0xfff4f7fb);
        const juce::Colour acInk = theme.silkscreen;
        g.setColour(acPlateInk);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.0f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 180, 60 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        // 4 inline knob headers above LEVEL / BODY / TOP / MODE (symmetric centers: 112, 184, 256, 328)
        g.setFont(juce::Font(juce::FontOptions(11.8f).withStyle("Bold")));
        g.drawFittedText("VOLUME", 79,  117 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("CORPO",  151, 117 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("BRILHO",   223, 117 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("MODO",  295, 102 + static_cast<int>(yOff), 66, 15, juce::Justification::centred, 1, 0.5f);

        // 4 MODE radial tick labels around MODE rotary switch (STANDARD, JUMBO, ENHANCE, PIEZO)
        {
            const float mx = 328.0f;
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
            g.drawFittedText(juce::String::fromUTF8("PADRÃO"), 277, 218 + static_cast<int>(yOff), 48, 11, juce::Justification::centredLeft, 1, 0.5f);
            g.drawText("JUMBO",    277, 130 + static_cast<int>(yOff), 42, 11, juce::Justification::centredLeft, false);
            g.drawFittedText("REALCE",  325, 130 + static_cast<int>(yOff), 46, 11, juce::Justification::centredRight, 1, 0.5f);
            g.drawText("PIEZO",    329, 218 + static_cast<int>(yOff), 42, 11, juce::Justification::centredRight, false);
        }

        // Reference dots around LEVEL / TOP / BODY knobs
        for (float kx : { 112.0f, 184.0f, 256.0f })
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
        g.drawFittedText(juce::String::fromUTF8("SAÍDA GUITARRA"), 82, 317 + static_cast<int>(yOff), 82, 16, juce::Justification::centredLeft, 1, 0.5f);

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 82, 340 + static_cast<int>(yOff), 82, 16, juce::Justification::centredLeft, 1, 0.5f);

        g.drawFittedText("ENTRADA", 282, 326 + static_cast<int>(yOff), 60, 16, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 348.0f, 364.0f, 334.0f + yOff);

        drawBossGeometricText(g, "Simulador",  76.0f,  356.0f + yOff, 22.0f, 4.0f, acInk, juce::Justification::centredLeft, 288.0f);
        drawBossGeometricText(g, juce::String::fromUTF8("de Violão"), 110.0f, 379.0f + yOff, 22.0f, 4.0f, acInk, juce::Justification::centredLeft, 254.0f);
        drawBossGeometricText(g, "J-VL",      74.0f,  403.0f + yOff, 18.0f, 3.2f, acInk, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::BC1X)
    {
        // Mirror-chrome control plate, as on the whole X series
        BossBD2Sim::UI::drawChromePlate(g, { 66.0f, 58.0f + yOff, 308.0f, 224.0f });

        const juce::Colour plateInk(0xff101418);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawFittedText("VOLUME",     70,  102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("SOLTURA",   147, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("TAXA",     224, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("LIMIAR", 299, 102 + static_cast<int>(yOff), 74, 14, juce::Justification::centred, 1, 0.5f);

        for (float kx : { 104.5f, 181.5f, 258.5f, 335.5f })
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
        g.drawFittedText(juce::String::fromUTF8("REDUÇÃO DE GANHO"), 112, 248 + static_cast<int>(yOff), 216, 13, juce::Justification::centred, 1, 0.5f);

        // Lower emerald body silkscreen (no Waza badge, no pill in step)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Comp. de Baixo", 74.0f, 353.0f + yOff, 30.0f, 4.6f, theme.silkscreen, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-CPB",     74.0f, 397.0f + yOff, 19.5f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::NS1X)
    {
        // Mirror-chrome control plate, as on the whole X series
        BossBD2Sim::UI::drawChromePlate(g, { 66.0f, 58.0f + yOff, 308.0f, 224.0f });

        const juce::Colour plateInk(0xff101418);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        // 4 knobs: DAMP, THRESHOLD, DECAY, MODE (MODE label below 4th knob)
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.drawFittedText("AMORTECER",      70,  102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("LIMIAR", 143, 102 + static_cast<int>(yOff), 78, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("DECAIMENTO",     226, 102 + static_cast<int>(yOff), 62, 14, juce::Justification::centred, 1, 0.5f);

        for (float kx : { 104.5f, 181.5f, 258.5f })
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
            g.drawText("GATE",      300, 86 + static_cast<int>(yOff), 64, 10, juce::Justification::centred, false);
            g.drawFittedText(juce::String::fromUTF8("REDUÇÃO"), 280, 88 + static_cast<int>(yOff), 56, 10, juce::Justification::centredLeft, 1, 0.5f);
            g.drawFittedText("MUDO",      344, 102 + static_cast<int>(yOff), 30, 10, juce::Justification::centredRight, 1, 0.5f);

            // Thin stair-step pointer lines to 3 positions
            g.drawLine(mx, 97.0f + yOff, mx, my - 35.0f, 1.0f);
            g.drawLine(298.0f, 113.0f + yOff, mx - 25.0f, my - 24.0f, 1.0f);
            g.drawLine(362.0f, 113.0f + yOff, mx + 25.0f, my - 24.0f, 1.0f);

            g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
            g.drawFittedText("MODO", 297, 198 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        }

        // REDUCTION 11-LED bar centered under first 3 knobs
        const juce::Rectangle<float> meterBezel(80.0f, 222.0f + yOff, 196.0f, 22.0f);
        g.setColour(juce::Colour(0xff0d1015));
        g.fillRoundedRectangle(meterBezel, 11.0f);
        g.setColour(juce::Colour(0x99ffffff));
        g.drawRoundedRectangle(meterBezel, 11.0f, 1.0f);

        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawFittedText(juce::String::fromUTF8("REDUÇÃO"), 80, 247 + static_cast<int>(yOff), 196, 12, juce::Justification::centred, 1, 0.5f);

        // Dual side jacks: left <- SEND (top) & <- OUTPUT (bottom); right RETURN <- (top) & INPUT <- (bottom)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 323.0f + yOff);
        g.drawFittedText("ENVIO", 87, 316 + static_cast<int>(yOff), 58, 14, juce::Justification::centredLeft, 1, 0.5f);
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 344.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 337 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);

        g.drawFittedText("RETORNO", 290, 316 + static_cast<int>(yOff), 58, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 323.0f + yOff);
        g.drawFittedText("ENTRADA", 296, 337 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 344.0f + yOff);

        drawBossGeometricText(g, "Supressor",      76.0f,  354.0f + yOff, 22.0f, 3.8f, theme.silkscreen, juce::Justification::centredLeft, 288.0f);
        drawBossGeometricText(g, juce::String::fromUTF8("de Ruído"), 104.0f, 378.0f + yOff, 22.0f, 3.8f, theme.silkscreen, juce::Justification::centredLeft, 260.0f);
        drawBossGeometricText(g, "J-NS",      74.0f,  403.0f + yOff, 18.0f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::BB1X)
    {
        // Mirror-chrome control plate, as on the whole X series
        BossBD2Sim::UI::drawChromePlate(g, { 66.0f, 58.0f + yOff, 308.0f, 224.0f });

        const juce::Colour plateInk(0xff101318);
        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        // 1st knob concentric LEVEL/BLEND, followed by LOW, HIGH, DRIVE
        g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        g.drawFittedText("VOLUME", 64,  102 + static_cast<int>(yOff), 36, 14, juce::Justification::centredRight, 1, 0.5f);
        drawConcentricKnobLegendIcon(g, 104.5f, 109.0f + yOff, plateInk);
        g.drawFittedText("MISTURA", 111, 102 + static_cast<int>(yOff), 38, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("GRAVES",   147, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("AGUDOS",  224, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("DRIVE", 301, 102 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.88f);

        for (float kx : { 104.5f, 181.5f, 258.5f, 335.5f })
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
        g.drawFittedText(juce::String::fromUTF8("SAÍDA DE LINHA"), 87, 317 + static_cast<int>(yOff), 74, 15, juce::Justification::centredLeft, 1, 0.5f);
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 346.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 338 + static_cast<int>(yOff), 64, 15, juce::Justification::centredLeft, 1, 0.5f);

        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Drive de Baixo", 74.0f, 355.0f + yOff, 29.0f, 4.4f, theme.silkscreen, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-DRB",       74.0f, 398.0f + yOff, 19.5f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.extra != nullptr && theme.extra->shape == BossBD2Sim::ExtraBody::Multi)
    {
        // EX-4: display, block buttons and knobs over a plain dark body; names in the strip below.
        g.setColour(flatBody);
        g.fillRoundedRectangle(66.0f, 58.0f + yOff, 308.0f, 224.0f, 8.0f);
        g.setColour(theme.silkscreen.withAlpha(0.25f));
        g.fillRect(292.0f, 244.0f + yOff, 1.0f, 128.0f);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 387.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA E/D"), 87, 380 + static_cast<int>(yOff), 70, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 380 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 387.0f + yOff);
        BossBD2Sim::UI::HandelFont::drawText(g, "Pedaleira de 4 Blocos", 68.0f, 407.0f + yOff, 15.5f, theme.silkscreen, juce::Justification::centredLeft, 215.0f);
        BossBD2Sim::UI::HandelFont::drawText(g, "J-EX", 74.0f, 405.0f + yOff, 18.0f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.extra != nullptr && theme.extra->shape == BossBD2Sim::ExtraBody::Looper)
    {
        // J-LP: black panel on top, then the red strip with the jacks' labels and the name.
        BossBD2Sim::UI::drawLooperPanel(g);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
        auto channel = [&g, &theme](const char* letter, float x, float y)
        {
            g.fillRoundedRectangle(x, y - 7.5f, 15.0f, 15.0f, 2.0f);
            g.setColour(theme.midBody);
            g.drawText(letter, juce::Rectangle<float>(x, y - 7.5f, 15.0f, 15.0f), juce::Justification::centred, false);
            g.setColour(theme.silkscreen);
        };
        for (int side = 0; side < 2; ++side)
        {
            const float y = 316.0f + 25.0f * static_cast<float>(side) + yOff;
            const auto* letter = side == 0 ? "A" : "B";
            drawRoundedLeftArrow(g, 60.0f, 77.0f, y);
            g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 84, static_cast<int>(y) - 7, 44, 15, juce::Justification::centredLeft, 1, 0.6f);
            channel(letter, 131.0f, y);
            g.drawFittedText("ENTRADA", 274, static_cast<int>(y) - 7, 66, 15, juce::Justification::centredRight, 1, 0.6f);
            channel(letter, 344.0f, y);
            drawRoundedLeftArrow(g, 364.0f, 381.0f, y);
        }
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("LIGADO", 180, 308 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.6f);
        BossBD2Sim::UI::HandelFont::drawText(g, juce::String::fromUTF8(theme.extra->fullName), 62.0f, 362.0f + yOff, 31.0f, theme.silkscreen, juce::Justification::centred, 316.0f);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(11.5f).withStyle("Bold")));
        g.drawFittedText("PARAR: PISE DUAS VEZES", 58, 409 + static_cast<int>(yOff), 170, 14, juce::Justification::centredLeft, 1, 0.7f);
        BossBD2Sim::UI::HandelFont::drawText(g, "J-LP", 74.0f, 404.0f + yOff, 19.0f, theme.silkscreen, juce::Justification::centredRight, 308.0f);
    }
    else if (theme.extra != nullptr)
    {
        const auto& spec = *theme.extra;
        const juce::Colour plateInk(BossBD2Sim::UI::ExtraPedalView::plateInk(spec));
        const juce::Rectangle<float> plate(66.0f, 58.0f + yOff, 308.0f, 224.0f);
        if (spec.plate == BossBD2Sim::kChromePlate)
            BossBD2Sim::UI::drawChromePlate(g, plate);
        else
        {
            g.setColour(spec.plate != 0u ? juce::Colour(spec.plate) : flatBody);
            g.fillRoundedRectangle(plate, 8.0f);
        }

        g.setColour(plateInk);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 180, 60 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);
        g.setFont(juce::Font(juce::FontOptions(10.8f).withStyle("Bold")));
        for (int i = 0; i < spec.numParams; ++i)
        {
            const auto& q = spec.params[static_cast<std::size_t>(i)];
            if (q.size <= 0.0f)
                continue;
            const juce::Point<float> c(q.x + q.size * 0.5f, q.y + q.size * 0.5f + yOff);
            const float w = q.size > 80.0f ? 116.0f : q.size > 65.0f ? 75.0f : q.size < 57.0f ? 64.0f : 96.0f;
            g.drawFittedText(juce::String::fromUTF8(q.label),
                             juce::Rectangle<float>(c.x - w * 0.5f, q.y + yOff - 17.0f, w, 13.0f).toNearestInt(),
                             juce::Justification::centred, 1, 0.5f);
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float r = q.size * 0.5f + 2.5f;
                g.fillEllipse(c.x + std::sin(angle) * r - 2.0f, c.y - std::cos(angle) * r - 2.0f, 4.0f, 4.0f);
            }
        }

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        const float outY = spec.stereoOut ? 322.0f : 328.0f;
        drawRoundedLeftArrow(g, 66.0f, 83.0f, outY + 1.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8(spec.stereoOut ? "SAÍDA E" : "SAÍDA"), 87, static_cast<int>(outY - 6.0f + yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        if (spec.stereoOut)
        {
            drawRoundedLeftArrow(g, 66.0f, 83.0f, 344.0f + yOff);
            g.drawFittedText(juce::String::fromUTF8("SAÍDA D"), 87, 337 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        }
        g.drawFittedText("ENTRADA", 296, 322 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 329.0f + yOff);

        const auto line1 = juce::String::fromUTF8(spec.nameLine1), line2 = juce::String::fromUTF8(spec.nameLine2);
        if (line2.isEmpty())
        {
            const bool snug = spec.stereoOut && line1.length() > 9; // keeps clear of the second output's label
            BossBD2Sim::UI::HandelFont::drawText(g, line1, 74.0f, (snug ? 362.0f : 354.0f) + yOff, snug ? 27.0f : line1.length() > 11 ? 30.0f : 34.0f, theme.silkscreen, juce::Justification::centred, 292.0f);
        }
        else
        {
            const float y1 = spec.stereoOut ? 364.0f : 356.0f; // below the second output's label
            BossBD2Sim::UI::HandelFont::drawText(g, line1, 76.0f, y1 + yOff, 21.0f, theme.silkscreen, juce::Justification::centredLeft, 288.0f);
            BossBD2Sim::UI::HandelFont::drawText(g, line2, 100.0f, y1 + 23.0f + yOff, 21.0f, theme.silkscreen, juce::Justification::centredLeft, 264.0f);
        }
        BossBD2Sim::UI::HandelFont::drawText(g, BossBD2Sim::getPedalMetadata(spec.id)->shortName, 74.0f, 404.0f + yOff, 18.0f,
                                             theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::OC2)
    {
        // OC-2 Octave: classic metallic brown chassis with 3 knobs (OCT 2, OCT 1, DIRECT LEVEL)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 180, 64 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawFittedText("OITAVA 2",  72,  68 + static_cast<int>(yOff), 96, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("OITAVA 1",  272, 68 + static_cast<int>(yOff), 96, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText(juce::String::fromUTF8("NÍVEL DIRETO"), 160, 144 + static_cast<int>(yOff), 120, 14, juce::Justification::centred, 1, 0.5f);

        drawThreeReferenceDots(g, { 120.0f, 142.0f + yOff }, 48.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 320.0f, 142.0f + yOff }, 48.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 220.0f, 225.0f + yOff }, 42.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Oitavador", 74.0f, 349.0f + yOff, 37.0f, 5.2f, theme.silkscreen, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-OT",   74.0f, 397.0f + yOff, 20.0f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::GEB7)
    {
        // GEB-7 Bass Equalizer: clean flat-vector matte-charcoal fader panel
        const juce::Rectangle<float> eqPlate(66.0f, 58.0f + yOff, 308.0f, 248.0f);
        g.setColour(juce::Colour(0xff2b2d30));
        g.fillRoundedRectangle(eqPlate, 8.0f);

        g.setColour(juce::Colour(0xfff0f4fa));
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 8.6f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 300, 61 + static_cast<int>(yOff), 60, 11, juce::Justification::centred, 1, 0.5f);

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Baixo",      76.0f,  349.0f + yOff, 22.0f, 3.8f, theme.silkscreen, juce::Justification::centredLeft, 80.0f);
        g.setColour(theme.silkscreen.withAlpha(0.82f));
        for (int lineIdx = 0; lineIdx < 4; ++lineIdx)
        {
            const float ly = 352.0f + yOff + static_cast<float>(lineIdx) * 4.8f;
            g.fillRect(160.0f, ly, 202.0f, 1.8f);
        }
        drawBossGeometricText(g, "Equalizador", 104.0f, 374.0f + yOff, 24.0f, 3.8f, theme.silkscreen, juce::Justification::centredLeft, 260.0f);
        drawBossGeometricText(g, "J-EQB",     74.0f,  402.0f + yOff, 18.5f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::GE7)
    {
        // GE-7 Equalizer: clean flat-vector matte-charcoal fader panel
        const juce::Rectangle<float> eqPlate(66.0f, 58.0f + yOff, 308.0f, 248.0f);
        g.setColour(juce::Colour(0xff2b2d30));
        g.fillRoundedRectangle(eqPlate, 8.0f);

        g.setColour(juce::Colour(0xfff0f4fa));
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 8.6f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 300, 61 + static_cast<int>(yOff), 60, 11, juce::Justification::centred, 1, 0.5f);

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87, 326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA", 296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Equalizador", 74.0f, 351.0f + yOff, 33.0f, 4.8f, theme.silkscreen, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-EQ",      74.0f, 397.0f + yOff, 19.5f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::CEB3)
    {
        // CEB-3 Bass Chorus: slate-blue chassis with 4 silver-cap knobs (E.LEVEL, LOW FILTER, RATE, DEPTH)
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawFittedText("INDICADOR", 180, 63 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
        g.drawFittedText("MISTURA",    70,  112 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("FILTRO GRAVE", 145, 112 + static_cast<int>(yOff), 74, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("VELOCIDADE",       224, 112 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("PROFUNDIDADE",      301, 112 + static_cast<int>(yOff), 70, 14, juce::Justification::centred, 1, 0.5f);

        for (float kx : { 104.5f, 181.5f, 258.5f, 335.5f })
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
        g.drawFittedText("CORTE",  144, 212 + static_cast<int>(yOff), 32, 10, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("PLANO", 188, 212 + static_cast<int>(yOff), 34, 10, juce::Justification::centredRight, 1, 0.5f);

        const juce::Colour badgeText(0xff4a6982);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 62.0f, 78.0f, 325.5f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 81, 317 + static_cast<int>(yOff), 58, 17, juce::Justification::centredLeft, 1, 0.5f);
        drawIoBadgeBox(g, { 140.0f, 317.0f + yOff, 18.0f, 17.0f }, "B", theme.silkscreen, badgeText);

        g.setColour(theme.silkscreen);
        g.drawFittedText("ENTRADA", 278, 325 + static_cast<int>(yOff), 62, 17, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 346.0f, 364.0f, 333.5f + yOff);

        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 81, 340 + static_cast<int>(yOff), 58, 17, juce::Justification::centredLeft, 1, 0.5f);
        drawIoBadgeBox(g, { 140.0f, 340.0f + yOff, 18.0f, 17.0f }, "A", theme.silkscreen, badgeText);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        g.drawText("(MONO)", 161, 343 + static_cast<int>(yOff), 56, 13, juce::Justification::centredLeft, false);

        drawBossGeometricText(g, "Baixo",   76.0f,  354.0f + yOff, 22.0f, 3.8f, theme.silkscreen, juce::Justification::centredLeft, 80.0f);
        g.setColour(theme.silkscreen.withAlpha(0.82f));
        for (int lineIdx = 0; lineIdx < 4; ++lineIdx)
        {
            const float ly = 357.0f + yOff + static_cast<float>(lineIdx) * 4.8f;
            g.fillRect(160.0f, ly, 202.0f, 1.8f);
        }
        drawBossGeometricText(g, "Chorus", 116.0f, 378.0f + yOff, 24.0f, 3.8f, theme.silkscreen, juce::Justification::centredLeft, 248.0f);
        drawBossGeometricText(g, "J-CHB",  74.0f,  404.0f + yOff, 18.0f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::IR2)
    {
        // IR-2 Amp & Cabinet: clean flat-vector matte-charcoal control plate
        const juce::Rectangle<float> irPlate(62.0f, 58.0f + yOff, 316.0f, 224.0f);
        g.setColour(juce::Colour(0xff2b2d30));
        g.fillRoundedRectangle(irPlate, 8.0f);

        const juce::Colour irInk(0xfff4f7fb);
        g.setColour(irInk);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 11.0f, juce::Font::bold)));
        g.drawFittedText("INDICADOR", 180, 60 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

        // Top concentric bracket line (inner knobs: AMBIENCE, LEVEL, GAIN; centers 107.5, 177.5, 247.5)
        const float topLineY = 98.0f + yOff;
        g.setColour(irInk.withAlpha(0.75f));
        g.drawLine(81.5f, topLineY, 163.5f, topLineY, 1.0f);
        g.drawLine(191.5f, topLineY, 273.5f, topLineY, 1.0f);
        drawConcentricKnobLegendIcon(g, 177.5f, topLineY, irInk);

        g.setColour(irInk);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawFittedText(juce::String::fromUTF8("AMBIÊNCIA"), 76,  106 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("VOLUME",    146, 106 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("GANHO",     216, 106 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);

        // Reference dots under the 3 concentric knobs (center dot + min/max)
        for (float kx : { 107.5f, 177.5f, 247.5f })
        {
            const float ky = 180.0f + yOff;
            g.setColour(irInk.withAlpha(0.85f));
            g.fillEllipse(kx - 2.2f, ky + 34.0f - 2.2f, 4.4f, 4.4f);
            g.setColour(irInk.withAlpha(0.45f));
            for (float angle : { -2.35619f, 2.35619f })
            {
                const float dx = kx + std::sin(angle) * 33.0f;
                const float dy = ky - std::cos(angle) * 33.0f;
                g.fillEllipse(dx - 1.6f, dy - 1.6f, 3.2f, 3.2f);
            }
        }

        // Bottom concentric bracket line (outer knobs: BASS, MIDDLE, TREBLE)
        g.setColour(irInk);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawFittedText("GRAVES",   76,  204 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText(juce::String::fromUTF8("MÉDIOS"), 146, 204 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("AGUDOS", 216, 204 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);

        const float botLineY = 224.0f + yOff;
        g.setColour(irInk.withAlpha(0.75f));
        g.drawLine(81.5f, botLineY, 163.5f, botLineY, 1.0f);
        g.drawLine(191.5f, botLineY, 273.5f, botLineY, 1.0f);
        drawConcentricKnobLegendIcon(g, 177.5f, botLineY, irInk);

        // 4th knob (far right, center 339.5): 11-position rotary with stair-stepped amp names
        {
            const float tx = 339.5f;
            const float ty = 182.0f + yOff;
            g.setColour(irInk);
            g.setFont(juce::Font(juce::FontOptions(7.0f).withStyle("Bold")));

            // Each tick goes clockwise from CLEAN (0 = +135° / 4:30) to RFIER (10 = +405° / 1:30)
            auto drawStepLine = [&](float x1, float y1, float x2, float y2, int tickIdx)
            {
                const float deg = 135.0f + static_cast<float>(tickIdx) * 27.0f;
                const float rad = juce::degreesToRadians(deg);
                const float kx  = tx + 25.0f * std::sin(rad);
                const float ky  = ty - 25.0f * std::cos(rad);
                g.setColour(irInk.withAlpha(0.85f));
                g.drawLine(x1, y1, x2, y2, 1.0f);
                g.drawLine(x2, y2, kx, ky, 1.0f);
            };

            // Upper 6 models
            g.drawFittedText("BRIT",    279, 126 + static_cast<int>(yOff), 26, 10, juce::Justification::centredRight, 1, 0.90f);
            drawStepLine(307.5f, 131.0f + yOff, 307.5f, 160.0f + yOff, 5);

            g.drawFittedText("HI-GAIN", 279, 110 + static_cast<int>(yOff), 36, 10, juce::Justification::centredRight, 1, 0.85f);
            drawStepLine(317.5f, 115.0f + yOff, 317.5f, 148.0f + yOff, 6);

            g.drawFittedText("SLDN",    297,  94 + static_cast<int>(yOff), 32, 10, juce::Justification::centred, 1, 0.90f);
            drawStepLine(324.5f, 104.0f + yOff, 324.5f, 138.0f + yOff, 7);

            g.drawFittedText("BROWN",   325, 110 + static_cast<int>(yOff), 36, 10, juce::Justification::centred, 1, 0.85f);
            drawStepLine(335.5f, 120.0f + yOff, 335.5f, 134.0f + yOff, 8);

            g.drawFittedText("MODDED",  339,  94 + static_cast<int>(yOff), 36, 10, juce::Justification::centred, 1, 0.82f);
            drawStepLine(349.5f, 104.0f + yOff, 349.5f, 135.0f + yOff, 9);

            g.drawFittedText("RFIER",   346,  79 + static_cast<int>(yOff), 30, 10, juce::Justification::centredRight, 1, 0.88f);
            drawStepLine(372.0f,  90.0f + yOff, 372.0f, 142.0f + yOff, 10);

            // Lower 5 models
            g.drawFittedText("CRUNCH",  280, 194 + static_cast<int>(yOff), 33, 10, juce::Justification::centredRight, 1, 0.82f);
            drawStepLine(315.5f, 199.0f + yOff, 315.5f, 173.0f + yOff, 4);

            g.drawFittedText("DIAMOND", 279, 209 + static_cast<int>(yOff), 42, 10, juce::Justification::centredRight, 1, 0.82f);
            drawStepLine(323.5f, 214.0f + yOff, 323.5f, 182.0f + yOff, 3);

            g.drawFittedText("TWEED",   309, 224 + static_cast<int>(yOff), 34, 10, juce::Justification::centred, 1, 0.88f);
            drawStepLine(335.5f, 223.0f + yOff, 335.5f, 186.0f + yOff, 2);

            g.drawFittedText("TWN",     347, 209 + static_cast<int>(yOff), 28, 10, juce::Justification::centredLeft, 1, 0.90f);
            drawStepLine(347.5f, 208.0f + yOff, 347.5f, 184.0f + yOff, 1);

            g.drawFittedText("LIMPO",   348, 224 + static_cast<int>(yOff), 30, 10, juce::Justification::centredLeft, 1, 0.5f);
            drawStepLine(368.0f, 222.0f + yOff, 368.0f, 178.0f + yOff, 0);
        }

        // Bottom corners of black plate: <- SEND (left), RETURN <- (right)
        g.setColour(irInk);
        g.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 68.0f, 82.0f, 270.0f + yOff);
        g.drawFittedText("ENVIO", 85, 263 + static_cast<int>(yOff), 44, 13, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("RETORNO", 308, 263 + static_cast<int>(yOff), 48, 13, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 359.0f, 373.0f, 270.0f + yOff);

        // Step / body jacks: <- OUTPUT [A] (MONO), <- OUTPUT [B] (left); INPUT <-, CH SEL <- (right)
        const juce::Colour badgeText(0xff3e464e);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 62.0f, 78.0f, 321.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 81, 312 + static_cast<int>(yOff), 58, 17, juce::Justification::centredLeft, 1, 0.5f);
        drawIoBadgeBox(g, { 141.0f, 312.0f + yOff, 18.0f, 17.0f }, "A", theme.silkscreen, badgeText);
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(8.6f).withStyle("Bold")));
        g.drawText("(MONO)", 92, 327 + static_cast<int>(yOff), 46, 11, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 62.0f, 78.0f, 348.5f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 81, 340 + static_cast<int>(yOff), 58, 17, juce::Justification::centredLeft, 1, 0.5f);
        drawIoBadgeBox(g, { 141.0f, 340.0f + yOff, 18.0f, 17.0f }, "B", theme.silkscreen, badgeText);

        g.setColour(theme.silkscreen);
        g.drawFittedText("ENTRADA",  276, 313 + static_cast<int>(yOff), 64, 17, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 346.0f, 364.0f, 321.5f + yOff);
        g.drawFittedText("CANAL", 276, 340 + static_cast<int>(yOff), 64, 17, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 346.0f, 364.0f, 348.5f + yOff);

        drawBossGeometricText(g, "Amp e Caixa", 74.0f, 360.0f + yOff, 26.0f, 4.0f, theme.silkscreen, juce::Justification::centred, 292.0f);

        g.setColour(theme.silkscreen.withAlpha(0.92f));
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 9.2f, juce::Font::bold)));
        g.drawFittedText("CANAL: APERTE", 76, 391 + static_cast<int>(yOff), 98, 11, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("DESLIGAR: SEGURE",  76, 403 + static_cast<int>(yOff), 98, 11, juce::Justification::centredLeft, 1, 0.5f);

        drawBossGeometricText(g, "J-AC", 74.0f, 396.0f + yOff, 19.5f, 3.3f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::OD1)
    {
        // BOSS OD-1 OverDrive: classic yellow chassis, 2 knobs (LEVEL, OVER DRIVE), black ink
        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 13.0f, juce::Font::bold)));
        g.drawFittedText("VOLUME",      84,  224 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("OVERDRIVE", 254, 224 + static_cast<int>(yOff), 110, 16, juce::Justification::centred, 1, 0.5f);
        drawThreeReferenceDots(g, { 131.0f, 166.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 166.0f + yOff }, 52.0f, theme.silkscreen);

        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 13.0f, juce::Font::bold)));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87,  326 + static_cast<int>(yOff), 64, 15, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA",  292, 326 + static_cast<int>(yOff), 56, 15, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "OverDrive", 74.0f, 351.0f + yOff, 33.0f, 4.8f, theme.silkscreen, juce::Justification::centred, 292.0f);
        drawBossGeometricText(g, "J-OD",      74.0f, 397.0f + yOff, 20.0f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::SD1 || theme.type == PedalVisualType::SD1w)
    {
        // BOSS SD-1 / SD-1W Super OverDrive: yellow chassis, 3 knobs (LEVEL, smaller TONE, DRIVE) + S/C switch on SD-1W
        g.setColour(theme.silkscreen);
        if (theme.type == PedalVisualType::SD1w)
        {
            g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 12.5f, juce::Font::bold)));
            g.drawText("S", 184, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredRight, false);
            g.drawText("C", 238, 104 + static_cast<int>(yOff), 18, 16, juce::Justification::centredLeft, false);
        }

        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 13.0f, juce::Font::bold)));
        g.drawFittedText("VOLUME", 84,  206 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, 1, 0.5f);
        g.drawText("DRIVE", 262, 206 + static_cast<int>(yOff), 94, 16, juce::Justification::centred, false);
        drawThreeReferenceDots(g, { 131.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        drawThreeReferenceDots(g, { 309.0f, 149.0f + yOff }, 52.0f, theme.silkscreen);
        g.drawFittedText("TOM",  185, 162 + static_cast<int>(yOff), 70, 16, juce::Justification::centred, 1, 0.5f);
        for (float angle : { -2.35619f, 2.35619f })
        {
            const float px = 220.0f + 40.0f * std::sin(angle);
            const float py = (217.0f + yOff) - 40.0f * std::cos(angle);
            g.fillEllipse(px - 2.6f, py - 2.6f, 5.2f, 5.2f);
        }

        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 13.0f, juce::Font::bold)));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87,  326 + static_cast<int>(yOff), 64, 15, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA",  292, 326 + static_cast<int>(yOff), 56, 15, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "SUPER",      78.0f,  345.0f + yOff, 22.0f, 3.6f, theme.silkscreen, juce::Justification::centredLeft, 180.0f);
        drawBossGeometricText(g, "Over Drive", 98.0f,  372.0f + yOff, 24.5f, 4.0f, theme.silkscreen, juce::Justification::centredLeft, 266.0f);
        drawBossGeometricText(g, theme.type == PedalVisualType::SD1w ? "J-SDC" : "J-SD",
                              74.0f, 401.0f + yOff, 19.5f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 290.0f);
    }
    else if (theme.type == PedalVisualType::IR200)
    {
        // BOSS IR-200: 200-series matte charcoal chassis, central LCD bezel, 5 main knobs + AMB/IR MIX
        const juce::Rectangle<float> lcdBezel(112.0f, 64.0f + yOff, 216.0f, 52.0f);
        g.setColour(juce::Colour(0xff0b0d12));
        g.fillRoundedRectangle(lcdBezel, 6.0f);
        g.setColour(juce::Colour(0xff425066));
        g.drawRoundedRectangle(lcdBezel, 6.0f, 1.2f);

        g.setColour(theme.silkscreen);
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawFittedText("GANHO",   58,  156 + static_cast<int>(yOff), 58, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("VOLUME",  120, 156 + static_cast<int>(yOff), 58, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("GRAVES",   191, 156 + static_cast<int>(yOff), 58, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText(juce::String::fromUTF8("MÉDIOS"), 262, 156 + static_cast<int>(yOff), 58, 12, juce::Justification::centred, 1, 0.5f);
        g.drawFittedText("AGUDOS", 324, 156 + static_cast<int>(yOff), 58, 12, juce::Justification::centred, 1, 0.5f);

        g.setFont(juce::Font(juce::FontOptions(8.2f).withStyle("Bold")));
        g.drawFittedText(juce::String::fromUTF8("AMBIÊNCIA"), 76,  228 + static_cast<int>(yOff), 64, 11, juce::Justification::centred, 1, 0.5f);
        g.drawText("MISTURA IR",   300, 228 + static_cast<int>(yOff), 64, 11, juce::Justification::centred, false);

        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        drawRoundedLeftArrow(g, 66.0f, 83.0f, 333.0f + yOff);
        g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 87,  326 + static_cast<int>(yOff), 60, 14, juce::Justification::centredLeft, 1, 0.5f);
        g.drawFittedText("ENTRADA",  296, 326 + static_cast<int>(yOff), 52, 14, juce::Justification::centredRight, 1, 0.5f);
        drawRoundedLeftArrow(g, 354.0f, 371.0f, 333.0f + yOff);

        drawBossGeometricText(g, "Amp e IR de Caixa", 78.0f,  358.0f + yOff, 19.0f, 3.8f, theme.silkscreen, juce::Justification::centred, 284.0f);
        drawBossGeometricText(g, "J-IR",       200.0f, 392.0f + yOff, 16.0f, 3.2f, theme.silkscreen, juce::Justification::centredRight, 158.0f);
    }

    return img;
}

static juce::Image renderIR200ChassisImage()
{
    constexpr int kCachedW = 440;
    constexpr int kCachedH = 764;
    constexpr int kScale   = 2;
    juce::Image img(juce::Image::ARGB, kCachedW * kScale, kCachedH * kScale, true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(static_cast<float>(kScale)));

    constexpr float yOff = 32.0f;
    // Unified Pinterest flat-vector full-bleed rounded card (exact match to compact cards!)
    const juce::Rectangle<float> cardRect(12.0f, 66.0f, 416.0f, 678.0f);
    g.setColour(juce::Colour(0xff343a44));
    g.fillRoundedRectangle(cardRect, 24.0f);

    // Subtle lower footswitch plane inside card
    {
        const juce::Rectangle<float> slope(22.0f, 434.0f + yOff, 396.0f, 232.0f);
        g.setColour(juce::Colour(0xff2a2f38));
        g.fillRoundedRectangle(slope, 14.0f);
    }

    // Authentic silkscreen off-white ink (#EEF1F4)
    const juce::Colour ink(0xffeef1f4);

    // 4. Large BOSS 200-Series LCD Display bezel (upper-left, larger to match reference photo)
    const juce::Rectangle<float> lcdBezel(32.0f, 84.0f + yOff, 240.0f, 86.0f);
    g.setColour(juce::Colour(0xff080a0e));
    g.fillRoundedRectangle(lcdBezel, 4.0f);
    g.setColour(juce::Colour(0xff4c5668));
    g.drawRoundedRectangle(lcdBezel, 4.0f, 1.1f);

    // 5. Upper-right MEMORY (ENTER: PUSH) encoder label (centered at x=336 aligned with MENU/EXIT)
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(9.6f).withStyle("Bold")));
    g.drawFittedText(juce::String::fromUTF8("MEMÓRIA"),        292, 83 + static_cast<int>(yOff), 88, 12, juce::Justification::centred, 1, 0.5f);
    g.setFont(juce::Font(juce::FontOptions(7.2f).withStyle("Bold")));
    g.drawFittedText("(ENTRAR: APERTE)", 292, 95 + static_cast<int>(yOff), 88, 9, juce::Justification::centred, 1, 0.5f);

    // 6. Second Row: AMP, CABINET, AMBIENCE knobs (aligned vertically with GAIN, LEVEL, BASS at centers 64, 142, 220)
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(9.6f).withStyle("Bold")));
    g.drawText("AMP",      30,  180 + static_cast<int>(yOff), 68, 12, juce::Justification::centred, false);
    g.drawFittedText("CAIXA",  108, 180 + static_cast<int>(yOff), 68, 12, juce::Justification::centred, 1, 0.5f);
    g.drawFittedText(juce::String::fromUTF8("AMBIÊNCIA"), 186, 180 + static_cast<int>(yOff), 68, 12, juce::Justification::centred, 1, 0.5f);

    // MENU & EXIT hardware tactile buttons + WRITE bracket
    g.setFont(juce::Font(juce::FontOptions(8.4f).withStyle("Bold")));
    g.drawText("MENU", 282, 182 + static_cast<int>(yOff), 48, 10, juce::Justification::centred, false);
    g.drawFittedText("SAIR", 342, 182 + static_cast<int>(yOff), 48, 10, juce::Justification::centred, 1, 0.5f);
    for (float bx : { 292.0f, 352.0f })
    {
        const juce::Rectangle<float> btnRect(bx, 195.0f + yOff, 28.0f, 13.0f);
        g.setColour(juce::Colour(0xff0b0d11));
        g.fillRoundedRectangle(btnRect, 3.5f);
        g.setColour(juce::Colour(0x44ffffff));
        g.drawRoundedRectangle(btnRect.reduced(0.5f), 3.0f, 0.8f);
    }
    // (The tiny GRAVAR / TRAVAR bracket under MENU/SAIR was dropped: at board size it turned
    // into a smudge next to the ambience button.)

    // 7. Third Row: 5 knobs (GAIN, LEVEL, BASS, MIDDLE, TREBLE) with crisp white labels ABOVE each knob
    g.setFont(juce::Font(juce::FontOptions(9.6f).withStyle("Bold")));
    constexpr std::array<const char*, 5> kRowLabels {{ "GANHO", "VOLUME", "GRAVES", "M\xC3\x89" "DIOS", "AGUDOS" }};
    constexpr std::array<float, 5> kRowCenters {{ 64.0f, 142.0f, 220.0f, 298.0f, 376.0f }};
    for (std::size_t k = 0; k < 5; ++k)
    {
        const float cx = kRowCenters[k];
        g.drawText(juce::String::fromUTF8(kRowLabels[k]), static_cast<int>(cx - 32.0f), 271 + static_cast<int>(yOff), 64, 12,
                   juce::Justification::centred, false);
    }

    // 8. 200-series horizontal branding strip: J emblem + AMP E IR DA CAIXA + IR-200
    {
        const float stripTop = 348.0f + yOff;
        const float stripH   = 58.0f;
        const juce::Colour stripBg(0xff23272f);

        // Full-card-width dark anodized horizontal branding strip with crisp silver hairlines
        g.setColour(stripBg);
        g.fillRect(12.0f, stripTop, 416.0f, stripH);
        g.setColour(juce::Colour(0xff4d5666));
        g.fillRect(12.0f, stripTop, 416.0f, 1.4f);
        g.fillRect(12.0f, stripTop + stripH - 1.4f, 416.0f, 1.4f);

        // (a) The app's J emblem, printed solid on the strip
        BossBD2Sim::UI::JLogo::drawEmblem(g, { 34.0f, stripTop + 10.0f, 38.0f, 38.0f }, ink, false, 2.0f);

        // (b) Crisp two-line AMP & / IR CABINET descriptor + bold Handel Gothic IR-200
        g.setColour(ink.withAlpha(0.92f));
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 9.2f, juce::Font::bold)));
        g.drawFittedText("AMP E",      168, static_cast<int>(stripTop + 15.0f), 74, 12, juce::Justification::centredRight, 1, 0.5f);
        g.drawFittedText("IR DA CAIXA", 168, static_cast<int>(stripTop + 28.0f), 74, 12, juce::Justification::centredRight, 1, 0.5f);

        drawBossGeometricText(g, "J-IR", 252.0f, stripTop + 16.0f, 25.0f, 4.4f, ink, juce::Justification::centredLeft, 156.0f);
    }

    // 9. Clean flat-vector twin silver footswitches on lower deck: ▼ (left) and ▲ (right) + ─── BYPASS ───
    {
        const float lcx = 114.0f;
        const float rcx = 326.0f;
        const float cy  = 540.0f + yOff;
        const float sz  = 64.0f;

        // Clean flat-vector left ▼ silver footswitch
        g.setColour(juce::Colour(0xff1b1f26));
        g.fillEllipse(lcx - sz * 0.43f, cy - sz * 0.43f, sz * 0.86f, sz * 0.86f);
        g.setColour(juce::Colour(0xffcfd4dc));
        g.fillEllipse(lcx - sz * 0.36f, cy - sz * 0.36f, sz * 0.72f, sz * 0.72f);
        g.setColour(juce::Colour(0xff353a44));
        g.fillEllipse(lcx - sz * 0.26f, cy - sz * 0.26f, sz * 0.52f, sz * 0.52f);
        g.setColour(juce::Colour(0xffe4e8ef));
        g.fillEllipse(lcx - sz * 0.21f, cy - sz * 0.21f, sz * 0.42f, sz * 0.42f);

        // Down triangle ▼ above left footswitch, Up triangle ▲ above right footswitch
        g.setColour(ink);
        juce::Path triDown;
        triDown.addTriangle(lcx - 6.0f, 476.0f + yOff, lcx + 6.0f, 476.0f + yOff, lcx, 487.0f + yOff);
        g.fillPath(triDown);
        juce::Path triUp;
        triUp.addTriangle(rcx - 6.0f, 487.0f + yOff, rcx + 6.0f, 487.0f + yOff, rcx, 476.0f + yOff);
        g.fillPath(triUp);

        // ─── BYPASS ─── bracket line between footswitches
        g.setColour(ink.withAlpha(0.72f));
        g.fillRect(114.0f, 594.0f + yOff, 74.0f, 1.2f);
        g.fillRect(252.0f, 594.0f + yOff, 74.0f, 1.2f);
        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 9.0f, juce::Font::bold)));
        g.drawFittedText("DESVIO", 188, 588 + static_cast<int>(yOff), 64, 12, juce::Justification::centred, 1, 0.5f);
    }

    return img;
}

static juce::Image renderNamPedalChassisImage()
{
    constexpr int kCachedW = 440;
    constexpr int kCachedH = 764;
    constexpr int kScale   = 2;
    juce::Image img(juce::Image::ARGB, kCachedW * kScale, kCachedH * kScale, true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(static_cast<float>(kScale)));

    constexpr float yOff = 22.0f;
    // Unified Pinterest flat-vector full-bleed rounded card (exact match to compact cards!)
    const juce::Rectangle<float> cardRect(12.0f, 44.0f + yOff, 416.0f, 678.0f);
    g.setColour(juce::Colour(0xff1e2430));
    g.fillRoundedRectangle(cardRect, 24.0f);

    // 4. Recessed OLED Capture Screen bezel (top section)
    const juce::Rectangle<float> oledBezel(64.0f, 92.0f + yOff, 312.0f, 108.0f);
    g.setColour(juce::Colour(0xff0b1018));
    g.fillRoundedRectangle(oledBezel, 8.0f);
    g.setColour(juce::Colour(0x6622d3ee));
    g.drawRoundedRectangle(oledBezel, 8.0f, 1.2f);

    // 5. Clean flat control deck (for INPUT, OUTPUT, GATE, EQ, BASS, MID, TREBLE)
    const juce::Rectangle<float> ctrlDeck(62.0f, 214.0f + yOff, 316.0f, 240.0f);
    g.setColour(juce::Colour(0xff151a24));
    g.fillRoundedRectangle(ctrlDeck, 10.0f);

    const juce::Colour ink(0xffeef1f4);
    const juce::Colour cyan(0xff22d3ee);

    // Row 1 labels: INPUT (center 131) & OUTPUT (center 309)
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
    g.drawFittedText("ENTRADA",  92,  224 + static_cast<int>(yOff), 78, 13, juce::Justification::centred, 1, 0.5f);
    g.drawFittedText(juce::String::fromUTF8("SAÍDA"), 270, 224 + static_cast<int>(yOff), 78, 13, juce::Justification::centred, 1, 0.5f);
    for (float kx : { 131.0f, 309.0f })
    {
        const float ky = 278.0f + yOff;
        g.setColour(cyan.withAlpha(0.75f));
        for (float angle : { -2.35619f, 0.0f, 2.35619f })
        {
            const float dx = kx + std::sin(angle) * 44.0f;
            const float dy = ky - std::cos(angle) * 44.0f;
            g.fillEllipse(dx - 2.0f, dy - 2.0f, 4.0f, 4.0f);
        }
    }

    // Row 3 labels: BASS (center 113), MIDDLE (center 220), TREBLE (center 327)
    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
    g.drawFittedText("GRAVES",   80,  358 + static_cast<int>(yOff), 66, 12, juce::Justification::centred, 1, 0.5f);
    g.drawFittedText(juce::String::fromUTF8("MÉDIOS"), 187, 358 + static_cast<int>(yOff), 66, 12, juce::Justification::centred, 1, 0.5f);
    g.drawFittedText("AGUDOS", 294, 358 + static_cast<int>(yOff), 66, 12, juce::Justification::centred, 1, 0.5f);
    for (float kx : { 113.0f, 220.0f, 327.0f })
    {
        const float ky = 407.0f + yOff;
        g.setColour(ink.withAlpha(0.50f));
        for (float angle : { -2.35619f, 0.0f, 2.35619f })
        {
            const float dx = kx + std::sin(angle) * 37.0f;
            const float dy = ky - std::cos(angle) * 37.0f;
            g.fillEllipse(dx - 1.8f, dy - 1.8f, 3.6f, 3.6f);
        }
    }

    // 6. Sloped lower footswitch plane + modern NEURAL NAM-1 branding
    {
        const juce::Rectangle<float> slope(46.0f, 466.0f + yOff, 348.0f, 188.0f);
        juce::ColourGradient slopeGrad(juce::Colour(0x16ffffff), 220.0f, slope.getY(),
                                       juce::Colour(0x4a000000), 220.0f, slope.getBottom(), false);
        g.setGradientFill(slopeGrad);
        g.fillRoundedRectangle(slope, 12.0f);
        g.setColour(cyan.withAlpha(0.45f));
        g.fillRect(68.0f, 466.0f + yOff, 304.0f, 1.5f);
    }

    // Branding + Custom Geometric Neural Waveform Emblem Logo
    {
        const float lcx = 220.0f;
        const float lcy = 486.0f + yOff;
        // Hexagonal studio badge frame
        juce::Path hex;
        constexpr float rHex = 13.5f;
        for (int i = 0; i < 6; ++i)
        {
            const float a = juce::degreesToRadians(60.0f * static_cast<float>(i) - 30.0f);
            const float hx = lcx + rHex * std::cos(a);
            const float hy = lcy + rHex * std::sin(a);
            if (i == 0) hex.startNewSubPath(hx, hy);
            else        hex.lineTo(hx, hy);
        }
        hex.closeSubPath();
        g.setColour(juce::Colour(0xff0b121d));
        g.fillPath(hex);
        g.setColour(cyan.withAlpha(0.88f));
        g.strokePath(hex, juce::PathStrokeType(1.4f));

        // Stylized neural audio wave inside the hexagon + 3 glowing neural nodes
        juce::Path wave;
        wave.startNewSubPath(lcx - 8.5f, lcy + 1.0f);
        wave.lineTo(lcx - 4.5f, lcy + 1.0f);
        wave.lineTo(lcx - 2.0f, lcy - 6.5f);
        wave.lineTo(lcx + 2.0f, lcy + 6.5f);
        wave.lineTo(lcx + 4.5f, lcy - 1.0f);
        wave.lineTo(lcx + 8.5f, lcy - 1.0f);
        g.setColour(ink);
        g.strokePath(wave, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(cyan);
        g.fillEllipse(lcx - 2.0f - 1.8f, lcy - 6.5f - 1.8f, 3.6f, 3.6f);
        g.fillEllipse(lcx + 2.0f - 1.8f, lcy + 6.5f - 1.8f, 3.6f, 3.6f);
    }

    g.setColour(ink);
    g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    g.drawText("NEURAL", 66, 476 + static_cast<int>(yOff), 124, 20, juce::Justification::centredLeft, false);
    g.setColour(cyan);
    g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    g.drawText("J-NAM", 250, 476 + static_cast<int>(yOff), 124, 20, juce::Justification::centredRight, false);

    g.setColour(ink.withAlpha(0.65f));
    g.setFont(juce::Font(juce::FontOptions(8.4f).withStyle("Bold")));
    g.drawFittedText("DESVIO", 180, 616 + static_cast<int>(yOff), 80, 12, juce::Justification::centred, 1, 0.5f);

    return img;
}

void drawCheckLed(juce::Graphics& g,
                  float cx,
                  float cy,
                  bool isBypassed,
                  bool /*compactNoBlackRing*/ = true,
                  juce::Colour activeLedColour = juce::Colour(0xffe82824),
                  float pedScale = 1.0f)
{
    // Exact Pinterest crisp flat-vector CHECK LED scaled proportionally to Board/Solo card size
    const float ledR     = std::max(2.9f, 6.4f * pedScale);
    const auto ledBounds = juce::Rectangle<float>(cx - ledR, cy - ledR, ledR * 2.0f, ledR * 2.0f);

    if (!isBypassed)
    {
        g.setColour(activeLedColour);
        g.fillEllipse(ledBounds);
        g.setColour(juce::Colour(0x88ffffff));
        g.fillEllipse(cx - ledR * 0.46f, cy - ledR * 0.50f, ledR * 0.50f, ledR * 0.40f);
        g.setColour(juce::Colour(0x661a1c20));
        g.drawEllipse(ledBounds, std::max(0.8f, 1.05f * pedScale));
    }
    else
    {
        // Clean flat muted grey-silver unlit LED (exact match to DM-2 Pinterest image!)
        g.setColour(juce::Colour(0xff9ea2a8));
        g.fillEllipse(ledBounds);
        g.setColour(juce::Colour(0x55ffffff));
        g.fillEllipse(cx - ledR * 0.44f, cy - ledR * 0.48f, ledR * 0.44f, ledR * 0.34f);
        g.setColour(juce::Colour(0xff282a2e));
        g.drawEllipse(ledBounds, std::max(0.8f, 1.15f * pedScale));
    }
}

void drawReadoutPill(juce::Graphics& g, float cx, float y, const juce::String& text, juce::Colour borderCol)
{
    if (text.isEmpty())
        return;

    const juce::Font font(juce::FontOptions(10.5f).withStyle("Bold"));
    const float w = std::max(128.0f, juce::GlyphArrangement::getStringWidth(font, text) + 24.0f);
    const juce::Rectangle<float> pillRect(cx - w * 0.5f, y, w, 17.0f);
    g.setColour(juce::Colour(0xd9061224));
    g.fillRoundedRectangle(pillRect, 8.5f);
    g.setColour(borderCol.withAlpha(0.55f));
    g.drawRoundedRectangle(pillRect, 8.5f, 1.0f);

    g.setColour(juce::Colours::white);
    g.setFont(font);
    g.drawText(text, pillRect.toNearestInt(), juce::Justification::centred, false);
}

} // namespace

BossBD2AudioProcessorEditor::BossBD2AudioProcessorEditor(BossBD2SimAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      geb7SliderBank(p.getAPVTS(),
                     { "geb7_b50", "geb7_b120", "geb7_b400", "geb7_b500", "geb7_b800", "geb7_b4500", "geb7_b10000", "geb7_level" },
                     { "50", "120", "400", "500", "800", "4.5k", "10k", "Volume" },
                     true),
      ge7SliderBank(p.getAPVTS(),
                    { "ge7_b100", "ge7_b200", "ge7_b400", "ge7_b800", "ge7_b1600", "ge7_b3200", "ge7_b6400", "ge7_level" },
                    { "100", "200", "400", "800", "1.6k", "3.2k", "6.4k", "Volume" },
                    false),
      soloHeaderBar(p.getAPVTS()),
      quickEditor(p.getAPVTS()),
      ampCabPanel(p, lookAndFeel)
{
    setLookAndFeel(&lookAndFeel);
    // Menus take the default look, not their target's: make it ours so they match.
    juce::LookAndFeel::setDefaultLookAndFeel(&lookAndFeel);
    tooltipWindow.valueFor = [this](const juce::String& id) { return currentValueText(id); };
    tooltipWindow.tipsEnabled = loadTipsEnabled();

    // --- Top Header: Row 1 (36 px) ---
    styleUtilityButton(routeChainBtn, juce::Colour(0xff2c6f4a), juce::Colours::white);
    styleUtilityButton(ampViewBtn, juce::Colour(0xff262b33), juce::Colour(0xffd5dbe3));
    styleUtilityButton(pedalPrevBtn, juce::Colour(0x00000000), juce::Colour(0xff9aa5b5));
    styleUtilityButton(pedalSelectBtn, juce::Colour(0x00000000), juce::Colour(0xffe8eef6));
    pedalSelectBtn.getProperties().set("dropdownArrow", true);
    styleUtilityButton(pedalNextBtn, juce::Colour(0x00000000), juce::Colour(0xff9aa5b5));
    styleUtilityButton(topBypassBtn);
    styleUtilityButton(oversamplingBtn);
    styleUtilityButton(libraryToggleBtn, juce::Colour(0xff1e3754), juce::Colour(0xffd2e8ff));
    styleUtilityButton(settingsBtn);
    settingsBtn.getProperties().set("dropdownArrow", true);
    settingsBtn.setTooltip(juce::String::fromUTF8("AJUSTES\nOversampling, posição do J-VT, silenciar a entrada, controles avançados e zerar a pedaleira."));
    settingsBtn.onClick = [this] { showSettingsMenu(); };
    addAndMakeVisible(settingsBtn);

    quickEditor.onClose = [this] { closeQuickEditor(); };
    quickEditor.onOpenSolo = [this](BossBD2Sim::PedalID id)
    {
        closeQuickEditor();
        const int routeIdx = BossBD2Sim::pedalIdToRouteIndex(id);
        if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"); param != nullptr && routeIdx >= 0)
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(routeIdx)));
    };
    // Buttons under the big display in the quick editor run the pedal's own display buttons.
    quickEditor.onDisplayAction = [this](BossBD2Sim::PedalID id, int action, juce::Component& source)
    {
        using P = BossBD2Sim::PedalID;
        if (id == P::IR200)
        {
            if (action == 0)      ir200MenuButton.triggerClick();
            else if (action == 1) ir200ExitButton.triggerClick();
            else if (action == 2) ir200AmbButton.triggerClick();
            else if (action == 3 || action == 4)
            {
                const int n = BossBD2Sim::DSP::BossIR200::kNumFactoryMemories;
                applyIr200Memory((ir200MemoryIndex + (action == 4 ? 1 : n - 1)) % n);
            }
        }
        else if (id == P::RC5)
        {
            auto& view = looperView();
            if (action == 4)
            {
                view.getLoopPanel()->showMenu(source);
                return;
            }
            const auto b = static_cast<BossBD2Sim::DSP::BossRC5::Button>(juce::jlimit(0, 3, action));
            view.press(b, true);
            view.press(b, false);
        }
        else if (id == P::EX4)
        {
            // Blocks 1 to 4 and the effect's name, as on the display; then how the blocks connect.
            const auto where = action == BossBD2Sim::UI::kEx4TouchName
                                   ? juce::Point<float>(60.0f, 70.0f)
                                   : BossBD2Sim::UI::ex4BlockRect(ex4Screen.structure, juce::jlimit(0, 3, action)).getCentre();
            multiView().touchDisplay(where, source);
        }
        else if (id == P::NAM)
        {
            if (action == 0)      stepNamPedalCapture(-1);
            else if (action == 1) showNamPedalCaptureMenu(&source);
            else if (action == 2) stepNamPedalCapture(1);
        }
        repaint();
    };
    quickEditor.getMeterValue = [this]
    {
        switch (quickEditor.getPedal())
        {
            case BossBD2Sim::PedalID::CP1X: return lastCp1GrDb;
            case BossBD2Sim::PedalID::BC1X: return lastBc1xGrDb;
            case BossBD2Sim::PedalID::NS1X: return std::min(lastNs1xRedDb, 60.0f) / 4.3f;
            default:                        return 0.0f;
        }
    };
    quickEditor.getDisplayPage = [this] { return ir200LcdPage; };
    quickEditor.getSelectedBlock = [this] { return multiView().getSelectedBlock(); };
    addChildComponent(quickEditor);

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

    pedalPrevBtn.onClick = [this, setRouting] { setRouting(nextSoloRouteIndex(-1)); };

    pedalNextBtn.onClick = [this, setRouting] { setRouting(nextSoloRouteIndex(1)); };

    pedalSelectBtn.onClick = [this]
    {
        // "Ver um pedal" and "+ PEDAIS" are one place now: the showroom, on the pedal on screen.
        const int r = lastRoutingMode;
        if (r != static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
            libraryDrawer.selectPedal(BossBD2Sim::routeIndexToPedalID(r));
        setLibraryDrawerOpen(true, -1, false);
    };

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
        const auto* meta = BossBD2Sim::getPedalMetadata(BossBD2Sim::routeIndexToPedalID(lastRoutingMode));
        if (meta == nullptr)
            return;
        if (auto* param = audioProcessor.getAPVTS().getParameter(meta->bypassParamId))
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
    navPrevPedalBtn.onClick = [this, setRouting] { setRouting(nextSoloRouteIndex(-1)); };
    navNextPedalBtn.onClick = [this, setRouting] { setRouting(nextSoloRouteIndex(1)); };
    addChildComponent(navPrevPedalBtn);
    addChildComponent(navNextPedalBtn);

    muteLoopbackBtn.setClickingTogglesState(false);
    muteLoopbackBtn.onClick = [this]
    {
        // The input mute lives in the processor now (the ENTRADA jack on the case toggles it).
        audioProcessor.setInputMuted(!audioProcessor.isInputMuted());
        repaint();
    };

    addAndMakeVisible(routeChainBtn);
    addAndMakeVisible(ampViewBtn);
    addAndMakeVisible(pedalPrevBtn);
    addAndMakeVisible(pedalSelectBtn);
    addAndMakeVisible(pedalNextBtn);
    addAndMakeVisible(topBypassBtn);
    styleUtilityButton(namQuickBtn);
    namQuickBtn.getProperties().set("dropdownArrow", true);
    namQuickBtn.onClick = [this]
    {
        auto& apvts = audioProcessor.getAPVTS();
        const bool namOn     = (apvts.getRawParameterValue("nam_enabled")->load(std::memory_order_relaxed) >= 0.5f);
        const bool hasModel  = audioProcessor.hasNamModel();
        const auto modelName = audioProcessor.getNamModelName();

        juce::PopupMenu menu;
        menu.addSectionHeader("NEURAL AMP MODELER (NAM)");
        menu.addItem(100, "DESLIGADO (NAM em bypass)", true, !namOn);
        if (hasModel)
            menu.addItem(101, "LIGADO: " + modelName, true, namOn);

        menu.addSeparator();
        menu.addItem(102, "Carregar arquivo .nam...");
        if (hasModel)
            menu.addItem(103, "Remover o NAM carregado");

        // Discover bundled / user .nam captures
        auto bundledNams = BossBD2Sim::ResourcePaths::findAllNamFiles(false);

        if (!bundledNams.isEmpty())
        {
            bundledNams.sort();
            menu.addSeparator();
            menu.addSectionHeader("CAPTURAS TONE3000");
            for (int i = 0; i < bundledNams.size() && i < 32; ++i)
            {
                const auto& f = bundledNams.getReference(i);
                menu.addItem(200 + i, f.getFileNameWithoutExtension(),
                             true, namOn && hasModel && modelName == f.getFileNameWithoutExtension());
            }
        }

        juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(namQuickBtn),
                           [safeThis, bundledNams](int chosen)
                           {
                               if (safeThis == nullptr || chosen == 0)
                                   return;
                               auto& tree = safeThis->audioProcessor.getAPVTS();
                               if (chosen == 100)
                               {
                                   if (auto* p = tree.getParameter("nam_enabled"))
                                       p->setValueNotifyingHost(0.0f);
                                   safeThis->updateUtilityBarLabels();
                               }
                               else if (chosen == 101)
                               {
                                   if (auto* p = tree.getParameter("nam_enabled"))
                                       p->setValueNotifyingHost(1.0f);
                                   safeThis->updateUtilityBarLabels();
                               }
                               else if (chosen == 102)
                               {
                                   safeThis->namFileChooser = std::make_unique<juce::FileChooser>(
                                       "Carregar Neural Amp Modeler (.nam)", juce::File(), "*.nam");
                                   safeThis->namFileChooser->launchAsync(
                                       juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                       [safeThis](const juce::FileChooser& fc)
                                       {
                                           if (safeThis == nullptr)
                                               return;
                                           const auto file = fc.getResult();
                                           if (file.existsAsFile() && safeThis->audioProcessor.loadNamModel(file))
                                           {
                                               if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("nam_enabled"))
                                                   p->setValueNotifyingHost(1.0f);
                                               safeThis->updateUtilityBarLabels();
                                           }
                                       });
                               }
                               else if (chosen == 103)
                               {
                                   if (auto* p = tree.getParameter("nam_enabled"))
                                       p->setValueNotifyingHost(0.0f);
                                   safeThis->audioProcessor.clearNamModel();
                                   safeThis->updateUtilityBarLabels();
                               }
                               else if (chosen >= 200 && chosen < 200 + bundledNams.size())
                               {
                                   const auto& f = bundledNams.getReference(chosen - 200);
                                   if (safeThis->audioProcessor.loadNamModel(f))
                                   {
                                       if (auto* p = tree.getParameter("nam_enabled"))
                                           p->setValueNotifyingHost(1.0f);
                                       safeThis->updateUtilityBarLabels();
                                   }
                               }
                           });
    };
    addChildComponent(namQuickBtn);
    styleUtilityButton(proEditToggleBtn);
    proEditToggleBtn.onClick = [this]
    {
        proEditOpen = !proEditOpen;
        updateUtilityBarLabels();
        resized();
        repaint();
    };
    addAndMakeVisible(proEditToggleBtn);

    addChildComponent(proEditBar);
    styleUtilityButton(proEditStereoBtn);
    proEditStereoBtn.onClick = [this]
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter("global_stereo_mode"))
            p->setValueNotifyingHost(p->getValue() < 0.5f ? 1.0f : 0.0f);
        updateUtilityBarLabels();
    };
    proEditBar.addAndMakeVisible(proEditStereoBtn);

    styleUtilityButton(proEditSyncBtn);
    proEditSyncBtn.onClick = [this]
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter("tempo_sync_enabled"))
            p->setValueNotifyingHost(p->getValue() < 0.5f ? 1.0f : 0.0f);
        updateUtilityBarLabels();
    };
    proEditBar.addAndMakeVisible(proEditSyncBtn);

    styleUtilityButton(proEditSubdivBtn);
    proEditSubdivBtn.getProperties().set("dropdownArrow", true);
    proEditSubdivBtn.onClick = [this]
    {
        static constexpr const char* kSubdivs[5] = { "1/4", "1/8", "1/8.", "1/16", "1/4T" };
        const int cur = juce::jlimit(0, 4, juce::roundToInt(
            audioProcessor.getAPVTS().getRawParameterValue("tempo_sync_subdiv")->load(std::memory_order_relaxed)));
        juce::PopupMenu menu;
        menu.addSectionHeader(juce::String::fromUTF8("SUBDIVISÃO DO TEMPO SINCRONIZADO"));
        for (int i = 0; i < 5; ++i)
            menu.addItem(i + 1, kSubdivs[i], true, i == cur);
        juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(proEditSubdivBtn),
                           [safeThis](int chosen)
                           {
                               if (safeThis == nullptr || chosen <= 0)
                                   return;
                               if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("tempo_sync_subdiv"))
                                   p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(chosen - 1)));
                               safeThis->updateUtilityBarLabels();
                           });
    };
    proEditBar.addAndMakeVisible(proEditSubdivBtn);

    styleUtilityButton(proEditAmpBtn, juce::Colour(0xff232a34), juce::Colour(0xffe0eaf8));
    proEditAmpBtn.onClick = [this]
    {
        proEditOpen = false;
        ampViewOpen = true;
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
    };
    proEditBar.addAndMakeVisible(proEditAmpBtn);

    // Roland Cloud "BOSS Effects Pedals" Solo Control Header Bar
    soloHeaderBar.onPrevPedal        = [this] { navPrevPedalBtn.triggerClick(); };
    soloHeaderBar.onNextPedal        = [this] { navNextPedalBtn.triggerClick(); };
    soloHeaderBar.onPedalTitleClick  = [this] { showPedalSelectorMenu(); };
    soloHeaderBar.onPrevPreset       = [this] { presetPrevBtn.triggerClick(); };
    soloHeaderBar.onNextPreset       = [this] { presetNextBtn.triggerClick(); };
    soloHeaderBar.onPresetTitleClick = [this] { presetNameBtn.triggerClick(); };
    soloHeaderBar.onMenuClick        = [this] { showSoloHeaderMenu(); };
    soloHeaderBar.onCopyAB           = [this] { copyCompareSlot(); };
    soloHeaderBar.onSelectSlotAB     = [this](int slot) { selectCompareSlot(slot); };
    soloHeaderBar.onUndo             = [this] { performUndo(); };
    soloHeaderBar.onRedo             = [this] { performRedo(); };
    soloHeaderBar.onToggleProEdit    = [this]
    {
        proEditOpen = !proEditOpen;
        updateUtilityBarLabels();
        resized();
        repaint();
    };
    addChildComponent(soloHeaderBar);
    captureUndoSnapshotIfChanged(true);

    addAndMakeVisible(oversamplingBtn);
    addAndMakeVisible(libraryToggleBtn);

    // Concise, descriptive tooltips for all top header & Pro Edit controls
    routeChainBtn.setTooltip(juce::String::fromUTF8("PEDALEIRA\nMostra os 8 pedais da pedaleira na ordem do sinal."));
    ampViewBtn.setTooltip(juce::String::fromUTF8("AMPS\nAbre o painel de amplificadores, gabinetes, IRs e NAM."));
    pedalPrevBtn.setTooltip(juce::String::fromUTF8("PEDAL ANTERIOR\nSeleciona o pedal anterior para visualização solo."));
    pedalSelectBtn.setTooltip(juce::String::fromUTF8("PEDAIS\nAbre a coleção de pedais, mostrando este de perto."));
    pedalNextBtn.setTooltip(juce::String::fromUTF8("PRÓXIMO PEDAL\nSeleciona o próximo pedal para visualização solo."));
    proEditToggleBtn.setTooltip(juce::String::fromUTF8("CONTROLES AVANÇADOS\nMostra ou oculta controles extras (estéreo, sincronia de tempo e amp)."));
    proEditStereoBtn.setTooltip(juce::String::fromUTF8("ESTÉREO / MONO\nAlterna o processamento de saída entre estéreo e mono."));
    proEditSyncBtn.setTooltip(juce::String::fromUTF8("SINCRONIA\nSincroniza delays e modulações com o BPM do projeto."));
    proEditSubdivBtn.setTooltip(juce::String::fromUTF8("FIGURA RÍTMICA\nDefine a figura rítmica (1/4, 1/8 etc.) da sincronia de tempo."));
    proEditAmpBtn.setTooltip(juce::String::fromUTF8("AMP\nAtalho direto para a tela de amplificadores e gabinetes."));
    px1PositionBtn.setTooltip(juce::String::fromUTF8("POSIÇÃO DO J-VT\nAlterna o J-VT entre Pré (antes do drive) e Pós (depois)."));
    oversamplingBtn.setTooltip(juce::String::fromUTF8("OVERSAMPLING\nAumenta a taxa interna (4x = mais fiel e menos aliasing; 1x = menor uso de CPU)."));
    muteLoopbackBtn.setTooltip(juce::String::fromUTF8("SILENCIAR ENTRADA\nSilencia a entrada para evitar microfonia."));
    infoBtn.setClickingTogglesState(true);
    infoBtn.setToggleState(tooltipWindow.tipsEnabled, juce::dontSendNotification);
    infoBtn.setTooltip(juce::String::fromUTF8("DICAS\nLiga ou desliga estas explicações ao passar o mouse. A escolha fica salva."));
    infoBtn.setWantsKeyboardFocus(false);
    infoBtn.onClick = [this]
    {
        tooltipWindow.tipsEnabled = infoBtn.getToggleState();
        if (!tooltipWindow.tipsEnabled)
            tooltipWindow.hideTip();
        saveTipsEnabled(tooltipWindow.tipsEnabled);
        styleInfoButton();
    };
    styleInfoButton();
    addAndMakeVisible(infoBtn);
    libraryToggleBtn.setTooltip(juce::String::fromUTF8("PEDAIS\nTodos os pedais num lugar só: clique num para ver de perto, abrir sozinho ou colocar na pedaleira."));
    presetPrevBtn.setTooltip(juce::String::fromUTF8("PRESET ANTERIOR\nCarrega o preset anterior da lista."));
    presetNameBtn.setTooltip(juce::String::fromUTF8("PRESETS\nAbre o menu de presets de fábrica e do usuário."));
    presetNextBtn.setTooltip(juce::String::fromUTF8("PRÓXIMO PRESET\nCarrega o próximo preset da lista."));
    presetSaveBtn.setTooltip(juce::String::fromUTF8("SALVAR\nSalva as configurações atuais como um novo preset."));
    presetMenuBtn.setTooltip(juce::String::fromUTF8("MAIS OPÇÕES\nMais opções de preset (salvar como, voltar ao salvo, apagar, abrir a pasta)."));
    cleanResetBtn.setTooltip(juce::String::fromUTF8("ZERAR PEDALEIRA\nDesliga todos os pedais, amp, caixa e NAM e limpa delays e reverbs na hora."));
    updateAvailableBtn.setTooltip(juce::String::fromUTF8("ATUALIZAÇÃO\nClique para abrir a página de download."));
    ampTogglePillBtn.setTooltip(juce::String::fromUTF8("AMP\nLiga ou desliga o estágio de amplificador."));
    cabTogglePillBtn.setTooltip(juce::String::fromUTF8("CAIXA\nLiga ou desliga a caixa, ou troca o IR (resposta de impulso)."));
    fxLoopPillBtn.setTooltip(juce::String::fromUTF8("LOOP DE EFEITOS\nAlterna os efeitos (modulação, delay, reverb) entre antes e depois do amp."));
    topBypassBtn.setTooltip(juce::String::fromUTF8("LIGA / DESLIGA\nLiga ou desliga o pedal que está na tela."));
    outputGainSlider.setTooltip(juce::String::fromUTF8("SAÍDA\nAjusta o volume final de saída da pedaleira."));
    trimDownBtn.setTooltip(juce::String::fromUTF8("ENTRADA −\nReduz o ganho de entrada em passos."));
    inputTrimSlider.setTooltip(juce::String::fromUTF8("ENTRADA\nAjusta o nível do sinal da guitarra antes do primeiro pedal."));
    trimUpBtn.setTooltip(juce::String::fromUTF8("ENTRADA +\nAumenta o ganho de entrada em passos."));
    addChildComponent(muteLoopbackBtn);
    muteLoopbackBtn.setVisible(false); // moved into the AJUSTES menu
    {
        static bool sAutoSelectScheduled = false;
        if (!sAutoSelectScheduled && BossBD2Sim::StandaloneMuteBridge::autoSelectExternalInterface != nullptr)
        {
            sAutoSelectScheduled = true;
            juce::Timer::callAfterDelay(350, []
            {
                if (BossBD2Sim::StandaloneMuteBridge::autoSelectExternalInterface != nullptr)
                    BossBD2Sim::StandaloneMuteBridge::autoSelectExternalInterface();
            });
        }
    }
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
    libraryDrawer.getPedalImage    = [this](BossBD2Sim::PedalID id) -> const juce::Image&
    {
        return getPedalPreviewWithKnobs(id);
    };
    libraryDrawer.onPedalHoverChanged = [this](BossBD2Sim::PedalID id, int cardCenterY)
    {
        if (hoveredLibraryPedal != id || hoveredLibraryCardY != cardCenterY)
        {
            if (id != hoveredLibraryPedal)
                libraryBalloonAnim = (id != BossBD2Sim::PedalID::Empty) ? 0.10f : 0.0f;
            hoveredLibraryPedal = id;
            hoveredLibraryCardY = cardCenterY;
            repaint();
        }
    };

    pedalSelector.getPedalImage = [this](BossBD2Sim::PedalID id) -> const juce::Image&
    {
        return getPedalPreviewWithKnobs(id);
    };
    pedalSelector.onBoardSelected = [this]
    {
        ampViewOpen = false;
        if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(static_cast<int>(BossBD2Sim::PedalRoute::AllChain))));
        setPedalSelectorOpen(false);
    };
    pedalSelector.onOpenLibrary = [this]
    {
        setPedalSelectorOpen(false);
        libraryToggleBtn.triggerClick();
    };
    pedalSelector.onPedalSelected = [this](BossBD2Sim::PedalID pid, bool /*isMounted*/)
    {
        ampViewOpen = false;
        const int routeIdx = BossBD2Sim::pedalIdToRouteIndex(pid);
        if (routeIdx >= 0)
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(routeIdx)));
        }
        setPedalSelectorOpen(false);
    };
    pedalSelector.onPedalHoverChanged = [this](BossBD2Sim::PedalID id, int cardCenterY)
    {
        if (hoveredSelectorPedal != id || hoveredSelectorCardY != cardCenterY)
        {
            if (id != hoveredSelectorPedal)
                selectorBalloonAnim = (id != BossBD2Sim::PedalID::Empty) ? 0.10f : 0.0f;
            hoveredSelectorPedal = id;
            hoveredSelectorCardY = cardCenterY;
            repaint();
        }
    };
    addChildComponent(pedalSelector);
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
    libraryDrawer.onPlaceInSlot = [this](BossBD2Sim::PedalID id, int slot)
    {
        auto& pm = audioProcessor.getPresetManager();
        pm.assignPedalToSlot(slot, id);
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
        if (closeLibraryOnSelect)
            setLibraryDrawerOpen(false);
        else
            libraryDrawer.refreshSlotStatus(pm.getCurrentSlots(), libraryTargetSlot);
    };
    libraryDrawer.onRemoveFromSlot = [this](int slot)
    {
        auto& pm = audioProcessor.getPresetManager();
        pm.removePedalFromSlot(slot);
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
        libraryDrawer.refreshSlotStatus(pm.getCurrentSlots(), libraryTargetSlot);
    };
    libraryDrawer.onOpenSolo = [this](BossBD2Sim::PedalID pid)
    {
        ampViewOpen = false;
        const int routeIdx = BossBD2Sim::pedalIdToRouteIndex(pid);
        setLibraryDrawerOpen(false);
        if (routeIdx >= 0)
            if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
                param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(routeIdx)));
    };
    overlayCatcher.onClick = [this](juce::Point<float> p) { handleOverlayClick(p.roundToInt()); };
    addChildComponent(overlayCatcher);
    addChildComponent(libraryDrawer);
    addChildComponent(ampCabPanel);

    // --- Top Header: Row 2 (40 px — Proactive Presets + Quick AMP/CAB/FX LOOP pills + Trim) ---
    styleUtilityButton(presetPrevBtn, juce::Colour(0x00000000), juce::Colour(0xff9aa5b5));
    styleUtilityButton(presetNameBtn, juce::Colour(0x00000000), juce::Colour(0xffeef2f8));
    presetNameBtn.getProperties().set("dropdownArrow", true);
    styleUtilityButton(presetNextBtn, juce::Colour(0x00000000), juce::Colour(0xff9aa5b5));
    styleUtilityButton(presetSaveBtn, juce::Colour(0xff262c36), juce::Colour(0xffe0e8f5));
    styleUtilityButton(presetMenuBtn, juce::Colour(0x00000000), juce::Colour(0xff9aa5b5));
    styleUtilityButton(cleanResetBtn, juce::Colour(0xff172a36), juce::Colour(0xff7de8d0));
    styleUtilityButton(updateAvailableBtn, juce::Colour(0xff1e4d7b), juce::Colour(0xffeaf6ff));
    styleUtilityButton(ampTogglePillBtn);
    styleUtilityButton(cabTogglePillBtn);
    styleUtilityButton(fxLoopPillBtn);
    styleUtilityButton(trimDownBtn, juce::Colour(0x00000000), juce::Colour(0xffb4c0d0));
    styleUtilityButton(trimUpBtn,   juce::Colour(0x00000000), juce::Colour(0xffb4c0d0));

    ampTogglePillBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("amp_enabled"))
            param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
        updateUtilityBarLabels();
    };
    cabTogglePillBtn.getProperties().set("dropdownArrow", true);
    cabTogglePillBtn.onClick = [this]
    {
        auto& apvts = audioProcessor.getAPVTS();
        const bool cabOn     = (apvts.getRawParameterValue("cab_enabled")->load(std::memory_order_relaxed) >= 0.5f);
        const int cabIdx     = juce::jlimit(0, 6, juce::roundToInt(apvts.getRawParameterValue("cab_model")->load(std::memory_order_relaxed)));
        const bool namOn     = (apvts.getRawParameterValue("nam_enabled")->load(std::memory_order_relaxed) >= 0.5f);
        const bool hasNam    = audioProcessor.hasNamModel();
        const auto namName   = audioProcessor.getNamModelName();

        juce::PopupMenu menu;
        menu.addSectionHeader("CAIXA / IR (GUITARRA E BAIXO)");
        menu.addItem(100, "DESLIGADO (sem caixa nem NAM)", true, !cabOn && !namOn);
        menu.addSeparator();
        menu.addSectionHeader("CAIXAS DE GUITARRA");
        menu.addItem(1, "1x12 JP Custom aberta (limpo / blues)", true, cabOn && cabIdx == 0);
        menu.addItem(2, "2x12 JC-120 brilhante (chorus / jazz)", true, cabOn && cabIdx == 1);
        menu.addItem(3, "4x12 Vintage V30 (rock / alto ganho)", true, cabOn && cabIdx == 2);
        menu.addItem(5, juce::String::fromUTF8("FRFR plana (violão / faixa completa)"), true, cabOn && cabIdx == 4);
        menu.addSeparator();
        menu.addSectionHeader("CAIXAS DE BAIXO");
        menu.addItem(6, "Baixo 1x15 vintage (quente / redondo)", true, cabOn && cabIdx == 5);
        menu.addItem(7, "Baixo 4x10 moderno (pegada / clareza)", true, cabOn && cabIdx == 6);
        menu.addSeparator();
        menu.addItem(4, juce::String::fromUTF8("IR próprio (.wav)"), true, cabOn && cabIdx == 3);

        menu.addSeparator();
        menu.addSectionHeader("NEURAL AMP MODELER (NAM)");
        if (hasNam)
            menu.addItem(150, namOn ? ("Desligar NAM (" + namName + ")") : (juce::String::fromUTF8("Último usado: ") + namName), true, namOn);
        menu.addItem(151, "Carregar arquivo .nam...");
        menu.addItem(152, "Abrir a pasta de NAM...");

        BossBD2Sim::ResourcePaths::getWritableNamPresetsDir();
        auto namFiles = BossBD2Sim::ResourcePaths::findAllNamFiles(true);

        if (!namFiles.isEmpty())
        {
            namFiles.sort();
            juce::StringArray groupNames;
            for (const auto& f : namFiles)
            {
                const auto p = f.getParentDirectory().getFileName();
                const auto gName = (p == "NAM") ? juce::String("Biblioteca") : p;
                if (!groupNames.contains(gName))
                    groupNames.add(gName);
            }
            groupNames.sort(true);

            for (const auto& gName : groupNames)
            {
                juce::PopupMenu subMenu;
                int count = 0;
                for (int i = 0; i < namFiles.size() && i < 128; ++i)
                {
                    const auto& f = namFiles.getReference(i);
                    const auto p = f.getParentDirectory().getFileName();
                    const auto itemGroup = (p == "NAM") ? juce::String("Biblioteca") : p;
                    if (itemGroup == gName)
                    {
                        subMenu.addItem(200 + i, f.getFileNameWithoutExtension(),
                                        true, namOn && hasNam && namName == f.getFileNameWithoutExtension());
                        ++count;
                    }
                }
                if (count > 0)
                    menu.addSubMenu("NAM: " + gName + " (" + juce::String(count) + ")", subMenu);
            }
        }

        juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(cabTogglePillBtn),
                           [safeThis, namFiles](int chosen)
                           {
                               if (safeThis == nullptr || chosen == 0)
                                   return;
                               auto& tree = safeThis->audioProcessor.getAPVTS();
                               if (chosen == 100)
                               {
                                   if (auto* p = tree.getParameter("cab_enabled"))
                                       p->setValueNotifyingHost(0.0f);
                                   if (auto* p = tree.getParameter("nam_enabled"))
                                       p->setValueNotifyingHost(0.0f);
                               }
                               else if (chosen >= 1 && chosen <= 7)
                               {
                                   if (auto* m = tree.getParameter("cab_model"))
                                       m->setValueNotifyingHost(m->convertTo0to1(static_cast<float>(chosen - 1)));
                                   if (auto* p = tree.getParameter("cab_enabled"))
                                       p->setValueNotifyingHost(1.0f);
                               }
                               else if (chosen == 150)
                               {
                                   if (auto* p = tree.getParameter("nam_enabled"))
                                       p->setValueNotifyingHost(p->getValue() < 0.5f ? 1.0f : 0.0f);
                               }
                               else if (chosen == 151)
                               {
                                   safeThis->namFileChooser = std::make_unique<juce::FileChooser>(
                                       "Carregar Neural Amp Modeler (.nam)", juce::File(), "*.nam");
                                   safeThis->namFileChooser->launchAsync(
                                       juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                       [safeThis](const juce::FileChooser& fc)
                                       {
                                           if (safeThis == nullptr)
                                               return;
                                           const auto file = fc.getResult();
                                           if (file.existsAsFile() && safeThis->audioProcessor.loadNamModel(file))
                                           {
                                               if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("nam_enabled"))
                                                   p->setValueNotifyingHost(1.0f);
                                               if (auto* c = safeThis->audioProcessor.getAPVTS().getParameter("cab_enabled"))
                                                   c->setValueNotifyingHost(0.0f);
                                               safeThis->updateUtilityBarLabels();
                                           }
                                       });
                                   return;
                               }
                               else if (chosen == 152)
                               {
                                   const auto userPresetsNamDir = BossBD2Sim::ResourcePaths::getWritableNamPresetsDir();
                                   userPresetsNamDir.revealToUser();
                                   return;
                               }
                               else if (chosen >= 200 && chosen < 200 + namFiles.size())
                               {
                                   const auto& f = namFiles.getReference(chosen - 200);
                                   if (safeThis->audioProcessor.loadNamModel(f))
                                   {
                                       if (auto* p = tree.getParameter("nam_enabled"))
                                           p->setValueNotifyingHost(1.0f);
                                       if (auto* c = tree.getParameter("cab_enabled"))
                                           c->setValueNotifyingHost(0.0f);
                                   }
                               }
                               safeThis->updateUtilityBarLabels();
                           });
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
    cleanResetBtn.onClick = [this]
    {
        audioProcessor.getPresetManager().loadInitPreset(true);
        audioProcessor.requestDspReset();
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
        syncSoloHeaderBar();
        repaint();
    };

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
    addAndMakeVisible(cleanResetBtn);
    updateAvailableBtn.onClick = [this]
    {
        const auto target = latestUpdateInfo.releaseUrl.isNotEmpty()
                                ? latestUpdateInfo.releaseUrl
                                : juce::String(BossBD2Sim::UpdateChecker::kReleasesFallbackUrl);
        juce::URL(target).launchInDefaultBrowser();
    };
    addChildComponent(updateAvailableBtn);
    triggerUpdateCheck(false);
    addAndMakeVisible(ampTogglePillBtn);
    addAndMakeVisible(cabTogglePillBtn);
    addAndMakeVisible(fxLoopPillBtn);
    addAndMakeVisible(trimDownBtn);
    addAndMakeVisible(inputTrimSlider);

    configureKnob(outputGainSlider, 0.0);
    outputGainSlider.setRange(-12.0, 12.0, 0.1);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(outputGainSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(outputGainSlider);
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
    tu3wStreamBtn.setTooltip(juce::String::fromUTF8("J-AF · BOTÃO ESQUERDO\nAlterna fluxo/cents (segure 1 s para brilho alto) / baixa a referência."));
    tu3wStreamBtn.onClick = [this]
    {
        if (tu3wPitchCalibFrames > 0)
        {
            if (auto* p = audioProcessor.getAPVTS().getParameter("tu3wRefPitch"))
            {
                const int cur = juce::roundToInt(audioProcessor.getAPVTS().getRawParameterValue("tu3wRefPitch")->load());
                const int nxt = juce::jlimit(436, 445, cur - 1);
                p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(nxt)));
            }
            tu3wPitchCalibFrames = 150;
            repaint();
            return;
        }
        if (auto* param = audioProcessor.getAPVTS().getParameter("tu3wDisplayMode"))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };
    tu3wStreamBtn.onLongPress = [this]
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter("tu3wHighBright"))
        {
            const bool next = p->getValue() < 0.5f;
            p->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
        repaint();
    };

    tu3wModeBtn.setTooltip(juce::String::fromUTF8("J-AF · MODO\nModo (cromático / guitarra / baixo e bemóis) / sobe a referência."));
    tu3wModeBtn.onClick = [this]
    {
        if (tu3wPitchCalibFrames > 0)
        {
            if (auto* p = audioProcessor.getAPVTS().getParameter("tu3wRefPitch"))
            {
                const int cur = juce::roundToInt(audioProcessor.getAPVTS().getRawParameterValue("tu3wRefPitch")->load());
                const int nxt = juce::jlimit(436, 445, cur + 1);
                p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(nxt)));
            }
            tu3wPitchCalibFrames = 150;
            repaint();
            return;
        }
        if (auto* p = audioProcessor.getAPVTS().getParameter("tu3wTuningMode"))
        {
            const int cur = juce::roundToInt(audioProcessor.getAPVTS().getRawParameterValue("tu3wTuningMode")->load());
            const int nxt = (cur + 1) % 14;
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(nxt)));
            tu3wModeOverlayFrames = 48;
            repaint();
        }
    };

    tu3wPitchBtn.setTooltip(juce::String::fromUTF8("J-AF · REFERÊNCIA\nCalibração da referência (Lá4 = 436 a 445 Hz)."));
    tu3wPitchBtn.setAlpha(0.0f);
    tu3wPitchBtn.onClick = [this]
    {
        tu3wPitchCalibFrames = (tu3wPitchCalibFrames > 0) ? 0 : 150;
        repaint();
    };

    addAndMakeVisible(tu3wStreamBtn);
    addAndMakeVisible(tu3wModeBtn);
    addAndMakeVisible(tu3wPitchBtn);
    addAndMakeVisible(tu3wFootswitchButton);

    // --- XS-1 Poly Shifter Controls ---
    configureKnob(xs1BalanceSlider, 0.50);
    configureKnob(xs1ShiftSlider, 7.0);
    xs1ShiftSlider.setRange(0.0, 9.0, 1.0);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(xs1BalanceSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatBlackRed);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(xs1ShiftSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatBlackRed);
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
    for (auto* ks : { &cp1xLevelSlider, &cp1xAttackSlider, &cp1xRatioSlider, &cp1xCompSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*ks, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
        addAndMakeVisible(*ks);
    }
    cp1xFootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(cp1xFootswitchButton);

    // --- BP-1W Controls ---
    configureKnob(bp1wLevelSlider, 0.50);
    configureKnob(bp1wGainSlider, 0.45);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bp1wLevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(bp1wGainSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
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

    // Same screen, shown inside the quick editor under the board.
    px1QuickDisplay.onSelectModel    = px1Display.onSelectModel;
    px1QuickDisplay.onApplySwapSlot  = px1Display.onApplySwapSlot;
    px1QuickDisplay.onTogglePosition = togglePx1PrePost;
    addChildComponent(px1QuickDisplay);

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
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ce2wRateSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ce2wDepthSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(ce2wRateSlider);
    addAndMakeVisible(ce2wDepthSlider);
    addAndMakeVisible(ce2wModeSwitch);
    addAndMakeVisible(ce2wFootswitchButton);

    // --- DM-2w Controls ---
    configureKnob(dm2wRepeatRateSlider, 0.45);
    configureKnob(dm2wIntensitySlider, 0.38);
    configureKnob(dm2wEchoSlider, 0.50);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(dm2wRepeatRateSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(dm2wIntensitySlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(dm2wEchoSlider,       BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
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
    mo2ModeSlider.setRotaryParameters(1.86f * std::numbers::pi_v<float>,
                                      2.14f * std::numbers::pi_v<float>,
                                      true);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2BalanceSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2ToneSlider,    BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2DetuneSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(mo2ModeSlider,    BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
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
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6ELevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatBlackRed);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6ToneSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatBlackRed);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6TimeSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatBlackRed);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(rv6ModeSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatBlackRed);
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
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2LevelSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2TopSlider,   BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2BodySlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ac2ModeSlider,  BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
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
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*ks, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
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
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3ELevelSlider,    BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3LowFilterSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3RateSlider,      BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ceb3DepthSlider,     BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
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
    ns1xModeSlider.setRange(0.0, 2.0, 1.0);
    ns1xModeSlider.setRotaryParameters(1.75f * std::numbers::pi_v<float>,
                                       2.25f * std::numbers::pi_v<float>,
                                       true);
    for (auto* ks : { &ns1xThresholdSlider, &ns1xDecaySlider, &ns1xDampSlider, &ns1xModeSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*ks, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossFlatSilver);
        addAndMakeVisible(*ks);
    }
    ns1xKeyButton.setClickingTogglesState(true);
    ns1xKeyButton.setButtonText("CTRL: ENT.");
    ns1xKeyButton.onStateChange = [this] { ns1xKeyButton.setButtonText(ns1xKeyButton.getToggleState() ? "CTRL: 4CM" : "CTRL: ENT."); };
    styleUtilityButton(ns1xKeyButton, juce::Colour(0xff22262e), juce::Colour(0xffe8ecf2));
    addAndMakeVisible(ns1xKeyButton);
    ns1xFootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(ns1xFootswitchButton);

    // --- IR-2 Amp & Cabinet Controls ---
    configureKnob(ir2TypeSlider,     5.0);
    ir2TypeSlider.setRange(0.0, 10.0, 1.0);
    ir2TypeSlider.setRotaryParameters(0.75f * std::numbers::pi_v<float>,
                                      2.25f * std::numbers::pi_v<float>,
                                      true);
    BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(ir2TypeSlider, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
    addAndMakeVisible(ir2TypeSlider);

    configureKnob(ir2LevelSlider,    0.55);
    configureKnob(ir2GainSlider,     0.50);
    configureKnob(ir2BassSlider,     0.50);
    configureKnob(ir2AmbienceSlider, 0.25);
    configureKnob(ir2TrebleSlider,   0.50);
    configureKnob(ir2MiddleSlider,   0.50);
    for (auto* outer : { &ir2LevelSlider, &ir2BassSlider, &ir2TrebleSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*outer, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricOuter);
        addAndMakeVisible(*outer);
    }
    for (auto* inner : { &ir2GainSlider, &ir2AmbienceSlider, &ir2MiddleSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*inner, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::RT2ConcentricInner);
        addAndMakeVisible(*inner);
    }
    ir2ChannelButton.setClickingTogglesState(true);
    ir2ChannelButton.setButtonText("CANAL A");
    ir2ChannelButton.onStateChange = [this] { ir2ChannelButton.setButtonText(ir2ChannelButton.getToggleState() ? "CANAL B" : "CANAL A"); };
    styleUtilityButton(ir2ChannelButton, juce::Colour(0xff1b3a29), juce::Colour(0xff80ffaa));
    addAndMakeVisible(ir2ChannelButton);
    ir2FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(ir2FootswitchButton);

    // OD-1 OverDrive controls (2 knobs: LEVEL, OVER DRIVE; classic BOSS pad)
    configureKnob(od1LevelSlider, 0.55);
    configureKnob(od1DriveSlider, 0.50);
    for (auto* s : { &od1LevelSlider, &od1DriveSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*s, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*s);
    }
    od1FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(od1FootswitchButton);

    // SD-1 Super OverDrive controls (3 knobs: LEVEL, smaller center TONE, DRIVE; classic BOSS pad)
    configureKnob(sd1LevelSlider, 0.55);
    configureKnob(sd1ToneSlider,  0.50);
    configureKnob(sd1DriveSlider, 0.50);
    for (auto* s : { &sd1LevelSlider, &sd1ToneSlider, &sd1DriveSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*s, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*s);
    }
    sd1FootswitchButton.setShowWazaBadge(false);
    addAndMakeVisible(sd1FootswitchButton);

    // SD-1W Super OverDrive Waza Craft controls (S/C switch + LEVEL, TONE, DRIVE; Waza Craft pad)
    sd1wModeSwitch.setClickingTogglesState(true);
    addAndMakeVisible(sd1wModeSwitch);
    configureKnob(sd1wLevelSlider, 0.55);
    configureKnob(sd1wToneSlider,  0.50);
    configureKnob(sd1wDriveSlider, 0.50);
    for (auto* s : { &sd1wLevelSlider, &sd1wToneSlider, &sd1wDriveSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*s, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*s);
    }
    sd1wFootswitchButton.setShowWazaBadge(true);
    addAndMakeVisible(sd1wFootswitchButton);

    // IR-200 Amp & Dual IR Cabinet controls
    configureKnob(ir200AmpSlider,      6.0);
    ir200AmpSlider.setRange(0.0, 10.0, 1.0);
    configureKnob(ir200CabSlider,      148.0);
    ir200CabSlider.setRange(0.0, 154.0, 1.0);
    configureKnob(ir200GainSlider,     0.50);
    configureKnob(ir200LevelSlider,    0.55);
    configureKnob(ir200BassSlider,     0.50);
    configureKnob(ir200MiddleSlider,   0.50);
    configureKnob(ir200TrebleSlider,   0.50);
    configureKnob(ir200AmbienceSlider, 0.22);
    configureKnob(ir200IrMixSlider,    0.35);
    for (auto* s : { &ir200AmpSlider, &ir200CabSlider, &ir200GainSlider, &ir200LevelSlider,
                     &ir200BassSlider, &ir200MiddleSlider, &ir200TrebleSlider,
                     &ir200AmbienceSlider, &ir200IrMixSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*s, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*s);
    }
    ir200AmpSlider.setTooltip(juce::String::fromUTF8 ("Amp do J-IR: clique para abrir a lista numerada (01–11) ou gire para trocar o amplificador."));
    ir200CabSlider.setTooltip(juce::String::fromUTF8 ("Caixa do J-IR: clique para abrir a lista numerada (001–154 + WAV próprio) ou gire para trocar a caixa."));
    ir200IrMixSlider.setTooltip(juce::String::fromUTF8 ("Memória / mistura de IR do J-IR: clique para abrir os 32 presets oficiais (001–032); gire para ajustar a mistura dos IRs A e B."));

    ir200AmbButton.setButtonText("AMB.");
    styleUtilityButton(ir200AmbButton, juce::Colour(0xff14171c), juce::Colour(0xffeef3fa));
    ir200AmbButton.setTooltip(juce::String::fromUTF8 ("Ambiência do J-IR: alterna entre sala, estúdio e salão."));
    ir200AmbButton.onClick = [this]
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter("ir200_amb_type"))
        {
            const int next = (lastIr200AmbType + 1) % 3;
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(next)));
        }
    };
    addAndMakeVisible(ir200AmbButton);

    ir200FootswitchButton.setShowWazaBadge(false);
    ir200FootswitchButton.setChromeMetalStyle(true);
    addAndMakeVisible(ir200FootswitchButton);

    ir200MenuButton.setButtonText("");
    ir200MenuButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    ir200MenuButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    ir200MenuButton.setAlpha(0.01f);
    ir200MenuButton.setTooltip(juce::String::fromUTF8 ("Menu do J-IR: alterna as telas do display (principal, curva de EQ, IR duplo, ambiência)."));
    ir200MenuButton.onClick = [this]
    {
        ir200LcdPage = (ir200LcdPage + 1) % 4;
        repaint();
    };
    addAndMakeVisible(ir200MenuButton);

    ir200ExitButton.setButtonText("");
    ir200ExitButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    ir200ExitButton.setColour(juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    ir200ExitButton.setAlpha(0.01f);
    ir200ExitButton.setTooltip(juce::String::fromUTF8 ("Sair (J-IR): volta para a tela principal do display."));
    ir200ExitButton.onClick = [this]
    {
        ir200LcdPage = 0;
        repaint();
    };
    addAndMakeVisible(ir200ExitButton);

    ir200MemSwitch.setChromeMetalStyle(true);
    ir200MemSwitch.setMomentaryMode(true);
    ir200MemSwitch.setTooltip(juce::String::fromUTF8 ("Memória do J-IR: avança entre os 32 presets oficiais (001–032, guitarra e baixo)."));
    ir200MemSwitch.onMomentaryPressChanged = [this](bool pressed)
    {
        if (!pressed)
            return;
        const int nextMem = (ir200MemoryIndex + 1) % BossBD2Sim::DSP::BossIR200::kNumFactoryMemories;
        applyIr200Memory(nextMem);
    };
    addAndMakeVisible(ir200MemSwitch);

    // NAM-1 Neural Amp Modeler dedicated pedal controls
    configureKnob(namPedalInputSlider,  0.0);
    configureKnob(namPedalOutputSlider, 0.0);
    configureKnob(namPedalBassSlider,   5.0);
    configureKnob(namPedalMidSlider,    5.0);
    configureKnob(namPedalTrebleSlider, 5.0);
    for (auto* s : { &namPedalInputSlider, &namPedalOutputSlider, &namPedalBassSlider,
                     &namPedalMidSlider, &namPedalTrebleSlider })
    {
        BossBD2Sim::UI::BD2LookAndFeel::setKnobStyle(*s, BossBD2Sim::UI::BD2LookAndFeel::KnobStyle::BossBlackSilverCap);
        addAndMakeVisible(*s);
    }
    namPedalInputSlider.setTooltip(juce::String::fromUTF8 ("Entrada do J-NAM: ganho de entrada na rede neural (-18 a +18 dB)."));
    namPedalOutputSlider.setTooltip(juce::String::fromUTF8 ("Saída do J-NAM: volume de saída do pedal J-NAM (-18 a +18 dB)."));
    namPedalBassSlider.setTooltip(juce::String::fromUTF8 ("Graves do J-NAM: graves do EQ pós-captura."));
    namPedalMidSlider.setTooltip(juce::String::fromUTF8 ("Médios do J-NAM: médios do EQ pós-captura."));
    namPedalTrebleSlider.setTooltip(juce::String::fromUTF8 ("Agudos do J-NAM: agudos do EQ pós-captura."));

    styleUtilityButton(namPedalPrevBtn, juce::Colour(0xff131a26), juce::Colour(0xff8eefff));
    styleUtilityButton(namPedalLoadBtn, juce::Colour(0xff0f2736), juce::Colour(0xff7ef0ff));
    styleUtilityButton(namPedalNextBtn, juce::Colour(0xff131a26), juce::Colour(0xff8eefff));
    namPedalPrevBtn.setTooltip("Captura .nam anterior.");
    namPedalLoadBtn.setTooltip("Escolher ou carregar captura .nam.");
    namPedalNextBtn.setTooltip(juce::String::fromUTF8 ("Próxima captura .nam."));
    namPedalPrevBtn.onClick = [this] { stepNamPedalCapture(-1); };
    namPedalNextBtn.onClick = [this] { stepNamPedalCapture(1); };
    namPedalLoadBtn.onClick = [this] { showNamPedalCaptureMenu(); };
    addAndMakeVisible(namPedalPrevBtn);
    addAndMakeVisible(namPedalLoadBtn);
    addAndMakeVisible(namPedalNextBtn);

    namPedalGateBtn.setClickingTogglesState(true);
    namPedalEqBtn.setClickingTogglesState(true);
    styleUtilityButton(namPedalGateBtn, juce::Colour(0xff151c27), juce::Colour(0xffcfd8e6));
    styleUtilityButton(namPedalEqBtn,   juce::Colour(0xff151c27), juce::Colour(0xffcfd8e6));
    namPedalGateBtn.setTooltip(juce::String::fromUTF8 ("Noise gate do J-NAM: liga ou desliga o gate de entrada."));
    namPedalEqBtn.setTooltip(juce::String::fromUTF8 ("EQ de 3 bandas do J-NAM: liga ou desliga o equalizador depois da captura."));
    addAndMakeVisible(namPedalGateBtn);
    addAndMakeVisible(namPedalEqBtn);

    namPedalFootswitchButton.setShowWazaBadge(false);
    namPedalFootswitchButton.setChromeMetalStyle(true);
    namPedalFootswitchButton.setTooltip(juce::String::fromUTF8 ("Liga ou desliga o pedal J-NAM (Neural Amp Modeler)."));
    addAndMakeVisible(namPedalFootswitchButton);

    for (std::size_t i = 0; i < extraViews.size(); ++i)
    {
        extraViews[i] = std::make_unique<BossBD2Sim::UI::ExtraPedalView>(
            audioProcessor.getAPVTS(), BossBD2Sim::kExtraPedals[i], lookAndFeel, audioProcessor.getLooper(), audioProcessor.getLoopMemories(),
            [this](juce::Component& c, const juce::String& id) { tagControl(c, id); },
            [this](juce::Slider& s, double def) { configureKnob(s, def); });
        addChildComponent(*extraViews[i]);
    }

    auto& apvts = audioProcessor.getAPVTS();
    tu3wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "tu3wBypass", tu3wFootswitchButton); tagControl(tu3wFootswitchButton, "tu3wBypass");

    xs1BalanceAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "xs1_balance", xs1BalanceSlider); tagControl(xs1BalanceSlider, "xs1_balance");
    xs1ShiftAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "xs1_shift", xs1ShiftSlider); tagControl(xs1ShiftSlider, "xs1_shift");
    xs1SwitchModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "xs1_switch_mode", xs1SwitchModeSwitch); tagControl(xs1SwitchModeSwitch, "xs1_switch_mode");
    xs1BypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "xs1_bypass", xs1FootswitchButton); tagControl(xs1FootswitchButton, "xs1_bypass");

    cp1xLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xLevel", cp1xLevelSlider); tagControl(cp1xLevelSlider, "cp1xLevel");
    cp1xAttackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xAttack", cp1xAttackSlider); tagControl(cp1xAttackSlider, "cp1xAttack");
    cp1xRatioAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xRatio", cp1xRatioSlider); tagControl(cp1xRatioSlider, "cp1xRatio");
    cp1xCompAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "cp1xComp", cp1xCompSlider); tagControl(cp1xCompSlider, "cp1xComp");
    cp1xBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "cp1xBypass", cp1xFootswitchButton); tagControl(cp1xFootswitchButton, "cp1xBypass");

    bp1wLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bp1wLevel", bp1wLevelSlider); tagControl(bp1wLevelSlider, "bp1wLevel");
    bp1wGainAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bp1wGain", bp1wGainSlider); tagControl(bp1wGainSlider, "bp1wGain");
    bp1wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bp1wBypass", bp1wFootswitchButton); tagControl(bp1wFootswitchButton, "bp1wBypass");

    levelAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "level", levelSlider); tagControl(levelSlider, "level");
    gainAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gain", gainSlider); tagControl(gainSlider, "gain");
    toneAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "tone", toneSlider); tagControl(toneSlider, "tone");
    inputTrimAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "inputTrim", inputTrimSlider); tagControl(inputTrimSlider, "inputTrim");
    outputGainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "outputGain", outputGainSlider); tagControl(outputGainSlider, "outputGain");
    wazaModeAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "wazaMode", wazaSwitch); tagControl(wazaSwitch, "wazaMode");
    bypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", footswitchButton); tagControl(footswitchButton, "bypass");

    px1P1Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "px1_p1", px1P1Slider); tagControl(px1P1Slider, "px1_p1");
    px1P2Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "px1_p2", px1P2Slider); tagControl(px1P2Slider, "px1_p2");
    px1P3Attachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "px1_p3", px1P3Slider); tagControl(px1P3Slider, "px1_p3");
    px1BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "px1_bypass", px1FootswitchButton); tagControl(px1FootswitchButton, "px1_bypass");

    ce2wRateAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ce2wRate", ce2wRateSlider); tagControl(ce2wRateSlider, "ce2wRate");
    ce2wDepthAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ce2wDepth", ce2wDepthSlider); tagControl(ce2wDepthSlider, "ce2wDepth");
    ce2wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ce2wBypass", ce2wFootswitchButton); tagControl(ce2wFootswitchButton, "ce2wBypass");

    dm2wRepeatRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dm2wRepeatRate", dm2wRepeatRateSlider); tagControl(dm2wRepeatRateSlider, "dm2wRepeatRate");
    dm2wIntensityAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dm2wIntensity", dm2wIntensitySlider); tagControl(dm2wIntensitySlider, "dm2wIntensity");
    dm2wEchoAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "dm2wEcho", dm2wEchoSlider); tagControl(dm2wEchoSlider, "dm2wEcho");
    dm2wModeAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dm2wMode", dm2wModeSwitch); tagControl(dm2wModeSwitch, "dm2wMode");
    dm2wBypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dm2wBypass", dm2wFootswitchButton); tagControl(dm2wFootswitchButton, "dm2wBypass");

    dc2wModeAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dc2w_mode", dc2wModeSwitch); tagControl(dc2wModeSwitch, "dc2w_mode");
    dc2wBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "dc2w_bypass", dc2wFootswitchButton); tagControl(dc2wFootswitchButton, "dc2w_bypass");

    rt2LevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_level", rt2LevelSlider); tagControl(rt2LevelSlider, "rt2_level");
    rt2DriveAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_drive", rt2DriveSlider); tagControl(rt2DriveSlider, "rt2_drive");
    rt2SlowAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_slow", rt2SlowSlider); tagControl(rt2SlowSlider, "rt2_slow");
    rt2FastAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rt2_fast", rt2FastSlider); tagControl(rt2FastSlider, "rt2_fast");
    rt2BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "rt2_bypass", rt2FootswitchButton); tagControl(rt2FootswitchButton, "rt2_bypass");

    mo2BalanceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_balance", mo2BalanceSlider); tagControl(mo2BalanceSlider, "mo2_balance");
    mo2ToneAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_tone", mo2ToneSlider); tagControl(mo2ToneSlider, "mo2_tone");
    mo2DetuneAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_detune", mo2DetuneSlider); tagControl(mo2DetuneSlider, "mo2_detune");
    mo2ModeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mo2_mode", mo2ModeSlider); tagControl(mo2ModeSlider, "mo2_mode");
    mo2BypassAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "mo2_bypass", mo2FootswitchButton); tagControl(mo2FootswitchButton, "mo2_bypass");

    rv6ELevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_e_level", rv6ELevelSlider); tagControl(rv6ELevelSlider, "rv6_e_level");
    rv6ToneAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_tone", rv6ToneSlider); tagControl(rv6ToneSlider, "rv6_tone");
    rv6TimeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_time", rv6TimeSlider); tagControl(rv6TimeSlider, "rv6_time");
    rv6ModeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "rv6_mode", rv6ModeSlider); tagControl(rv6ModeSlider, "rv6_mode");
    rv6BypassAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "rv6_bypass", rv6FootswitchButton); tagControl(rv6FootswitchButton, "rv6_bypass");

    ac2LevelAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_level", ac2LevelSlider); tagControl(ac2LevelSlider, "ac2_level");
    ac2TopAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_top", ac2TopSlider); tagControl(ac2TopSlider, "ac2_top");
    ac2BodyAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_body", ac2BodySlider); tagControl(ac2BodySlider, "ac2_body");
    ac2ModeAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ac2_mode", ac2ModeSlider); tagControl(ac2ModeSlider, "ac2_mode");
    ac2BypassAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ac2_bypass", ac2FootswitchButton); tagControl(ac2FootswitchButton, "ac2_bypass");

    bc1xLevelAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_level", bc1xLevelSlider); tagControl(bc1xLevelSlider, "bc1x_level");
    bc1xReleaseAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_release", bc1xReleaseSlider); tagControl(bc1xReleaseSlider, "bc1x_release");
    bc1xRatioAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_ratio", bc1xRatioSlider); tagControl(bc1xRatioSlider, "bc1x_ratio");
    bc1xThresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bc1x_threshold", bc1xThresholdSlider); tagControl(bc1xThresholdSlider, "bc1x_threshold");
    bc1xBypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bc1x_bypass", bc1xFootswitchButton); tagControl(bc1xFootswitchButton, "bc1x_bypass");

    bb1xLevelAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_level", bb1xLevelSlider); tagControl(bb1xLevelSlider, "bb1x_level");
    bb1xBlendAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_blend", bb1xBlendSlider); tagControl(bb1xBlendSlider, "bb1x_blend");
    bb1xLowAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_low", bb1xLowSlider); tagControl(bb1xLowSlider, "bb1x_low");
    bb1xHighAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_high", bb1xHighSlider); tagControl(bb1xHighSlider, "bb1x_high");
    bb1xDriveAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "bb1x_drive", bb1xDriveSlider); tagControl(bb1xDriveSlider, "bb1x_drive");
    bb1xBypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bb1x_bypass", bb1xFootswitchButton); tagControl(bb1xFootswitchButton, "bb1x_bypass");

    oc2Oct2Attachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "oc2_oct2_level", oc2Oct2Slider); tagControl(oc2Oct2Slider, "oc2_oct2_level");
    oc2Oct1Attachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "oc2_oct1_level", oc2Oct1Slider); tagControl(oc2Oct1Slider, "oc2_oct1_level");
    oc2DirectAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "oc2_direct_level", oc2DirectSlider); tagControl(oc2DirectSlider, "oc2_direct_level");
    oc2BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "oc2_bypass", oc2FootswitchButton); tagControl(oc2FootswitchButton, "oc2_bypass");

    geb7BypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "geb7_bypass", geb7FootswitchButton); tagControl(geb7FootswitchButton, "geb7_bypass");

    ceb3ELevelAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_e_level", ceb3ELevelSlider); tagControl(ceb3ELevelSlider, "ceb3_e_level");
    ceb3LowFilterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_low_filter", ceb3LowFilterSlider); tagControl(ceb3LowFilterSlider, "ceb3_low_filter");
    ceb3RateAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_rate", ceb3RateSlider); tagControl(ceb3RateSlider, "ceb3_rate");
    ceb3DepthAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ceb3_depth", ceb3DepthSlider); tagControl(ceb3DepthSlider, "ceb3_depth");
    ceb3BypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ceb3_bypass", ceb3FootswitchButton); tagControl(ceb3FootswitchButton, "ceb3_bypass");

    ge7BypassAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ge7_bypass", ge7FootswitchButton); tagControl(ge7FootswitchButton, "ge7_bypass");
    ns1xThresholdAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_threshold", ns1xThresholdSlider); tagControl(ns1xThresholdSlider, "ns1x_threshold");
    ns1xDecayAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_decay", ns1xDecaySlider); tagControl(ns1xDecaySlider, "ns1x_decay");
    ns1xDampAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_damp", ns1xDampSlider); tagControl(ns1xDampSlider, "ns1x_damp");
    ns1xModeAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ns1x_mode", ns1xModeSlider); tagControl(ns1xModeSlider, "ns1x_mode");
    ns1xKeyAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ns1x_key_source", ns1xKeyButton); tagControl(ns1xKeyButton, "ns1x_key_source");
    ns1xBypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ns1x_bypass", ns1xFootswitchButton); tagControl(ns1xFootswitchButton, "ns1x_bypass");

    ir2TypeAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_type", ir2TypeSlider); tagControl(ir2TypeSlider, "ir2_type");
    ir2GainAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_gain", ir2GainSlider); tagControl(ir2GainSlider, "ir2_gain");
    ir2LevelAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_level", ir2LevelSlider); tagControl(ir2LevelSlider, "ir2_level");
    ir2BassAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_bass", ir2BassSlider); tagControl(ir2BassSlider, "ir2_bass");
    ir2MiddleAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_middle", ir2MiddleSlider); tagControl(ir2MiddleSlider, "ir2_middle");
    ir2TrebleAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_treble", ir2TrebleSlider); tagControl(ir2TrebleSlider, "ir2_treble");
    ir2AmbienceAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir2_ambience", ir2AmbienceSlider); tagControl(ir2AmbienceSlider, "ir2_ambience");
    ir2ChannelAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ir2_channel", ir2ChannelButton); tagControl(ir2ChannelButton, "ir2_channel");
    ir2BypassAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ir2_bypass", ir2FootswitchButton); tagControl(ir2FootswitchButton, "ir2_bypass");

    od1LevelAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "od1_level", od1LevelSlider); tagControl(od1LevelSlider, "od1_level");
    od1DriveAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "od1_drive", od1DriveSlider); tagControl(od1DriveSlider, "od1_drive");
    od1BypassAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "od1_bypass", od1FootswitchButton); tagControl(od1FootswitchButton, "od1_bypass");

    sd1LevelAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sd1_level", sd1LevelSlider); tagControl(sd1LevelSlider, "sd1_level");
    sd1ToneAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sd1_tone", sd1ToneSlider); tagControl(sd1ToneSlider, "sd1_tone");
    sd1DriveAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sd1_drive", sd1DriveSlider); tagControl(sd1DriveSlider, "sd1_drive");
    sd1BypassAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "sd1_bypass", sd1FootswitchButton); tagControl(sd1FootswitchButton, "sd1_bypass");

    sd1wLevelAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sd1w_level", sd1wLevelSlider); tagControl(sd1wLevelSlider, "sd1w_level");
    sd1wToneAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sd1w_tone", sd1wToneSlider); tagControl(sd1wToneSlider, "sd1w_tone");
    sd1wDriveAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sd1w_drive", sd1wDriveSlider); tagControl(sd1wDriveSlider, "sd1w_drive");
    sd1wModeAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "sd1w_mode", sd1wModeSwitch); tagControl(sd1wModeSwitch, "sd1w_mode");
    sd1wBypassAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "sd1w_bypass", sd1wFootswitchButton); tagControl(sd1wFootswitchButton, "sd1w_bypass");

    ir200AmpAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_amp_type", ir200AmpSlider); tagControl(ir200AmpSlider, "ir200_amp_type");
    ir200CabAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_cab_a", ir200CabSlider); tagControl(ir200CabSlider, "ir200_cab_a");
    ir200GainAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_gain", ir200GainSlider); tagControl(ir200GainSlider, "ir200_gain");
    ir200LevelAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_level", ir200LevelSlider); tagControl(ir200LevelSlider, "ir200_level");
    ir200BassAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_bass", ir200BassSlider); tagControl(ir200BassSlider, "ir200_bass");
    ir200MiddleAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_middle", ir200MiddleSlider); tagControl(ir200MiddleSlider, "ir200_middle");
    ir200TrebleAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_treble", ir200TrebleSlider); tagControl(ir200TrebleSlider, "ir200_treble");
    ir200AmbienceAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_ambience", ir200AmbienceSlider); tagControl(ir200AmbienceSlider, "ir200_ambience");
    ir200IrMixAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "ir200_ir_mix", ir200IrMixSlider); tagControl(ir200IrMixSlider, "ir200_ir_mix");
    ir200BypassAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "ir200_bypass", ir200FootswitchButton); tagControl(ir200FootswitchButton, "ir200_bypass");

    namPedalInputAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nam_input_db", namPedalInputSlider); tagControl(namPedalInputSlider, "nam_input_db");
    namPedalOutputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nam_output_db", namPedalOutputSlider); tagControl(namPedalOutputSlider, "nam_output_db");
    namPedalBassAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nam_bass", namPedalBassSlider); tagControl(namPedalBassSlider, "nam_bass");
    namPedalMidAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nam_mid", namPedalMidSlider); tagControl(namPedalMidSlider, "nam_mid");
    namPedalTrebleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "nam_treble", namPedalTrebleSlider); tagControl(namPedalTrebleSlider, "nam_treble");
    namPedalGateAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "nam_gate_enabled", namPedalGateBtn); tagControl(namPedalGateBtn, "nam_gate_enabled");
    namPedalEqAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "nam_eq_enabled", namPedalEqBtn); tagControl(namPedalEqBtn, "nam_eq_enabled");
    namPedalEnableAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "nam_enabled", namPedalFootswitchButton); tagControl(namPedalFootswitchButton, "nam_enabled");

    buildChassisCaches();
    setWantsKeyboardFocus(true);
    addMouseListener(this, true);
    setResizable(true, true);
    setResizeLimits(735, 540, 2940, 2160);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio(980.0 / 720.0);

    int targetW = audioProcessor.getLastEditorWidth();
    int targetH = audioProcessor.getLastEditorHeight();
    if (const auto* disp = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = disp->userArea;
        constexpr double kAspect = 980.0 / 720.0;
        const int maxFitH = static_cast<int>(std::floor(static_cast<double>(area.getHeight() - 36) * 0.92));
        const int maxFitW = static_cast<int>(std::floor(static_cast<double>(area.getWidth()) * 0.92));
        int fitH = std::min(maxFitH, static_cast<int>(std::floor(static_cast<double>(maxFitW) / kAspect)));
        fitH = std::clamp(fitH, 680, 1440);
        const int fitW = static_cast<int>(std::round(static_cast<double>(fitH) * kAspect));
        targetW = fitW;
        targetH = fitH;
    }
    setSize(targetW, targetH);

    // The standalone wrapper mutes the input and shows an English banner about feedback. The
    // processor already starts muted in the standalone app (see the ENTRADA jack), so open the
    // wrapper's own mute and let the jack on the case show and toggle the state instead.
    if (BossBD2Sim::StandaloneMuteBridge::isAvailable() && BossBD2Sim::StandaloneMuteBridge::getMuted())
    {
        audioProcessor.setInputMuted(true);
        juce::MessageManager::callAsync([] { if (BossBD2Sim::StandaloneMuteBridge::isAvailable()) BossBD2Sim::StandaloneMuteBridge::setMuted(false); });
    }

    // Ensure Standalone top-level window opens large and centered even if an older smaller size was cached
    if (BossBD2Sim::StandaloneMuteBridge::isAvailable())
    {
        juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
        juce::MessageManager::callAsync([safeThis, targetW, targetH]()
        {
            if (safeThis == nullptr)
                return;
            safeThis->setSize(targetW, targetH);
            if (auto* tlw = safeThis->getTopLevelComponent())
                tlw->centreWithSize(tlw->getWidth(), tlw->getHeight());
        });
    }
    lastSlotIds = audioProcessor.getPresetManager().getCurrentSlots();
    updatePedalLayoutAndVisibility();
    updateUtilityBarLabels();

    // Drop the peaks collected while no window was open, so the meters start from what plays now.
    juce::ignoreUnused(audioProcessor.takeInputPeak(), audioProcessor.takeOutputPeak());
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
    outputGainSlider.setLookAndFeel(nullptr);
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
    ir2TypeSlider.setLookAndFeel(nullptr);
    ir2LevelSlider.setLookAndFeel(nullptr);
    ir2GainSlider.setLookAndFeel(nullptr);
    ir2BassSlider.setLookAndFeel(nullptr);
    ir2AmbienceSlider.setLookAndFeel(nullptr);
    ir2TrebleSlider.setLookAndFeel(nullptr);
    ir2MiddleSlider.setLookAndFeel(nullptr);
    ir2ChannelButton.setLookAndFeel(nullptr);
    ir2FootswitchButton.setLookAndFeel(nullptr);
    od1LevelSlider.setLookAndFeel(nullptr);
    od1DriveSlider.setLookAndFeel(nullptr);
    od1FootswitchButton.setLookAndFeel(nullptr);
    sd1LevelSlider.setLookAndFeel(nullptr);
    sd1ToneSlider.setLookAndFeel(nullptr);
    sd1DriveSlider.setLookAndFeel(nullptr);
    sd1FootswitchButton.setLookAndFeel(nullptr);
    sd1wModeSwitch.setLookAndFeel(nullptr);
    sd1wLevelSlider.setLookAndFeel(nullptr);
    sd1wToneSlider.setLookAndFeel(nullptr);
    sd1wDriveSlider.setLookAndFeel(nullptr);
    sd1wFootswitchButton.setLookAndFeel(nullptr);
    ir200AmpSlider.setLookAndFeel(nullptr);
    ir200CabSlider.setLookAndFeel(nullptr);
    ir200AmbButton.setLookAndFeel(nullptr);
    ir200MenuButton.setLookAndFeel(nullptr);
    ir200ExitButton.setLookAndFeel(nullptr);
    ir200MemSwitch.setLookAndFeel(nullptr);
    ir200GainSlider.setLookAndFeel(nullptr);
    ir200LevelSlider.setLookAndFeel(nullptr);
    ir200BassSlider.setLookAndFeel(nullptr);
    ir200MiddleSlider.setLookAndFeel(nullptr);
    ir200TrebleSlider.setLookAndFeel(nullptr);
    ir200AmbienceSlider.setLookAndFeel(nullptr);
    ir200IrMixSlider.setLookAndFeel(nullptr);
    ir200FootswitchButton.setLookAndFeel(nullptr);
    namPedalInputSlider.setLookAndFeel(nullptr);
    namPedalOutputSlider.setLookAndFeel(nullptr);
    namPedalBassSlider.setLookAndFeel(nullptr);
    namPedalMidSlider.setLookAndFeel(nullptr);
    namPedalTrebleSlider.setLookAndFeel(nullptr);
    namPedalPrevBtn.setLookAndFeel(nullptr);
    namPedalLoadBtn.setLookAndFeel(nullptr);
    namPedalNextBtn.setLookAndFeel(nullptr);
    namPedalGateBtn.setLookAndFeel(nullptr);
    namPedalEqBtn.setLookAndFeel(nullptr);
    namPedalFootswitchButton.setLookAndFeel(nullptr);

    if (&juce::LookAndFeel::getDefaultLookAndFeel() == &lookAndFeel)
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

// The hover-help switch is a preference of the person, not of a preset: kept in its own file.
static juce::File tipsPrefsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
#if JUCE_MAC
        .getChildFile("Application Support")
#endif
        .getChildFile("JuniorAlmeidaAudio").getChildFile("JP-interface.xml");
}

bool BossBD2AudioProcessorEditor::loadTipsEnabled()
{
    if (auto xml = juce::XmlDocument::parse(tipsPrefsFile()))
        return xml->getBoolAttribute("hoverTips", true);
    return true;
}

void BossBD2AudioProcessorEditor::saveTipsEnabled(bool on)
{
    juce::XmlElement xml("JPInterface");
    xml.setAttribute("hoverTips", on);
    tipsPrefsFile().getParentDirectory().createDirectory();
    xml.writeTo(tipsPrefsFile());
}

void BossBD2AudioProcessorEditor::styleInfoButton()
{
    const bool on = infoBtn.getToggleState();
    infoBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e3754));
    infoBtn.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff2666a8));
    infoBtn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff8e9aab));
    infoBtn.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    infoBtn.setButtonText(on ? "i" : "i");
    infoBtn.repaint();
}

// Hover help for a control tied to a parameter: what it does (ControlHelp) and, while hovering,
// its current value (added by the tooltip window).
void BossBD2AudioProcessorEditor::tagControl(juce::Component& comp, const juce::String& paramId)
{
    comp.getProperties().set("paramId", paramId);
    auto tip = BossBD2Sim::UI::ControlHelp::tipFor(paramId);
    if (tip.startsWith(juce::String::fromUTF8("PEDAL\n")))
    {
        for (const auto& meta : BossBD2Sim::kPedalCatalog)
            if (paramId == meta.bypassParamId)
                tip = juce::String(meta.shortName) + juce::String::fromUTF8(" \xc2\xb7 ") + tip;
    }
    if (tip.isEmpty())
        return;
    if (auto* client = dynamic_cast<juce::SettableTooltipClient*>(&comp))
        client->setTooltip(tip);
}

juce::String BossBD2AudioProcessorEditor::currentValueText(const juce::String& paramId) const
{
    auto* p = audioProcessor.getAPVTS().getParameter(paramId);
    if (p == nullptr)
        return {};
    if (paramId.startsWith("ex4_b") && paramId.endsWith("_type"))
        return juce::String::fromUTF8(BossBD2Sim::UI::Ex4Model(audioProcessor.getAPVTS()).type(BossBD2Sim::UI::Ex4Ref::of(paramId).block).name);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(p))
        return BossBD2Sim::ptbr::choiceFor(paramId, c->getCurrentChoiceName());
    if (dynamic_cast<juce::AudioParameterBool*>(p) != nullptr)
    {
        const bool on = p->getValue() >= 0.5f;
        const bool isBypass = paramId.endsWithIgnoreCase("bypass");
        return (isBypass ? !on : on) ? "ligado" : "desligado";
    }
    if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(p))
    {
        if (const auto text = BossBD2Sim::UI::extraValueText(audioProcessor.getAPVTS(), paramId, r->convertFrom0to1(p->getValue())); text.isNotEmpty())
            return text;
        const auto& range = r->getNormalisableRange();
        if (range.start == 0.0f && range.end == 1.0f && p->getLabel().isEmpty())
            return juce::String(juce::roundToInt(p->getValue() * 100.0f)) + "%";
    }
    auto text = p->getCurrentValueAsText();
    const auto label = p->getLabel();
    if (label.isNotEmpty() && !text.endsWith(label))
        text << " " << label;
    return text;
}

void BossBD2AudioProcessorEditor::configureKnob(juce::Slider& slider, double defaultValue)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters(1.25f * std::numbers::pi_v<float>,
                               2.75f * std::numbers::pi_v<float>,
                               true);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setDoubleClickReturnValue(true, defaultValue);
    slider.setLookAndFeel(&lookAndFeel);
    slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void BossBD2AudioProcessorEditor::repaintHeaderArea(juce::Rectangle<float> logicalArea)
{
    const float s = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    repaint((logicalArea * s).getSmallestIntegerContainer().expanded(1));
}

void BossBD2AudioProcessorEditor::updateMuteLoopbackButton(bool force)
{
    if (!BossBD2Sim::StandaloneMuteBridge::isAvailable())
    {
        muteLoopbackBtn.setVisible(false);
        return;
    }

    const bool muted              = BossBD2Sim::StandaloneMuteBridge::getMuted();
    const juce::String targetLabel = muted ? "ENTRADA: MUDA" : "ENTRADA: ATIVA";

    if (force || muted != lastStandaloneMuted || muteLoopbackBtn.getButtonText() != targetLabel)
    {
        lastStandaloneMuted = muted;
        muteLoopbackBtn.setButtonText(targetLabel);
        styleUtilityButton(muteLoopbackBtn,
                           muted ? juce::Colour(0xff4a2a18) : juce::Colour(0xff1b3a29),
                           muted ? juce::Colour(0xffffcf86) : juce::Colour(0xff80ffaa));
        muteLoopbackBtn.setVisible(false); // moved into the AJUSTES menu
    }
}

juce::Rectangle<int> BossBD2AudioProcessorEditor::getModularSlotRect(int slotIndex) const noexcept
{
    const int s   = juce::jlimit(0, BossBD2Sim::kNumModularSlots - 1, slotIndex);
    const int row = (s < 4) ? 0 : 1;
    const int col = s % 4;                        // L -> R visual & shortcut flow (Slot 1..4 top, 5..8 bottom)
    // The pedals sit inside a pedalboard case, with foam to spare around them, so they are
    // a little smaller than the board area. Columns stay put whether the editor is open or not.
    const int centreX = 196 + col * 196;
    if (quickEditorOpen)
    {
        const int w = 110, h = 170; // pedal scale 0.25, above the docked quick editor
        return { centreX - w / 2, (row == 0) ? 114 : 114 + h + 8, w, h };
    }
    const int w = 167, h = 258;     // pedal scale 0.38
    return { centreX - w / 2, (row == 0) ? 136 : 136 + h + 16, w, h };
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
        case BossBD2Sim::PedalID::IR2:  return ir2ChassisCache;
        case BossBD2Sim::PedalID::OD1:  return od1ChassisCache;
        case BossBD2Sim::PedalID::SD1:  return sd1ChassisCache;
        case BossBD2Sim::PedalID::SD1W:  return sd1wChassisCache;
        case BossBD2Sim::PedalID::IR200: return ir200ChassisCache;
        case BossBD2Sim::PedalID::NAM:   return namChassisCache;
        default:
            break;
    }

    if (const auto* spec = BossBD2Sim::getExtraPedalSpec(id))
    {
        auto& img = extraChassisCache[static_cast<std::size_t>(static_cast<int>(id) - BossBD2Sim::kFirstExtraPedalId)];
        if (!img.isValid())
        {
            const juce::Colour body(spec->body);
            img = renderSteppedPedalImage({ body.brighter(0.1f), body, body.darker(0.2f), body, body,
                                            juce::Colour(spec->ink), PedalVisualType::Extra, spec });
        }
        return img;
    }
    return bd2wChassisCache;
}

const juce::Image& BossBD2AudioProcessorEditor::getPedalPreviewWithKnobs(BossBD2Sim::PedalID id) const
{
    const auto idx = static_cast<std::size_t>(id);
    if (idx >= pedalPreviewWithKnobsCache.size())
        return getChassisCacheForPedal(id);

    auto& cached = pedalPreviewWithKnobsCache[idx];
    if (cached.isValid())
        return cached;

    const auto& base = getChassisCacheForPedal(id);
    if (!base.isValid())
        return base;

    cached = base.createCopy();
    juce::Graphics g(cached);
    g.addTransform(juce::AffineTransform::scale(static_cast<float>(cached.getWidth()) / 440.0f));
    auto& laf = const_cast<BossBD2Sim::UI::BD2LookAndFeel&>(lookAndFeel);
    constexpr float yOff = 22.0f;

    auto drawStdKnob = [&](float x, float y, float size, bool silverCap, float angle = 0.0f)
    {
        laf.drawBossWazaKnob(g, { x, y + yOff, size, size }, angle, silverCap);
    };
    auto drawFlatSilver = [&](float x, float y, float size, float angle = 0.0f)
    {
        laf.drawBossFlatSilverKnob(g, { x, y + yOff, size, size }, angle);
    };
    auto drawFlatRed = [&](float x, float y, float size, float angle = 0.0f)
    {
        laf.drawBossFlatBlackRedKnob(g, { x, y + yOff, size, size }, angle);
    };

    // Draw flat matte-charcoal footswitch pad silhouette in preview thumbnails (Library & Pedal Selector)
    const auto* extra = BossBD2Sim::getExtraPedalSpec(id);
    if (extra != nullptr && extra->shape == BossBD2Sim::ExtraBody::Treadle)
        BossBD2Sim::UI::drawTreadle(g, { 74.0f, 434.0f + yOff, 292.0f, 182.0f }, 0.35f);
    else if (extra != nullptr && extra->shape == BossBD2Sim::ExtraBody::Looper)
    {
        using namespace BossBD2Sim::UI;
        const juce::Rectangle<float> pad(kLooperPad[0], kLooperPad[1] + yOff, kLooperPad[2], kLooperPad[3]);
        g.setColour(juce::Colour(0xff1f2123));
        g.fillRoundedRectangle(pad, 10.0f);
        JLogo::drawEmblem(g, juce::Rectangle<float>(105.0f, 105.0f).withCentre({ 220.0f, pad.getY() + pad.getHeight() * 0.34f }), juce::Colour(0xff0b0c0d), true, 2.2f);
        drawSpunKnob(g, { kLooperKnob[0], kLooperKnob[1], kLooperKnob[2], kLooperKnob[2] }, 0.0f);
        for (int i = 0; i < 4; ++i)
            drawRoundButton(g, juce::Rectangle<float>(kLooperButtonSize, kLooperButtonSize).withCentre({ kLooperButtonX[i], kLooperButtonY }),
                            i == 0 ? kLooperRed : kLooperGrey, false, false);
    }
    else if (id != BossBD2Sim::PedalID::IR200 && id != BossBD2Sim::PedalID::NAM)
    {
        const float padY = (id == BossBD2Sim::PedalID::PX1) ? (480.0f + yOff) : (434.0f + yOff);
        const float padH = (id == BossBD2Sim::PedalID::PX1) ? 194.0f : 238.0f;
        g.setColour(juce::Colour(0xff454648));
        g.fillRoundedRectangle(74.0f, padY, 292.0f, padH, 8.5f);
        const float d = std::min(padH * 0.34f, 292.0f * 0.40f);
        BossBD2Sim::UI::JLogo::drawEmblem(g, juce::Rectangle<float>(d, d).withCentre({ 220.0f, padY + padH * 0.34f }),
                                          juce::Colour(0xff2b2c2e), true, 2.0f);
    }
    auto drawPxKnob = [&](float x, float y, float size, bool smallKnurled, float angle = 0.0f)
    {
        laf.drawPX1BlueKnob(g, { x, y + yOff, size, size }, angle, smallKnurled);
    };
    auto drawConcentric = [&](float x, float y, float outerSize, float innerSize, float aOut = 0.0f, float aIn = 0.0f)
    {
        laf.drawRT2ConcentricOuter(g, { x, y + yOff, outerSize, outerSize }, aOut);
        const float off = (outerSize - innerSize) * 0.5f;
        laf.drawRT2ConcentricInner(g, { x + off, y + off + yOff, innerSize, innerSize }, aIn);
    };
    auto drawEqFaders = [&]()
    {
        for (int b = 0; b < 8; ++b)
        {
            const float fx = 104.0f + static_cast<float>(b) * 32.0f;
            const float fy = 108.0f + yOff;
            g.setColour(juce::Colour(0xff0b0d11));
            g.fillRoundedRectangle(fx + 5.0f, fy, 4.0f, 160.0f, 2.0f);
            g.setColour(juce::Colour(0xff232830));
            g.fillRoundedRectangle(fx - 2.0f, fy + 70.0f, 18.0f, 20.0f, 3.0f);
            g.setColour(juce::Colour(0xffd6dce6));
            g.fillRect(fx, fy + 79.0f, 14.0f, 2.2f);
        }
    };

    if (extra != nullptr)
    {
        for (int i = 0; i < extra->numParams; ++i)
        {
            const auto& q = extra->params[static_cast<std::size_t>(i)];
            if (q.size <= 0.0f)
                continue;
            const float angle = 1.5f * std::numbers::pi_v<float> * ((q.def - q.min) / (q.choices != nullptr ? 12.0f : q.max - q.min) - 0.5f);
            if (extra->knob == BossBD2Sim::ExtraKnob::FlatSilver)
                drawFlatSilver(q.x, q.y, q.size, angle);
            else if (extra->knob == BossBD2Sim::ExtraKnob::FlatBlackRed)
                drawFlatRed(q.x, q.y, q.size, angle);
            else
                drawStdKnob(q.x, q.y, q.size, true, angle);
        }
        if (extra->shape == BossBD2Sim::ExtraBody::Looper)
            BossBD2Sim::UI::drawLooperScreen(g, { BossBD2Sim::UI::kLooperLcd[0], BossBD2Sim::UI::kLooperLcd[1],
                                                  BossBD2Sim::UI::kLooperLcd[2], BossBD2Sim::UI::kLooperLcd[3] }, BossBD2Sim::UI::LooperScreen::factory());
        if (extra->shape == BossBD2Sim::ExtraBody::Multi)
        {
            BossBD2Sim::UI::drawEx4Screen(g, { BossBD2Sim::UI::kEx4Lcd[0], BossBD2Sim::UI::kEx4Lcd[1],
                                               BossBD2Sim::UI::kEx4Lcd[2], BossBD2Sim::UI::kEx4Lcd[3] },
                                          { .values = { "50", "50", "50", "50" } });
            for (int k = 0; k < 6; ++k)
                drawStdKnob(76.0f + 72.0f * static_cast<float>(k % 3), k < 3 ? 255.0f : 325.0f, 48.0f, true);
            drawStdKnob(311.0f, 255.0f, 48.0f, true);
        }
        return cached;
    }

    switch (id)
    {
        case BossBD2Sim::PedalID::TU3W:
            // LED arc/display preview
            g.setColour(juce::Colour(0xff1e88ff));
            g.fillEllipse(214.0f, 118.0f + yOff, 12.0f, 12.0f);
            break;
        case BossBD2Sim::PedalID::XS1:
            drawFlatRed(91.0f,  95.0f, 102.0f, 0.0f);
            drawFlatRed(243.0f, 95.0f, 102.0f, 0.0f);
            break;
        case BossBD2Sim::PedalID::CP1X:
            drawFlatSilver(67.0f,  120.0f, 68.0f,  0.0f);
            drawFlatSilver(144.0f, 120.0f, 68.0f, -0.35f);
            drawFlatSilver(221.0f, 120.0f, 68.0f,  0.25f);
            drawFlatSilver(298.0f, 120.0f, 68.0f,  0.0f);
            break;
        case BossBD2Sim::PedalID::MO2:
            drawFlatSilver(76.0f,  146.0f, 68.0f, 0.0f);
            drawFlatSilver(149.0f, 146.0f, 68.0f, 0.0f);
            drawFlatSilver(222.0f, 146.0f, 68.0f, 0.0f);
            drawFlatSilver(295.0f, 146.0f, 68.0f, 0.0f);
            break;
        case BossBD2Sim::PedalID::BP1W:
            drawStdKnob(84.0f,  79.0f, 94.0f, true,  0.0f);
            drawStdKnob(262.0f, 79.0f, 94.0f, true, -0.3f);
            break;
        case BossBD2Sim::PedalID::BD2W:
            drawStdKnob(84.0f,  102.0f, 94.0f, false,  0.2f);
            drawStdKnob(262.0f, 102.0f, 94.0f, false, -0.2f);
            drawStdKnob(185.0f, 182.0f, 70.0f, false,  0.0f);
            break;
        case BossBD2Sim::PedalID::PX1:
            drawPxKnob(68.0f,  102.0f, 114.0f, false, 0.0f);
            drawPxKnob(258.0f, 102.0f, 114.0f, false, 0.0f);
            drawPxKnob(178.0f, 184.0f,  84.0f, true,  0.0f);
            break;
        case BossBD2Sim::PedalID::CE2W:
            drawStdKnob(84.0f,  119.0f, 94.0f, true, -0.4f);
            drawStdKnob(262.0f, 119.0f, 94.0f, true,  0.3f);
            break;
        case BossBD2Sim::PedalID::DC2W:
            for (float bx : { 107.0f, 172.0f, 238.0f, 303.0f })
            {
                g.setColour(juce::Colour(0xffc8d0dc));
                g.fillRoundedRectangle(bx, 144.0f + yOff, 30.0f, 54.0f, 4.0f);
                g.setColour(juce::Colour(0xff2c3340));
                g.drawRoundedRectangle(bx, 144.0f + yOff, 30.0f, 54.0f, 4.0f, 1.4f);
            }
            break;
        case BossBD2Sim::PedalID::RT2:
            drawConcentric(84.0f,  98.0f, 96.0f, 54.0f, -0.3f, 0.2f);
            drawConcentric(260.0f, 98.0f, 96.0f, 54.0f, -0.2f, 0.4f);
            break;
        case BossBD2Sim::PedalID::DM2W:
            drawStdKnob(84.0f,  102.0f, 94.0f, true,  0.0f);
            drawStdKnob(262.0f, 102.0f, 94.0f, true, -0.3f);
            drawStdKnob(185.0f, 182.0f, 70.0f, true,  0.1f);
            break;
        case BossBD2Sim::PedalID::RV6:
            drawFlatRed(76.0f,  148.0f, 66.0f, -0.3f);
            drawFlatRed(148.0f, 148.0f, 66.0f,  0.1f);
            drawFlatRed(220.0f, 148.0f, 66.0f,  0.0f);
            drawFlatRed(292.0f, 148.0f, 66.0f, -0.6f);
            break;
        case BossBD2Sim::PedalID::AC2:
            drawFlatSilver(76.0f,  148.0f, 66.0f,  0.2f);
            drawFlatSilver(148.0f, 148.0f, 66.0f,  0.2f);
            drawFlatSilver(220.0f, 148.0f, 66.0f,  0.2f);
            drawFlatSilver(292.0f, 148.0f, 66.0f, -2.09f);
            break;
        case BossBD2Sim::PedalID::BC1X:
            drawFlatSilver(67.0f,  120.0f, 68.0f,  0.2f);
            drawFlatSilver(144.0f, 120.0f, 68.0f, -0.2f);
            drawFlatSilver(221.0f, 120.0f, 68.0f, -0.2f);
            drawFlatSilver(298.0f, 120.0f, 68.0f,  0.0f);
            break;
        case BossBD2Sim::PedalID::BB1X:
            drawConcentric(66.0f, 119.0f, 70.0f, 40.0f, 0.2f, 0.2f);
            drawStdKnob(144.0f, 120.0f, 68.0f, true, 0.0f);
            drawStdKnob(221.0f, 120.0f, 68.0f, true, 0.0f);
            drawStdKnob(298.0f, 120.0f, 68.0f, true, -0.2f);
            break;
        case BossBD2Sim::PedalID::OC2:
            drawStdKnob(76.0f,  98.0f,  88.0f, true, -0.4f);
            drawStdKnob(276.0f, 98.0f,  88.0f, true,  0.4f);
            drawStdKnob(183.0f, 188.0f, 74.0f, true,  0.5f);
            break;
        case BossBD2Sim::PedalID::GEB7:
        case BossBD2Sim::PedalID::GE7:
            drawEqFaders();
            break;
        case BossBD2Sim::PedalID::CEB3:
            drawFlatSilver(67.0f,  142.0f, 68.0f,  0.2f);
            drawFlatSilver(144.0f, 142.0f, 68.0f, -0.4f);
            drawFlatSilver(221.0f, 142.0f, 68.0f, -0.3f);
            drawFlatSilver(298.0f, 142.0f, 68.0f,  0.2f);
            break;
        case BossBD2Sim::PedalID::NS1X:
            drawFlatSilver(67.0f,  120.0f, 68.0f,  0.0f);
            drawFlatSilver(144.0f, 120.0f, 68.0f,  0.0f);
            drawFlatSilver(221.0f, 120.0f, 68.0f,  0.0f);
            drawFlatSilver(298.0f, 120.0f, 68.0f, -0.785f);
            break;
        case BossBD2Sim::PedalID::IR2:
            drawConcentric(63.0f,  149.0f, 62.0f, 34.0f,  0.0f, -0.7f);
            drawConcentric(133.0f, 149.0f, 62.0f, 34.0f,  0.0f,  0.2f);
            drawConcentric(203.0f, 149.0f, 62.0f, 34.0f,  0.0f,  0.0f);
            drawStdKnob(302.0f, 158.0f, 48.0f, true, -1.5708f);
            break;
        case BossBD2Sim::PedalID::OD1:
            drawStdKnob(84.0f,  119.0f, 94.0f, true,  0.1f);
            drawStdKnob(262.0f, 119.0f, 94.0f, true,  0.0f);
            break;
        case BossBD2Sim::PedalID::SD1:
        case BossBD2Sim::PedalID::SD1W:
            drawStdKnob(84.0f,  102.0f, 94.0f, true,  0.1f);
            drawStdKnob(262.0f, 102.0f, 94.0f, true,  0.0f);
            drawStdKnob(185.0f, 182.0f, 70.0f, true,  0.0f);
            break;
        case BossBD2Sim::PedalID::IR200:
            drawStdKnob(307.0f, 108.0f, 58.0f, true, 0.0f);
            drawStdKnob(192.0f, 196.0f, 56.0f, true, 0.0f);
            drawStdKnob( 38.0f, 286.0f, 52.0f, true, 0.0f);
            drawStdKnob(116.0f, 286.0f, 52.0f, true, 0.1f);
            drawStdKnob(194.0f, 286.0f, 52.0f, true, 0.0f);
            drawStdKnob(272.0f, 286.0f, 52.0f, true, 0.0f);
            drawStdKnob(350.0f, 286.0f, 52.0f, true, 0.0f);
            break;
        case BossBD2Sim::PedalID::NAM:
            drawStdKnob( 92.0f, 239.0f, 78.0f, true, 0.0f);
            drawStdKnob(270.0f, 239.0f, 78.0f, true, 0.0f);
            drawStdKnob( 80.0f, 374.0f, 66.0f, true, 0.0f);
            drawStdKnob(187.0f, 374.0f, 66.0f, true, 0.0f);
            drawStdKnob(294.0f, 374.0f, 66.0f, true, 0.0f);
            break;
        case BossBD2Sim::PedalID::Empty:
        case BossBD2Sim::PedalID::Count:
        default:
            break;
    }

    return cached;
}

void BossBD2AudioProcessorEditor::setPedalSelectorOpen(bool open)
{
    pedalSelectorOpen = open;
    if (!open)
        hoveredSelectorPedal = BossBD2Sim::PedalID::Empty;

    if (open)
    {
        if (libraryOpen)
            setLibraryDrawerOpen(false);

        const auto& pm = audioProcessor.getPresetManager();
        std::array<bool, BossBD2Sim::kNumRoutes> activeFlags {};
        for (const auto& meta : BossBD2Sim::kPedalCatalog)
            activeFlags[static_cast<std::size_t>(BossBD2Sim::pedalIdToRouteIndex(meta.id))] = isPedalActive(meta.id);
        const bool isChain = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
        pedalSelector.refreshState(pm.getCurrentSlots(), activeFlags, lastRoutingMode, isChain);
        pedalSelector.setVisible(true);
        updatePedalLayoutAndVisibility();
        pedalSelector.toFront(true);
    }
    else
    {
        pedalSelector.setVisible(false);
        updatePedalLayoutAndVisibility();
    }
    updateOverlayCatcher();
    repaint();
}

void BossBD2AudioProcessorEditor::setLibraryDrawerOpen(bool open, int targetSlot, bool closeAfterSelect)
{
    libraryOpen          = open;
    if (open && pedalSelectorOpen)
        setPedalSelectorOpen(false);
    if (!open)
        hoveredLibraryPedal = BossBD2Sim::PedalID::Empty;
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
    updateOverlayCatcher();
    repaint();
}

void BossBD2AudioProcessorEditor::updateOverlayCatcher()
{
    const bool show = libraryOpen || pedalSelectorOpen;
    overlayCatcher.setBounds(0, 76, 980, 720 - 76);
    overlayCatcher.setVisible(show);
    if (show)
    {
        overlayCatcher.toFront(false);
        if (libraryOpen)
            libraryDrawer.toFront(false);
        if (pedalSelectorOpen)
            pedalSelector.toFront(false);
    }
}

void BossBD2AudioProcessorEditor::handleOverlayClick(juce::Point<int> pt)
{
    const bool isChain = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    const auto slots   = audioProcessor.getPresetManager().getCurrentSlots();
    const int slot     = (isChain && !ampViewOpen) ? findSlotAtPoint(pt) : -1;
    const auto id      = slot >= 0 ? slots[static_cast<std::size_t>(slot)] : BossBD2Sim::PedalID::Empty;

    if (libraryOpen && slot >= 0 && id == BossBD2Sim::PedalID::Empty)
    {
        // Empty slot: keep the library open and aim it at that slot.
        setLibraryDrawerOpen(true, slot, true);
        return;
    }

    if (libraryOpen)
        setLibraryDrawerOpen(false);
    if (pedalSelectorOpen)
        setPedalSelectorOpen(false);

    if (id != BossBD2Sim::PedalID::Empty && !(quickEditorOpen && quickEditor.getPedal() == id))
        openQuickEditor(id);
    updateUtilityBarLabels();
}

void BossBD2AudioProcessorEditor::showSlotMoveMenu(int srcSlotIdx)
{
    auto& pm         = audioProcessor.getPresetManager();
    const auto slots = pm.getCurrentSlots();
    const auto srcId = slots[static_cast<std::size_t>(juce::jlimit(0, 7, srcSlotIdx))];
    const auto* srcMeta = BossBD2Sim::getPedalMetadata(srcId);
    const juce::String srcLabel = srcMeta != nullptr ? srcMeta->shortName : "Pedal";

    juce::PopupMenu menu;
    menu.addSectionHeader("MOVER / TROCAR " + srcLabel + " (SLOT " + juce::String(srcSlotIdx + 1) + ")");
    for (int dst = 0; dst < BossBD2Sim::kNumModularSlots; ++dst)
    {
        if (dst == srcSlotIdx)
            continue;
        const auto dstId    = slots[static_cast<std::size_t>(dst)];
        const auto* dstMeta = BossBD2Sim::getPedalMetadata(dstId);
        const juce::String dstDesc = (dstMeta != nullptr) ? ("Trocar com " + juce::String(dstMeta->shortName)) : "Mover para este slot vazio";
        menu.addItem(dst + 1, "Slot " + juce::String(dst + 1) + juce::String::fromUTF8 ("  —  ") + dstDesc);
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

    const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    const auto pt       = (e.getEventRelativeTo(this).getPosition().toFloat() / uiScale).roundToInt();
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

void BossBD2AudioProcessorEditor::mouseUp(const juce::MouseEvent& e)
{
    // The ENTRADA jack on the case switches the input on and off.
    const bool plainTarget = e.originalComponent == this
        || (dynamic_cast<juce::Slider*>(e.originalComponent) == nullptr && dynamic_cast<juce::Button*>(e.originalComponent) == nullptr
            && dynamic_cast<juce::ComboBox*>(e.originalComponent) == nullptr && e.originalComponent != &quickEditor
            && !quickEditor.isParentOf(e.originalComponent) && e.originalComponent != &libraryDrawer && !libraryDrawer.isParentOf(e.originalComponent));
    if (plainTarget && !e.mouseWasDraggedSinceMouseDown()
        && lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain) && !ampViewOpen && !pedalSelectorOpen && !libraryOpen)
    {
        const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
        const auto pt = e.getEventRelativeTo(this).position / uiScale;
        const float jy = static_cast<float>(getModularSlotRect(0).getY()) + 282.0f * boardPedalScale();
        // The editor also listens to its own mouse events, so the same click can arrive twice.
        if (juce::Rectangle<float>(14.0f, jy - 44.0f, 68.0f, 76.0f).contains(pt) && e.eventTime != lastJackToggleTime)
        {
            lastJackToggleTime = e.eventTime;
            audioProcessor.setInputMuted(!audioProcessor.isInputMuted());
            repaint();
            return;
        }
    }

    if (pendingDragSlot >= 0 && e.originalComponent == this && !e.mouseWasDraggedSinceMouseDown())
    {
        // Click on a pedal's body: open (or close) its editor under the board.
        const int slot = pendingDragSlot;
        pendingDragSlot = -1;
        openQuickEditor(audioProcessor.getPresetManager().getCurrentSlots()[static_cast<std::size_t>(slot)]);
        return;
    }

    // Any other touch on a pedal in the board (a knob, a switch, the footswitch) also brings
    // that pedal into the editor. Done on mouse-up so the board doesn't move mid-gesture.
    if (e.originalComponent != this && e.originalComponent != nullptr
        && !BossBD2Sim::UI::ExtraPedalView::keepsBoardStill(*e.originalComponent)
        && lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain)
        && !ampViewOpen && !libraryOpen && !pedalSelectorOpen
        && !quickEditor.isParentOf(e.originalComponent) && e.originalComponent != &quickEditor)
    {
        bool onSlotChrome = false;
        for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
        {
            const auto* bar  = slotHoverBars[static_cast<std::size_t>(s)].get();
            const auto* card = emptySlotCards[static_cast<std::size_t>(s)].get();
            if ((bar != nullptr && (bar == e.originalComponent || bar->isParentOf(e.originalComponent)))
                || (card != nullptr && (card == e.originalComponent || card->isParentOf(e.originalComponent))))
                onSlotChrome = true;
        }

        const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
        const auto downPt   = (e.getEventRelativeTo(this).getMouseDownPosition().toFloat() / uiScale).roundToInt();
        if (!onSlotChrome && downPt.y >= 76)
        {
            const int slot = findSlotAtPoint(downPt);
            if (slot >= 0)
            {
                const auto id = audioProcessor.getPresetManager().getCurrentSlots()[static_cast<std::size_t>(slot)];
                if (id != BossBD2Sim::PedalID::Empty && !(quickEditorOpen && quickEditor.getPedal() == id))
                    openQuickEditor(id);
            }
        }
    }

    if (e.eventComponent == &ir2TypeSlider && !e.mouseWasDraggedSinceMouseDown())
        showIr2TypeMenu();
    else if (e.eventComponent == &ir200IrMixSlider && !e.mouseWasDraggedSinceMouseDown())
        showIr200MemoryMenu();
    else if (e.eventComponent == &ir200AmpSlider && !e.mouseWasDraggedSinceMouseDown())
        showIr200AmpMenu();
    else if (e.eventComponent == &ir200CabSlider && !e.mouseWasDraggedSinceMouseDown())
        showIr200CabMenu();
}

void BossBD2AudioProcessorEditor::showIr2TypeMenu()
{
    static constexpr std::array<const char*, 11> kIr2MenuLabels {{
        "01  CLEAN  (1x12 V-Type)",
        "02  TWN  (2x12 A-Type)",
        "03  TWEED  (4x10 G10 Gold)",
        "04  DIAMOND  (2x12 Blue)",
        "05  CRUNCH  (2x12 G12-65)",
        "06  BRIT  (4x12 G12M Heritage)",
        "07  HI-GAIN  (4x12 Creamback)",
        "08  SLDN  (4x12 Vintage 30)",
        "09  BROWN  (Katana 4x12 V30)",
        "10  MODDED  (4x12 G12K-100)",
        "11  RFIER  (Dual Rectifier 4x12 V30)"
    }};

    const int currentType = juce::jlimit(0, 10, juce::roundToInt(ir2TypeSlider.getValue()));
    juce::PopupMenu menu;
    menu.addSectionHeader("J-AC: TIPO DE AMP E CAIXA");
    for (int i = 0; i < 11; ++i)
    {
        menu.addItem(juce::PopupMenu::Item(kIr2MenuLabels[static_cast<std::size_t>(i)])
                         .setID(i + 1)
                         .setTicked(i == currentType));
    }

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(ir2TypeSlider),
                       [safeThis](int result)
                       {
                           if (safeThis == nullptr || result <= 0)
                               return;
                           if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("ir2_type"))
                               p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(result - 1)));
                       });
}

void BossBD2AudioProcessorEditor::applyIr200Memory(int memIndex)
{
    const auto& memories = BossBD2Sim::DSP::BossIR200::getFactoryMemories();
    const int idx = juce::jlimit(0, BossBD2Sim::DSP::BossIR200::kNumFactoryMemories - 1, memIndex);
    const auto& mem = memories[static_cast<std::size_t>(idx)];
    ir200MemoryIndex = idx;

    auto& apvtsRef = audioProcessor.getAPVTS();
    if (auto* pAmp = apvtsRef.getParameter("ir200_amp_type"))
        pAmp->setValueNotifyingHost(pAmp->convertTo0to1(static_cast<float>(mem.ampType)));
    if (auto* pCabA = apvtsRef.getParameter("ir200_cab_a"))
        pCabA->setValueNotifyingHost(pCabA->convertTo0to1(static_cast<float>(mem.cabA)));
    if (auto* pCabB = apvtsRef.getParameter("ir200_cab_b"))
        pCabB->setValueNotifyingHost(pCabB->convertTo0to1(static_cast<float>(mem.cabB)));
    ir200LcdPage = 0;
    repaint();
}

void BossBD2AudioProcessorEditor::showIr200MemoryMenu()
{
    const auto& memories = BossBD2Sim::DSP::BossIR200::getFactoryMemories();
    juce::PopupMenu menu;
    menu.addSectionHeader(juce::String::fromUTF8("J-IR: MEMÓRIAS DE GUITARRA (001-028)"));
    for (int i = 0; i < 28; ++i)
    {
        const auto& m = memories[static_cast<std::size_t>(i)];
        const auto label = juce::String::formatted("%03d  ", m.number) + m.name + juce::String::fromUTF8 ("  —  ") + m.description;
        menu.addItem(i + 1, label, true, ir200MemoryIndex == i);
    }
    menu.addSectionHeader(juce::String::fromUTF8("J-IR: MEMÓRIAS DE BAIXO (029-032)"));
    for (int i = 28; i < BossBD2Sim::DSP::BossIR200::kNumFactoryMemories; ++i)
    {
        const auto& m = memories[static_cast<std::size_t>(i)];
        const auto label = juce::String::formatted("%03d  ", m.number) + m.name + juce::String::fromUTF8 ("  —  ") + m.description;
        menu.addItem(i + 1, label, true, ir200MemoryIndex == i);
    }

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(ir200IrMixSlider),
                       [safeThis](int choice)
                       {
                           if (safeThis == nullptr || choice <= 0)
                               return;
                           safeThis->applyIr200Memory(choice - 1);
                       });
}

void BossBD2AudioProcessorEditor::showIr200AmpMenu()
{
    static constexpr std::array<const char*, 11> kIr200MenuNames {{
        "01  Clean Natural",
        "02  Roland JC-120 Jazz Chorus",
        "03  Fender Twin Reverb",
        "04  VOX AC-30",
        "05  Fender Bassman 4x10\"",
        "06  X-Hi Gain (MDP)",
        "07  Marshall 1959 Plexi",
        "08  Bogner Uberschall",
        "09  Clean Natural Bass",
        "10  X-Drive Bass (MDP)",
        "11  Ampeg SVT Bass"
    }};

    const int currentAmp = juce::jlimit(0, 10, juce::roundToInt(ir200AmpSlider.getValue()));
    juce::PopupMenu menu;
    menu.addSectionHeader("J-IR: AMPS DE GUITARRA (8)");
    for (int i = 0; i < 8; ++i)
        menu.addItem(i + 1, kIr200MenuNames[static_cast<std::size_t>(i)], true, i == currentAmp);
    menu.addSectionHeader("J-IR: AMPS DE BAIXO (3)");
    for (int i = 8; i < 11; ++i)
        menu.addItem(i + 1, kIr200MenuNames[static_cast<std::size_t>(i)], true, i == currentAmp);

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(ir200AmpSlider),
                       [safeThis](int choice)
                       {
                           if (safeThis == nullptr || choice <= 0)
                               return;
                           if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("ir200_amp_type"))
                               p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(choice - 1)));
                       });
}

void BossBD2AudioProcessorEditor::showIr200CabMenu()
{
    auto buildSlotMenu = [&](int baseId, int currentIdx, bool isSlotB)
    {
        juce::PopupMenu slotMenu;

        juce::PopupMenu gtrMenu;
        for (int cab = 0; cab < 8; ++cab)
        {
            juce::PopupMenu micMenu;
            const int startIdx = cab * 12;
            for (int m = 0; m < 12; ++m)
            {
                const int idx = startIdx + m;
                const auto itemLabel = juce::String::formatted("%03d  ", idx + 1)
                                     + BossBD2Sim::DSP::BossIR200::getIrPresetMicDescription(idx);
                micMenu.addItem(baseId + idx, itemLabel, true, currentIdx == idx);
            }
            const auto cabHeader = juce::String::formatted("%03d-%03d  ", startIdx + 1, startIdx + 12)
                                 + BossBD2Sim::DSP::BossIR200::getIrPresetCabDescription(startIdx);
            gtrMenu.addSubMenu(cabHeader, micMenu);
        }
        slotMenu.addSubMenu("001-096  Caixas de guitarra (96 IRs)", gtrMenu);

        juce::PopupMenu bassMenu;
        for (int cab = 0; cab < 4; ++cab)
        {
            juce::PopupMenu micMenu;
            const int startIdx = 96 + cab * 12;
            for (int m = 0; m < 12; ++m)
            {
                const int idx = startIdx + m;
                const auto itemLabel = juce::String::formatted("%03d  ", idx + 1)
                                     + BossBD2Sim::DSP::BossIR200::getIrPresetMicDescription(idx);
                micMenu.addItem(baseId + idx, itemLabel, true, currentIdx == idx);
            }
            const auto cabHeader = juce::String::formatted("%03d-%03d  ", startIdx + 1, startIdx + 12)
                                 + BossBD2Sim::DSP::BossIR200::getIrPresetCabDescription(startIdx);
            bassMenu.addSubMenu(cabHeader, micMenu);
        }
        slotMenu.addSubMenu("097-144  Caixas de baixo (48 IRs)", bassMenu);

        juce::PopupMenu celMenu;
        for (int c = 144; c < 154; ++c)
        {
            const auto itemLabel = juce::String::formatted("%03d  ", c + 1)
                                 + BossBD2Sim::DSP::BossIR200::getIrPresetCabDescription(c)
                                 + juce::String::fromUTF8 (" — ") + BossBD2Sim::DSP::BossIR200::getIrPresetMicDescription(c);
            celMenu.addItem(baseId + c, itemLabel, true, currentIdx == c);
        }
        slotMenu.addSubMenu("145-154  Celestion Digital (10 IRs)", celMenu);

        slotMenu.addSeparator();
        slotMenu.addItem(isSlotB ? 2999 : 1999,
                         isSlotB ? juce::String::fromUTF8("155  Carregar .wav próprio no IR B...") : juce::String::fromUTF8("155  Carregar .wav próprio no IR A..."),
                         true, currentIdx == BossBD2Sim::DSP::BossIR200::kUserIrPresetIdx);
        return slotMenu;
    };

    auto* outModeP = audioProcessor.getAPVTS().getRawParameterValue("ir200_out_mode");
    const bool isStereo = (outModeP != nullptr) && (outModeP->load(std::memory_order_relaxed) >= 0.5f);

    juce::PopupMenu menu;
    menu.addSubMenu("Slot de IR A  (" + juce::String::formatted("%03d ", lastIr200CabA + 1)
                        + BossBD2Sim::DSP::BossIR200::getIrPresetCabName(lastIr200CabA) + ")",
                    buildSlotMenu(1000, lastIr200CabA, false));
    menu.addSubMenu("Slot de IR B  (" + juce::String::formatted("%03d ", lastIr200CabB + 1)
                        + BossBD2Sim::DSP::BossIR200::getIrPresetCabName(lastIr200CabB) + ")",
                    buildSlotMenu(2000, lastIr200CabB, true));
    menu.addSeparator();
    menu.addItem(3001, juce::String::fromUTF8("SAÍDA: MONO (mistura A+B)"), true, !isStereo);
    menu.addItem(3002, juce::String::fromUTF8("SAÍDA: ESTÉREO (A=esq. / B=dir.)"),   true, isStereo);

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(ir200CabSlider),
                       [safeThis](int choice)
                       {
                           if (safeThis == nullptr || choice <= 0)
                               return;
                           auto& apvtsRef = safeThis->audioProcessor.getAPVTS();
                           if (choice == 1999 || choice == 2999)
                           {
                               const bool isSlotB = (choice == 2999);
                               safeThis->ir200FileChooser = std::make_unique<juce::FileChooser>(
                                   isSlotB ? "Escolha o arquivo WAV de IR para o slot B do J-IR"
                                           : "Escolha o arquivo WAV de IR para o slot A do J-IR",
                                   juce::File::getSpecialLocation(juce::File::userHomeDirectory),
                                   "*.wav;*.WAV");
                               safeThis->ir200FileChooser->launchAsync(
                                   juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                   [safeThis, isSlotB](const juce::FileChooser& fc)
                                   {
                                       if (safeThis == nullptr)
                                           return;
                                       const auto file = fc.getResult();
                                       if (!file.existsAsFile())
                                           return;
                                       if (safeThis->audioProcessor.loadIr200UserIr(isSlotB, file))
                                       {
                                           if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter(isSlotB ? "ir200_cab_b" : "ir200_cab_a"))
                                               p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(BossBD2Sim::DSP::BossIR200::kUserIrPresetIdx)));
                                       }
                                   });
                           }
                           else if (choice == 3001 || choice == 3002)
                           {
                               if (auto* p = apvtsRef.getParameter("ir200_out_mode"))
                                   p->setValueNotifyingHost(choice == 3002 ? 1.0f : 0.0f);
                           }
                           else if (choice >= 1000 && choice < 1200)
                           {
                               if (auto* p = apvtsRef.getParameter("ir200_cab_a"))
                                   p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(choice - 1000)));
                           }
                           else if (choice >= 2000 && choice < 2200)
                           {
                               if (auto* p = apvtsRef.getParameter("ir200_cab_b"))
                                   p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(choice - 2000)));
                           }
                       });
}

void BossBD2AudioProcessorEditor::stepNamPedalCapture(int delta)
{
    auto namFiles = BossBD2Sim::ResourcePaths::findAllNamFiles(true);
    if (namFiles.isEmpty())
    {
        showNamPedalCaptureMenu();
        return;
    }

    const auto curName = audioProcessor.getNamModelName();
    int curIdx = 0;
    for (int i = 0; i < namFiles.size(); ++i)
    {
        if (namFiles.getReference(i).getFileNameWithoutExtension() == curName)
        {
            curIdx = i;
            break;
        }
    }
    const int nextIdx = (curIdx + delta + namFiles.size()) % namFiles.size();
    if (audioProcessor.loadNamModel(namFiles.getReference(nextIdx)))
    {
        if (auto* p = audioProcessor.getAPVTS().getParameter("nam_enabled"))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(1.0f);
            p->endChangeGesture();
        }
        lastNamCaptureName = audioProcessor.getNamModelName();
        repaint();
    }
}

void BossBD2AudioProcessorEditor::showNamPedalCaptureMenu(juce::Component* target)
{
    auto namFiles = BossBD2Sim::ResourcePaths::findAllNamFiles(true);
    const auto curName = audioProcessor.getNamModelName();
    const bool hasModel = audioProcessor.hasNamModel();

    juce::PopupMenu menu;
    menu.addSectionHeader("J-NAM: AMP NEURAL");
    menu.addItem(1, "Carregar captura .nam...");
    menu.addItem(2, "Abrir a pasta de capturas NAM...");
    if (hasModel)
        menu.addItem(3, "Remover a captura carregada (" + curName + ")");

    if (!namFiles.isEmpty())
    {
        menu.addSeparator();
        menu.addSectionHeader("AMPS CAPTURADOS (" + juce::String(namFiles.size()) + ")");
        for (int i = 0; i < namFiles.size() && i < 64; ++i)
        {
            const auto& f = namFiles.getReference(i);
            const auto stem = f.getFileNameWithoutExtension();
            menu.addItem(100 + i, juce::String::formatted("%02d  ", i + 1) + stem, true, hasModel && stem == curName);
        }
    }

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target != nullptr ? target : &namPedalLoadBtn),
                       [safeThis, namFiles](int chosen)
                       {
                           if (safeThis == nullptr || chosen <= 0)
                               return;
                           if (chosen == 1)
                           {
                               const auto startDir = BossBD2Sim::ResourcePaths::getWritableNamPresetsDir();
                               safeThis->namFileChooser = std::make_unique<juce::FileChooser>(
                                   "Carregar Neural Amp Modeler (.nam)", startDir, "*.nam");
                               safeThis->namFileChooser->launchAsync(
                                   juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                   [safeThis](const juce::FileChooser& fc)
                                   {
                                       if (safeThis == nullptr)
                                           return;
                                       const auto file = fc.getResult();
                                       if (file.existsAsFile() && safeThis->audioProcessor.loadNamModel(file))
                                       {
                                           if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("nam_enabled"))
                                           {
                                               p->beginChangeGesture();
                                               p->setValueNotifyingHost(1.0f);
                                               p->endChangeGesture();
                                           }
                                           safeThis->lastNamCaptureName = safeThis->audioProcessor.getNamModelName();
                                           safeThis->repaint();
                                       }
                                   });
                           }
                           else if (chosen == 2)
                           {
                               BossBD2Sim::ResourcePaths::getWritableNamPresetsDir().revealToUser();
                           }
                           else if (chosen == 3)
                           {
                               safeThis->audioProcessor.clearNamModel();
                               safeThis->lastNamCaptureName.clear();
                               safeThis->repaint();
                           }
                           else if (chosen >= 100 && chosen < 100 + namFiles.size())
                           {
                               if (safeThis->audioProcessor.loadNamModel(namFiles.getReference(chosen - 100)))
                               {
                                   if (auto* p = safeThis->audioProcessor.getAPVTS().getParameter("nam_enabled"))
                                   {
                                       p->beginChangeGesture();
                                       p->setValueNotifyingHost(1.0f);
                                       p->endChangeGesture();
                                   }
                                   safeThis->lastNamCaptureName = safeThis->audioProcessor.getNamModelName();
                                   safeThis->repaint();
                               }
                           }
                       });
}

void BossBD2AudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    // The editor also hears its children's clicks, so always measure in editor space.
    const auto pt       = (e.getEventRelativeTo(this).position / uiScale).roundToInt();
    if (e.originalComponent == &overlayCatcher)
        return;

    if (startupBannerTicks > 0 && getStartupBannerRect().contains(pt))
    {
        startupBannerTicks = 0;
        repaint();
        return;
    }

    pendingDragSlot = -1;

    if (pedalSelectorOpen && !pedalSelector.getBounds().contains(pt) && !pedalSelectBtn.getBounds().contains(pt))
    {
        setPedalSelectorOpen(false);
        return;
    }


    const bool isChain = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    if (!ampViewOpen && isChain && e.originalComponent == this && pt.y >= 76)
    {
        const int s = findSlotAtPoint(pt);
        if (s >= 0 && audioProcessor.getPresetManager().getCurrentSlots()[static_cast<std::size_t>(s)] != BossBD2Sim::PedalID::Empty)
        {
            pendingDragSlot  = s;
            pendingDragStart = pt;
        }
    }
}

void BossBD2AudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    const auto pt       = (e.getPosition().toFloat() / uiScale).roundToInt();
    if (pendingDragSlot >= 0 && e.originalComponent == this
        && pt.getDistanceFrom(pendingDragStart) > 6)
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
    if (key == juce::KeyPress::escapeKey && pedalSelectorOpen)
    {
        setPedalSelectorOpen(false);
        return true;
    }
    if (key == juce::KeyPress::escapeKey && libraryOpen)
    {
        setLibraryDrawerOpen(false);
        return true;
    }

    if (juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0)
        return false;
    if (dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr)
        return false;
    if (key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown() || key.getModifiers().isAltDown())
        return false;

    if (key == juce::KeyPress::spaceKey
        && !ampViewOpen && !pedalSelectorOpen && !libraryOpen
        && lastRoutingMode != static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
    {
        const auto pid = BossBD2Sim::routeIndexToPedalID(lastRoutingMode);
        if (const auto* meta = BossBD2Sim::getPedalMetadata(pid))
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter(meta->bypassParamId))
            {
                param->setValueNotifyingHost(param->getValue() < 0.5f ? 1.0f : 0.0f);
                repaint();
            }
        }
        return true;
    }

    juce::ignoreUnused(key);
    return false;
}

bool BossBD2AudioProcessorEditor::isInterestedInDragSource(const SourceDetails& details)
{
    const auto desc = details.description.toString();
    return desc.startsWith("slot:") || desc.startsWith("lib:");
}

void BossBD2AudioProcessorEditor::itemDragMove(const SourceDetails& details)
{
    const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    const auto pt       = (details.localPosition.toFloat() / uiScale).roundToInt();
    const int slot = (pt.y >= 76
                      && (!libraryOpen || pt.x < 980 - 260))
                         ? findSlotAtPoint(pt)
                         : -1;

    // The dragged pedal is drawn by the editor itself (on top of everything, full colour).
    {
        const auto desc = details.description.toString();
        const int raw   = desc.startsWith("lib:") ? desc.fromFirstOccurrenceOf("lib:", false, false).getIntValue() : -1;
        dragGhostId  = (raw > 0 && raw < static_cast<int>(BossBD2Sim::PedalID::Count)) ? static_cast<BossBD2Sim::PedalID>(raw)
                                                                                       : BossBD2Sim::PedalID::Empty;
        dragGhostPos = details.localPosition.toFloat() / uiScale;
        repaint();
    }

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
    dragGhostId = BossBD2Sim::PedalID::Empty;
    repaint();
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
    const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    const auto pt       = (details.localPosition.toFloat() / uiScale).roundToInt();
    const int dstSlot   = findSlotAtPoint(pt);
    dragHoverSlot = -1;
    dragGhostId   = BossBD2Sim::PedalID::Empty;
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
                           ? juce::jlimit(0, BossBD2Sim::kNumRoutes - 1,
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

    const bool hideBoard = ampViewOpen || pedalSelectorOpen;
    const bool showTu3 = !hideBoard && ((isChain && isMounted(PID::TU3W)) || (routing == static_cast<int>(PR::TU3w)));
    const bool showXs1 = !hideBoard && ((isChain && isMounted(PID::XS1))  || (routing == static_cast<int>(PR::XS1)));
    const bool showCp1 = !hideBoard && ((isChain && isMounted(PID::CP1X)) || (routing == static_cast<int>(PR::CP1X)));
    const bool showMo2 = !hideBoard && ((isChain && isMounted(PID::MO2))  || (routing == static_cast<int>(PR::MO2)));
    const bool showBp1 = !hideBoard && ((isChain && isMounted(PID::BP1W)) || (routing == static_cast<int>(PR::BP1w)));
    const bool showBd2 = !hideBoard && ((isChain && isMounted(PID::BD2W)) || (routing == static_cast<int>(PR::BD2w)));
    const bool showPx1 = !hideBoard && ((isChain && isMounted(PID::PX1))  || (routing == static_cast<int>(PR::PX1)));
    const bool showCe2 = !hideBoard && ((isChain && isMounted(PID::CE2W)) || (routing == static_cast<int>(PR::CE2w)));
    const bool showDc2 = !hideBoard && ((isChain && isMounted(PID::DC2W)) || (routing == static_cast<int>(PR::DC2w)));
    const bool showRt2 = !hideBoard && ((isChain && isMounted(PID::RT2))  || (routing == static_cast<int>(PR::RT2)));
    const bool showDm2  = !hideBoard && ((isChain && isMounted(PID::DM2W)) || (routing == static_cast<int>(PR::DM2w)));
    const bool showRv6  = !hideBoard && ((isChain && isMounted(PID::RV6))  || (routing == static_cast<int>(PR::RV6)));
    const bool showAc2  = !hideBoard && ((isChain && isMounted(PID::AC2))  || (routing == static_cast<int>(PR::AC2)));
    const bool showBc1x = !hideBoard && ((isChain && isMounted(PID::BC1X)) || (routing == static_cast<int>(PR::BC1X)));
    const bool showBb1x = !hideBoard && ((isChain && isMounted(PID::BB1X)) || (routing == static_cast<int>(PR::BB1X)));
    const bool showOc2  = !hideBoard && ((isChain && isMounted(PID::OC2))  || (routing == static_cast<int>(PR::OC2)));
    const bool showGeb7 = !hideBoard && ((isChain && isMounted(PID::GEB7)) || (routing == static_cast<int>(PR::GEB7)));
    const bool showNs1x = !hideBoard && ((isChain && isMounted(PID::NS1X)) || (routing == static_cast<int>(PR::NS1X)));
    const bool showGe7  = !hideBoard && ((isChain && isMounted(PID::GE7)) || (routing == static_cast<int>(PR::GE7)));
    const bool showIr2  = !hideBoard && ((isChain && isMounted(PID::IR2)) || (routing == static_cast<int>(PR::IR2)));
    const bool showCeb3 = !hideBoard && ((isChain && isMounted(PID::CEB3)) || (routing == static_cast<int>(PR::CEB3)));
    const bool showOd1  = !hideBoard && ((isChain && isMounted(PID::OD1))  || (routing == static_cast<int>(PR::OD1)));
    const bool showSd1  = !hideBoard && ((isChain && isMounted(PID::SD1))  || (routing == static_cast<int>(PR::SD1)));
    const bool showSd1w  = !hideBoard && ((isChain && isMounted(PID::SD1W))  || (routing == static_cast<int>(PR::SD1w)));
    const bool showIr200 = !hideBoard && ((isChain && isMounted(PID::IR200)) || (routing == static_cast<int>(PR::IR200)));
    const bool showNam   = !hideBoard && ((isChain && isMounted(PID::NAM))   || (routing == static_cast<int>(PR::NAM)));

    for (auto& view : extraViews)
        view->setVisible(!hideBoard && (isChain ? isMounted(view->spec.id) : routing == BossBD2Sim::pedalIdToRouteIndex(view->spec.id)));

    const bool showAmpPanel = ampViewOpen && !pedalSelectorOpen;
    ampCabPanel.setVisible(showAmpPanel);
    if (showAmpPanel)
    {
        ampCabPanel.syncFromProcessor(true);
        ampCabPanel.toFront(false);
    }

    navPrevPedalBtn.setVisible(!isChain && !hideBoard);
    navNextPedalBtn.setVisible(!isChain && !hideBoard);
    soloHeaderBar.setVisible(!isChain && !hideBoard);
    proEditToggleBtn.setVisible(false); // moved into the AJUSTES menu
    if (!isChain && !hideBoard)
        syncSoloHeaderBar();

    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const bool empty = (slots[static_cast<std::size_t>(s)] == PID::Empty);
        emptySlotCards[static_cast<std::size_t>(s)]->setVisible(!hideBoard && isChain && empty);
        if (hideBoard || !isChain || empty || s != hoveredSlot)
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
    tu3wModeBtn.setVisible(showTu3);
    tu3wPitchBtn.setVisible(showTu3);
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
    px1PositionBtn.setVisible(false); // moved into the AJUSTES menu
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
    ir2TypeSlider.setVisible(showIr2);
    ir2LevelSlider.setVisible(showIr2);
    ir2GainSlider.setVisible(showIr2);
    ir2BassSlider.setVisible(showIr2);
    ir2AmbienceSlider.setVisible(showIr2);
    ir2TrebleSlider.setVisible(showIr2);
    ir2MiddleSlider.setVisible(showIr2);
    ir2ChannelButton.setVisible(showIr2);
    ir2FootswitchButton.setVisible(showIr2);
    od1LevelSlider.setVisible(showOd1);
    od1DriveSlider.setVisible(showOd1);
    od1FootswitchButton.setVisible(showOd1);
    sd1LevelSlider.setVisible(showSd1);
    sd1ToneSlider.setVisible(showSd1);
    sd1DriveSlider.setVisible(showSd1);
    sd1FootswitchButton.setVisible(showSd1);
    sd1wModeSwitch.setVisible(showSd1w);
    sd1wLevelSlider.setVisible(showSd1w);
    sd1wToneSlider.setVisible(showSd1w);
    sd1wDriveSlider.setVisible(showSd1w);
    sd1wFootswitchButton.setVisible(showSd1w);
    ir200AmpSlider.setVisible(showIr200);
    ir200CabSlider.setVisible(showIr200);
    ir200AmbButton.setVisible(showIr200);
    ir200MenuButton.setVisible(showIr200);
    ir200ExitButton.setVisible(showIr200);
    ir200MemSwitch.setVisible(showIr200);
    ir200GainSlider.setVisible(showIr200);
    ir200LevelSlider.setVisible(showIr200);
    ir200BassSlider.setVisible(showIr200);
    ir200MiddleSlider.setVisible(showIr200);
    ir200TrebleSlider.setVisible(showIr200);
    ir200AmbienceSlider.setVisible(showIr200);
    ir200IrMixSlider.setVisible(showIr200);
    ir200FootswitchButton.setVisible(showIr200);
    namPedalInputSlider.setVisible(showNam);
    namPedalOutputSlider.setVisible(showNam);
    namPedalBassSlider.setVisible(showNam);
    namPedalMidSlider.setVisible(showNam);
    namPedalTrebleSlider.setVisible(showNam);
    namPedalPrevBtn.setVisible(showNam);
    namPedalLoadBtn.setVisible(showNam);
    namPedalNextBtn.setVisible(showNam);
    namPedalGateBtn.setVisible(showNam);
    namPedalEqBtn.setVisible(showNam);
    namPedalFootswitchButton.setVisible(showNam);

    // Persistent Row 1 & Row 2 header controls (amps moved into dedicated IR-2 / IR-200 / NAM-1 pedals)
    routeChainBtn.setVisible(true);
    ampViewBtn.setVisible(false);
    {
        const bool soloView = lastRoutingMode != static_cast<int>(BossBD2Sim::PedalRoute::AllChain);
        pedalPrevBtn.setVisible(soloView);
        pedalSelectBtn.setVisible(soloView);
        pedalNextBtn.setVisible(soloView);
    }
    oversamplingBtn.setVisible(false); // moved into the AJUSTES menu
    settingsBtn.setVisible(true);
    {
        // The quick editor belongs to the board view only; drop it if its pedal left the board.
        const bool chainView = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
        if (quickEditorOpen)
        {
            auto& pm = audioProcessor.getPresetManager();
            if (!chainView)
                quickEditorOpen = false;
            else if (const int slot = pm.findPedalSlot(quickEditor.getPedal()); slot >= 0)
                quickEditorSlot = slot;
            else
            {
                // Its pedal was replaced (library, preset): show whatever now sits in that slot,
                // so the board keeps its size. Close only when the slot is empty.
                const auto replacement = quickEditorSlot >= 0
                    ? pm.getCurrentSlots()[static_cast<std::size_t>(quickEditorSlot)]
                    : BossBD2Sim::PedalID::Empty;
                if (replacement != BossBD2Sim::PedalID::Empty)
                    quickEditor.showPedal(replacement);
                else
                    quickEditorOpen = false;
            }
        }
        quickEditor.setVisible(quickEditorOpen && chainView && !ampViewOpen && !libraryOpen && !pedalSelectorOpen);
        if (quickEditor.isVisible())
            quickEditor.toFront(false);
        px1QuickDisplay.setVisible(quickEditor.isVisible() && quickEditor.getPedal() == BossBD2Sim::PedalID::PX1);
        if (px1QuickDisplay.isVisible())
            px1QuickDisplay.toFront(false);
    }
    libraryToggleBtn.setVisible(true);
    presetPrevBtn.setVisible(true);
    presetNameBtn.setVisible(true);
    presetNextBtn.setVisible(true);
    presetSaveBtn.setVisible(true);
    presetMenuBtn.setVisible(true);
    cleanResetBtn.setVisible(false); // moved into the AJUSTES menu
    ampTogglePillBtn.setVisible(false);
    cabTogglePillBtn.setVisible(false);
    fxLoopPillBtn.setVisible(false);
    trimDownBtn.setVisible(true);
    inputTrimSlider.setVisible(true);
    outputGainSlider.setVisible(true);
    trimUpBtn.setVisible(true);

    topBypassBtn.setVisible(false);
    namQuickBtn.setVisible(false);

    resized();
    updateOverlayCatcher();
    repaint();
}

void BossBD2AudioProcessorEditor::showPedalSelectorMenu()
{
    setPedalSelectorOpen(!pedalSelectorOpen);
    return;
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

    auto isActive = [&apvts](BossBD2Sim::PedalID pid, const char* bypassParamId) -> bool
    {
        if (const auto* p = apvts.getRawParameterValue(bypassParamId))
        {
            const float v = p->load(std::memory_order_relaxed);
            return (pid == BossBD2Sim::PedalID::NAM) ? (v >= 0.5f) : (v < 0.5f);
        }
        return false;
    };

    auto makePedalMenuIcon = [this](BossBD2Sim::PedalID pid, bool active) -> std::unique_ptr<juce::Drawable>
    {
        juce::Image img(juce::Image::ARGB, 36, 40, true);
        juce::Graphics ig(img);
        const auto& chassis = getChassisCacheForPedal(pid);
        if (chassis.isValid())
        {
            const int cropY = juce::roundToInt(static_cast<float>(chassis.getHeight()) * 0.03f);
            const int cropH = juce::roundToInt(static_cast<float>(chassis.getHeight()) * 0.57f);
            const auto topFace = chassis.getClippedImage({ 0, cropY, chassis.getWidth(), cropH });
            ig.setColour(juce::Colours::white);
            ig.drawImage(topFace, juce::Rectangle<float>(0.0f, 1.0f, 34.0f, 38.0f),
                         juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        }
        ig.setColour(active ? juce::Colour(0xff2dff6e) : juce::Colour(0xff4a5260));
        ig.fillEllipse(27.5f, 2.0f, 7.0f, 7.0f);
        auto d = std::make_unique<juce::DrawableImage>(img);
        return d;
    };

    auto addPedalEntry = [&](juce::PopupMenu& m, BossBD2Sim::PedalID pid)
    {
        const auto* meta   = BossBD2Sim::getPedalMetadata(pid);
        if (meta == nullptr)
            return;

        const int routeIdx = BossBD2Sim::pedalIdToRouteIndex(pid);
        const int slotIdx  = pm.findPedalSlot(pid);
        const bool active  = isActive(pid, meta->bypassParamId);

        if (slotIdx >= 0)
        {
            const juce::String text = juce::String::fromUTF8(meta->fullName) + "   [slot " + juce::String(slotIdx + 1) + "]";
            m.addItem(juce::PopupMenu::Item(text)
                          .setID(100 + routeIdx)
                          .setTicked(lastRoutingMode == routeIdx)
                          .setImage(makePedalMenuIcon(pid, active)));
        }
        else
        {
            juce::PopupMenu sub;
            sub.addItem(100 + routeIdx, "Ver sozinho");
            if (emptySlot >= 0)
                sub.addItem(200 + routeIdx, "Montar no slot vazio " + juce::String(emptySlot + 1));
            else
                sub.addItem(300 + routeIdx, "Montar no slot 8 (troca)");
            sub.addItem(400 + routeIdx, "Abrir a biblioteca para escolher o slot...");

            const juce::String text = juce::String::fromUTF8(meta->fullName) + "   [fora da pedaleira]";
            juce::PopupMenu::Item subItem(text);
            subItem.subMenu = std::make_unique<juce::PopupMenu>(std::move(sub));
            subItem.setTicked(lastRoutingMode == routeIdx)
                   .setImage(makePedalMenuIcon(pid, false));
            m.addItem(std::move(subItem));
        }
    };

    juce::PopupMenu menu;
    menu.addItem(juce::PopupMenu::Item("PEDALEIRA (8 SLOTS)")
                     .setID(1)
                     .setTicked(!ampViewOpen && lastRoutingMode == static_cast<int>(PR::AllChain)));

    menu.addSectionHeader(juce::String::fromUTF8(BossBD2Sim::categoryDisplayName("UTILITY & PITCH")));
    addPedalEntry(menu, BossBD2Sim::PedalID::TU3W);
    addPedalEntry(menu, BossBD2Sim::PedalID::XS1);
    addPedalEntry(menu, BossBD2Sim::PedalID::MO2);
    addPedalEntry(menu, BossBD2Sim::PedalID::NS1X);

    menu.addSectionHeader(juce::String::fromUTF8("VIOLÃO"));
    addPedalEntry(menu, BossBD2Sim::PedalID::AC2);

    menu.addSectionHeader("BAIXO");
    addPedalEntry(menu, BossBD2Sim::PedalID::BC1X);
    addPedalEntry(menu, BossBD2Sim::PedalID::BB1X);
    addPedalEntry(menu, BossBD2Sim::PedalID::OC2);
    addPedalEntry(menu, BossBD2Sim::PedalID::GEB7);
    addPedalEntry(menu, BossBD2Sim::PedalID::CEB3);

    menu.addSectionHeader(juce::String::fromUTF8("DINÂMICA E DISTORÇÃO"));
    addPedalEntry(menu, BossBD2Sim::PedalID::CP1X);
    addPedalEntry(menu, BossBD2Sim::PedalID::GE7);
    addPedalEntry(menu, BossBD2Sim::PedalID::BP1W);
    addPedalEntry(menu, BossBD2Sim::PedalID::OD1);
    addPedalEntry(menu, BossBD2Sim::PedalID::SD1);
    addPedalEntry(menu, BossBD2Sim::PedalID::SD1W);
    addPedalEntry(menu, BossBD2Sim::PedalID::BD2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::PX1);

    menu.addSectionHeader(juce::String::fromUTF8("MODULAÇÃO"));
    addPedalEntry(menu, BossBD2Sim::PedalID::CE2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::DC2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::RT2);

    menu.addSectionHeader("DELAY E REVERB");
    addPedalEntry(menu, BossBD2Sim::PedalID::DM2W);
    addPedalEntry(menu, BossBD2Sim::PedalID::RV6);

    menu.addSectionHeader("AMP E CAIXA");
    addPedalEntry(menu, BossBD2Sim::PedalID::IR2);
    addPedalEntry(menu, BossBD2Sim::PedalID::IR200);
    addPedalEntry(menu, BossBD2Sim::PedalID::NAM);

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

    // Top quick-access item: Custom Empty Board (Clean) first in list
    for (const auto& fp : factory)
    {
        if (fp.factoryIndex == 33)
        {
            const bool isCurrent = pm.isCurrentPresetFactory() && pm.getCurrentFactoryProgramIndex() == fp.factoryIndex;
            menu.addItem(2000 + fp.factoryIndex, BossBD2Sim::ptbr::presetName(fp.name), true, isCurrent);
            menu.addSeparator();
            break;
        }
    }

    if (!users.empty())
    {
        menu.addSectionHeader("MEUS PRESETS");
        for (std::size_t i = 0; i < users.size(); ++i)
        {
            const bool isCurrent = !pm.isCurrentPresetFactory() && pm.getCurrentPresetFile() == users[i].file;
            menu.addItem(1000 + static_cast<int>(i), users[i].name, true, isCurrent);
        }
    }

    // Famous songs: one submenu per guitarist and one per bassist
    {
        const auto& songs      = BossBD2Sim::Presets::getSongPresets();
        constexpr int firstId  = 2000 + BossBD2Sim::Presets::PresetManager::kNumCoreFactoryPresets;
        const auto* current    = pm.getCurrentSong();
        juce::PopupMenu songsMenu, bassSongsMenu;

        for (std::size_t i = 0; i < songs.size();)
        {
            const juce::String artist = juce::String::fromUTF8(songs[i].artist);
            auto& listMenu            = songs[i].bass ? bassSongsMenu : songsMenu;
            juce::PopupMenu artistMenu;
            bool artistIsCurrent = false;
            for (; i < songs.size() && juce::String::fromUTF8(songs[i].artist) == artist; ++i)
            {
                const bool isCurrent = current == &songs[i];
                artistIsCurrent      = artistIsCurrent || isCurrent;
                artistMenu.addItem(firstId + static_cast<int>(i),
                                   juce::String::fromUTF8(songs[i].song) + "  (" + juce::String::fromUTF8(songs[i].band) + ")",
                                   true, isCurrent);
            }
            listMenu.addSubMenu(artist, artistMenu, true, nullptr, artistIsCurrent);
        }

        menu.addSectionHeader(juce::String::fromUTF8("MÚSICAS FAMOSAS"));
        menu.addSubMenu("Escolher por guitarrista", songsMenu, true, nullptr, current != nullptr && !current->bass);
        menu.addSubMenu("Escolher por baixista", bassSongsMenu, true, nullptr, current != nullptr && current->bass);
    }

    static constexpr const char* kFactorySections[9][2] = {
        { "Studio Utilities",      "UTILIDADES DE ESTÚDIO" },
        { "Bass Rigs",              "TIMBRES DE BAIXO" },
        { "Acoustic Rigs",          "TIMBRES DE VIOLÃO" },
        { "Complete Rigs (Amp & IR)", "TIMBRES COMPLETOS (COM AMP)" },
        { "Clean & Dynamics",       "LIMPOS E DINÂMICA" },
        { "Blues & Drive",          "BLUES E DISTORÇÃO" },
        { "Modulation & Rotary",    "MODULAÇÃO E ROTATIVO" },
        { "Pitch & Overtone",       "AFINAÇÃO E HARMÔNICOS" },
        { "Delay & Reverb",         "DELAY E REVERB" }
    };

    for (const auto& sec : kFactorySections)
    {
        bool addedHeader = false;
        for (const auto& fp : factory)
        {
            if (fp.category == sec[0] && fp.factoryIndex != 33)
            {
                if (!addedHeader)
                {
                    menu.addSectionHeader(juce::String::fromUTF8(sec[1]));
                    addedHeader = true;
                }
                const bool isCurrent = pm.isCurrentPresetFactory() && pm.getCurrentFactoryProgramIndex() == fp.factoryIndex;
                menu.addItem(2000 + fp.factoryIndex, BossBD2Sim::ptbr::presetName(fp.name), true, isCurrent);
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
    menu.addItem(1, "Salvar como...");
    menu.addItem(2, "Voltar ao que estava salvo", dirty);
    menu.addItem(3, juce::String::fromUTF8("Começar do zero (pedaleira limpa)"));
    menu.addSeparator();
    menu.addItem(4, "Apagar este preset", canDelete);
    menu.addItem(5, "Abrir a pasta de presets");
    if (pm.getCurrentSong() != nullptr)
    {
        menu.addSeparator();
        menu.addItem(6, juce::String::fromUTF8("O que foi usado nesta música"));
    }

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
                               case 6:
                                   safeThis->showCurrentSongInfo();
                                   break;
                               default:
                                   break;
                           }
                       });
}

void BossBD2AudioProcessorEditor::showCurrentSongInfo()
{
    const auto* song = audioProcessor.getPresetManager().getCurrentSong();
    if (song == nullptr)
        return;

    const auto text = [](const char* s) { return juce::String::fromUTF8(s); };
    juce::String body;
    body << text(song->artist) << ", " << text(song->band) << "\n\n"
         << text(song->gear) << "\n\n"
         << text("Como tocar: ") << text(song->tip) << "\n\n"
         << (song->source != nullptr
                 ? text("Fonte: ") + text(song->source) + "."
                 : text("Aproximação: montado pelo som conhecido do músico, sem ficha confirmada da gravação."));

    juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                     .withIconType(juce::MessageBoxIconType::NoIcon)
                                     .withTitle(text(song->song))
                                     .withMessage(body)
                                     .withButton("Fechar")
                                     .withAssociatedComponent(this),
                                 nullptr);
}

void BossBD2AudioProcessorEditor::openSavePresetAsDialog()
{
    if (activeSaveDialog != nullptr)
    {
        activeSaveDialog->exitModalState(0);
        activeSaveDialog = nullptr;
    }

    auto& pm = audioProcessor.getPresetManager();
    juce::String initialName = BossBD2Sim::ptbr::presetName(pm.getCurrentPresetName());
    if (pm.isCurrentPresetFactory())
        initialName << " (meu)";

    auto* aw = new juce::AlertWindow("Salvar preset como",
                                     "Digite um nome para o seu preset:",
                                     juce::AlertWindow::NoIcon,
                                     this);
    aw->setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff1b1f26));
    aw->setColour(juce::AlertWindow::textColourId, juce::Colour(0xffe6ecf5));
    aw->setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff3e4858));
    aw->addTextEditor("presetName", initialName, "Nome do preset:");
    aw->addButton("Salvar", 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));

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
            return fmt("VOLUME", cp1xLevelSlider);
        if (cp1xAttackSlider.isMouseOverOrDragging())
            return fmt("ATAQUE", cp1xAttackSlider);
        if (cp1xRatioSlider.isMouseOverOrDragging())
            return fmt("TAXA", cp1xRatioSlider);
        if (cp1xCompSlider.isMouseOverOrDragging())
            return fmt(juce::String::fromUTF8("COMPRESSÃO"), cp1xCompSlider);
    }
    else if (pedalIdx == 2)
    {
        if (bp1wLevelSlider.isMouseOverOrDragging())
            return fmt("VOLUME", bp1wLevelSlider);
        if (bp1wGainSlider.isMouseOverOrDragging())
            return fmt("GANHO", bp1wGainSlider);
    }
    else if (pedalIdx == 3)
    {
        if (levelSlider.isMouseOverOrDragging())
            return fmt("VOLUME", levelSlider);
        if (gainSlider.isMouseOverOrDragging())
            return fmt("GANHO", gainSlider);
        if (toneSlider.isMouseOverOrDragging())
            return fmt("TOM", toneSlider);
    }
    else if (pedalIdx == 4)
    {
        const auto& meta = BossBD2Sim::UI::kPX1ModelCatalog[static_cast<size_t>(juce::jlimit(0, 8, lastPx1Model))];
        if (px1P1Slider.isMouseOverOrDragging())
            return fmt(juce::String::fromUTF8(meta.p1Name), px1P1Slider);
        if (px1P2Slider.isMouseOverOrDragging())
            return fmt(juce::String::fromUTF8(meta.p2Name), px1P2Slider);
        if (px1P3Slider.isMouseOverOrDragging() && meta.numDials >= 3)
            return fmt(juce::String::fromUTF8(meta.p3Name), px1P3Slider);
    }
    else if (pedalIdx == 5)
    {
        if (ce2wRateSlider.isMouseOverOrDragging())
            return fmt("VELOCIDADE", ce2wRateSlider);
        if (ce2wDepthSlider.isMouseOverOrDragging())
            return fmt("PROFUNDIDADE", ce2wDepthSlider);
    }
    else
    {
        if (dm2wRepeatRateSlider.isMouseOverOrDragging())
        {
            const float maxMs = (lastDm2Mode == 1) ? 800.0f : 300.0f;
            const int ms = juce::roundToInt(20.0 + dm2wRepeatRateSlider.getValue() * (maxMs - 20.0));
            return "VELOCIDADE: " + juce::String(ms) + " ms";
        }
        if (dm2wIntensitySlider.isMouseOverOrDragging())
            return fmt(juce::String::fromUTF8("REPETIÇÕES"), dm2wIntensitySlider);
        if (dm2wEchoSlider.isMouseOverOrDragging())
            return fmt("ECO", dm2wEchoSlider);
    }

    return {};
}

void BossBD2AudioProcessorEditor::updateUtilityBarLabels()
{
    const auto& apvts = audioProcessor.getAPVTS();

    if (const auto* routeP = apvts.getRawParameterValue("pedalRouting"))
    {
        using PR = BossBD2Sim::PedalRoute;
        const int r = juce::jlimit(0, BossBD2Sim::kNumRoutes - 1,
                                   juce::roundToInt(routeP->load(std::memory_order_relaxed)));
        const bool isChain = (r == static_cast<int>(PR::AllChain));

        styleUtilityButton(routeChainBtn,
                           (isChain && !ampViewOpen) ? juce::Colour(0xff2c6ef2) : juce::Colour(0x00000000),
                           (isChain && !ampViewOpen) ? juce::Colours::white : juce::Colour(0xff9aa5b5));
        styleUtilityButton(ampViewBtn,
                           ampViewOpen ? juce::Colour(0xff2c6ef2) : juce::Colour(0x00000000),
                           ampViewOpen ? juce::Colours::white : juce::Colour(0xff9aa5b5));

        if (r != lastRoutingMode)
        {
            lastRoutingMode = r;

            static constexpr const char* kSoloLabels[BossBD2Sim::kRouteAllChain] = {
                "J-AF Afinador",
                "J-TP Transpositor",
                "J-CP Compressor",
                "J-HM Harmônicos",
                "J-BT Booster",
                "J-BL Drive",
                "J-VT Plugout",
                "J-CH Chorus",
                "J-DM Dimension",
                "J-RT Rotativo",
                "J-DL Delay",
                "J-RV Reverb",
                "J-VL Violão",
                "J-CPB Comp. de baixo",
                "J-DRB Drive de baixo",
                "J-OT Oitavador",
                "J-EQB EQ de baixo",
                "J-CHB Chorus de baixo",
                "J-NS Supressor",
                "J-EQ Equalizador",
                "J-AC Amp e caixa",
                "J-OD OverDrive",
                "J-SD Super OD",
                "J-SDC Super OD Custom",
                "J-IR IR duplo",
                "J-NAM Amp neural"
            };
            const auto* extraMeta = r > BossBD2Sim::kRouteAllChain ? BossBD2Sim::getPedalMetadata(BossBD2Sim::routeIndexToPedalID(r)) : nullptr;
            pedalSelectBtn.setButtonText(isChain                ? juce::String("Ver um pedal...")
                                         : extraMeta != nullptr ? juce::String::fromUTF8(extraMeta->fullName)
                                                                : juce::String::fromUTF8(kSoloLabels[r]));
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

        ampTogglePillBtn.setButtonText(ampOn ? "AMP: LIGADO" : "AMP: DESLIGADO");
        styleUtilityButton(ampTogglePillBtn,
                           ampOn ? juce::Colour(0xff235e3a) : juce::Colour(0xff262b33),
                           ampOn ? juce::Colour(0xffd6ffe6) : juce::Colour(0xffa8b2c0));

        static constexpr const char* kCabShortNames[7] = {
            "CAIXA: 1x12", "CAIXA: 2x12", "CAIXA: 4x12", "CAIXA: IR PRÓPRIO", "CAIXA: FRFR", "CAIXA: B 1x15", "CAIXA: B 4x10"
        };
        const auto* cabModP = apvts.getRawParameterValue("cab_model");
        const int cabIdx    = (cabModP != nullptr) ? juce::jlimit(0, 6, juce::roundToInt(cabModP->load(std::memory_order_relaxed))) : 0;
        const auto* namEnP  = apvts.getRawParameterValue("nam_enabled");
        const bool namOn    = (namEnP != nullptr) && (namEnP->load(std::memory_order_relaxed) >= 0.5f) && audioProcessor.hasNamModel();

        if (namOn && cabOn)
            cabTogglePillBtn.setButtonText(juce::String(kCabShortNames[cabIdx]) + "+NAM");
        else if (namOn)
            cabTogglePillBtn.setButtonText("NAM: " + audioProcessor.getNamModelName().substring(0, 8));
        else
            cabTogglePillBtn.setButtonText(cabOn ? juce::String::fromUTF8(kCabShortNames[cabIdx]) : juce::String("CAIXA: DESLIGADA"));

        styleUtilityButton(cabTogglePillBtn,
                           (cabOn || namOn) ? (namOn ? juce::Colour(0xff22496e) : juce::Colour(0xff1e5641))
                                            : juce::Colour(0xff262b33),
                           (cabOn || namOn) ? juce::Colour(0xffd6ffe6) : juce::Colour(0xffa8b2c0));

        styleUtilityButton(proEditToggleBtn,
                           proEditOpen ? juce::Colour(0xff2b4f78) : juce::Colour(0xff22262e),
                           proEditOpen ? juce::Colour(0xffeaf4ff) : juce::Colour(0xffb8c2d0));

        const auto* stP  = apvts.getRawParameterValue("global_stereo_mode");
        const auto* syP  = apvts.getRawParameterValue("tempo_sync_enabled");
        const auto* sdP  = apvts.getRawParameterValue("tempo_sync_subdiv");
        const bool isMono = (stP != nullptr) && (stP->load(std::memory_order_relaxed) >= 0.5f);
        const bool isSync = (syP != nullptr) && (syP->load(std::memory_order_relaxed) >= 0.5f);
        const int subdiv  = (sdP != nullptr) ? juce::jlimit(0, 4, juce::roundToInt(sdP->load(std::memory_order_relaxed))) : 0;
        static constexpr const char* kSubdivs[5] = { "1/4", "1/8", "1/8.", "1/16", "1/4T" };

        proEditStereoBtn.setButtonText(isMono ? "MONO" : juce::String::fromUTF8("ESTÉREO"));
        styleUtilityButton(proEditStereoBtn,
                           isMono ? juce::Colour(0xff6b4816) : juce::Colour(0xff1b3a29),
                           isMono ? juce::Colour(0xffffe2a8) : juce::Colour(0xff80ffaa));

        proEditSyncBtn.setButtonText(isSync ? "SINCRONIA: SIM" : juce::String::fromUTF8("SINCRONIA: NÃO"));
        styleUtilityButton(proEditSyncBtn,
                           isSync ? juce::Colour(0xff1e4d78) : juce::Colour(0xff262b33),
                           isSync ? juce::Colour(0xffd8ecff) : juce::Colour(0xffa8b2c0));

        proEditSubdivBtn.setButtonText(kSubdivs[subdiv]);
        lastStereoMono = isMono;
        lastTempoSync  = isSync;
        lastTempoSubdiv = subdiv;
        lastDisplayedBpm = audioProcessor.getLastHostBpm();
        proEditBar.setBpm(lastDisplayedBpm);

        fxLoopPillBtn.setButtonText(fxLoop == 1 ? "LOOP DE EFEITOS: FILEIRA 2" : "LOOP DE EFEITOS: DESLIGADO");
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
            presetSaveBtn.setButtonText("SALVO");
            styleUtilityButton(presetSaveBtn, juce::Colour(0xff1f5c39), juce::Colour(0xffc6ffe0));
        }
        else if (saveFeedbackTicks == 0)
        {
            presetSaveBtn.setButtonText("SALVAR");
            styleUtilityButton(presetSaveBtn,
                               dirty ? juce::Colour(0xff7a5216) : juce::Colour(0xff262b33),
                               dirty ? juce::Colour(0xffffe59e) : juce::Colour(0xffc8d0dc));
        }
    }
    else if (dirty != lastPresetDirty || firstSync)
    {
        presetSaveBtn.setButtonText("SALVAR");
        styleUtilityButton(presetSaveBtn,
                           dirty ? juce::Colour(0xff7a5216) : juce::Colour(0xff262b33),
                           dirty ? juce::Colour(0xffffe59e) : juce::Colour(0xffc8d0dc));
    }

    const juce::String targetPresetText = BossBD2Sim::ptbr::presetName(pm.getCurrentPresetName()) + (dirty ? " *" : "");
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
            repaintHeaderArea(kHeaderTrimPill);
        }
    }

    {
        // Tick both meters every time (no short-circuit): each call also consumes the peak it reads.
        const bool inMoved  = inputMeter.tick(audioProcessor.takeInputPeak());
        const bool outMoved = outputMeter.tick(audioProcessor.takeOutputPeak());
        const bool muted    = audioProcessor.isInputMuted();
        const float outGainDb = (apvts.getRawParameterValue("outputGain") != nullptr)
                                    ? apvts.getRawParameterValue("outputGain")->load(std::memory_order_relaxed)
                                    : 0.0f;

        if (inMoved || outMoved || muted != lastMeterMuted)
        {
            lastMeterMuted = muted;
            repaintHeaderArea(kHeaderMeterWell);
        }
        if (std::abs(outGainDb - lastOutputGainDb) > 0.05f)
        {
            lastOutputGainDb = outGainDb;
            repaintHeaderArea(kHeaderOutPill);
        }
    }

    const int activeCount = pm.countActivePedals();
    if (activeCount != lastActivePedalCount)
    {
        lastActivePedalCount = activeCount;
        const float s = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
        repaint(juce::roundToInt(856.0f * s), juce::roundToInt(38.0f * s),
                juce::roundToInt(120.0f * s), juce::roundToInt(36.0f * s));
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
            repaint();
        }
    }
    if (const auto* tuModeP = apvts.getRawParameterValue("tu3wTuningMode"))
    {
        const int tm = juce::jlimit(0, 13, juce::roundToInt(tuModeP->load(std::memory_order_relaxed)));
        if (tm != lastTu3TuningMode)
        {
            lastTu3TuningMode = tm;
            repaint();
        }
    }
    if (const auto* tuPitchP = apvts.getRawParameterValue("tu3wRefPitch"))
    {
        const int rp = juce::jlimit(436, 445, juce::roundToInt(tuPitchP->load(std::memory_order_relaxed)));
        if (rp != lastTu3RefPitch)
        {
            lastTu3RefPitch = rp;
            repaint();
        }
    }
    if (const auto* tuBrightP = apvts.getRawParameterValue("tu3wHighBright"))
    {
        const bool hb = tuBrightP->load(std::memory_order_relaxed) >= 0.5f;
        if (hb != lastTu3HighBright)
        {
            lastTu3HighBright = hb;
            repaint();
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
            px1PositionBtn.setButtonText(pos == 0 ? "J-VT: ANTES" : "J-VT: DEPOIS");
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
    const auto* ir2BypP  = apvts.getRawParameterValue("ir2_bypass");
    const auto* ir2ChP   = apvts.getRawParameterValue("ir2_channel");
    const auto* ir2TypeP = apvts.getRawParameterValue("ir2_type");
    const auto* od1BypP  = apvts.getRawParameterValue("od1_bypass");
    const auto* sd1BypP  = apvts.getRawParameterValue("sd1_bypass");
    const auto* sd1wBypP = apvts.getRawParameterValue("sd1w_bypass");
    const auto* sd1wModP = apvts.getRawParameterValue("sd1w_mode");
    const auto* ir200BypP = apvts.getRawParameterValue("ir200_bypass");
    const auto* ir200AmpP = apvts.getRawParameterValue("ir200_amp_type");
    const auto* ir200AmbP = apvts.getRawParameterValue("ir200_amb_type");
    const auto* ir200CabAP = apvts.getRawParameterValue("ir200_cab_a");
    const auto* ir200CabBP = apvts.getRawParameterValue("ir200_cab_b");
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
    const bool ir2Byp    = (ir2BypP != nullptr) && (ir2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ir2ChB    = (ir2ChP != nullptr) && (ir2ChP->load(std::memory_order_relaxed) >= 0.5f);
    const int ir2Type    = (ir2TypeP != nullptr) ? juce::jlimit(0, 10, juce::roundToInt(ir2TypeP->load(std::memory_order_relaxed))) : 5;
    const bool od1Byp    = (od1BypP  != nullptr) && (od1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool sd1Byp    = (sd1BypP  != nullptr) && (sd1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool sd1wByp   = (sd1wBypP != nullptr) && (sd1wBypP->load(std::memory_order_relaxed) >= 0.5f);
    const int sd1wMode   = (sd1wModP != nullptr) ? juce::jlimit(0, 1, juce::roundToInt(sd1wModP->load(std::memory_order_relaxed))) : 0;
    const bool ir200Byp  = (ir200BypP != nullptr) && (ir200BypP->load(std::memory_order_relaxed) >= 0.5f);
    const int ir200Amp   = (ir200AmpP != nullptr) ? juce::jlimit(0, 10, juce::roundToInt(ir200AmpP->load(std::memory_order_relaxed))) : 4;
    const int ir200Amb   = (ir200AmbP != nullptr) ? juce::jlimit(0, 2, juce::roundToInt(ir200AmbP->load(std::memory_order_relaxed))) : 0;
    const int ir200CabA  = (ir200CabAP != nullptr) ? juce::jlimit(0, 154, juce::roundToInt(ir200CabAP->load(std::memory_order_relaxed))) : 148;
    const int ir200CabB  = (ir200CabBP != nullptr) ? juce::jlimit(0, 154, juce::roundToInt(ir200CabBP->load(std::memory_order_relaxed))) : 0;

    if (tu3Byp != lastTu3Bypassed || xs1Byp != lastXs1Bypassed
        || cp1Byp != lastCp1Bypassed || bp1Byp != lastBp1Bypassed
        || bd2Byp != lastBd2Bypassed || px1Byp != lastPx1Bypassed
        || ce2Byp != lastCe2Bypassed || dm2Byp != lastDm2Bypassed
        || rv6Byp != lastRv6Bypassed || ac2Byp != lastAc2Bypassed
        || bc1xByp != lastBc1xBypassed || bb1xByp != lastBb1xBypassed
        || oc2Byp != lastOc2Bypassed || geb7Byp != lastGeb7Bypassed || ceb3Byp != lastCeb3Bypassed
        || ns1xByp != lastNs1xBypassed || ge7Byp != lastGe7Bypassed
        || ir2Byp != lastIr2Bypassed || ir2ChB != lastIr2ChannelB || ir2Type != lastIr2Type
        || od1Byp != lastOd1Bypassed || sd1Byp != lastSd1Bypassed
        || sd1wByp != lastSd1wBypassed || sd1wMode != lastSd1wMode
        || ir200Byp != lastIr200Bypassed || ir200Amp != lastIr200AmpType || ir200Amb != lastIr200AmbType
        || ir200CabA != lastIr200CabA || ir200CabB != lastIr200CabB)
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
        lastIr2Bypassed  = ir2Byp;
        lastIr2ChannelB  = ir2ChB;
        lastIr2Type      = ir2Type;
        lastOd1Bypassed  = od1Byp;
        lastSd1Bypassed  = sd1Byp;
        lastSd1wBypassed = sd1wByp;
        lastSd1wMode     = sd1wMode;
        lastIr200Bypassed = ir200Byp;
        lastIr200AmpType  = ir200Amp;
        lastIr200AmbType  = ir200Amb;
        lastIr200CabA     = ir200CabA;
        lastIr200CabB     = ir200CabB;
        static constexpr std::array<const char*, 3> kAmbShort {{ "SALA", "EST\xC3\x9A" "DIO", "SAL\xC3\x83O" }};
        ir200AmbButton.setButtonText(juce::String::fromUTF8(kAmbShort[static_cast<std::size_t>(ir200Amb)]));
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
        lastReadoutDc2w = juce::String(dcMode == 1 ? "SDD-320" : "DC-2") + " | MODO " + juce::String(dcBtn + 1);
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
        rt2SpeedBtn.setButtonText(rtFast ? juce::String::fromUTF8("RÁPIDO") : "LENTO");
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
                              : (lastRoutingMode == static_cast<int>(PR::IR2))  ? ir2Byp
                              : (lastRoutingMode == static_cast<int>(PR::OD1))  ? od1Byp
                              : (lastRoutingMode == static_cast<int>(PR::SD1))  ? sd1Byp
                              : (lastRoutingMode == static_cast<int>(PR::SD1w))  ? sd1wByp
                              : (lastRoutingMode == static_cast<int>(PR::IR200)) ? ir200Byp
                              : (lastRoutingMode == static_cast<int>(PR::NAM))   ? lastNamPedalBypassed
                              : (lastRoutingMode > BossBD2Sim::kRouteAllChain)
                                    ? !isPedalActive(BossBD2Sim::routeIndexToPedalID(lastRoutingMode))
                                    : bd2Byp;
    styleUtilityButton(topBypassBtn,
                       viewedBypassed ? juce::Colour(0xff6b2222) : juce::Colour(0xff262b33),
                       viewedBypassed ? juce::Colour(0xffffd6d6) : juce::Colour(0xffd5dbe3));
    topBypassBtn.setButtonText(viewedBypassed ? "DESLIGADO" : "LIGADO");
}

BossBD2Sim::UI::ExtraPedalView& BossBD2AudioProcessorEditor::looperView() const
{
    return *extraViews[static_cast<std::size_t>(static_cast<int>(BossBD2Sim::PedalID::RC5) - BossBD2Sim::kFirstExtraPedalId)];
}

BossBD2Sim::UI::ExtraPedalView& BossBD2AudioProcessorEditor::multiView() const
{
    return *extraViews[static_cast<std::size_t>(static_cast<int>(BossBD2Sim::PedalID::EX4) - BossBD2Sim::kFirstExtraPedalId)];
}

/** The board draws the pedals' bodies, LEDs and the looper's screen: repaint when those change. */
void BossBD2AudioProcessorEditor::updateExtraPedals()
{
    const float k = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    for (std::size_t i = 0; i < extraViews.size(); ++i)
    {
        const auto id     = BossBD2Sim::kExtraPedals[i].id;
        const bool active = isPedalActive(id);
        bool changed      = std::exchange(lastExtraActive[i], active) != active;
        if (changed && extraViews[i]->isVisible())
            repaint(); // the halo around the pedal and the board's cables change as well
        if (id == BossBD2Sim::PedalID::RC5)
        {
            auto screen  = extraViews[i]->getLoopPanel()->refresh(active);
            changed     = !(screen == looperScreen);
            looperScreen = std::move(screen);
            if (changed && extraViews[i]->isVisible())
                repaint((extraViews[i]->getBounds().toFloat() * k).getSmallestIntegerContainer());
        }
        if (id == BossBD2Sim::PedalID::EX4)
        {
            auto screen = extraViews[i]->readMultiScreen(active);
            if (!(screen == ex4Screen))
            {
                ex4Screen = std::move(screen);
                extraViews[i]->refreshMulti(ex4Screen);
                if (extraViews[i]->isVisible())
                    repaint((extraViews[i]->getBounds().toFloat() * k).getSmallestIntegerContainer());
                if (quickEditorOpen && quickEditor.getPedal() == id)
                    repaint((getQuickDisplayArea() * k).getSmallestIntegerContainer());
            }
        }
        if (extraViews[i]->isVisible() && extraViews[i]->isMouseOverOrDragging(true) && lastRoutingMode > BossBD2Sim::kRouteAllChain)
            repaint((juce::Rectangle<float>(280.0f, 680.0f, 420.0f, 34.0f) * k).getSmallestIntegerContainer()); // readout
    }
}

void BossBD2AudioProcessorEditor::timerCallback()
{
    syncTopLevelWindowTitle();

    if (startupBannerTicks > 0)
    {
        --startupBannerTicks;
        if (startupBannerTicks <= 15)
            repaint();
    }

    if (libraryOpen && hoveredLibraryPedal != BossBD2Sim::PedalID::Empty && libraryBalloonAnim < 1.0f)
    {
        libraryBalloonAnim = std::min(1.0f, libraryBalloonAnim + 0.18f);
        repaint();
    }
    if (pedalSelectorOpen && hoveredSelectorPedal != BossBD2Sim::PedalID::Empty && selectorBalloonAnim < 1.0f)
    {
        selectorBalloonAnim = std::min(1.0f, selectorBalloonAnim + 0.18f);
        repaint();
    }

    updateUtilityBarLabels();
    updateExtraPedals();
    syncSoloHeaderBar();
    captureUndoSnapshotIfChanged(false);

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
    if (px1QuickDisplay.isVisible())
        px1QuickDisplay.syncState(std::max(0, lastPx1Model),
                                  static_cast<float>(px1P1Slider.getValue()),
                                  static_cast<float>(px1P2Slider.getValue()),
                                  static_cast<float>(px1P3Slider.getValue()),
                                  std::max(0, lastPx1Position),
                                  lastPx1Bypassed);

    // Keep the enlarged display in the quick editor live (it is painted by this editor).
    if (const auto area = getQuickDisplayArea(); !area.isEmpty() && quickEditor.getPedal() != BossBD2Sim::PedalID::PX1)
    {
        const float k = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
        repaint(area.transformedBy(juce::AffineTransform::scale(k)).getSmallestIntegerContainer().expanded(1));
    }

    const float grDb       = audioProcessor.getCp1xGainReductionDb();
    const int tuNote       = audioProcessor.getTu3wNoteIndex();
    const int tuMidi       = audioProcessor.getTu3wMidiNote();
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
            rXs1 = juce::String::fromUTF8("EQUILÍBRIO ") + juce::String(juce::roundToInt(xs1BalanceSlider.getValue() * 100.0)) + "%";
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
        rRt2 = "VOLUME: " + juce::String(juce::roundToInt(rt2LevelSlider.getValue() * 100.0)) + "%";
    else if (rt2DriveSlider.isMouseOverOrDragging())
        rRt2 = juce::String::fromUTF8("DISTORÇÃO: ") + juce::String(juce::roundToInt(rt2DriveSlider.getValue() * 100.0)) + "%";
    else if (rt2SlowSlider.isMouseOverOrDragging())
        rRt2 = "LENTO: " + juce::String(juce::roundToInt(rt2SlowSlider.getValue() * 100.0)) + "%";
    else if (rt2FastSlider.isMouseOverOrDragging())
        rRt2 = juce::String::fromUTF8("RÁPIDO: ") + juce::String(juce::roundToInt(rt2FastSlider.getValue() * 100.0)) + "%";
    else
    {
        static constexpr const char* kRtModes[3] = { "MODO I", "MODO II", "MODO III" };
        rRt2 = juce::String(kRtModes[juce::jlimit(0, 2, lastRt2Mode)]) + (lastRt2SpeedFast ? " | FAST" : " | SLOW");
    }

    juce::String rMo2;
    if (mo2BalanceSlider.isMouseOverOrDragging())
        rMo2 = juce::String::fromUTF8("EQUILÍBRIO: ") + juce::String(juce::roundToInt(mo2BalanceSlider.getValue() * 100.0)) + "%";
    else if (mo2ToneSlider.isMouseOverOrDragging())
        rMo2 = "TOM: " + juce::String(juce::roundToInt(mo2ToneSlider.getValue() * 100.0)) + "%";
    else if (mo2DetuneSlider.isMouseOverOrDragging())
        rMo2 = juce::String::fromUTF8("DESAFINAÇÃO: ") + juce::String(juce::roundToInt(mo2DetuneSlider.getValue() * 100.0)) + "%";
    else if (mo2ModeSlider.isMouseOverOrDragging())
        rMo2 = "MODO " + juce::String(juce::jlimit(0, 2, juce::roundToInt(mo2ModeSlider.getValue())) + 1);
    else
        rMo2 = "MODO " + juce::String(juce::jlimit(0, 2, lastMo2Mode) + 1);

    const bool mo2Changed   = (rMo2 != lastReadoutMo2);
    if (mo2Changed)
        lastReadoutMo2 = rMo2;

    static constexpr const char* kRv6ModeNames[5] = { "SALA", "SAL\xc3\x83O", "PLACA", "MOLA", "SHIMMER" };
    juce::String rRv6;
    if (rv6ELevelSlider.isMouseOverOrDragging())
        rRv6 = "MISTURA: " + juce::String(juce::roundToInt(rv6ELevelSlider.getValue() * 100.0)) + "%";
    else if (rv6ToneSlider.isMouseOverOrDragging())
        rRv6 = "TOM: " + juce::String(juce::roundToInt(rv6ToneSlider.getValue() * 100.0)) + "%";
    else if (rv6TimeSlider.isMouseOverOrDragging())
        rRv6 = juce::String::fromUTF8("DURAÇÃO: ") + juce::String(juce::roundToInt(rv6TimeSlider.getValue() * 100.0)) + "%";
    else if (rv6ModeSlider.isMouseOverOrDragging())
        rRv6 = juce::String("MODO: ") + juce::String::fromUTF8(kRv6ModeNames[juce::jlimit(0, 4, juce::roundToInt(rv6ModeSlider.getValue()))]);
    else
        rRv6 = juce::String("MODO: ") + juce::String::fromUTF8(kRv6ModeNames[juce::jlimit(0, 4, lastRv6Mode)]);

    const bool rv6Changed   = (rRv6 != lastReadoutRv6);
    if (rv6Changed)
        lastReadoutRv6 = rRv6;

    static constexpr const char* kAc2ModeNames[4] = { "PADR\xc3\x83O", "JUMBO", "REALCE", "PIEZO" };
    juce::String rAc2;
    if (ac2LevelSlider.isMouseOverOrDragging())
        rAc2 = "VOLUME: " + juce::String(juce::roundToInt(ac2LevelSlider.getValue() * 100.0)) + "%";
    else if (ac2TopSlider.isMouseOverOrDragging())
        rAc2 = "BRILHO: " + juce::String(juce::roundToInt(ac2TopSlider.getValue() * 100.0)) + "%";
    else if (ac2BodySlider.isMouseOverOrDragging())
        rAc2 = "CORPO: " + juce::String(juce::roundToInt(ac2BodySlider.getValue() * 100.0)) + "%";
    else if (ac2ModeSlider.isMouseOverOrDragging())
        rAc2 = juce::String("MODO: ") + juce::String::fromUTF8(kAc2ModeNames[juce::jlimit(0, 3, juce::roundToInt(ac2ModeSlider.getValue()))]);
    else
        rAc2 = juce::String("MODO: ") + juce::String::fromUTF8(kAc2ModeNames[juce::jlimit(0, 3, lastAc2Mode)]);

    const bool ac2Changed   = (rAc2 != lastReadoutAc2);
    if (ac2Changed)
        lastReadoutAc2 = rAc2;

    const float bc1xGrDb = audioProcessor.getBc1xGainReductionDb();
    juce::String rBc1x;
    if (bc1xLevelSlider.isMouseOverOrDragging())
        rBc1x = "VOLUME: " + juce::String(juce::roundToInt(bc1xLevelSlider.getValue() * 100.0)) + "%";
    else if (bc1xReleaseSlider.isMouseOverOrDragging())
        rBc1x = "SOLTURA: " + juce::String(juce::roundToInt(bc1xReleaseSlider.getValue() * 100.0)) + "%";
    else if (bc1xRatioSlider.isMouseOverOrDragging())
        rBc1x = "TAXA: " + juce::String(juce::roundToInt(bc1xRatioSlider.getValue() * 100.0)) + "%";
    else if (bc1xThresholdSlider.isMouseOverOrDragging())
        rBc1x = "LIMIAR: " + juce::String(juce::roundToInt(bc1xThresholdSlider.getValue() * 100.0)) + "%";
    const bool bc1xChanged = (rBc1x != lastReadoutBc1x);
    if (bc1xChanged)
        lastReadoutBc1x = rBc1x;

    juce::String rBb1x;
    if (bb1xLevelSlider.isMouseOverOrDragging())
        rBb1x = "VOLUME: " + juce::String(juce::roundToInt(bb1xLevelSlider.getValue() * 100.0)) + "%";
    else if (bb1xBlendSlider.isMouseOverOrDragging())
        rBb1x = "MISTURA: " + juce::String(juce::roundToInt(bb1xBlendSlider.getValue() * 100.0)) + "%";
    else if (bb1xLowSlider.isMouseOverOrDragging())
        rBb1x = "GRAVES: " + juce::String(juce::roundToInt(bb1xLowSlider.getValue() * 100.0)) + "%";
    else if (bb1xHighSlider.isMouseOverOrDragging())
        rBb1x = "AGUDOS: " + juce::String(juce::roundToInt(bb1xHighSlider.getValue() * 100.0)) + "%";
    else if (bb1xDriveSlider.isMouseOverOrDragging())
        rBb1x = juce::String::fromUTF8("DISTORÇÃO: ") + juce::String(juce::roundToInt(bb1xDriveSlider.getValue() * 100.0)) + "%";
    const bool bb1xChanged = (rBb1x != lastReadoutBb1x);
    if (bb1xChanged)
        lastReadoutBb1x = rBb1x;

    juce::String rOc2;
    if (oc2Oct2Slider.isMouseOverOrDragging())
        rOc2 = "OITAVA 2: " + juce::String(juce::roundToInt(oc2Oct2Slider.getValue() * 100.0)) + "%";
    else if (oc2Oct1Slider.isMouseOverOrDragging())
        rOc2 = "OITAVA 1: " + juce::String(juce::roundToInt(oc2Oct1Slider.getValue() * 100.0)) + "%";
    else if (oc2DirectSlider.isMouseOverOrDragging())
        rOc2 = juce::String::fromUTF8("NÍVEL DIRETO: ") + juce::String(juce::roundToInt(oc2DirectSlider.getValue() * 100.0)) + "%";
    const bool oc2Changed = (rOc2 != lastReadoutOc2);
    if (oc2Changed)
        lastReadoutOc2 = rOc2;

    const juce::String rGeb7 = geb7SliderBank.getActiveReadout();
    const bool geb7Changed   = (rGeb7 != lastReadoutGeb7);
    if (geb7Changed)
        lastReadoutGeb7 = rGeb7;

    juce::String rCeb3;
    if (ceb3ELevelSlider.isMouseOverOrDragging())
        rCeb3 = "MISTURA: " + juce::String(juce::roundToInt(ceb3ELevelSlider.getValue() * 100.0)) + "%";
    else if (ceb3LowFilterSlider.isMouseOverOrDragging())
        rCeb3 = "FILTRO GRAVE: " + juce::String(juce::roundToInt(80.0f * std::pow(10.0f, static_cast<float>(ceb3LowFilterSlider.getValue())))) + " Hz";
    else if (ceb3RateSlider.isMouseOverOrDragging())
        rCeb3 = "VELOCIDADE: " + juce::String(juce::roundToInt(ceb3RateSlider.getValue() * 100.0)) + "%";
    else if (ceb3DepthSlider.isMouseOverOrDragging())
        rCeb3 = "PROFUNDIDADE: " + juce::String(juce::roundToInt(ceb3DepthSlider.getValue() * 100.0)) + "%";
    const bool ceb3Changed = (rCeb3 != lastReadoutCeb3);
    if (ceb3Changed)
        lastReadoutCeb3 = rCeb3;

    juce::String rNs1x;
    if (ns1xThresholdSlider.isMouseOverOrDragging())
        rNs1x = "LIMIAR: " + juce::String(ns1xThresholdSlider.getValue(), 1) + " dB";
    else if (ns1xDecaySlider.isMouseOverOrDragging())
        rNs1x = "DECAIMENTO: " + juce::String(juce::roundToInt(ns1xDecaySlider.getValue())) + " ms";
    else if (ns1xDampSlider.isMouseOverOrDragging())
        rNs1x = "AMORTECER: " + juce::String(ns1xDampSlider.getValue(), 1) + " dB";
    else if (ns1xModeSlider.isMouseOverOrDragging())
    {
        static constexpr const char* kNs1xModes[3] = { "REDU\xc3\x87\xc3\x83O", "GATE", "MUDO" };
        rNs1x = juce::String("MODO: ") + juce::String::fromUTF8(kNs1xModes[juce::jlimit(0, 2, juce::roundToInt(ns1xModeSlider.getValue()))]);
    }
    const bool ns1xChanged = (rNs1x != lastReadoutNs1x);
    if (ns1xChanged)
        lastReadoutNs1x = rNs1x;
    const float ns1xRawRed = (audioProcessor.getNs1xReductionDb());

    const juce::String rGe7 = ge7SliderBank.getActiveReadout();
    const bool ge7Changed   = (rGe7 != lastReadoutGe7);
    if (ge7Changed)
        lastReadoutGe7 = rGe7;

    juce::String rIr2;
    {
        static constexpr std::array<const char*, 11> kIr2Names {{
            "CLEAN", "TWN", "TWEED", "DIAMOND", "CRUNCH", "BRIT", "HI-GAIN", "SLDN", "BROWN", "MODDED", "RFIER"
        }};
        if (ir2TypeSlider.isMouseOverOrDragging())
            rIr2 = juce::String("TIPO: ") + kIr2Names[static_cast<std::size_t>(juce::jlimit(0, 10, juce::roundToInt(ir2TypeSlider.getValue())))];
        else if (ir2GainSlider.isMouseOverOrDragging())
            rIr2 = "GANHO: " + juce::String(juce::roundToInt(ir2GainSlider.getValue() * 100.0)) + "%";
        else if (ir2LevelSlider.isMouseOverOrDragging())
            rIr2 = "VOLUME: " + juce::String(juce::roundToInt(ir2LevelSlider.getValue() * 100.0)) + "%";
        else if (ir2AmbienceSlider.isMouseOverOrDragging())
            rIr2 = juce::String::fromUTF8("AMBIÊNCIA: ") + juce::String(juce::roundToInt(ir2AmbienceSlider.getValue() * 100.0)) + "%";
        else if (ir2BassSlider.isMouseOverOrDragging())
            rIr2 = "GRAVES: " + juce::String(juce::roundToInt(ir2BassSlider.getValue() * 100.0)) + "%";
        else if (ir2MiddleSlider.isMouseOverOrDragging())
            rIr2 = juce::String::fromUTF8("MÉDIOS: ") + juce::String(juce::roundToInt(ir2MiddleSlider.getValue() * 100.0)) + "%";
        else if (ir2TrebleSlider.isMouseOverOrDragging())
            rIr2 = "AGUDOS: " + juce::String(juce::roundToInt(ir2TrebleSlider.getValue() * 100.0)) + "%";
    }
    const bool ir2Changed = (rIr2 != lastReadoutIr2);
    if (ir2Changed)
        lastReadoutIr2 = rIr2;

    juce::String rOd1;
    if (od1LevelSlider.isMouseOverOrDragging())
        rOd1 = "VOLUME: " + juce::String(juce::roundToInt(od1LevelSlider.getValue() * 100.0)) + "%";
    else if (od1DriveSlider.isMouseOverOrDragging())
        rOd1 = juce::String::fromUTF8("DISTORÇÃO: ") + juce::String(juce::roundToInt(od1DriveSlider.getValue() * 100.0)) + "%";
    const bool od1Changed = (rOd1 != lastReadoutOd1);
    if (od1Changed)
        lastReadoutOd1 = rOd1;

    juce::String rSd1;
    if (sd1LevelSlider.isMouseOverOrDragging())
        rSd1 = "VOLUME: " + juce::String(juce::roundToInt(sd1LevelSlider.getValue() * 100.0)) + "%";
    else if (sd1ToneSlider.isMouseOverOrDragging())
        rSd1 = "TOM: " + juce::String(juce::roundToInt(sd1ToneSlider.getValue() * 100.0)) + "%";
    else if (sd1DriveSlider.isMouseOverOrDragging())
        rSd1 = juce::String::fromUTF8("DISTORÇÃO: ") + juce::String(juce::roundToInt(sd1DriveSlider.getValue() * 100.0)) + "%";
    const bool sd1Changed = (rSd1 != lastReadoutSd1);
    if (sd1Changed)
        lastReadoutSd1 = rSd1;

    juce::String rSd1w;
    if (sd1wLevelSlider.isMouseOverOrDragging())
        rSd1w = "VOLUME: " + juce::String(juce::roundToInt(sd1wLevelSlider.getValue() * 100.0)) + "%";
    else if (sd1wToneSlider.isMouseOverOrDragging())
        rSd1w = "TOM: " + juce::String(juce::roundToInt(sd1wToneSlider.getValue() * 100.0)) + "%";
    else if (sd1wDriveSlider.isMouseOverOrDragging())
        rSd1w = juce::String::fromUTF8("DISTORÇÃO: ") + juce::String(juce::roundToInt(sd1wDriveSlider.getValue() * 100.0)) + "%";
    else if (sd1wModeSwitch.isMouseOver())
        rSd1w = sd1wModeSwitch.getToggleState() ? "MODO: C (PERSONALIZADO)" : juce::String::fromUTF8("MODO: S (PADRÃO)");
    const bool sd1wChanged = (rSd1w != lastReadoutSd1w);
    if (sd1wChanged)
        lastReadoutSd1w = rSd1w;

    juce::String rIr200;
    if (ir200AmpSlider.isMouseOverOrDragging())
    {
        const int aIdx = juce::jlimit(0, 10, juce::roundToInt(ir200AmpSlider.getValue()));
        rIr200 = juce::String::formatted("AMP %02d: ", aIdx + 1) + juce::String(std::array<const char*, 11>{{
            "Limpo natural", "Roland JC-120", "Fender Twin", "VOX AC-30", "Fender Bassman",
            "X-Hi Gain", "Marshall 1959", "Bogner Uberschall", "Baixo natural", "X-Drive Bass", "Ampeg SVT"
        }}[static_cast<std::size_t>(aIdx)]);
    }
    else if (ir200CabSlider.isMouseOverOrDragging())
    {
        const int cIdx = juce::jlimit(0, 154, juce::roundToInt(ir200CabSlider.getValue()));
        rIr200 = juce::String::formatted("CAIXA %03d: ", cIdx + 1)
               + BossBD2Sim::DSP::BossIR200::getIrPresetCabName(cIdx)
               + " (" + BossBD2Sim::DSP::BossIR200::getIrPresetMicName(cIdx) + ")";
    }
    else if (ir200GainSlider.isMouseOverOrDragging())
        rIr200 = "GANHO: " + juce::String(juce::roundToInt(ir200GainSlider.getValue() * 100.0)) + "%";
    else if (ir200LevelSlider.isMouseOverOrDragging())
        rIr200 = "VOLUME: " + juce::String(juce::roundToInt(ir200LevelSlider.getValue() * 100.0)) + "%";
    else if (ir200BassSlider.isMouseOverOrDragging())
        rIr200 = "GRAVES: " + juce::String(juce::roundToInt(ir200BassSlider.getValue() * 100.0)) + "%";
    else if (ir200MiddleSlider.isMouseOverOrDragging())
        rIr200 = juce::String::fromUTF8("MÉDIOS: ") + juce::String(juce::roundToInt(ir200MiddleSlider.getValue() * 100.0)) + "%";
    else if (ir200TrebleSlider.isMouseOverOrDragging())
        rIr200 = "AGUDOS: " + juce::String(juce::roundToInt(ir200TrebleSlider.getValue() * 100.0)) + "%";
    else if (ir200AmbienceSlider.isMouseOverOrDragging())
        rIr200 = juce::String::fromUTF8("AMBIÊNCIA: ") + juce::String(juce::roundToInt(ir200AmbienceSlider.getValue() * 100.0)) + "%";
    else if (ir200IrMixSlider.isMouseOverOrDragging())
        rIr200 = "MISTURA IR A/B: " + juce::String(juce::roundToInt(ir200IrMixSlider.getValue() * 100.0)) + "%";
    const bool ir200Changed = (rIr200 != lastReadoutIr200);
    if (ir200Changed)
        lastReadoutIr200 = rIr200;

    const auto& namApvts = audioProcessor.getAPVTS();
    const auto* namEnP   = namApvts.getRawParameterValue("nam_enabled");
    const auto* namGateP = namApvts.getRawParameterValue("nam_gate_enabled");
    const auto* namEqP   = namApvts.getRawParameterValue("nam_eq_enabled");
    const bool namByp    = !((namEnP != nullptr) && (namEnP->load(std::memory_order_relaxed) >= 0.5f));
    const bool namGateOn = (namGateP != nullptr) && (namGateP->load(std::memory_order_relaxed) >= 0.5f);
    const bool namEqOn   = (namEqP != nullptr)   && (namEqP->load(std::memory_order_relaxed) >= 0.5f);
    const auto namCap    = audioProcessor.getNamModelName();
    const float namInM   = audioProcessor.getNamInputLevelLinear();
    const float namOutM  = audioProcessor.getNamOutputLevelLinear();

    juce::String rNam;
    if (namPedalInputSlider.isMouseOverOrDragging())
        rNam = "ENTRADA: " + juce::String(namPedalInputSlider.getValue(), 1) + " dB";
    else if (namPedalOutputSlider.isMouseOverOrDragging())
        rNam = juce::String::fromUTF8("SAÍDA: ") + juce::String(namPedalOutputSlider.getValue(), 1) + " dB";
    else if (namPedalBassSlider.isMouseOverOrDragging())
        rNam = "GRAVES: " + juce::String(namPedalBassSlider.getValue(), 1);
    else if (namPedalMidSlider.isMouseOverOrDragging())
        rNam = juce::String::fromUTF8("MÉDIOS: ") + juce::String(namPedalMidSlider.getValue(), 1);
    else if (namPedalTrebleSlider.isMouseOverOrDragging())
        rNam = "AGUDOS: " + juce::String(namPedalTrebleSlider.getValue(), 1);
    else if (namCap.isNotEmpty())
        rNam = "NAM: " + namCap;

    const bool namVisualChanged = (namByp != lastNamPedalBypassed || namGateOn != lastNamGateOn
                                   || namEqOn != lastNamEqOn || namCap != lastNamCaptureName
                                   || rNam != lastReadoutNam
                                   || std::abs(namInM - lastNamInMeter) > 0.02f
                                   || std::abs(namOutM - lastNamOutMeter) > 0.02f);
    if (namVisualChanged)
    {
        lastNamPedalBypassed = namByp;
        lastNamGateOn        = namGateOn;
        lastNamEqOn          = namEqOn;
        lastNamCaptureName   = namCap;
        lastNamInMeter       = namInM;
        lastNamOutMeter      = namOutM;
        lastReadoutNam       = rNam;
        styleUtilityButton(namPedalGateBtn,
                           namGateOn ? juce::Colour(0xff0d4554) : juce::Colour(0xff151c27),
                           namGateOn ? juce::Colour(0xff7ef4ff) : juce::Colour(0xff8e99aa));
        styleUtilityButton(namPedalEqBtn,
                           namEqOn ? juce::Colour(0xff0d4554) : juce::Colour(0xff151c27),
                           namEqOn ? juce::Colour(0xff7ef4ff) : juce::Colour(0xff8e99aa));
        repaint();
    }

    const bool tuStreamAnim = (!lastTu3Bypassed && lastTu3DisplayMode == 1 && tuSig && std::abs(tuCents) >= 2.5f);
    if (tuStreamAnim)
    {
        const float dir = (tuCents > 0.0f) ? 1.0f : -1.0f;
        const float spd = 0.08f + (std::min(50.0f, std::abs(tuCents)) / 50.0f) * 0.42f;
        tu3wStreamPhase = std::fmod(tu3wStreamPhase + dir * spd + 21.0f, 21.0f);
    }
    const bool tuOverlayTick = (tu3wModeOverlayFrames > 0 || tu3wPitchCalibFrames > 0);
    if (tu3wModeOverlayFrames > 0) --tu3wModeOverlayFrames;
    if (tu3wPitchCalibFrames > 0) --tu3wPitchCalibFrames;

    const bool meterActive  = (grDb > 0.02f || lastCp1GrDb > 0.02f || bc1xGrDb > 0.02f || lastBc1xGrDb > 0.02f);
    const bool tunerChanged = (tuNote != lastTu3Note || tuMidi != lastTu3MidiNote || tuSig != lastTu3HasSignal
                               || std::abs(tuCents - lastTu3Cents) > 0.5f || tuStreamAnim || tuOverlayTick);
    const bool rt2Animating = ((lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::RT2)
                                || lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
                               && !lastRt2Bypassed
                               && (std::abs(hornP - lastRt2HornPhase) > 0.002f || std::abs(drumP - lastRt2DrumPhase) > 0.002f));

    if (meterActive || tunerChanged || rt2Animating || rRt2 != lastReadoutRt2 || mo2Changed || rv6Changed || ac2Changed
        || bc1xChanged || bb1xChanged || oc2Changed || geb7Changed || ceb3Changed || ns1xChanged || ge7Changed || ir2Changed
        || od1Changed || sd1Changed || sd1wChanged || ir200Changed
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
        lastTu3MidiNote  = tuMidi;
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
        .topHighlight = juce::Colour(0xff2c3037),
        .midBody      = juce::Colour(0xff25282e),
        .bottomShadow = juce::Colour(0xff1b1d22),
        .upperTop     = juce::Colour(0xff1b1d22),
        .upperBot     = juce::Colour(0xff14161a),
        .silkscreen   = juce::Colour(0xfff4f7fb),
        .type         = PedalVisualType::TU3w
    });

    xs1ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff3896d9),
        .midBody      = juce::Colour(0xff2682c8),
        .bottomShadow = juce::Colour(0xff1d66a0),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::XS1
    });

    // Iconic Pinterest CS-3 cerulean blue
    cp1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff1685cc),
        .midBody      = juce::Colour(0xff0b74b8),
        .bottomShadow = juce::Colour(0xff085a92),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::CP1X
    });

    bp1wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffe8ebef),
        .midBody      = juce::Colour(0xffdfe3e8),
        .bottomShadow = juce::Colour(0xffc8cdd4),
        .upperTop     = juce::Colour(0xffdfe3e8),
        .upperBot     = juce::Colour(0xffd2d6dc),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::BP1w
    });

    px1ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xfff2f4f7),
        .midBody      = juce::Colour(0xffeaedf0),
        .bottomShadow = juce::Colour(0xffd2d6dc),
        .upperTop     = juce::Colour(0xffeaedf0),
        .upperBot     = juce::Colour(0xffdfe3e8),
        .silkscreen   = juce::Colour(0xff006bb6),
        .type         = PedalVisualType::PX1
    });

    // Iconic cobalt-royal blue Blues Driver with vibrant yellow ink
    bd2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff1b77d1),
        .midBody      = juce::Colour(0xff0e6ac2),
        .bottomShadow = juce::Colour(0xff095198),
        .upperTop     = juce::Colour(0xff0e6ac2),
        .upperBot     = juce::Colour(0xff0b59a6),
        .silkscreen   = juce::Colour(0xffffe426),
        .type         = PedalVisualType::BD2w
    });

    // Iconic Pinterest CE-3 / CE-2w bright turquoise cyan
    ce2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff52b7d1),
        .midBody      = juce::Colour(0xff42acc6),
        .bottomShadow = juce::Colour(0xff308ea6),
        .upperTop     = juce::Colour(0xff42acc6),
        .upperBot     = juce::Colour(0xff3598b2),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::CE2w
    });

    // Iconic Pinterest DM-2 vibrant coral-red with crisp charcoal ink
    dm2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffec5d6b),
        .midBody      = juce::Colour(0xffe34c5b),
        .bottomShadow = juce::Colour(0xffc43a48),
        .upperTop     = juce::Colour(0xffe34c5b),
        .upperBot     = juce::Colour(0xffd0404e),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::DM2w
    });

    dc2wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffc3a0f2),
        .midBody      = juce::Colour(0xffb28ce8),
        .bottomShadow = juce::Colour(0xff926cc9),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::DC2w
    });

    rt2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffe2d9c6),
        .midBody      = juce::Colour(0xffd8ceb8),
        .bottomShadow = juce::Colour(0xffbcae96),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::RT2
    });

    // Iconic Pinterest CH-1 sky-blue with flat silver faceplate
    mo2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff84b8e6),
        .midBody      = juce::Colour(0xff72a9e0),
        .bottomShadow = juce::Colour(0xff598ec4),
        .upperTop     = juce::Colour(0xffdcd9d2),
        .upperBot     = juce::Colour(0xffcfccc4),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::MO2
    });

    rv6ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff9ca3ab),
        .midBody      = juce::Colour(0xff8d949c),
        .bottomShadow = juce::Colour(0xff737a82),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::RV6
    });

    ac2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xfff0b22c),
        .midBody      = juce::Colour(0xffe6a422),
        .bottomShadow = juce::Colour(0xffc98b16),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::AC2
    });

    bc1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff22a370),
        .midBody      = juce::Colour(0xff178e5f),
        .bottomShadow = juce::Colour(0xff11704b),
        .upperTop     = juce::Colour(0xffd4d7dc),
        .upperBot     = juce::Colour(0xffc6cacf),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::BC1X
    });

    bb1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff383c44),
        .midBody      = juce::Colour(0xff2d3036),
        .bottomShadow = juce::Colour(0xff212429),
        .upperTop     = juce::Colour(0xffd4d7dc),
        .upperBot     = juce::Colour(0xffc6cacf),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::BB1X
    });

    oc2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff8a593a),
        .midBody      = juce::Colour(0xff7a4d31),
        .bottomShadow = juce::Colour(0xff603b24),
        .upperTop     = juce::Colour(0xff7a4d31),
        .upperBot     = juce::Colour(0xff6b4228),
        .silkscreen   = juce::Colour(0xfff8eee2),
        .type         = PedalVisualType::OC2
    });

    geb7ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffcfd2d6),
        .midBody      = juce::Colour(0xffc4c7cc),
        .bottomShadow = juce::Colour(0xffaaadb3),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::GEB7
    });

    ceb3ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff6f96b8),
        .midBody      = juce::Colour(0xff5e85a8),
        .bottomShadow = juce::Colour(0xff4a6c8c),
        .upperTop     = juce::Colour(0xff5e85a8),
        .upperBot     = juce::Colour(0xff527696),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::CEB3
    });

    ns1xChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xfff2f1ec),
        .midBody      = juce::Colour(0xffeae9e4),
        .bottomShadow = juce::Colour(0xffd6d5ce),
        .upperTop     = juce::Colour(0xffd4d7dc),
        .upperBot     = juce::Colour(0xffc6cacf),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::NS1X
    });

    ge7ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xffd2cfc7),
        .midBody      = juce::Colour(0xffc7c4bc),
        .bottomShadow = juce::Colour(0xffafa9a0),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::GE7
    });

    ir2ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xff68737f),
        .midBody      = juce::Colour(0xff56606b),
        .bottomShadow = juce::Colour(0xff424a54),
        .upperTop     = juce::Colour(0xff2b2d30),
        .upperBot     = juce::Colour(0xff242629),
        .silkscreen   = juce::Colour(0xffffffff),
        .type         = PedalVisualType::IR2
    });

    // Iconic vivid BOSS overdrive yellow
    od1ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xfff8d948),
        .midBody      = juce::Colour(0xfff2ce36),
        .bottomShadow = juce::Colour(0xffd4b022),
        .upperTop     = juce::Colour(0xfff2ce36),
        .upperBot     = juce::Colour(0xffe4c02b),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::OD1
    });

    sd1ChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xfff8d948),
        .midBody      = juce::Colour(0xfff2ce36),
        .bottomShadow = juce::Colour(0xffd4b022),
        .upperTop     = juce::Colour(0xfff2ce36),
        .upperBot     = juce::Colour(0xffe4c02b),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::SD1
    });

    sd1wChassisCache = renderSteppedPedalImage({
        .topHighlight = juce::Colour(0xfff8d948),
        .midBody      = juce::Colour(0xfff2ce36),
        .bottomShadow = juce::Colour(0xffd4b022),
        .upperTop     = juce::Colour(0xfff2ce36),
        .upperBot     = juce::Colour(0xffe4c02b),
        .silkscreen   = juce::Colour(0xff232528),
        .type         = PedalVisualType::SD1w
    });

    ir200ChassisCache = renderIR200ChassisImage();
    namChassisCache   = renderNamPedalChassisImage();
}

void BossBD2AudioProcessorEditor::paint(juce::Graphics& g)
{
    if (!bd2wChassisCache.isValid())
        buildChassisCaches();

    // 1. Minimalist flat-gallery studio background (#11141A — lets the vibrant Pinterest pedal cards shine)
    const float uiScale = std::max(0.5f, static_cast<float>(getWidth()) / 980.0f);
    g.fillAll(juce::Colour(0xff11141a));

    g.addTransform(juce::AffineTransform::scale(uiScale));
    constexpr int kLogicalW = 980;
    constexpr int kLogicalH = 720;

    using PR  = BossBD2Sim::PedalRoute;
    using PID = BossBD2Sim::PedalID;
    const bool isChain    = (lastRoutingMode == static_cast<int>(PR::AllChain));
    constexpr float kTopH           = 76.0f;
    constexpr float kPedalTopOffset = 66.0f;
    float pedScale                  = isChain ? boardPedalScale() : 0.74f; // changed only to paint the quick editor display
    const float singleX             = (static_cast<float>(kLogicalW) - 440.0f * pedScale) * 0.5f;
    const float singleOriginY       = 198.0f + (498.0f - 678.0f * pedScale) * 0.5f - kPedalTopOffset * pedScale;

    auto slotPedalOrigin = [&](int slotIdx) -> juce::Point<float>
    {
        const auto rect = getModularSlotRect(slotIdx);
        return {
            static_cast<float>(rect.getCentreX()) - 220.0f * pedScale,
            static_cast<float>(rect.getY()) - kPedalTopOffset * pedScale
        };
    };

    const auto& slots = lastSlotIds;

    if (pedalSelectorOpen)
    {
        g.setColour(juce::Colour(0xff0d1016));
        g.fillRect(0, static_cast<int>(kTopH), kLogicalW, kLogicalH - static_cast<int>(kTopH));
    }
    else
    {
    // 2. Minimalist Clean 2x4 Pinterest Card Gallery + Subtle Signal Flow Lines in CHAIN mode
    if (!isChain && !ampViewOpen)
    {
        // Roland Cloud BOSS Effects Pedals integrated vertical Solo stage frame (416 x 632)
        const juce::Rectangle<float> soloStageRect(282.0f, 80.0f, 416.0f, 632.0f);
        juce::ColourGradient stageGrad(juce::Colour(0xff171b24), 282.0f, 80.0f,
                                       juce::Colour(0xff0f1219), 282.0f, 712.0f, false);
        g.setGradientFill(stageGrad);
        g.fillRoundedRectangle(soloStageRect, 8.0f);
        g.setColour(juce::Colour(0xff262d3c));
        g.drawRoundedRectangle(soloStageRect, 8.0f, 1.0f);

    }
    std::function<void()> drawBoardCables; // painted after the pedals so plugs sit over their edges
    if (isChain && !ampViewOpen)
    {
        const float r0JackY = slotPedalOrigin(0).y + 348.0f * pedScale;
        const float r1JackY = slotPedalOrigin(4).y + 348.0f * pedScale;
        const float k       = std::max(0.85f, pedScale / 0.38f); // cable and plug size follow the pedal size, readable when small

        // Pedalboard case, after the photos of the BOSS BCB cases: a thick grey moulded frame
        // with a stepped lip, a cut-through carry handle, hinge tabs and feet, the bed foam from a
        // photo of the real case, jack housings moulded into the side rails, and every pedal
        // casting a shadow on the foam. Lit from the top left.
        const bool  compact    = quickEditorOpen;
        const float boardBot   = compact ? 477.0f : 720.0f;
        const juce::Rectangle<float> caseOuter(12.0f, compact ? 80.0f : 84.0f, 956.0f, (compact ? 474.0f : 710.0f) - (compact ? 80.0f : 84.0f));
        const float railTop    = compact ? 16.0f : 24.0f;
        const float railSide   = 18.0f;
        const float railBottom = compact ? 10.0f : 16.0f;
        const auto foam = caseOuter.withTrimmedTop(railTop).withTrimmedBottom(railBottom).reduced(railSide, 0.0f);
        const auto foamTex = juce::ImageCache::getFromMemory(BossBD2Sim::UI::CaseTextures::kFoamJpg,
                                                              BossBD2Sim::UI::CaseTextures::kFoamJpgSize);
        const juce::Colour floorCol(0xff0b0c0f);
        juce::ColourGradient frameGrad(juce::Colour(0xff64676d), 0.0f, caseOuter.getY(),
                                       juce::Colour(0xff3a3c40), 0.0f, caseOuter.getBottom(), false);
        auto grain = [&](const juce::Path& area, float alpha)
        {
            if (!foamTex.isValid())
                return;
            g.setTiledImageFill(foamTex, 0, 0, alpha);
            g.fillPath(area);
        };
        {
            // Floor the case stands on
            const juce::Rectangle<float> floorR(0.0f, kTopH, static_cast<float>(kLogicalW), boardBot - kTopH);
            juce::ColourGradient floorGrad(juce::Colour(0xff17191d), 490.0f, 300.0f, floorCol, 0.0f, boardBot, true);
            g.setGradientFill(floorGrad);
            g.fillRect(floorR);

            // Rubber feet and hinge tabs peeking out of the silhouette
            g.setColour(juce::Colour(0xff1a1b1e));
            for (float fx : { 150.0f, 750.0f })
                g.fillRoundedRectangle(fx, caseOuter.getBottom() - 6.0f, 80.0f, 10.0f, 3.0f);
            for (float tx : { 176.0f, 790.0f })
            {
                const juce::Rectangle<float> tab(tx, caseOuter.getY() - 5.0f, 14.0f, 10.0f);
                g.setGradientFill(frameGrad);
                g.fillRoundedRectangle(tab, 2.5f);
                g.setColour(juce::Colour(0xff17181b));
                g.fillRect(tab.getCentreX() - 2.0f, tab.getY() + 1.5f, 4.0f, 3.0f);
            }

            // Moulded frame with a stepped lip
            juce::DropShadow(juce::Colour(0xe0000000), 20, { 0, 8 }).drawForRectangle(g, caseOuter.toNearestInt());
            juce::Path outerP;
            outerP.addRoundedRectangle(caseOuter, 18.0f);
            g.setGradientFill(frameGrad);
            g.fillPath(outerP);
            grain(outerP, 0.16f);
            g.setColour(juce::Colour(0x55ffffff));
            g.drawRoundedRectangle(caseOuter.reduced(1.0f), 17.0f, 1.2f);
            g.setColour(juce::Colour(0xa0000000));
            g.drawRoundedRectangle(caseOuter, 18.0f, 1.0f);
            const auto step = caseOuter.reduced(6.0f);
            g.setColour(juce::Colour(0x60000000));
            g.drawRoundedRectangle(step.translated(0.0f, 1.0f), 14.0f, 1.4f);
            g.setColour(juce::Colour(0x30ffffff));
            g.drawRoundedRectangle(step, 14.0f, 1.0f);

            // Foam bed, sunk below the lip
            juce::Path foamP;
            foamP.addRoundedRectangle(foam, 10.0f);
            g.setColour(juce::Colour(0xff222326));
            g.fillPath(foamP);
            grain(foamP, 1.0f);
            {
                juce::Graphics::ScopedSaveState clipFoam(g);
                g.reduceClipRegion(foamP);
                juce::ColourGradient topSh(juce::Colour(0xc0000000), 0.0f, foam.getY(), juce::Colours::transparentBlack, 0.0f, foam.getY() + 22.0f, false);
                g.setGradientFill(topSh);
                g.fillRect(foam.withHeight(22.0f));
                juce::ColourGradient lSh(juce::Colour(0xa0000000), foam.getX(), 0.0f, juce::Colours::transparentBlack, foam.getX() + 14.0f, 0.0f, false);
                g.setGradientFill(lSh);
                g.fillRect(foam.withWidth(14.0f));
                juce::ColourGradient rSh(juce::Colour(0x70000000), foam.getRight(), 0.0f, juce::Colours::transparentBlack, foam.getRight() - 10.0f, 0.0f, false);
                g.setGradientFill(rSh);
                g.fillRect(foam.withLeft(foam.getRight() - 10.0f));

                // Pedal-placement marks pressed into the foam
                g.setColour(juce::Colour(0x38000000));
                for (float my = foam.getY() + 40.0f; my < foam.getBottom() - 16.0f; my += 96.0f)
                    for (float mx = foam.getX() + 40.0f; mx < foam.getRight() - 16.0f; mx += 98.0f)
                    {
                        g.fillRect(mx, my, 16.0f, 1.3f);
                        g.fillRect(mx, my, 1.3f, 11.0f);
                    }
            }

            // Carry handle: the frame loops into the foam at the top centre, cut through.
            const float hx = 490.0f;
            const float bulgeH = compact ? 13.0f : 20.0f;
            const juce::Rectangle<float> handle(hx - 120.0f, caseOuter.getY() + 4.0f, 240.0f, foam.getY() + bulgeH - caseOuter.getY() - 4.0f);
            juce::DropShadow(juce::Colour(0xb0000000), 10, { 0, 4 }).drawForRectangle(g, handle.withTrimmedTop(railTop).toNearestInt());
            juce::Path handleP;
            handleP.addRoundedRectangle(handle, 14.0f);
            g.setGradientFill(frameGrad);
            g.fillPath(handleP);
            grain(handleP, 0.16f);
            g.setColour(juce::Colour(0x40ffffff));
            g.drawRoundedRectangle(handle.reduced(1.0f), 13.0f, 1.0f);
            g.setColour(juce::Colour(0x80000000));
            g.drawLine(handle.getX() + 12.0f, handle.getBottom() - 0.5f, handle.getRight() - 12.0f, handle.getBottom() - 0.5f, 1.2f);
            const float holeH = compact ? 9.0f : 14.0f;
            const juce::Rectangle<float> hole(hx - 70.0f, handle.getBottom() - holeH - (compact ? 6.0f : 9.0f), 140.0f, holeH);
            g.setColour(floorCol);
            g.fillRoundedRectangle(hole, holeH * 0.5f);
            juce::ColourGradient holeSh(juce::Colour(0xff000000), 0.0f, hole.getY(), juce::Colours::transparentBlack, 0.0f, hole.getY() + holeH * 0.6f, false);
            g.setGradientFill(holeSh);
            g.fillRoundedRectangle(hole, holeH * 0.5f);
            g.setColour(juce::Colour(0x38ffffff));
            g.drawLine(hole.getX() + 6.0f, hole.getBottom() + 1.0f, hole.getRight() - 6.0f, hole.getBottom() + 1.0f, 1.0f);
            g.setColour(juce::Colour(0xff26282b));
            for (float dx : { -96.0f, 96.0f })
                g.fillEllipse(hx + dx - 2.0f, hole.getCentreY() - 2.0f, 4.0f, 4.0f);

            // Every pedal on the board casts a soft shadow on the foam.
            for (int sIdx = 0; sIdx < BossBD2Sim::kNumModularSlots; ++sIdx)
            {
                if (slots[static_cast<std::size_t>(sIdx)] == PID::Empty)
                    continue;
                const auto r = getModularSlotRect(sIdx).reduced(juce::roundToInt(4.0f * k), 0)
                                   .translated(juce::roundToInt(6.0f * k), juce::roundToInt(9.0f * k));
                juce::DropShadow(juce::Colour(0xd0000000), juce::roundToInt(22.0f * k), {}).drawForRectangle(g, r);
                juce::DropShadow(juce::Colour(0x90000000), juce::roundToInt(6.0f * k), {}).drawForRectangle(g, r.reduced(2));
                g.setColour(juce::Colour(0x90000000));
                g.fillRoundedRectangle(r.toFloat(), 6.0f);
            }
        }

        // Jack housing moulded into a side rail, as on the BCB cases in Junior's photos: a raised
        // block of the case plastic with a recessed black plate, nickel jacks with a hex nut and a
        // knurled ring, domed black screws and white print with a bracket line. ENTRADA/RETORNO on
        // the left, ENVIO/SAÍDA on the right. Returns the socket centre.
        const float foamL = foam.getX(), foamR = foam.getRight();
        auto drawJackPlate = [&g, frameGrad, foamL, foamR](bool leftSide, float cy, const char* label, bool lit) -> juce::Point<float>
        {
            const float hw = 62.0f, hh = 72.0f;
            const juce::Rectangle<float> housing(leftSide ? foamL - 14.0f : foamR - hw + 14.0f, cy - hh * 0.5f, hw, hh);
            // Moulded block: soft shadow on the foam, rounded corners only on the foam side.
            juce::Path block;
            block.addRoundedRectangle(housing.getX(), housing.getY(), housing.getWidth(), housing.getHeight(), 10.0f, 10.0f,
                                      !leftSide, leftSide, !leftSide, leftSide);
            g.setColour(juce::Colour(0xa0000000));
            g.fillPath(block, juce::AffineTransform::translation(leftSide ? 4.0f : -4.0f, 6.0f));
            g.setColour(juce::Colour(0x60000000));
            g.fillPath(block, juce::AffineTransform::translation(leftSide ? 2.0f : -2.0f, 3.0f));
            g.setGradientFill(frameGrad);
            g.fillPath(block);
            juce::ColourGradient bevel(juce::Colour(0x38ffffff), 0.0f, housing.getY(), juce::Colour(0x00ffffff), 0.0f, housing.getY() + 12.0f, false);
            g.setGradientFill(bevel);
            g.fillPath(block);
            g.setColour(juce::Colour(0x70000000));
            g.strokePath(block, juce::PathStrokeType(1.0f));

            // Recessed plate with an inner shadow along its top edge.
            const auto plate = housing.reduced(8.0f, 7.0f).translated(leftSide ? 4.0f : -4.0f, 0.0f);
            g.setColour(juce::Colour(0x50ffffff));
            g.drawRoundedRectangle(plate.expanded(1.0f).translated(0.0f, 0.8f), 5.0f, 1.0f);
            juce::ColourGradient plateGrad(juce::Colour(0xff1c1d20), 0.0f, plate.getY(), juce::Colour(0xff0a0a0b), 0.0f, plate.getBottom(), false);
            g.setGradientFill(plateGrad);
            g.fillRoundedRectangle(plate, 4.0f);
            juce::ColourGradient inner(juce::Colour(0xb0000000), 0.0f, plate.getY(), juce::Colour(0x00000000), 0.0f, plate.getY() + 6.0f, false);
            g.setGradientFill(inner);
            g.fillRoundedRectangle(plate, 4.0f);

            // Domed black screws in two corners.
            for (auto sp : { plate.getTopLeft() + juce::Point<float>(6.0f, 6.0f), plate.getBottomLeft() + juce::Point<float>(6.0f, -6.0f) })
            {
                juce::ColourGradient dome(juce::Colour(0xff5a5d63), sp.x - 1.2f, sp.y - 1.4f, juce::Colour(0xff050505), sp.x + 2.0f, sp.y + 2.2f, true);
                g.setGradientFill(dome);
                g.fillEllipse(sp.x - 3.0f, sp.y - 3.0f, 6.0f, 6.0f);
                g.setColour(juce::Colour(0x90ffffff));
                g.fillEllipse(sp.x - 1.6f, sp.y - 1.9f, 1.5f, 1.1f);
            }

            // White print with a bracket line under it.
            const juce::Rectangle<float> textR(plate.getX() + 4.0f, plate.getY() + 4.0f, plate.getWidth() - 8.0f, 9.0f);
            g.setColour(lit ? juce::Colour(0xffffb347) : juce::Colour(0xffe9ecef));
            g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 7.6f, juce::Font::bold)).withExtraKerningFactor(0.06f));
            g.drawFittedText(juce::String::fromUTF8(label), textR.toNearestInt(), juce::Justification::centred, 1, 0.7f);
            {
                const float by = textR.getBottom() + 2.5f, bx0 = plate.getX() + 13.0f, bx1 = plate.getRight() - 13.0f;
                juce::Path br;
                br.startNewSubPath(bx0, by + 3.0f);
                br.lineTo(bx0, by);
                br.lineTo(bx1, by);
                br.lineTo(bx1, by + 3.0f);
                g.setColour((lit ? juce::Colour(0xffffb347) : juce::Colour(0xffe9ecef)).withAlpha(0.75f));
                g.strokePath(br, juce::PathStrokeType(0.8f));
            }

            // Nickel jack: knurled outer ring, hex nut, bushing and the dark socket.
            const juce::Point<float> jack(plate.getCentreX(), plate.getCentreY() + 7.0f);
            g.setColour(juce::Colour(0x90000000));
            g.fillEllipse(jack.x - 11.0f, jack.y - 9.5f, 22.0f, 22.0f);
            juce::ColourGradient ring(juce::Colour(0xffd9dce1), jack.x - 8.0f, jack.y - 9.0f, juce::Colour(0xff4b4f56), jack.x + 8.0f, jack.y + 9.0f, false);
            g.setGradientFill(ring);
            g.fillEllipse(jack.x - 10.0f, jack.y - 10.0f, 20.0f, 20.0f);
            g.setColour(juce::Colour(0x80202226));
            for (int t = 0; t < 36; ++t)
            {
                const float a = juce::MathConstants<float>::twoPi * static_cast<float>(t) / 36.0f;
                g.drawLine(jack.x + std::cos(a) * 8.2f, jack.y + std::sin(a) * 8.2f, jack.x + std::cos(a) * 10.0f, jack.y + std::sin(a) * 10.0f, 0.6f);
            }
            juce::Path hex;
            for (int t = 0; t < 6; ++t)
            {
                const float a = juce::MathConstants<float>::pi / 6.0f + juce::MathConstants<float>::twoPi * static_cast<float>(t) / 6.0f;
                const juce::Point<float> v(jack.x + std::cos(a) * 7.6f, jack.y + std::sin(a) * 7.6f);
                if (t == 0) hex.startNewSubPath(v); else hex.lineTo(v);
            }
            hex.closeSubPath();
            juce::ColourGradient nut(juce::Colour(0xfff6f7f9), jack.x - 5.0f, jack.y - 6.0f, juce::Colour(0xff7b8089), jack.x + 5.0f, jack.y + 6.0f, false);
            nut.addColour(0.5, juce::Colour(0xffc3c7ce));
            g.setGradientFill(nut);
            g.fillPath(hex);
            g.setColour(juce::Colour(0xff3c3f45));
            g.strokePath(hex, juce::PathStrokeType(0.6f));
            juce::ColourGradient bush(juce::Colour(0xff6c7078), jack.x - 3.0f, jack.y - 3.0f, juce::Colour(0xffe3e6ea), jack.x + 3.0f, jack.y + 4.0f, false);
            g.setGradientFill(bush);
            g.fillEllipse(jack.x - 5.0f, jack.y - 5.0f, 10.0f, 10.0f);
            juce::ColourGradient hole(juce::Colour(0xff000000), jack.x, jack.y, juce::Colour(0xff26282c), jack.x + 3.6f, jack.y, true);
            g.setGradientFill(hole);
            g.fillEllipse(jack.x - 3.6f, jack.y - 3.6f, 7.2f, 7.2f);
            return jack;
        };

        // Patch cables with BOSS-style "pancake" right-angle plugs, as in the photos: a flat
        // polished teardrop with two screws, the cable leaving from its tail through a black
        // strain relief. On a pedal's side jack the tail points down so the cable loops under to
        // the next pedal; on a case jack (facing up) the plug sits on the socket, tail toward the pedal.
        const float plugR = 7.2f * k;
        auto drawPancake = [&g, plugR](juce::Point<float> centre, juce::Point<float> dir)
        {
            // BOSS right-angle plug seen from above, as in Junior's photo: a flat nickel pill over
            // the socket with an oval badge, a short metal collar and a black ridged boot. x runs
            // along dir (toward the cable), the socket at x = 0.
            const float R  = plugR;
            const auto  xf = juce::AffineTransform::rotation(std::atan2(dir.y, dir.x)).translated(centre);
            const float hw = 0.86f * R;
            juce::Path head;
            head.addRoundedRectangle(-0.95f * R, -hw, 2.55f * R, 2.0f * hw, hw);

            juce::Path boot;
            boot.startNewSubPath(1.85f * R, -0.46f * R);
            boot.lineTo(2.75f * R, -0.34f * R);
            boot.quadraticTo(2.85f * R, 0.0f, 2.75f * R, 0.34f * R);
            boot.lineTo(1.85f * R, 0.46f * R);
            boot.closeSubPath();
            juce::Path collar;
            collar.addRoundedRectangle(1.45f * R, -0.52f * R, 0.5f * R, 1.04f * R, 0.12f * R);

            // Shadow on whatever it rests on
            juce::Path all(head);
            all.addPath(collar);
            all.addPath(boot);
            g.setColour(juce::Colour(0x70000000));
            g.fillPath(all, xf.translated(1.4f, 2.6f));
            g.setColour(juce::Colour(0x40000000));
            g.fillPath(all, xf.translated(0.6f, 1.2f));

            // Black boot with ridges
            g.setColour(juce::Colour(0xff121315));
            g.fillPath(boot, xf);
            g.setColour(juce::Colour(0x38ffffff));
            for (float rx : { 2.05f, 2.25f, 2.45f })
            {
                const auto p0 = juce::Point<float>(rx * R, -0.38f * R).transformedBy(xf);
                const auto p1 = juce::Point<float>(rx * R,  0.38f * R).transformedBy(xf);
                g.drawLine(p0.x, p0.y, p1.x, p1.y, 0.6f);
            }
            // Darker nickel collar
            juce::ColourGradient col(juce::Colour(0xffc9cdd3), centre.x - R, centre.y - R, juce::Colour(0xff5d626a), centre.x + R, centre.y + R, false);
            g.setGradientFill(col);
            g.fillPath(collar, xf);

            // Satin nickel pill, lit from the top left, with a bevelled edge
            juce::ColourGradient metal(juce::Colour(0xfff3f5f7), centre.x - 1.2f * R, centre.y - 1.2f * R,
                                       juce::Colour(0xff737880), centre.x + 1.4f * R, centre.y + 1.6f * R, false);
            metal.addColour(0.35, juce::Colour(0xffdde0e4));
            metal.addColour(0.7, juce::Colour(0xffa3a8b0));
            g.setGradientFill(metal);
            g.fillPath(head, xf);
            juce::Path face;
            face.addRoundedRectangle(-0.78f * R, -hw + 0.17f * R, 2.21f * R, 2.0f * hw - 0.34f * R, hw - 0.17f * R);
            juce::ColourGradient faceGrad(juce::Colour(0xffe6e9ec), centre.x - R, centre.y - R, juce::Colour(0xff8f949c), centre.x + R, centre.y + R, false);
            g.setGradientFill(faceGrad);
            g.fillPath(face, xf);
            g.setColour(juce::Colour(0x80ffffff));
            g.strokePath(face, juce::PathStrokeType(0.5f), xf);
            g.setColour(juce::Colour(0xff3d4147));
            g.strokePath(head, juce::PathStrokeType(0.8f), xf);

            // Oval badge with a chrome rim and a dark inlay
            juce::Path rim, inlay;
            rim.addEllipse(-0.25f * R, -0.42f * R, 1.1f * R, 0.84f * R);
            inlay.addEllipse(-0.14f * R, -0.31f * R, 0.88f * R, 0.62f * R);
            g.setColour(juce::Colour(0xff6c7179));
            g.fillPath(rim, xf);
            g.setColour(juce::Colour(0xff1f2226));
            g.fillPath(inlay, xf);
            g.setColour(juce::Colour(0x70ffffff));
            g.strokePath(rim, juce::PathStrokeType(0.45f), xf.translated(-0.3f, -0.4f));
            // Small highlight on the pill
            g.setColour(juce::Colour(0x60ffffff));
            const auto hl = juce::Point<float>(-0.55f * R, -0.45f * R).transformedBy(xf);
            g.fillEllipse(hl.x - 0.3f * R, hl.y - 0.2f * R, 0.6f * R, 0.4f * R);
            return centre + dir * (2.8f * R);
        };

        // a/b: socket positions; aOnPanel/bOnPanel: case jack (plug from above) or pedal side jack.
        auto drawCable = [&g, k, plugR, drawPancake](juce::Point<float> a, bool aOnPanel,
                                                     juce::Point<float> b, bool bOnPanel, bool lit)
        {
            const juce::Point<float> down(0.0f, 1.0f);
            const auto ca   = aOnPanel ? a : a + juce::Point<float>(plugR * 0.75f, 0.0f);
            const auto cb   = bOnPanel ? b : b - juce::Point<float>(plugR * 0.75f, 0.0f);
            const auto dirA = aOnPanel ? juce::Point<float>(1.0f, 0.0f) : down;
            const auto dirB = bOnPanel ? juce::Point<float>(-1.0f, 0.0f) : down;
            const auto ta   = ca + dirA * (2.8f * plugR);
            const auto tb   = cb + dirB * (2.8f * plugR);
            const float L   = 10.0f * k + ta.getDistanceFrom(tb) * 0.35f;

            juce::Path cable;
            cable.startNewSubPath(ta);
            cable.cubicTo(ta + dirA * L, tb + dirB * L, tb);
            g.setColour(juce::Colour(0x40000000));
            g.strokePath(cable, juce::PathStrokeType(6.0f * k), juce::AffineTransform::translation(2.0f * k, 4.0f * k));
            g.setColour(juce::Colour(0x70000000));
            g.strokePath(cable, juce::PathStrokeType(3.6f * k), juce::AffineTransform::translation(1.0f * k, 2.5f * k));
            g.setColour(juce::Colour(0xff0e0f11));
            g.strokePath(cable, juce::PathStrokeType(3.4f * k, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(lit ? juce::Colour(0x70ffb347) : juce::Colour(0x48ffffff));
            g.strokePath(cable, juce::PathStrokeType(0.8f * k), juce::AffineTransform::translation(-0.6f * k, -0.9f * k));

            drawPancake(ca, dirA);
            drawPancake(cb, dirB);
        };

        drawBoardCables = [=, &g]() mutable
        {
            auto outJack = [&](int s) { return juce::Point<float>(slotPedalOrigin(s).x + 428.0f * pedScale, s < 4 ? r0JackY : r1JackY); };
            auto inJack  = [&](int s) { return juce::Point<float>(slotPedalOrigin(s).x + 12.0f * pedScale,  s < 4 ? r0JackY : r1JackY); };

            const bool loop    = (lastFxLoopMode == 1);
            const bool inMuted = audioProcessor.isInputMuted();
            const auto entrada = drawJackPlate(true,  r0JackY - 6.0f, "ENTRADA", inMuted);
            const auto retorno = drawJackPlate(true,  r1JackY - 6.0f, "RETORNO", loop);
            const auto envio   = drawJackPlate(false, r0JackY - 6.0f, "ENVIO", loop);
            const auto saida   = drawJackPlate(false, r1JackY - 6.0f, "SA\xc3\x8d" "DA", false);

            // Input muted: the plug lies unplugged beside the socket, LED red, and a hint on the rail.
            {
                const juce::Point<float> led(entrada.x + 17.0f, entrada.y + 13.0f);
                const auto ledCol = inMuted ? juce::Colour(0xffff3b30) : juce::Colour(0xff33ff77);
                juce::ColourGradient glow(ledCol.withAlpha(0.6f), led.x, led.y, ledCol.withAlpha(0.0f), led.x + 7.0f, led.y, true);
                g.setGradientFill(glow);
                g.fillEllipse(led.x - 7.0f, led.y - 7.0f, 14.0f, 14.0f);
                g.setColour(juce::Colour(0xff9aa0a8));
                g.fillEllipse(led.x - 3.4f, led.y - 3.4f, 6.8f, 6.8f);
                g.setColour(ledCol);
                g.fillEllipse(led.x - 2.4f, led.y - 2.4f, 4.8f, 4.8f);
                g.setColour(juce::Colour(0xb0ffffff));
                g.fillEllipse(led.x - 1.4f, led.y - 1.6f, 1.4f, 1.0f);
            }
            if (inMuted)
            {
                drawCable(entrada + juce::Point<float>(34.0f, 36.0f), true, inJack(0), false, false);
                g.setColour(juce::Colour(0xffffb347));
                g.setFont(juce::Font(juce::FontOptions("Helvetica Neue", 9.5f, juce::Font::bold)));
                g.drawText(juce::String::fromUTF8("ENTRADA MUDA · clique no jack para ligar"),
                           juce::Rectangle<float>(caseOuter.getX() + 34.0f, caseOuter.getY() + 4.0f, 300.0f, 14.0f).toNearestInt(),
                           juce::Justification::centredLeft, false);
            }
            else
                drawCable(entrada, true, inJack(0), false, false);
            for (int s = 0; s < 3; ++s)
                drawCable(outJack(s), false, inJack(s + 1), false, false);
            for (int s = 4; s < 7; ++s)
                drawCable(outJack(s), false, inJack(s + 1), false, false);
            drawCable(outJack(7), false, saida, true, false);
            if (loop)
            {
                drawCable(outJack(3), false, envio, true, true);
                drawCable(retorno, true, inJack(4), false, true);
            }
        };
    }

    // 3. Draw active pedal(s)
    auto drawTu3wDisplay = [&](float xOffset, float y0)
    {
        const float s    = pedScale;
        const float yOff = 22.0f;

        const bool tunerActive = !lastTu3Bypassed;
        const bool highBright  = lastTu3HighBright;
        const float brightMult = highBright ? 1.35f : 1.0f;

        const bool inTune = tunerActive && lastTu3HasSignal && std::abs(lastTu3Cents) < 3.5f;
        const bool flat   = tunerActive && lastTu3HasSignal && (lastTu3Cents < -3.5f);
        const bool sharp  = tunerActive && lastTu3HasSignal && (lastTu3Cents > 3.5f);

        // Top blue triangular arrows (> on left, < on right)
        auto drawArrow = [&](float cx, float cy, bool pointRight, bool lit)
        {
            juce::Path p;
            const float w = 15.0f * s;
            const float h = 7.5f * s;
            if (pointRight)
                p.addTriangle(cx - w * 0.5f, cy - h, cx - w * 0.5f, cy + h, cx + w * 0.65f, cy);
            else
                p.addTriangle(cx + w * 0.5f, cy - h, cx + w * 0.5f, cy + h, cx - w * 0.65f, cy);

            const juce::Colour arrowCol(0xff1884ff);
            g.setColour(lit ? arrowCol.withMultipliedBrightness(brightMult) : arrowCol.withAlpha(0.18f));
            g.fillPath(p);
            if (lit && highBright)
            {
                g.setColour(arrowCol.withAlpha(0.32f));
                g.strokePath(p, juce::PathStrokeType(2.5f * s));
            }
        };
        drawArrow(xOffset + 144.0f * s, y0 + (76.0f + yOff) * s, true,  inTune || flat);
        drawArrow(xOffset + 296.0f * s, y0 + (76.0f + yOff) * s, false, inTune || sharp);

        // Curved 21-segment LED arc (centered at x=220, y=326+yOff, radius=212)
        constexpr int numSegs = 21;
        const float arcCx = xOffset + 220.0f * s;
        const float arcCy = y0 + (326.0f + yOff) * s;
        const float arcR  = 212.0f * s;

        // Map TuningMode (0..13) to its indicator LED index on the 21-segment arc
        static constexpr int kModeLedIndex[14] = {
            19, 17, 16,              // Chromatic, Chromatic b, Chromatic 2b
            13, 11, 10, 9, 8, 7, 6,  // Guitar, Guitar b..6b
            4, 2, 1, 0               // Bass, Bass b..3b
        };
        const int modeIdx = juce::jlimit(0, 13, lastTu3TuningMode);

        int centSeg = -1;
        if (tunerActive && lastTu3HasSignal)
            centSeg = juce::jlimit(0, numSegs - 1, juce::roundToInt(((lastTu3Cents + 50.0f) / 100.0f) * (numSegs - 1)));

        for (int i = 0; i < numSegs; ++i)
        {
            const float angle = -0.58f + (static_cast<float>(i) / static_cast<float>(numSegs - 1)) * 1.16f;
            const float lx    = arcCx + std::sin(angle) * arcR;
            const float ly    = arcCy - std::cos(angle) * arcR;
            const bool isCenter = (i == 10);

            bool lit = false;
            if (tunerActive)
            {
                if (tu3wModeOverlayFrames > 0)
                {
                    lit = (i == kModeLedIndex[modeIdx]);
                }
                else if (tu3wPitchCalibFrames > 0)
                {
                    lit = isCenter;
                }
                else if (lastTu3HasSignal)
                {
                    if (lastTu3DisplayMode == 1 && !inTune)
                    {
                        // STREAM mode: 3-LED flowing strobe pattern spaced every 7 segments
                        const float d = std::fmod(std::abs(static_cast<float>(i) - tu3wStreamPhase), 7.0f);
                        lit = (d < 1.15f || d > 5.85f);
                    }
                    else
                    {
                        lit = (i == centSeg);
                    }
                }
            }

            const juce::Colour baseCol = isCenter ? juce::Colour(0xff2dff6e) : juce::Colour(0xff1e8eff);
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::rotation(angle, lx, ly));

            if (lit)
            {
                g.setColour(baseCol.withAlpha(highBright ? 0.55f : 0.35f));
                g.fillRoundedRectangle(lx - 5.2f * s, ly - 8.2f * s, 10.4f * s, 16.4f * s, 2.2f * s);
                g.setColour(baseCol.withMultipliedBrightness(brightMult));
                g.fillRoundedRectangle(lx - 3.3f * s, ly - 6.0f * s, 6.6f * s, 12.0f * s, 1.4f * s);
            }
            else
            {
                g.setColour(juce::Colour(0x18ffffff));
                g.fillRoundedRectangle(lx - 3.2f * s, ly - 5.8f * s, 6.4f * s, 11.6f * s, 1.2f * s);
            }
        }

        // True 7-segment Blue LED display in center (between STREAM/CENT and MODE buttons)
        const float dispX = xOffset + 194.0f * s;
        const float dispY = y0 + (176.0f + yOff) * s;
        const float dispW = 52.0f * s;
        const float dispH = 58.0f * s;

        auto drawSevenSegChar = [&](char ch, bool showSharp)
        {
            // Bitmask: bit0=a(top), bit1=b(tr), bit2=c(br), bit3=d(bot), bit4=e(bl), bit5=f(tl), bit6=g(mid)
            uint8_t mask = 0;
            switch (ch)
            {
                case '0': mask = 0b0111111; break;
                case '1': mask = 0b0000110; break;
                case '2': mask = 0b1011011; break;
                case '3': mask = 0b1001111; break;
                case '4': mask = 0b1100110; break;
                case '5': mask = 0b1101101; break;
                case '6': mask = 0b1111101; break;
                case '7': mask = 0b0000111; break;
                case '8': mask = 0b1111111; break;
                case '9': mask = 0b1101111; break;
                case 'A': mask = 0b1110111; break;
                case 'b': mask = 0b1111100; break;
                case 'C': mask = 0b0111001; break;
                case 'd': mask = 0b1011110; break;
                case 'E': mask = 0b1111001; break;
                case 'F': mask = 0b1110001; break;
                case 'G': mask = 0b0111101; break;
                case '-': mask = 0b1000000; break;
                default:  mask = 0; break;
            }

            const float t  = 6.2f * s; // segment thickness
            const float x0 = dispX + 4.0f * s;
            const float x1 = dispX + dispW - 4.0f * s;
            const float yTop = dispY + 3.0f * s;
            const float yMid = dispY + dispH * 0.5f;
            const float yBot = dispY + dispH - 3.0f * s;
            const float skew = 2.6f * s;

            const juce::Rectangle<float> segRects[7] = {
                { x0 + t * 0.7f + skew, yTop,                 (x1 - x0) - t * 1.4f, t },             // a
                { x1 - t + skew * 0.5f, yTop + t * 0.6f,      t, (yMid - yTop) - t * 0.9f },         // b
                { x1 - t,               yMid + t * 0.3f,      t, (yBot - yMid) - t * 0.9f },         // c
                { x0 + t * 0.7f,        yBot - t,             (x1 - x0) - t * 1.4f, t },             // d
                { x0,                   yMid + t * 0.3f,      t, (yBot - yMid) - t * 0.9f },         // e
                { x0 + skew * 0.5f,     yTop + t * 0.6f,      t, (yMid - yTop) - t * 0.9f },         // f
                { x0 + t * 0.7f + skew * 0.5f, yMid - t * 0.5f, (x1 - x0) - t * 1.4f, t }            // g
            };

            const juce::Colour segBlue(0xff1e8eff);
            for (int seg = 0; seg < 7; ++seg)
            {
                const bool on = (mask & (1u << seg)) != 0;
                if (on)
                {
                    g.setColour(segBlue.withAlpha(highBright ? 0.38f : 0.24f));
                    g.fillRoundedRectangle(segRects[seg].expanded(2.2f * s), 2.5f * s);
                    g.setColour(segBlue.withMultipliedBrightness(brightMult));
                    g.fillRoundedRectangle(segRects[seg], 1.8f * s);
                }
                else
                {
                    g.setColour(juce::Colour(0x161e8eff));
                    g.fillRoundedRectangle(segRects[seg], 1.5f * s);
                }
            }

            // Sharp (#) indicator dot next to "-#"
            const juce::Rectangle<float> sharpDot(xOffset + 250.0f * s, y0 + (226.0f + yOff) * s, 6.0f * s, 6.0f * s);
            if (showSharp)
            {
                g.setColour(segBlue.withAlpha(0.35f));
                g.fillEllipse(sharpDot.expanded(2.0f * s));
                g.setColour(segBlue.withMultipliedBrightness(brightMult));
                g.fillEllipse(sharpDot);
            }
            else
            {
                g.setColour(juce::Colour(0x181e8eff));
                g.fillEllipse(sharpDot);
            }
        };

        if (!tunerActive)
        {
            drawSevenSegChar(' ', false);
            return;
        }

        if (tu3wPitchCalibFrames > 0)
        {
            // Pitch calibration: 436..445 Hz -> last digit 6..9, 0..5
            const int digit = lastTu3RefPitch % 10;
            drawSevenSegChar(static_cast<char>('0' + digit), false);
            g.setColour(juce::Colour(0xbb9cc4ff));
            g.setFont(juce::Font(juce::FontOptions(8.5f * s).withStyle("Bold")));
            g.drawText(juce::String(lastTu3RefPitch) + "Hz",
                       juce::Rectangle<float>(dispX - 10.0f * s, dispY + dispH - 2.0f * s, dispW + 20.0f * s, 11.0f * s).toNearestInt(),
                       juce::Justification::centred, false);
            return;
        }

        if (tu3wModeOverlayFrames > 0)
        {
            static constexpr char kModeChars[14] = { 'C', '1', '2', 'G', '1', '2', '3', '4', '5', '6', 'b', '1', '2', '3' };
            drawSevenSegChar(kModeChars[modeIdx], false);
            return;
        }

        if (!lastTu3HasSignal || lastTu3Note < 0)
        {
            drawSevenSegChar('-', false);
            return;
        }

        // Compute flat offset from TuningMode
        int flatOffset = 0;
        if (modeIdx == 1 || modeIdx == 2)      flatOffset = modeIdx;       // Chromatic b, 2b
        else if (modeIdx >= 4 && modeIdx <= 9) flatOffset = modeIdx - 3;   // Guitar b..6b
        else if (modeIdx >= 11)                flatOffset = modeIdx - 10;  // Bass b..3b

        if (modeIdx >= 3 && modeIdx <= 9 && lastTu3MidiNote >= 0)
        {
            // Guitar mode: find nearest standard 7-string guitar string (B1=35, E2=40, A2=45, D3=50, G3=55, B3=59, E4=64)
            const int shiftedMidi = lastTu3MidiNote + flatOffset;
            static constexpr int kGuitarMidi[7]  = { 35, 40, 45, 50, 55, 59, 64 };
            static constexpr char kGuitarStr[7]  = { '7', '6', '5', '4', '3', '2', '1' };
            int bestIdx = 0;
            int bestDist = 999;
            for (int si = 0; si < 7; ++si)
            {
                const int d = std::abs(shiftedMidi - kGuitarMidi[si]);
                if (d < bestDist) { bestDist = d; bestIdx = si; }
            }
            drawSevenSegChar(bestDist <= 4 ? kGuitarStr[bestIdx] : '-', false);
        }
        else if (modeIdx >= 10 && lastTu3MidiNote >= 0)
        {
            // Bass mode: find nearest standard 6-string bass string (B0=23, E1=28, A1=33, D2=38, G2=43, C3=48)
            const int shiftedMidi = lastTu3MidiNote + flatOffset;
            static constexpr int kBassMidi[6]  = { 23, 28, 33, 38, 43, 48 };
            static constexpr char kBassStr[6]  = { '6', '5', '4', '3', '2', '1' };
            int bestIdx = 0;
            int bestDist = 999;
            for (int si = 0; si < 6; ++si)
            {
                const int d = std::abs(shiftedMidi - kBassMidi[si]);
                if (d < bestDist) { bestDist = d; bestIdx = si; }
            }
            drawSevenSegChar(bestDist <= 4 ? kBassStr[bestIdx] : '-', false);
        }
        else
        {
            // Chromatic mode (7-segment note character + # LED)
            static constexpr char kNoteChars[12] = { 'C', 'C', 'd', 'd', 'E', 'F', 'F', 'G', 'G', 'A', 'A', 'b' };
            static constexpr bool kHasSharp[12]  = { false, true, false, true, false, false, true, false, true, false, true, false };
            const int effNote = (lastTu3Note + flatOffset) % 12;
            drawSevenSegChar(kNoteChars[effNote], kHasSharp[effNote]);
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

        const float ledCx = xOffset + ledX * pedScale;
        const float ledCy = yOffset + ledY * pedScale;
        if (isChain && !isBypassed)
        {
            juce::ColourGradient ledGlow(activeLedCol.withAlpha(0.75f), ledCx, ledCy,
                                         activeLedCol.withAlpha(0.0f), ledCx + 13.0f, ledCy, true);
            g.setGradientFill(ledGlow);
            g.fillEllipse(ledCx - 13.0f, ledCy - 13.0f, 26.0f, 26.0f);
        }
        // In the board the cards are small, so give the LED a readable minimum size.
        drawCheckLed(g, ledCx, ledCy, isBypassed, compactLed, activeLedCol, isChain ? std::max(pedScale, 0.72f) : pedScale);
        g.setColour(juce::Colours::white);
    };

    const juce::Colour rt2LedCol = lastRt2SpeedFast ? juce::Colour(0xffff3a2f) : juce::Colour(0xff2dff6e);

    auto drawPedalById = [&](PID id, float px, float py)
    {
        switch (id)
        {
            case PID::TU3W:
                drawPedalSlot(tu3wChassisCache, px, py, lastTu3Bypassed, 97.5f, 200.0f);
                drawTu3wDisplay(px, py);
                break;
            case PID::XS1:
                drawPedalSlot(xs1ChassisCache, px, py, lastXs1Bypassed, 110.0f);
                break;
            case PID::CP1X:
                drawPedalSlot(cp1xChassisCache, px, py, lastCp1Bypassed, 110.0f);
                drawCp1xGainMeter(px, py, lastCp1GrDb, lastCp1Bypassed);
                break;
            case PID::MO2:
                drawPedalSlot(mo2ChassisCache, px, py, lastMo2Bypassed, 110.0f);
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
                drawPedalSlot(rt2ChassisCache, px, py, lastRt2Bypassed, 110.0f, 220.0f, false, rt2LedCol);
                drawRt2RotorDisplay(px, py);
                break;
            case PID::DM2W:
                drawPedalSlot(dm2wChassisCache, px, py, lastDm2Bypassed, 110.0f);
                break;
            case PID::RV6:
                drawPedalSlot(rv6ChassisCache, px, py, lastRv6Bypassed, 110.0f);
                drawRv6ModeStrip(px, py);
                break;
            case PID::AC2:
                drawPedalSlot(ac2ChassisCache, px, py, lastAc2Bypassed, 110.0f);
                break;
            case PID::BC1X:
                drawPedalSlot(bc1xChassisCache, px, py, lastBc1xBypassed, 110.0f);
                drawCp1xGainMeter(px, py, lastBc1xGrDb, lastBc1xBypassed, 14, 120.0f, 14.5f);
                break;
            case PID::BB1X:
                drawPedalSlot(bb1xChassisCache, px, py, lastBb1xBypassed, 110.0f);
                break;
            case PID::OC2:
                drawPedalSlot(oc2ChassisCache, px, py, lastOc2Bypassed, 110.0f);
                break;
            case PID::GEB7:
                drawPedalSlot(geb7ChassisCache, px, py, lastGeb7Bypassed, 105.0f, 330.0f);
                break;
            case PID::CEB3:
                drawPedalSlot(ceb3ChassisCache, px, py, lastCeb3Bypassed, 110.0f);
                break;
            case PID::NS1X:
                drawPedalSlot(ns1xChassisCache, px, py, lastNs1xBypassed, 110.0f);
                drawCp1xGainMeter(px, py, std::min(lastNs1xRedDb, 60.0f) / 4.3f, lastNs1xBypassed, 11, 89.0f, 16.5f);
                break;
            case PID::GE7:
                drawPedalSlot(ge7ChassisCache, px, py, lastGe7Bypassed, 105.0f, 330.0f);
                break;
            case PID::IR2:
            {
                drawPedalSlot(ir2ChassisCache, px, py, lastIr2Bypassed, 110.0f, 220.0f, false,
                              lastIr2ChannelB ? juce::Colour(0xffff3a2f) : juce::Colour(0xff2dff6e));
                static constexpr std::array<const char*, 11> kIr2Short {{
                    "CLEAN", "TWN", "TWEED", "DIAMOND", "CRUNCH", "BRIT", "HI-GAIN", "SLDN", "BROWN", "MODDED", "RFIER"
                }};
                const float s = pedScale;
                const juce::Rectangle<float> badge(px + 305.5f * s, py + 258.0f * s, 68.0f * s, 16.0f * s);
                g.setColour(juce::Colour(0xff1d2530));
                g.fillRoundedRectangle(badge, 4.0f * s);
                g.setColour(juce::Colour(0xff6da8e8));
                g.drawRoundedRectangle(badge, 4.0f * s, 0.9f * s);
                g.setColour(juce::Colours::white);
                g.setFont(juce::Font(juce::FontOptions(std::max(7.0f, 9.2f * s)).withStyle("Bold")));
                g.drawFittedText(kIr2Short[static_cast<std::size_t>(juce::jlimit(0, 10, lastIr2Type))],
                                 badge.toNearestInt(), juce::Justification::centred, 1, 0.8f);
                break;
            }
            case PID::OD1:
                drawPedalSlot(od1ChassisCache, px, py, lastOd1Bypassed, 110.0f);
                break;
            case PID::SD1:
                drawPedalSlot(sd1ChassisCache, px, py, lastSd1Bypassed, 110.0f);
                break;
            case PID::SD1W:
                drawPedalSlot(sd1wChassisCache, px, py, lastSd1wBypassed, 110.0f);
                break;
            case PID::IR200:
            {
                drawPedalSlot(ir200ChassisCache, px, py, lastIr200Bypassed, 476.0f, 220.0f);
                static constexpr std::array<const char*, 11> kIr200Short {{
                    "CLEAN NAT", "JC-120", "TWIN REV", "VOX AC-30", "BASSMAN", "X-HI GAIN", "MARSH 1959", "UBERSCHALL", "NAT BASS", "X-DRV BASS", "AMPEG SVT"
                }};
                static constexpr std::array<const char*, 3> kAmbShort {{ "SALA", "EST\xC3\x9A" "DIO", "SAL\xC3\x83O" }};
                const auto cabAName = BossBD2Sim::DSP::BossIR200::getIrPresetCabName(lastIr200CabA);
                const auto micAName = BossBD2Sim::DSP::BossIR200::getIrPresetMicName(lastIr200CabA);
                const auto cabBName = BossBD2Sim::DSP::BossIR200::getIrPresetCabName(lastIr200CabB);
                const float s = pedScale;
                // Tiny on the board: let the text shrink with the screen instead of overlapping.
                const float fMin = s < 0.6f ? 0.45f : 1.0f;
                const juce::Rectangle<float> lcd(px + 37.0f * s, py + 121.0f * s, 230.0f * s, 76.0f * s);
                g.setColour(juce::Colour(0xff2e2660));
                g.fillRoundedRectangle(lcd, 3.0f * s);
                g.setColour(juce::Colour(0xff6758b8));
                g.drawRoundedRectangle(lcd, 3.0f * s, 0.9f * s);

                const bool eqActive = (ir200LcdPage == 1)
                    || ir200BassSlider.isMouseOverOrDragging()
                    || ir200MiddleSlider.isMouseOverOrDragging()
                    || ir200TrebleSlider.isMouseOverOrDragging();

                if (eqActive)
                {
                    // Live EQ Frequency-Response Waveform inside IR-200 LCD
                    const float bassN   = static_cast<float>(ir200BassSlider.getValue());
                    const float midN    = static_cast<float>(ir200MiddleSlider.getValue());
                    const float trebleN = static_cast<float>(ir200TrebleSlider.getValue());
                    const float bDb = (bassN   - 0.5f) * 16.0f;
                    const float mDb = (midN    - 0.5f) * 14.0f;
                    const float tDb = (trebleN - 0.5f) * 16.0f;

                    g.setColour(juce::Colour(0xff9ce2ff));
                    g.setFont(juce::Font(juce::FontOptions(std::max(7.0f * fMin, 9.5f * s)).withStyle("Bold")));
                    g.drawText("EQ  B:" + juce::String(bDb >= 0.0f ? "+" : "") + juce::String(bDb, 1)
                                   + "  M:" + juce::String(mDb >= 0.0f ? "+" : "") + juce::String(mDb, 1)
                                   + "  T:" + juce::String(tDb >= 0.0f ? "+" : "") + juce::String(tDb, 1),
                               lcd.withTrimmedBottom(lcd.getHeight() * 0.72f).reduced(6.0f * s, 2.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);

                    const auto graph = lcd.withTrimmedTop(lcd.getHeight() * 0.28f).reduced(7.0f * s, 5.0f * s);
                    const float midY = graph.getCentreY();

                    // 0 dB center baseline & frequency tick marks
                    g.setColour(juce::Colour(0x40ffffff));
                    g.fillRect(graph.getX(), midY, graph.getWidth(), 0.8f * s);
                    for (float fx : { 0.25f, 0.50f, 0.75f })
                        g.fillRect(graph.getX() + graph.getWidth() * fx, graph.getY(), 0.7f * s, graph.getHeight());

                    // Smooth 3-band EQ response curve ("ondinhas")
                    juce::Path eqPath;
                    juce::Path eqFill;
                    constexpr int kPts = 44;
                    for (int idx = 0; idx <= kPts; ++idx)
                    {
                        const float u = static_cast<float>(idx) / static_cast<float>(kPts); // 0=low, 0.5=mid, 1=high
                        const float lowResp  = (bassN   - 0.5f) * (1.0f / (1.0f + std::exp((u - 0.24f) * 11.0f)));
                        const float midResp  = (midN    - 0.5f) * std::exp(-std::pow((u - 0.50f) / 0.17f, 2.0f));
                        const float highResp = (trebleN - 0.5f) * (1.0f / (1.0f + std::exp((0.76f - u) * 11.0f)));
                        const float totalDb  = juce::jlimit(-1.0f, 1.0f, (lowResp + midResp + highResp) * 1.85f);
                        const float pxPt = graph.getX() + u * graph.getWidth();
                        const float pyPt = midY - totalDb * (graph.getHeight() * 0.44f);
                        if (idx == 0)
                        {
                            eqPath.startNewSubPath(pxPt, pyPt);
                            eqFill.startNewSubPath(pxPt, midY);
                            eqFill.lineTo(pxPt, pyPt);
                        }
                        else
                        {
                            eqPath.lineTo(pxPt, pyPt);
                            eqFill.lineTo(pxPt, pyPt);
                        }
                    }
                    eqFill.lineTo(graph.getRight(), midY);
                    eqFill.closeSubPath();

                    g.setColour(juce::Colour(0x4584d8ff));
                    g.fillPath(eqFill);
                    g.setColour(juce::Colours::white);
                    g.strokePath(eqPath, juce::PathStrokeType(std::max(1.2f * fMin, 1.8f * s),
                                                              juce::PathStrokeType::curved,
                                                              juce::PathStrokeType::rounded));
                }
                else if (ir200LcdPage == 2)
                {
                    // DUAL IR Page
                    const int mixPct = juce::roundToInt(ir200IrMixSlider.getValue() * 100.0);
                    g.setColour(juce::Colour(0xff9ce2ff));
                    g.setFont(juce::Font(juce::FontOptions(std::max(7.5f * fMin, 10.5f * s)).withStyle("Bold")));
                    g.drawText("IR DUPLO DE CAIXA",
                               lcd.withTrimmedBottom(lcd.getHeight() * 0.66f).reduced(7.0f * s, 2.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);
                    g.setColour(juce::Colours::white);
                    g.setFont(juce::Font(juce::FontOptions(std::max(7.2f * fMin, 10.5f * s)).withStyle("Bold")));
                    g.drawText("A: " + cabAName + " (" + micAName + ")",
                               lcd.withTrimmedTop(24.0f * s).withTrimmedBottom(22.0f * s).reduced(7.0f * s, 1.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);
                    g.drawText("B: " + cabBName + "   MISTURA: " + juce::String(mixPct) + "%",
                               lcd.withTrimmedTop(50.0f * s).reduced(7.0f * s, 2.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);
                }
                else if (ir200LcdPage == 3)
                {
                    // AMBIENCE Page
                    const int ambPct = juce::roundToInt(ir200AmbienceSlider.getValue() * 100.0);
                    g.setColour(juce::Colour(0xff9ce2ff));
                    g.setFont(juce::Font(juce::FontOptions(std::max(7.5f * fMin, 10.5f * s)).withStyle("Bold")));
                    g.drawText(juce::String::fromUTF8("AMBIÊNCIA"),
                               lcd.withTrimmedBottom(lcd.getHeight() * 0.66f).reduced(7.0f * s, 2.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);
                    g.setColour(juce::Colours::white);
                    g.setFont(juce::Font(juce::FontOptions(std::max(8.0f * fMin, 12.0f * s)).withStyle("Bold")));
                    g.drawText("TIPO: " + juce::String::fromUTF8(kAmbShort[static_cast<std::size_t>(lastIr200AmbType)]),
                               lcd.withTrimmedTop(24.0f * s).withTrimmedBottom(22.0f * s).reduced(7.0f * s, 1.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);
                    g.drawText("VOLUME: " + juce::String(ambPct) + "%",
                               lcd.withTrimmedTop(50.0f * s).reduced(7.0f * s, 2.0f * s).toNearestInt(),
                               juce::Justification::centredLeft, false);
                }
                else
                {
                    // Official BOSS IR-200 132x32 Play Screen (inverted [001], IR MIX, Memory Name, 3-column Amp | Cab | Ambience)
                    const auto& memories = BossBD2Sim::DSP::BossIR200::getFactoryMemories();
                    const auto& curMem   = memories[static_cast<std::size_t>(juce::jlimit(0, BossBD2Sim::DSP::BossIR200::kNumFactoryMemories - 1, ir200MemoryIndex))];
                    const bool memMatchesAmp = (curMem.ampType == lastIr200AmpType);
                    const int displayMemNum  = memMatchesAmp ? curMem.number : (lastIr200AmpType + 1);
                    const juce::String ampStr = juce::String(kIr200Short[static_cast<std::size_t>(lastIr200AmpType)]);
                    const juce::String memTitle = memMatchesAmp
                        ? juce::String(curMem.name)
                        : (ampStr + (lastIr200AmpType >= 8 ? " BASS" : " CUSTOM"));

                    const juce::Rectangle<float> memBox(lcd.getX() + 6.0f * s, lcd.getY() + 6.0f * s, 64.0f * s, 30.0f * s);
                    g.setColour(juce::Colours::white);
                    g.fillRoundedRectangle(memBox, 2.0f * s);
                    g.setColour(juce::Colour(0xff241c4a));
                    g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::max(12.0f * fMin, 20.0f * s), juce::Font::bold)));
                    g.drawText(juce::String::formatted("%03d", displayMemNum), memBox.toNearestInt(), juce::Justification::centred, false);

                    const int mixPct = juce::roundToInt(ir200IrMixSlider.getValue() * 100.0);

                    g.setColour(juce::Colours::white);
                    g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::max(7.0f * fMin, 9.2f * s), juce::Font::bold)));
                    g.drawText("MIST:" + juce::String(mixPct) + "%",
                               juce::Rectangle<float>(memBox.getRight() + 8.0f * s, lcd.getY() + 5.0f * s,
                                                      lcd.getWidth() - 82.0f * s, 12.0f * s).toNearestInt(),
                               juce::Justification::centredRight, false);

                    g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::max(7.8f * fMin, 10.8f * s), juce::Font::bold)));
                    g.drawFittedText(memTitle,
                                     juce::Rectangle<float>(memBox.getRight() + 8.0f * s, lcd.getY() + 19.0f * s,
                                                            lcd.getWidth() - 82.0f * s, 17.0f * s).toNearestInt(),
                                     juce::Justification::centredLeft, 1, 0.8f);

                    // Crisp 1px horizontal separator bar just like the real 132x32 LCD
                    g.setColour(juce::Colour(0x55ffffff));
                    g.fillRect(lcd.getX() + 5.0f * s, lcd.getY() + 40.0f * s, lcd.getWidth() - 10.0f * s, 1.0f * s);

                    if (lastReadoutIr200.isNotEmpty())
                    {
                        g.setColour(juce::Colour(0xffa8e6ff));
                        g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::max(7.5f * fMin, 10.5f * s), juce::Font::bold)));
                        g.drawFittedText(lastReadoutIr200,
                                         lcd.withTrimmedTop(44.0f * s).reduced(6.0f * s, 3.0f * s).toNearestInt(),
                                         juce::Justification::centredLeft, 1, 0.8f);
                    }
                    else
                    {
                        const int ambPct = juce::roundToInt(ir200AmbienceSlider.getValue() * 100.0);
                        const auto botRow = lcd.withTrimmedTop(43.0f * s).reduced(6.0f * s, 2.0f * s);
                        g.setColour(juce::Colours::white);
                        g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), std::max(6.8f * fMin, 8.6f * s), juce::Font::bold)));
                        g.drawFittedText(ampStr,
                                         botRow.withWidth(60.0f * s).toNearestInt(),
                                         juce::Justification::centredLeft, 1, 0.75f);
                        g.drawFittedText("+A:" + cabAName + "\n  " + micAName,
                                         botRow.withTrimmedLeft(60.0f * s).withTrimmedRight(44.0f * s).toNearestInt(),
                                         juce::Justification::centredLeft, 2, 0.72f);
                        g.drawFittedText(juce::String::fromUTF8(kAmbShort[static_cast<std::size_t>(lastIr200AmbType)])
                                             + "\n" + juce::String(ambPct),
                                         botRow.withTrimmedLeft(botRow.getWidth() - 42.0f * s).toNearestInt(),
                                         juce::Justification::centred, 2, 0.75f);
                    }
                }

                // Subtle 132x32 dot-matrix pixel scanline overlay for authentic hardware LCD texture
                if (s >= 0.45f)
                {
                    g.setColour(juce::Colour(0x1609081a));
                    const float stepY = std::max(1.8f * fMin, 2.3f * s);
                    for (float pyLine = lcd.getY() + stepY; pyLine < lcd.getBottom(); pyLine += stepY)
                        g.fillRect(lcd.getX(), pyLine, lcd.getWidth(), 0.75f);
                }
                break;
            }
            case PID::NAM:
            {
                drawPedalSlot(namChassisCache, px, py, lastNamPedalBypassed, 502.0f, 220.0f, false, juce::Colour(0xff22d3ee));
                const float s = pedScale;
                const juce::Rectangle<float> oled(px + 68.0f * s, py + 115.0f * s, 304.0f * s, 72.0f * s);
                g.setColour(juce::Colour(0xff090e18));
                g.fillRoundedRectangle(oled, 6.0f * s);
                g.setColour(juce::Colour(0x4c22d3ee));
                g.drawRoundedRectangle(oled, 6.0f * s, 1.0f * s);

                // Top OLED status bar: NEURAL AMP + IN/OUT live meters
                g.setColour(juce::Colour(0xff22d3ee));
                g.setFont(juce::Font(juce::FontOptions(std::max(6.5f, 8.4f * s)).withStyle("Bold")));
                g.drawText("AMP NEURAL",
                           oled.withTrimmedBottom(oled.getHeight() * 0.72f).reduced(8.0f * s, 2.0f * s).toNearestInt(),
                           juce::Justification::centredLeft, false);

                // Compact live IN / OUT meters in top-right of OLED
                const float meterW  = 54.0f * s;
                const float meterH  = 4.2f * s;
                const float mx      = oled.getRight() - meterW - 10.0f * s;
                const float myIn    = oled.getY() + 6.5f * s;
                const float myOut   = oled.getY() + 13.0f * s;
                const float inNorm  = juce::jlimit(0.0f, 1.0f, std::sqrt(lastNamInMeter * 2.2f));
                const float outNorm = juce::jlimit(0.0f, 1.0f, std::sqrt(lastNamOutMeter * 2.2f));
                g.setColour(juce::Colour(0xff1b2535));
                g.fillRoundedRectangle(mx, myIn, meterW, meterH, 2.0f * s);
                g.fillRoundedRectangle(mx, myOut, meterW, meterH, 2.0f * s);
                if (!lastNamPedalBypassed && inNorm > 0.01f)
                {
                    g.setColour(juce::Colour(0xff22d3ee));
                    g.fillRoundedRectangle(mx, myIn, meterW * inNorm, meterH, 2.0f * s);
                }
                if (!lastNamPedalBypassed && outNorm > 0.01f)
                {
                    g.setColour(juce::Colour(0xff34e27a));
                    g.fillRoundedRectangle(mx, myOut, meterW * outNorm, meterH, 2.0f * s);
                }

                // Active capture name (large, crisp, high-legibility OLED typography)
                const juce::String capTitle = lastNamCaptureName.isNotEmpty()
                    ? lastNamCaptureName
                    : "CARREGAR CAPTURA .NAM";
                const auto textArea = oled.withTrimmedTop(18.0f * s).withTrimmedBottom(3.0f * s).reduced(6.0f * s, 1.0f * s);
                g.setColour(lastNamCaptureName.isNotEmpty() ? juce::Colours::white : juce::Colour(0xff8fb4d4));
                g.setFont(juce::Font(juce::FontOptions(std::max(9.5f, 18.0f * s)).withStyle("Bold")));
                g.drawFittedText(capTitle, textArea.toNearestInt(), juce::Justification::centred, 2, 0.78f);
                break;
            }
            case PID::RC5:
                drawPedalSlot(getChassisCacheForPedal(id), px, py, !isPedalActive(id), 353.0f);
                BossBD2Sim::UI::drawLooperScreen(g, juce::Rectangle<float>(BossBD2Sim::UI::kLooperLcd[0], BossBD2Sim::UI::kLooperLcd[1],
                                                                           BossBD2Sim::UI::kLooperLcd[2], BossBD2Sim::UI::kLooperLcd[3]) * pedScale
                                                        + juce::Point<float>(px, py), looperScreen);
                break;
            case PID::EX4:
                drawPedalSlot(getChassisCacheForPedal(id), px, py, !isPedalActive(id), 409.0f, 218.0f);
                BossBD2Sim::UI::drawEx4Screen(g, juce::Rectangle<float>(BossBD2Sim::UI::kEx4Lcd[0], BossBD2Sim::UI::kEx4Lcd[1],
                                                                        BossBD2Sim::UI::kEx4Lcd[2], BossBD2Sim::UI::kEx4Lcd[3]) * pedScale
                                                     + juce::Point<float>(px, py), ex4Screen);
                break;
            default:
                if (BossBD2Sim::getExtraPedalSpec(id) != nullptr)
                    drawPedalSlot(getChassisCacheForPedal(id), px, py, !isPedalActive(id), 107.5f);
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
                    if (isPedalActive(id))
                    {
                        // Soft halo in the pedal's own colour so "on" reads from across the room.
                        const juce::Rectangle<float> card(orig.x + 12.0f * pedScale, orig.y + 66.0f * pedScale,
                                                          416.0f * pedScale, 678.0f * pedScale);
                        const auto* meta = BossBD2Sim::getPedalMetadata(id);
                        const juce::Colour glow = meta != nullptr ? juce::Colour(meta->accentArgb) : juce::Colour(0xffff3a2f);
                        for (int ring = 4; ring >= 1; --ring)
                        {
                            const float grow = 3.0f * static_cast<float>(ring);
                            g.setColour(glow.withAlpha(0.085f + 0.02f * static_cast<float>(4 - ring)));
                            g.fillRoundedRectangle(card.expanded(grow), 10.0f + grow);
                        }
                        g.setColour(glow.withAlpha(0.85f));
                        g.drawRoundedRectangle(card.expanded(2.5f), 11.5f, 1.6f);
                    }
                    if (quickEditorOpen && quickEditor.getPedal() == id)
                    {
                        const juce::Rectangle<float> card(orig.x + 12.0f * pedScale, orig.y + 66.0f * pedScale,
                                                          416.0f * pedScale, 678.0f * pedScale);
                        g.setColour(juce::Colours::white);
                        g.drawRoundedRectangle(card.expanded(6.0f), 14.0f, 2.4f);
                    }
                    drawPedalById(id, orig.x, orig.y);
                }
            }
        }
        else
        {
            const auto soloId = BossBD2Sim::routeIndexToPedalID(lastRoutingMode);

            // Roland Cloud BOSS Effects Pedals-inspired immersive Solo Studio Stage
            if (const auto* meta = BossBD2Sim::getPedalMetadata(soloId))
            {
                const juce::Colour accent(meta->accentArgb);
                const juce::Rectangle<float> stageRect(16.0f, kTopH + 8.0f,
                                                       static_cast<float>(kLogicalW) - 32.0f,
                                                       static_cast<float>(kLogicalH) - kTopH - 16.0f);

                // Subtle color-matched studio backdrop halo behind the solo stompbox
                juce::ColourGradient stageGlow(
                    accent.withAlpha(0.18f), stageRect.getCentreX(), stageRect.getCentreY() - 20.0f,
                    juce::Colour(0xff0d1016), stageRect.getCentreX(), stageRect.getBottom() + 80.0f,
                    true);
                g.setGradientFill(stageGlow);
                g.fillRoundedRectangle(stageRect, 14.0f);
                g.setColour(accent.withAlpha(0.26f));
                g.drawRoundedRectangle(stageRect, 14.0f, 1.2f);

            }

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
                case PID::IR2:  soloReadout = lastReadoutIr2;  soloBorder = juce::Colour(0xff8fa3b8); break;
                case PID::OD1:  soloReadout = lastReadoutOd1;  soloBorder = juce::Colour(0xffe8c635); break;
                case PID::SD1:  soloReadout = lastReadoutSd1;  soloBorder = juce::Colour(0xffeac838); break;
                case PID::SD1W:  soloReadout = lastReadoutSd1w;  soloBorder = juce::Colour(0xffebc93b); break;
                case PID::IR200: soloReadout = lastReadoutIr200; soloBorder = juce::Colour(0xff62c4ff); break;
                case PID::NAM:   soloReadout = lastReadoutNam;   soloBorder = juce::Colour(0xff22d3ee); break;
                default:
                    if (const int e = static_cast<int>(soloId) - BossBD2Sim::kFirstExtraPedalId; e >= 0 && e < BossBD2Sim::kNumExtraPedals)
                    {
                        soloReadout = extraViews[static_cast<std::size_t>(e)]->readout();
                        soloBorder  = juce::Colour(BossBD2Sim::getPedalMetadata(soloId)->accentArgb);
                    }
                    break;
            }
            drawReadoutPill(g, static_cast<float>(kLogicalW) * 0.5f, 697.0f, soloReadout, soloBorder);
        }
    }
    if (drawBoardCables)
        drawBoardCables();

    // Quick editor display: the same live drawing as the pedal's own screen, enlarged into the
    // window the editor leaves open. (The PX-1 uses its own display component instead.)
    if (const auto area = getQuickDisplayArea(); !area.isEmpty() && quickEditor.getPedal() != PID::PX1)
    {
        const auto src    = quickEditor.getDisplaySource();
        const float scale = std::min(area.getWidth() / src.getWidth(), area.getHeight() / src.getHeight());
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(area.toNearestInt());
        g.setColour(juce::Colour(0xff0b0e13));
        g.fillRect(area);
        const float savedScale = pedScale;
        pedScale = scale;
        drawPedalById(quickEditor.getPedal(),
                      area.getCentreX() - src.getCentreX() * scale,
                      area.getCentreY() - src.getCentreY() * scale);
        pedScale = savedScale;

        // IR-200 EQ page: the curve can be dragged in the editor, so mark the three bands.
        if (quickEditor.getPedal() == PID::IR200 && ir200LcdPage == 1)
        {
            const auto graph = quickEditor.artToDisplay(BossBD2Sim::UI::BoardQuickEditor::ir200EqGraphArt())
                                   + quickEditor.getPosition().toFloat();
            const float vals[3] = { static_cast<float>(ir200BassSlider.getValue()),
                                    static_cast<float>(ir200MiddleSlider.getValue()),
                                    static_cast<float>(ir200TrebleSlider.getValue()) };
            const char* names[3] = { "GRAVES", "M\xc3\x89" "DIOS", "AGUDOS" };
            for (int b = 0; b < 3; ++b)
            {
                const float u    = 0.12f + 0.38f * static_cast<float>(b);
                const float cx   = graph.getX() + u * graph.getWidth();
                const float lowR  = (vals[0] - 0.5f) * (1.0f / (1.0f + std::exp((u - 0.24f) * 11.0f)));
                const float midR  = (vals[1] - 0.5f) * std::exp(-std::pow((u - 0.50f) / 0.17f, 2.0f));
                const float highR = (vals[2] - 0.5f) * (1.0f / (1.0f + std::exp((0.76f - u) * 11.0f)));
                const float tot   = juce::jlimit(-1.0f, 1.0f, (lowR + midR + highR) * 1.85f);
                const float cy    = graph.getCentreY() - tot * graph.getHeight() * 0.44f;
                g.setColour(juce::Colour(0xff2e2660));
                g.fillEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);
                g.setColour(juce::Colour(0xff9ce2ff));
                g.drawEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, 2.0f);
                g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
                g.setColour(juce::Colour(0xb09ce2ff));
                g.drawText(juce::String::fromUTF8(names[b]), juce::Rectangle<float>(cx - 40.0f, graph.getBottom() - 11.0f, 80.0f, 12.0f),
                           juce::Justification::centred, false);
            }
        }
    }
    }

    // 4. Logic Pro-inspired Unified Top Control Bar (76 px: Row 1 = 38 px Primary Bar, Row 2 = 38 px LCD & I/O)
    {
        // Brushed dark-slate Logic Pro toolbar gradient
        juce::ColourGradient topBarGrad(
            juce::Colour(0xff2b2e35), 0.0f, 0.0f,
            juce::Colour(0xff202329), 0.0f, 38.0f, false);
        g.setGradientFill(topBarGrad);
        g.fillRect(0, 0, kLogicalW, 38);

        g.setColour(juce::Colour(0xff191c21));
        g.fillRect(0, 38, kLogicalW, 38);

        g.setColour(juce::Colour(0x18ffffff));
        g.drawHorizontalLine(0, 0.0f, static_cast<float>(kLogicalW));
        g.setColour(juce::Colour(0xff121418));
        g.drawHorizontalLine(38, 0.0f, static_cast<float>(kLogicalW));
        g.setColour(juce::Colour(0xff323842));
        g.drawHorizontalLine(75, 0.0f, static_cast<float>(kLogicalW));

        // Row 1 Left: BOARD View Tray
        const juce::Rectangle<float> viewTray(12.0f, 6.0f, 92.0f, 26.0f);
        g.setColour(juce::Colour(0xff14171c));
        g.fillRoundedRectangle(viewTray, 6.0f);
        g.setColour(juce::Colour(0xff323844));
        g.drawRoundedRectangle(viewTray, 6.0f, 1.0f);

        // Row 1 Center: Recessed Logic LCD Pedal Selector Well
        if (pedalSelectBtn.isVisible()) // only on a single pedal's screen
        {
            const juce::Rectangle<float> pedalWell(110.0f, 6.0f, 248.0f, 26.0f);
            g.setColour(juce::Colour(0xff11141a));
            g.fillRoundedRectangle(pedalWell, 6.0f);
            g.setColour(juce::Colour(0xff2e3542));
            g.drawRoundedRectangle(pedalWell, 6.0f, 1.0f);
        }

        // Row 2 Left: Recessed Logic LCD Preset Well
        const juce::Rectangle<float> presetWell(12.0f, 44.0f, 316.0f, 26.0f);
        g.setColour(juce::Colour(0xff11141a));
        g.fillRoundedRectangle(presetWell, 6.0f);
        g.setColour(juce::Colour(0xff2c3340));
        g.drawRoundedRectangle(presetWell, 6.0f, 1.0f);

        // Row 2 Center: Sleek Recessed Logic Pro IN/OUT Meter Well (x = 462..600)
        const auto meterWell = kHeaderMeterWell;
        g.setColour(juce::Colour(0xff101318));
        g.fillRoundedRectangle(meterWell, 6.0f);
        g.setColour(juce::Colour(0xff2b313d));
        g.drawRoundedRectangle(meterWell, 6.0f, 1.0f);

        auto drawHeaderMeter = [&](const char* label, float y, const BossBD2Sim::UI::MeterBallistics& meter, bool muted)
        {
            const float db   = meter.getDb();
            const float norm = meter.getBarFraction();

            g.setColour(juce::Colour(0xff7f8a9c));
            g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
            g.drawFittedText(juce::String::fromUTF8(label), 346, juce::roundToInt(y), 26, 11, juce::Justification::centredLeft, 1, 0.7f);

            const float barX = 372.0f;
            const float barW = 172.0f;
            const float barY = y + 1.0f;
            const float barH = 9.0f;
            g.setColour(juce::Colour(0xff191e26));
            g.fillRoundedRectangle(barX, barY, barW, barH, 2.0f);

            constexpr int kSegs = 28;
            const float segW    = (barW - 4.0f) / static_cast<float>(kSegs);
            const int litSegs   = juce::roundToInt(norm * static_cast<float>(kSegs));
            for (int s = 0; s < kSegs; ++s)
            {
                const bool lit = (s < litSegs);
                juce::Colour col = (s >= 25) ? juce::Colour(0xffff453a)
                                 : (s >= 19) ? juce::Colour(0xffffd60a)
                                             : juce::Colour(0xff30d158);
                g.setColour(lit ? col : col.withAlpha(0.14f));
                g.fillRoundedRectangle(barX + 2.0f + static_cast<float>(s) * segW + 0.5f,
                                       barY + 1.0f, std::max(1.4f, segW - 1.2f), barH - 2.0f, 1.0f);
            }

            const juce::String dbStr = muted ? "MUDO" : meter.isSilent() ? "-inf" : juce::String(db, 1);
            g.setColour(db > -1.0f ? juce::Colour(0xffff6961) : juce::Colour(0xff9aa6b8));
            g.setFont(juce::Font(juce::FontOptions(8.6f).withStyle("Bold")));
            g.drawText(dbStr, 548, juce::roundToInt(y), 48, 11, juce::Justification::centredRight, false);
        };
        drawHeaderMeter("ENT",  45.0f, inputMeter, audioProcessor.isInputMuted());
        drawHeaderMeter("SA\xC3\x8D", 58.0f, outputMeter, false);

        // Row 2 Right: Compact OUT Gain Pill (x = 610..722)
        const auto outPill = kHeaderOutPill;
        g.setColour(juce::Colour(0xff141820));
        g.fillRoundedRectangle(outPill, 6.0f);
        g.setColour(std::abs(lastOutputGainDb) > 0.05f ? juce::Colour(0xff2c6ef2) : juce::Colour(0xff2d3440));
        g.drawRoundedRectangle(outPill, 6.0f, 1.0f);

        const juce::String ogSign = (lastOutputGainDb > 0.05f) ? "+" : "";
        const juce::String ogStr  = juce::String::fromUTF8("SAÍDA ") + ogSign + juce::String(lastOutputGainDb, 1) + " dB";
        g.setColour(juce::Colour(0xffe6ecf5));
        g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
        g.drawText(ogStr, 642, 44, 76, 26, juce::Justification::centredLeft, false);

        // Row 2 Right: Compact Trim Pill (x = 732..876)
        const auto trimPill = kHeaderTrimPill;
        g.setColour(juce::Colour(0xff141820));
        g.fillRoundedRectangle(trimPill, 6.0f);
        g.setColour(juce::Colour(0xff2d3440));
        g.drawRoundedRectangle(trimPill, 6.0f, 1.0f);

        const juce::String sign    = (lastTrimDb > 0.05f) ? "+" : "";
        const juce::String trimStr = "ENTRADA " + sign + juce::String(lastTrimDb, 1) + " dB";
        g.setColour(juce::Colour(0xffcfd8e6));
        g.setFont(juce::Font(juce::FontOptions(9.8f).withStyle("Bold")));
        g.drawText(trimStr, 762, 44, 84, 26, juce::Justification::centred, false);

        // Row 2 Far Right: Minimal Active Slots Pill (● 4/8)
        const int activeCount = std::max(0, lastActivePedalCount);
        const juce::Rectangle<float> activeBadge(886.0f, 44.0f, 82.0f, 26.0f);
        g.setColour(juce::Colour(0xff141820));
        g.fillRoundedRectangle(activeBadge, 6.0f);
        g.setColour(activeCount > 0 ? juce::Colour(0xff2d6b4a) : juce::Colour(0xff2d3440));
        g.drawRoundedRectangle(activeBadge, 6.0f, 1.0f);

        const float dotX = activeBadge.getX() + 12.0f;
        const float dotY = activeBadge.getCentreY() - 3.5f;
        g.setColour(activeCount > 0 ? juce::Colour(0xff30d158) : juce::Colour(0xff525b68));
        g.fillEllipse(dotX, dotY, 7.0f, 7.0f);

        g.setColour(activeCount > 0 ? juce::Colour(0xffd6f7e3) : juce::Colour(0xff9aa4b2));
        g.setFont(juce::Font(juce::FontOptions(10.2f).withStyle("Bold")));
        g.setFont(juce::Font(juce::FontOptions(9.6f).withStyle("Bold")));
        g.drawText(juce::String(activeCount) + "/8 ATIVOS",
                   juce::Rectangle<int>(static_cast<int>(activeBadge.getX()) + 21, 44, 60, 26),
                   juce::Justification::centredLeft, false);
    }

}

juce::Rectangle<float> BossBD2AudioProcessorEditor::getQuickDisplayArea() const
{
    if (!quickEditorOpen || !quickEditor.isVisible() || !quickEditor.hasDisplay())
        return {};
    return (quickEditor.getDisplayArea() + quickEditor.getPosition()).toFloat();
}

void BossBD2AudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    g.addTransform(juce::AffineTransform::scale(std::max(0.5f, static_cast<float>(getWidth()) / 980.0f)));
    constexpr int kLogicalW = 980;
    constexpr int kLogicalH = 720;

    // Board view: dim the pedals that are switched off (drawn over their knobs too), so the
    // ones that are actually sounding stand out at a glance.
    const bool boardVisible = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain))
                              && !ampViewOpen && !pedalSelectorOpen && !libraryOpen;
    if (boardVisible)
    {
        const float s = boardPedalScale();
        const auto& slots = lastSlotIds;
        for (int slot = 0; slot < BossBD2Sim::kNumModularSlots; ++slot)
        {
            const auto id = slots[static_cast<std::size_t>(slot)];
            if (id == BossBD2Sim::PedalID::Empty || isPedalActive(id))
                continue;
            const auto r = getModularSlotRect(slot);
            const juce::Rectangle<float> card(static_cast<float>(r.getCentreX()) - 208.0f * s,
                                              static_cast<float>(r.getY()),
                                              416.0f * s, 678.0f * s);
            g.setColour(juce::Colour(0x9a0e1116));
            g.fillRoundedRectangle(card, 24.0f * s);
        }
    }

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
        // The showroom covers the whole board; nothing to dim. (Hover balloon below stays off:
        // the showroom shows the pedal itself.)
        const int drawerX = kLogicalW - 260;

        // Floating genie-animated hover balloon preview to the left of the Library drawer
        if (const auto* meta = isDragAndDropActive() ? nullptr : BossBD2Sim::getPedalMetadata(hoveredLibraryPedal))
        {
            const float anim  = juce::jlimit(0.05f, 1.0f, libraryBalloonAnim);
            const float ease  = 1.0f - std::pow(1.0f - anim, 3.0f);
            const float scale = 0.25f + 0.75f * ease;

            constexpr float balW = 370.0f;
            constexpr float balH = 210.0f;
            const float balX     = static_cast<float>(drawerX) - balW - 14.0f;
            const float ptrY     = juce::jlimit(104.0f, static_cast<float>(kLogicalH - 32),
                                                76.0f + static_cast<float>(hoveredLibraryCardY));
            const float balY     = juce::jlimit(84.0f, static_cast<float>(kLogicalH) - balH - 12.0f,
                                                ptrY - balH * 0.5f);
            const juce::Rectangle<float> balRect(balX, balY, balW, balH);

            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::scale(scale, scale, balRect.getRight(), ptrY));

            // Drop shadow
            g.setColour(juce::Colour(0xaa000000).withMultipliedAlpha(ease));
            g.fillRoundedRectangle(balRect.translated(0.0f, 6.0f), 12.0f);

            // Balloon body + pointer triangle pointing at hovered Library card
            juce::Path balloon;
            balloon.addRoundedRectangle(balRect, 12.0f);
            juce::Path tri;
            tri.addTriangle(balRect.getRight() - 1.0f, ptrY - 10.0f,
                            balRect.getRight() + 12.0f, ptrY,
                            balRect.getRight() - 1.0f, ptrY + 10.0f);
            balloon.addPath(tri);

            // Same dark brushed-metal panel as the tooltips and menus.
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xfa2a2e35).withMultipliedAlpha(ease), 0.0f, balRect.getY(),
                                                   juce::Colour(0xfa16181c).withMultipliedAlpha(ease), 0.0f, balRect.getBottom(), false));
            g.fillPath(balloon);
            {
                juce::Graphics::ScopedSaveState clipState(g);
                g.reduceClipRegion(balloon);
                g.setColour(juce::Colour(0x0bffffff).withMultipliedAlpha(ease));
                for (float yy = balRect.getY() + 2.0f; yy < balRect.getBottom(); yy += 3.0f)
                    g.drawHorizontalLine(juce::roundToInt(yy), balRect.getX(), balRect.getRight());
            }
            g.setColour(juce::Colour(0xff08090b).withMultipliedAlpha(ease));
            g.strokePath(balloon, juce::PathStrokeType(1.0f));
            g.setColour(juce::Colour(meta->accentArgb).withAlpha(0.75f * ease));
            g.fillRoundedRectangle(balRect.getX() + 7.0f, balRect.getY() + 14.0f, 3.0f, balRect.getHeight() - 28.0f, 1.5f);

            // Larger cropped top-faceplate photo (no rubber BOSS pad)
            const auto& img = getPedalPreviewWithKnobs(hoveredLibraryPedal);
            if (img.isValid())
            {
                const int cropY = juce::roundToInt(static_cast<float>(img.getHeight()) * 0.03f);
                const int cropH = juce::roundToInt(static_cast<float>(img.getHeight()) * 0.57f);
                const auto topFace = img.getClippedImage({ 0, cropY, img.getWidth(), cropH });
                const juce::Rectangle<float> imgBox(balX + 14.0f, balY + 14.0f, 122.0f, 182.0f);
                g.setColour(juce::Colours::white.withAlpha(ease));
                g.drawImage(topFace, imgBox, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
            }

            const int tx = juce::roundToInt(balX + 146.0f);
            const int tw = juce::roundToInt(balW - 160.0f);
            const int ty = juce::roundToInt(balY + 14.0f);
            g.setColour(juce::Colour(meta->accentArgb).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(10.8f).withStyle("Bold")));
            g.drawText(juce::String::fromUTF8 (BossBD2Sim::categoryDisplayName (meta->category)), tx, ty, tw, 15, juce::Justification::centredLeft, false);

            g.setColour(juce::Colour(0xfff4f7fc).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(15.5f).withStyle("Bold")));
            g.drawFittedText(juce::String::fromUTF8(meta->fullName), tx, ty + 16, tw, 22, juce::Justification::centredLeft, 1, 0.80f);

            g.setColour(juce::Colour(0xffc2cedd).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(12.2f)));
            g.drawFittedText(juce::String::fromUTF8(meta->chainRole), tx, ty + 44, tw, 114, juce::Justification::topLeft, 6, 0.86f);

            g.setColour(juce::Colour(0xff78879b).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText("Clique ou arraste para um slot da pedaleira", tx, ty + 166, tw, 16, juce::Justification::centredLeft, false);
        }
    }

    // Floating genie-animated hover balloon preview to the right of PedalSelector
    if (pedalSelectorOpen)
    {
        if (const auto* meta = BossBD2Sim::getPedalMetadata(hoveredSelectorPedal))
        {
            const float anim  = juce::jlimit(0.05f, 1.0f, selectorBalloonAnim);
            const float ease  = 1.0f - std::pow(1.0f - anim, 3.0f);
            const float scale = 0.25f + 0.75f * ease;

            constexpr float balW = 370.0f;
            constexpr float balH = 210.0f;
            const float balX     = 186.0f + 320.0f + 14.0f;
            const float ptrY     = juce::jlimit(76.0f, static_cast<float>(kLogicalH - 32),
                                                38.0f + static_cast<float>(hoveredSelectorCardY));
            const float balY     = juce::jlimit(50.0f, static_cast<float>(kLogicalH) - balH - 12.0f,
                                                ptrY - balH * 0.5f);
            const juce::Rectangle<float> balRect(balX, balY, balW, balH);

            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::scale(scale, scale, balRect.getX(), ptrY));

            g.setColour(juce::Colour(0xaa000000).withMultipliedAlpha(ease));
            g.fillRoundedRectangle(balRect.translated(0.0f, 6.0f), 12.0f);

            juce::Path balloon;
            balloon.addRoundedRectangle(balRect, 12.0f);
            juce::Path tri;
            tri.addTriangle(balRect.getX() + 1.0f, ptrY - 10.0f,
                            balRect.getX() - 12.0f, ptrY,
                            balRect.getX() + 1.0f, ptrY + 10.0f);
            balloon.addPath(tri);

            // Same dark brushed-metal panel as the tooltips and menus.
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xfa2a2e35).withMultipliedAlpha(ease), 0.0f, balRect.getY(),
                                                   juce::Colour(0xfa16181c).withMultipliedAlpha(ease), 0.0f, balRect.getBottom(), false));
            g.fillPath(balloon);
            {
                juce::Graphics::ScopedSaveState clipState(g);
                g.reduceClipRegion(balloon);
                g.setColour(juce::Colour(0x0bffffff).withMultipliedAlpha(ease));
                for (float yy = balRect.getY() + 2.0f; yy < balRect.getBottom(); yy += 3.0f)
                    g.drawHorizontalLine(juce::roundToInt(yy), balRect.getX(), balRect.getRight());
            }
            g.setColour(juce::Colour(0xff08090b).withMultipliedAlpha(ease));
            g.strokePath(balloon, juce::PathStrokeType(1.0f));
            g.setColour(juce::Colour(meta->accentArgb).withAlpha(0.75f * ease));
            g.fillRoundedRectangle(balRect.getX() + 7.0f, balRect.getY() + 14.0f, 3.0f, balRect.getHeight() - 28.0f, 1.5f);

            const auto& img = getPedalPreviewWithKnobs(hoveredSelectorPedal);
            if (img.isValid())
            {
                const int cropY = juce::roundToInt(static_cast<float>(img.getHeight()) * 0.03f);
                const int cropH = juce::roundToInt(static_cast<float>(img.getHeight()) * 0.57f);
                const auto topFace = img.getClippedImage({ 0, cropY, img.getWidth(), cropH });
                const juce::Rectangle<float> imgBox(balX + 14.0f, balY + 14.0f, 122.0f, 182.0f);
                g.setColour(juce::Colours::white.withAlpha(ease));
                g.drawImage(topFace, imgBox, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
            }

            const int tx = juce::roundToInt(balX + 146.0f);
            const int tw = juce::roundToInt(balW - 160.0f);
            const int ty = juce::roundToInt(balY + 14.0f);
            g.setColour(juce::Colour(meta->accentArgb).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(10.8f).withStyle("Bold")));
            g.drawText(juce::String::fromUTF8 (BossBD2Sim::categoryDisplayName (meta->category)), tx, ty, tw, 15, juce::Justification::centredLeft, false);

            g.setColour(juce::Colour(0xfff4f7fc).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(15.5f).withStyle("Bold")));
            g.drawFittedText(juce::String::fromUTF8(meta->fullName), tx, ty + 16, tw, 22, juce::Justification::centredLeft, 1, 0.80f);

            g.setColour(juce::Colour(0xffc2cedd).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(12.2f)));
            g.drawFittedText(juce::String::fromUTF8(meta->chainRole), tx, ty + 44, tw, 114, juce::Justification::topLeft, 6, 0.86f);

            g.setColour(juce::Colour(0xff78879b).withAlpha(ease));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            g.drawText("Clique para ver e editar este pedal sozinho", tx, ty + 166, tw, 16, juce::Justification::centredLeft, false);
        }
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

        const juce::String titleLine = juce::String::fromUTF8("JP \xe2\x80\x94 v") + juce::String(JucePlugin_VersionString);
#ifdef BOSS_BUILD_CODENAME
        const juce::String subLine   = juce::String::fromUTF8(BOSS_BUILD_CODENAME);
#else
        const juce::String subLine   = juce::String::fromUTF8("Katana Artist Gen 3 \xe2\x80\xa2 Pedaleira modular \xe2\x80\xa2 Loop de efeitos");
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

    // Pedal being dragged in from the library: the real pedal, at board size, under the mouse.
    if (dragGhostId != BossBD2Sim::PedalID::Empty && isDragAndDropActive())
    {
        const auto& img = getPedalPreviewWithKnobs(dragGhostId);
        if (img.isValid())
        {
            const float s  = boardPedalScale();
            const float h  = 678.0f * s;
            const float w  = h * static_cast<float>(img.getWidth()) / (static_cast<float>(img.getHeight()) * (688.0f / 764.0f));
            const juce::Rectangle<float> box(dragGhostPos.x - w * 0.5f, dragGhostPos.y - h * 0.45f, w, h);
            const int top    = juce::roundToInt(static_cast<float>(img.getHeight()) * (60.0f / 764.0f));
            const int bottom = juce::roundToInt(static_cast<float>(img.getHeight()) * (748.0f / 764.0f));
            g.setColour(juce::Colour(0x70000000));
            g.fillRoundedRectangle(box.translated(5.0f, 9.0f), 10.0f * s * 2.5f);
            g.setOpacity(0.94f);
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.drawImage(img.getClippedImage({ 0, top, img.getWidth(), bottom - top }), box, juce::RectanglePlacement::centred);
            g.setOpacity(1.0f);
        }
    }
}

void BossBD2AudioProcessorEditor::resized()
{
    constexpr int kLogicalW = 980;
    constexpr int kLogicalH = 720;
    const float uiScale     = std::max(0.5f, static_cast<float>(getWidth()) / static_cast<float>(kLogicalW));

    const bool isChain    = (lastRoutingMode == static_cast<int>(BossBD2Sim::PedalRoute::AllChain));
    const bool hasMuteBtn = BossBD2Sim::StandaloneMuteBridge::isAvailable();

    // Row 1 (0..38 px): BOARD + Pedal Selector + PRO EDIT + Utilities (AMPS moved into IR-2 / IR-200 / NAM-1 pedals)
    routeChainBtn.setBounds(14, 7, 88, 24);
    ampViewBtn.setBounds(0, 0, 0, 0);
    pedalPrevBtn.setBounds(112, 7, 22, 24);
    pedalSelectBtn.setBounds(136, 7, 196, 24);
    pedalNextBtn.setBounds(334, 7, 22, 24);
    topBypassBtn.setBounds(0, 0, 0, 0);
    namQuickBtn.setBounds(0, 0, 0, 0);
    // Retired from the bar: these now live in the AJUSTES menu (showSettingsMenu).
    proEditToggleBtn.setBounds(0, 0, 0, 0);
    px1PositionBtn.setBounds(0, 0, 0, 0);
    oversamplingBtn.setBounds(0, 0, 0, 0);
    muteLoopbackBtn.setBounds(0, 0, 0, 0);
    if (hasMuteBtn)
        updateMuteLoopbackButton(false);
    infoBtn.setBounds(718, 7, 28, 24);
    settingsBtn.setBounds(752, 7, 92, 24);
    libraryToggleBtn.setBounds(852, 7, 116, 24);

    // Row 2 (38..76 px): LCD Preset Strip + Quick CAB + Meters + OUT Gain + IN Trim + Active
    presetPrevBtn.setBounds(15, 45, 20, 24);
    presetNameBtn.setBounds(37, 45, 194, 24);
    presetNextBtn.setBounds(233, 45, 20, 24);
    presetSaveBtn.setBounds(257, 45, 44, 24);
    presetMenuBtn.setBounds(303, 45, 22, 24);
    cleanResetBtn.setBounds(0, 0, 0, 0);
    updateAvailableBtn.setBounds(kLogicalW - 216, kLogicalH - 46, 204, 22);

    ampTogglePillBtn.setBounds(0, 0, 0, 0);
    cabTogglePillBtn.setBounds(0, 0, 0, 0);
    fxLoopPillBtn.setBounds(0, 0, 0, 0);

    outputGainSlider.setBounds(615, 45, 24, 24);
    trimDownBtn.setBounds(735, 45, 24, 24);
    inputTrimSlider.setBounds(762, 45, 84, 24);
    trimUpBtn.setBounds(849, 45, 24, 24);

    navPrevPedalBtn.setBounds(216, 410, 44, 64);
    navNextPedalBtn.setBounds(720, 410, 44, 64);
    soloHeaderBar.setBounds(282, 80, 416, 102);

    ampCabPanel.setBounds(0, 76, kLogicalW, kLogicalH - 76);
    quickEditor.setBounds(16, 478, kLogicalW - 32, 234);
    if (const auto area = getQuickDisplayArea(); !area.isEmpty())
        px1QuickDisplay.setBounds(area.toNearestInt());

    // Modular 2x4 overlay slot cards, hover bars, and Library drawer
    for (int s = 0; s < BossBD2Sim::kNumModularSlots; ++s)
    {
        const auto rect = getModularSlotRect(s);
        emptySlotCards[static_cast<std::size_t>(s)]->setBounds(rect);
        slotHoverBars[static_cast<std::size_t>(s)]->setBounds(rect.getCentreX() - 48, rect.getY() - 3, 96, 22);
    }
    libraryDrawer.setBounds(0, 76, kLogicalW, kLogicalH - 76); // one showroom over the board
    pedalSelector.setBounds(110, 38, 320, 540);

    const bool showProBar = proEditOpen && !ampViewOpen && !pedalSelectorOpen;
    proEditBar.setVisible(showProBar);
    if (showProBar)
    {
        proEditBar.setBounds(176, 668, 628, 42);
        proEditStereoBtn.setBounds(92, 8, 84, 26);
        proEditSyncBtn.setBounds(182, 8, 94, 26);
        proEditSubdivBtn.setBounds(282, 8, 64, 26);
        proEditAmpBtn.setBounds(514, 8, 102, 26);
        proEditBar.toFront(false);
    }

    constexpr float kTopH           = 76.0f;
    constexpr float kPedalTopOffset = 66.0f;
    const float s                   = isChain ? boardPedalScale() : 0.74f;
    const float singleX             = (static_cast<float>(kLogicalW) - 440.0f * s) * 0.5f;
    const float singleOriginY       = 198.0f + (498.0f - 678.0f * s) * 0.5f - kPedalTopOffset * s;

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
            static_cast<float>(rect.getY()) - kPedalTopOffset * s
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
    const auto ir2Orig  = originFor(BossBD2Sim::PedalID::IR2);
    const auto od1Orig  = originFor(BossBD2Sim::PedalID::OD1);
    const auto sd1Orig  = originFor(BossBD2Sim::PedalID::SD1);
    const auto sd1wOrig  = originFor(BossBD2Sim::PedalID::SD1W);
    const auto ir200Orig = originFor(BossBD2Sim::PedalID::IR200);
    const auto namOrig   = originFor(BossBD2Sim::PedalID::NAM);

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
    const float ir2X  = ir2Orig.x,  ir2Y  = ir2Orig.y;
    const float od1X  = od1Orig.x,  od1Y  = od1Orig.y;
    const float sd1X  = sd1Orig.x,  sd1Y  = sd1Orig.y;
    const float sd1wX  = sd1wOrig.x,  sd1wY  = sd1wOrig.y;
    const float ir200X = ir200Orig.x, ir200Y = ir200Orig.y;
    const float namX   = namOrig.x,   namY   = namOrig.y;

    for (auto& view : extraViews)
    {
        const auto o = originFor(view->spec.id);
        view->setBounds(juce::roundToInt(o.x), juce::roundToInt(o.y), juce::roundToInt(440.0f * s), juce::roundToInt(764.0f * s));
    }

    // XS-1 Poly Shifter Pedal Controls (symmetric around x=220: centers 144 & 296)
    placeScaled(xs1BalanceSlider,     xs1X, xs1Y, 93.0f,  95.0f,  102.0f, 102.0f);
    placeScaled(xs1ShiftSlider,       xs1X, xs1Y, 245.0f, 95.0f,  102.0f, 102.0f);
    placeScaled(xs1SwitchModeSwitch,  xs1X, xs1Y, 128.0f, 224.0f, 32.0f, 15.0f);
    placeScaled(xs1DirectionSwitch,   xs1X, xs1Y, 272.0f, 224.0f, 48.0f, 16.0f);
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
    placeScaled(tu3wStreamBtn,        tu3X, tu3Y, 100.0f, 194.0f, 62.0f, 24.0f);
    placeScaled(tu3wModeBtn,          tu3X, tu3Y, 278.0f, 194.0f, 62.0f, 24.0f);
    placeScaled(tu3wPitchBtn,         tu3X, tu3Y, 126.0f, 240.0f, 188.0f, 22.0f);
    placeScaled(tu3wFootswitchButton, tu3X, tu3Y, 74.0f,  434.0f, 292.0f, 238.0f);

    // CP-1X Pedal Controls (symmetric margins 70.5 / 70.5 around x=220)
    placeScaled(cp1xLevelSlider,      cp1X, cp1Y,  70.5f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xAttackSlider,     cp1X, cp1Y, 147.5f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xRatioSlider,      cp1X, cp1Y, 224.5f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xCompSlider,       cp1X, cp1Y, 301.5f, 120.0f, 68.0f, 68.0f);
    placeScaled(cp1xFootswitchButton, cp1X, cp1Y,  74.0f, 434.0f, 292.0f, 238.0f);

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

    // RV-6 Digital Reverb Pedal Controls (symmetric margins 79 / 79 around x=220)
    placeScaled(rv6ELevelSlider,      rv6X, rv6Y,  79.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6ToneSlider,        rv6X, rv6Y, 151.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6TimeSlider,        rv6X, rv6Y, 223.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6ModeSlider,        rv6X, rv6Y, 295.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(rv6FootswitchButton,  rv6X, rv6Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // AC-2 Acoustic Simulator Pedal Controls (symmetric margins 79 / 79 around x=220)
    placeScaled(ac2LevelSlider,       ac2X, ac2Y,  79.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2BodySlider,        ac2X, ac2Y, 151.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2TopSlider,         ac2X, ac2Y, 223.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2ModeSlider,        ac2X, ac2Y, 295.0f, 148.0f,  66.0f,  66.0f);
    placeScaled(ac2FootswitchButton,  ac2X, ac2Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // BC-1X Bass Comp Pedal Controls (symmetric margins 70.5 / 70.5 around x=220)
    placeScaled(bc1xLevelSlider,      bc1xX, bc1xY,  70.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xReleaseSlider,    bc1xX, bc1xY, 147.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xRatioSlider,      bc1xX, bc1xY, 224.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xThresholdSlider,  bc1xX, bc1xY, 301.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bc1xFootswitchButton, bc1xX, bc1xY,  74.0f, 434.0f, 292.0f, 238.0f);

    // BB-1X Bass Driver Pedal Controls (symmetric margins 70.5 / 70.5 around x=220)
    placeScaled(bb1xBlendSlider,      bb1xX, bb1xY,  69.5f, 119.0f,  70.0f,  70.0f);
    placeScaled(bb1xLevelSlider,      bb1xX, bb1xY,  84.5f, 134.0f,  40.0f,  40.0f);
    placeScaled(bb1xLowSlider,        bb1xX, bb1xY, 147.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bb1xHighSlider,       bb1xX, bb1xY, 224.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bb1xDriveSlider,      bb1xX, bb1xY, 301.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(bb1xFootswitchButton, bb1xX, bb1xY,  74.0f, 434.0f, 292.0f, 238.0f);

    // OC-2 Octave Pedal Controls (OCT 2, OCT 1, DIRECT LEVEL)
    placeScaled(oc2Oct2Slider,        oc2X,  oc2Y,   76.0f,  98.0f,  88.0f,  88.0f);
    placeScaled(oc2Oct1Slider,        oc2X,  oc2Y,  276.0f,  98.0f,  88.0f,  88.0f);
    placeScaled(oc2DirectSlider,      oc2X,  oc2Y,  183.0f, 188.0f,  74.0f,  74.0f);
    placeScaled(oc2FootswitchButton,  oc2X,  oc2Y,   74.0f, 434.0f, 292.0f, 238.0f);

    // GEB-7 Bass Equalizer Pedal Controls (symmetric margins 84 / 84 around x=220)
    placeScaled(geb7SliderBank,       geb7X, geb7Y,  84.0f,  92.0f, 272.0f, 212.0f);
    placeScaled(geb7FootswitchButton, geb7X, geb7Y,  74.0f, 434.0f, 292.0f, 238.0f);

    // CEB-3 Bass Chorus Pedal Controls (symmetric margins 70.5 / 70.5 around x=220)
    placeScaled(ceb3ELevelSlider,     ceb3X, ceb3Y,  70.5f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3LowFilterSlider,  ceb3X, ceb3Y, 147.5f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3RateSlider,       ceb3X, ceb3Y, 224.5f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3DepthSlider,      ceb3X, ceb3Y, 301.5f, 142.0f,  68.0f,  68.0f);
    placeScaled(ceb3FootswitchButton, ceb3X, ceb3Y,  74.0f, 434.0f, 292.0f, 238.0f);

    placeScaled(ge7SliderBank,        ge7X, ge7Y,    84.0f,  92.0f, 272.0f, 212.0f);
    placeScaled(ge7FootswitchButton,  ge7X, ge7Y,    74.0f, 434.0f, 292.0f, 238.0f);

    // NS-1X Noise Suppressor Controls (symmetric margins 70.5 / 70.5 around x=220)
    placeScaled(ns1xDampSlider,       ns1xX, ns1xY,  70.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xThresholdSlider,  ns1xX, ns1xY, 147.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xDecaySlider,      ns1xX, ns1xY, 224.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xModeSlider,       ns1xX, ns1xY, 301.5f, 120.0f,  68.0f,  68.0f);
    placeScaled(ns1xKeyButton,        ns1xX, ns1xY,  74.0f, 412.0f,  64.0f,  18.0f);
    placeScaled(ns1xFootswitchButton, ns1xX, ns1xY,  74.0f, 434.0f, 292.0f, 238.0f);

    // IR-2 Amp & Cabinet Controls (symmetric margins 76.5 / 76.5 around x=220; Channel centered at 220)
    placeScaled(ir2BassSlider,        ir2X,  ir2Y,   76.5f, 149.0f,  62.0f,  62.0f);
    placeScaled(ir2AmbienceSlider,    ir2X,  ir2Y,   90.5f, 163.0f,  34.0f,  34.0f);
    placeScaled(ir2MiddleSlider,      ir2X,  ir2Y,  146.5f, 149.0f,  62.0f,  62.0f);
    placeScaled(ir2LevelSlider,       ir2X,  ir2Y,  160.5f, 163.0f,  34.0f,  34.0f);
    placeScaled(ir2TrebleSlider,      ir2X,  ir2Y,  216.5f, 149.0f,  62.0f,  62.0f);
    placeScaled(ir2GainSlider,        ir2X,  ir2Y,  230.5f, 163.0f,  34.0f,  34.0f);
    placeScaled(ir2TypeSlider,        ir2X,  ir2Y,  315.5f, 158.0f,  48.0f,  48.0f);
    placeScaled(ir2ChannelButton,     ir2X,  ir2Y,  194.0f, 412.0f,  52.0f,  16.0f);
    placeScaled(ir2FootswitchButton,  ir2X,  ir2Y,   74.0f, 434.0f, 292.0f, 238.0f);

    // OD-1 OverDrive Controls
    placeScaled(od1LevelSlider,       od1X,  od1Y,   84.0f, 119.0f,  94.0f,  94.0f);
    placeScaled(od1DriveSlider,       od1X,  od1Y,  262.0f, 119.0f,  94.0f,  94.0f);
    placeScaled(od1FootswitchButton,  od1X,  od1Y,   74.0f, 434.0f, 292.0f, 238.0f);

    // SD-1 Super OverDrive Controls
    placeScaled(sd1LevelSlider,       sd1X,  sd1Y,   84.0f, 102.0f,  94.0f,  94.0f);
    placeScaled(sd1DriveSlider,       sd1X,  sd1Y,  262.0f, 102.0f,  94.0f,  94.0f);
    placeScaled(sd1ToneSlider,        sd1X,  sd1Y,  185.0f, 182.0f,  70.0f,  70.0f);
    placeScaled(sd1FootswitchButton,  sd1X,  sd1Y,   74.0f, 434.0f, 292.0f, 238.0f);

    // SD-1W Super OverDrive Waza Craft Controls
    placeScaled(sd1wModeSwitch,       sd1wX, sd1wY, 204.0f, 104.0f,  32.0f,  15.0f);
    placeScaled(sd1wLevelSlider,      sd1wX, sd1wY,  84.0f, 102.0f,  94.0f,  94.0f);
    placeScaled(sd1wDriveSlider,      sd1wX, sd1wY, 262.0f, 102.0f,  94.0f,  94.0f);
    placeScaled(sd1wToneSlider,       sd1wX, sd1wY, 185.0f, 182.0f,  70.0f,  70.0f);
    placeScaled(sd1wFootswitchButton, sd1wX, sd1wY,  74.0f, 434.0f, 292.0f, 238.0f);

    // IR-200 Amp & Dual IR Cabinet Controls (middle row centers aligned to 64, 142, 220; MEMORY aligned to MENU/EXIT center 336)
    placeScaled(ir200IrMixSlider,     ir200X, ir200Y, 307.0f, 108.0f,  58.0f,  58.0f);
    placeScaled(ir200AmpSlider,       ir200X, ir200Y,  36.0f, 196.0f,  56.0f,  56.0f);
    placeScaled(ir200CabSlider,       ir200X, ir200Y, 114.0f, 196.0f,  56.0f,  56.0f);
    placeScaled(ir200AmbienceSlider,  ir200X, ir200Y, 192.0f, 196.0f,  56.0f,  56.0f);
    placeScaled(ir200AmbButton,       ir200X, ir200Y, 290.0f, 244.0f,  92.0f,  18.0f);
    placeScaled(ir200GainSlider,      ir200X, ir200Y,  38.0f, 286.0f,  52.0f,  52.0f);
    placeScaled(ir200LevelSlider,     ir200X, ir200Y, 116.0f, 286.0f,  52.0f,  52.0f);
    placeScaled(ir200BassSlider,      ir200X, ir200Y, 194.0f, 286.0f,  52.0f,  52.0f);
    placeScaled(ir200MiddleSlider,    ir200X, ir200Y, 272.0f, 286.0f,  52.0f,  52.0f);
    placeScaled(ir200TrebleSlider,    ir200X, ir200Y, 350.0f, 286.0f,  52.0f,  52.0f);
    placeScaled(ir200FootswitchButton,ir200X, ir200Y, 294.0f, 508.0f,  64.0f,  64.0f);
    placeScaled(ir200MenuButton,      ir200X, ir200Y, 286.0f, 184.0f,  40.0f,  28.0f);
    placeScaled(ir200ExitButton,      ir200X, ir200Y, 346.0f, 184.0f,  40.0f,  28.0f);
    placeScaled(ir200MemSwitch,       ir200X, ir200Y,  82.0f, 508.0f,  64.0f,  64.0f);

    // NAM-1 Neural Amp Modeler Dedicated Pedal Controls (symmetric around x=220)
    placeScaled(namPedalPrevBtn,          namX, namY,  72.0f, 171.0f,  40.0f,  23.0f);
    placeScaled(namPedalLoadBtn,          namX, namY, 120.0f, 171.0f, 200.0f,  23.0f);
    placeScaled(namPedalNextBtn,          namX, namY, 328.0f, 171.0f,  40.0f,  23.0f);
    placeScaled(namPedalInputSlider,      namX, namY,  92.0f, 239.0f,  78.0f,  78.0f);
    placeScaled(namPedalOutputSlider,     namX, namY, 270.0f, 239.0f,  78.0f,  78.0f);
    placeScaled(namPedalGateBtn,          namX, namY, 128.0f, 328.0f,  82.0f,  22.0f);
    placeScaled(namPedalEqBtn,            namX, namY, 230.0f, 328.0f,  82.0f,  22.0f);
    placeScaled(namPedalBassSlider,       namX, namY,  80.0f, 374.0f,  66.0f,  66.0f);
    placeScaled(namPedalMidSlider,        namX, namY, 187.0f, 374.0f,  66.0f,  66.0f);
    placeScaled(namPedalTrebleSlider,     namX, namY, 294.0f, 374.0f,  66.0f,  66.0f);
    placeScaled(namPedalFootswitchButton, namX, namY, 184.0f, 526.0f,  72.0f,  72.0f);

    audioProcessor.setLastEditorSize(getWidth(), getHeight());

    const auto uiT = juce::AffineTransform::scale(uiScale);
    juce::ResizableCornerComponent* corner = nullptr;
    for (auto* child : getChildren())
    {
        if (auto* rc = dynamic_cast<juce::ResizableCornerComponent*>(child))
            corner = rc;
        else if (child != &tooltipWindow) // the tip is placed in the editor's real pixels
            child->setTransform(uiT);
    }
    if (corner != nullptr)
        corner->toFront(false);
}

void BossBD2AudioProcessorEditor::syncSoloHeaderBar()
{
    using PR  = BossBD2Sim::PedalRoute;

    const bool isChain = (lastRoutingMode == static_cast<int>(PR::AllChain));
    if (isChain || ampViewOpen || pedalSelectorOpen)
        return;

    if (const auto* meta = BossBD2Sim::getPedalMetadata(BossBD2Sim::routeIndexToPedalID(lastRoutingMode)))
        soloHeaderBar.setPedalInfo(meta->shortName, juce::String::fromUTF8(meta->fullName));

    const auto& pm = audioProcessor.getPresetManager();
    const int idx  = pm.getCurrentCombinedIndex();
    soloHeaderBar.setPresetInfo(std::max(1, idx + 1), BossBD2Sim::ptbr::presetName(pm.getCurrentPresetName()));
    soloHeaderBar.setCompareSlot(soloCompareSlot);
    soloHeaderBar.setUndoRedoAvailability(undoHistoryIndex > 0,
                                          undoHistoryIndex >= 0 && undoHistoryIndex + 1 < static_cast<int>(undoHistory.size()));
    soloHeaderBar.setProEditActive(proEditOpen);
    soloHeaderBar.setLevels(audioProcessor.getInputLevelLinear(), audioProcessor.getOutputLevelLinear());
}

void BossBD2AudioProcessorEditor::selectCompareSlot(int slot)
{
    slot = juce::jlimit(0, 1, slot);
    if (slot == soloCompareSlot)
        return;

    auto& apvts = audioProcessor.getAPVTS();
    compareSlots[static_cast<std::size_t>(soloCompareSlot)]      = apvts.copyState();
    compareSlotValid[static_cast<std::size_t>(soloCompareSlot)]  = true;

    const int curRouting = lastRoutingMode;
    soloCompareSlot = slot;

    if (compareSlotValid[static_cast<std::size_t>(slot)])
    {
        suppressUndoCapture = true;
        apvts.replaceState(compareSlots[static_cast<std::size_t>(slot)].createCopy());
        if (auto* param = apvts.getParameter("pedalRouting"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(curRouting)));
        suppressUndoCapture = false;
        captureUndoSnapshotIfChanged(true);
    }
    else
    {
        compareSlots[static_cast<std::size_t>(slot)]     = apvts.copyState();
        compareSlotValid[static_cast<std::size_t>(slot)] = true;
    }

    syncSoloHeaderBar();
    repaint();
}

void BossBD2AudioProcessorEditor::copyCompareSlot()
{
    const int other = 1 - soloCompareSlot;
    compareSlots[static_cast<std::size_t>(other)]     = audioProcessor.getAPVTS().copyState();
    compareSlotValid[static_cast<std::size_t>(other)] = true;
    syncSoloHeaderBar();
}

void BossBD2AudioProcessorEditor::captureUndoSnapshotIfChanged(bool forceImmediate)
{
    if (suppressUndoCapture)
        return;

    auto& apvts = audioProcessor.getAPVTS();
    juce::String fp;
    fp.preallocateBytes(512);
    for (const auto& id : BossBD2Sim::Presets::PresetManager::getAllMusicalParameterIds())
    {
        if (id == "pedalRouting")
            continue;
        if (const auto* raw = apvts.getRawParameterValue(id))
            fp << juce::roundToInt(raw->load(std::memory_order_relaxed) * 1000.0f) << ';';
    }

    if (fp == lastUndoFingerprint)
    {
        undoIdleTicks = 0;
        return;
    }

    if (!forceImmediate)
    {
        ++undoIdleTicks;
        if (undoIdleTicks < 10)
            return;
    }

    undoIdleTicks = 0;
    lastUndoFingerprint = fp;

    if (undoHistoryIndex >= 0 && undoHistoryIndex + 1 < static_cast<int>(undoHistory.size()))
        undoHistory.erase(undoHistory.begin() + undoHistoryIndex + 1, undoHistory.end());

    undoHistory.push_back(apvts.copyState());
    constexpr std::size_t kMaxUndoSteps = 40;
    if (undoHistory.size() > kMaxUndoSteps)
        undoHistory.erase(undoHistory.begin());

    undoHistoryIndex = static_cast<int>(undoHistory.size()) - 1;
    syncSoloHeaderBar();
}

void BossBD2AudioProcessorEditor::performUndo()
{
    if (undoHistoryIndex <= 0 || undoHistory.empty())
        return;

    --undoHistoryIndex;
    const int curRouting = lastRoutingMode;
    auto& apvts = audioProcessor.getAPVTS();
    suppressUndoCapture = true;
    apvts.replaceState(undoHistory[static_cast<std::size_t>(undoHistoryIndex)].createCopy());
    if (auto* param = apvts.getParameter("pedalRouting"))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(curRouting)));
    suppressUndoCapture = false;

    lastUndoFingerprint.clear();
    captureUndoSnapshotIfChanged(false);
    // Keep pointer at undone entry without pushing duplicate
    lastUndoFingerprint.clear();
    for (const auto& id : BossBD2Sim::Presets::PresetManager::getAllMusicalParameterIds())
    {
        if (id == "pedalRouting") continue;
        if (const auto* raw = apvts.getRawParameterValue(id))
            lastUndoFingerprint << juce::roundToInt(raw->load(std::memory_order_relaxed) * 1000.0f) << ';';
    }
    syncSoloHeaderBar();
    repaint();
}

void BossBD2AudioProcessorEditor::performRedo()
{
    if (undoHistoryIndex < 0 || undoHistoryIndex + 1 >= static_cast<int>(undoHistory.size()))
        return;

    ++undoHistoryIndex;
    const int curRouting = lastRoutingMode;
    auto& apvts = audioProcessor.getAPVTS();
    suppressUndoCapture = true;
    apvts.replaceState(undoHistory[static_cast<std::size_t>(undoHistoryIndex)].createCopy());
    if (auto* param = apvts.getParameter("pedalRouting"))
        param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(curRouting)));
    suppressUndoCapture = false;

    lastUndoFingerprint.clear();
    for (const auto& id : BossBD2Sim::Presets::PresetManager::getAllMusicalParameterIds())
    {
        if (id == "pedalRouting") continue;
        if (const auto* raw = apvts.getRawParameterValue(id))
            lastUndoFingerprint << juce::roundToInt(raw->load(std::memory_order_relaxed) * 1000.0f) << ';';
    }
    syncSoloHeaderBar();
    repaint();
}

void BossBD2AudioProcessorEditor::openQuickEditor(BossBD2Sim::PedalID id)
{
    if (id == BossBD2Sim::PedalID::Empty)
        return;
    if (quickEditorOpen && quickEditor.getPedal() == id)
    {
        closeQuickEditor();
        return;
    }
    quickEditor.showPedal(id);
    quickEditorOpen = true;
    quickEditorSlot = audioProcessor.getPresetManager().findPedalSlot(id);
    updatePedalLayoutAndVisibility();
    resized();
    repaint();
}

void BossBD2AudioProcessorEditor::closeQuickEditor()
{
    if (!quickEditorOpen)
        return;
    quickEditorOpen = false;
    updatePedalLayoutAndVisibility();
    resized();
    repaint();
}

bool BossBD2AudioProcessorEditor::isPedalActive(BossBD2Sim::PedalID id) const
{
    const auto* meta = BossBD2Sim::getPedalMetadata(id);
    if (meta == nullptr)
        return false;
    if (const auto* p = audioProcessor.getAPVTS().getRawParameterValue(meta->bypassParamId))
    {
        const float v = p->load(std::memory_order_relaxed);
        return (id == BossBD2Sim::PedalID::NAM) ? (v >= 0.5f) : (v < 0.5f);
    }
    return false;
}

int BossBD2AudioProcessorEditor::nextSoloRouteIndex(int delta) const
{
    // Step through the pedals that are on the board, in signal order. Falls back to the
    // whole catalog when the board is empty.
    constexpr int n = BossBD2Sim::kNumRoutes;
    std::vector<int> mounted;
    for (const auto id : audioProcessor.getPresetManager().getCurrentSlots())
    {
        const int r = BossBD2Sim::pedalIdToRouteIndex(id);
        if (r >= 0 && r < n && std::find(mounted.begin(), mounted.end(), r) == mounted.end())
            mounted.push_back(r);
    }

    if (mounted.empty())
    {
        const int step = delta > 0 ? 1 : -1;
        const int next = (juce::jlimit(0, n - 1, lastRoutingMode) + n + step) % n;
        return next == BossBD2Sim::kRouteAllChain ? next + step : next; // that one is the board itself
    }

    const auto it = std::find(mounted.begin(), mounted.end(), lastRoutingMode);
    if (it == mounted.end())
        return delta > 0 ? mounted.front() : mounted.back();

    const int count = static_cast<int>(mounted.size());
    const int pos   = static_cast<int>(std::distance(mounted.begin(), it));
    return mounted[static_cast<std::size_t>((pos + count + (delta > 0 ? 1 : -1)) % count)];
}

void BossBD2AudioProcessorEditor::showSettingsMenu()
{
    auto& apvts = audioProcessor.getAPVTS();

    int osIdx = 2;
    if (const auto* osP = apvts.getRawParameterValue("oversamplingMode"))
        osIdx = juce::jlimit(0, 2, juce::roundToInt(osP->load(std::memory_order_relaxed)));

    bool px1Post = true;
    if (const auto* pxP = apvts.getRawParameterValue("px1_position"))
        px1Post = pxP->load(std::memory_order_relaxed) >= 0.5f;

    juce::PopupMenu osMenu;
    osMenu.addItem(10, juce::String::fromUTF8 ("1× (menos CPU)"), true, osIdx == 0);
    osMenu.addItem(11, juce::String::fromUTF8 ("2×"), true, osIdx == 1);
    osMenu.addItem(12, juce::String::fromUTF8 ("4× (mais fiel, menos aliasing)"), true, osIdx == 2);

    juce::PopupMenu pxMenu;
    pxMenu.addItem(20, "Antes do drive (J-BL)", true, !px1Post);
    pxMenu.addItem(21, "Depois do drive (J-BL)", true, px1Post);

    juce::PopupMenu menu;
    menu.addSectionHeader("AJUSTES");
    menu.addSubMenu(juce::String::fromUTF8 ("Oversampling: ") + juce::String(osIdx == 0 ? 1 : (osIdx == 1 ? 2 : 4)) + juce::String::fromUTF8 ("×"), osMenu);
    menu.addSubMenu(juce::String::fromUTF8 ("Posição do J-VT: ") + (px1Post ? "depois do drive" : "antes do drive"), pxMenu);
    menu.addItem(30, "Silenciar a entrada (evita microfonia)", true, audioProcessor.isInputMuted());
    menu.addItem(40, juce::String::fromUTF8 ("Controles avançados (estéreo, sincronia, amp)"), true, proEditOpen);
    menu.addSeparator();
    menu.addItem(50, "Zerar a pedaleira (desliga todos os pedais)");
    menu.addItem(60, juce::String::fromUTF8 ("Verificar atualizações..."));

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(settingsBtn),
                       [safeThis, px1Post](int choice)
                       {
                           if (safeThis == nullptr || choice == 0)
                               return;
                           auto& tree = safeThis->audioProcessor.getAPVTS();
                           if (choice >= 10 && choice <= 12)
                           {
                               if (auto* param = tree.getParameter("oversamplingMode"))
                                   param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(choice - 10)));
                           }
                           else if ((choice == 20 && px1Post) || (choice == 21 && !px1Post))
                           {
                               if (safeThis->px1PositionBtn.onClick)
                                   safeThis->px1PositionBtn.onClick();
                           }
                           else if (choice == 30)
                           {
                               if (safeThis->muteLoopbackBtn.onClick)
                                   safeThis->muteLoopbackBtn.onClick();
                           }
                           else if (choice == 40)
                           {
                               if (safeThis->proEditToggleBtn.onClick)
                                   safeThis->proEditToggleBtn.onClick();
                           }
                           else if (choice == 50)
                           {
                               if (safeThis->cleanResetBtn.onClick)
                                   safeThis->cleanResetBtn.onClick();
                           }
                           else if (choice == 60)
                           {
                               safeThis->triggerUpdateCheck(true);
                           }
                       });
}

void BossBD2AudioProcessorEditor::showSoloHeaderMenu()
{
    juce::PopupMenu menu;
    menu.addItem(1, "Voltar para a pedaleira (8 pedais)");
    menu.addItem(2, "Trocar o pedal...");
    menu.addSeparator();
    menu.addItem(3, "Copiar A <-> B");
    menu.addItem(4, "Salvar preset...");
    menu.addItem(5, "Abrir a biblioteca de pedais");
    menu.addItem(7, "Zerar a pedaleira (desliga todos os pedais)");
    menu.addItem(8, juce::String::fromUTF8 ("Verificar Atualizações (GitHub)..."));
    menu.addSeparator();
    menu.addItem(6, proEditOpen ? juce::String::fromUTF8("Fechar edição avançada") : juce::String::fromUTF8("Abrir edição avançada"));

    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(soloHeaderBar),
                       [safeThis](int choice)
                       {
                           if (safeThis == nullptr) return;
                           switch (choice)
                           {
                               case 1: safeThis->routeChainBtn.triggerClick(); break;
                               case 2: safeThis->showPedalSelectorMenu(); break;
                               case 3: safeThis->copyCompareSlot(); break;
                               case 4: safeThis->presetSaveBtn.triggerClick(); break;
                               case 5: safeThis->libraryToggleBtn.triggerClick(); break;
                               case 7: safeThis->cleanResetBtn.triggerClick(); break;
                               case 8: safeThis->triggerUpdateCheck(true); break;
                               case 6:
                                   safeThis->proEditOpen = !safeThis->proEditOpen;
                                   safeThis->updateUtilityBarLabels();
                                   safeThis->resized();
                                   safeThis->repaint();
                                   break;
                               default: break;
                           }
                       });
}

void BossBD2AudioProcessorEditor::triggerUpdateCheck(bool manualUserTrigger)
{
    juce::Component::SafePointer<BossBD2AudioProcessorEditor> safeThis(this);
    const juce::String curVer(JucePlugin_VersionString);

    BossBD2Sim::UpdateChecker::checkAsync(curVer, manualUserTrigger, [safeThis, manualUserTrigger](const BossBD2Sim::UpdateInfo& info)
    {
        if (safeThis == nullptr)
            return;

        safeThis->latestUpdateInfo = info;
        if (info.checkSucceeded && info.updateAvailable)
        {
            safeThis->updateAvailableBtn.setButtonText(juce::String::fromUTF8 ("NOVA VERSÃO ") + info.latestVersion + juce::String::fromUTF8 (" — BAIXAR"));
            safeThis->updateAvailableBtn.setVisible(true);
            safeThis->updateAvailableBtn.toFront(false);
            safeThis->repaint();

            if (manualUserTrigger)
            {
                juce::AlertWindow::showOkCancelBox(
                    juce::MessageBoxIconType::InfoIcon,
                    juce::String::fromUTF8 ("Atualização Disponível"),
                    juce::String::fromUTF8 ("Uma nova versão do JP (") + info.latestVersion
                        + juce::String::fromUTF8 (") está disponível no GitHub.\nVersão atual: v") + info.currentVersion
                        + juce::String::fromUTF8 ("\n\nDeseja abrir a página de download agora?"),
                    "Abrir Download", "Depois", safeThis.getComponent(),
                    juce::ModalCallbackFunction::create([url = info.releaseUrl](int res)
                    {
                        if (res == 1 && url.isNotEmpty())
                            juce::URL(url).launchInDefaultBrowser();
                    }));
            }
        }
        else if (manualUserTrigger)
        {
            const juce::String msg = info.checkSucceeded
                ? (juce::String::fromUTF8 ("Você já está na versão mais recente (v") + info.currentVersion + ").")
                : juce::String::fromUTF8 ("Não foi possível verificar atualizações no GitHub agora. Confira sua conexão com a internet.");
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon,
                "JP",
                msg, "OK", safeThis.getComponent());
        }
    });
}
