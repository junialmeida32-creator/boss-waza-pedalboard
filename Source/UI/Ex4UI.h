#pragma once

#include "../DSP/ExtraPedalSpecs.h"
#include "../Presets/Ex4Memories.h"
#include "PtBR.h"

#include <array>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

/**
 * Screen side of the J-EX (EX-4): what its colour display shows, what its knobs and buttons do on each
 * page, and how its settings read. The pedal on the board and the editor under it are two views
 * (Ex4Panel.h) of the one Ex4Controller. The display is 320 x 240, as on the original.
 */
namespace BossBD2Sim::UI
{

/** Units of a time knob that runs from 20 ms to 2 s. */
inline juce::String delayTimeText(float v)
{
    const double ms = 20.0 * std::pow(100.0, static_cast<double>(v));
    return ms >= 1000.0 ? juce::String(ms / 1000.0, 2).replaceCharacter('.', ',') + " s" : juce::String(juce::roundToInt(ms)) + " ms";
}

/** Splits "ex4_b2_p11" into block 1 and knob 10; knob is -1 for the other parameters of a block. */
struct Ex4Ref
{
    int block = -1, knob = -1;
    static Ex4Ref of(const juce::String& id)
    {
        if (!id.startsWith("ex4_b") || id.length() < 8 || id[6] != '_' || id[5] < '1' || id[5] > '4')
            return {};
        Ex4Ref r { static_cast<int>(id[5] - '1'), -1 };
        if (id[7] == 'p')
            r.knob = id.substring(8).getIntValue() - 1;
        return r;
    }
};

inline juce::String ex4Param(int block, const char* what) { return "ex4_b" + juce::String(block + 1) + "_" + what; }
inline juce::String ex4Knob(int block, int knob) { return "ex4_b" + juce::String(block + 1) + "_p" + juce::String(knob + 1); }

/** Short name and colour of an effect's tile, after the original's screen. */
struct Ex4Badge
{
    const char* code;
    juce::uint32 colour;
};
inline Ex4Badge ex4Badge(int typeIndex) noexcept
{
    constexpr juce::uint32 blue = 0xff2f80ffu, sky = 0xff74c8ffu, gold = 0xffe8a02eu, wood = 0xffd8773au, yellow = 0xfff7d51du,
                           teal = 0xff25c9b5u, green = 0xff52cf4bu, white = 0xfff4f6f8u, magenta = 0xfff24fe8u;
    const auto& t   = kFxTypes[static_cast<std::size_t>(juce::jlimit(0, kNumFxTypes - 1, typeIndex))];
    const int kind = static_cast<int>(t.fixedValue);
    switch (t.engine)
    {
        case FxEngine::CS3: case FxEngine::CP1X: case FxEngine::Comp: case FxEngine::BC1X: return { "CMP", blue };
        case FxEngine::Limiter:       return { "LM", blue };
        case FxEngine::SlowGear:      return { "SG", blue };
        case FxEngine::Pitch:         return { t.fixedParam == 2 ? "TD" : "PS", sky };
        case FxEngine::Harmonist:     return { "HRM", sky };
        case FxEngine::Bend:          return { kind == 0 ? "SBD" : "PBD", sky };
        case FxEngine::OC2: case FxEngine::PolyOctave: return { "OC", gold };
        case FxEngine::AC2:           return { "AC", wood };
        case FxEngine::AD2:           return { "RES", wood };
        case FxEngine::Body:          return { t.fixedParam == 4 ? "ACB" : "BDY", wood };
        case FxEngine::Defretter:     return { "DF", wood };
        case FxEngine::Sitar:         return { "SIT", wood };
        case FxEngine::Synth:         return { "SYN", wood };
        case FxEngine::ParaEq: case FxEngine::FullEq: return { "PEQ", teal };
        case FxEngine::GraphicEq:     return { "GEQ", teal };
        case FxEngine::Enhancer:      return { "ENH", teal };
        case FxEngine::SweepWah:      return { kind == 1 ? "AW" : kind == 2 ? "FLT" : "TW", teal };
        case FxEngine::PedalWah: case FxEngine::WahTypes: return { "WAH", teal };
        case FxEngine::Humanizer:     return { "HUM", teal };
        case FxEngine::Feedbacker:    return { "FB", teal };
        case FxEngine::CE2: case FxEngine::Chorus: return { "CHO", green };
        case FxEngine::DC2:           return { "DIM", green };
        case FxEngine::Flanger: case FxEngine::BassFlanger: return { "FL", green };
        case FxEngine::Phaser: case FxEngine::VintagePhaser: return { "PH", green };
        case FxEngine::Vibe:          return { "CVB", green };
        case FxEngine::Rotary:        return { "ROT", green };
        case FxEngine::Vibrato:       return { "VIB", green };
        case FxEngine::Tremolo:       return { "TR", green };
        case FxEngine::Pan:           return { "PAN", green };
        case FxEngine::Ring: case FxEngine::SmartRing: return { "RM", green };
        case FxEngine::Slicer:        return { "SL", green };
        case FxEngine::Delay: case FxEngine::DM2: case FxEngine::RE2: case FxEngine::DelayTypes: return { "DLY", white };
        case FxEngine::RV6: case FxEngine::StudioVerb: return { "REV", magenta };
        default:                      return { "ODDS", yellow };
    }
}

inline juce::String ex4FreqText(double hz)
{
    return hz >= 1000.0 ? juce::String(hz / 1000.0, hz >= 9950.0 ? 0 : 1).replaceCharacter('.', ',') + " kHz" : juce::String(juce::roundToInt(hz)) + " Hz";
}

/** The pedal's settings and how they read. */
class Ex4Model
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    explicit Ex4Model(APVTS& s) : apvts(s) {}

    [[nodiscard]] Ex4Wiring structure() const { return static_cast<Ex4Wiring>(choice("ex4_structure", 4)); }
    [[nodiscard]] int typeIndex(int block) const { return choice(ex4Param(block, "type"), kNumFxTypes - 1); }
    [[nodiscard]] const FxType& type(int block) const { return kFxTypes[static_cast<std::size_t>(typeIndex(block))]; }
    [[nodiscard]] bool isOn(int block) const { return value(ex4Param(block, "on")) >= 0.5f; }
    [[nodiscard]] const FxKnob& knob(int block, int k) const { return type(block).knobs[static_cast<std::size_t>(k)]; }
    [[nodiscard]] float value(const juce::String& id) const
    {
        const auto* p = apvts.getRawParameterValue(id);
        return p != nullptr ? p->load(std::memory_order_relaxed) : 0.0f;
    }
    [[nodiscard]] int choice(const juce::String& id, int max) const { return juce::jlimit(0, max, juce::roundToInt(value(id))); }

    /** A knob's position in the words of the effect that is in the block now. */
    [[nodiscard]] static juce::String knobText(const FxKnob& q, float v)
    {
        if (q.label == nullptr)
            return "-";
        if (q.choices != nullptr)
        {
            const auto names = optionsOf(q);
            return names[juce::jlimit(0, names.size() - 1, juce::roundToInt(v * static_cast<float>(names.size() - 1)))];
        }
        const juce::String unit(q.unit != nullptr ? q.unit : "");
        const int scaled = juce::roundToInt(q.lo + (q.hi - q.lo) * v);
        const auto sign  = scaled > 0 ? "+" : "";
        const auto x     = static_cast<double>(v);
        if (unit == "ms")
            return delayTimeText(v);
        if (unit == "ST")
            return sign + juce::String(scaled) + (std::abs(scaled) == 1 ? " semitom" : " semitons");
        if (unit == "cent")
            return sign + juce::String(scaled) + " cents";
        if (unit == "dB")
            return decibels(v);
        if (unit == "deg")
        {
            const int steps = std::abs(scaled);
            if (steps == 0)
                return juce::String::fromUTF8("uníssono");
            const auto name = steps == 7 ? juce::String("oitava") : steps == 14 ? juce::String("2 oitavas") : juce::String(steps + 1) + juce::String::fromUTF8("ª");
            return name + (scaled > 0 ? " acima" : " abaixo");
        }
        if (unit == "eqHz")
            return ex4FreqText(20.0 * std::pow(800.0, x));
        if (unit == "loCut")
            return v <= 0.005f ? juce::String("desligado") : ex4FreqText(10.0 * std::pow(80.0, x));
        if (unit == "hiCut")
            return v >= 0.995f ? juce::String("desligado") : ex4FreqText(630.0 * std::pow(32.0, x));
        return juce::String(juce::roundToInt(v * 100.0f));
    }
    [[nodiscard]] juce::String knobText(int block, int k, float v) const { return knobText(knob(block, k), v); }

    /** The parameter an ASSIGN link moves, for its own settings ("ex4_as3_min"); empty when it calls a function. */
    [[nodiscard]] juce::String assignTarget(const juce::String& id) const
    {
        if (!id.startsWith("ex4_as"))
            return {};
        const int t = juce::roundToInt(value(id.substring(0, 7) + "_target")) - kEx4FirstParamTarget;
        return t >= 0 && t < ex4p::FirstAssign ? juce::String(getExtraPedalSpec(PedalID::EX4)->params[static_cast<std::size_t>(t)].id) : juce::String();
    }
    [[nodiscard]] static bool isAssignEnd(const juce::String& id) { return id.startsWith("ex4_as") && (id.endsWith("_min") || id.endsWith("_max")); }

    /** Any of the pedal's parameters, as its screen writes it. */
    [[nodiscard]] juce::String valueText(const juce::String& id, float v) const
    {
        if (const auto ref = Ex4Ref::of(id); ref.knob >= 0)
            return knobText(ref.block, ref.knob, v);
        if (isAssignEnd(id)) // reads as the setting it belongs to
        {
            const auto to = assignTarget(id);
            return to.isEmpty() ? juce::String("-") : valueText(to, apvts.getParameter(to)->convertFrom0to1(v));
        }
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
            return ptbr::choiceFor(id, c->choices[juce::jlimit(0, c->choices.size() - 1, juce::roundToInt(v))]);
        const auto x = static_cast<double>(v);
        if (id == "ex4_bpm")
            return juce::String(juce::roundToInt(v));
        if (id == "ex4_eq_low" || id == "ex4_eq_mid" || id == "ex4_eq_high")
            return decibels(v);
        if (id == "ex4_eq_mid_hz")
            return ex4FreqText(100.0 * std::pow(50.0, x));
        if (id == "ex4_eq_low_cut")
            return v <= 0.005f ? juce::String("desligado") : ex4FreqText(10.0 * std::pow(80.0, x));
        if (id == "ex4_eq_high_cut")
            return v >= 0.995f ? juce::String("desligado") : ex4FreqText(630.0 * std::pow(32.0, x));
        if (id == "ex4_balance")
        {
            const int b = juce::roundToInt(v * 100.0f);
            return "A" + juce::String(100 - b) + " B" + juce::String(b);
        }
        if (id == "ex4_int_time")
            return juce::String(0.1 * std::pow(100.0, x), 1).replaceCharacter('.', ',') + " s";
        if (id == "ex4_wave_rate")
            return juce::String(0.05 * std::pow(200.0, x), x < 0.5 ? 2 : 1).replaceCharacter('.', ',') + " Hz";
        if (id == "ex4_in_gain")
            return (v > 0.5f ? "+" : "") + juce::String(-10.0 + 20.0 * x, 1).replaceCharacter('.', ',') + " dB";
        if (id == "ex4_sr_adjust" && v < 0.005f)
            return "desligado";
        if (id == "ex4_ns_threshold" || id == "ex4_ns2_threshold")
            return juce::String(juce::roundToInt(-75.0f + 50.0f * v)) + " dB";
        return juce::String(juce::roundToInt(v * 100.0f));
    }

    /** Number of positions of a selector, or 0 for a knob that moves smoothly. */
    [[nodiscard]] int positions(const juce::String& id) const
    {
        if (const auto ref = Ex4Ref::of(id); ref.knob >= 0)
        {
            const auto& q = knob(ref.block, ref.knob);
            const juce::String unit(q.unit != nullptr ? q.unit : "");
            return q.choices != nullptr ? optionsOf(q).size() : unit == "ST" || unit == "deg" ? juce::roundToInt(q.hi - q.lo) + 1 : 0;
        }
        if (isAssignEnd(id))
            return assignTarget(id).isEmpty() ? 0 : positions(assignTarget(id));
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
            return c->choices.size();
        return 0;
    }
    [[nodiscard]] float normalised(const juce::String& id) const
    {
        const auto* p = apvts.getParameter(id);
        return p != nullptr ? p->getValue() : 0.0f;
    }
    void turn(const juce::String& id, int steps)
    {
        auto* p = apvts.getParameter(id);
        if (p == nullptr)
            return;
        const int n      = positions(id);
        const float step = n > 1 ? 1.0f / static_cast<float>(n - 1) : id == "ex4_bpm" ? 1.0f / 210.0f : 0.01f;
        float v          = p->getValue();
        if (n > 1)
            v = std::round(v / step) * step;
        setNormalised(id, v + step * static_cast<float>(steps));
    }
    void setNormalised(const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v));
            p->endChangeGesture();
        }
    }
    void set(const juce::String& id, float v)
    {
        if (auto* p = apvts.getParameter(id))
            setNormalised(id, p->convertTo0to1(v));
    }
    void reset(const juce::String& id)
    {
        if (const auto ref = Ex4Ref::of(id); ref.knob >= 0)
            setNormalised(id, knob(ref.block, ref.knob).def);
        else if (auto* p = apvts.getParameter(id))
            setNormalised(id, p->getDefaultValue());
    }

    /** Loads an effect into a block with that effect's own starting positions. */
    void setType(int block, int t)
    {
        const auto& knobs = kFxTypes[static_cast<std::size_t>(t)].knobs;
        std::array<float, kFxKnobs> v {};
        for (std::size_t k = 0; k < v.size(); ++k)
            v[k] = knobs[k].label != nullptr ? knobs[k].def : 0.5f;
        set(ex4Param(block, "type"), static_cast<float>(t));
        setKnobs(block, v);
    }
    void setKnobs(int block, const std::array<float, kFxKnobs>& v)
    {
        for (int k = 0; k < kFxKnobs; ++k)
            set(ex4Knob(block, k), v[static_cast<std::size_t>(k)]);
    }
    [[nodiscard]] std::array<float, kFxKnobs> getKnobs(int block) const
    {
        std::array<float, kFxKnobs> v {};
        for (int k = 0; k < kFxKnobs; ++k)
            v[static_cast<std::size_t>(k)] = value(ex4Knob(block, k));
        return v;
    }
    void toggle(int block) { set(ex4Param(block, "on"), isOn(block) ? 0.0f : 1.0f); }

    /** The blocks from left to right, with the lane each one is in. */
    struct Place
    {
        int block;
        Ex4Lane lane;
    };
    [[nodiscard]] std::vector<Place> places() const
    {
        std::vector<Place> out;
        for (const int b : ex4Order(choice("ex4_order", 23)))
            out.push_back({ b, ex4LaneFor(structure(), static_cast<Ex4Lane>(choice(ex4Param(b, "lane"), 3))) });
        std::stable_sort(out.begin(), out.end(), [](const Place& a, const Place& b) { return a.lane < b.lane; });
        return out;
    }
    void setPlaces(const std::vector<Place>& p)
    {
        std::array<int, 4> order {};
        for (std::size_t i = 0; i < 4; ++i)
        {
            order[i] = p[i].block;
            if (structure() != Ex4Wiring::Serial1)
                set(ex4Param(p[i].block, "lane"), static_cast<float>(p[i].lane));
        }
        set("ex4_order", static_cast<float>(ex4OrderIndex(order)));
    }
    /** Another structure puts the blocks, the noise suppressor and the foot volume back in their places. */
    void setStructure(Ex4Wiring w)
    {
        if (w == structure())
            return;
        using L = Ex4Lane;
        const auto lanes = w == Ex4Wiring::Parallel2 ? std::array { L::Before, L::A, L::B, L::B }
                         : w == Ex4Wiring::Parallel3 ? std::array { L::A, L::B, L::After, L::After }
                                                     : std::array { L::A, L::A, L::B, L::B };
        set("ex4_structure", static_cast<float>(w));
        set("ex4_order", 0.0f);
        for (int b = 0; b < kNumFxBlocks; ++b)
            set(ex4Param(b, "lane"), static_cast<float>(lanes[static_cast<std::size_t>(b)]));
        set("ex4_ns_place", 0.0f);
        set("ex4_fv_place", 5.0f);
        set("ex4_ns2_place", 8.0f);
        set("ex4_sr_place", 5.0f);
    }

    APVTS& apvts;

private:
    static juce::StringArray optionsOf(const FxKnob& q) { return juce::StringArray::fromTokens(juce::String::fromUTF8(q.choices), "|", ""); }
    static juce::String decibels(float v)
    {
        const double db = -20.0 + 40.0 * static_cast<double>(v);
        return (db > 0.05 ? "+" : "") + juce::String(std::abs(db) < 0.05 ? 0.0 : db, 1).replaceCharacter('.', ',') + " dB";
    }
};

// ---------------------------------------------------------------------- the picture on the display

struct Ex4Shape
{
    enum class Kind { Fill, Frame, Text, Line, Triangle };
    Kind kind = Kind::Fill;
    juce::Rectangle<float> r; // Line: from its position to its bottom right
    juce::uint32 colour = 0;
    float size = 0.0f;        // corner, height of the letters or thickness
    float extra = 0.0f;       // Frame: thickness; Text: how wide the letters are; Triangle: 0 up, 1 right, 2 down, 3 left
    juce::String text {};
    int just = juce::Justification::centred;
    bool operator==(const Ex4Shape& o) const
    {
        return kind == o.kind && r == o.r && colour == o.colour && size == o.size && extra == o.extra && text == o.text && just == o.just;
    }
};

/** Everything that can be seen changing: the display and the lights. */
struct Ex4Look
{
    std::vector<Ex4Shape> lcd;
    std::array<juce::uint32, kNumFxBlocks> fx {}; // 0 = dark
    std::array<juce::uint32, 4> arc {};           // upper left, upper right, lower left, lower right
    std::array<juce::String, 3> knobName, knobValue;
    bool on = true;
    bool operator==(const Ex4Look&) const = default;
};

inline void drawEx4Lcd(juce::Graphics& g, juce::Rectangle<float> r, const Ex4Look& look)
{
    const juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.getSmallestIntegerContainer());
    g.setColour(juce::Colour(0xff0c0d0f));
    g.fillRect(r);
    g.addTransform(juce::AffineTransform::scale(r.getWidth() / 320.0f, r.getHeight() / 240.0f).translated(r.getX(), r.getY()));
    for (const auto& s : look.lcd)
    {
        g.setColour(juce::Colour(s.colour));
        switch (s.kind)
        {
            case Ex4Shape::Kind::Fill:  s.size > 0.0f ? g.fillRoundedRectangle(s.r, s.size) : g.fillRect(s.r); break;
            case Ex4Shape::Kind::Frame: g.drawRoundedRectangle(s.r, s.size, s.extra); break;
            case Ex4Shape::Kind::Line:  g.drawLine({ s.r.getTopLeft(), s.r.getBottomRight() }, s.size); break;
            case Ex4Shape::Kind::Triangle:
            {
                juce::Path p;
                p.addTriangle(-0.5f, 0.4f, 0.5f, 0.4f, 0.0f, -0.4f);
                g.fillPath(p, juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi * s.extra).scaled(s.r.getWidth(), s.r.getHeight()).translated(s.r.getCentre()));
                break;
            }
            case Ex4Shape::Kind::Text:
            {
                // The picture is stretched, not the font: fonts with a scale of their own only spread their letters.
                float wide      = s.extra > 0.0f ? s.extra : 1.0f;
                const auto font = juce::Font(juce::FontOptions(s.size).withStyle("Bold"));
                const float full = juce::GlyphArrangement::getStringWidth(font, s.text) + 1.0f;
                if (full * wide > s.r.getWidth()) // long words get narrower
                    wide = std::max(0.45f, s.r.getWidth() / full);
                const juce::Graphics::ScopedSaveState stretch(g);
                g.addTransform(juce::AffineTransform::scale(wide, 1.0f).translated(s.r.getX(), 0.0f));
                g.setFont(font);
                g.drawText(s.text, juce::Rectangle<float>(0.0f, s.r.getY(), s.r.getWidth() / wide, s.r.getHeight()), juce::Justification(s.just), true);
                break;
            }
        }
    }
    if (!look.on)
    {
        g.setColour(juce::Colour(0xb8070809));
        g.fillRect(0, 0, 320, 240);
    }
}

/** Paint box of the display: remembers shapes, and what a click on each part of them means. */
class Ex4Canvas
{
public:
    enum class Do { Target, Param, Soft, Row, Place };
    struct Hit
    {
        juce::Rectangle<float> r;
        Do what;
        int arg;
        juce::String id {};
    };
    static constexpr juce::uint32 kWhite = 0xffffffffu, kPaper = 0xff17191cu, kTile = 0xff2e3135u, kGrey = 0xff8d939au, kDim = 0xff4a4e53u, kBlue = 0xff2f80ffu;

    void fill(juce::Rectangle<float> r, juce::uint32 c, float corner = 0.0f) { add({ Ex4Shape::Kind::Fill, r, c, corner }); }
    void frame(juce::Rectangle<float> r, juce::uint32 c, float corner, float thick) { add({ Ex4Shape::Kind::Frame, r, c, corner, thick }); }
    void line(float x1, float y1, float x2, float y2, juce::uint32 c, float thick = 2.0f) { add({ Ex4Shape::Kind::Line, { x1, y1, x2 - x1, y2 - y1 }, c, thick }); }
    void triangle(juce::Rectangle<float> r, juce::uint32 c, int turn) { add({ Ex4Shape::Kind::Triangle, r, c, 0.0f, static_cast<float>(turn) }); }
    void text(const juce::String& t, juce::Rectangle<float> r, float h, juce::uint32 c, int just = juce::Justification::centred, float wide = 1.0f)
    {
        add({ Ex4Shape::Kind::Text, r, c, h, wide, t, just });
    }
    void hit(juce::Rectangle<float> r, Do what, int arg, const juce::String& id = {}) { hits.push_back({ r, what, arg, id }); }

    /** Black text on light colours, white on dark ones. */
    static juce::uint32 inkOn(juce::uint32 c) { return juce::Colour(c).getPerceivedBrightness() > 0.42f ? 0xff101214u : kWhite; }
    static juce::uint32 faded(juce::uint32 c, float a) { return juce::Colour(kPaper).interpolatedWith(juce::Colour(c), a).getARGB(); }

    void title(const juce::String& t, const juce::String& right = {})
    {
        fill({ 0.0f, 0.0f, 320.0f, 27.0f }, 0xff2a5fc4u);
        text(t, { 10.0f, 0.0f, right.isEmpty() ? 300.0f : 205.0f, 27.0f }, 16.0f, kWhite, juce::Justification::centredLeft, 1.1f);
        if (right.isNotEmpty())
            text(right, { 216.0f, 0.0f, 94.0f, 27.0f }, 13.0f, 0xffdbe6ffu, juce::Justification::centredRight);
    }

    void tile(juce::Rectangle<float> r, int block, int type, bool lit, bool selected)
    {
        const auto badge = ex4Badge(type);
        const auto body  = lit ? badge.colour : kTile;
        const float top  = r.getHeight() * 0.52f;
        fill(r, body, 3.0f);
        fill(r.withHeight(top).reduced(2.5f), lit ? 0xff8f9499u : 0xff43474cu, 2.0f);
        const auto plate = juce::Rectangle<float>(top * 0.86f, top * 0.80f).withCentre({ r.getCentreX(), r.getY() + top * 0.52f });
        fill(plate, lit ? 0xffc9ccd0u : 0xff595e64u, 3.0f);
        text(juce::String(block + 1), plate, top * 0.78f, lit ? kWhite : 0xff2a2d30u, juce::Justification::centred, 1.15f);
        text(badge.code, r.withTrimmedTop(top).reduced(1.0f, 0.0f), r.getHeight() * 0.40f, lit ? inkOn(badge.colour) : 0xff0f1113u, juce::Justification::centred, 1.05f);
        if (selected)
            frame(r.expanded(3.0f), kWhite, 5.0f, 2.6f);
    }

    /** The three soft buttons over the knobs; an empty name is a dark one. */
    void soft(const std::array<juce::String, 3>& names)
    {
        for (int i = 0; i < 3; ++i)
        {
            const juce::Rectangle<float> r(6.0f + 104.0f * static_cast<float>(i), 215.0f, 100.0f, 20.0f);
            const auto& t  = names[static_cast<std::size_t>(i)];
            const auto ink = t.isEmpty() ? kDim : kWhite;
            fill(r, 0xff101113u, 5.0f);
            frame(r.reduced(0.7f), ink, 5.0f, 1.4f);
            if (t.isEmpty() && i == 1)
                continue;
            if (t == "<" || t == ">" || t.isEmpty())
                triangle(juce::Rectangle<float>(11.0f, 11.0f).withCentre(r.getCentre()), ink, i == 0 ? 3 : 1);
            else
                text(t, r.reduced(5.0f, 0.0f), 13.5f, ink);
            if (t.isNotEmpty())
                hit(r.expanded(2.0f, 3.0f), Do::Soft, i);
        }
    }

    struct Bar
    {
        juce::String name, value, id;
        float pos = 0.0f;
        int positions = 0;
    };
    void bar(juce::Rectangle<float> r, const Bar& b, juce::uint32 colour)
    {
        if (b.name.isEmpty())
            return;
        const float roomy = r.getHeight() > 50.0f ? 1.45f : 1.0f, nameH = 13.5f * roomy, valueH = 16.0f * roomy;
        text(b.name, r.withHeight(nameH), nameH, kWhite);
        text(b.value, r.withTrimmedTop(nameH).withHeight(valueH), valueH, colour == kWhite ? 0xffbcd4ffu : juce::Colour(colour).brighter(0.35f).getARGB());
        const auto rail = r.withTrimmedTop(r.getHeight() - (r.getHeight() < 41.0f ? 7.0f : 9.0f));
        fill(rail, kTile);
        if (b.positions > 1)
        {
            const float w = rail.getWidth() / static_cast<float>(b.positions);
            fill(rail.withWidth(std::max(w, 5.0f)).withX(rail.getX() + b.pos * (rail.getWidth() - std::max(w, 5.0f))), colour);
        }
        else
            fill(rail.withWidth(rail.getWidth() * b.pos), colour);
        hit(r, Do::Param, 0, b.id);
    }

    struct Row
    {
        juce::String left, right {};
        int type = -1;     // tile of an effect in front
        bool mark = false; // the one in use
    };
    void list(const std::vector<Row>& rows, int cursor)
    {
        constexpr int kSeen = 6;
        const int n     = static_cast<int>(rows.size());
        const int first = juce::jlimit(0, std::max(0, n - kSeen), cursor - kSeen / 2 + 1);
        for (int i = first; i < std::min(n, first + kSeen); ++i)
        {
            const auto& row = rows[static_cast<std::size_t>(i)];
            const juce::Rectangle<float> r(6.0f, 33.0f + 29.0f * static_cast<float>(i - first), n > kSeen ? 298.0f : 308.0f, 27.0f);
            const bool here = i == cursor;
            fill(r, here ? kWhite : kTile, 3.0f);
            const auto ink = here ? 0xff0f1113u : 0xffd7dbe0u;
            float x        = 8.0f;
            if (row.type >= 0)
            {
                const auto badge = ex4Badge(row.type);
                fill({ r.getX() + 3.0f, r.getY() + 3.0f, 42.0f, 21.0f }, badge.colour, 2.0f);
                text(badge.code, { r.getX() + 4.0f, r.getY() + 3.0f, 40.0f, 21.0f }, 13.5f, inkOn(badge.colour));
                x = 52.0f;
            }
            const float rightW = row.right.isEmpty() ? 0.0f : 96.0f;
            text(row.left, r.withTrimmedLeft(x).withTrimmedRight(rightW + (row.mark ? 22.0f : 6.0f)), 16.5f, ink, juce::Justification::centredLeft);
            if (row.right.isNotEmpty())
                text(row.right, r.withTrimmedLeft(r.getWidth() - rightW - 6.0f).withTrimmedRight(8.0f), 14.0f, here ? 0xff2a5fc4u : kGrey, juce::Justification::centredRight);
            if (row.mark)
                fill({ r.getRight() - rightW - 18.0f, r.getCentreY() - 4.0f, 8.0f, 8.0f }, here ? 0xff2a5fc4u : 0xff52cf4bu, 4.0f);
            hit(r, Do::Row, i);
        }
        if (n > kSeen)
        {
            constexpr float kRail = 172.0f;
            fill({ 308.0f, 33.0f, 6.0f, kRail }, kTile, 3.0f);
            const float h = std::max(14.0f, kRail * kSeen / static_cast<float>(n));
            fill({ 308.0f, 33.0f + (kRail - h) * static_cast<float>(first) / static_cast<float>(n - kSeen), 6.0f, h }, kGrey, 3.0f);
        }
    }

    /** Main page. cursor 0 is the memory, 1 to 4 the blocks. */
    struct Main
    {
        juce::String number, name;
        bool edited = false, factory = false;
        int cursor = 0;
        std::array<int, kNumFxBlocks> type { 65, 17, 61, 64 };
        std::array<bool, kNumFxBlocks> lit { true, true, true, true };
        std::array<Bar, 3> bars {};
        juce::uint32 colour = kWhite;
        juce::String effect {};
        std::array<juce::String, 3> soft { juce::String(), "CADEIA", ">" };
    };
    void main(const Main& m)
    {
        const auto tab = m.factory ? 0xffff8a1eu : 0xff4aa3e8u;
        auto number = [&](float x, float y, float h)
        {
            const float w = h * 0.98f;
            fill({ x, y, w, h }, tab, 3.0f);
            text(m.number.substring(0, 1), { x, y, w, h }, h * 1.04f, kWhite, juce::Justification::centred, 1.2f);
            text(m.number.substring(1) + (m.edited ? "*" : ""), { x + w + 4.0f, y - 1.0f, h * 4.0f, h + 2.0f }, h * 1.16f, kWhite, juce::Justification::centredLeft, 1.4f);
        };
        if (m.cursor == 0)
        {
            const juce::Rectangle<float> box(8.0f, 6.0f, 304.0f, 102.0f);
            frame(box.reduced(1.5f), kWhite, 11.0f, 3.4f);
            number(92.0f, 14.0f, 32.0f);
            juce::String one = m.name, two;
            if (one.length() > 8) // two lines, broken where the halves are closest in length
            {
                int cut = -1;
                for (int i = one.indexOfChar(' '); i > 0; i = one.indexOfChar(i + 1, ' '))
                    if (cut < 0 || std::abs(2 * i - one.length()) < std::abs(2 * cut - one.length()))
                        cut = i;
                if (cut > 0)
                {
                    two = one.substring(cut + 1);
                    one = one.substring(0, cut);
                }
            }
            if (two.isEmpty())
                text(one, { 18.0f, 52.0f, 284.0f, 46.0f }, 32.0f, kWhite, juce::Justification::centred, 1.4f);
            else
            {
                text(one, { 18.0f, 48.0f, 284.0f, 28.0f }, 27.0f, kWhite, juce::Justification::centred, 1.45f);
                text(two, { 18.0f, 74.0f, 284.0f, 28.0f }, 27.0f, kWhite, juce::Justification::centred, 1.45f);
            }
            hit(box, Do::Target, 0);
        }
        else
        {
            number(10.0f, 7.0f, 20.0f);
            text(m.name, { 112.0f, 5.0f, 200.0f, 24.0f }, 18.0f, kWhite, juce::Justification::centredRight, 1.15f);
            hit({ 0.0f, 0.0f, 320.0f, 32.0f }, Do::Target, 0);
            text(m.effect, { 8.0f, 114.0f, 304.0f, 22.0f }, 18.0f, m.colour, juce::Justification::centred, 1.1f);
            hit({ 8.0f, 112.0f, 304.0f, 25.0f }, Do::Target, 10);
        }
        for (int b = 0; b < kNumFxBlocks; ++b)
        {
            const auto i = static_cast<std::size_t>(b);
            const float cx = 47.0f + 75.3f * static_cast<float>(b);
            const auto r   = m.cursor == 0 ? juce::Rectangle<float>(cx - 25.0f, 116.0f, 50.0f, 46.0f) : juce::Rectangle<float>(cx - 29.0f, 40.0f, 58.0f, 66.0f);
            tile(r, b, m.type[i], m.lit[i], m.cursor == b + 1);
            hit(r.expanded(6.0f, 4.0f), Do::Target, b + 1);
        }
        params(m.bars, m.colour, m.cursor != 0);
        soft(m.soft);
    }
    void params(const std::array<Bar, 3>& bars, juce::uint32 colour, bool tall)
    {
        for (int k = 0; k < 3; ++k)
            bar({ 6.0f + 104.0f * static_cast<float>(k), tall ? 142.0f : 168.0f, 100.0f, tall ? 67.0f : 42.0f }, bars[static_cast<std::size_t>(k)], colour);
    }

    /** A small drawing of one of the five structures. */
    void structure(juce::Rectangle<float> r, Ex4Wiring w, juce::uint32 c)
    {
        const float x0 = r.getX(), x1 = r.getRight(), mid = r.getCentreY(), up = r.getY() + 4.0f, low = r.getBottom() - 4.0f;
        const float a = x0 + r.getWidth() * 0.28f, b = x1 - r.getWidth() * 0.28f;
        auto box = [&](float x, float y) { fill(juce::Rectangle<float>(9.0f, 7.0f).withCentre({ x, y }), c, 1.5f); };
        const bool split = w == Ex4Wiring::Parallel1 || w == Ex4Wiring::Parallel2, mixer = w == Ex4Wiring::Parallel1 || w == Ex4Wiring::Parallel3;
        if (w == Ex4Wiring::Serial1)
        {
            line(x0, mid, x1, mid, c);
            for (int i = 0; i < 4; ++i)
                box(x0 + r.getWidth() * (0.17f + 0.22f * static_cast<float>(i)), mid);
            return;
        }
        const float from = split ? a : x0, to = mixer ? b : x1;
        line(from, up, to, up, c);
        line(from, low, to, low, c);
        if (split)
        {
            line(x0, mid, a, mid, c);
            line(a, up, a, low, c);
            box((x0 + a) * 0.5f, mid);
        }
        if (mixer)
        {
            line(b, up, b, low, c);
            line(b, mid, x1, mid, c);
            box((x1 + b) * 0.5f, mid);
        }
        for (const float y : { up, low })
            for (int i = 0; i < (split != mixer ? 1 : 2); ++i)
                box(from + (to - from) * (split != mixer ? 0.5f : 0.3f + 0.4f * static_cast<float>(i)), y);
    }

    void banner(const juce::String& t)
    {
        const juce::Rectangle<float> r(30.0f, 92.0f, 260.0f, 46.0f);
        fill(r.expanded(4.0f), 0xff0a0b0cu, 9.0f);
        fill(r, kWhite, 7.0f);
        text(t, r.reduced(10.0f, 0.0f), 20.0f, 0xff101214u, juce::Justification::centred, 1.1f);
    }

    std::vector<Ex4Shape> shapes;
    std::vector<Hit> hits;

private:
    void add(Ex4Shape s) { shapes.push_back(std::move(s)); }
};

/** As it comes out of the box, for the library's picture of the pedal. */
inline const Ex4Look& ex4FactoryLook()
{
    static const Ex4Look look = []
    {
        Ex4Canvas c;
        c.fill({ 0.0f, 0.0f, 320.0f, 240.0f }, Ex4Canvas::kPaper);
        Ex4Canvas::Main m { .number = "U001", .name = "CLEAN LEAD" };
        m.bars = { Ex4Canvas::Bar { juce::String::fromUTF8("NÍVEL SAÍDA"), "50", {}, 0.5f }, Ex4Canvas::Bar { "BPM", "120", {}, 0.38f },
                   Ex4Canvas::Bar { "MODO PEDAIS", juce::String::fromUTF8("Memória"), {}, 0.0f, 2 } };
        c.main(m);
        Ex4Look l;
        l.lcd = std::move(c.shapes);
        l.fx  = { 0xff2f55ffu, 0xfff7d51du, 0xff6fa8ffu, 0xfff24fe8u };
        l.arc = { 0xff3f7dffu, 0xff3f7dffu, 0u, 0u };
        return l;
    }();
    return look;
}

} // namespace BossBD2Sim::UI
