#pragma once

#include "../DSP/ExtraPedalSpecs.h"
#include "Ex4Factory.h"
#include "LoopMemories.h"

#include <array>
#include <map>
#include <vector>

namespace BossBD2Sim::Presets
{

/**
 * Memories of the J-EX: U001 to U128 belong to the person and start as copies of the factory's,
 * P001 to P128 are the factory's and never change. Only what was written is kept on the disk.
 * Also keeps the settings the person stored for each effect. Message thread only.
 */
class Ex4Memories final
{
public:
    static constexpr int kNumUser = 128, kNumMemories = 256, kNameLength = 16;
    using Values = std::map<juce::String, float>;

    Ex4Memories(juce::AudioProcessorValueTreeState& state, juce::File where) : apvts(state), folder(std::move(where))
    {
        for (int i = 0; i < kNumUser; ++i)
        {
            const auto text  = juce::JSON::parse(file(i)).getProperty("name", {}).toString().substring(0, kNameLength);
            names[static_cast<std::size_t>(i)] = text.isNotEmpty() ? text : factoryName(i);
        }
        gear   = juce::JSON::parse(gearFile());
        loaded = valuesOf(0);
    }

    static juce::File defaultFolder() { return LoopMemories::defaultFolder().getSiblingFile("EX4"); }

    [[nodiscard]] int getCurrent() const noexcept { return current; }
    [[nodiscard]] static bool isFactory(int i) noexcept { return i >= kNumUser; }
    [[nodiscard]] static juce::String getNumber(int i) { return (isFactory(i) ? "P" : "U") + juce::String(i % kNumUser + 1).paddedLeft('0', 3); }
    [[nodiscard]] juce::String getName(int i) const { return isFactory(i) ? factoryName(i) : names[static_cast<std::size_t>(clamp(i))]; }

    /** A knob was moved since the memory was read or written. */
    [[nodiscard]] bool isEdited() const
    {
        for (const auto& [id, v] : loaded)
            if (const auto* now = apvts.getRawParameterValue(id); now != nullptr && std::abs(now->load() - v) > 0.0015f)
                return true;
        return false;
    }

    void select(int i)
    {
        current = clamp(i);
        loaded  = valuesOf(current);
        for (const auto& [id, v] : loaded)
            put(id, v);
    }
    /** Memory i of a session that is being opened: it brings its own knobs. */
    void restoreIndex(int i)
    {
        current = clamp(i);
        loaded  = valuesOf(current);
    }

    /** Writes the pedal as it is to one of the person's memories and goes there. */
    bool write(int i, const juce::String& wantedName)
    {
        if (i < 0 || isFactory(i))
            return false;
        Values now;
        forEachSetting([&](const ExtraParamSpec& q) { now[q.id] = apvts.getRawParameterValue(q.id)->load(); });
        const auto name = wantedName.trim().substring(0, kNameLength);
        if (!store(i, now, name.isNotEmpty() ? name : factoryName(i)))
            return false;
        current = i;
        loaded  = std::move(now);
        return true;
    }

    /** Back to what the factory put there. */
    void initialise(int i)
    {
        if (i < 0 || isFactory(i))
            return;
        file(i).deleteFile();
        names[static_cast<std::size_t>(i)] = factoryName(i);
        if (i == current)
            select(i);
    }

    /** Every setting of a memory. Those the file does not mention are the defaults. */
    [[nodiscard]] Values valuesOf(int i) const
    {
        i           = clamp(i);
        auto values = factoryValues(i % kNumUser);
        if (isFactory(i))
            return values;
        const auto json = juce::JSON::parse(file(i));
        if (json.getDynamicObject() != nullptr)
            forEachSetting([&](const ExtraParamSpec& q)
            {
                const auto r = apvts.getParameterRange(q.id);
                values[q.id] = juce::jlimit(r.start, r.end, static_cast<float>(json.getProperty(q.id, q.def)));
            });
        return values;
    }

    static Values factoryValues(int i)
    {
        const auto& m = kEx4Factory[static_cast<std::size_t>(juce::jlimit(0, kNumUser - 1, i))];
        Values v;
        forEachSetting([&](const ExtraParamSpec& q) { v[q.id] = q.def; });
        v["ex4_structure"] = static_cast<float>(m.structure);
        v["ex4_bpm"]       = m.bpm;
        v["ex4_key"]       = static_cast<float>(m.key);
        v["ex4_mem_level"] = m.level;
        const juce::String lanes(m.lanes);
        for (int b = 0; b < kNumFxBlocks; ++b)
        {
            const auto base = "ex4_b" + juce::String(b + 1) + "_";
            if (lanes.isNotEmpty())
                v[base + "lane"] = static_cast<float>(juce::String("bABz").indexOfChar(lanes[b]));
            auto text        = juce::String::fromUTF8(m.blocks[static_cast<std::size_t>(b)]);
            v[base + "on"]   = text.startsWithChar('-') ? 0.0f : 1.0f;
            text             = text.trimCharactersAtStart("-");
            const int t      = typeCalled(text.upToFirstOccurrenceOf("{", false, false));
            jassert(t >= 0);
            const auto& type = kFxTypes[static_cast<std::size_t>(std::max(0, t))];
            v[base + "type"] = static_cast<float>(std::max(0, t));
            for (int k = 0; k < kFxKnobs; ++k)
                v[base + "p" + juce::String(k + 1)] = type.knobs[static_cast<std::size_t>(k)].label != nullptr ? type.knobs[static_cast<std::size_t>(k)].def : 0.5f;
            for (const auto& item : juce::StringArray::fromTokens(text.fromFirstOccurrenceOf("{", false, false).upToLastOccurrenceOf("}", false, false), ";", ""))
            {
                const int k = knobCalled(type, item.upToFirstOccurrenceOf("=", false, false));
                jassert(k >= 0);
                if (k >= 0)
                    v[base + "p" + juce::String(k + 1)] = position(type.knobs[static_cast<std::size_t>(k)], item.fromFirstOccurrenceOf("=", false, false));
            }
        }
        return v;
    }

    static int typeCalled(const juce::String& host)
    {
        for (int t = 0; t < kNumFxTypes; ++t)
            if (host == kFxTypes[static_cast<std::size_t>(t)].host)
                return t;
        return -1;
    }
    static int knobCalled(const FxType& type, const juce::String& label)
    {
        for (int k = 0; k < kFxKnobs; ++k)
            if (const auto* l = type.knobs[static_cast<std::size_t>(k)].label; l != nullptr && label == juce::String::fromUTF8(l))
                return k;
        return -1;
    }
    /** "0.5", or "#2" for the third option of a selector. */
    static float position(const FxKnob& knob, const juce::String& text)
    {
        if (!text.startsWithChar('#') || knob.choices == nullptr)
            return juce::jlimit(0.0f, 1.0f, text.getFloatValue());
        const int n = juce::StringArray::fromTokens(juce::String::fromUTF8(knob.choices), "|", "").size();
        return static_cast<float>(juce::jlimit(0, n - 1, text.substring(1).getIntValue())) / static_cast<float>(n - 1);
    }

    // --- settings stored for one effect (GEAR SUITE) ----------------------------------------------
    struct Setting
    {
        juce::String name;
        std::array<float, kFxKnobs> knobs {};
    };
    [[nodiscard]] std::vector<Setting> getSettings(int type) const
    {
        std::vector<Setting> out;
        if (const auto* list = gear.getProperty(kFxTypes[static_cast<std::size_t>(type)].host, {}).getArray())
            for (const auto& item : *list)
            {
                Setting s { item.getProperty("name", {}).toString(), {} };
                if (const auto* v = item.getProperty("knobs", {}).getArray())
                    for (int k = 0; k < std::min(kFxKnobs, v->size()); ++k)
                        s.knobs[static_cast<std::size_t>(k)] = juce::jlimit(0.0f, 1.0f, static_cast<float>((*v)[k]));
                out.push_back(std::move(s));
            }
        return out;
    }
    void setSettings(int type, const std::vector<Setting>& list)
    {
        juce::Array<juce::var> items;
        for (const auto& s : list)
        {
            auto* o = new juce::DynamicObject();
            items.add(juce::var(o));
            o->setProperty("name", s.name);
            juce::Array<juce::var> knobs;
            for (const float k : s.knobs)
                knobs.add(k);
            o->setProperty("knobs", knobs);
        }
        root()->setProperty(kFxTypes[static_cast<std::size_t>(type)].host, items);
        saveGear();
    }

    /** Choices of the panel itself, the same for every memory. */
    [[nodiscard]] float getOption(const char* name) const { return static_cast<float>(gear.getProperty(juce::String("_") + name, 0.0)); }
    void setOption(const char* name, float v)
    {
        root()->setProperty(juce::String("_") + name, v);
        saveGear();
    }
    [[nodiscard]] bool isFavourite(int type) const
    {
        const auto* list = gear.getProperty("_favoritos", {}).getArray();
        return list != nullptr && list->contains(juce::var(kFxTypes[static_cast<std::size_t>(type)].host));
    }
    void toggleFavourite(int type)
    {
        const juce::var name(kFxTypes[static_cast<std::size_t>(type)].host);
        juce::Array<juce::var> list;
        if (const auto* old = gear.getProperty("_favoritos", {}).getArray())
            list = *old;
        if (list.removeAllInstancesOf(name) == 0)
            list.add(name);
        root()->setProperty("_favoritos", list);
        saveGear();
    }

    /** What belongs to a memory: everything but the pedal's own volume, output equaliser, foot pedal and switches. */
    template <typename Fn>
    static void forEachSetting(Fn&& fn)
    {
        const auto& spec = *getExtraPedalSpec(PedalID::EX4);
        for (int i = 0; i < spec.numParams; ++i)
        {
            const auto& q = spec.params[static_cast<std::size_t>(i)];
            const juce::String id(q.id);
            if (id != "ex4_level" && id != "ex4_fv_position" && !id.startsWith("ex4_eq_") && !id.startsWith("ex4_fsw_"))
                fn(q);
        }
    }

private:
    static int clamp(int i) noexcept { return juce::jlimit(0, kNumMemories - 1, i); }
    static juce::String factoryName(int i) { return juce::String::fromUTF8(kEx4Factory[static_cast<std::size_t>(clamp(i) % kNumUser)].name); }
    [[nodiscard]] juce::File file(int i) const { return folder.getChildFile(getNumber(i) + ".json"); }
    [[nodiscard]] juce::File gearFile() const { return folder.getChildFile("ajustes.json"); }

    juce::DynamicObject* root()
    {
        if (gear.getDynamicObject() == nullptr)
            gear = juce::var(new juce::DynamicObject());
        return gear.getDynamicObject();
    }
    void saveGear() const
    {
        if (folder.createDirectory())
            gearFile().replaceWithText(juce::JSON::toString(gear));
    }

    void put(const juce::String& id, float value)
    {
        auto* p            = apvts.getParameter(id);
        const float wanted = p->convertTo0to1(value);
        if (std::abs(p->getValue() - wanted) < 1.0e-6f)
            return;
        p->beginChangeGesture();
        p->setValueNotifyingHost(wanted);
        p->endChangeGesture();
    }

    bool store(int i, const Values& values, const juce::String& name)
    {
        if (!folder.createDirectory())
            return false;
        auto* o = new juce::DynamicObject();
        const juce::var json(o);
        o->setProperty("name", name);
        for (const auto& [id, v] : values)
            o->setProperty(id, v);
        if (!file(i).replaceWithText(juce::JSON::toString(json)))
            return false;
        names[static_cast<std::size_t>(i)] = name;
        return true;
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::File folder;
    std::array<juce::String, kNumUser> names;
    juce::var gear;
    Values loaded;
    int current = 0;
};

} // namespace BossBD2Sim::Presets
