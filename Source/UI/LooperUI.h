#pragma once

#include "../DSP/BossRC5.h"
#include "../DSP/ExtraPedalSpecs.h"
#include "../Presets/LoopMemories.h"
#include "LooperLcd.h"
#include "PtBR.h"

#include <array>
#include <cmath>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <utility>
#include <vector>

/**
 * Panel of the J-LP loop station, laid out and operated like the RC-5: a dot display, one metal
 * knob that turns and presses, and four round buttons. Coordinates are the pedal artwork's
 * 440 x 764 pixels.
 */
namespace BossBD2Sim::UI
{

inline juce::String extraValueText(const juce::String& paramId, float v);

inline constexpr float kLooperLcd[4]     = { 66.0f, 101.0f, 222.0f, 80.0f };
inline constexpr float kLooperPad[4]     = { 42.0f, 430.0f, 356.0f, 250.0f }; // y without the artwork's 22 px offset
inline constexpr float kLooperKnob[3]    = { 316.0f, 119.0f, 74.0f };         // x, y, size
inline constexpr float kLooperButtonY    = 235.0f, kLooperButtonSize = 40.0f; // centre and diameter
inline constexpr float kLooperButtonX[4] = { 94.0f, 171.0f, 248.0f, 325.0f }; // tempo, on/off, setup, memory
inline constexpr float kLooperWrite[4]   = { 222.0f, 262.0f, 130.0f, 18.0f };

inline const juce::Colour kLooperGrey { 0xff8d99a6 }, kLooperRed { 0xffff5a5a }, kLooperGreen { 0xff4fd888 };

/** What the display and the buttons show. */
struct LooperScreen
{
    LcdFrame lcd;
    juce::Colour light { 0xff3f74ff };
    float contrast = 1.0f;
    std::array<bool, 4> glow {};
    std::array<juce::Colour, 4> button { kLooperRed, kLooperGrey, kLooperGrey, kLooperGrey };

    bool operator==(const LooperScreen&) const = default;

    /** As it comes out of the box, for the Library. */
    static LooperScreen factory()
    {
        LooperScreen s;
        s.lcd.big("01", 1, 5);
        s.lcd.text(juce::String::fromUTF8("Memória"), 41, 7);
        s.lcd.text("01", 41, 18);
        return s;
    }
};

inline void drawLooperScreen(juce::Graphics& g, juce::Rectangle<float> r, const LooperScreen& s) { drawLcd(g, r, s.lcd, s.light, s.contrast); }

/** Knob turned from solid metal. It turns without end, so it has no mark. */
inline void drawSpunKnob(juce::Graphics& g, juce::Rectangle<float> r, float angle, bool down = false)
{
    const auto c  = r.getCentre();
    const float d = std::min(r.getWidth(), r.getHeight()) * (down ? 0.97f : 1.0f), rad = d * 0.46f;
    auto disc     = [&c](float radius) { return juce::Rectangle<float>(radius * 2.0f, radius * 2.0f).withCentre(c); };
    g.setColour(juce::Colour(0xb0000000));
    g.fillEllipse(disc(rad).translated(d * 0.02f, d * (down ? 0.02f : 0.05f)));
    // Knurled edge
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffd9d5cf), c.x - rad, c.y - rad, juce::Colour(0xff4b4845), c.x + rad, c.y + rad, false));
    g.fillEllipse(disc(rad));
    constexpr int kTeeth = 64;
    g.setColour(juce::Colour(0x70201e1c));
    for (int i = 0; i < kTeeth; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / kTeeth + angle;
        g.drawLine({ c.getPointOnCircumference(rad * 0.90f, a), c.getPointOnCircumference(rad, a) }, std::max(0.4f, d * 0.012f));
    }
    // The lathe's finish catches the light in opposite wedges.
    const float face = rad * 0.88f;
    constexpr int kWedges = 72;
    for (int i = 0; i < kWedges; ++i)
    {
        const float a0 = juce::MathConstants<float>::twoPi * static_cast<float>(i) / kWedges;
        const float k  = 0.5f + 0.5f * std::cos(2.0f * (a0 - 0.75f)), k2 = 0.5f + 0.5f * std::cos(6.0f * (a0 + 0.3f));
        juce::Path w;
        w.addPieSegment(disc(face), a0, a0 + juce::MathConstants<float>::twoPi * 1.2f / kWedges, 0.0f);
        g.setColour(juce::Colour(0xff77736e).interpolatedWith(juce::Colour(0xfff6f3ee), 0.85f * k * k + 0.15f * k2));
        g.fillPath(w);
    }
    g.setColour(juce::Colour(0x18000000));
    for (float q = 0.2f; q < 1.0f; q += 0.2f)
        g.drawEllipse(disc(face * q), std::max(0.3f, d * 0.006f));
    g.setColour(juce::Colour(0x60000000));
    g.drawEllipse(disc(face), std::max(0.5f, d * 0.012f));
}

/** One of the small round buttons; light is the colour of its rubber. */
inline void drawRoundButton(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour light, bool glow, bool down)
{
    const float d = std::min(r.getWidth(), r.getHeight());
    const auto c  = r.getCentre();
    auto disc     = [&](float size) { return juce::Rectangle<float>(d * size, d * size).withCentre(c); };
    g.setColour(juce::Colour(0xff3a3d42));
    g.fillEllipse(disc(1.0f));
    g.setColour(juce::Colour(0xff08090a));
    g.fillEllipse(disc(0.93f));
    const auto cap = (down ? light.darker(0.35f) : light).withMultipliedBrightness(glow ? 1.0f : 0.86f);
    g.setGradientFill(juce::ColourGradient(cap.brighter(glow ? 0.7f : 0.25f), c.x, c.y - d * 0.12f, cap.darker(0.12f), c.x, c.y + d * 0.36f, true));
    g.fillEllipse(disc(0.70f));
    if (glow)
    {
        g.setColour(light.withAlpha(0.40f));
        g.drawEllipse(disc(0.82f), d * 0.09f);
    }
}

/** Black control panel of the loop station with everything printed on it. */
inline void drawLooperPanel(juce::Graphics& g)
{
    const juce::Rectangle<float> panel(34.0f, 78.0f, 372.0f, 208.0f);
    g.setColour(juce::Colour(0xff0f1012));
    g.fillRoundedRectangle(panel, 12.0f);
    g.setColour(juce::Colour(0x24ffffff));
    g.drawRoundedRectangle(panel.reduced(1.0f), 11.0f, 1.0f);

    g.setColour(juce::Colour(0xfff2f3f5));
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    auto text = [&g](const char* t, float cx, float y, float w)
    {
        g.drawFittedText(juce::String::fromUTF8(t), juce::Rectangle<float>(cx - w * 0.5f, y, w, 13.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    };
    const float knob = kLooperKnob[0] + kLooperKnob[2] * 0.5f;
    text("MEMÓRIA /", knob, 88.0f, 90.0f);
    text("NÍVEL DO LOOP", knob, 101.0f, 92.0f);
    const float above = kLooperButtonY - 36.0f, below = kLooperButtonY + 26.0f;
    text("RITMO", (kLooperButtonX[0] + kLooperButtonX[1]) * 0.5f, above, 60.0f);
    text("AJUSTES", kLooperButtonX[2], above, 70.0f);
    text("MEMÓRIA", kLooperButtonX[3], above, 76.0f);
    text("TEMPO", kLooperButtonX[0], below, 64.0f);
    text("LIGA/DESL.", kLooperButtonX[1], below, 74.0f);
    const float middle = kLooperWrite[0] + kLooperWrite[2] * 0.5f;
    text("SALVAR", middle, below, 54.0f);
    g.fillRect(juce::Rectangle<float>(kLooperWrite[0], below + 6.0f, 34.0f, 1.6f));
    g.fillRect(juce::Rectangle<float>(kLooperWrite[0] + kLooperWrite[2] - 34.0f, below + 6.0f, 34.0f, 1.6f));
}

/** The working panel: knob, buttons, menus and what the display says about all of it. */
class LooperControls final : public juce::Component
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    using State = DSP::BossRC5::State;

    LooperControls(APVTS& s, DSP::BossRC5& rc, Presets::LoopMemories& m, const std::function<void(juce::Component&, const juce::String&)>& tag)
        : apvts(s), looper(rc), memories(m), shownMemory(m.getCurrent()), lastPhraseUndone(rc.isUndone())
    {
        setInterceptsMouseClicks(false, true);
        auto add = [this, &tag](juce::Component& c, juce::SettableTooltipClient& t, const char* id, const char* text)
        {
            c.getProperties().set("playedByFoot", true); // stays put while it is used
            tag(c, id);
            t.setTooltip(juce::String::fromUTF8(text));
            addAndMakeVisible(c);
        };
        add(knob, knob, "", "J-LP \xc2\xb7 KNOB\nGire arrastando ou com a roda do mouse. Clique para apertar: alterna entre trocar de memória e mudar o nível do loop. Nos menus, girar escolhe e apertar confirma.");
        add(buttons[Tempo], buttons[Tempo], "", "J-LP \xc2\xb7 TEMPO\nBata aqui no ritmo da música para acertar o andamento, ou gire o knob depois de apertar.");
        add(buttons[OnOff], buttons[OnOff], "", "J-LP \xc2\xb7 LIGA/DESL.\nRitmo desligado, ligado ou pronto (piscando: entra junto com o loop). Segure 2 segundos para escolher a levada.");
        add(buttons[Setup], buttons[Setup], "", "J-LP \xc2\xb7 AJUSTES\nO que aparece no visor, contraste e pasta das gravações.");
        add(buttons[Memory], buttons[Memory], "", "J-LP \xc2\xb7 MEMÓRIA\nAjustes do loop, do ritmo e o nome da memória. Fica verde quando a memória tem uma gravação.");
        add(write, write, "", "J-LP \xc2\xb7 SALVAR\nGrava o loop e os ajustes em uma das 99 memórias. No pedal original são os dois botões de cima apertados juntos.");
        add(display, display, "", "J-LP \xc2\xb7 VISOR\nClique para abrir a lista com as 99 memórias e todos os ajustes.");

        knob.onTurn  = [this](int steps) { turn(steps); };
        knob.onPress = [this] { press(); };
        buttons[Tempo].setTriggeredOnMouseDown(true);
        buttons[Tempo].onClick  = [this] { tapTempo(); };
        buttons[OnOff].onClick  = [this] { if (!std::exchange(heldDone, false)) cycleRhythm(); };
        buttons[Setup].onClick  = [this] { page == Page::Menu && section == Section::Setup ? home() : openMenu(Section::Setup); };
        buttons[Memory].onClick = [this] { page == Page::Menu && section != Section::Setup ? home() : openMenu(Section::Loop); };
        write.onClick           = [this] { page == Page::Write ? home() : openWrite(); };
        display.onClick         = [this] { showMenu(display); };
    }

    void resized() override
    {
        const float s = static_cast<float>(getWidth()) / 440.0f;
        auto put      = [s](juce::Component& c, float x, float y, float w, float h) { c.setBounds((juce::Rectangle<float>(x, y, w, h) * s).toNearestInt()); };
        put(knob, kLooperKnob[0], kLooperKnob[1], kLooperKnob[2], kLooperKnob[2]);
        for (std::size_t i = 0; i < buttons.size(); ++i)
            put(buttons[i], kLooperButtonX[i] - kLooperButtonSize * 0.5f, kLooperButtonY - kLooperButtonSize * 0.5f, kLooperButtonSize, kLooperButtonSize);
        put(write, kLooperWrite[0], kLooperWrite[1], kLooperWrite[2], kLooperWrite[3]);
        put(display, kLooperLcd[0], kLooperLcd[1], kLooperLcd[2], kLooperLcd[3]);
    }

    /** Called on every screen tick: what is held down, what is over, and the picture to show. */
    LooperScreen refresh(bool pedalOn)
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (!buttons[OnOff].isDown())
            onOffDown = 0.0;
        else if (onOffDown <= 0.0)
            onOffDown = now;
        else if (!heldDone && now - onOffDown > 2000.0)
        {
            heldDone = true;
            openMenu(Section::Rhythm);
        }
        if (pendingSwitch && now > switchAt)
        {
            pendingSwitch = false;
            goTo(shownMemory);
        }
        else if (!pendingSwitch && page != Page::Confirm)
            shownMemory = memories.getCurrent();
        if (page == Page::TempoPage && now > pageUntil)
            home();
        if (const bool undone = looper.isUndone(); std::exchange(lastPhraseUndone, undone) != undone && looper.getState() != State::Empty)
            flash(undone ? "Desfeito" : "Refeito");

        auto screen = compose(pedalOn, now);
        for (std::size_t i = 0; i < buttons.size(); ++i)
            buttons[i].set(screen.button[i], screen.glow[i]);
        return screen;
    }

    [[nodiscard]] juce::String readout() const
    {
        juce::StringArray parts { memories.getName(memories.getCurrent()) };
        for (const auto* id : { "rc5_level", "rc5_rhythm_level", "rc5_tempo", "rc5_beat_pattern" })
            parts.add(juce::String::fromUTF8(findExtraParam(id)->label) + ": " + valueText(id));
        return parts.joinIntoString("  |  ");
    }

    /** Everything at once, for whoever prefers the mouse to the knob. */
    void showMenu(juce::Component& near)
    {
        juce::PopupMenu menu, list;
        const int now = memories.getCurrent();
        juce::Component::SafePointer<LooperControls> safe(this);
        auto item = [](const juce::String& text, bool ticked, std::function<void()> fn, bool enabled = true)
        {
            juce::PopupMenu::Item i(text);
            i.setTicked(ticked).setEnabled(enabled).setAction(std::move(fn));
            return i;
        };
        for (int first = 0; first < Presets::LoopMemories::kNumMemories; first += 20)
        {
            const int last = std::min(first + 20, Presets::LoopMemories::kNumMemories);
            juce::PopupMenu part;
            bool here = false;
            for (int i = first; i < last; ++i)
            {
                here |= i == now;
                part.addItem(item(two(i) + "  " + memories.getName(i) + (memories.hasPhrase(i) ? juce::String::fromUTF8("  \xe2\x97\x8f") : juce::String()), i == now,
                                  [safe, i] { if (safe != nullptr) safe->askFor(i); }));
            }
            list.addSubMenu(two(first) + " a " + two(last - 1), part, true, nullptr, here);
        }
        menu.addSectionHeader(two(now) + "  " + memories.getName(now));
        menu.addSubMenu(juce::String::fromUTF8("Trocar de memória"), list);
        menu.addItem(item(juce::String::fromUTF8("Salvar nesta memória"), false, [safe, now] { if (safe != nullptr) safe->save(now); }));
        menu.addItem(item("Salvar em outra...", false, [safe] { if (safe != nullptr) safe->openWrite(); }));
        menu.addItem(item("Mudar o nome...", false, [safe] { if (safe != nullptr) safe->askName(); }));
        menu.addItem(item(juce::String::fromUTF8("Apagar esta memória..."), false, [safe] { if (safe != nullptr) safe->openErase(); }));
        menu.addSeparator();
        for (const auto part : { Section::Loop, Section::Rhythm })
        {
            juce::PopupMenu sub;
            for (const auto& e : itemsOf(part))
                if (e.id != nullptr)
                    sub.addSubMenu(juce::String::fromUTF8(e.label) + ": " + valueText(e.id), valuesOf(e.id), !locked(e.id));
            menu.addSubMenu(part == Section::Loop ? "Loop" : "Ritmo", sub);
        }
        juce::PopupMenu look;
        for (int i = 0; i < kNumViews; ++i)
            look.addItem(item(juce::String::fromUTF8(kViews[i]), i == view, [safe, i] { if (safe != nullptr) safe->view = i; }));
        menu.addSubMenu("Visor", look);
        menu.addItem(item(juce::String::fromUTF8("Abrir a pasta das gravações"), false, [safe] { if (safe != nullptr) safe->openFolder(); }));
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(near));
    }

private:
    enum Buttons { Tempo, OnOff, Setup, Memory };
    enum class Page { Play, TempoPage, Menu, Write, Erase, Confirm, Name };
    enum class Section { Loop, Rhythm, Setup };
    static constexpr int kNumViews = 5;
    static constexpr const char* kViews[kNumViews] = { "Número e estado", "Estado", "Posição", "Nome", "Compasso" };

    struct Item
    {
        const char* label;
        const char* id = nullptr; // a parameter, or
        int action     = -1;      // one of the below
    };
    enum Action { ViewMode, Contrast, Folder, Rename, Erase };

    /** Turns without end; a click is a press. */
    struct Encoder final : public juce::Component, public juce::SettableTooltipClient
    {
        Encoder() { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); }
        std::function<void(int)> onTurn;
        std::function<void()> onPress;
        void paint(juce::Graphics& g) override { drawSpunKnob(g, getLocalBounds().toFloat(), angle, isMouseButtonDown()); }
        void mouseDown(const juce::MouseEvent&) override { done = 0; repaint(); }
        void mouseDrag(const juce::MouseEvent& e) override
        {
            const int total = (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 5;
            step(total - std::exchange(done, total));
        }
        void mouseUp(const juce::MouseEvent& e) override
        {
            repaint();
            if (!e.mouseWasDraggedSinceMouseDown() && onPress)
                onPress();
        }
        void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
        {
            wheel += (w.isReversed ? -w.deltaY : w.deltaY) * 12.0f;
            const int steps = static_cast<int>(wheel);
            wheel -= static_cast<float>(steps);
            step(steps);
        }
        void step(int steps)
        {
            if (steps == 0)
                return;
            angle += static_cast<float>(steps) * 0.16f;
            repaint();
            if (onTurn)
                onTurn(steps);
        }
        float angle = 0.0f, wheel = 0.0f;
        int done = 0;
    };

    struct RoundButton final : public juce::Button
    {
        RoundButton() : juce::Button({})
        {
            setWantsKeyboardFocus(false);
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void set(juce::Colour c, bool shouldGlow)
        {
            const bool same = light == c && glow == shouldGlow;
            light           = c;
            glow            = shouldGlow;
            if (!same)
                repaint();
        }
        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            drawRoundButton(g, getLocalBounds().toFloat().reduced(0.5f), over ? light.brighter(0.15f) : light, glow, down);
        }
        juce::Colour light = kLooperGrey;
        bool glow          = false;
    };

    /** Printed text or glass that can be clicked. */
    struct HotArea final : public juce::Button
    {
        HotArea() : juce::Button({})
        {
            setWantsKeyboardFocus(false);
            setMouseCursor(juce::MouseCursor::PointingHandCursor);
        }
        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            if (over || down)
            {
                g.setColour(juce::Colours::white.withAlpha(down ? 0.22f : 0.10f));
                g.fillRoundedRectangle(getLocalBounds().toFloat(), static_cast<float>(getHeight()) * 0.15f);
            }
        }
    };

    // ------------------------------------------------------------------ menus

    static const std::vector<Item>& itemsOf(Section s)
    {
        static const std::vector<Item> loop {
            { "Nível do loop", "rc5_level" }, { "Reverso", "rc5_reverse" }, { "Tocar 1 vez", "rc5_oneshot" }, { "Após gravar", "rc5_rec_action" },
            { "Camada", "rc5_dub_mode" }, { "Grav. auto", "rc5_auto_rec" }, { "Compassos", "rc5_measure" }, { "Início", "rc5_start" },
            { "Final", "rc5_stop_mode" }, { "Tempo do fade", "rc5_fade" }, { "Nome", nullptr, Rename }, { "Apagar tudo", nullptr, Erase } };
        static const std::vector<Item> beat {
            { "Levada", "rc5_beat_pattern" }, { "Kit", "rc5_kit" }, { "Nível do ritmo", "rc5_rhythm_level" }, { "Variação", "rc5_variation" },
            { "Compasso", "rc5_beat" }, { "Andamento", "rc5_tempo" }, { "Reverb", "rc5_reverb" }, { "Graves", "rc5_tone_low" }, { "Agudos", "rc5_tone_high" },
            { "Trocar A/B", "rc5_var_change" }, { "Virada", "rc5_fill" }, { "Entrada", "rc5_rhythm_start" }, { "Saída", "rc5_rhythm_stop" },
            { "Conta: gravar", "rc5_rec_count" }, { "Conta: tocar", "rc5_play_count" }, { "Parte 1", "rc5_part1" }, { "Parte 2", "rc5_part2" },
            { "Parte 3", "rc5_part3" }, { "Parte 4", "rc5_part4" } };
        static const std::vector<Item> setup { { "Visor", nullptr, ViewMode }, { "Contraste", nullptr, Contrast }, { "Abrir pasta", nullptr, Folder } };
        return s == Section::Loop ? loop : s == Section::Rhythm ? beat : setup;
    }
    // MEMORY walks through the loop's items and then the rhythm's.
    [[nodiscard]] const Item& currentItem() const { return itemsOf(section)[static_cast<std::size_t>(entry)]; }

    void home()
    {
        page    = Page::Play;
        editing = false;
    }
    void openMenu(Section s)
    {
        section = s;
        entry   = 0;
        editing = false;
        page    = Page::Menu;
    }
    void openWrite()
    {
        target = memories.getCurrent();
        page   = Page::Write;
    }
    void openErase()
    {
        yes  = false;
        page = Page::Erase;
    }

    void turn(int steps)
    {
        switch (page)
        {
            case Page::Play:
                if (knobIsLevel)
                {
                    change("rc5_level", steps);
                    flash({}); // the level is shown in full
                    levelUntil = juce::Time::getMillisecondCounterHiRes() + 1500.0;
                }
                else
                {
                    // The memory is read once the knob comes to rest, not on every number it passes.
                    shownMemory   = wrap(shownMemory + steps, Presets::LoopMemories::kNumMemories);
                    pendingSwitch = true;
                    switchAt      = juce::Time::getMillisecondCounterHiRes() + 350.0;
                }
                break;
            case Page::TempoPage:
                change("rc5_tempo", steps);
                pageUntil = juce::Time::getMillisecondCounterHiRes() + 4000.0;
                break;
            case Page::Menu:
                if (!editing)
                    moveEntry(steps > 0 ? 1 : -1);
                else if (currentItem().id != nullptr)
                    change(currentItem().id, steps);
                else if (currentItem().action == ViewMode)
                    view = wrap(view + (steps > 0 ? 1 : -1), kNumViews);
                else if (currentItem().action == Contrast)
                    contrast = juce::jlimit(1, 10, contrast + steps);
                break;
            case Page::Write: target = wrap(target + steps, Presets::LoopMemories::kNumMemories); break;
            case Page::Erase:
            case Page::Confirm: yes = steps > 0; break;
            case Page::Name:
            {
                const auto letters = juce::String::fromUTF8(kLetters);
                const int at       = std::max(0, letters.indexOfChar(nameLetter(cursor)));
                setNameLetter(cursor, letters[wrap(at + steps, letters.length())]);
                break;
            }
        }
    }

    void moveEntry(int by)
    {
        const int size = static_cast<int>(itemsOf(section).size());
        entry += by;
        if (entry >= 0 && entry < size)
            return;
        if (section != Section::Setup)
            section = section == Section::Loop ? Section::Rhythm : Section::Loop;
        entry = by > 0 ? 0 : static_cast<int>(itemsOf(section).size()) - 1;
    }

    void press()
    {
        switch (page)
        {
            case Page::Play:
                knobIsLevel = !knobIsLevel;
                flash(knobIsLevel ? juce::String::fromUTF8("Nível do loop") : juce::String::fromUTF8("Memória"));
                break;
            case Page::TempoPage: home(); break;
            case Page::Menu:
                if (currentItem().action == Folder)
                    openFolder();
                else if (currentItem().action == Erase)
                    openErase();
                else if (currentItem().action == Rename)
                {
                    draft  = memories.getName(memories.getCurrent()).paddedRight(' ', Presets::LoopMemories::kNameLength);
                    cursor = 0;
                    page   = Page::Name;
                }
                else if (currentItem().id != nullptr && locked(currentItem().id))
                    flash("Apague o loop");
                else
                    editing = !editing;
                break;
            case Page::Write: save(target); break;
            case Page::Erase:
                if (yes)
                {
                    memories.erase(memories.getCurrent());
                    flash("Apagada");
                }
                home();
                break;
            case Page::Confirm:
                home();
                if (yes)
                    memories.select(shownMemory);
                shownMemory = memories.getCurrent();
                break;
            case Page::Name:
                if (++cursor == Presets::LoopMemories::kNameLength)
                {
                    memories.rename(memories.getCurrent(), draft);
                    home();
                    flash("Nome salvo");
                }
                break;
        }
    }

    /** Going to another memory loses what was not saved: ask first. */
    void askFor(int i)
    {
        shownMemory = i;
        goTo(i);
    }
    void goTo(int i)
    {
        if (i == memories.getCurrent())
            return;
        if (!memories.isUnsaved())
        {
            memories.select(i);
            return;
        }
        yes  = false;
        page = Page::Confirm;
    }

    void save(int i)
    {
        const bool ok = memories.write(i);
        home();
        flash(ok ? "Salvo em " + two(i) : juce::String("Erro ao salvar"));
    }

    void openFolder() const
    {
        memories.getFolder().createDirectory();
        memories.getFolder().startAsProcess();
    }

    void askName()
    {
        auto* aw = new juce::AlertWindow(juce::String::fromUTF8("Nome da memória ") + two(memories.getCurrent()), juce::String::fromUTF8("Até 12 letras:"),
                                         juce::AlertWindow::NoIcon, getTopLevelComponent());
        aw->setColour(juce::AlertWindow::backgroundColourId, juce::Colour(0xff1b1f26));
        aw->setColour(juce::AlertWindow::textColourId, juce::Colour(0xffe6ecf5));
        aw->setColour(juce::AlertWindow::outlineColourId, juce::Colour(0xff3e4858));
        aw->addTextEditor("name", memories.getName(memories.getCurrent()));
        aw->getTextEditor("name")->setInputRestrictions(Presets::LoopMemories::kNameLength);
        aw->addButton("Salvar", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true, juce::ModalCallbackFunction::create([safe = juce::Component::SafePointer(this), box = juce::Component::SafePointer(aw), i = memories.getCurrent()](int result)
        {
            if (result == 1 && safe != nullptr && box != nullptr)
                safe->memories.rename(i, box->getTextEditorContents("name"));
        }), true);
    }

    // ------------------------------------------------------------------ parameters

    static int wrap(int v, int n) noexcept { return ((v % n) + n) % n; }
    static juce::String two(int memory) { return juce::String(memory + 1).paddedLeft('0', 2); }
    [[nodiscard]] float value(const char* id) const { return apvts.getRawParameterValue(id)->load(); }

    [[nodiscard]] juce::String valueText(const char* id) const
    {
        auto* p = apvts.getParameter(id);
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(p))
            return ptbr::looperChoice(id, c->getCurrentChoiceName());
        return extraValueText(id, p->convertFrom0to1(p->getValue()));
    }

    /** The beat belongs to the phrase. */
    [[nodiscard]] bool locked(const char* id) const { return juce::String(id) == "rc5_beat" && looper.getState() != State::Empty; }

    void put(const char* id, float v)
    {
        auto* p = apvts.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    }
    void change(const char* id, int steps)
    {
        const auto& q = *findExtraParam(id);
        const float s = juce::String(q.unit) == "200" ? 0.005f * static_cast<float>(steps * 2) : static_cast<float>(steps);
        const auto r  = apvts.getParameterRange(id);
        put(id, juce::jlimit(r.start, r.end, value(id) + s));
    }

    juce::PopupMenu valuesOf(const char* id)
    {
        juce::PopupMenu m;
        juce::Component::SafePointer<LooperControls> safe(this);
        auto add = [&](juce::PopupMenu& to, const juce::String& text, float v, bool ticked)
        {
            to.addItem(juce::PopupMenu::Item(text).setTicked(ticked).setAction([safe, id, v] { if (safe != nullptr) safe->put(id, v); }));
        };
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter(id)))
        {
            const bool grouped = c->choices.size() == DSP::rhythm::kNumPatterns;
            juce::PopupMenu family;
            juce::String name;
            bool here = false;
            for (int i = 0; i < c->choices.size(); ++i)
            {
                const auto text = ptbr::looperChoice(id, c->choices[i]);
                const auto next = text.trimCharactersAtEnd("0123456789 ");
                if (grouped && next != name && name.isNotEmpty())
                {
                    m.addSubMenu(name, family, true, nullptr, std::exchange(here, false));
                    family.clear();
                }
                name = next;
                here |= i == c->getIndex();
                if (!grouped && i > 0 && i % 17 == 0)
                    m.addColumnBreak();
                add(grouped ? family : m, text, static_cast<float>(i), i == c->getIndex());
            }
            if (grouped)
                m.addSubMenu(name, family, true, nullptr, here);
            return m;
        }
        const auto r = apvts.getParameterRange(id);
        const juce::String unit(findExtraParam(id)->unit);
        const float gap = unit == "BPM" ? 20.0f : (r.end - r.start) / 10.0f;
        for (float v = r.start; v <= r.end + gap * 0.01f; v += gap)
            add(m, extraValueText(id, v), v, std::abs(value(id) - v) < gap * 0.05f);
        return m;
    }

    void cycleRhythm() { put("rc5_rhythm", static_cast<float>((juce::roundToInt(value("rc5_rhythm")) + 1) % 3)); }

    void tapTempo()
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        page             = Page::TempoPage;
        editing          = false;
        pageUntil        = now + 4000.0;
        if (now - lastTap > 2000.0) // slower than 40 BPM allows: a new count
            taps = 0;
        if (taps == 0)
            firstTap = now;
        lastTap = now;
        if (++taps >= 2)
            put("rc5_tempo", static_cast<float>(juce::jlimit(40.0, 300.0, std::round(60000.0 * (taps - 1) / (now - firstTap)))));
    }

    // ------------------------------------------------------------------ display

    void flash(const juce::String& text)
    {
        message      = text;
        messageUntil = text.isEmpty() ? 0.0 : juce::Time::getMillisecondCounterHiRes() + 1200.0;
    }
    [[nodiscard]] juce::juce_wchar nameLetter(int i) const { return i < draft.length() ? draft[i] : juce::juce_wchar(' '); }
    void setNameLetter(int i, juce::juce_wchar c) { draft = draft.substring(0, i) + juce::String::charToString(c) + draft.substring(i + 1); }

    [[nodiscard]] juce::String stateText() const
    {
        if (looper.isEnding())
            return "Parando";
        switch (looper.getState())
        {
            case State::Empty:       return "Vazio";
            case State::Recording:
            case State::Closing:     return "Gravando";
            case State::Playing:     return juce::roundToInt(value("rc5_reverse")) == 1 ? "Reverso" : "Tocando";
            case State::Overdubbing: return juce::roundToInt(value("rc5_dub_mode")) == 1 ? "Trocando" : "Camada";
            case State::Stopped:     return "Parado";
            case State::Standby:     return "Toque!";
            case State::CountIn:     return "Contando";
        }
        return {};
    }

    void beatDots(LcdFrame& f, int x, int y, int size) const
    {
        const int count = DSP::rhythm::beatAt(juce::jlimit(0, 16, juce::roundToInt(value("rc5_beat")))).count, beat = looper.getBeat();
        while (size > 2 && count * (size + 2) > LcdFrame::kWidth - x)
            --size;
        if (x == 0) // alone on its line: in the middle
            x = (LcdFrame::kWidth - count * (size + 2) + 2) / 2;
        for (int i = 0; i < count; ++i)
        {
            const int left = x + i * (size + 2);
            if (i == beat)
                f.fill(left, y, size, size);
            else if (size > 3)
                f.frame(left, y, size, size);
            else
                f.set(left + size / 2, y + size - 1);
        }
    }

    void positionBar(LcdFrame& f, int y, int h, double now) const
    {
        const auto s = looper.getState();
        f.frame(0, y, LcdFrame::kWidth, h);
        const bool recording = s == State::Recording || s == State::Closing;
        if (recording && std::fmod(now, 600.0) < 400.0)
            f.fill(2, y + 2, LcdFrame::kWidth - 4, h - 4);
        else if (!recording && s != State::Empty && s != State::Stopped)
            f.fill(2, y + 2, juce::roundToInt(static_cast<float>(LcdFrame::kWidth - 4) * looper.getPosition()), h - 4);
    }

    void nameInTwoLines(LcdFrame& f, const juce::String& name, int x, int y = 7) const
    {
        const int room = LcdFrame::kWidth - x;
        int cut        = name.lastIndexOfChar(' ');
        if (LcdFrame::widthOf(name) <= room && cut < 0)
            cut = name.length();
        if (cut < 0 || LcdFrame::widthOf(name.substring(0, cut)) > room)
            for (cut = name.length(); cut > 1 && LcdFrame::widthOf(name.substring(0, cut)) > room;)
                --cut;
        f.text(name.substring(0, cut), x, y);
        f.text(name.substring(cut).trim(), x, y + 11 - y / 10);
    }

    void playPage(LcdFrame& f, double now) const
    {
        const auto s      = looper.getState();
        const bool moving = s != State::Empty && s != State::Stopped;
        const int sec     = s == State::Empty ? 0 : static_cast<int>(looper.getLoopSeconds());
        const auto time   = juce::String(sec / 60) + ":" + juce::String(sec % 60).paddedLeft('0', 2);
        const auto number = two(shownMemory), name = memories.getName(shownMemory);
        if (view == 0 || pendingSwitch)
        {
            if (!moving || pendingSwitch)
            {
                f.big(number, 1, 5);
                nameInTwoLines(f, name, 41);
                return;
            }
            f.big(number, 1, 1);
            f.text(stateText(), 41, 2);
            f.text(time, 41, 13);
            if (looper.isRhythmPlaying())
                beatDots(f, 66, 16, 3);
            positionBar(f, 25, 7, now);
        }
        else if (view == 1)
        {
            f.text(number, 0, 0);
            f.textRight(time, LcdFrame::kWidth, 0);
            f.textCentred(stateText(), 12);
            positionBar(f, 25, 7, now);
        }
        else if (view == 2)
        {
            f.text(number, 0, 0);
            f.textRight(time, LcdFrame::kWidth, 0);
            positionBar(f, 11, 20, now);
        }
        else if (view == 3)
        {
            f.text(number, 0, 0);
            f.textRight(stateText(), LcdFrame::kWidth, 0);
            f.textCentred(name, 12);
            positionBar(f, 25, 7, now);
        }
        else
        {
            f.text(number, 0, 0);
            f.textRight(valueText("rc5_tempo"), LcdFrame::kWidth, 0);
            beatDots(f, 0, 10, 13);
            positionBar(f, 25, 7, now);
        }
    }

    static void title(LcdFrame& f, const juce::String& left, const juce::String& right = {})
    {
        f.text(left, 2, 1);
        f.textRight(right, LcdFrame::kWidth - 1, 1);
        f.invert(0, 0, LcdFrame::kWidth, 9);
    }
    void question(LcdFrame& f, const juce::String& top, const juce::String& text) const
    {
        title(f, top);
        f.textCentred(text, 11);
        const auto no = juce::String::fromUTF8("Não");
        f.text(no, 18, 22);
        f.text("Sim", 62, 22);
        yes ? f.invert(58, 21, 24, 10) : f.invert(14, 21, 24, 10);
    }

    [[nodiscard]] LooperScreen compose(bool on, double now) const
    {
        LooperScreen s;
        auto& f       = s.lcd;
        const auto st = looper.getState();
        switch (page)
        {
            case Page::Play:
                if (now < levelUntil)
                {
                    title(f, juce::String::fromUTF8("Nível do loop"));
                    f.big(valueText("rc5_level"), 26, 11);
                }
                else
                    playPage(f, now);
                break;
            case Page::TempoPage:
                title(f, "Tempo", "BPM");
                f.big(juce::String(juce::roundToInt(value("rc5_tempo"))), 24, 11);
                break;
            case Page::Menu:
            {
                const auto& item = currentItem();
                title(f, section == Section::Loop ? "Loop" : section == Section::Rhythm ? "Ritmo" : "Ajustes",
                      juce::String(entry + 1) + "/" + juce::String(static_cast<int>(itemsOf(section).size())));
                f.text(juce::String::fromUTF8(item.label), 2, 11);
                const auto shown = item.id != nullptr ? valueText(item.id)
                                 : item.action == ViewMode ? juce::String::fromUTF8(kViews[view])
                                 : item.action == Contrast ? juce::String(contrast)
                                 : item.action == Rename ? memories.getName(memories.getCurrent()) : juce::String("Aperte o knob");
                const int w = std::min(LcdFrame::widthOf(shown), LcdFrame::kWidth - 4);
                f.text(shown, LcdFrame::kWidth - 2 - w, 22);
                if (editing)
                    f.invert(LcdFrame::kWidth - 4 - w, 21, w + 4, 10);
                break;
            }
            case Page::Write:
                title(f, "Salvar em", memories.hasPhrase(target) ? "em uso" : "livre");
                f.big(two(target), 1, 11);
                nameInTwoLines(f, memories.getName(target), 41, 12);
                break;
            case Page::Erase:   question(f, juce::String::fromUTF8("Memória ") + two(memories.getCurrent()), "Apagar tudo?"); break;
            case Page::Confirm: question(f, juce::String::fromUTF8("Loop não salvo"), "Ir para a " + two(shownMemory) + "?"); break;
            case Page::Name:
                title(f, "Nome", juce::String(cursor + 1) + "/12");
                for (int i = 0; i < Presets::LoopMemories::kNameLength; ++i)
                {
                    f.text(juce::String::charToString(nameLetter(i)), 1 + i * 8, 14);
                    if (i == cursor)
                        f.fill(1 + i * 8, 24, 6, 2);
                }
                break;
        }
        if (now < messageUntil)
        {
            f = {};
            f.frame(0, 0, LcdFrame::kWidth, LcdFrame::kHeight);
            f.textCentred(message, 12);
        }

        // Backlight: blue with nothing recorded, white with a phrase waiting, and the colour of the work being done.
        const bool stopped = st == State::Stopped;
        s.light            = st == State::Recording || st == State::Closing || st == State::Standby ? juce::Colour(0xffff4438)
                           : st == State::CountIn ? juce::Colour(std::fmod(now, 500.0) < 250.0 ? 0xffff4438 : 0xff7a2a26)
                           : st == State::Playing ? juce::Colour(0xff35e06a)
                           : st == State::Overdubbing ? juce::Colour(0xffffc62e) : stopped ? juce::Colour(0xffc9d6ea) : juce::Colour(0xff3f74ff);
        if (!on)
            s.light = juce::Colour(0xff3a4250);
        s.contrast = 0.3f + 0.07f * static_cast<float>(contrast);

        const int mode   = juce::roundToInt(value("rc5_rhythm"));
        const bool blink = std::fmod(now, 600.0) < 300.0;
        const int beat   = looper.getBeat();
        s.glow[Tempo]    = on && beat >= 0 && beat % 2 == 0;
        s.glow[OnOff]    = on && (mode == 1 || (mode == 2 && (looper.isRhythmPlaying() || blink)));
        s.button[OnOff]  = s.glow[OnOff] ? kLooperRed : kLooperGrey;
        s.glow[Setup]    = page == Page::Menu && section == Section::Setup;
        const bool taken = st != State::Empty || memories.hasPhrase(memories.getCurrent());
        s.button[Memory] = taken ? kLooperGreen : kLooperGrey;
        s.glow[Memory]   = on && taken;
        return s;
    }

    static constexpr const char* kLetters = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyzáàâãéêíóôõúç0123456789-+.,/#&!?";

    APVTS& apvts;
    DSP::BossRC5& looper;
    Presets::LoopMemories& memories;
    Encoder knob;
    std::array<RoundButton, 4> buttons;
    HotArea write, display;

    Page page       = Page::Play;
    Section section = Section::Loop;
    int entry = 0, view = 0, contrast = 10, target = 0, cursor = 0, shownMemory = 0, taps = 0;
    bool editing = false, yes = false, knobIsLevel = false, pendingSwitch = false, heldDone = false, lastPhraseUndone = false;
    double switchAt = 0.0, pageUntil = 0.0, levelUntil = 0.0, messageUntil = 0.0, onOffDown = 0.0, firstTap = 0.0, lastTap = -1.0e9;
    juce::String message, draft;
};

} // namespace BossBD2Sim::UI
