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
    DM2w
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

        // Black knurled thumbscrew protruding at bottom center
        const juce::Rectangle<float> screwRect(204.0f, 684.0f + yOff, 32.0f, 22.0f);
        g.setColour(juce::Colour(0x88000000));
        g.fillRoundedRectangle(screwRect.translated(0.0f, 3.0f), 4.0f);

        juce::ColourGradient screwGrad(
            juce::Colour(0xff2c3037), screwRect.getX(), screwRect.getY(),
            juce::Colour(0xff14161a), screwRect.getRight(), screwRect.getY(),
            false);
        screwGrad.addColour(0.35, juce::Colour(0xff4a505a));
        screwGrad.addColour(0.65, juce::Colour(0xff22252b));
        g.setGradientFill(screwGrad);
        g.fillRoundedRectangle(screwRect, 4.0f);

        for (float kx = screwRect.getX() + 4.0f; kx < screwRect.getRight() - 3.0f; kx += 3.0f)
        {
            g.setColour(juce::Colour(0x77000000));
            g.drawVerticalLine(static_cast<int>(kx), screwRect.getY() + 2.0f, screwRect.getBottom() - 2.0f);
        }
        g.setColour(juce::Colour(0xbb000000));
        g.drawRoundedRectangle(screwRect, 4.0f, 1.0f);
    }
    else
    {
        drawSideJack(44.0f, 300.0f + yOff, true, false);
        drawSideJack(382.0f, 300.0f + yOff, false, false);

        // Silver knurled thumbscrew protruding at bottom center
        const juce::Rectangle<float> screwRect(204.0f, 684.0f + yOff, 32.0f, 22.0f);
        g.setColour(juce::Colour(0x77000000));
        g.fillRoundedRectangle(screwRect.translated(0.0f, 3.0f), 4.0f);

        juce::ColourGradient screwGrad(
            juce::Colour(0xff77808d), screwRect.getX(), screwRect.getY(),
            juce::Colour(0xff67707c), screwRect.getRight(), screwRect.getY(),
            false);
        screwGrad.addColour(0.32, juce::Colour(0xffedf1f7));
        screwGrad.addColour(0.58, juce::Colour(0xffb8c0ca));
        g.setGradientFill(screwGrad);
        g.fillRoundedRectangle(screwRect, 4.0f);

        for (float kx = screwRect.getX() + 4.0f; kx < screwRect.getRight() - 3.0f; kx += 3.0f)
        {
            g.setColour(juce::Colour(0x55000000));
            g.drawVerticalLine(static_cast<int>(kx), screwRect.getY() + 2.0f, screwRect.getBottom() - 2.0f);
        }
        g.setColour(juce::Colour(0xaa000000));
        g.drawRoundedRectangle(screwRect, 4.0f, 1.0f);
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
    else // DM2w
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

    return img;
}

void drawCheckLed(juce::Graphics& g, float cx, float cy, bool isBypassed, bool /*compactNoBlackRing*/ = true)
{
    const float ledR = 5.2f;
    const auto ledBounds = juce::Rectangle<float>(cx - ledR, cy - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour(juce::Colour(0x44000000));
    g.fillEllipse(ledBounds.expanded(0.9f));

    if (!isBypassed)
    {
        juce::ColourGradient glow(
            juce::Colour(0xdcff3a2f), cx, cy,
            juce::Colour(0x00ff3a2f), cx, cy + 22.0f,
            true);
        g.setGradientFill(glow);
        g.fillEllipse(ledBounds.expanded(15.0f));

        juce::ColourGradient lens(
            juce::Colour(0xffff9b95), cx - 2.0f, cy - 2.0f,
            juce::Colour(0xffcc140c), cx + 3.0f, cy + 3.0f,
            false);
        g.setGradientFill(lens);
        g.fillEllipse(ledBounds);

        g.setColour(juce::Colour(0xddffffff));
        g.fillEllipse(cx - 3.0f, cy - 3.2f, 2.8f, 2.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xff421014));
        g.fillEllipse(ledBounds);
        g.setColour(juce::Colour(0x33ffffff));
        g.fillEllipse(cx - 3.0f, cy - 3.2f, 2.4f, 1.8f);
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
      audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    // --- Top Utility Bar: Row 1 ---
    styleUtilityButton(routeTu3Btn);
    styleUtilityButton(routeXs1Btn);
    styleUtilityButton(routeCp1Btn);
    styleUtilityButton(routeBp1Btn);
    styleUtilityButton(routeBd2Btn);
    styleUtilityButton(routePx1Btn);
    styleUtilityButton(routeCe2Btn);
    styleUtilityButton(routeDm2Btn);
    styleUtilityButton(routeChainBtn);
    styleUtilityButton(topBypassBtn);

    auto setRouting = [this](int modeIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("pedalRouting"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
        updatePedalLayoutAndVisibility();
        updateUtilityBarLabels();
    };

    routeTu3Btn.onClick   = [setRouting] { setRouting(0); };
    routeXs1Btn.onClick   = [setRouting] { setRouting(1); };
    routeCp1Btn.onClick   = [setRouting] { setRouting(2); };
    routeBp1Btn.onClick   = [setRouting] { setRouting(3); };
    routeBd2Btn.onClick   = [setRouting] { setRouting(4); };
    routePx1Btn.onClick   = [setRouting] { setRouting(5); };
    routeCe2Btn.onClick   = [setRouting] { setRouting(6); };
    routeDm2Btn.onClick   = [setRouting] { setRouting(7); };
    routeChainBtn.onClick = [setRouting] { setRouting(8); };

    topBypassBtn.onClick = [this]
    {
        const int r = lastRoutingMode;
        const char* paramId = (r == 0) ? "tu3wBypass"
                            : (r == 1) ? "xs1_bypass"
                            : (r == 2) ? "cp1xBypass"
                            : (r == 3) ? "bp1wBypass"
                            : (r == 5) ? "px1_bypass"
                            : (r == 6) ? "ce2wBypass"
                            : (r == 7) ? "dm2wBypass"
                                       : "bypass";
        if (auto* param = audioProcessor.getAPVTS().getParameter(paramId))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };

    styleUtilityButton(navPrevPedalBtn, juce::Colour(0x881b2028), juce::Colour(0xffd0dce8));
    styleUtilityButton(navNextPedalBtn, juce::Colour(0x881b2028), juce::Colour(0xffd0dce8));
    navPrevPedalBtn.onClick = [this, setRouting]
    {
        const int cur  = juce::jlimit(0, 7, lastRoutingMode);
        setRouting((cur + 7) % 8);
    };
    navNextPedalBtn.onClick = [this, setRouting]
    {
        const int cur  = juce::jlimit(0, 7, lastRoutingMode);
        setRouting((cur + 1) % 8);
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

    addAndMakeVisible(routeTu3Btn);
    addAndMakeVisible(routeXs1Btn);
    addAndMakeVisible(routeCp1Btn);
    addAndMakeVisible(routeBp1Btn);
    addAndMakeVisible(routeBd2Btn);
    addAndMakeVisible(routePx1Btn);
    addAndMakeVisible(routeCe2Btn);
    addAndMakeVisible(routeDm2Btn);
    addAndMakeVisible(routeChainBtn);
    addAndMakeVisible(topBypassBtn);
    addChildComponent(muteLoopbackBtn);
    muteLoopbackBtn.setVisible(BossBD2Sim::StandaloneMuteBridge::isAvailable());
    updateMuteLoopbackButton(true);

    // --- Top Utility Bar: Row 2 (BD-2w) ---
    styleUtilityButton(presetPrevBtn);
    styleUtilityButton(presetNameBtn, juce::Colour(0xff22262e));
    styleUtilityButton(presetNextBtn);
    styleUtilityButton(trimDownBtn);
    styleUtilityButton(trimUpBtn);
    styleUtilityButton(oversamplingBtn);

    presetPrevBtn.onClick = [this]
    {
        const int n    = audioProcessor.getNumPrograms();
        const int prev = (audioProcessor.getCurrentProgram() - 1 + n) % n;
        audioProcessor.setCurrentProgram(prev);
        updateUtilityBarLabels();
    };

    presetNextBtn.onClick = [this]
    {
        const int n    = audioProcessor.getNumPrograms();
        const int next = (audioProcessor.getCurrentProgram() + 1) % n;
        audioProcessor.setCurrentProgram(next);
        updateUtilityBarLabels();
    };

    presetNameBtn.onClick = [this]
    {
        juce::PopupMenu menu;
        const int current = audioProcessor.getCurrentProgram();
        for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
            menu.addItem(i + 1, audioProcessor.getProgramName(i), true, i == current);

        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetNameBtn),
                           [this](int result)
                           {
                               if (result > 0)
                               {
                                   audioProcessor.setCurrentProgram(result - 1);
                                   updateUtilityBarLabels();
                               }
                           });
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

    oversamplingBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("oversamplingMode"))
        {
            const int cur  = juce::roundToInt(param->convertFrom0to1(param->getValue()));
            const int next = (cur + 2) % 3;
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(next)));
        }
    };

    addAndMakeVisible(presetPrevBtn);
    addAndMakeVisible(presetNameBtn);
    addAndMakeVisible(presetNextBtn);
    addAndMakeVisible(trimDownBtn);
    addAndMakeVisible(inputTrimSlider);
    addAndMakeVisible(trimUpBtn);
    addAndMakeVisible(oversamplingBtn);

    // --- Top Utility Bar: Row 2 (BP-1W) ---
    styleUtilityButton(bpModeReBtn);
    styleUtilityButton(bpModeNatBtn);
    styleUtilityButton(bpModeCeBtn);

    auto setBp1Mode = [this](int modeIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("bp1wMode"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
        bp1wModeSwitch.setModeIndex(modeIdx);
    };

    bpModeReBtn.onClick           = [setBp1Mode] { setBp1Mode(0); };
    bpModeNatBtn.onClick          = [setBp1Mode] { setBp1Mode(1); };
    bpModeCeBtn.onClick           = [setBp1Mode] { setBp1Mode(2); };
    bp1wModeSwitch.onModeSelected = [setBp1Mode](int idx) { setBp1Mode(idx); };

    addAndMakeVisible(bpModeReBtn);
    addAndMakeVisible(bpModeNatBtn);
    addAndMakeVisible(bpModeCeBtn);

    // --- Top Utility Bar: Row 2 (CE-2w) ---
    styleUtilityButton(ceModeStdBtn);
    styleUtilityButton(ceModeCe1Btn);
    styleUtilityButton(ceModeVibBtn);

    auto setCe2Mode = [this](int modeIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("ce2wMode"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
        ce2wModeSwitch.setModeIndex(modeIdx);
    };

    ceModeStdBtn.onClick          = [setCe2Mode] { setCe2Mode(0); };
    ceModeCe1Btn.onClick          = [setCe2Mode] { setCe2Mode(1); };
    ceModeVibBtn.onClick          = [setCe2Mode] { setCe2Mode(2); };
    ce2wModeSwitch.onModeSelected = [setCe2Mode](int idx) { setCe2Mode(idx); };

    addAndMakeVisible(ceModeStdBtn);
    addAndMakeVisible(ceModeCe1Btn);
    addAndMakeVisible(ceModeVibBtn);

    // --- Top Utility Bar: Row 2 (DM-2w) ---
    styleUtilityButton(dmModeStdBtn);
    styleUtilityButton(dmModeCustBtn);

    auto setDm2Mode = [this](int modeIdx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("dm2wMode"))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(modeIdx)));
    };
    dmModeStdBtn.onClick  = [setDm2Mode] { setDm2Mode(0); };
    dmModeCustBtn.onClick = [setDm2Mode] { setDm2Mode(1); };

    addAndMakeVisible(dmModeStdBtn);
    addAndMakeVisible(dmModeCustBtn);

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
    px1PositionBtn.onClick = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("px1_position"))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };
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
    px1Display.onTogglePosition = [this]
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter("px1_position"))
        {
            const bool next = param->getValue() < 0.5f;
            param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        }
    };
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

    buildChassisCaches();
    setResizable(false, false);
    setSize(980, 720);
    updatePedalLayoutAndVisibility();
    updateUtilityBarLabels();

    startTimerHz(30);
}

BossBD2AudioProcessorEditor::~BossBD2AudioProcessorEditor()
{
    stopTimer();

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

    const bool muted       = BossBD2Sim::StandaloneMuteBridge::getMuted();
    const bool ultraNarrow = (getWidth() < 420 && lastRoutingMode != 7);
    const juce::String targetLabel = ultraNarrow ? (muted ? "MUTED" : "LIVE")
                                                 : (muted ? "IN: MUTED" : "IN: LIVE");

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

void BossBD2AudioProcessorEditor::updatePedalLayoutAndVisibility()
{
    const auto* routeP = audioProcessor.getAPVTS().getRawParameterValue("pedalRouting");
    const int routing  = (routeP != nullptr)
                           ? juce::jlimit(0, 8, juce::roundToInt(routeP->load(std::memory_order_relaxed)))
                           : 8;

    const bool isChain = (routing == 8);
    const bool showTu3 = isChain || (routing == 0);
    const bool showXs1 = isChain || (routing == 1);
    const bool showCp1 = isChain || (routing == 2);
    const bool showBp1 = isChain || (routing == 3);
    const bool showBd2 = isChain || (routing == 4);
    const bool showPx1 = isChain || (routing == 5);
    const bool showCe2 = isChain || (routing == 6);
    const bool showDm2 = isChain || (routing == 7);

    routeChainBtn.setButtonText("CHAIN (ALL 8)");
    if (getWidth() != 980 || getHeight() != 720)
        setSize(980, 720);

    navPrevPedalBtn.setVisible(!isChain);
    navNextPedalBtn.setVisible(!isChain);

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

    // Row 2 utility controls
    presetPrevBtn.setVisible(showBd2);
    presetNameBtn.setVisible(showBd2);
    presetNextBtn.setVisible(showBd2);
    trimDownBtn.setVisible(showBd2);
    inputTrimSlider.setVisible(showBd2);
    trimUpBtn.setVisible(showBd2);
    oversamplingBtn.setVisible(showBd2);

    bpModeReBtn.setVisible(routing == 2);
    bpModeNatBtn.setVisible(routing == 2);
    bpModeCeBtn.setVisible(routing == 2);

    ceModeStdBtn.setVisible(routing == 5);
    ceModeCe1Btn.setVisible(routing == 5);
    ceModeVibBtn.setVisible(routing == 5);

    dmModeStdBtn.setVisible(routing == 6);
    dmModeCustBtn.setVisible(routing == 6);

    topBypassBtn.setVisible(!isChain);

    resized();
    repaint();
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
        const int r = juce::jlimit(0, 8, juce::roundToInt(routeP->load(std::memory_order_relaxed)));
        if (r != lastRoutingMode)
        {
            lastRoutingMode = r;
            const juce::Colour idleBg(0xff262b33);
            styleUtilityButton(routeTu3Btn,   r == 0 ? juce::Colour(0xff2e343e) : idleBg);
            styleUtilityButton(routeXs1Btn,   r == 1 ? juce::Colour(0xff2c76b8) : idleBg);
            styleUtilityButton(routeCp1Btn,   r == 2 ? juce::Colour(0xff1b4d96) : idleBg);
            styleUtilityButton(routeBp1Btn,   r == 3 ? juce::Colour(0xff9e9072) : idleBg);
            styleUtilityButton(routeBd2Btn,   r == 4 ? juce::Colour(0xff1e57bd) : idleBg);
            styleUtilityButton(routePx1Btn,   r == 5 ? juce::Colour(0xff4f6178) : idleBg);
            styleUtilityButton(routeCe2Btn,   r == 6 ? juce::Colour(0xff257394) : idleBg);
            styleUtilityButton(routeDm2Btn,   r == 7 ? juce::Colour(0xff9c1f24) : idleBg);
            styleUtilityButton(routeChainBtn, r == 8 ? juce::Colour(0xff2c6f4a) : idleBg);
            updatePedalLayoutAndVisibility();
        }
    }

    const int curPreset = audioProcessor.getCurrentProgram();
    if (curPreset != lastPresetIndex)
    {
        lastPresetIndex = curPreset;
        presetNameBtn.setButtonText(audioProcessor.getProgramName(curPreset));
    }

    if (const auto* trimP = apvts.getRawParameterValue("inputTrim"))
    {
        const float trim = trimP->load(std::memory_order_relaxed);
        if (std::abs(trim - lastTrimDb) > 0.01f)
        {
            lastTrimDb = trim;
            repaint(150, 29, 160, 29);
        }
    }

    updateMuteLoopbackButton(false);

    if (const auto* osP = apvts.getRawParameterValue("oversamplingMode"))
    {
        const int osIdx = juce::jlimit(0, 2, juce::roundToInt(osP->load(std::memory_order_relaxed)));
        if (osIdx != lastOversamplingMode)
        {
            lastOversamplingMode = osIdx;
            static constexpr const char* kOsNames[3] = { "1x", "2x", "4x" };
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
            const juce::Colour activeBg(0xff9e9072);
            const juce::Colour idleBg(0xff262b33);
            styleUtilityButton(bpModeReBtn,  bpMode == 0 ? activeBg : idleBg);
            styleUtilityButton(bpModeNatBtn, bpMode == 1 ? activeBg : idleBg);
            styleUtilityButton(bpModeCeBtn,  bpMode == 2 ? activeBg : idleBg);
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
            const juce::Colour activeBg(0xff257394);
            const juce::Colour idleBg(0xff262b33);
            styleUtilityButton(ceModeStdBtn, ceMode == 0 ? activeBg : idleBg);
            styleUtilityButton(ceModeCe1Btn, ceMode == 1 ? activeBg : idleBg);
            styleUtilityButton(ceModeVibBtn, ceMode == 2 ? activeBg : idleBg);
        }
    }

    if (const auto* dmModeP = apvts.getRawParameterValue("dm2wMode"))
    {
        const int dmMode = juce::jlimit(0, 1, juce::roundToInt(dmModeP->load(std::memory_order_relaxed)));
        if (dmMode != lastDm2Mode)
        {
            lastDm2Mode = dmMode;
            const juce::Colour activeBg(0xff9c1f24);
            const juce::Colour idleBg(0xff262b33);
            styleUtilityButton(dmModeStdBtn,  dmMode == 0 ? activeBg : idleBg);
            styleUtilityButton(dmModeCustBtn, dmMode == 1 ? activeBg : idleBg);
        }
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
    const auto* dm2BypP = apvts.getRawParameterValue("dm2wBypass");
    const bool tu3Byp   = (tu3BypP != nullptr) && (tu3BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool xs1Byp   = (xs1BypP != nullptr) && (xs1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool cp1Byp   = (cp1BypP != nullptr) && (cp1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool bp1Byp   = (bp1BypP != nullptr) && (bp1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool bd2Byp   = (bd2BypP != nullptr) && (bd2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool px1Byp   = (px1BypP != nullptr) && (px1BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool ce2Byp   = (ce2BypP != nullptr) && (ce2BypP->load(std::memory_order_relaxed) >= 0.5f);
    const bool dm2Byp   = (dm2BypP != nullptr) && (dm2BypP->load(std::memory_order_relaxed) >= 0.5f);

    if (tu3Byp != lastTu3Bypassed || xs1Byp != lastXs1Bypassed
        || cp1Byp != lastCp1Bypassed || bp1Byp != lastBp1Bypassed
        || bd2Byp != lastBd2Bypassed || px1Byp != lastPx1Bypassed
        || ce2Byp != lastCe2Bypassed || dm2Byp != lastDm2Bypassed)
    {
        lastTu3Bypassed = tu3Byp;
        lastXs1Bypassed = xs1Byp;
        lastCp1Bypassed = cp1Byp;
        lastBp1Bypassed = bp1Byp;
        lastBd2Bypassed = bd2Byp;
        lastPx1Bypassed = px1Byp;
        lastCe2Bypassed = ce2Byp;
        lastDm2Bypassed = dm2Byp;
        repaint();
    }

    const bool viewedBypassed = (lastRoutingMode == 0) ? tu3Byp
                              : (lastRoutingMode == 1) ? xs1Byp
                              : (lastRoutingMode == 2) ? cp1Byp
                              : (lastRoutingMode == 3) ? bp1Byp
                              : (lastRoutingMode == 5) ? px1Byp
                              : (lastRoutingMode == 6) ? ce2Byp
                              : (lastRoutingMode == 7) ? dm2Byp
                                                       : bd2Byp;
    styleUtilityButton(topBypassBtn,
                       viewedBypassed ? juce::Colour(0xff6b2222) : juce::Colour(0xff262b33),
                       viewedBypassed ? juce::Colour(0xffffd6d6) : juce::Colour(0xffd5dbe3));
    topBypassBtn.setButtonText(viewedBypassed ? "BYPASSED" : "ACTIVE");
}

void BossBD2AudioProcessorEditor::timerCallback()
{
    updateUtilityBarLabels();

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

    const bool meterActive = (grDb > 0.02f || lastCp1GrDb > 0.02f);
    const bool tunerChanged = (tuNote != lastTu3Note || tuSig != lastTu3HasSignal || std::abs(tuCents - lastTu3Cents) > 0.5f);

    if (meterActive || tunerChanged
        || r0 != lastReadoutTu3 || rXs1 != lastReadoutXs1 || r1 != lastReadoutCp1 || r2 != lastReadoutBp1
        || r3 != lastReadoutBd2 || r4 != lastReadoutPx1 || r5 != lastReadoutCe2 || r6 != lastReadoutDm2)
    {
        lastCp1GrDb    = lastCp1GrDb * 0.35f + grDb * 0.65f;
        if (lastCp1GrDb < 0.02f && grDb < 0.02f)
            lastCp1GrDb = 0.0f;
        lastTu3Note      = tuNote;
        lastTu3Cents     = tuCents;
        lastTu3HasSignal = tuSig;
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

    const bool isChain    = (lastRoutingMode == 8);
    constexpr float kTopH = 76.0f;
    const float pedScale  = isChain ? 0.435f : 0.90f;
    const float singleX   = (static_cast<float>(getWidth()) - 440.0f * pedScale) * 0.5f;
    const float singleOriginY = kTopH + (644.0f - 650.0f * pedScale) * 0.5f - 68.0f * pedScale;

    // 2×4 Grid geometry in CHAIN (ALL 8): 158x280 slots, 56 px H-gap, 32 px V-gap, 90 px L/R, 26 px T/B
    auto gridSlotX = [&](int col) -> float
    {
        const float colCenter = 90.0f + 79.0f + static_cast<float>(col) * (158.0f + 56.0f);
        return colCenter - 220.0f * pedScale;
    };
    auto gridRowOriginY = [&](int row) -> float
    {
        const float rowTop = kTopH + 26.0f + static_cast<float>(row) * (280.0f + 32.0f);
        return rowTop - 76.0f * pedScale;
    };

    // 2. Unified Pedalboard artwork + Patch cables when in CHAIN mode
    if (isChain)
    {
        // Pedalboard aluminum deck with anodized rails and studio spotlight
        const juce::Rectangle<float> boardRect(14.0f, kTopH + 6.0f,
                                               static_cast<float>(getWidth()) - 28.0f,
                                               static_cast<float>(getHeight()) - kTopH - 14.0f);
        juce::ColourGradient deckGrad(
            juce::Colour(0xff2a303a), boardRect.getCentreX(), boardRect.getY() + 180.0f,
            juce::Colour(0xff14181e), boardRect.getX(), boardRect.getBottom(),
            true);
        g.setGradientFill(deckGrad);
        g.fillRoundedRectangle(boardRect, 14.0f);

        // Anodized horizontal aluminum rails for Top Row & Bottom Row
        constexpr float railYs[4] = { 136.0f, 268.0f, 448.0f, 580.0f };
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

        auto drawPatchCable = [&](float x1, float x2, float jackY)
        {
            juce::Path cable;
            cable.startNewSubPath(x1, jackY);
            cable.cubicTo(x1 - 8.0f, jackY + 18.0f,
                          x2 + 8.0f, jackY + 18.0f,
                          x2, jackY);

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

        // Horizontal patch cables for Row 0 (TU-3W -> XS-1 -> CP-1X -> BP-1W) and Row 1 (BD-2w/PX-1 -> CE-2w -> DM-2w)
        for (int row = 0; row < 2; ++row)
        {
            const float jackY = gridRowOriginY(row) + 322.0f * pedScale;
            for (int col = 0; col < 3; ++col)
            {
                const float leftPedalInX   = gridSlotX(col) + 382.0f * pedScale;
                const float rightPedalOutX = gridSlotX(col + 1) + 44.0f * pedScale;
                drawPatchCable(leftPedalInX, rightPedalOutX, jackY);
            }
        }

        // Row transition via rail grommets (BP-1W out on Row 0 left -> grommet -> grommet -> Row 1 right in)
        {
            const float outX  = gridSlotX(0) + 44.0f * pedScale;
            const float outY  = gridRowOriginY(0) + 322.0f * pedScale;
            const float grom1X = 56.0f;
            const float grom1Y = outY + 46.0f;
            drawGrommet(grom1X, grom1Y);

            juce::Path cOut;
            cOut.startNewSubPath(outX, outY);
            cOut.cubicTo(outX - 18.0f, outY + 6.0f, grom1X, outY + 20.0f, grom1X, grom1Y);
            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cOut, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cOut, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            const float inX   = gridSlotX(3) + 382.0f * pedScale;
            const float inY   = gridRowOriginY(1) + 322.0f * pedScale;
            const float grom2X = 924.0f;
            const float grom2Y = inY - 46.0f;
            drawGrommet(grom2X, grom2Y);

            juce::Path cIn;
            cIn.startNewSubPath(grom2X, grom2Y);
            cIn.cubicTo(grom2X, inY - 18.0f, inX + 18.0f, inY - 6.0f, inX, inY);
            g.setColour(juce::Colour(0xaa000000));
            g.strokePath(cIn, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xff181a1e));
            g.strokePath(cIn, juce::PathStrokeType(3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 9V DC power daisy-chain hints at top of each pedal in both rows
        for (int row = 0; row < 2; ++row)
        {
            const float topBodyY = kTopH + 26.0f + static_cast<float>(row) * (280.0f + 32.0f);
            for (int col = 0; col < 4; ++col)
            {
                const float cx = gridSlotX(col) + 220.0f * pedScale;
                g.setColour(juce::Colour(0xff101216));
                g.fillRect(cx - 2.5f, topBodyY - 14.0f, 5.0f, 16.0f);
                g.setColour(juce::Colour(0xff2b313a));
                g.fillRoundedRectangle(cx - 5.0f, topBodyY - 10.0f, 10.0f, 7.0f, 2.0f);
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

    auto drawCp1xGainMeter = [&](float xOffset, float y0)
    {
        const float s      = pedScale;
        const float startX = xOffset + 131.0f * s;
        const float y      = y0 + (222.0f + 22.0f + 6.0f) * s;
        constexpr int numLeds = 11;
        const float dotD   = 10.0f * s;
        const float step   = 16.5f * s;

        // Boss CP-1X meter lights up from right (-1 dB) to left (-40 dB) as compression increases
        const float normGr = juce::jlimit(0.0f, 1.0f, lastCp1GrDb / 14.0f);
        const int litCount = lastCp1Bypassed
                                 ? 0
                                 : juce::jlimit(0, numLeds, juce::roundToInt(std::pow(normGr, 0.72f) * numLeds));

        for (int i = 0; i < numLeds; ++i)
        {
            const float lx = startX + static_cast<float>(i) * step;
            const bool lit = (i >= (numLeds - litCount));
            // Leftmost LED (0) is red (-40), LEDs 1..3 are amber/orange (-30), LEDs 4..10 are green (-15..-1 dB)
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

    auto drawPedalSlot = [&](const juce::Image& cache, float xOffset, float yOffset, bool isBypassed,
                             const juce::String& readout, juce::Colour pillBorder, float ledY,
                             float ledX = 220.0f, bool compactLed = false)
    {
        g.setColour(juce::Colours::white);
        g.drawImage(cache,
                    juce::Rectangle<float>(xOffset, yOffset, 440.0f * pedScale, 764.0f * pedScale),
                    juce::RectanglePlacement::stretchToFit);

        drawCheckLed(g, xOffset + ledX * pedScale, yOffset + ledY * pedScale, isBypassed, compactLed);
        drawReadoutPill(g, xOffset + 220.0f * pedScale, yOffset + 294.0f * pedScale, readout, pillBorder);
        g.setColour(juce::Colours::white);
    };

    if (isChain)
    {
        const bool px1Pre  = (lastPx1Position == 0);
        const int px1Col   = px1Pre ? 3 : 2;
        const int bd2Col   = px1Pre ? 2 : 3;
        const float r0Y    = gridRowOriginY(0);
        const float r1Y    = gridRowOriginY(1);

        // Top Row (R -> L): TU-3W (3) -> XS-1 (2) -> CP-1X (1) -> BP-1W (0)
        drawPedalSlot(bp1wChassisCache, gridSlotX(0), r0Y, lastBp1Bypassed, lastReadoutBp1, juce::Colour(0xff14161a), 110.0f);
        drawPedalSlot(cp1xChassisCache, gridSlotX(1), r0Y, lastCp1Bypassed, lastReadoutCp1, juce::Colour(0xff67c2ff), 104.0f);
        drawCp1xGainMeter(gridSlotX(1), r0Y);
        drawPedalSlot(xs1ChassisCache,  gridSlotX(2), r0Y, lastXs1Bypassed, lastReadoutXs1, juce::Colour(0xff4ca1de), 108.0f);
        drawPedalSlot(tu3wChassisCache, gridSlotX(3), r0Y, lastTu3Bypassed, lastReadoutTu3, juce::Colour(0xffffffff), 101.0f, 202.0f);
        drawTu3wDisplay(gridSlotX(3), r0Y);

        // Bottom Row (R -> L): (BD-2w / PX-1) -> CE-2w (1) -> DM-2w (0)
        drawPedalSlot(dm2wChassisCache, gridSlotX(0),      r1Y, lastDm2Bypassed, lastReadoutDm2, juce::Colour(0xfff5dc28), 110.0f);
        drawPedalSlot(ce2wChassisCache, gridSlotX(1),      r1Y, lastCe2Bypassed, lastReadoutCe2, juce::Colour(0xffffffff), 110.0f);
        drawPedalSlot(bd2wChassisCache, gridSlotX(bd2Col), r1Y, lastBd2Bypassed, lastReadoutBd2, juce::Colour(0xfff5dc28), 110.0f);
        drawPedalSlot(px1ChassisCache,  gridSlotX(px1Col), r1Y, lastPx1Bypassed, lastReadoutPx1, juce::Colour(0xff006bb6), 112.0f, 220.0f, true);
    }
    else if (lastRoutingMode == 0)
    {
        drawPedalSlot(tu3wChassisCache, singleX, singleOriginY, lastTu3Bypassed, lastReadoutTu3, juce::Colour(0xffffffff), 101.0f, 202.0f);
        drawTu3wDisplay(singleX, singleOriginY);
    }
    else if (lastRoutingMode == 1)
    {
        drawPedalSlot(xs1ChassisCache, singleX, singleOriginY, lastXs1Bypassed, lastReadoutXs1, juce::Colour(0xff4ca1de), 108.0f);
    }
    else if (lastRoutingMode == 2)
    {
        drawPedalSlot(cp1xChassisCache, singleX, singleOriginY, lastCp1Bypassed, lastReadoutCp1, juce::Colour(0xff67c2ff), 104.0f);
        drawCp1xGainMeter(singleX, singleOriginY);
    }
    else if (lastRoutingMode == 3)
    {
        drawPedalSlot(bp1wChassisCache, singleX, singleOriginY, lastBp1Bypassed, lastReadoutBp1, juce::Colour(0xff14161a), 110.0f);
    }
    else if (lastRoutingMode == 5)
    {
        drawPedalSlot(px1ChassisCache, singleX, singleOriginY, lastPx1Bypassed, lastReadoutPx1, juce::Colour(0xff006bb6), 112.0f, 220.0f, true);
    }
    else if (lastRoutingMode == 6)
    {
        drawPedalSlot(ce2wChassisCache, singleX, singleOriginY, lastCe2Bypassed, lastReadoutCe2, juce::Colour(0xffffffff), 110.0f);
    }
    else if (lastRoutingMode == 7)
    {
        drawPedalSlot(dm2wChassisCache, singleX, singleOriginY, lastDm2Bypassed, lastReadoutDm2, juce::Colour(0xfff5dc28), 110.0f);
    }
    else
    {
        drawPedalSlot(bd2wChassisCache, singleX, singleOriginY, lastBd2Bypassed, lastReadoutBd2, juce::Colour(0xfff5dc28), 110.0f);
    }

    // 4. Top Utility Bar (76 px height, 2 rows of 34 px + 8 px padding)
    {
        g.setColour(juce::Colour(0xff1b1e23));
        g.fillRect(0, 0, getWidth(), 76);
        g.setColour(juce::Colour(0xff2a2f38));
        g.drawHorizontalLine(38, 0.0f, static_cast<float>(getWidth()));
        g.setColour(juce::Colour(0xff363c47));
        g.drawHorizontalLine(75, 0.0f, static_cast<float>(getWidth()));

        g.setColour(juce::Colour(0xff9aa3b0));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText("PEDAL:", 8, 4, 46, 30, juce::Justification::centredLeft, false);

        g.drawText("PRESET:", 8, 42, 48, 26, juce::Justification::centredLeft, false);
        g.drawText("TRIM:", 266, 42, 36, 26, juce::Justification::centredRight, false);
        g.drawText("OS:", 398, 42, 24, 26, juce::Justification::centredRight, false);

        const juce::String sign    = (lastTrimDb > 0.05f) ? "+" : "";
        const juce::String trimStr = sign + juce::String(lastTrimDb, 1) + " dB";
        g.setColour(juce::Colour(0xffd5dbe3));
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText(trimStr, 326, 42, 46, 26, juce::Justification::centred, false);

        if (isChain)
        {
            g.setColour(juce::Colour(0xff8fa3bf));
            g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
            const juce::String chainStr = (lastPx1Position == 0)
                ? "SIGNAL CHAIN (R->L): TU-3W > XS-1 > CP-1X > BP-1W > PX-1(PRE) > BD-2w > CE-2w > DM-2w"
                : "SIGNAL CHAIN (R->L): TU-3W > XS-1 > CP-1X > BP-1W > BD-2w > PX-1(POST) > CE-2w > DM-2w";
            g.drawFittedText(chainStr, 470, 42, 404, 26, juce::Justification::centredLeft, 1, 0.72f);
        }
        else if (lastRoutingMode == 0)
        {
            g.setColour(juce::Colour(0xff8fa3bf));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawFittedText("TU-3W WAZA CHROMATIC TUNER  (SILENT MUTE WHEN ACTIVE)", 472, 42, 400, 26, juce::Justification::centredLeft, 1, 0.75f);
        }
        else if (lastRoutingMode == 1)
        {
            g.setColour(juce::Colour(0xff80c8ff));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawFittedText("XS-1 POLY SHIFTER  (LOW-LATENCY POLYPHONIC PITCH & DETUNE)", 472, 42, 400, 26, juce::Justification::centredLeft, 1, 0.75f);
        }
        else if (lastRoutingMode == 2)
        {
            g.setColour(juce::Colour(0xff8fa3bf));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            g.drawFittedText("CP-1X 18V MULTIBAND COMPRESSOR  (REAL-TIME GR METER)", 472, 42, 400, 26, juce::Justification::centredLeft, 1, 0.75f);
        }
        else if (lastRoutingMode == 5)
        {
            g.setColour(juce::Colour(0xffcfe8ff));
            g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
            const auto& cat = BossBD2Sim::UI::kPX1ModelCatalog[static_cast<size_t>(juce::jlimit(0, 8, lastPx1Model))];
            g.drawFittedText("PX-1 PLUGOUT: " + juce::String(cat.code) + "  " + cat.shortName,
                             472, 42, 400, 26, juce::Justification::centredLeft, 1, 0.75f);
        }
    }
}

void BossBD2AudioProcessorEditor::resized()
{
    const bool isChain = (lastRoutingMode == 8);

    // Row 1 (y = 0..38): PEDAL: + 8 pedals (>= 52 px each) + CHAIN (ALL 8) + Standalone MUTE + ACTIVE
    juce::TextButton* pedalBtns[8] = {
        &routeTu3Btn, &routeXs1Btn, &routeCp1Btn, &routeBp1Btn,
        &routeBd2Btn, &routePx1Btn, &routeCe2Btn, &routeDm2Btn
    };
    for (int i = 0; i < 8; ++i)
        pedalBtns[i]->setBounds(56 + i * 60, 7, 56, 24);
    routeChainBtn.setBounds(542, 7, 114, 24);

    const bool hasMuteBtn = BossBD2Sim::StandaloneMuteBridge::isAvailable();
    topBypassBtn.setBounds(894, 7, 78, 24);
    if (hasMuteBtn)
    {
        muteLoopbackBtn.setBounds(804, 7, 84, 24);
        updateMuteLoopbackButton(false);
    }

    // Row 2 (y = 38..76): PRESET + TRIM + OS + Mode/Chain + PX-1: PRE/POST
    presetPrevBtn.setBounds(58, 43, 20, 24);
    presetNameBtn.setBounds(80, 43, 160, 24);
    presetNextBtn.setBounds(242, 43, 20, 24);
    trimDownBtn.setBounds(306, 43, 20, 24);
    inputTrimSlider.setBounds(326, 42, 46, 26);
    trimUpBtn.setBounds(372, 43, 20, 24);
    oversamplingBtn.setBounds(426, 43, 36, 24);
    px1PositionBtn.setBounds(882, 43, 90, 24);

    auto layoutModeButtons = [&](juce::TextButton* const* btns, int count)
    {
        constexpr int startX = 472;
        constexpr int totalW = 400;
        constexpr int gap    = 6;
        const int btnW       = (totalW - gap * (count - 1)) / count;
        for (int i = 0; i < count; ++i)
            btns[i]->setBounds(startX + i * (btnW + gap), 43, btnW, 24);
    };

    {
        juce::TextButton* bpBtns[3] = { &bpModeReBtn, &bpModeNatBtn, &bpModeCeBtn };
        layoutModeButtons(bpBtns, 3);
    }
    {
        juce::TextButton* ceBtns[3] = { &ceModeStdBtn, &ceModeCe1Btn, &ceModeVibBtn };
        layoutModeButtons(ceBtns, 3);
    }
    {
        juce::TextButton* dmBtns[2] = { &dmModeStdBtn, &dmModeCustBtn };
        layoutModeButtons(dmBtns, 2);
    }

    navPrevPedalBtn.setBounds(36, 366, 44, 64);
    navNextPedalBtn.setBounds(900, 366, 44, 64);

    constexpr float kTopH = 76.0f;
    const float s         = isChain ? 0.435f : 0.90f;
    const float singleX   = (static_cast<float>(getWidth()) - 440.0f * s) * 0.5f;
    const float singleOriginY = kTopH + (644.0f - 650.0f * s) * 0.5f - 68.0f * s;

    auto gridSlotX = [&](int col) -> float
    {
        const float colCenter = 90.0f + 79.0f + static_cast<float>(col) * (158.0f + 56.0f);
        return colCenter - 220.0f * s;
    };
    auto gridRowOriginY = [&](int row) -> float
    {
        const float rowTop = kTopH + 26.0f + static_cast<float>(row) * (280.0f + 32.0f);
        return rowTop - 76.0f * s;
    };

    constexpr float yOff = 22.0f;
    auto placeScaled = [&](juce::Component& comp, float baseX, float baseY, float x, float y, float w, float h)
    {
        comp.setBounds(juce::roundToInt(baseX + x * s),
                       juce::roundToInt(baseY + (y + yOff) * s),
                       juce::roundToInt(w * s),
                       juce::roundToInt(h * s));
    };

    const bool px1Pre = (lastPx1Position == 0);
    const float r0Y   = gridRowOriginY(0);
    const float r1Y   = gridRowOriginY(1);

    const float tu3X = isChain ? gridSlotX(3) : singleX;
    const float tu3Y = isChain ? r0Y : singleOriginY;
    const float xs1X = isChain ? gridSlotX(2) : singleX;
    const float xs1Y = isChain ? r0Y : singleOriginY;
    const float cp1X = isChain ? gridSlotX(1) : singleX;
    const float cp1Y = isChain ? r0Y : singleOriginY;
    const float bp1X = isChain ? gridSlotX(0) : singleX;
    const float bp1Y = isChain ? r0Y : singleOriginY;

    const float bd2X = isChain ? gridSlotX(px1Pre ? 2 : 3) : singleX;
    const float bd2Y = isChain ? r1Y : singleOriginY;
    const float px1X = isChain ? gridSlotX(px1Pre ? 3 : 2) : singleX;
    const float px1Y = isChain ? r1Y : singleOriginY;
    const float ce2X = isChain ? gridSlotX(1) : singleX;
    const float ce2Y = isChain ? r1Y : singleOriginY;
    const float dm2X = isChain ? gridSlotX(0) : singleX;
    const float dm2Y = isChain ? r1Y : singleOriginY;

    // XS-1 Poly Shifter Pedal Controls
    placeScaled(xs1BalanceSlider,     xs1X, xs1Y, 91.0f,  95.0f,  102.0f, 102.0f);
    placeScaled(xs1ShiftSlider,       xs1X, xs1Y, 243.0f, 95.0f,  102.0f, 102.0f);
    placeScaled(xs1SwitchModeSwitch,  xs1X, xs1Y, 126.0f, 224.0f, 32.0f, 15.0f);
    placeScaled(xs1DirectionSwitch,   xs1X, xs1Y, 270.0f, 224.0f, 48.0f, 16.0f);
    placeScaled(xs1FootswitchButton,  xs1X, xs1Y, 74.0f,  434.0f, 292.0f, 238.0f);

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

    // DM-2w Pedal Controls
    placeScaled(dm2wModeSwitch,       dm2X, dm2Y, 204.0f, 104.0f, 32.0f, 15.0f);
    placeScaled(dm2wRepeatRateSlider, dm2X, dm2Y, 84.0f,  102.0f, 94.0f, 94.0f);
    placeScaled(dm2wIntensitySlider,  dm2X, dm2Y, 262.0f, 102.0f, 94.0f, 94.0f);
    placeScaled(dm2wEchoSlider,       dm2X, dm2Y, 185.0f, 182.0f, 70.0f, 70.0f);
    placeScaled(dm2wFootswitchButton, dm2X, dm2Y, 74.0f,  434.0f, 292.0f, 238.0f);
}
