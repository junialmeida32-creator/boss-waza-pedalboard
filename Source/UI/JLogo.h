#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace BossBD2Sim::UI::JLogo
{

// The app's own mark: a bold geometric J (flat top bar, square stem, round hook) inside a
// double ring. Drawn as vector paths so it stays sharp at any size: moulded into the rubber
// footswitch pads, printed on the IR-200 strip, the solo header and the amp badge.

// The J alone, filling box (keeps its own proportions, centred).
inline juce::Path glyph(juce::Rectangle<float> box)
{
    const float h = box.getHeight();
    const float w = std::min(box.getWidth(), h * 0.78f);
    const float x = box.getCentreX() - w * 0.5f;
    const float y = box.getY();
    const float t = w * 0.26f;                 // stroke thickness

    // Centre line: top bar, stem, then the hook as a half circle ending in a short upturn.
    const float stemX = x + w - t * 0.5f;
    const float hookR = (w - t) * 0.5f;
    const float hookCy = y + h - t * 0.5f - hookR;
    juce::Path centre;
    centre.startNewSubPath(x + w * 0.22f, y + t * 0.5f);
    centre.lineTo(stemX, y + t * 0.5f);
    centre.lineTo(stemX, hookCy);
    centre.addCentredArc(stemX - hookR, hookCy, hookR, hookR, 0.0f,
                         juce::MathConstants<float>::halfPi, juce::MathConstants<float>::pi * 1.5f, false);
    centre.lineTo(x + t * 0.5f, hookCy - h * 0.10f);

    juce::Path out;
    juce::PathStrokeType(t, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath(out, centre);
    return out;
}

// Emblem in box (a square fits best). outlined = hollow embossed lines as on the rubber pads;
// otherwise a solid print.
inline void drawEmblem(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour ink, bool outlined, float lineW)
{
    const float d = std::min(box.getWidth(), box.getHeight());
    const auto ring = juce::Rectangle<float>(d, d).withCentre(box.getCentre());
    const auto glyphBox = ring.reduced(d * 0.25f, d * 0.22f);
    const auto j = glyph(glyphBox);

    g.setColour(ink);
    if (outlined)
    {
        g.drawEllipse(ring.reduced(lineW * 0.5f), lineW);
        g.drawEllipse(ring.reduced(d * 0.085f), lineW * 0.85f);
        g.strokePath(j, juce::PathStrokeType(lineW * 0.9f, juce::PathStrokeType::mitered));
    }
    else
    {
        juce::Path disc;
        disc.addEllipse(ring);
        disc.addEllipse(ring.reduced(d * 0.075f));
        disc.setUsingNonZeroWinding(false);
        g.fillPath(disc);
        g.fillPath(j);
    }
}

} // namespace BossBD2Sim::UI::JLogo
