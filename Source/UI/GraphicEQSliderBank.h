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
                        juce::Colour levelThumbAccent = juce::Colour(0xffdfe5ee))
        : faderLabels(labels),
          laf(levelThumbAccent)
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
        const auto b     = getLocalBounds().toFloat();
        const float colW = b.getWidth() / static_cast<float>(kNumFaders);
        const float topY = 14.0f;
        const float botY = b.getHeight() - 18.0f;
        const float midY = 0.5f * (topY + botY);

        // Center 0 dB detent hairlines behind faders
        g.setColour(juce::Colour(0x55ffffff));
        for (int i = 0; i < kNumFaders; ++i)
        {
            const float cx = (static_cast<float>(i) + 0.5f) * colW;
            g.drawHorizontalLine(juce::roundToInt(midY), cx - colW * 0.30f, cx + colW * 0.30f);
        }

        // Frequency / LEVEL labels at bottom
        g.setFont(juce::Font(juce::FontOptions(std::max(7.2f, colW * 0.24f)).withStyle("Bold")));
        for (int i = 0; i < kNumFaders; ++i)
        {
            const bool isLvl = (i == kNumFaders - 1);
            g.setColour(isLvl ? juce::Colour(0xffffd878) : juce::Colour(0xffdbe2ec));
            const int x = juce::roundToInt(static_cast<float>(i) * colW);
            const int w = juce::roundToInt(colW);
            g.drawFittedText(faderLabels[static_cast<std::size_t>(i)],
                             x, juce::roundToInt(b.getHeight() - 16.0f), w, 14,
                             juce::Justification::centred, 1, 0.72f);
        }
    }

    void resized() override
    {
        const float colW = static_cast<float>(getWidth()) / static_cast<float>(kNumFaders);
        const int h      = std::max(20, getHeight() - 28);
        for (int i = 0; i < kNumFaders; ++i)
        {
            const int x = juce::roundToInt(static_cast<float>(i) * colW);
            const int w = std::max(8, juce::roundToInt(colW));
            sliders[static_cast<std::size_t>(i)].setBounds(x, 8, w, h);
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
        explicit FaderLookAndFeel(juce::Colour lvlAccent) : levelAccent(lvlAccent) {}

        void drawLinearSlider(juce::Graphics& g,
                              int x, int y, int width, int height,
                              float sliderPos,
                              float /*minSliderPos*/, float /*maxSliderPos*/,
                              juce::Slider::SliderStyle /*style*/,
                              juce::Slider& slider) override
        {
            const float cx    = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
            const float top   = static_cast<float>(y) + 6.0f;
            const float bot   = static_cast<float>(y + height) - 6.0f;
            const float slotW = std::max(2.6f, static_cast<float>(width) * 0.12f);

            // Recessed dark fader track
            const juce::Rectangle<float> track(cx - slotW * 0.5f, top, slotW, std::max(4.0f, bot - top));
            g.setColour(juce::Colour(0xff06080b));
            g.fillRoundedRectangle(track, 1.5f);
            g.setColour(juce::Colour(0x44ffffff));
            g.drawRoundedRectangle(track, 1.5f, 0.6f);

            // BOSS molded fader cap
            const bool isLvl = static_cast<bool>(slider.getProperties().getWithDefault("isLevelFader", false));
            const float capW = std::max(10.0f, static_cast<float>(width) * 0.66f);
            const float capH = std::max(7.0f, static_cast<float>(height) * 0.11f);
            const juce::Rectangle<float> cap(cx - capW * 0.5f, sliderPos - capH * 0.5f, capW, capH);

            g.setColour(juce::Colour(0x88000000));
            g.fillRoundedRectangle(cap.translated(0.0f, 1.5f), 2.0f);

            juce::ColourGradient cg(
                isLvl ? juce::Colour(0xff424954) : juce::Colour(0xff2c3138), cap.getX(), cap.getY(),
                juce::Colour(0xff101318), cap.getX(), cap.getBottom(), false);
            g.setGradientFill(cg);
            g.fillRoundedRectangle(cap, 2.0f);

            g.setColour(isLvl ? levelAccent : juce::Colour(0xff6b7380));
            g.drawRoundedRectangle(cap, 2.0f, 0.9f);

            // White center grip line on fader cap
            g.setColour(isLvl ? juce::Colour(0xffffd878) : juce::Colour(0xfff4f7fb));
            g.fillRect(cap.getX() + 2.0f, sliderPos - 0.8f, cap.getWidth() - 4.0f, 1.6f);
        }

    private:
        juce::Colour levelAccent;
    };

    std::array<const char*, kNumFaders> faderLabels;
    FaderLookAndFeel laf;
    std::array<juce::Slider, kNumFaders> sliders;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, kNumFaders> attachments;
};

} // namespace BossBD2Sim::UI
