#pragma once

#include "ControlHelp.h"

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

namespace BossBD2Sim::UI
{

/**
 * @brief Reusable 8-fader vertical Graphic EQ bank (7 EQ bands + Master LEVEL).
 *
 * Parameterized by APVTS parameter IDs and frequency labels so it powers both
 * GEB-7 (50..10k Hz) now and GE-7 (100..6.4k Hz) in Sprint 3.3.
 */
class GraphicEQSliderBank final : public juce::Component
{
public:
    static constexpr int kNumFaders = 8;

    GraphicEQSliderBank(juce::AudioProcessorValueTreeState& apvts,
                        std::array<const char*, kNumFaders> paramIds,
                        std::array<const char*, kNumFaders> labels,
                        bool drawBassFilterCurves = false)
        : faderLabels(labels),
          bassFilterCurves(drawBassFilterCurves)
    {
        for (std::size_t i = 0; i < kNumFaders; ++i)
        {
            auto& s = sliders[i];
            s.setSliderStyle(juce::Slider::LinearVertical);
            s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            s.setRange(0.0, 1.0, 0.001);
            s.setDoubleClickReturnValue(true, 0.5);
            s.setLookAndFeel(&laf);
            s.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
            s.getProperties().set("isLevelFader", i == kNumFaders - 1);
            s.onValueChange = [this] { repaint(); };
            addAndMakeVisible(s);

            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, paramIds[i], s);
            s.setTooltip(ControlHelp::tipFor(paramIds[i]));
            s.getProperties().set("paramId", juce::String(paramIds[i]));
        }
    }

    ~GraphicEQSliderBank() override
    {
        for (auto& s : sliders)
            s.setLookAndFeel(nullptr);
    }

    // Column geometry: 7 band faders, a gap, then the level fader on its own.
    // A narrow gutter on the left holds the dB scale.
    [[nodiscard]] float unitW() const noexcept { return static_cast<float>(getWidth()) / 9.2f; }
    [[nodiscard]] float gutterW() const noexcept { return unitW() * 0.7f; }
    [[nodiscard]] float colCentre(int i) const noexcept
    {
        const float u = unitW();
        return i < kNumFaders - 1 ? gutterW() + (static_cast<float>(i) + 0.5f) * u : static_cast<float>(getWidth()) - 0.5f * u;
    }
    [[nodiscard]] float headerHeight() const noexcept { return std::max(10.0f, static_cast<float>(getHeight()) * 0.15f); }

    void paint(juce::Graphics& g) override
    {
        const float u         = unitW();
        const float headerH   = headerHeight();
        const float trackTop  = headerH + 8.0f;
        const float trackBot  = static_cast<float>(getHeight()) - 8.0f;
        const float trackSpan = std::max(8.0f, trackBot - trackTop);
        const float trackMid  = trackTop + trackSpan * 0.5f;

        // Scale ticks between the bands (+15 .. -15, 5 dB steps); 0 dB brighter.
        for (int step = 0; step <= 6; ++step)
        {
            const float ty   = trackTop + trackSpan * static_cast<float>(step) / 6.0f;
            const bool major = (step == 0 || step == 3 || step == 6);
            g.setColour(major ? juce::Colour(0x99ffffff) : juce::Colour(0x40ffffff));
            const float half = (major ? 0.16f : 0.09f) * u;
            for (int gap = 1; gap <= 6; ++gap)
            {
                const float gx = gutterW() + static_cast<float>(gap) * u;
                g.drawLine(gx - half, ty, gx + half, ty, major ? 1.0f : 0.7f);
            }
        }

        // dB scale in the gutter, level with the fader travel
        {
            const float inset = std::min(6.0f, (trackBot - trackTop + 16.0f) * 0.05f);
            const float t0 = headerHeight() + 2.0f + inset, t1 = static_cast<float>(getHeight()) - inset;
            g.setColour(juce::Colour(0xccffffff));
            g.setFont(juce::Font(juce::FontOptions(juce::jlimit(1.2f, 12.0f, u * 0.26f)).withStyle("Bold")));
            const char* marks[3] = { "+15", "0", "-15" };
            for (int m = 0; m < 3; ++m)
            {
                const float ty = t0 + (t1 - t0) * static_cast<float>(m) * 0.5f;
                g.drawFittedText(marks[m], juce::Rectangle<float>(0.0f, ty - u * 0.2f, gutterW(), u * 0.4f).toNearestInt(),
                                 juce::Justification::centredRight, 1, 0.6f);
            }
        }

        // The EQ curve through the band faders, faint, so the shape reads at a glance.
        {
            juce::Path curve;
            for (int i = 0; i < kNumFaders - 1; ++i)
            {
                const float v  = static_cast<float>(sliders[static_cast<std::size_t>(i)].getValue());
                const float py = trackBot - v * trackSpan;
                const float px = colCentre(i);
                if (i == 0)
                    curve.startNewSubPath(px, py);
                else
                {
                    const float prevX = colCentre(i - 1);
                    const float prevY = trackBot - static_cast<float>(sliders[static_cast<std::size_t>(i - 1)].getValue()) * trackSpan;
                    curve.cubicTo(prevX + u * 0.5f, prevY, px - u * 0.5f, py, px, py);
                }
            }
            g.setColour(accent.withAlpha(0.35f));
            g.strokePath(curve, juce::PathStrokeType(std::max(1.0f, u * 0.035f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Divider before the level fader
        const float divX = gutterW() + 7.3f * u;
        g.setColour(juce::Colour(0x80ffffff));
        g.drawLine(divX, trackTop - 2.0f, divX, trackBot + 2.0f, 1.0f);

        // Frequency labels in one clean row
        const float fontSize = juce::jlimit(1.5f, 15.0f, u * 0.34f);
        const juce::Font font(juce::FontOptions(fontSize).withStyle("Bold"));
        g.setFont(font);
        for (int i = 0; i < kNumFaders; ++i)
        {
            const bool isLvl = (i == kNumFaders - 1);
            juce::String text = juce::String::fromUTF8(faderLabels[static_cast<std::size_t>(i)]);
            if (isLvl && juce::GlyphArrangement::getStringWidth(font, text) > u * 1.1f)
                text = "VOL";
            else if (isLvl)
                text = text.toUpperCase();
            const float cx = colCentre(i);
            g.setColour(isLvl ? juce::Colour(0xffffe08a) : juce::Colour(0xfff0f3f7));
            g.drawFittedText(text, juce::Rectangle<float>(cx - u * 0.6f, 0.0f, u * 1.2f, headerH).toNearestInt(),
                             juce::Justification::centredBottom, 1, 0.8f);
        }
        juce::ignoreUnused(trackMid);
    }

    void resized() override
    {
        const float u   = unitW();
        const int topY  = juce::roundToInt(headerHeight() + 2.0f);
        const int h     = std::max(20, getHeight() - topY);
        for (int i = 0; i < kNumFaders; ++i)
        {
            const int w = std::max(8, juce::roundToInt(u));
            sliders[static_cast<std::size_t>(i)].setBounds(juce::roundToInt(colCentre(i) - u * 0.5f), topY, w, h);
        }
    }

    // Colour of the EQ curve (the pedal's accent).
    void setAccent(juce::Colour c) { accent = c; repaint(); }

    [[nodiscard]] juce::String getActiveReadout() const
    {
        for (std::size_t i = 0; i < kNumFaders; ++i)
        {
            if (sliders[i].isMouseOverOrDragging())
            {
                const float db = static_cast<float>((sliders[i].getValue() - 0.5) * 30.0);
                const juce::String sign = (db > 0.05f) ? "+" : "";
                return juce::String(faderLabels[i]) + ": " + sign + juce::String(db, 1) + " dB";
            }
        }
        return {};
    }

private:
    class FaderLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        FaderLookAndFeel() = default;

        void drawLinearSlider(juce::Graphics& g,
                              int x, int y, int width, int height,
                              float sliderPos,
                              float /*minSliderPos*/, float /*maxSliderPos*/,
                              juce::Slider::SliderStyle /*style*/,
                              juce::Slider& slider) override
        {
            const float cx    = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
            const float inset = std::min(6.0f, static_cast<float>(height) * 0.05f);
            const float top   = static_cast<float>(y) + inset;
            const float bot   = static_cast<float>(y + height) - inset;
            const float slotW = std::max(1.0f, static_cast<float>(width) * 0.1f);

            // Recessed dark fader track
            const juce::Rectangle<float> track(cx - slotW * 0.5f, top, slotW, std::max(4.0f, bot - top));
            g.setColour(juce::Colour(0xff05070a));
            g.fillRoundedRectangle(track, 1.5f);
            g.setColour(juce::Colour(0x38ffffff));
            g.drawRoundedRectangle(track, 1.5f, 0.6f);

            // BOSS off-white/cream vertical pill fader cap with soft 3D relief
            // Lit part of the track: from 0 dB for the bands, from the bottom for the level.
            const bool isLevel = static_cast<bool>(slider.getProperties()["isLevelFader"]);
            const float fromY  = isLevel ? bot : 0.5f * (top + bot);
            g.setColour(juce::Colour(isLevel ? 0xb0ffd060 : 0xa0ff6a3a));
            g.fillRoundedRectangle(cx - slotW * 0.35f, std::min(fromY, sliderPos), slotW * 0.7f, std::abs(sliderPos - fromY), 1.0f);

            const float capW = std::max(3.0f, static_cast<float>(width) * 0.56f);
            const float capH = std::max(4.0f, static_cast<float>(height) * 0.1f);
            const float cornerR = capW * 0.44f;
            const juce::Rectangle<float> cap(cx - capW * 0.5f, sliderPos - capH * 0.5f, capW, capH);

            // Soft drop shadow
            g.setColour(juce::Colour(0x99000000));
            g.fillRoundedRectangle(cap.translated(0.0f, 1.8f), cornerR);

            // Off-white / cream molded body gradient
            juce::ColourGradient cg(
                juce::Colour(0xfff4f1e8), cap.getX(), cap.getY(),
                juce::Colour(0xffccc7bc), cap.getX(), cap.getBottom(), false);
            cg.addColour(0.45, juce::Colour(0xffe7e3d8));
            g.setGradientFill(cg);
            g.fillRoundedRectangle(cap, cornerR);

            // Top specular highlight & subtle outer rim
            g.setColour(juce::Colour(0xaa8e8a80));
            g.drawRoundedRectangle(cap, cornerR, 0.85f);
            g.setColour(juce::Colour(0x88ffffff));
            g.drawRoundedRectangle(cap.reduced(0.8f), std::max(1.0f, cornerR - 0.8f), 0.7f);

            // Dark center indicator groove across the pill cap
            g.setColour(juce::Colour(0xff2a2d32));
            g.fillRect(cap.getX() + 1.5f, sliderPos - 0.9f, cap.getWidth() - 3.0f, 1.8f);
        }
    };

    std::array<const char*, kNumFaders> faderLabels;
    bool bassFilterCurves = false;
    juce::Colour accent { 0xffff7a45 };
    FaderLookAndFeel laf;
    std::array<juce::Slider, kNumFaders> sliders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, kNumFaders> attachments;
};

} // namespace BossBD2Sim::UI
