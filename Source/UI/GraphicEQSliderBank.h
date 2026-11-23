#pragma once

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
            addAndMakeVisible(s);

            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
                apvts, paramIds[i], s);
        }
    }

    ~GraphicEQSliderBank() override
    {
        for (auto& s : sliders)
            s.setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        const auto b          = getLocalBounds().toFloat();
        const float colW      = b.getWidth() / static_cast<float>(kNumFaders);
        const float headerH   = b.getHeight() * 0.17f;
        const float trackTop  = headerH + 6.0f;
        const float trackBot  = b.getHeight() - 8.0f;
        const float trackMid  = 0.5f * (trackTop + trackBot);
        const float trackSpan = std::max(8.0f, trackBot - trackTop);

        // Optional subtle red filter curves in background (GEB-7)
        if (bassFilterCurves)
        {
            g.setColour(juce::Colour(0x55d83b2d));
            for (int i = 0; i < 7; ++i)
            {
                const float cx = (static_cast<float>(i) + 0.5f) * colW;
                juce::Path curve;
                curve.startNewSubPath(cx - colW * 0.45f, trackMid);
                curve.quadraticTo(cx, trackMid - trackSpan * 0.24f, cx + colW * 0.45f, trackMid);
                g.strokePath(curve, juce::PathStrokeType(1.0f));
            }
        }

        // Horizontal white scale tick marks between each EQ track (+15, +10, +5, 0, -5, -10, -15)
        for (int step = 0; step <= 6; ++step)
        {
            const float frac = static_cast<float>(step) / 6.0f;
            const float ty   = trackTop + frac * trackSpan;
            const bool major = (step == 0 || step == 3 || step == 6);
            g.setColour(major ? juce::Colour(0xccffffff) : juce::Colour(0x66ffffff));
            const float halfTick = major ? colW * 0.22f : colW * 0.14f;

            for (int gap = 1; gap <= 6; ++gap)
            {
                const float gx = static_cast<float>(gap) * colW;
                g.drawLine(gx - halfTick, ty, gx + halfTick, ty, major ? 1.0f : 0.75f);
            }
            // Center 0 dB hairline behind all 8 tracks
            if (step == 3)
            {
                g.setColour(juce::Colour(0x55ffffff));
                for (int i = 0; i < kNumFaders; ++i)
                {
                    const float cx = (static_cast<float>(i) + 0.5f) * colW;
                    g.drawLine(cx - colW * 0.34f, ty, cx + colW * 0.34f, ty, 0.9f);
                }
            }
        }

        // Vertical white divider line between 7th EQ band and Level
        const float divX = 7.0f * colW;
        g.setColour(juce::Colour(0xddffffff));
        g.drawLine(divX, headerH * 0.55f, divX, trackBot + 2.0f, 1.15f);

        // Top frequency / Level labels with white angled pointer lines to each track
        const float fontSize = std::max(6.8f, colW * 0.25f);
        g.setFont(juce::Font(juce::FontOptions(fontSize).withStyle("Bold")));
        for (int i = 0; i < kNumFaders; ++i)
        {
            const bool isLvl = (i == kNumFaders - 1);
            const float cx   = (static_cast<float>(i) + 0.5f) * colW;
            const float lblY = (i % 2 == 0 || isLvl) ? 0.0f : headerH * 0.28f;
            const float lblH = headerH * 0.48f;
            const float shiftX = (i < 7) ? -colW * 0.08f : 0.0f;

            g.setColour(juce::Colour(0xfff0f3f7));
            g.drawFittedText(faderLabels[static_cast<std::size_t>(i)],
                             juce::roundToInt(cx - colW * 0.52f + shiftX),
                             juce::roundToInt(lblY),
                             juce::roundToInt(colW * 1.04f),
                             juce::roundToInt(std::max(9.0f, lblH)),
                             juce::Justification::centred, 1, 0.72f);

            // Angled white pointer line from label bottom to track top
            g.setColour(juce::Colour(0xbbffffff));
            const float lineStartY = lblY + std::max(8.5f, lblH * 0.85f);
            g.drawLine(cx + shiftX, lineStartY, cx, trackTop - 2.0f, 0.85f);
        }
    }

    void resized() override
    {
        const float colW    = static_cast<float>(getWidth()) / static_cast<float>(kNumFaders);
        const float headerH = static_cast<float>(getHeight()) * 0.17f;
        const int topY      = juce::roundToInt(headerH);
        const int h         = std::max(20, getHeight() - topY - 2);
        for (int i = 0; i < kNumFaders; ++i)
        {
            const int x = juce::roundToInt(static_cast<float>(i) * colW);
            const int w = std::max(8, juce::roundToInt(colW));
            sliders[static_cast<std::size_t>(i)].setBounds(x, topY, w, h);
        }
    }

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
                              juce::Slider& /*slider*/) override
        {
            const float cx    = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
            const float top   = static_cast<float>(y) + 6.0f;
            const float bot   = static_cast<float>(y + height) - 6.0f;
            const float slotW = std::max(2.6f, static_cast<float>(width) * 0.13f);

            // Recessed dark fader track
            const juce::Rectangle<float> track(cx - slotW * 0.5f, top, slotW, std::max(4.0f, bot - top));
            g.setColour(juce::Colour(0xff05070a));
            g.fillRoundedRectangle(track, 1.5f);
            g.setColour(juce::Colour(0x38ffffff));
            g.drawRoundedRectangle(track, 1.5f, 0.6f);

            // BOSS off-white/cream vertical pill fader cap with soft 3D relief
            const float capW = std::max(9.0f, static_cast<float>(width) * 0.46f);
            const float capH = std::max(12.0f, static_cast<float>(height) * 0.16f);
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
    FaderLookAndFeel laf;
    std::array<juce::Slider, kNumFaders> sliders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, kNumFaders> attachments;
};

} // namespace BossBD2Sim::UI
