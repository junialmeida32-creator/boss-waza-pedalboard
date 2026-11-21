#include "PedalboardChain.h"

namespace BossBD2Sim::DSP
{

void PedalboardChain::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    prepared             = true;
    preparedRate         = sampleRate;
    preparedMaxBlockSize = maxBlockSize;
    preparedNumChannels  = numChannels;

    for (auto& pedal : pedals)
    {
        if (pedal != nullptr)
            pedal->prepare(sampleRate, maxBlockSize, numChannels);
    }
}

void PedalboardChain::reset()
{
    for (auto& pedal : pedals)
    {
        if (pedal != nullptr)
            pedal->reset();
    }
}

void PedalboardChain::process(juce::AudioBuffer<float>& buffer)
{
    for (auto& pedal : pedals)
    {
        if (pedal != nullptr)
            pedal->process(buffer);
    }
}

int PedalboardChain::getLatencySamples() const noexcept
{
    int totalLatency = 0;
    for (const auto& pedal : pedals)
    {
        if (pedal != nullptr)
            totalLatency += pedal->getLatencySamples();
    }
    return totalLatency;
}

void PedalboardChain::addPedal(std::unique_ptr<IPedalEffect> pedal)
{
    if (pedal == nullptr)
        return;

    if (prepared)
        pedal->prepare(preparedRate, preparedMaxBlockSize, preparedNumChannels);

    pedals.push_back(std::move(pedal));
}

IPedalEffect* PedalboardChain::getPedal(std::size_t index) noexcept
{
    return (index < pedals.size()) ? pedals[index].get() : nullptr;
}

const IPedalEffect* PedalboardChain::getPedal(std::size_t index) const noexcept
{
    return (index < pedals.size()) ? pedals[index].get() : nullptr;
}

void PedalboardChain::swapPedals(std::size_t indexA, std::size_t indexB) noexcept
{
    if (indexA < pedals.size() && indexB < pedals.size() && indexA != indexB)
        std::swap(pedals[indexA], pedals[indexB]);
}

void PedalboardChain::clear() noexcept
{
    pedals.clear();
}

} // namespace BossBD2Sim::DSP
