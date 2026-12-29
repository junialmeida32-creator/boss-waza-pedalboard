#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <juce_gui_basics/juce_gui_basics.h>

namespace BossBD2Sim::UI
{

/** The 96 x 32 dot display of the loop station, with its own 5 x 7 letters. */
struct LcdFrame
{
    static constexpr int kWidth = 96, kHeight = 32;
    std::array<std::array<std::uint32_t, 3>, kHeight> rows {};

    bool operator==(const LcdFrame&) const = default;

    [[nodiscard]] bool get(int x, int y) const noexcept
    {
        return x >= 0 && x < kWidth && y >= 0 && y < kHeight
            && ((rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x / 32)] >> (x % 32)) & 1u) != 0u;
    }
    void set(int x, int y, bool lit = true) noexcept
    {
        if (x < 0 || x >= kWidth || y < 0 || y >= kHeight)
            return;
        auto& word     = rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x / 32)];
        const auto bit = std::uint32_t { 1 } << (x % 32);
        word           = lit ? word | bit : word & ~bit;
    }
    void fill(int x, int y, int w, int h, bool lit = true) noexcept
    {
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i)
                set(i, j, lit);
    }
    void invert(int x, int y, int w, int h) noexcept
    {
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i)
                set(i, j, !get(i, j));
    }
    void frame(int x, int y, int w, int h) noexcept
    {
        fill(x, y, w, 1);
        fill(x, y + h - 1, w, 1);
        fill(x, y, 1, h);
        fill(x + w - 1, y, 1, h);
    }

    static int widthOf(const juce::String& text) noexcept
    {
        int w = 0;
        for (auto p = text.getCharPointer(); !p.isEmpty();)
            w += glyph(p.getAndAdvance()).width + 1;
        return std::max(0, w - 1);
    }

    /** Draws one line; returns the x after it. */
    int text(const juce::String& s, int x, int y) noexcept
    {
        for (auto p = s.getCharPointer(); !p.isEmpty();)
        {
            const auto gl = glyph(p.getAndAdvance());
            for (int c = 0; c < gl.width; ++c)
                for (int r = 0; r < 8; ++r)
                    if ((gl.columns[static_cast<std::size_t>(c)] >> r) & 1)
                        set(x + c, y + r);
            x += gl.width + 1;
        }
        return x;
    }
    void textRight(const juce::String& s, int right, int y) noexcept { text(s, right - widthOf(s), y); }
    void textCentred(const juce::String& s, int y) noexcept { text(s, std::max(0, (kWidth - widthOf(s)) / 2), y); }

    /** Large digits: every dot three times as big, with the corners rounded off. */
    void big(const juce::String& s, int x, int y) noexcept
    {
        constexpr int k = 3;
        for (auto p = s.getCharPointer(); !p.isEmpty();)
        {
            const auto gl = glyph(p.getAndAdvance());
            auto on       = [&gl](int c, int r) { return c >= 0 && c < gl.width && r >= 0 && r < 8 && ((gl.columns[static_cast<std::size_t>(c)] >> r) & 1) != 0; };
            for (int c = 0; c < gl.width; ++c)
                for (int r = 0; r < 7; ++r)
                    for (int i = 0; i < k; ++i)
                        for (int j = 0; j < k; ++j)
                        {
                            const int dx  = i == 0 ? -1 : i == k - 1 ? 1 : 0, dy = j == 0 ? -1 : j == k - 1 ? 1 : 0;
                            bool lit      = on(c, r);
                            if (dx != 0 && dy != 0)
                            {
                                const bool h = on(c + dx, r), v = on(c, r + dy);
                                lit = lit ? (h || v || on(c + dx, r + dy)) : (h && v);
                            }
                            if (lit)
                                set(x + c * k + i, y + r * k + j);
                        }
            x += (gl.width + 1) * k - 1;
        }
    }

private:
    struct Glyph
    {
        std::array<std::uint8_t, 5> columns {};
        int width = 3;
    };

    static Glyph glyph(juce::juce_wchar c) noexcept
    {
        static constexpr std::uint8_t kFont[95][5] = {
            { 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x5F, 0x00, 0x00 }, { 0x00, 0x07, 0x00, 0x07, 0x00 }, { 0x14, 0x7F, 0x14, 0x7F, 0x14 },
            { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, { 0x23, 0x13, 0x08, 0x64, 0x62 }, { 0x36, 0x49, 0x56, 0x20, 0x50 }, { 0x00, 0x08, 0x07, 0x03, 0x00 },
            { 0x00, 0x1C, 0x22, 0x41, 0x00 }, { 0x00, 0x41, 0x22, 0x1C, 0x00 }, { 0x2A, 0x1C, 0x7F, 0x1C, 0x2A }, { 0x08, 0x08, 0x3E, 0x08, 0x08 },
            { 0x00, 0x80, 0x70, 0x30, 0x00 }, { 0x08, 0x08, 0x08, 0x08, 0x00 }, { 0x00, 0x60, 0x60, 0x00, 0x00 }, { 0x20, 0x10, 0x08, 0x04, 0x02 },
            { 0x3E, 0x41, 0x41, 0x41, 0x3E }, { 0x00, 0x42, 0x7F, 0x40, 0x00 }, { 0x72, 0x49, 0x49, 0x49, 0x46 }, { 0x21, 0x41, 0x49, 0x4D, 0x33 },
            { 0x18, 0x14, 0x12, 0x7F, 0x10 }, { 0x27, 0x45, 0x45, 0x45, 0x39 }, { 0x3C, 0x4A, 0x49, 0x49, 0x31 }, { 0x41, 0x21, 0x11, 0x09, 0x07 },
            { 0x36, 0x49, 0x49, 0x49, 0x36 }, { 0x46, 0x49, 0x49, 0x29, 0x1E }, { 0x00, 0x36, 0x36, 0x00, 0x00 }, { 0x00, 0x40, 0x34, 0x00, 0x00 },
            { 0x00, 0x08, 0x14, 0x22, 0x41 }, { 0x14, 0x14, 0x14, 0x14, 0x14 }, { 0x00, 0x41, 0x22, 0x14, 0x08 }, { 0x02, 0x01, 0x59, 0x09, 0x06 },
            { 0x3E, 0x41, 0x5D, 0x59, 0x4E }, { 0x7C, 0x12, 0x11, 0x12, 0x7C }, { 0x7F, 0x49, 0x49, 0x49, 0x36 }, { 0x3E, 0x41, 0x41, 0x41, 0x22 },
            { 0x7F, 0x41, 0x41, 0x41, 0x3E }, { 0x7F, 0x49, 0x49, 0x49, 0x41 }, { 0x7F, 0x09, 0x09, 0x09, 0x01 }, { 0x3E, 0x41, 0x41, 0x51, 0x73 },
            { 0x7F, 0x08, 0x08, 0x08, 0x7F }, { 0x00, 0x41, 0x7F, 0x41, 0x00 }, { 0x20, 0x40, 0x41, 0x3F, 0x01 }, { 0x7F, 0x08, 0x14, 0x22, 0x41 },
            { 0x7F, 0x40, 0x40, 0x40, 0x40 }, { 0x7F, 0x02, 0x1C, 0x02, 0x7F }, { 0x7F, 0x04, 0x08, 0x10, 0x7F }, { 0x3E, 0x41, 0x41, 0x41, 0x3E },
            { 0x7F, 0x09, 0x09, 0x09, 0x06 }, { 0x3E, 0x41, 0x51, 0x21, 0x5E }, { 0x7F, 0x09, 0x19, 0x29, 0x46 }, { 0x26, 0x49, 0x49, 0x49, 0x32 },
            { 0x01, 0x01, 0x7F, 0x01, 0x01 }, { 0x3F, 0x40, 0x40, 0x40, 0x3F }, { 0x1F, 0x20, 0x40, 0x20, 0x1F }, { 0x3F, 0x40, 0x38, 0x40, 0x3F },
            { 0x63, 0x14, 0x08, 0x14, 0x63 }, { 0x03, 0x04, 0x78, 0x04, 0x03 }, { 0x61, 0x51, 0x49, 0x45, 0x43 }, { 0x00, 0x7F, 0x41, 0x41, 0x00 },
            { 0x02, 0x04, 0x08, 0x10, 0x20 }, { 0x00, 0x41, 0x41, 0x7F, 0x00 }, { 0x04, 0x02, 0x01, 0x02, 0x04 }, { 0x40, 0x40, 0x40, 0x40, 0x40 },
            { 0x00, 0x03, 0x07, 0x08, 0x00 }, { 0x20, 0x54, 0x54, 0x54, 0x78 }, { 0x7F, 0x48, 0x44, 0x44, 0x38 }, { 0x38, 0x44, 0x44, 0x44, 0x28 },
            { 0x38, 0x44, 0x44, 0x48, 0x7F }, { 0x38, 0x54, 0x54, 0x54, 0x18 }, { 0x00, 0x08, 0x7E, 0x09, 0x02 }, { 0x18, 0xA4, 0xA4, 0xA4, 0x7C },
            { 0x7F, 0x08, 0x04, 0x04, 0x78 }, { 0x00, 0x44, 0x7D, 0x40, 0x00 }, { 0x40, 0x80, 0x84, 0x7D, 0x00 }, { 0x7F, 0x10, 0x28, 0x44, 0x00 },
            { 0x00, 0x41, 0x7F, 0x40, 0x00 }, { 0x7C, 0x04, 0x78, 0x04, 0x78 }, { 0x7C, 0x08, 0x04, 0x04, 0x78 }, { 0x38, 0x44, 0x44, 0x44, 0x38 },
            { 0xFC, 0x24, 0x24, 0x24, 0x18 }, { 0x18, 0x24, 0x24, 0x24, 0xFC }, { 0x7C, 0x08, 0x04, 0x04, 0x08 }, { 0x48, 0x54, 0x54, 0x54, 0x24 },
            { 0x04, 0x04, 0x3F, 0x44, 0x24 }, { 0x3C, 0x40, 0x40, 0x20, 0x7C }, { 0x1C, 0x20, 0x40, 0x20, 0x1C }, { 0x3C, 0x40, 0x30, 0x40, 0x3C },
            { 0x44, 0x28, 0x10, 0x28, 0x44 }, { 0x1C, 0xA0, 0xA0, 0xA0, 0x7C }, { 0x44, 0x64, 0x54, 0x4C, 0x44 }, { 0x00, 0x08, 0x36, 0x41, 0x00 },
            { 0x00, 0x00, 0x77, 0x00, 0x00 }, { 0x00, 0x41, 0x36, 0x08, 0x00 }, { 0x02, 0x01, 0x02, 0x04, 0x02 } };

        // Accented small letters are the plain one with a mark in the two empty rows above it.
        enum Mark { None, Acute, Grave, Circumflex, Tilde, Cedilla };
        struct Accent { juce::juce_wchar letter; char base; Mark mark; };
        static constexpr Accent kAccents[] = {
            { 0xe1, 'a', Acute }, { 0xe0, 'a', Grave }, { 0xe2, 'a', Circumflex }, { 0xe3, 'a', Tilde }, { 0xe9, 'e', Acute }, { 0xea, 'e', Circumflex },
            { 0xed, 'i', Acute }, { 0xf3, 'o', Acute }, { 0xf4, 'o', Circumflex }, { 0xf5, 'o', Tilde }, { 0xfa, 'u', Acute }, { 0xe7, 'c', Cedilla } };
        Mark mark = None;
        for (const auto& a : kAccents)
            if (a.letter == c)
            {
                c    = static_cast<juce::juce_wchar>(a.base);
                mark = a.mark;
            }
        if (c == ' ')
            return {};
        if (c < 32 || c > 126)
            c = '?';
        Glyph out;
        std::copy_n(kFont[c - 32], 5, out.columns.begin());
        if (mark != None && c == 'i')
            out.columns[2] = 0x7C;
        auto add = [&out](int column, int bits) { out.columns[static_cast<std::size_t>(column)] = static_cast<std::uint8_t>(out.columns[static_cast<std::size_t>(column)] | bits); };
        switch (mark)
        {
            case Acute:      add(2, 2); add(3, 1); break;
            case Grave:      add(1, 1); add(2, 2); break;
            case Circumflex: add(1, 2); add(2, 1); add(3, 2); break;
            case Tilde:      add(0, 2); add(1, 1); add(2, 2); add(3, 1); break;
            case Cedilla:    add(2, 0x80); break;
            case None:       break;
        }
        // Narrow letters take less room.
        int first = 0, last = 4;
        while (first < 4 && out.columns[static_cast<std::size_t>(first)] == 0)
            ++first;
        while (last > first && out.columns[static_cast<std::size_t>(last)] == 0)
            --last;
        if (c >= '0' && c <= '9')
        {
            first = 0; // digits stay in columns
            last  = 4;
        }
        std::rotate(out.columns.begin(), out.columns.begin() + first, out.columns.end());
        out.width = last - first + 1;
        return out;
    }
};

/** Lit dots on dark glass. light is the colour of the backlight. */
inline void drawLcd(juce::Graphics& g, juce::Rectangle<float> r, const LcdFrame& f, juce::Colour light, float contrast = 1.0f)
{
    const float bezel = r.getWidth() * 0.035f;
    g.setColour(juce::Colour(0xff050507));
    g.fillRoundedRectangle(r.expanded(bezel), bezel * 0.7f);
    g.setGradientFill(juce::ColourGradient(light.withMultipliedBrightness(0.34f), 0.0f, r.getY(), light.withMultipliedBrightness(0.22f), 0.0f, r.getBottom(), false));
    g.fillRect(r);

    const auto area = r.reduced(r.getWidth() * 0.018f);
    const float dx = area.getWidth() / LcdFrame::kWidth, dy = area.getHeight() / LcdFrame::kHeight;
    // The gaps between the dots only show when a dot is larger than a couple of pixels.
    const float gap = g.getInternalContext().getPhysicalPixelScaleFactor() * dx > 2.4f ? 0.12f : 0.0f;
    juce::RectangleList<float> dots;
    for (int y = 0; y < LcdFrame::kHeight; ++y)
        for (int x = 0; x < LcdFrame::kWidth; ++x)
        {
            if (!f.get(x, y))
                continue;
            int run = 1;
            if (gap <= 0.0f)
                while (f.get(x + run, y))
                    ++run;
            dots.addWithoutMerging({ area.getX() + dx * static_cast<float>(x), area.getY() + dy * static_cast<float>(y),
                                     dx * (static_cast<float>(run) - gap), dy * (1.0f - gap) });
            x += run - 1;
        }
    g.setColour(light.interpolatedWith(juce::Colours::white, 0.22f).withMultipliedAlpha(contrast));
    g.fillRectList(dots);
}

} // namespace BossBD2Sim::UI
