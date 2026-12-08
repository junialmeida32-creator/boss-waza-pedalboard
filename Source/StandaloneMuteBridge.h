#pragma once

namespace BossBD2Sim
{
/**
 * @brief Lightweight hook allowing the Standalone target to expose JUCE's
 *        StandalonePluginHolder::getMuteInputValue() to the shared editor
 *        without introducing Standalone-only symbols into AU/VST3/Test targets.
 */
struct StandaloneMuteBridge
{
    using GetterFn     = bool (*)();
    using SetterFn     = void (*)(bool);
    using AutoSelectFn = void (*)();

    static inline GetterFn getMuted                           = nullptr;
    static inline SetterFn setMuted                           = nullptr;
    static inline AutoSelectFn autoSelectExternalInterface    = nullptr;

    static bool isAvailable() noexcept
    {
        return getMuted != nullptr && setMuted != nullptr;
    }
};
} // namespace BossBD2Sim
