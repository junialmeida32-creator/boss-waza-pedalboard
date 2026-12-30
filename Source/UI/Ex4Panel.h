#pragma once

#include "BossHandelFont.h"
#include "Ex4Control.h"
#include "JLogo.h"
#include "LooperUI.h"

#include <array>
#include <functional>
#include <memory>
#include <numbers>
#include <vector>

namespace BossBD2Sim::UI
{

/** Where everything sits: on the pedal (its 440 x 764 artwork) and in the editor under the board. */
struct Ex4Layout
{
    juce::Rectangle<float> glass, lcd;
    std::array<juce::Point<float>, 5> knob; // SELECT, TYPE/VALUE, then the three under the display
    std::array<float, 5> knobSize;
    std::array<juce::Point<float>, 6> button; // GEAR SUITE, MENU, FX1 to FX4
    juce::Point<float> buttonSize;
    std::array<juce::Point<float>, 2> foot;
    float footSize, arc;
};
inline const Ex4Layout& ex4PedalLayout()
{
    static const Ex4Layout l { { 98.0f, 90.0f, 244.0f, 186.0f }, { 104.0f, 96.0f, 232.0f, 174.0f },
                               { { { 57.0f, 146.0f }, { 383.0f, 146.0f }, { 128.0f, 338.0f }, { 220.0f, 338.0f }, { 312.0f, 338.0f } } },
                               { 66.0f, 66.0f, 70.0f, 70.0f, 70.0f },
                               { { { 57.0f, 219.0f }, { 383.0f, 219.0f }, { 57.0f, 282.0f }, { 383.0f, 282.0f }, { 57.0f, 346.0f }, { 383.0f, 346.0f } } },
                               { 40.0f, 18.0f }, { { { 112.0f, 596.0f }, { 328.0f, 596.0f } } }, 62.0f, 58.0f };
    return l;
}
inline const Ex4Layout& ex4DeskLayout()
{
    static const Ex4Layout l { { 104.0f, 9.0f, 288.0f, 216.0f }, { 109.0f, 14.0f, 278.0f, 206.0f },
                               { { { 56.0f, 62.0f }, { 440.0f, 62.0f }, { 548.0f, 62.0f }, { 640.0f, 62.0f }, { 732.0f, 62.0f } } },
                               { 62.0f, 62.0f, 66.0f, 66.0f, 66.0f },
                               { { { 56.0f, 146.0f }, { 440.0f, 146.0f }, { 538.0f, 164.0f }, { 602.0f, 164.0f }, { 666.0f, 164.0f }, { 730.0f, 164.0f } } },
                               { 44.0f, 20.0f }, { { { 556.0f, 208.0f }, { 646.0f, 208.0f } } }, 26.0f, 0.0f };
    return l;
}

/** The digit in a small square, as printed beside FX and under the switches. */
inline void drawEx4Number(juce::Graphics& g, int n, juce::Point<float> c, float size, juce::Colour ink, juce::Colour paper)
{
    const auto r = juce::Rectangle<float>(size, size * 1.08f).withCentre(c);
    g.setColour(ink);
    g.fillRoundedRectangle(r, size * 0.16f);
    g.setColour(paper);
    g.setFont(juce::Font(juce::FontOptions(size * 1.05f).withStyle("Bold")));
    g.drawText(juce::String(n), r, juce::Justification::centred, false);
}

/** Brushed face, knurled skirt and a bright chrome rim, as in the photographs. */
inline void drawEx4Knob(juce::Graphics& g, juce::Rectangle<float> r, float angle, bool rim, bool down = false)
{
    if (rim)
    {
        const auto c = r.getCentre();
        const float d = r.getWidth();
        g.setColour(juce::Colour(0x90000000));
        g.fillEllipse(r.translated(d * 0.02f, d * 0.05f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4f3f0), c.x - d * 0.35f, c.y - d * 0.4f, juce::Colour(0xff57534e), c.x + d * 0.4f, c.y + d * 0.45f, false));
        g.fillEllipse(r);
        g.setColour(juce::Colour(0xff2b2a29));
        g.fillEllipse(r.reduced(d * 0.035f));
        drawSpunKnob(g, r.reduced(d * 0.05f), angle, down);
    }
    else
        drawSpunKnob(g, r, angle, down);
}

/** Rubber key with a light inside; no light = the dark rubber of the photographs. */
inline void drawEx4Button(juce::Graphics& g, juce::Rectangle<float> r, juce::uint32 light, bool down)
{
    const float h = r.getHeight();
    if (light != 0u)
    {
        const juce::Colour c(light);
        juce::ColourGradient halo(c.withAlpha(0.55f), r.getCentreX(), r.getCentreY(), c.withAlpha(0.0f), r.getCentreX() + r.getWidth() * 0.8f, r.getCentreY(), true);
        g.setGradientFill(halo);
        g.fillRoundedRectangle(r.expanded(h * 0.45f), h * 0.7f);
    }
    g.setColour(juce::Colour(0xff050607));
    g.fillRoundedRectangle(r, h * 0.26f);
    const auto cap = r.reduced(h * 0.12f).translated(0.0f, down ? h * 0.04f : 0.0f);
    if (light != 0u)
    {
        const juce::Colour c(light);
        g.setGradientFill(juce::ColourGradient(c.brighter(0.75f), cap.getCentreX(), cap.getCentreY(), c, cap.getX() - cap.getWidth() * 0.1f, cap.getCentreY(), true));
    }
    else
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2f3338), 0.0f, cap.getY(), juce::Colour(0xff15181b), 0.0f, cap.getBottom(), false));
    g.fillRoundedRectangle(cap, h * 0.2f);
    g.setColour(juce::Colours::white.withAlpha(light != 0u ? 0.35f : 0.10f));
    g.fillRoundedRectangle(cap.withHeight(cap.getHeight() * 0.35f).reduced(h * 0.12f, h * 0.04f), h * 0.12f);
}

inline juce::Path ex4ArcPath(juce::Point<float> c, float radius, bool upper)
{
    juce::Path p;
    const float mid = upper ? 0.0f : juce::MathConstants<float>::pi, half = 1.08f;
    p.addCentredArc(c.x, c.y, radius, radius, 0.0f, mid - half, mid + half, true);
    return p;
}
inline void drawEx4Arc(juce::Graphics& g, juce::Point<float> c, float radius, bool upper, juce::uint32 light)
{
    const auto p  = ex4ArcPath(c, radius, upper);
    const float t = radius * 0.19f;
    const juce::PathStrokeType wide(t * 1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::butt), slim(t, juce::PathStrokeType::curved, juce::PathStrokeType::butt);
    if (light != 0u)
    {
        g.setColour(juce::Colour(light).withAlpha(0.16f));
        g.strokePath(p, juce::PathStrokeType(t * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(light).withAlpha(0.24f));
        g.strokePath(p, juce::PathStrokeType(t * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour(juce::Colour(0xff050607));
    g.strokePath(p, wide);
    g.setColour(light != 0u ? juce::Colour(light) : juce::Colour(0xff1f2429));
    g.strokePath(p, slim);
    if (light != 0u)
    {
        g.setColour(juce::Colour(light).brighter(0.9f).withAlpha(0.75f));
        g.strokePath(p, juce::PathStrokeType(t * 0.42f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    }
}

/** Metal plunger of a footswitch in its ring. */
inline void drawEx4Foot(juce::Graphics& g, juce::Rectangle<float> r, bool down)
{
    const float d = r.getWidth();
    auto disc     = [&](float size, float dy) { return juce::Rectangle<float>(d * size, d * size).withCentre(r.getCentre().translated(0.0f, d * dy)); };
    g.setColour(juce::Colour(0xb0000000));
    g.fillEllipse(disc(1.02f, 0.06f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfffaf7f0), r.getX(), r.getY(), juce::Colour(0xff6b655c), r.getRight(), r.getBottom(), false));
    g.fillEllipse(disc(1.0f, 0.0f));
    g.setColour(juce::Colour(0xff4b463f));
    g.fillEllipse(disc(0.86f, 0.0f));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffd9d4ca), 0.0f, r.getY(), juce::Colour(0xff8c867b), 0.0f, r.getBottom(), false));
    g.fillEllipse(disc(0.80f, 0.0f));
    const float sink = down ? 0.02f : 0.10f;
    // The plunger stands out of the ring: its side, then its flat top.
    const auto top = disc(0.70f, sink), foot = disc(0.70f, -0.06f);
    juce::Path side;
    side.addEllipse(foot);
    side.addRectangle(foot.getX(), foot.getCentreY(), foot.getWidth(), top.getCentreY() - foot.getCentreY());
    side.addEllipse(top);
    side.setUsingNonZeroWinding(true);
    juce::ColourGradient metal(juce::Colour(0xff7c766c), foot.getX(), 0.0f, juce::Colour(0xff6d675e), foot.getRight(), 0.0f, false);
    metal.addColour(0.25, juce::Colour(0xfffbf8f2));
    metal.addColour(0.45, juce::Colour(0xff9b958a));
    metal.addColour(0.75, juce::Colour(0xffe9e4da));
    g.setGradientFill(metal);
    g.fillPath(side);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff3efe7), top.getX(), top.getY(), juce::Colour(0xffaaa498), top.getRight(), top.getBottom(), false));
    g.fillEllipse(top);
    g.setColour(juce::Colour(0x90ffffff));
    g.drawEllipse(top.reduced(d * 0.015f), d * 0.02f);
}

inline void ex4Caption(juce::Graphics& g, const char* t, float cx, float y, float h, float w = 110.0f)
{
    g.setFont(juce::Font(juce::FontOptions(h).withStyle("Bold")).withHorizontalScale(0.94f));
    g.drawFittedText(juce::String::fromUTF8(t), juce::Rectangle<float>(cx - w * 0.5f, y, w, h * 1.15f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
}
inline void drawEx4Triangle(juce::Graphics& g, juce::Point<float> c, float w, bool up)
{
    juce::Path p;
    const float h = w * 0.40f * (up ? -0.5f : 0.5f);
    p.addTriangle(c.x - w * 0.5f, c.y - h, c.x + w * 0.5f, c.y - h, c.x, c.y + h);
    g.fillPath(p);
}

/** Black body with everything printed on it. Drawn once into the pedal's picture. */
inline void drawEx4Chassis(juce::Graphics& g)
{
    const juce::Rectangle<float> card(12.0f, 66.0f, 416.0f, 678.0f);
    const juce::Colour ink(0xffd9dcdf), paper(0xff17191b);
    // Jacks of the back edge
    for (int i = 0; i < 5; ++i)
    {
        const float x = 164.0f + 52.0f * static_cast<float>(i);
        juce::ColourGradient nut(juce::Colour(0xff77726a), x - 17.0f, 0.0f, juce::Colour(0xff69645d), x + 17.0f, 0.0f, false);
        nut.addColour(0.3, juce::Colour(0xfff5f2ec));
        nut.addColour(0.6, juce::Colour(0xffa9a398));
        nut.addColour(0.8, juce::Colour(0xffdeD9cf));
        g.setGradientFill(nut);
        g.fillRoundedRectangle(x - 14.0f, 55.0f, 28.0f, 14.0f, 2.0f);
        g.setColour(juce::Colour(0x60000000));
        g.fillRect(x - 14.0f, 60.0f, 28.0f, 1.2f);
        g.fillRect(x - 14.0f, 63.5f, 28.0f, 1.2f);
    }
    juce::Path body;
    body.addRoundedRectangle(card, 16.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1d2023), card.getX(), card.getY(), juce::Colour(0xff111315), card.getRight(), 440.0f, false));
    g.fillPath(body);
    {
        const juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(body);
        // The front half slopes away from the light.
        constexpr float kFold = 446.0f;
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0a0c0d), 0.0f, kFold, juce::Colour(0xff191c1f), 0.0f, kFold + 60.0f, false));
        g.fillRect(12.0f, kFold, 416.0f, 300.0f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x00000000), 0.0f, kFold - 16.0f, juce::Colour(0x66000000), 0.0f, kFold, false));
        g.fillRect(12.0f, kFold - 16.0f, 416.0f, 16.0f);
        // Fine texture of the paint
        juce::Random rnd(4);
        for (int i = 0; i < 5200; ++i)
        {
            g.setColour((i % 2 == 0 ? juce::Colours::white : juce::Colours::black).withAlpha(0.035f));
            g.fillRect(12.0f + rnd.nextFloat() * 416.0f, 66.0f + rnd.nextFloat() * 678.0f, 1.1f, 1.1f);
        }
    }
    g.setColour(juce::Colour(0x30ffffff));
    g.drawRoundedRectangle(card.reduced(1.0f), 15.0f, 1.0f);

    const auto& l = ex4PedalLayout();
    g.setColour(juce::Colour(0xff030304));
    g.fillRoundedRectangle(l.glass, 5.0f);
    g.setColour(juce::Colour(0xff2b2f33));
    g.drawRoundedRectangle(l.glass.reduced(0.6f), 5.0f, 1.2f);

    g.setColour(ink);
    ex4Caption(g, "SELEÇÃO", 57.0f, 91.0f, 13.5f, 80.0f);
    ex4Caption(g, "TIPO/VALOR", 383.0f, 82.0f, 13.5f, 80.0f);
    ex4Caption(g, "APERTE: OK", 383.0f, 97.0f, 9.5f, 80.0f);
    ex4Caption(g, "SUGESTÕES", 57.0f, 191.0f, 13.0f, 80.0f);
    ex4Caption(g, "SEGURE: TRAVA", 57.0f, 231.0f, 9.0f, 80.0f);
    ex4Caption(g, "MENU/SAIR", 383.0f, 191.0f, 13.0f, 80.0f);
    ex4Caption(g, "SEGURE: GRAVAR", 383.0f, 231.0f, 9.0f, 80.0f);
    for (int b = 0; b < kNumFxBlocks; ++b)
    {
        const auto c = l.button[static_cast<std::size_t>(b + 2)];
        g.setColour(ink);
        g.setFont(juce::Font(juce::FontOptions(16.0f).withStyle("Bold")));
        g.drawText("FX", juce::Rectangle<float>(c.x - 20.0f, c.y - 30.0f, 21.0f, 17.0f), juce::Justification::centredRight, false);
        drawEx4Number(g, b + 1, { c.x + 10.0f, c.y - 21.5f }, 14.0f, ink, paper);
    }
    const juce::Colour silver(0xffb9bdc1);
    JLogo::drawEmblem(g, { 30.0f, 397.0f, 27.0f, 27.0f }, silver, true, 1.6f);
    HandelFont::drawText(g, "JP", 64.0f, 400.0f, 20.0f, silver, juce::Justification::centredLeft, 60.0f);
    HandelFont::drawText(g, "Pedaleira de", 200.0f, 396.0f, 12.5f, silver, juce::Justification::centredRight, 118.0f);
    HandelFont::drawText(g, "4 Blocos", 200.0f, 412.0f, 12.5f, silver, juce::Justification::centredRight, 118.0f);
    HandelFont::drawText(g, "J-EX", 326.0f, 398.0f, 25.0f, silver, juce::Justification::centredRight, 86.0f);

    g.setColour(silver);
    drawEx4Triangle(g, { l.foot[0].x, 506.0f }, 44.0f, false);
    drawEx4Triangle(g, { l.foot[1].x, 506.0f }, 44.0f, true);
    ex4Caption(g, "MANUAL", 220.0f, 587.0f, 15.0f, 60.0f);
    g.fillRect(180.0f, 595.5f, 14.0f, 1.0f);
    g.fillRect(246.0f, 595.5f, 14.0f, 1.0f);
    for (int i = 0; i < 2; ++i)
        drawEx4Number(g, i + 1, { l.foot[static_cast<std::size_t>(i)].x, 684.0f }, 17.0f, silver, paper);
}

/** The parts that move or light up, still: for the library. */
inline void drawEx4Still(juce::Graphics& g, const Ex4Look& look)
{
    const auto& l = ex4PedalLayout();
    drawEx4Lcd(g, l.lcd, look);
    for (std::size_t i = 0; i < l.knob.size(); ++i)
        drawEx4Knob(g, juce::Rectangle<float>(l.knobSize[i], l.knobSize[i]).withCentre(l.knob[i]), 0.0f, i > 1);
    for (std::size_t i = 0; i < l.button.size(); ++i)
        drawEx4Button(g, juce::Rectangle<float>(l.buttonSize.x, l.buttonSize.y).withCentre(l.button[i]), i < 2 ? 0u : look.fx[i - 2], false);
    for (std::size_t i = 0; i < 2; ++i)
    {
        drawEx4Arc(g, l.foot[i], l.arc, true, look.arc[i]);
        drawEx4Arc(g, l.foot[i], l.arc, false, look.arc[i + 2]);
        drawEx4Foot(g, juce::Rectangle<float>(l.footSize, l.footSize).withCentre(l.foot[i]), false);
    }
}

/** The working panel, on the pedal or in the editor under the board. */
class Ex4Panel final : public juce::Component
{
public:
    enum class Place { Pedal, Desk };
    Ex4Panel(Ex4Controller& c, Place where) : control(c), place(where), layout(where == Place::Pedal ? ex4PedalLayout() : ex4DeskLayout()), screen(*this)
    {
        setInterceptsMouseClicks(false, true);
        auto tip = [this](juce::Component& comp, juce::SettableTooltipClient& t, const char* title, const char* text)
        {
            t.setTooltip(juce::String::fromUTF8("J-EX \xc2\xb7 ") + juce::String::fromUTF8(title) + "\n" + juce::String::fromUTF8(text));
            comp.getProperties().set("playedByFoot", true); // stays put while it is used
            addAndMakeVisible(comp);
        };
        static constexpr const char* kKnobTips[5][2] = {
            { "SELEÇÃO", "Gire (arraste ou use a roda do mouse) para andar entre a memória e os quatro blocos. Clique para abrir todos os ajustes do bloco." },
            { "TIPO/VALOR", "Gire para trocar de memória ou de efeito. Clique para abrir a lista e, nas outras telas, para confirmar." },
            { "KNOB 1", "Muda o que a tela mostra acima dele. Clique para apertar o botão da tela." },
            { "KNOB 2", "Muda o que a tela mostra acima dele. Clique para apertar o botão da tela." },
            { "KNOB 3", "Muda o que a tela mostra acima dele. Clique para apertar o botão da tela." } };
        for (int i = 0; i < 5; ++i)
        {
            auto k = std::make_unique<Dial>(i > 1);
            k->pixels  = [this, i] { return i < 2 ? 9.0f : control.pixelsPerStep(i - 2); };
            k->onTurn  = [this, i](int by) { i == 0 ? control.turnSelect(by) : i == 1 ? control.turnValue(by) : control.turnKnob(i - 2, by); changed(); };
            k->onPress = [this, i] { i == 0 ? control.pressSelect() : i == 1 ? control.pressValue() : control.pressKnob(i - 2); changed(); };
            tip(*k, *k, kKnobTips[i][0], kKnobTips[i][1]);
            dials.push_back(std::move(k));
        }
        static constexpr const char* kButtonTips[3][2] = {
            { "SUGESTÕES", "Ajustes prontos para o efeito escolhido. Você também pode guardar os seus. Segure para travar os controles." },
            { "MENU/SAIR", "Abre o menu, ou volta uma tela. Segure para gravar a memória." },
            { "FX", "Liga ou desliga este bloco. Segure para ver todos os ajustes dele." } };
        for (int i = 0; i < 6; ++i)
        {
            auto b     = std::make_unique<Key>();
            b->onPress = [this, i] { i == 0 ? control.pressGear() : i == 1 ? control.pressMenu() : control.pressFx(i - 2); changed(); };
            b->onHold  = [this, i] { i == 0 ? control.holdGear() : i == 1 ? control.holdMenu() : control.holdFx(i - 2); changed(); };
            const auto* t = kButtonTips[std::min(i, 2)];
            tip(*b, *b, i < 2 ? t[0] : ("FX" + juce::String(i - 1)).toRawUTF8(), t[1]);
            keys.push_back(std::move(b));
        }
        for (int i = 0; i < 2; ++i)
        {
            auto f     = std::make_unique<Foot>(i == 1, place == Place::Desk);
            f->onPress   = [this, i] { control.foot(i); changed(); };
            f->onRelease = [this, i] { control.footUp(i); changed(); };
            tip(*f, *f, i == 0 ? "PEDAL \xe2\x96\xbc / 1" : "PEDAL \xe2\x96\xb2 / 2",
                "No modo memória troca de memória. No modo manual liga e desliga o FX1 e o FX2. Com a pedaleira desligada, liga.");
            feet.push_back(std::move(f));
        }
        manual.onPress = [this] { control.toggleManual(); changed(); };
        tip(manual, manual, "MANUAL", "Alterna entre os modos memória e manual. Na original são os dois pedais apertados juntos.");
        addAndMakeVisible(screen);
        if (place == Place::Pedal)
        {
            name.onPress = [this] { control.togglePower(); changed(); };
            tip(name, name, "LIGA/DESLIGA", "Clique no nome para ligar ou desligar a pedaleira inteira.");
        }
        screen.setTooltip(juce::String::fromUTF8("J-EX \xc2\xb7 TELA\nClique num bloco para escolher e de novo para trocar o efeito. Arraste as barras para mudar os valores. A roda do mouse também funciona."));
        refresh();
    }

    void resized() override
    {
        const float s = scale();
        auto put      = [s](juce::Component& c, juce::Rectangle<float> r) { c.setBounds((r * s).toNearestInt()); };
        auto box      = [](juce::Point<float> c, float w, float h) { return juce::Rectangle<float>(w, h).withCentre(c); };
        screen.setBounds((layout.lcd * s).getSmallestIntegerContainer());
        for (std::size_t i = 0; i < dials.size(); ++i)
            put(*dials[i], box(layout.knob[i], layout.knobSize[i], layout.knobSize[i]));
        for (std::size_t i = 0; i < keys.size(); ++i) // room around them for the glow
            put(*keys[i], box(layout.button[i], layout.buttonSize.x * 1.45f, layout.buttonSize.y * 1.9f));
        for (std::size_t i = 0; i < feet.size(); ++i)
            put(*feet[i], place == Place::Pedal ? box(layout.foot[i], layout.arc * 2.5f, layout.arc * 2.5f) : box(layout.foot[i], 84.0f, layout.footSize));
        if (place == Place::Pedal)
        {
            put(manual, { 178.0f, 580.0f, 84.0f, 32.0f });
            put(name, { 28.0f, 390.0f, 388.0f, 40.0f });
        }
        else
            put(manual, { 730.0f - 34.0f, 195.0f, 78.0f, 26.0f });
    }

    void paint(juce::Graphics& g) override
    {
        if (place == Place::Pedal)
            return;
        // The editor prints its own names: larger, and with what each knob does right now.
        g.addTransform(juce::AffineTransform::scale(scale()));
        const auto& look = control.getLook();
        const juce::Colour ink(0xffdfe6ef), soft(0xff9aa6b8);
        g.setColour(juce::Colour(0xff050607));
        g.fillRoundedRectangle(layout.glass, 6.0f);
        g.setColour(juce::Colour(0xff343b46));
        g.drawRoundedRectangle(layout.glass.reduced(0.6f), 6.0f, 1.2f);
        g.setColour(ink);
        ex4Caption(g, "SELEÇÃO", 56.0f, 12.0f, 12.0f, 90.0f);
        ex4Caption(g, "TIPO/VALOR", 440.0f, 12.0f, 12.0f, 90.0f);
        ex4Caption(g, "SUGESTÕES", 56.0f, 116.0f, 12.0f, 90.0f);
        ex4Caption(g, "MENU/SAIR", 440.0f, 116.0f, 12.0f, 90.0f);
        g.setColour(soft);
        ex4Caption(g, "SEGURE: TRAVA", 56.0f, 164.0f, 10.0f, 92.0f);
        ex4Caption(g, "SEGURE: GRAVAR", 440.0f, 164.0f, 10.0f, 92.0f);
        for (std::size_t k = 0; k < 3; ++k)
        {
            const float x = layout.knob[k + 2].x;
            g.setColour(ink);
            ex4Caption(g, look.knobName[k].toRawUTF8(), x, 9.0f, 12.0f, 90.0f);
            g.setColour(juce::Colours::white);
            ex4Caption(g, look.knobValue[k].toRawUTF8(), x, 99.0f, 14.0f, 92.0f);
        }
        g.setColour(juce::Colour(0xff3a4454));
        g.drawRoundedRectangle(696.5f, 195.5f, 77.0f, 25.0f, 5.0f, 1.2f);
        g.setColour(control.getModel().choice("ex4_fsw_mode", 1) == 1 ? juce::Colour(0xff74c8ff) : soft);
        ex4Caption(g, "MANUAL", 735.0f, 201.0f, 12.0f, 70.0f);
        for (int b = 0; b < kNumFxBlocks; ++b)
        {
            g.setColour(ink);
            ex4Caption(g, ("FX" + juce::String(b + 1)).toRawUTF8(), layout.button[static_cast<std::size_t>(b + 2)].x, 133.0f, 12.0f, 40.0f);
        }
    }

    /** Called on every screen tick, after the controller's own refresh. */
    void refresh()
    {
        const auto& look = control.getLook();
        if (look == shown)
            return;
        if (!(look.lcd == shown.lcd) || look.on != shown.on)
            screen.repaint();
        for (std::size_t i = 0; i < 4; ++i)
            keys[i + 2]->setLight(look.fx[i]);
        for (std::size_t i = 0; i < 2; ++i)
            feet[i]->setLights(look.arc[i], look.arc[i + 2]);
        if (place == Place::Desk && (look.knobName != shown.knobName || look.knobValue != shown.knobValue || look.arc != shown.arc))
            repaint();
        shown = look;
    }

    /** Runs after anything is touched, so the display answers at once. */
    std::function<void()> onChange;

private:
    [[nodiscard]] float scale() const { return static_cast<float>(getWidth()) / (place == Place::Pedal ? 440.0f : 782.0f); }
    void changed()
    {
        control.refresh();
        refresh();
        if (onChange)
            onChange();
    }

    struct Dial final : public juce::Component, public juce::SettableTooltipClient
    {
        explicit Dial(bool chromeRim) : rim(chromeRim) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
        std::function<float()> pixels;
        std::function<void(int)> onTurn;
        std::function<void()> onPress;
        void paint(juce::Graphics& g) override { drawEx4Knob(g, getLocalBounds().toFloat(), angle, rim, isMouseButtonDown()); }
        bool hitTest(int x, int y) override { return getLocalBounds().getCentre().toFloat().getDistanceFrom(juce::Point<int>(x, y).toFloat()) <= static_cast<float>(getWidth()) * 0.5f; }
        void mouseDown(const juce::MouseEvent&) override
        {
            done = 0;
            perStep = pixels();
            repaint();
        }
        void mouseDrag(const juce::MouseEvent& e) override
        {
            const float fine = e.mods.isShiftDown() ? 4.0f : 1.0f;
            const int total  = static_cast<int>(static_cast<float>(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (perStep * fine));
            step(total - std::exchange(done, total));
        }
        void mouseUp(const juce::MouseEvent& e) override
        {
            repaint();
            if (!e.mouseWasDraggedSinceMouseDown())
                onPress();
        }
        void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
        {
            wheel += (w.isReversed ? -w.deltaY : w.deltaY) * (pixels() < 4.0f ? 24.0f : 8.0f);
            const int steps = static_cast<int>(wheel);
            wheel -= static_cast<float>(steps);
            step(steps);
        }
        void step(int by)
        {
            if (by == 0)
                return;
            angle += static_cast<float>(by) * 0.13f;
            repaint();
            onTurn(by);
        }
        bool rim;
        float angle = 0.0f, wheel = 0.0f, perStep = 8.0f;
        int done = 0;
    };

    /** Button that tells a press from a hold. */
    struct Key final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
    {
        Key() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        std::function<void()> onPress, onHold;
        void setLight(juce::uint32 c)
        {
            if (std::exchange(light, c) != c)
                repaint();
        }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            drawEx4Button(g, juce::Rectangle<float>(r.getWidth() / 1.45f, r.getHeight() / 1.9f).withCentre(r.getCentre()), light, isMouseButtonDown());
        }
        void mouseDown(const juce::MouseEvent&) override
        {
            held = false;
            startTimer(700);
            repaint();
        }
        void mouseUp(const juce::MouseEvent& e) override
        {
            stopTimer();
            repaint();
            if (!held && getLocalBounds().contains(e.getPosition()))
                onPress();
        }
        void timerCallback() override
        {
            stopTimer();
            held = true;
            onHold();
        }
        juce::uint32 light = 0u;
        bool held = false;
    };

    struct Foot final : public juce::Component, public juce::SettableTooltipClient
    {
        Foot(bool isUp, bool flatButton) : up(isUp), flat(flatButton) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        std::function<void()> onPress, onRelease;
        void setLights(juce::uint32 a, juce::uint32 b)
        {
            if (a == upper && b == lower)
                return;
            upper = a;
            lower = b;
            repaint();
        }
        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            if (flat)
            {
                const auto light = upper != 0u ? upper : lower;
                g.setColour(juce::Colour(isMouseButtonDown() ? 0xff141a22u : 0xff222a36u));
                g.fillRoundedRectangle(r.reduced(0.5f), 5.0f);
                g.setColour(light != 0u ? juce::Colour(light) : juce::Colour(0xff3a4454));
                g.drawRoundedRectangle(r.reduced(1.0f), 5.0f, 1.8f);
                g.setColour(juce::Colour(0xffe6ecf5));
                drawEx4Triangle(g, r.getCentre(), r.getHeight() * 0.8f, up);
                return;
            }
            const float arc = r.getWidth() / 2.5f;
            drawEx4Arc(g, r.getCentre(), arc, true, upper);
            drawEx4Arc(g, r.getCentre(), arc, false, lower);
            drawEx4Foot(g, juce::Rectangle<float>(arc * 1.07f, arc * 1.07f).withCentre(r.getCentre()), isMouseButtonDown());
        }
        void mouseDown(const juce::MouseEvent&) override
        {
            onPress(); // at once, as a foot expects
            repaint();
        }
        void mouseUp(const juce::MouseEvent&) override
        {
            onRelease();
            repaint();
        }
        bool up, flat;
        juce::uint32 upper = 0u, lower = 0u;
    };

    /** Something printed that can be clicked. */
    struct Print final : public juce::Component, public juce::SettableTooltipClient
    {
        Print() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        std::function<void()> onPress;
        void paint(juce::Graphics& g) override
        {
            if (isMouseOver())
            {
                g.setColour(juce::Colours::white.withAlpha(0.10f));
                g.fillRoundedRectangle(getLocalBounds().toFloat(), static_cast<float>(getHeight()) * 0.2f);
            }
        }
        void mouseEnter(const juce::MouseEvent&) override { repaint(); }
        void mouseExit(const juce::MouseEvent&) override { repaint(); }
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (getLocalBounds().contains(e.getPosition()))
                onPress();
        }
    };

    struct Screen final : public juce::Component, public juce::SettableTooltipClient
    {
        explicit Screen(Ex4Panel& p) : panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void paint(juce::Graphics& g) override { drawEx4Lcd(g, getLocalBounds().toFloat(), panel.control.getLook()); }
        /** On the board the display is too small to aim at: a click there opens the editor instead. */
        [[nodiscard]] bool tooSmall() const { return getWidth() < 150; }
        [[nodiscard]] juce::Point<float> at(const juce::MouseEvent& e) const
        {
            return { e.position.x * 320.0f / static_cast<float>(std::max(1, getWidth())), e.position.y * 240.0f / static_cast<float>(std::max(1, getHeight())) };
        }
        void mouseDown(const juce::MouseEvent& e) override
        {
            dragged = tooSmall() ? juce::String() : panel.control.paramAt(at(e));
            if (dragged.isEmpty())
                return;
            panel.control.selectParam(dragged);
            start = panel.control.getModel().normalised(dragged);
            done  = 0;
        }
        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (dragged.isEmpty() || !e.mouseWasDraggedSinceMouseDown())
                return;
            if (Ex4Controller::isOwn(dragged))
            {
                const int steps = (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 10;
                if (const int by = steps - std::exchange(done, steps); by != 0)
                    panel.control.wheel(at(e) - (e.position - e.mouseDownPosition) * (320.0f / static_cast<float>(std::max(1, getWidth()))), by);
                panel.changed();
                return;
            }
            auto& m      = panel.control.getModel();
            float v      = start + static_cast<float>(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / (static_cast<float>(getWidth()) * (e.mods.isShiftDown() ? 1.6f : 0.4f));
            const int n  = m.positions(dragged);
            v            = juce::jlimit(0.0f, 1.0f, v);
            m.setNormalised(dragged, n > 1 ? std::round(v * static_cast<float>(n - 1)) / static_cast<float>(n - 1) : v);
            panel.changed();
        }
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (!tooSmall() && !e.mouseWasDraggedSinceMouseDown())
            {
                panel.control.click(at(e));
                panel.changed();
            }
        }
        void mouseDoubleClick(const juce::MouseEvent& e) override
        {
            if (const auto id = tooSmall() ? juce::String() : panel.control.paramAt(at(e)); id.isNotEmpty() && !Ex4Controller::isOwn(id))
            {
                panel.control.getModel().reset(id);
                panel.changed();
            }
        }
        void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
        {
            if (tooSmall())
                return;
            wheel += (w.isReversed ? -w.deltaY : w.deltaY) * 10.0f;
            const int steps = static_cast<int>(wheel);
            wheel -= static_cast<float>(steps);
            if (steps != 0)
            {
                panel.control.wheel(at(e), steps);
                panel.changed();
            }
        }
        Ex4Panel& panel;
        juce::String dragged;
        float start = 0.0f, wheel = 0.0f;
        int done = 0;
    };

    Ex4Controller& control;
    Place place;
    const Ex4Layout& layout;
    Ex4Look shown;
    std::vector<std::unique_ptr<Dial>> dials;
    std::vector<std::unique_ptr<Key>> keys;
    std::vector<std::unique_ptr<Foot>> feet;
    Print manual, name;
    Screen screen;
};

} // namespace BossBD2Sim::UI
