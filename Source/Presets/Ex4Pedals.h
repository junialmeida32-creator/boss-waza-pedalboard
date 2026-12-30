#pragma once

#include "Ex4Memories.h"

namespace BossBD2Sim::Presets
{

/**
 * What the pedals of the J-EX do through ASSIGN when they are pressed: the two on the pedal and the two
 * that can be plugged in (CTL 1 and 2, parameters the host can move). Settings that follow a pedal while
 * it travels are the engine's work (EX4Engine::follow); this turns knobs and calls functions.
 * Everything happens on the message thread, also with the editor closed.
 */
class Ex4Pedals final : private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    Ex4Pedals(juce::AudioProcessorValueTreeState& state, Ex4Memories& m) : apvts(state), memories(m)
    {
        for (const auto* id : kCtl)
            apvts.addParameterListener(id, this);
    }
    ~Ex4Pedals() override
    {
        for (const auto* id : kCtl)
            apvts.removeParameterListener(id, this);
        cancelPendingUpdate();
    }

    /** side 0 is the left pedal */
    void press(int side)
    {
        memories.setFoot(side, true);
        run(side == 0 ? Ex4Source::Down : Ex4Source::Up);
    }
    void release(int side) { memories.setFoot(side, false); }

    void run(Ex4Source source)
    {
        using F = Ex4AssignField;
        for (int a = 0; a < kEx4Assigns; ++a)
        {
            if (choice(a, F::On) == 0 || choice(a, F::Source) != static_cast<int>(source))
                continue;
            const int target = choice(a, F::Target);
            if (target < kEx4FirstParamTarget)
                call(static_cast<Ex4Function>(target));
            else if (choice(a, F::Mode) == 0 && target - kEx4FirstParamTarget < ex4p::FirstAssign)
            {
                auto* p        = parameter(target - kEx4FirstParamTarget);
                const float lo = value(a, F::Min), hi = value(a, F::Max), now = p->getValue();
                Ex4Memories::move(*p, std::abs(now - hi) < std::abs(now - lo) ? lo : hi);
            }
        }
    }
    void call(Ex4Function f)
    {
        switch (f)
        {
            case Ex4Function::MemoryUp:   memories.step(1); break;
            case Ex4Function::MemoryDown: memories.step(-1); break;
            case Ex4Function::Manual:
            {
                auto* p = apvts.getParameter("ex4_fsw_mode");
                Ex4Memories::move(*p, p->getValue() < 0.5f ? 1.0f : 0.0f);
                break;
            }
            case Ex4Function::Tap: tap(juce::Time::getMillisecondCounterHiRes()); break;
            default: break;
        }
    }
    /** The tempo of the last few taps. */
    void tap(double now)
    {
        const double gap = now - lastTap;
        lastTap          = now;
        if (gap > 1500.0 || gap < 200.0)
        {
            taps = 0;
            return;
        }
        beat = taps == 0 ? gap : beat + (gap - beat) / static_cast<double>(std::min(taps + 1, 4));
        ++taps;
        auto* p = apvts.getParameter("ex4_bpm");
        Ex4Memories::move(*p, p->convertTo0to1(static_cast<float>(std::round(60000.0 / beat))));
    }

private:
    static constexpr const char* kCtl[2] = { "ex4_ctl1", "ex4_ctl2" };
    [[nodiscard]] juce::RangedAudioParameter* parameter(int index) const { return apvts.getParameter(getExtraPedalSpec(PedalID::EX4)->params[static_cast<std::size_t>(index)].id); }
    [[nodiscard]] float value(int a, Ex4AssignField f) const { return parameter(ex4AssignParam(a, f))->getValue(); }
    [[nodiscard]] int choice(int a, Ex4AssignField f) const
    {
        auto* p = parameter(ex4AssignParam(a, f));
        return juce::roundToInt(p->convertFrom0to1(p->getValue()));
    }
    void parameterChanged(const juce::String& id, float v) override
    {
        const std::size_t i = id == kCtl[0] ? 0 : 1;
        if (down[i].exchange(v >= 0.5f) || v < 0.5f)
            return;
        ++presses[i];
        triggerAsyncUpdate();
    }
    void handleAsyncUpdate() override
    {
        for (std::size_t i = 0; i < 2; ++i)
            for (int n = presses[i].exchange(0); n > 0; --n)
                run(i == 0 ? Ex4Source::Ctl1 : Ex4Source::Ctl2);
    }

    juce::AudioProcessorValueTreeState& apvts;
    Ex4Memories& memories;
    std::array<std::atomic<bool>, 2> down {};
    std::array<std::atomic<int>, 2> presses {};
    double lastTap = -1.0e9, beat = 500.0;
    int taps = 0;
};

} // namespace BossBD2Sim::Presets
