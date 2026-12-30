#include "ModularPedalboard.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace BossBD2Sim::DSP
{

ModularPedalboard::ModularPedalboard()
{
    auto create = [this]<typename T>(PedalID id) -> T*
    {
        auto instance = std::make_unique<T>();
        auto* raw     = instance.get();
        const int idx = static_cast<int>(id) - 1;
        if (idx >= 0 && idx < kNumPedalModels)
            pool[static_cast<std::size_t>(idx)] = std::move(instance);
        return raw;
    };

    tu3wPedal = create.template operator()<BossTU3w>(PedalID::TU3W);
    xs1Pedal  = create.template operator()<BossXS1>(PedalID::XS1);
    cp1xPedal = create.template operator()<BossCP1X>(PedalID::CP1X);
    mo2Pedal  = create.template operator()<BossMO2>(PedalID::MO2);
    bp1wPedal = create.template operator()<BossBP1w>(PedalID::BP1W);
    bd2Pedal  = create.template operator()<BossBD2>(PedalID::BD2W);
    px1Pedal  = create.template operator()<BossPX1>(PedalID::PX1);
    ce2wPedal = create.template operator()<BossCE2w>(PedalID::CE2W);
    dc2wPedal = create.template operator()<BossDC2w>(PedalID::DC2W);
    rt2Pedal  = create.template operator()<BossRT2>(PedalID::RT2);
    dm2wPedal = create.template operator()<BossDM2w>(PedalID::DM2W);
    rv6Pedal  = create.template operator()<BossRV6>(PedalID::RV6);
    ac2Pedal  = create.template operator()<BossAC2>(PedalID::AC2);
    bc1xPedal = create.template operator()<BossBC1X>(PedalID::BC1X);
    bb1xPedal = create.template operator()<BossBB1X>(PedalID::BB1X);
    oc2Pedal  = create.template operator()<BossOC2>(PedalID::OC2);
    geb7Pedal = create.template operator()<BossGEB7>(PedalID::GEB7);
    ceb3Pedal = create.template operator()<BossCEB3>(PedalID::CEB3);
    ns1xPedal = create.template operator()<BossNS1X>(PedalID::NS1X);
    ge7Pedal  = create.template operator()<BossGE7>(PedalID::GE7);
    ir2Pedal   = create.template operator()<BossIR2>(PedalID::IR2);
    ir200Pedal = create.template operator()<BossIR200>(PedalID::IR200);
    od1Pedal  = create.template operator()<BossOD1>(PedalID::OD1);
    sd1Pedal  = create.template operator()<BossSD1>(PedalID::SD1);
    sd1wPedal = create.template operator()<BossSD1w>(PedalID::SD1W);
    for (std::size_t i = 0; i < extraPedals.size(); ++i)
    {
        const auto id = kExtraPedals[i].id;
        auto engine   = createExtraPedal(id);
        extraPedals[i] = engine.get();
        pool[static_cast<std::size_t>(static_cast<int>(id) - 1)] = std::move(engine);
    }
    looper = dynamic_cast<BossRC5*>(getPedal(PedalID::RC5));
    sendReturn = dynamic_cast<SendReturnHost*>(getPedal(PedalID::EX4));
    if (ns1xPedal != nullptr)
        ns1xPedal->setExternalKey(&keyInputBuffer);
}

void ModularPedalboard::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    const double safeRate = std::max(8000.0, sampleRate);
    fadeSamples = std::max(1, juce::roundToInt(safeRate * 0.004)); // 4 ms out + 4 ms in = 8 ms
    fadePos     = 0;
    fadePhase   = FadePhase::Stable;

    for (auto& pedal : pool)
    {
        if (pedal != nullptr)
            pedal->prepare(safeRate, maxBlockSize, std::max(1, numChannels));
    }

    keyInputBuffer.setSize(2, std::max(1, maxBlockSize), false, true, false);
    keyInputBuffer.clear();

    ampStage.setSettings(ampSettings);
    ampStage.prepare(safeRate, maxBlockSize, std::max(1, numChannels));
    ampStage.snapToSettings();
}

void ModularPedalboard::setAmpCabSettings(const AmpCabSettings& settings) noexcept
{
    ampSettings = settings;
    ampSettings.fxLoopMode = std::clamp(settings.fxLoopMode, 0, 1);
    ampStage.setSettings(ampSettings);
}

void ModularPedalboard::reset()
{
    fadePos   = 0;
    fadePhase = FadePhase::Stable;

    for (auto& pedal : pool)
    {
        if (pedal != nullptr)
            pedal->reset();
    }

    ampStage.reset();
}

void ModularPedalboard::setInitialSlots(const std::array<PedalID, kNumModularSlots>& slots) noexcept
{
    activeSlots     = sanitizeSlots(slots);
    pendingSlots    = activeSlots;
    activeLoopMode  = ampSettings.fxLoopMode;
    pendingLoopMode = activeLoopMode;
    fadePhase       = FadePhase::Stable;
    fadePos         = 0;
    ampStage.setSettings(ampSettings);
    ampStage.snapToSettings();
}

IPedalEffect* ModularPedalboard::getPedal(PedalID id) noexcept
{
    const int idx = static_cast<int>(id) - 1;
    if (idx < 0 || idx >= kNumPedalModels)
        return nullptr;
    return pool[static_cast<std::size_t>(idx)].get();
}

const IPedalEffect* ModularPedalboard::getPedal(PedalID id) const noexcept
{
    const int idx = static_cast<int>(id) - 1;
    if (idx < 0 || idx >= kNumPedalModels)
        return nullptr;
    return pool[static_cast<std::size_t>(idx)].get();
}

std::array<PedalID, kNumModularSlots> ModularPedalboard::sanitizeSlots(
    const std::array<PedalID, kNumModularSlots>& input) noexcept
{
    std::array<PedalID, kNumModularSlots> clean {};
    std::array<bool, static_cast<std::size_t>(PedalID::Count)> seen {};

    for (std::size_t i = 0; i < clean.size(); ++i)
    {
        const int rawVal = static_cast<int>(input[i]);
        if (rawVal <= 0 || rawVal >= static_cast<int>(PedalID::Count))
        {
            clean[i] = PedalID::Empty;
            continue;
        }

        const auto id = static_cast<PedalID>(rawVal);
        if (!seen[static_cast<std::size_t>(rawVal)])
        {
            seen[static_cast<std::size_t>(rawVal)] = true;
            clean[i] = id;
        }
        else
        {
            clean[i] = PedalID::Empty;
        }
    }

    return clean;
}

void ModularPedalboard::processSlotConfiguration(
    juce::AudioBuffer<float>& buffer,
    const std::array<PedalID, kNumModularSlots>& slots) noexcept
{
    // FX LOOP Off : Row 1 (0..3) -> Row 2 (4..7) -> Preamp -> Power Amp -> Cab
    // FX LOOP Row2: Row 1 (0..3) -> Preamp -> Row 2 (4..7) -> Power Amp -> Cab
    const bool loop       = (activeLoopMode == 1);
    const bool namMounted = (std::find(slots.begin(), slots.end(), PedalID::NAM) != slots.end());
    ampStage.setSkipNamInPreamp(namMounted);

    for (std::size_t s = 0; s < slots.size(); ++s)
    {
        if (loop && s == 4)
            ampStage.processPreamp(buffer);

        if (slots[s] == PedalID::EX4 && sendReturn != nullptr)
        {
            // With its send/return in use, the next pedal of the board plays inside it. The amp's preamp cannot be in between.
            std::size_t next = s + 1;
            const auto end   = loop && s < 4 ? std::size_t { 4 } : slots.size();
            while (next < end && slots[next] == PedalID::Empty)
                ++next;
            const bool owned = sendReturn->ownsNextPedal() && next < end;
            inLoop           = owned ? slots[next] : PedalID::Empty;
            sendReturn->setLoop(owned ? +[](void* self, juce::AudioBuffer<float>& audio)
                                        {
                                            auto& board = *static_cast<ModularPedalboard*>(self);
                                            if (board.inLoop == PedalID::NAM)
                                                board.ampStage.processNamOnly(audio);
                                            else if (auto* pedal = board.getPedal(board.inLoop))
                                                pedal->process(audio);
                                        }
                                      : nullptr,
                                this);
            getPedal(PedalID::EX4)->process(buffer);
            if (owned)
                s = next;
            continue;
        }
        if (slots[s] == PedalID::NAM)
            ampStage.processNamOnly(buffer);
        else if (auto* pedal = getPedal(slots[s]))
            pedal->process(buffer);
    }

    if (!loop)
        ampStage.processPreamp(buffer);

    ampStage.processPowerAndCab(buffer);
}

void ModularPedalboard::processNamSolo(juce::AudioBuffer<float>& buffer)
{
    ampStage.processNamOnly(buffer);
}

void ModularPedalboard::resetNewlyMountedPedals(
    const std::array<PedalID, kNumModularSlots>& oldSlots,
    const std::array<PedalID, kNumModularSlots>& newSlots) noexcept
{
    for (const PedalID id : newSlots)
    {
        if (id == PedalID::Empty)
            continue;

        const bool wasMounted = std::find(oldSlots.begin(), oldSlots.end(), id) != oldSlots.end();
        if (!wasMounted)
        {
            if (auto* pedal = getPedal(id))
                pedal->reset();
        }
    }
}

void ModularPedalboard::captureKeyInput(const juce::AudioBuffer<float>& input) noexcept
{
    const int n  = std::min(input.getNumSamples(), keyInputBuffer.getNumSamples());
    const int nc = std::min(input.getNumChannels(), keyInputBuffer.getNumChannels());
    for (int c = 0; c < nc; ++c)
        keyInputBuffer.copyFrom(c, 0, input, c, 0, n);
    if (nc == 1 && keyInputBuffer.getNumChannels() > 1)
        keyInputBuffer.copyFrom(1, 0, input, 0, 0, n);
}

void ModularPedalboard::process(juce::AudioBuffer<float>& buffer,
                                const std::array<PedalID, kNumModularSlots>& targetSlots)
{
    captureKeyInput(buffer);
    const auto cleanTarget = sanitizeSlots(targetSlots);
    const int targetLoop   = std::clamp(ampSettings.fxLoopMode, 0, 1);

    if (fadePhase == FadePhase::Stable)
    {
        if (cleanTarget == activeSlots && targetLoop == activeLoopMode)
        {
            processSlotConfiguration(buffer, activeSlots);
            return;
        }

        pendingSlots    = cleanTarget;
        pendingLoopMode = targetLoop;
        fadePhase       = FadePhase::FadingOut;
        fadePos         = 0;
    }
    else if (fadePhase == FadePhase::FadingOut)
    {
        pendingSlots    = cleanTarget;
        pendingLoopMode = targetLoop;
    }
    else if (cleanTarget != activeSlots || targetLoop != activeLoopMode)
    {
        // Rapid change while fading in: reverse smoothly from current gain into fade-out
        pendingSlots    = cleanTarget;
        pendingLoopMode = targetLoop;
        fadePhase       = FadePhase::FadingOut;
        fadePos         = std::max(0, fadeSamples - fadePos);
    }

    const int totalSamples = buffer.getNumSamples();
    const int numChannels  = buffer.getNumChannels();
    int offset             = 0;

    while (offset < totalSamples)
    {
        if (fadePhase == FadePhase::Stable)
        {
            juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), numChannels, offset, totalSamples - offset);
            processSlotConfiguration(sub, activeSlots);
            break;
        }

        const int remainingInFade = std::max(1, fadeSamples - fadePos);
        const int chunk           = std::min(remainingInFade, totalSamples - offset);
        juce::AudioBuffer<float> sub(buffer.getArrayOfWritePointers(), numChannels, offset, chunk);

        processSlotConfiguration(sub, activeSlots);

        for (int i = 0; i < chunk; ++i)
        {
            const float t = static_cast<float>(fadePos + i) / static_cast<float>(fadeSamples);
            const float gain = (fadePhase == FadePhase::FadingOut)
                                   ? 0.5f * (1.0f + std::cos(std::numbers::pi_v<float> * t))
                                   : 0.5f * (1.0f - std::cos(std::numbers::pi_v<float> * t));
            for (int ch = 0; ch < numChannels; ++ch)
                sub.getWritePointer(ch)[i] *= gain;
        }

        fadePos += chunk;
        offset  += chunk;

        if (fadePos >= fadeSamples)
        {
            fadePos = 0;
            if (fadePhase == FadePhase::FadingOut)
            {
                resetNewlyMountedPedals(activeSlots, pendingSlots);
                activeSlots    = pendingSlots;
                activeLoopMode = pendingLoopMode;
                fadePhase      = FadePhase::FadingIn;
            }
            else
            {
                fadePhase = FadePhase::Stable;
            }
        }
    }
}

int ModularPedalboard::getLatencySamples(
    const std::array<PedalID, kNumModularSlots>& slots) const noexcept
{
    const auto clean = sanitizeSlots(slots);
    int totalLatency = 0;

    for (const PedalID id : clean)
    {
        if (const auto* pedal = getPedal(id))
            totalLatency += pedal->getLatencySamples();
    }

    return totalLatency + ampStage.getLatencySamples(ampSettings);
}

int ModularPedalboard::getSoloLatencySamples(PedalID id) const noexcept
{
    if (const auto* pedal = getPedal(id))
        return pedal->getLatencySamples();
    return 0;
}

} // namespace BossBD2Sim::DSP
