#pragma once

#include "Ex4UI.h"

#include <algorithm>
#include <functional>
#include <utility>

namespace BossBD2Sim::UI
{

/** Recommended settings for the GEAR SUITE page. Knobs an effect does not have are left at their default. */
struct Ex4Suggestion
{
    FxGroup group;
    FxEngine engine; // Count = any of the group
    const char* name;
    const char* knobs;
};
inline constexpr auto kEx4Suggestions = std::to_array<Ex4Suggestion>({
    { FxGroup::Dynamics, FxEngine::SlowGear, "Violino", "SENSIB.=.6;SUBIDA=.55" },
    { FxGroup::Dynamics, FxEngine::SlowGear, "Entrada curta", "SENSIB.=.5;SUBIDA=.2" },
    { FxGroup::Dynamics, FxEngine::SlowGear, "Pad lento", "SENSIB.=.7;SUBIDA=.8;VOLUME=.55" },
    { FxGroup::Dynamics, FxEngine::Count, "Funk limpo", "SUSTENT.=.55;COMPRES.=.55;LIMIAR=.55;ATAQUE=.6;TAXA=.5" },
    { FxGroup::Dynamics, FxEngine::Count, "Solo com sustain", "SUSTENT.=.75;COMPRES.=.75;LIMIAR=.7;ATAQUE=.4;TAXA=.7" },
    { FxGroup::Dynamics, FxEngine::Count, "Só segurar picos", "SUSTENT.=.25;COMPRES.=.25;LIMIAR=.3;ATAQUE=.3;TAXA=.35;SOLTURA=.4" },
    { FxGroup::Dynamics, FxEngine::Count, "Slap", "SUSTENT.=.5;COMPRES.=.5;LIMIAR=.5;ATAQUE=.25;TAXA=.65;SOLTURA=.35" },
    { FxGroup::Pitch, FxEngine::Pitch, "Oitava acima", "VOZ 1=.75;VOLUME 1=.5" },
    { FxGroup::Pitch, FxEngine::Pitch, "Oitava abaixo", "VOZ 1=.25;VOLUME 1=.55" },
    { FxGroup::Pitch, FxEngine::Pitch, "Quinta acima", "VOZ 1=.6458333;VOLUME 1=.5" },
    { FxGroup::Pitch, FxEngine::Pitch, "Órgão de 12 cordas", "VOZ 1=.75;VOLUME 1=.45;VOZ 2=.25;VOLUME 2=.35" },
    { FxGroup::Pitch, FxEngine::Pitch, "Desafinado leve", "VOZ 1=.5;FINO=.62;VOLUME 1=.55" },
    { FxGroup::Pitch, FxEngine::Harmonist, "Terça acima", "VOZ 1=.5714286" },
    { FxGroup::Pitch, FxEngine::Harmonist, "Quinta acima", "VOZ 1=.6428571" },
    { FxGroup::Pitch, FxEngine::Harmonist, "Terça e quinta", "VOZ 1=.5714286;VOZ 2=.6428571;VOLUME 2=.5" },
    { FxGroup::Pitch, FxEngine::Harmonist, "Sexta abaixo", "VOZ 1=.3214286" },
    { FxGroup::Pitch, FxEngine::Bend, "Mergulho", "ALCANCE=#1;SUBIDA=.6;CALCANHAR=.5;PONTA=.25" },
    { FxGroup::Pitch, FxEngine::Bend, "Grito agudo", "ALCANCE=#4;SUBIDA=.3;CALCANHAR=.5;PONTA=1" },
    { FxGroup::Pitch, FxEngine::Count, "Baixo cheio", "OITAVA 1=.75;OITAVA 2=.35;DIRETO=.6" },
    { FxGroup::Pitch, FxEngine::Count, "Só engrossar", "OITAVA 1=.4;OITAVA 2=0;DIRETO=.7" },
    { FxGroup::Acoustic, FxEngine::Count, "Encorpado", "CORPO=.75;GRAVES=.58;PROFUND.=.7;RESSON.=.6" },
    { FxGroup::Acoustic, FxEngine::Count, "Brilhante", "BRILHO=.75;AGUDOS=.65;TOM=.7;CORPO=.4" },
    { FxGroup::Acoustic, FxEngine::Count, "Suave", "CORPO=.4;PROFUND.=.35;RESSON.=.3;TOM=.4;DIRETO=.3" },
    { FxGroup::Drive, FxEngine::Count, "Quase limpo", "DRIVE=.2;DISTORÇÃO=.2;GANHO=.25;VOLUME=.58" },
    { FxGroup::Drive, FxEngine::Count, "Base", "DRIVE=.45;DISTORÇÃO=.45;GANHO=.45;TOM=.5" },
    { FxGroup::Drive, FxEngine::Count, "Solo", "DRIVE=.7;DISTORÇÃO=.7;GANHO=.7;TOM=.6;VOLUME=.55" },
    { FxGroup::Drive, FxEngine::Count, "Tudo no máximo", "DRIVE=1;DISTORÇÃO=1;GANHO=1;TOM=.5" },
    { FxGroup::Drive, FxEngine::Count, "Baixo com peso", "DRIVE=.5;DISTORÇÃO=.45;GRAVES=.65;DIRETO=.4" },
    { FxGroup::EqFilter, FxEngine::GraphicEq, "Médios cavados", "125 Hz=.6;500 Hz=.38;1 kHz=.38;4 kHz=.6" },
    { FxGroup::EqFilter, FxEngine::GraphicEq, "Solo na frente", "500 Hz=.55;1 kHz=.62;2 kHz=.62;VOLUME=.56" },
    { FxGroup::EqFilter, FxEngine::GraphicEq, "Rádio antigo", "31,5 Hz=0;63 Hz=.05;125 Hz=.2;1 kHz=.65;8 kHz=.15;16 kHz=0" },
    { FxGroup::EqFilter, FxEngine::GraphicEq, "Violão ao vivo", "125 Hz=.42;250 Hz=.4;4 kHz=.56;8 kHz=.6" },
    { FxGroup::EqFilter, FxEngine::Count, "Mais graves", "GRAVES=.65;AGUDOS=.48" },
    { FxGroup::EqFilter, FxEngine::Count, "Mais brilho", "AGUDOS=.65" },
    { FxGroup::EqFilter, FxEngine::Count, "Solo na frente", "MÉDIOS=.65;MÉD. 1=.62;VOLUME=.55" },
    { FxGroup::EqFilter, FxEngine::Count, "Funk rápido", "SENSIB.=.65;RESSON.=.6;SOLTURA=.25" },
    { FxGroup::EqFilter, FxEngine::Count, "Varredura lenta", "VELOC.=.2;PROFUND.=.8;SOLTURA=.7" },
    { FxGroup::EqFilter, FxEngine::Count, "Meio parado", "POSIÇÃO=.4;VOLUME=.5" },
    { FxGroup::Modulation, FxEngine::Slicer, "Colcheias", "PADRÃO=#0;ANDAMENTO=#1" },
    { FxGroup::Modulation, FxEngine::Slicer, "Sincopado", "PADRÃO=#5;ANDAMENTO=#1;DURAÇÃO=.6" },
    { FxGroup::Modulation, FxEngine::Slicer, "Picotado", "PADRÃO=#8;ANDAMENTO=#1;DURAÇÃO=.25" },
    { FxGroup::Modulation, FxEngine::Count, "Lento e largo", "VELOC.=.2;PROFUND.=.65" },
    { FxGroup::Modulation, FxEngine::Count, "Clássico", "VELOC.=.4;PROFUND.=.5;RESSON.=.4" },
    { FxGroup::Modulation, FxEngine::Count, "Rápido", "VELOC.=.7;PROFUND.=.5;GIRO=#1" },
    { FxGroup::Modulation, FxEngine::Count, "Jato", "VELOC.=.12;PROFUND.=.9;RESSON.=.8" },
    { FxGroup::Modulation, FxEngine::Count, "No tempo (1/8)", "NOTA=#7;PROFUND.=.7" },
    { FxGroup::Time, FxEngine::RV6, "Sala pequena", "MODO=#0;TEMPO=.25;VOLUME=.35" },
    { FxGroup::Time, FxEngine::RV6, "Mola de amp", "MODO=#3;TEMPO=.45;VOLUME=.45" },
    { FxGroup::Time, FxEngine::RV6, "Catedral", "MODO=#1;TEMPO=.9;VOLUME=.6" },
    { FxGroup::Time, FxEngine::RV6, "Shimmer", "MODO=#4;TEMPO=.75;VOLUME=.6" },
    { FxGroup::Time, FxEngine::StudioVerb, "Quarto", "TIPO=#0;TEMPO=.25" },
    { FxGroup::Time, FxEngine::StudioVerb, "Teatro", "TIPO=#3;TEMPO=.7;VOLUME=.5" },
    { FxGroup::Time, FxEngine::Count, "Slapback", "TEMPO=.33;REPETIÇÕES=.12;VOLUME=.5;ECO=.5" },
    { FxGroup::Time, FxEngine::Count, "Solo", "TEMPO=.65;REPETIÇÕES=.35;VOLUME=.4;ECO=.4" },
    { FxGroup::Time, FxEngine::Count, "Colcheia pontuada", "NOTA=#5;REPETIÇÕES=.4;VOLUME=.55;ECO=.55" },
    { FxGroup::Time, FxEngine::Count, "Ambiente longo", "TEMPO=.75;REPETIÇÕES=.65;VOLUME=.5;ECO=.5" },
});

/** The pages of the display and everything the knobs and buttons do on them. */
class Ex4Controller
{
public:
    using APVTS = juce::AudioProcessorValueTreeState;
    using C     = Ex4Canvas;
    Ex4Controller(APVTS& s, Presets::Ex4Memories& m) : model(s), memories(m)
    {
        sort       = static_cast<int>(m.getOption("ordem"));
        lightsMode = static_cast<int>(m.getOption("luzes"));
    }

    /** Asks for a name with the computer's keyboard: (current, what to do with the answer). */
    std::function<void(const juce::String&, std::function<void(const juce::String&)>)> onAskName;

    [[nodiscard]] const Ex4Look& getLook() const noexcept { return look; }
    [[nodiscard]] const Ex4Model& getModel() const noexcept { return model; }
    [[nodiscard]] bool isOn() const { return model.value("ex4_bypass") < 0.5f; }

    /** Draws the display again; true when something changed. */
    bool refresh()
    {
        Ex4Look now;
        C c;
        c.fill({ 0.0f, 0.0f, 320.0f, 240.0f }, C::kPaper);
        shownBars = {};
        compose(c);
        if (juce::Time::getMillisecondCounterHiRes() < flashUntil)
            c.banner(flashText);
        now.on   = isOn();
        now.lcd  = std::move(c.shapes);
        hits     = std::move(c.hits);
        const bool manual = model.choice("ex4_fsw_mode", 1) == 1;
        const int fn      = model.choice("ex4_fsw_function", 3);
        for (int b = 0; b < kNumFxBlocks; ++b)
            now.fx[static_cast<std::size_t>(b)] = now.on && model.isOn(b) ? light(b) : 0u;
        const auto sky = lightsMode == 0 ? 0xff3f7dffu : kLights[static_cast<std::size_t>(lightsMode)];
        if (now.on && manual)
            now.arc = { 0u, 0u, now.fx[0], now.fx[1] };
        else if (now.on)
            now.arc = fn == 1 ? std::array { now.fx[0], now.fx[1], 0u, 0u } : fn == 2 ? std::array { now.fx[2], now.fx[3], 0u, 0u } : std::array { sky, sky, 0u, 0u };
        for (std::size_t k = 0; k < 3; ++k)
        {
            now.knobName[k]  = shownBars[k].name;
            now.knobValue[k] = shownBars[k].value;
        }
        if (now == look)
            return false;
        look = std::move(now);
        return true;
    }

    // ------------------------------------------------------------------ knobs and buttons
    void turnSelect(int by)
    {
        if (refused())
            return;
        switch (page)
        {
            case Page::Main:  cursor = juce::jlimit(0, 4, cursor + sign(by)); bank = 0; break;
            case Page::Chain: moveInChain(sign(by)); break;
            case Page::Cells: cell = juce::jlimit(0, std::max(0, static_cast<int>(cells.size()) - 1), cell + by); break;
            case Page::Write: letter = juce::jlimit(0, kName - 1, letter + sign(by)); break;
            default:          moveRow(by); break;
        }
    }
    void pressSelect()
    {
        if (refused())
            return;
        if (page == Page::Main)
            cursor > 0 ? openBlockCells(cursor - 1) : openMemories();
        else if (page == Page::Chain)
            grab();
        else
            pressValue();
    }
    void turnValue(int by)
    {
        if (refused())
            return;
        switch (page)
        {
            case Page::Main:
                if (cursor == 0)
                    memories.select(wrap(memories.getCurrent() + by, Presets::Ex4Memories::kNumMemories));
                else
                    stepType(cursor - 1, sign(by));
                break;
            case Page::Chain:
                if (chainAt < 4)
                    stepType(model.places()[static_cast<std::size_t>(chainAt)].block, sign(by));
                break;
            case Page::Cells: turnCell(cell, by); break;
            case Page::Write: turnLetter(by); break;
            default:          moveRow(by); break;
        }
    }
    void pressValue()
    {
        if (refused())
            return;
        switch (page)
        {
            case Page::Main: cursor > 0 ? openTypes(cursor - 1) : openMemories(); break;
            case Page::Types:
                if (!types.empty())
                    model.setType(block, types[static_cast<std::size_t>(row)]);
                model.set(ex4Param(block, "on"), 1.0f);
                home();
                break;
            case Page::Memories: memories.select(row); home(); break;
            case Page::Structure:
                model.setStructure(static_cast<Ex4Wiring>(row));
                page = Page::Chain;
                break;
            case Page::Chain: chainAt == 4 ? openStructure() : grab(); break;
            case Page::Gear:  home(); break;
            case Page::Menu:  runMenu(row); break;
            case Page::Cells: goBack(); break;
            case Page::Write: save(); break;
            case Page::Confirm: break; // only the soft buttons answer
        }
    }
    /** The three knobs under the display. */
    void turnKnob(int k, int by)
    {
        if (refused())
            return;
        switch (page)
        {
            case Page::Main:
            case Page::Chain:
                if (const auto& bar = shownBars[static_cast<std::size_t>(k)]; bar.id.isNotEmpty())
                    model.turn(bar.id, by);
                break;
            case Page::Cells: turnCell(cell / 3 * 3 + k, by); break;
            case Page::Write:
                if (k == 0)
                    target = juce::jlimit(0, Presets::Ex4Memories::kNumUser - 1, target + by);
                else if (k == 1)
                    letter = juce::jlimit(0, kName - 1, letter + sign(by));
                else
                    turnLetter(by);
                break;
            default: moveRow(by); break;
        }
    }
    void pressKnob(int k)
    {
        if (refused())
            return;
        switch (page)
        {
            case Page::Main:
                if (k == 1)
                    openChain();
                else
                    bank = juce::jlimit(0, banks(mainCells()) - 1, bank + (k == 0 ? -1 : 1));
                break;
            case Page::Types:
                if (k == 0)
                {
                    sort = (sort + 1) % 4;
                    memories.setOption("ordem", static_cast<float>(sort));
                    fillTypes(types.empty() ? model.typeIndex(block) : types[static_cast<std::size_t>(row)]);
                }
                else if (k == 1 && !types.empty())
                {
                    memories.toggleFavourite(types[static_cast<std::size_t>(row)]);
                    fillTypes(types[static_cast<std::size_t>(row)]);
                }
                else if (k == 2)
                    pressValue();
                break;
            case Page::Memories: k == 0 ? home() : k == 1 ? moveRow(row < 128 ? 128 : -128) : pressValue(); break;
            case Page::Chain:
                if (k == 0)
                    home();
                else if (k == 1)
                    openStructure();
                else
                    grab();
                break;
            case Page::Structure: k == 0 ? openChain() : pressValue(); break;
            case Page::Gear:
                if (k == 0)
                {
                    model.setKnobs(block, before);
                    home();
                }
                else if (k == 1)
                    storeOrErase();
                else
                    home();
                break;
            case Page::Menu:    k == 0 ? home() : pressValue(); break;
            case Page::Cells:
                if (k == 1)
                    goBack();
                else
                    cell = juce::jlimit(0, static_cast<int>(cells.size()) - 1, cell + (k == 0 ? -3 : 3));
                break;
            case Page::Write:
                if (k == 0)
                    home();
                else if (k == 1 && onAskName)
                    onAskName(draft.trim(), [this](const juce::String& t) { draft = t.substring(0, kName).paddedRight(' ', kName); });
                else if (k == 2)
                    save();
                break;
            case Page::Confirm: answer(k == 2); break;
        }
    }
    void pressGear()
    {
        if (refused())
            return;
        if (page == Page::Gear)
            home();
        else
            openGear(page == Page::Cells && cellsBlock >= 0 ? cellsBlock : cursor > 0 ? cursor - 1 : 0);
    }
    void holdGear()
    {
        locked = !locked;
        flash(locked ? "Controles travados" : "Controles livres");
    }
    void pressMenu()
    {
        if (refused())
            return;
        if (page == Page::Main)
        {
            page = Page::Menu;
            row  = 0;
        }
        else
            goBack();
    }
    void holdMenu()
    {
        if (!refused())
            openWrite();
    }
    void pressFx(int b)
    {
        if (!refused())
            model.toggle(b);
    }
    void holdFx(int b)
    {
        if (!refused())
            openBlockCells(b);
    }
    /** The two footswitches: 0 is the left one. They work with the panel locked, as on the original. */
    void foot(int side)
    {
        if (!isOn())
        {
            model.set("ex4_bypass", 0.0f);
            return;
        }
        const int fn = model.choice("ex4_fsw_function", 3);
        if (model.choice("ex4_fsw_mode", 1) == 1)
            model.toggle(side);
        else if (fn == 1 || fn == 2)
            model.toggle(side + (fn == 2 ? 2 : 0));
        else if (fn == 3 && side == 0)
            model.set("ex4_bypass", 1.0f);
        else
            memories.select(wrap(memories.getCurrent() + (side == 0 ? -1 : 1), Presets::Ex4Memories::kNumMemories));
    }
    void toggleManual()
    {
        const bool manual = model.choice("ex4_fsw_mode", 1) == 0;
        model.set("ex4_fsw_mode", manual ? 1.0f : 0.0f);
        flash(manual ? juce::String("Modo MANUAL") : juce::String::fromUTF8("Modo MEMÓRIA"));
    }
    void togglePower() { model.set("ex4_bypass", isOn() ? 1.0f : 0.0f); }

    /** How far the mouse travels for one step of a knob: selectors need a longer way. */
    [[nodiscard]] float pixelsPerStep(int k) const
    {
        if (page == Page::Cells)
        {
            const auto i = static_cast<std::size_t>(cell / 3 * 3 + k);
            return i < cells.size() && model.positions(cells[i].id) > 0 ? 9.0f : 2.0f;
        }
        if (page == Page::Main || page == Page::Chain)
            return shownBars[static_cast<std::size_t>(k)].positions > 0 ? 9.0f : 2.0f;
        return 8.0f;
    }

    // ------------------------------------------------------------------ mouse on the display
    [[nodiscard]] const C::Hit* hitAt(juce::Point<float> p) const
    {
        for (auto it = hits.rbegin(); it != hits.rend(); ++it)
            if (it->r.contains(p))
                return &*it;
        return nullptr;
    }
    void click(juce::Point<float> p)
    {
        const auto* found = hitAt(p);
        if (found == nullptr || refused())
            return;
        const auto h = *found;
        switch (h.what)
        {
            case C::Do::Target:
                if (h.arg == 10)
                    openTypes(cursor - 1);
                else if (h.arg == cursor)
                    pressValue();
                else
                {
                    cursor = h.arg;
                    bank   = 0;
                }
                break;
            case C::Do::Soft: pressKnob(h.arg); break;
            case C::Do::Row:
                if (page == Page::Cells)
                    cell = h.arg;
                else
                {
                    const bool again = row == h.arg;
                    moveRow(h.arg - row);
                    if (again || page == Page::Menu)
                        pressValue();
                }
                break;
            case C::Do::Place:
                if (h.arg == chainAt)
                    pressValue();
                else
                {
                    held    = false;
                    chainAt = h.arg;
                }
                break;
            case C::Do::Param:   break;
        }
    }
    /** The setting under the mouse, for drags, the wheel and double clicks. */
    [[nodiscard]] juce::String paramAt(juce::Point<float> p) const
    {
        const auto* h = locked ? nullptr : hitAt(p);
        return h != nullptr ? h->id : juce::String();
    }
    Ex4Model& getModel() noexcept { return model; }
    [[nodiscard]] bool isLocked() const noexcept { return locked; }
    void selectParam(const juce::String& id)
    {
        if (page == Page::Cells)
            for (std::size_t i = 0; i < cells.size(); ++i)
                if (cells[i].id == id)
                    cell = static_cast<int>(i);
    }
    void wheel(juce::Point<float> p, int by)
    {
        if (refused())
            return;
        if (const auto id = paramAt(p); id.isNotEmpty())
        {
            selectParam(id);
            model.turn(id, by);
        }
        else if (page == Page::Main)
        {
            if (const auto* h = hitAt(p); h != nullptr && h->what == C::Do::Target)
            {
                if (h->arg <= 4 && h->arg != cursor)
                {
                    cursor = h->arg;
                    bank   = 0;
                }
                turnValue(by);
            }
        }
        else
            turnSelect(-by);
    }

    /** What the pedal says about itself in one line. */
    [[nodiscard]] juce::String readout() const
    {
        juce::StringArray parts { Presets::Ex4Memories::getNumber(memories.getCurrent()) + " " + memories.getName(memories.getCurrent()) };
        for (const auto& p : model.places())
            if (model.isOn(p.block))
                parts.add(juce::String::fromUTF8(model.type(p.block).name));
        return parts.joinIntoString("  |  ");
    }

private:
    enum class Page { Main, Types, Memories, Chain, Structure, Gear, Menu, Cells, Write, Confirm };
    static constexpr int kName = Presets::Ex4Memories::kNameLength;
    static constexpr std::array<juce::uint32, 9> kLights { 0u, 0xffff3b30u, 0xff2f6bffu, 0xff74c8ffu, 0xff25d5d0u, 0xff4fe04au, 0xfff7d51du, 0xfff24fe8u, 0xffffffffu };
    static constexpr const char* kLightNames[9] = { "Todas as cores", "Vermelho", "Azul", "Azul claro", "Turquesa", "Verde", "Amarelo", "Magenta", "Branco" };
    static constexpr const char* kLetters = " ABCDEFGHIJKLMNOPQRSTUVWXYZÁÂÃÇÉÊÍÓÔÕÚabcdefghijklmnopqrstuvwxyzáâãçéêíóôõú0123456789-+&'.,/#()[]!?";

    struct Cell
    {
        juce::String name, id;
    };

    static int wrap(int v, int n) noexcept { return ((v % n) + n) % n; }
    static int sign(int v) noexcept { return v > 0 ? 1 : v < 0 ? -1 : 0; }
    static juce::String utf8(const char* t) { return juce::String::fromUTF8(t); }
    [[nodiscard]] juce::uint32 light(int b) const
    {
        if (lightsMode > 0)
            return kLights[static_cast<std::size_t>(lightsMode)];
        const auto c = ex4Badge(model.typeIndex(b)).colour;
        return c == 0xfff4f6f8u ? 0xff6fa8ffu : c == 0xff2f80ffu ? 0xff2f55ffu : c; // white and blue rubber, as in the photographs
    }

    bool refused()
    {
        if (locked)
            flash("Controles travados");
        return locked;
    }
    void flash(const juce::String& t)
    {
        flashText  = t;
        flashUntil = juce::Time::getMillisecondCounterHiRes() + 1100.0;
    }

    void home()
    {
        page = Page::Main;
        held = false;
    }
    void goBack()
    {
        if (page == Page::Cells && fromMenu)
            page = Page::Menu;
        else if (page == Page::Structure)
            page = Page::Chain;
        else if (page == Page::Gear)
        {
            model.setKnobs(block, before);
            home();
        }
        else
            home();
    }
    void openTypes(int b)
    {
        block = b;
        page  = Page::Types;
        fillTypes(model.typeIndex(b));
    }
    /** The list of effects: as in the manual, by name, for bass first, or only the favourites. */
    void fillTypes(int stayOn)
    {
        types.clear();
        for (int g = 0; g < static_cast<int>(FxGroup::Count); ++g)
            for (int t = 0; t < kNumFxTypes; ++t)
                if (static_cast<int>(kFxTypes[static_cast<std::size_t>(t)].group) == g && (sort != 3 || memories.isFavourite(t)))
                    types.push_back(t);
        auto name = [](int t) { return utf8(kFxTypes[static_cast<std::size_t>(t)].name); };
        if (sort == 1)
            std::stable_sort(types.begin(), types.end(), [&](int a, int b) { return name(a).compareNatural(name(b)) < 0; });
        if (sort == 2)
            std::stable_partition(types.begin(), types.end(), [](int t) { return juce::String(kFxTypes[static_cast<std::size_t>(t)].host).contains("Bass"); });
        const auto at = std::find(types.begin(), types.end(), stayOn);
        row           = at != types.end() ? static_cast<int>(at - types.begin()) : 0;
    }
    void stepType(int b, int by)
    {
        fillTypes(model.typeIndex(b));
        if (!types.empty())
            model.setType(b, types[static_cast<std::size_t>(wrap(row + by, static_cast<int>(types.size())))]);
    }
    void openMemories()
    {
        page = Page::Memories;
        row  = memories.getCurrent();
    }
    void openChain()
    {
        page    = Page::Chain;
        held    = false;
        chainAt = 4;
        const auto p = model.places();
        for (int i = 0; i < 4; ++i)
            if (p[static_cast<std::size_t>(i)].block == cursor - 1)
                chainAt = i;
    }
    void openStructure()
    {
        page = Page::Structure;
        held = false;
        row  = static_cast<int>(model.structure());
    }
    void openBlockCells(int b)
    {
        cells.clear();
        cell       = 0;
        cellsBlock = b;
        fromMenu   = false;
        page       = Page::Cells;
        cellTitle  = {};
    }
    void openCells(const juce::String& title, std::vector<Cell> list)
    {
        cells      = std::move(list);
        cell       = 0;
        cellsBlock = -1;
        fromMenu   = true;
        page       = Page::Cells;
        cellTitle  = title;
    }
    [[nodiscard]] std::vector<Cell> blockCells(int b) const
    {
        std::vector<Cell> out;
        for (int k = 0; k < kFxKnobs; ++k)
            if (const auto* l = model.knob(b, k).label)
                out.push_back({ utf8(l), ex4Knob(b, k) });
        return out;
    }
    [[nodiscard]] std::vector<Cell> mainCells() const
    {
        if (cursor > 0)
            return blockCells(cursor - 1);
        return { { utf8("NÍVEL SAÍDA"), "ex4_level" }, { "BPM", "ex4_bpm" }, { "MODO PEDAIS", "ex4_fsw_mode" },
                 { utf8("NÍVEL MEM."), "ex4_mem_level" }, { "TOM", "ex4_key" }, { utf8("PEDAIS \xe2\x96\xbc/\xe2\x96\xb2"), "ex4_fsw_function" } };
    }
    [[nodiscard]] std::vector<Cell> chainCells() const
    {
        if (chainAt < 4)
            return blockCells(model.places()[static_cast<std::size_t>(chainAt)].block);
        if (model.structure() == Ex4Wiring::Serial1)
            return { { utf8("NÍVEL MEM."), "ex4_mem_level" }, { "BPM", "ex4_bpm" }, { "TOM", "ex4_key" } };
        return { { utf8("NÍVEL A"), "ex4_a_level" }, { utf8("EQUILÍBRIO"), "ex4_balance" }, { utf8("NÍVEL B"), "ex4_b_level" } };
    }
    static int banks(const std::vector<Cell>& c) { return std::max(1, (static_cast<int>(c.size()) + 2) / 3); }

    void turnCell(int i, int by)
    {
        if (i < 0 || i >= static_cast<int>(cells.size()))
            return;
        cell = i;
        if (cells[static_cast<std::size_t>(i)].id == "luzes")
        {
            lightsMode = wrap(lightsMode + sign(by), static_cast<int>(kLights.size()));
            memories.setOption("luzes", static_cast<float>(lightsMode));
        }
        else
            model.turn(cells[static_cast<std::size_t>(i)].id, by);
    }
    [[nodiscard]] C::Bar barOf(const Cell& c) const
    {
        if (c.id == "luzes")
            return { c.name, utf8(kLightNames[lightsMode]), c.id, static_cast<float>(lightsMode) / 8.0f, 9 };
        return { c.name, model.valueText(c.id, model.value(c.id)), c.id, model.normalised(c.id), model.positions(c.id) };
    }

    int rows() const
    {
        switch (page)
        {
            case Page::Types:     return static_cast<int>(types.size());
            case Page::Memories:  return Presets::Ex4Memories::kNumMemories;
            case Page::Structure: return 5;
            case Page::Gear:      return static_cast<int>(gear.size());
            case Page::Menu:      return static_cast<int>(std::size(kMenu));
            default:              return 0;
        }
    }
    void moveRow(int by)
    {
        const int n = rows();
        if (n == 0)
            return;
        row = juce::jlimit(0, n - 1, row + by);
        if (page == Page::Gear)
            model.setKnobs(block, gear[static_cast<std::size_t>(row)].knobs); // heard at once
    }

    // ------------------------------------------------------------------ chain
    void grab()
    {
        if (chainAt == 4)
            openStructure();
        else
            held = !held;
    }
    void moveInChain(int by)
    {
        if (!held)
        {
            chainAt = juce::jlimit(0, 4, chainAt + by);
            return;
        }
        auto p        = model.places();
        const auto w  = model.structure();
        const auto i  = static_cast<std::size_t>(chainAt);
        const int to  = chainAt + by;
        if (to >= 0 && to < 4 && p[static_cast<std::size_t>(to)].lane == p[i].lane)
        {
            std::swap(p[i], p[static_cast<std::size_t>(to)]);
            chainAt = to;
        }
        else if (w != Ex4Wiring::Serial1)
        {
            // At the end of a lane the block goes on to the next one, first or last in it.
            const int lane = static_cast<int>(p[i].lane) + by;
            if (lane < 0 || lane > 3 || ex4LaneFor(w, static_cast<Ex4Lane>(lane)) != static_cast<Ex4Lane>(lane))
                return;
            p[i].lane = static_cast<Ex4Lane>(lane);
        }
        model.setPlaces(p);
    }

    // ------------------------------------------------------------------ GEAR SUITE
    struct Gear
    {
        juce::String number, name;
        std::array<float, kFxKnobs> knobs {};
    };
    void openGear(int b)
    {
        block  = b;
        before = model.getKnobs(b);
        page   = Page::Gear;
        row    = 0;
        fillGear();
    }
    void fillGear()
    {
        const int t      = model.typeIndex(block);
        const auto& type = kFxTypes[static_cast<std::size_t>(t)];
        std::array<float, kFxKnobs> def {};
        for (std::size_t k = 0; k < def.size(); ++k)
            def[k] = type.knobs[k].label != nullptr ? type.knobs[k].def : 0.5f;
        gear = { { "", "Como estava", before }, { "P01", utf8("Padrão"), def } };
        const bool own = std::any_of(kEx4Suggestions.begin(), kEx4Suggestions.end(), [&](const auto& s) { return s.engine == type.engine; });
        for (const auto& s : kEx4Suggestions)
        {
            if (s.group != type.group || s.engine != (own ? type.engine : FxEngine::Count))
                continue;
            Gear g { "P" + juce::String(static_cast<int>(gear.size())).paddedLeft('0', 2), utf8(s.name), def };
            int used = 0;
            for (const auto& item : juce::StringArray::fromTokens(utf8(s.knobs), ";", ""))
                if (const int k = Presets::Ex4Memories::knobCalled(type, item.upToFirstOccurrenceOf("=", false, false)); k >= 0)
                {
                    g.knobs[static_cast<std::size_t>(k)] = Presets::Ex4Memories::position(type.knobs[static_cast<std::size_t>(k)], item.fromFirstOccurrenceOf("=", false, false));
                    ++used;
                }
            if (used > 0 && std::none_of(gear.begin() + 1, gear.end(), [&](const Gear& o) { return o.knobs == g.knobs; }))
                gear.push_back(std::move(g));
        }
        numFactoryGear = static_cast<int>(gear.size());
        int n          = 0;
        for (const auto& s : memories.getSettings(t))
            gear.push_back({ "U" + juce::String(++n).paddedLeft('0', 2), s.name, s.knobs });
    }
    [[nodiscard]] juce::String gearKey() const { return row == 0 ? "GUARDAR" : row >= numFactoryGear ? "APAGAR" : ""; }
    void storeOrErase()
    {
        const int t = model.typeIndex(block);
        auto list   = memories.getSettings(t);
        if (row == 0)
        {
            auto add = [this, t](const juce::String& name)
            {
                auto now = memories.getSettings(t);
                now.push_back({ name.trim().isEmpty() ? "Ajuste " + juce::String(now.size() + 1) : name.trim().substring(0, 24), before });
                memories.setSettings(t, now);
                if (page == Page::Gear)
                    fillGear();
                flash("Ajuste guardado");
            };
            onAskName ? onAskName("Ajuste " + juce::String(list.size() + 1), add) : add({});
        }
        else if (row >= numFactoryGear)
        {
            list.erase(list.begin() + (row - numFactoryGear));
            memories.setSettings(t, list);
            fillGear();
            row = 0;
            moveRow(0);
        }
    }

    // ------------------------------------------------------------------ MENU and WRITE
    static constexpr const char* kMenu[] = { "Gravar memória", "Mixer dos caminhos A e B", "Redutor de ruído", "Pedal de volume", "Equalizador geral",
                                             "Pedais \xe2\x96\xbc e \xe2\x96\xb2", "Cor das luzes", "Travar controles", "Voltar esta memória ao original" };
    void runMenu(int i)
    {
        using V = std::vector<Cell>;
        switch (i)
        {
            case 0: openWrite(); break;
            case 1: openCells("MIXER", V { { utf8("NÍVEL A"), "ex4_a_level" }, { utf8("EQUILÍBRIO"), "ex4_balance" }, { utf8("NÍVEL B"), "ex4_b_level" }, { "ABERTURA", "ex4_spread" } }); break;
            case 2: openCells(utf8("REDUTOR DE RUÍDO"), V { { "LIGADO", "ex4_ns_on" }, { "LIMIAR", "ex4_ns_threshold" }, { "SOLTURA", "ex4_ns_release" }, { "LUGAR", "ex4_ns_place" } }); break;
            case 3: openCells("PEDAL DE VOLUME", V { { utf8("POSIÇÃO"), "ex4_fv_position" }, { "LUGAR", "ex4_fv_place" } }); break;
            case 4: openCells("EQUALIZADOR GERAL", V { { "LIGADO", "ex4_eq_on" }, { "GRAVES", "ex4_eq_low" }, { "AGUDOS", "ex4_eq_high" }, { utf8("MÉDIOS"), "ex4_eq_mid" },
                                                        { utf8("FREQ. MÉD."), "ex4_eq_mid_hz" }, { "", "" }, { "CORTE GRAVE", "ex4_eq_low_cut" }, { "CORTE AGUDO", "ex4_eq_high_cut" } }); break;
            case 5: openCells("PEDAIS", V { { "MODO", "ex4_fsw_mode" }, { utf8("NA MEMÓRIA"), "ex4_fsw_function" } }); break;
            case 6: openCells("COR DAS LUZES", V { { "COR", "luzes" } }); break;
            case 7: home(); holdGear(); break;
            default:
            {
                const int now = memories.getCurrent();
                if (Presets::Ex4Memories::isFactory(now))
                    flash(utf8("As memórias P não mudam"));
                else
                    ask(utf8("Voltar ") + Presets::Ex4Memories::getNumber(now) + " ao original?", [this, now] { memories.initialise(now); flash("Pronto"); });
                break;
            }
        }
    }
    void ask(const juce::String& text, std::function<void()> then)
    {
        question = text;
        onYes    = std::move(then);
        page     = Page::Confirm;
    }
    void answer(bool sure)
    {
        home();
        if (sure && onYes)
            onYes();
    }
    void openWrite()
    {
        target = memories.getCurrent() % Presets::Ex4Memories::kNumUser;
        draft  = memories.getName(memories.getCurrent()).paddedRight(' ', kName);
        letter = 0;
        page   = Page::Write;
    }
    void turnLetter(int by)
    {
        const auto all = utf8(kLetters);
        const int at   = std::max(0, all.indexOfChar(draft[letter]));
        draft          = draft.substring(0, letter) + juce::String::charToString(all[wrap(at + by, all.length())]) + draft.substring(letter + 1);
    }
    void save()
    {
        const bool ok = memories.write(target, draft);
        home();
        flash(ok ? "Gravado em " + Presets::Ex4Memories::getNumber(target) : juce::String("Erro ao gravar"));
    }

    // ------------------------------------------------------------------ pages
    void compose(C& c)
    {
        auto listing = [&](const juce::String& title, const juce::String& right, const std::vector<C::Row>& list, const std::array<juce::String, 3>& soft)
        {
            c.title(title, right);
            c.list(list, row);
            c.soft(soft);
        };
        switch (page)
        {
            case Page::Main:
            {
                const int now = memories.getCurrent();
                C::Main m { .number = Presets::Ex4Memories::getNumber(now), .name = memories.getName(now) };
                m.edited  = memories.isEdited();
                m.factory = Presets::Ex4Memories::isFactory(now);
                m.cursor  = cursor;
                for (int b = 0; b < kNumFxBlocks; ++b)
                {
                    m.type[static_cast<std::size_t>(b)] = model.typeIndex(b);
                    m.lit[static_cast<std::size_t>(b)]  = model.isOn(b);
                }
                const auto list = mainCells();
                const int last  = banks(list) - 1;
                bank            = std::min(bank, last);
                takeBars(list, bank);
                m.bars = shownBars;
                if (cursor > 0)
                {
                    m.colour = ex4Badge(model.typeIndex(cursor - 1)).colour;
                    m.effect = utf8(model.type(cursor - 1).name);
                }
                m.soft = { bank > 0 ? "<" : "", "CADEIA", bank < last ? ">" : "" };
                c.main(m);
                break;
            }
            case Page::Types:
            {
                std::vector<C::Row> list;
                for (const int t : types)
                    list.push_back({ utf8(kFxTypes[static_cast<std::size_t>(t)].name), memories.isFavourite(t) ? "favorito" : "", t, t == model.typeIndex(block) });
                static constexpr const char* kSorts[4] = { "ORDEM: GRUPO", "ORDEM: A a Z", "ORDEM: BAIXO", "FAVORITOS" };
                listing("EFEITO DO FX" + juce::String(block + 1), types.empty() ? juce::String() : utf8(kFxGroupNames[static_cast<std::size_t>(kFxTypes[static_cast<std::size_t>(types[static_cast<std::size_t>(row)])].group)]),
                        list, { utf8(kSorts[sort]), "FAVORITO", "ESCOLHER" });
                if (list.empty())
                    c.text("Nenhum favorito ainda.", { 20.0f, 90.0f, 280.0f, 24.0f }, 17.0f, C::kGrey);
                break;
            }
            case Page::Memories:
            {
                std::vector<C::Row> list;
                for (int i = 0; i < Presets::Ex4Memories::kNumMemories; ++i)
                    list.push_back({ Presets::Ex4Memories::getNumber(i) + "  " + memories.getName(i), {}, -1, i == memories.getCurrent() });
                listing(utf8("MEMÓRIAS"), row < 128 ? "SUAS" : utf8("DE FÁBRICA"), list, { "VOLTAR", row < 128 ? utf8("DE FÁBRICA") : juce::String("SUAS"), "ESCOLHER" });
                break;
            }
            case Page::Chain:     composeChain(c); break;
            case Page::Structure: composeStructure(c); break;
            case Page::Gear:
            {
                std::vector<C::Row> list;
                for (const auto& g : gear)
                    list.push_back({ g.number + (g.number.isNotEmpty() ? "  " : "") + g.name });
                listing(utf8("SUGESTÕES"), utf8(model.type(block).name), list, { "CANCELAR", gearKey(), "USAR" });
                break;
            }
            case Page::Menu:
            {
                std::vector<C::Row> list;
                for (const auto* t : kMenu)
                    list.push_back({ utf8(t) });
                listing("MENU", Presets::Ex4Memories::getNumber(memories.getCurrent()), list, { "VOLTAR", "", "ABRIR" });
                break;
            }
            case Page::Cells:   composeCells(c); break;
            case Page::Write:   composeWrite(c); break;
            case Page::Confirm:
                c.title(utf8("CONFIRMAR"));
                c.text(question, { 14.0f, 70.0f, 292.0f, 40.0f }, 20.0f, C::kWhite, juce::Justification::centred, 1.05f);
                c.text(utf8("O que você gravou nela será apagado."), { 14.0f, 112.0f, 292.0f, 24.0f }, 15.0f, C::kGrey);
                c.soft({ utf8("NÃO"), "", "SIM" });
                break;
        }
    }
    void takeBars(const std::vector<Cell>& list, int from)
    {
        for (int k = 0; k < 3; ++k)
            if (const auto i = static_cast<std::size_t>(from * 3 + k); i < list.size())
                shownBars[static_cast<std::size_t>(k)] = barOf(list[i]);
    }

    void composeChain(C& c)
    {
        const auto w = model.structure();
        c.title("CADEIA", utf8(kWires[static_cast<std::size_t>(w)]));
        const auto places = model.places();
        std::array<std::vector<int>, 4> lane; // which places are in each lane
        for (int i = 0; i < 4; ++i)
            lane[static_cast<std::size_t>(places[static_cast<std::size_t>(i)].lane)].push_back(i);
        const bool one   = w == Ex4Wiring::Serial1, split = w == Ex4Wiring::Parallel1 || w == Ex4Wiring::Parallel2, mixer = w == Ex4Wiring::Parallel1 || w == Ex4Wiring::Parallel3;
        const int nPre   = static_cast<int>(lane[0].size()), nPost = static_cast<int>(lane[3].size());
        const int nMid   = one ? 0 : std::max({ 1, static_cast<int>(lane[1].size()), static_cast<int>(lane[2].size()) });
        constexpr float kLeft = 12.0f, kRight = 262.0f, kMid = 84.0f, kUp = 57.0f, kLow = 111.0f;
        const float step = std::min(58.0f, (kRight - kLeft - (split ? 12.0f : 0.0f) - (mixer ? 12.0f : 0.0f)) / static_cast<float>(std::max(1, nPre + nMid + nPost)));
        const float forkX = kLeft + step * static_cast<float>(nPre) + 6.0f, joinX = kRight - step * static_cast<float>(nPost) - 6.0f;
        const auto wire = 0xffb9bec5u;
        if (one)
            c.line(4.0f, kMid, 270.0f, kMid, wire, 2.4f);
        else
        {
            const float a = split ? forkX : 4.0f, b = mixer ? joinX : 270.0f;
            for (const float y : { kUp, kLow })
                c.line(a, y, b, y, wire, 2.4f);
            if (split)
            {
                c.line(4.0f, kMid, a, kMid, wire, 2.4f);
                c.line(a, kUp, a, kLow, wire, 2.4f);
            }
            if (mixer)
            {
                c.line(b, kUp, b, kLow, wire, 2.4f);
                c.line(b, kMid, 270.0f, kMid, wire, 2.4f);
            }
            c.text("A", { (split ? forkX : 4.0f), kUp - 25.0f, 12.0f, 12.0f }, 11.0f, C::kGrey);
            c.text("B", { (split ? forkX : 4.0f), kLow + 13.0f, 12.0f, 12.0f }, 11.0f, C::kGrey);
        }
        auto put = [&](int place, float x, float y)
        {
            const int b  = places[static_cast<std::size_t>(place)].block;
            const auto r = juce::Rectangle<float>(38.0f, 40.0f).withCentre({ x, y });
            const bool here = place == chainAt;
            if (here && held)
                c.fill(r.expanded(6.0f), 0xff2a5fc4u, 6.0f);
            c.fill(r.expanded(2.0f), C::kPaper);
            c.tile(r, b, model.typeIndex(b), model.isOn(b), here);
            c.hit(r.expanded(5.0f), C::Do::Place, place);
        };
        const float start = one ? kLeft + (kRight - kLeft - 4.0f * step) * 0.5f : kLeft;
        for (std::size_t i = 0; i < lane[0].size(); ++i)
            put(lane[0][i], start + step * (static_cast<float>(i) + 0.5f), kMid);
        const float midW = joinX - forkX;
        for (int side = 1; side <= 2; ++side)
        {
            const auto& l = lane[static_cast<std::size_t>(side)];
            for (std::size_t i = 0; i < l.size(); ++i)
                put(l[i], forkX + midW * (static_cast<float>(i) + 0.5f) / static_cast<float>(l.size()), side == 1 ? kUp : kLow);
        }
        for (std::size_t i = 0; i < lane[3].size(); ++i)
            put(lane[3][i], joinX + 6.0f + step * (static_cast<float>(i) + 0.5f), kMid);
        const juce::Rectangle<float> mst(272.0f, one ? 64.0f : 44.0f, 40.0f, one ? 40.0f : 80.0f);
        c.fill(mst, 0xffb9bec5u, 3.0f);
        c.text("MST", mst, 14.0f, 0xff101214u, juce::Justification::centred, 1.05f);
        if (chainAt == 4)
            c.frame(mst.expanded(3.0f), C::kWhite, 5.0f, 2.6f);
        c.hit(mst.expanded(4.0f), C::Do::Place, 4);

        const auto list = chainCells();
        const int b     = chainAt < 4 ? places[static_cast<std::size_t>(chainAt)].block : -1;
        const auto tint = b >= 0 ? ex4Badge(model.typeIndex(b)).colour : C::kWhite;
        c.text(b >= 0 ? utf8(model.type(b).name) : utf8("Saída da memória"), { 8.0f, 140.0f, 304.0f, 20.0f }, 15.5f, tint, juce::Justification::centred, 1.05f);
        takeBars(list, 0);
        c.params(shownBars, tint, false);
        c.soft({ "VOLTAR", "ESTRUTURA", chainAt == 4 ? "" : held ? "SOLTAR" : "MOVER" });
    }
    void composeStructure(C& c)
    {
        c.title("ESTRUTURA");
        for (int i = 0; i < 5; ++i)
        {
            const juce::Rectangle<float> r(8.0f, 32.0f + 35.6f * static_cast<float>(i), 304.0f, 33.0f);
            const bool here = i == row;
            const auto ink  = here ? C::kWhite : 0xff6d7278u;
            c.fill(r, here ? 0xff2a2d31u : 0xff1c1e21u, 4.0f);
            if (here)
                c.frame(r.reduced(1.0f), C::kWhite, 4.0f, 2.0f);
            c.text(utf8(kWires[static_cast<std::size_t>(i)]), { 20.0f, r.getY(), 122.0f, r.getHeight() }, 17.0f, ink, juce::Justification::centredLeft, 1.1f);
            c.structure({ 150.0f, r.getY() + 4.0f, 150.0f, 25.0f }, static_cast<Ex4Wiring>(i), ink);
            if (i == static_cast<int>(model.structure()))
                c.fill({ 11.0f, r.getCentreY() - 3.0f, 6.0f, 6.0f }, 0xff52cf4bu, 3.0f);
            c.hit(r, C::Do::Row, i);
        }
        c.soft({ "VOLTAR", "", "ESCOLHER" });
    }
    void composeCells(C& c)
    {
        juce::uint32 tint = C::kWhite;
        if (cellsBlock >= 0)
        {
            cells = blockCells(cellsBlock);
            cell  = juce::jlimit(0, std::max(0, static_cast<int>(cells.size()) - 1), cell);
            tint  = ex4Badge(model.typeIndex(cellsBlock)).colour;
            c.title("FX" + juce::String(cellsBlock + 1) + "  " + utf8(model.type(cellsBlock).name), model.isOn(cellsBlock) ? "LIGADO" : "DESLIGADO");
        }
        else
            c.title(cellTitle);
        const int line = cell / 3;
        for (std::size_t i = 0; i < cells.size(); ++i)
        {
            if (cells[i].id.isEmpty())
                continue;
            const int col = static_cast<int>(i) % 3, at = static_cast<int>(i) / 3;
            const juce::Rectangle<float> r(5.0f + 104.0f * static_cast<float>(col), 31.0f + 45.0f * static_cast<float>(at), 102.0f, 43.0f);
            c.fill(r, at == line ? 0xff2a2d31u : 0xff1c1e21u, 4.0f);
            c.hit(r, C::Do::Row, static_cast<int>(i));
            c.bar(r.reduced(5.0f, 1.5f).withTrimmedBottom(1.0f), barOf(cells[i]), at == line ? tint : C::faded(tint, 0.55f));
            if (static_cast<int>(i) == cell)
                c.frame(r.reduced(0.8f), C::kWhite, 4.0f, 1.8f);
        }
        takeBars(cells, line);
        const int last = (static_cast<int>(cells.size()) + 2) / 3 - 1;
        c.soft({ line > 0 ? "<" : "", "VOLTAR", line < last ? ">" : "" });
    }
    void composeWrite(C& c)
    {
        c.title(utf8("GRAVAR MEMÓRIA"));
        c.text("PARA", { 8.0f, 34.0f, 60.0f, 34.0f }, 15.0f, C::kGrey);
        c.fill({ 70.0f, 34.0f, 34.0f, 34.0f }, 0xff4aa3e8u, 3.0f);
        c.text("U", { 70.0f, 34.0f, 34.0f, 34.0f }, 33.0f, C::kWhite, juce::Justification::centred, 1.2f);
        c.text(juce::String(target + 1).paddedLeft('0', 3), { 110.0f, 32.0f, 84.0f, 38.0f }, 37.0f, C::kWhite, juce::Justification::centredLeft, 1.4f);
        c.text(utf8("no lugar de"), { 206.0f, 34.0f, 106.0f, 14.0f }, 12.0f, C::kGrey, juce::Justification::centredLeft);
        c.text(memories.getName(target), { 206.0f, 49.0f, 106.0f, 18.0f }, 15.0f, 0xffd7dbe0u, juce::Justification::centredLeft);
        c.text("NOME", { 8.0f, 82.0f, 304.0f, 16.0f }, 13.0f, C::kGrey);
        for (int i = 0; i < kName; ++i)
        {
            const juce::Rectangle<float> r(12.0f + 18.6f * static_cast<float>(i), 100.0f, 17.0f, 32.0f);
            const bool here = i == letter;
            c.fill(r, here ? C::kWhite : C::kTile, 2.0f);
            c.text(juce::String::charToString(draft[i]), r, 21.0f, here ? 0xff101214u : C::kWhite);
        }
        shownBars = { C::Bar { "PARA", "U" + juce::String(target + 1).paddedLeft('0', 3), {}, static_cast<float>(target) / 127.0f },
                      C::Bar { "CURSOR", juce::String(letter + 1), {}, static_cast<float>(letter) / static_cast<float>(kName - 1) },
                      C::Bar { "LETRA", juce::String::charToString(draft[letter]), {}, static_cast<float>(std::max(0, utf8(kLetters).indexOfChar(draft[letter]))) / static_cast<float>(utf8(kLetters).length() - 1) } };
        c.params(shownBars, C::kBlue, false);
        c.soft({ "VOLTAR", "TECLADO", "GRAVAR" });
    }

    static constexpr const char* kWires[5] = { "SÉRIE 1", "PARALELO 1", "SÉRIE 2", "PARALELO 2", "PARALELO 3" };

    Ex4Model model;
    Presets::Ex4Memories& memories;
    Ex4Look look;
    std::vector<C::Hit> hits;
    std::array<C::Bar, 3> shownBars;
    Page page = Page::Main;
    int cursor = 0, bank = 0;        // main page: memory or block, and which three of its settings
    int row = 0, block = 0, sort = 0; // lists
    std::vector<int> types;
    int chainAt = 4;
    bool held = false, locked = false, fromMenu = false;
    std::vector<Cell> cells;
    int cell = 0, cellsBlock = -1;
    juce::String cellTitle;
    std::vector<Gear> gear;
    int numFactoryGear = 0;
    std::array<float, kFxKnobs> before {};
    int target = 0, letter = 0;
    juce::String draft, question, flashText;
    std::function<void()> onYes;
    double flashUntil = 0.0;
    int lightsMode = 0;
};

} // namespace BossBD2Sim::UI
