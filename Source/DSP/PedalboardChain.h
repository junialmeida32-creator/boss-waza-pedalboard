#pragma once

#include "IPedalEffect.h"

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace BossBD2Sim::DSP
{

/**
 * @brief Modular serial pedalboard chain implementing IPedalEffect.
 *
 * Manages an ordered list of IPedalEffect instances, centralizes lifecycle
 * (prepare, reset, process), and reports the exact cumulative latency.
 */
class PedalboardChain final : public IPedalEffect
{
public:
    PedalboardChain() = default;
    ~PedalboardChain() override = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels) override;
    void reset() override;
    void process(juce::AudioBuffer<float>& buffer) override;
    [[nodiscard]] int getLatencySamples() const noexcept override;

    /**
     * @brief Constructs and appends a pedal of type PedalType to the end of the chain.
     *        If the chain is already prepared, the new pedal is prepared immediately.
     */
    template <typename PedalType, typename... Args>
    PedalType* addPedal(Args&&... args)
    {
        static_assert(std::is_base_of_v<IPedalEffect, PedalType>,
                      "PedalType must derive from IPedalEffect");

        auto pedal = std::make_unique<PedalType>(std::forward<Args>(args)...);
        auto* rawPtr = pedal.get();
        addPedal(std::move(pedal));
        return rawPtr;
    }

    /**
     * @brief Appends an existing IPedalEffect instance to the end of the chain.
     */
    void addPedal(std::unique_ptr<IPedalEffect> pedal);

    /**
     * @brief Returns a typed pointer to the pedal at the given index, or nullptr
     *        if out of bounds or if the dynamic type does not match.
     */
    template <typename PedalType>
    [[nodiscard]] PedalType* getPedal(std::size_t index) noexcept
    {
        return dynamic_cast<PedalType*>(getPedal(index));
    }

    [[nodiscard]] IPedalEffect* getPedal(std::size_t index) noexcept;
    [[nodiscard]] const IPedalEffect* getPedal(std::size_t index) const noexcept;
    [[nodiscard]] std::size_t getNumPedals() const noexcept { return pedals.size(); }

    /** Zero-allocation in-place swap of two pedal slots (e.g., Pre-Drive vs Post-Drive). */
    void swapPedals(std::size_t indexA, std::size_t indexB) noexcept;

    void clear() noexcept;

private:
    std::vector<std::unique_ptr<IPedalEffect>> pedals;

    bool prepared            = false;
    double preparedRate      = 44100.0;
    int preparedMaxBlockSize = 512;
    int preparedNumChannels  = 2;
};

} // namespace BossBD2Sim::DSP
