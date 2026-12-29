#pragma once

#include "../DSP/BossRC5.h"
#include "../DSP/ExtraPedalSpecs.h"

#include <array>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace BossBD2Sim::Presets
{

/**
 * The 99 memories of the J-LP loop station, one pair of files each: the phrase as a 32-bit float
 * WAV that any other program can open, and its settings and name as JSON. Message thread only.
 */
class LoopMemories final : private juce::Timer
{
public:
    static constexpr int kNumMemories = 99;
    static constexpr int kNameLength  = 12;

    LoopMemories(juce::AudioProcessorValueTreeState& state, DSP::BossRC5& engine, const juce::CriticalSection& callbackLock, juce::File where)
        : apvts(state), looper(engine), lock(callbackLock), folder(std::move(where))
    {
        refresh();
        startTimer(500);
    }
    ~LoopMemories() override { stopTimer(); }

    static juce::File defaultFolder()
    {
        return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
#if JUCE_MAC
            .getChildFile("Application Support")
#endif
            .getChildFile("JuniorAlmeidaAudio").getChildFile("Loops");
    }

    [[nodiscard]] int getCurrent() const noexcept { return current; }
    [[nodiscard]] bool hasPhrase(int i) const noexcept { return inUse[index(i)]; }
    [[nodiscard]] juce::String getName(int i) const { return names[index(i)]; }
    [[nodiscard]] juce::File getFolder() const { return folder; }

    /** Something was recorded since the memory was last read or written. */
    [[nodiscard]] bool isUnsaved() const noexcept
    {
        return looper.getState() != DSP::BossRC5::State::Empty && looper.getPhraseVersion() != savedVersion;
    }

    /** Goes to a memory: its settings and its phrase, both as last written. */
    void select(int i)
    {
        current = juce::jlimit(0, kNumMemories - 1, i);
        applySettings(juce::JSON::parse(jsonFile(current)));
        load();
    }

    /** Writes the phrase and the settings to a memory, and stays on it. */
    bool write(int i)
    {
        i = juce::jlimit(0, kNumMemories - 1, i);
        if (!folder.createDirectory())
            return false;
        const auto phrase = looper.copyPhrase(lock);
        if (phrase.getNumSamples() == 0)
            wavFile(i).deleteFile();
        else if (!writeWav(wavFile(i), phrase))
            return false;
        if (i != current && !jsonFile(i).existsAsFile())
            names[index(i)] = names[index(current)] == defaultName(current) ? defaultName(i) : names[index(current)];
        inUse[index(i)] = phrase.getNumSamples() > 0;
        current         = i;
        savedVersion    = looper.getPhraseVersion();
        return writeSettings(i);
    }

    /** Back to an empty memory with the settings it left the factory with. */
    void erase(int i)
    {
        wavFile(i).deleteFile();
        jsonFile(i).deleteFile();
        inUse[index(i)] = false;
        names[index(i)] = defaultName(i);
        if (i == current)
            select(i);
    }

    void rename(int i, const juce::String& wanted)
    {
        const auto name = wanted.trim().substring(0, kNameLength);
        names[index(i)] = name.isEmpty() ? defaultName(i) : name;
        if (!folder.createDirectory())
            return;
        // Only the name changes: settings that were not written stay unwritten.
        auto json = juce::JSON::parse(jsonFile(i));
        if (auto* o = json.getDynamicObject())
        {
            o->setProperty("name", names[index(i)]);
            jsonFile(i).replaceWithText(juce::JSON::toString(json));
        }
        else
            writeSettings(i);
    }

    /** A session comes back: it brings its own settings, so only the phrase is read from the disk. */
    void restoreIndex(int i)
    {
        i = juce::jlimit(0, kNumMemories - 1, i);
        if (i == current || isUnsaved())
            return;
        current = i;
        looper.replacePhrase(lock, {});
        savedVersion = looper.getPhraseVersion();
        tick();
    }

    /** Reads the memory's phrase once the pedal is on the board and the audio is running. */
    void tick()
    {
        if (looper.isOnBoard() && looper.getPhraseRate() > 0.0 && hasPhrase(current)
            && looper.getState() == DSP::BossRC5::State::Empty && looper.getPhraseVersion() == savedVersion)
            load();
    }

private:
    void timerCallback() override { tick(); }
    static std::size_t index(int i) noexcept { return static_cast<std::size_t>(juce::jlimit(0, kNumMemories - 1, i)); }
    static juce::String number(int i) { return juce::String(i + 1).paddedLeft('0', 2); }
    static juce::String defaultName(int i) { return juce::String::fromUTF8("Memória ") + number(i); }
    [[nodiscard]] juce::File wavFile(int i) const { return folder.getChildFile(number(i) + ".wav"); }
    [[nodiscard]] juce::File jsonFile(int i) const { return folder.getChildFile(number(i) + ".json"); }

    void refresh()
    {
        for (int i = 0; i < kNumMemories; ++i)
        {
            inUse[index(i)] = wavFile(i).existsAsFile();
            const auto name = juce::JSON::parse(jsonFile(i)).getProperty("name", {}).toString().substring(0, kNameLength);
            names[index(i)] = name.isEmpty() ? defaultName(i) : name;
        }
    }

    template <typename Fn>
    static void forEachSetting(Fn&& fn)
    {
        const auto& spec = *getExtraPedalSpec(PedalID::RC5);
        for (int i = 0; i < spec.numParams; ++i)
            if (const auto& q = spec.params[static_cast<std::size_t>(i)]; q.kind != ExtraParamKind::Button)
                fn(q);
    }

    void applySettings(const juce::var& json)
    {
        forEachSetting([&](const ExtraParamSpec& q)
        {
            auto* p     = apvts.getParameter(q.id);
            float value = static_cast<float>(json.getProperty(q.id, q.def));
            if (juce::String(q.id) == "rc5_rhythm" && juce::roundToInt(value) == 1)
                value = 2.0f; // a rhythm that was on waits for the loop instead of starting by itself
            const float wanted = p->convertTo0to1(value);
            if (std::abs(p->getValue() - wanted) < 1.0e-6f)
                return;
            p->beginChangeGesture();
            p->setValueNotifyingHost(wanted);
            p->endChangeGesture();
        });
    }

    bool writeSettings(int i) const
    {
        auto* o = new juce::DynamicObject();
        const juce::var json(o);
        o->setProperty("name", names[index(i)]);
        forEachSetting([&](const ExtraParamSpec& q) { o->setProperty(q.id, apvts.getRawParameterValue(q.id)->load()); });
        return jsonFile(i).replaceWithText(juce::JSON::toString(json));
    }

    [[nodiscard]] bool writeWav(const juce::File& file, const juce::AudioBuffer<float>& phrase) const
    {
        juce::TemporaryFile temp(file);
        {
            std::unique_ptr<juce::FileOutputStream> out(temp.getFile().createOutputStream());
            if (out == nullptr)
                return false;
            juce::WavAudioFormat format;
            std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(out.get(), looper.getPhraseRate(), 2, 32, {}, 0));
            if (writer == nullptr)
                return false;
            out.release(); // the writer owns it now
            if (!writer->writeFromAudioSampleBuffer(phrase, 0, phrase.getNumSamples()))
                return false;
        }
        return temp.overwriteTargetFileWithTemporary();
    }

    void load()
    {
        juce::AudioBuffer<float> phrase;
        const double rate = looper.getPhraseRate();
        if (hasPhrase(current) && rate > 0.0)
        {
            juce::WavAudioFormat format;
            std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(wavFile(current).createInputStream().release(), true));
            if (reader == nullptr)
                inUse[index(current)] = false; // taken away or damaged
            else
            {
                const double most = DSP::BossRC5::kMaxSeconds * reader->sampleRate;
                const int length  = static_cast<int>(std::min(most, static_cast<double>(reader->lengthInSamples)));
                juce::AudioBuffer<float> file(2, length);
                reader->read(&file, 0, length, 0, true, true);
                if (std::abs(reader->sampleRate - rate) < 0.5)
                    phrase = std::move(file);
                else
                    phrase = atRate(file, reader->sampleRate, rate);
            }
        }
        looper.replacePhrase(lock, phrase);
        savedVersion = looper.getPhraseVersion();
    }

    /** The phrase goes round, so its end is what the resampler hears before its beginning. */
    static juce::AudioBuffer<float> atRate(const juce::AudioBuffer<float>& in, double from, double to)
    {
        constexpr int kPad = 512;
        const int length   = in.getNumSamples();
        const int wanted   = juce::roundToInt(length * to / from);
        if (length < kPad || wanted < 1)
            return {};
        juce::AudioBuffer<float> padded(1, length + 2 * kPad), out(2, wanted);
        const double ratio = static_cast<double>(length) / wanted;
        const int lead     = static_cast<int>(kPad / ratio);
        juce::AudioBuffer<float> work(1, wanted + lead);
        for (int ch = 0; ch < 2; ++ch)
        {
            // The interpolator is late by a fixed number of input samples: start that much further on.
            const double start = kPad - lead * ratio;
            const int skip     = juce::roundToInt(start + juce::WindowedSincInterpolator::getBaseLatency());
            for (int i = 0; i < padded.getNumSamples(); ++i)
                padded.setSample(0, i, in.getSample(ch, ((i + skip - kPad) % length + length) % length));
            juce::WindowedSincInterpolator sinc;
            sinc.process(ratio, padded.getReadPointer(0), work.getWritePointer(0), wanted + lead, padded.getNumSamples(), length);
            out.copyFrom(ch, 0, work, 0, lead, wanted);
        }
        return out;
    }

    juce::AudioProcessorValueTreeState& apvts;
    DSP::BossRC5& looper;
    const juce::CriticalSection& lock;
    juce::File folder;
    std::array<bool, kNumMemories> inUse {};
    std::array<juce::String, kNumMemories> names;
    int current = 0, savedVersion = 0;
};

} // namespace BossBD2Sim::Presets
