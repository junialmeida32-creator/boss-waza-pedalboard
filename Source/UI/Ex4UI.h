#pragma once

#include "../DSP/ExtraPedalSpecs.h"
#include "PtBR.h"

#include <array>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

/**
 * Screen side of the EX-4: what its display shows, what a touch on it means and how its knobs read.
 * The pedal and the editor under the board share all of it. Coordinates are artwork pixels.
 */
namespace BossBD2Sim::UI
{

/** Percent sign, comma decimals and units of a time knob that runs from 20 ms to 2 s. */
inline juce::String delayTimeText(float v)
{
    const double ms = 20.0 * std::pow(100.0, static_cast<double>(v));
    return ms >= 1000.0 ? juce::String(ms / 1000.0, 2).replaceCharacter('.', ',') + " s" : juce::String(juce::roundToInt(ms)) + " ms";
}

inline juce::Colour fxGroupColour(FxGroup g) noexcept
{
    static constexpr std::uint32_t kColours[] = { 0xfff2c037u, 0xffb48cffu, 0xffe59a4au, 0xffff6a4du, 0xff38cfc0u, 0xff57a8ffu, 0xff6fd65au };
    return juce::Colour(kColours[static_cast<std::size_t>(juce::jlimit(0, 6, static_cast<int>(g)))]);
}

/** Splits "ex4_b2_p3" into block 1 and knob 2; knob is -1 for the other parameters of a block. */
struct Ex4Ref
{
    int block = -1, knob = -1;
    static Ex4Ref of(const juce::String& id)
    {
        if (!id.startsWith("ex4_b") || id.length() < 8 || id[6] != '_')
            return {};
        Ex4Ref r { static_cast<int>(id[5] - '1'), -1 };
        if (id[7] == 'p')
            r.knob = static_cast<int>(id[8] - '1');
        return r;
    }
};

inline juce::String ex4Param(int block, const char* what) { return "ex4_b" + juce::String(block + 1) + "_" + what; }
inline juce::String ex4Knob(int block, int knob) { return "ex4_b" + juce::String(block + 1) + "_p" + juce::String(knob + 1); }

/** The pedal's settings, read for the screen. */
class Ex4Model
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    explicit Ex4Model(APVTS& s) : apvts(s) {}

    [[nodiscard]] int structure() const { return choice("ex4_structure", 3); }
    [[nodiscard]] int typeIndex(int block) const { return choice(ex4Param(block, "type"), kNumFxTypes - 1); }
    [[nodiscard]] const FxType& type(int block) const { return kFxTypes[static_cast<std::size_t>(typeIndex(block))]; }
    [[nodiscard]] bool isOn(int block) const { return value(ex4Param(block, "on")) >= 0.5f; }
    [[nodiscard]] const FxKnob& knob(int block, int k) const { return type(block).knobs[static_cast<std::size_t>(k)]; }

    /** A knob's position in the words of the effect that is in the block now. */
    [[nodiscard]] juce::String knobText(int block, int k, float v) const
    {
        const auto& q = knob(block, k);
        if (q.label == nullptr)
            return "-";
        if (q.choices != nullptr)
        {
            const auto names = juce::StringArray::fromTokens(juce::String::fromUTF8(q.choices), "|", "");
            return names[juce::jlimit(0, names.size() - 1, juce::roundToInt(v * static_cast<float>(names.size() - 1)))];
        }
        const juce::String unit(q.unit != nullptr ? q.unit : "");
        const int scaled = juce::roundToInt(q.lo + (q.hi - q.lo) * v);
        if (unit == "ms")
            return delayTimeText(v);
        if (unit == "ST")
            return (scaled > 0 ? "+" : "") + juce::String(scaled) + (std::abs(scaled) == 1 ? " semitom" : " semitons");
        if (unit == "cent")
            return (scaled > 0 ? "+" : "") + juce::String(scaled) + " cents";
        return juce::String(juce::roundToInt(v * 100.0f));
    }
    [[nodiscard]] juce::String knobText(int block, int k) const { return knobText(block, k, value(ex4Knob(block, k))); }

    /** Loads an effect into a block with that effect's own starting positions. */
    void setType(int block, int t)
    {
        set(ex4Param(block, "type"), static_cast<float>(t));
        const auto& knobs = kFxTypes[static_cast<std::size_t>(t)].knobs;
        for (int k = 0; k < kFxKnobs; ++k)
            set(ex4Knob(block, k), knobs[static_cast<std::size_t>(k)].label != nullptr ? knobs[static_cast<std::size_t>(k)].def : 0.5f);
        set(ex4Param(block, "on"), 1.0f);
    }
    void toggle(int block) { set(ex4Param(block, "on"), isOn(block) ? 0.0f : 1.0f); }
    void nextStructure() { set("ex4_structure", static_cast<float>((structure() + 1) % 4)); }

    /** The 65 effects, by group. */
    void showTypeMenu(int block, juce::Component& target)
    {
        juce::PopupMenu menu;
        const int current = typeIndex(block);
        menu.addSectionHeader("EFEITO DO BLOCO " + juce::String(block + 1));
        for (int g = 0; g < static_cast<int>(FxGroup::Count); ++g)
        {
            juce::PopupMenu sub;
            for (int t = 0; t < kNumFxTypes; ++t)
                if (static_cast<int>(kFxTypes[static_cast<std::size_t>(t)].group) == g)
                    sub.addItem(t + 1, juce::String::fromUTF8(kFxTypes[static_cast<std::size_t>(t)].name), true, t == current);
            menu.addSubMenu(juce::String::fromUTF8(kFxGroupNames[static_cast<std::size_t>(g)]), sub, true, nullptr,
                            static_cast<int>(type(block).group) == g);
        }
        juce::Component::SafePointer<juce::Component> safe(&target);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target),
                           [safe, block, model = *this](int choice) mutable
                           {
                               if (safe != nullptr && choice > 0)
                                   model.setType(block, choice - 1);
                           });
    }

private:
    [[nodiscard]] float value(const juce::String& id) const
    {
        const auto* p = apvts.getRawParameterValue(id);
        return p != nullptr ? p->load(std::memory_order_relaxed) : 0.0f;
    }
    [[nodiscard]] int choice(const juce::String& id, int max) const { return juce::jlimit(0, max, juce::roundToInt(value(id))); }
    void set(const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(v));
            p->endChangeGesture();
        }
    }
    APVTS& apvts;
};

inline juce::String ex4KnobTip(const Ex4Model& m, int block, int k)
{
    const auto& q = m.knob(block, k);
    const juce::String effect = juce::String::fromUTF8(m.type(block).name), where = "bloco " + juce::String(block + 1);
    if (q.label == nullptr)
        return juce::String::fromUTF8("J-EX \xc2\xb7 KNOB ") + juce::String(k + 1) + juce::String::fromUTF8("\nSem função no efeito do ") + where + " (" + effect + ").";
    return juce::String::fromUTF8("J-EX \xc2\xb7 ") + juce::String::fromUTF8(q.label) + "\nAjuste do efeito " + effect + ", no " + where + ".";
}

inline constexpr float kEx4Lcd[4] = { 66.0f, 58.0f + 22.0f, 308.0f, 142.0f };

/** Everything the display shows, so the editor can tell when it has to be painted again. */
struct Ex4Screen
{
    int structure = 0, selected = 0;
    bool on = true;
    std::array<int, kNumFxBlocks> type { 0, 17, 50, 61 };
    std::array<bool, kNumFxBlocks> blockOn { true, true, true, true };
    std::array<juce::String, kFxKnobs> values;

    bool operator==(const Ex4Screen&) const = default;

    static Ex4Screen read(const Ex4Model& m, int selected, bool on)
    {
        Ex4Screen s;
        s.structure = m.structure();
        s.selected  = selected;
        s.on        = on;
        for (int b = 0; b < kNumFxBlocks; ++b)
        {
            s.type[static_cast<std::size_t>(b)]    = m.typeIndex(b);
            s.blockOn[static_cast<std::size_t>(b)] = m.isOn(b);
        }
        for (int k = 0; k < kFxKnobs; ++k)
            s.values[static_cast<std::size_t>(k)] = m.knobText(selected, k);
        return s;
    }
};

/** Where a block sits on the display, relative to its top left corner (308 wide). */
inline juce::Rectangle<float> ex4BlockRect(int structure, int block) noexcept
{
    constexpr float kTop = 6.0f, kTall = 46.0f, kHalf = 21.0f;
    const float lower = kTop + kTall - kHalf;
    if (structure == 1) // (1 > 2) beside (3 > 4)
        return { block % 2 == 0 ? 34.0f : 160.0f, block < 2 ? kTop : lower, 114.0f, kHalf };
    if (structure == 2) // 1 > (2 beside 3) > 4
        return block == 0 ? juce::Rectangle<float>(16.0f, kTop + 11.0f, 80.0f, 24.0f)
               : block == 3 ? juce::Rectangle<float>(212.0f, kTop + 11.0f, 80.0f, 24.0f)
                            : juce::Rectangle<float>(114.0f, block == 1 ? kTop : lower, 80.0f, kHalf);
    if (structure == 3) // 1 > 2 > (3 beside 4)
        return block < 2 ? juce::Rectangle<float>(16.0f + 98.0f * static_cast<float>(block), kTop + 11.0f, 80.0f, 24.0f)
                         : juce::Rectangle<float>(212.0f, block == 2 ? kTop : lower, 80.0f, kHalf);
    return { 12.0f + 72.0f * static_cast<float>(block), kTop + 7.0f, 64.0f, 32.0f };
}

inline constexpr int kEx4TouchName = 4; // the effect's name: opens the list

/** What is under a point of the display: a block, kEx4TouchName, or -1. */
inline int ex4TouchAt(juce::Point<float> p, int structure) noexcept
{
    for (int b = 0; b < kNumFxBlocks; ++b)
        if (ex4BlockRect(structure, b).expanded(3.0f).contains(p))
            return b;
    return p.y >= 58.0f && p.y < 86.0f ? kEx4TouchName : -1;
}

inline void drawEx4Screen(juce::Graphics& g, juce::Rectangle<float> r, const Ex4Screen& v)
{
    const juce::Graphics::ScopedSaveState ss(g);
    g.addTransform(juce::AffineTransform::scale(r.getWidth() / kEx4Lcd[2]).translated(r.getX(), r.getY()));
    const juce::Rectangle<float> lcd(0.0f, 0.0f, kEx4Lcd[2], kEx4Lcd[3]);
    g.setColour(juce::Colour(0xff050608));
    g.fillRoundedRectangle(lcd, 7.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff151b26), 0.0f, 0.0f, juce::Colour(0xff0a0e15), 0.0f, lcd.getHeight(), false));
    g.fillRoundedRectangle(lcd.reduced(3.0f), 5.0f);

    auto font = [](float h) { return juce::Font(juce::FontOptions(h).withStyle("Bold")); };
    auto line = [&g](float x1, float y1, float x2, float y2) { g.drawLine(x1, y1, x2, y2, 2.0f); };

    // Signal path behind the blocks, left to right
    g.setColour(juce::Colour(v.on ? 0xff8d9bb0u : 0xff3d4654u));
    constexpr float kMid = 29.0f, kUp = 16.5f, kLow = 41.5f;
    auto fork = [&](float x1, float x2) // two lanes between x1 and x2
    {
        line(x1, kUp, x1, kLow);
        line(x2, kUp, x2, kLow);
        line(x1, kUp, x2, kUp);
        line(x1, kLow, x2, kLow);
    };
    if (v.structure == 1)      { line(6.0f, kMid, 22.0f, kMid); fork(22.0f, 286.0f); line(286.0f, kMid, 302.0f, kMid); }
    else if (v.structure == 2) { line(6.0f, kMid, 105.0f, kMid); fork(105.0f, 203.0f); line(203.0f, kMid, 302.0f, kMid); }
    else if (v.structure == 3) { line(6.0f, kMid, 203.0f, kMid); fork(203.0f, 298.0f); line(298.0f, kMid, 303.0f, kMid); }
    else                       line(6.0f, kMid, 302.0f, kMid);

    for (int b = 0; b < kNumFxBlocks; ++b)
    {
        const auto i    = static_cast<std::size_t>(b);
        const auto& t   = kFxTypes[static_cast<std::size_t>(v.type[i])];
        const auto box  = ex4BlockRect(v.structure, b);
        const bool lit  = v.on && v.blockOn[i];
        const auto tint = fxGroupColour(t.group);
        g.setColour(juce::Colour(0xff10151d));
        g.fillRoundedRectangle(box, 4.0f);
        g.setColour(lit ? tint : tint.withMultipliedSaturation(0.35f).withAlpha(0.22f));
        g.fillRoundedRectangle(box, 4.0f);
        g.setColour(lit ? juce::Colour(0xff101318) : juce::Colour(0xff9fa9b8));
        const bool tall = box.getHeight() > 28.0f;
        g.setFont(font(tall ? 10.0f : 9.5f));
        g.drawFittedText(juce::String(b + 1) + (tall ? "\n" : "  ") + juce::String::fromUTF8(t.name), box.reduced(3.0f, 1.0f).toNearestInt(),
                         juce::Justification::centred, tall ? 2 : 1, 0.55f);
        if (b == v.selected)
        {
            g.setColour(juce::Colours::white);
            g.drawRoundedRectangle(box.expanded(1.5f), 5.0f, 1.8f);
        }
    }

    // The selected block: its effect and what the six knobs are set to
    const auto sel    = static_cast<std::size_t>(v.selected);
    const auto& t     = kFxTypes[static_cast<std::size_t>(v.type[sel])];
    const bool lit    = v.on && v.blockOn[sel];
    const auto accent = fxGroupColour(t.group);
    const juce::Rectangle<float> name(9.0f, 60.0f, 290.0f, 22.0f);
    g.setColour(accent.withAlpha(lit ? 0.24f : 0.10f));
    g.fillRoundedRectangle(name, 4.0f);
    g.setColour(lit ? juce::Colours::white : juce::Colour(0xff9fa9b8));
    g.setFont(font(16.0f));
    g.drawText(juce::String(v.selected + 1) + "  " + juce::String::fromUTF8(t.name), name.withTrimmedLeft(8.0f).withWidth(178.0f), juce::Justification::centredLeft, true);
    g.setFont(font(10.0f));
    g.setColour(lit ? accent : juce::Colour(0xff9fa9b8));
    g.drawFittedText(!v.on ? juce::String("PEDAL DESLIGADO") : v.blockOn[sel] ? juce::String::fromUTF8(kFxGroupNames[static_cast<std::size_t>(t.group)]) : juce::String("BLOCO DESLIGADO"),
                     juce::Rectangle<float>(184.0f, 60.0f, 96.0f, 22.0f).toNearestInt(), juce::Justification::centredRight, 1, 0.7f);
    juce::Path arrow;
    arrow.addTriangle(285.0f, 68.5f, 293.0f, 68.5f, 289.0f, 74.5f);
    g.fillPath(arrow);

    for (int k = 0; k < kFxKnobs; ++k)
    {
        const auto& q = t.knobs[static_cast<std::size_t>(k)];
        if (q.label == nullptr)
            continue;
        const juce::Rectangle<float> cell(9.0f + 98.0f * static_cast<float>(k % 3), k < 3 ? 86.0f : 112.0f, 94.0f, 25.0f);
        g.setColour(juce::Colour(0xff9fb0c8));
        g.setFont(font(9.0f));
        g.drawFittedText(juce::String::fromUTF8(q.label), cell.withHeight(11.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour(juce::Colours::white.withAlpha(lit ? 1.0f : 0.6f));
        g.setFont(font(12.5f));
        g.drawFittedText(v.values[static_cast<std::size_t>(k)], cell.withTrimmedTop(11.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
    }
}

} // namespace BossBD2Sim::UI
