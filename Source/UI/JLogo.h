#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace BossBD2Sim::UI::JLogo
{

// The app's own mark: a JP monogram inside a double ring. The J and the P share one square
// stem: the J's top bar and round hook go left, the P's bowl goes right. Drawn as vector paths
// so it stays sharp at any size: moulded into the rubber footswitch pads, printed on the IR-200
// strip, the solo header and the amp badge.

// The monogram alone, filling box (keeps its own proportions, centred).
inline juce::Path glyph(juce::Rectangle<float> box)
{
    const float h = box.getHeight();
    const float w = std::min(box.getWidth(), h * 0.96f);
    const float x = box.getCentreX() - w * 0.5f;
    const float y = box.getY();
    const float t = h * 0.19f;                 // stroke thickness

    const float stemX = x + w * 0.50f;
    const float top   = y + t * 0.5f;

    // J: top bar, stem, round hook to the left with a short upturn.
    const float hookR  = (stemX - x - t * 0.5f) * 0.5f;
    const float hookCy = y + h - t * 0.5f - hookR;
    juce::Path centre;
    centre.startNewSubPath(x + w * 0.10f, top);
    centre.lineTo(stemX, top);
    centre.lineTo(stemX, hookCy);
    centre.addCentredArc(stemX - hookR, hookCy, hookR, hookR, 0.0f,
                         juce::MathConstants<float>::halfPi, juce::MathConstants<float>::pi * 1.5f, false);
    centre.lineTo(x + t * 0.5f, hookCy - h * 0.08f);

    // P: bowl to the right of the shared stem, closing back on it.
    const float bowlR   = h * 0.20f;
    const float bowlEnd = x + w - t * 0.5f - bowlR;
    juce::Path bowl;
    bowl.startNewSubPath(stemX, top);
    bowl.lineTo(bowlEnd, top);
    bowl.addCentredArc(bowlEnd, top + bowlR, bowlR, bowlR, 0.0f, 0.0f, juce::MathConstants<float>::pi, false);
    bowl.lineTo(stemX, top + 2.0f * bowlR);

    juce::Path out, outBowl;
    juce::PathStrokeType(t, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath(out, centre);
    juce::PathStrokeType(t, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath(outBowl, bowl);
    out.addPath(outBowl);
    out.setUsingNonZeroWinding(true);
    return out;
}

// Emblem in box (a square fits best). outlined = hollow embossed lines as on the rubber pads;
// otherwise a solid print.
inline void drawEmblem(juce::Graphics& g, juce::Rectangle<float> box, juce::Colour ink, bool outlined, float lineW)
{
    const float d = std::min(box.getWidth(), box.getHeight());
    const auto ring = juce::Rectangle<float>(d, d).withCentre(box.getCentre());
    const auto glyphBox = ring.reduced(d * 0.20f, d * 0.24f);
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
