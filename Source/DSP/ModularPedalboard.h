#pragma once

#include "BossAC2.h"
#include "BossBassDynamics.h"
#include "BossBD2.h"
#include "BossCEB3.h"
#include "BossNS1X.h"
#include "BossGraphicEQ.h"
#include "BossIR2.h"
#include "BossIR200.h"
#include "BossOverdrive.h"
#include "BossOC2.h"
#include "BossRC5.h"
#include "ExtraPedals.h"
#include "BossBP1w.h"
#include "BossCE2w.h"
#include "BossCP1X.h"
#include "BossDC2w.h"
#include "BossDM2w.h"
#include "BossMO2.h"
#include "BossPX1.h"
#include "BossRT2.h"
#include "BossRV6.h"
#include "BossTU3w.h"
#include "BossXS1.h"
#include "Amp/AmpCabStage.h"
#include "IPedalEffect.h"
#include "PedalID.h"

#include <array>
#include <memory>

namespace BossBD2Sim::DSP
{

/**
 * @brief Lock-free modular 8-slot pedalboard managing a fixed pool of all 11 pedal engines.
 *
 * Only pedals mounted in the 8 slots are processed in processBlock() (0% CPU for unmounted pedals).
 * Slot reconfigurations crossfade smoothly (~8 ms) with zero heap allocations on the audio thread.
 */
class ModularPedalboard final
{
public:
    ModularPedalboard();
    ~ModularPedalboard() = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    /** Per-block AMP / CAB / FX LOOP snapshot. Call before process(). */
    void setAmpCabSettings(const AmpCabSettings& settings) noexcept;
    [[nodiscard]] AmpCabStage& getAmpStage() noexcept { return ampStage; }
    [[nodiscard]] const AmpCabStage& getAmpStage() const noexcept { return ampStage; }
    [[nodiscard]] juce::String getUserIRName() const { return ampStage.getCab().getUserIRName(); }

    void setInitialSlots(const std::array<PedalID, kNumModularSlots>& slots) noexcept;
    void process(juce::AudioBuffer<float>& buffer,
                 const std::array<PedalID, kNumModularSlots>& targetSlots);
    void processNamSolo(juce::AudioBuffer<float>& buffer);

    [[nodiscard]] int getLatencySamples(const std::array<PedalID, kNumModularSlots>& slots) const noexcept;
    [[nodiscard]] int getSoloLatencySamples(PedalID id) const noexcept;

    [[nodiscard]] IPedalEffect* getPedal(PedalID id) noexcept;
    [[nodiscard]] const IPedalEffect* getPedal(PedalID id) const noexcept;

    [[nodiscard]] BossTU3w* getTU3w() noexcept { return tu3wPedal; }
    [[nodiscard]] BossXS1*  getXS1()  noexcept { return xs1Pedal; }
    [[nodiscard]] BossCP1X* getCP1X() noexcept { return cp1xPedal; }
    [[nodiscard]] BossMO2*  getMO2()  noexcept { return mo2Pedal; }
    [[nodiscard]] BossBP1w* getBP1w() noexcept { return bp1wPedal; }
    [[nodiscard]] BossBD2*  getBD2()  noexcept { return bd2Pedal; }
    [[nodiscard]] BossPX1*  getPX1()  noexcept { return px1Pedal; }
    [[nodiscard]] BossCE2w* getCE2w() noexcept { return ce2wPedal; }
    [[nodiscard]] BossDC2w* getDC2w() noexcept { return dc2wPedal; }
    [[nodiscard]] BossRT2*  getRT2()  noexcept { return rt2Pedal; }
    [[nodiscard]] BossDM2w* getDM2w() noexcept { return dm2wPedal; }
    [[nodiscard]] BossRV6*  getRV6()  noexcept { return rv6Pedal; }
    [[nodiscard]] BossAC2*  getAC2()  noexcept { return ac2Pedal; }
    [[nodiscard]] BossBC1X* getBC1X() noexcept { return bc1xPedal; }
    [[nodiscard]] BossBB1X* getBB1X() noexcept { return bb1xPedal; }
    [[nodiscard]] BossOC2*  getOC2()  noexcept { return oc2Pedal; }
    [[nodiscard]] BossGEB7* getGEB7() noexcept { return geb7Pedal; }
    [[nodiscard]] BossCEB3* getCEB3() noexcept { return ceb3Pedal; }
    [[nodiscard]] BossNS1X* getNS1X() noexcept { return ns1xPedal; }
    [[nodiscard]] BossGE7*  getGE7()  noexcept { return ge7Pedal; }
    [[nodiscard]] BossIR2*   getIR2()   noexcept { return ir2Pedal; }
    [[nodiscard]] BossIR200* getIR200() noexcept { return ir200Pedal; }
    [[nodiscard]] BossOD1*  getOD1()  noexcept { return od1Pedal; }
    [[nodiscard]] BossSD1*  getSD1()  noexcept { return sd1Pedal; }
    [[nodiscard]] BossSD1w* getSD1w() noexcept { return sd1wPedal; }
    /** Copies the pre-board guitar input into a preallocated buffer (no allocation) for NS-1X 4CM key. */
    void captureKeyInput(const juce::AudioBuffer<float>& input) noexcept;

    [[nodiscard]] const BossTU3w* getTU3w() const noexcept { return tu3wPedal; }
    [[nodiscard]] const BossCP1X* getCP1X() const noexcept { return cp1xPedal; }
    [[nodiscard]] const BossRT2*  getRT2()  const noexcept { return rt2Pedal; }
    [[nodiscard]] const BossRV6*  getRV6()  const noexcept { return rv6Pedal; }
    [[nodiscard]] const BossAC2*  getAC2()  const noexcept { return ac2Pedal; }
    [[nodiscard]] const BossBC1X* getBC1X() const noexcept { return bc1xPedal; }
    [[nodiscard]] const BossBB1X* getBB1X() const noexcept { return bb1xPedal; }
    [[nodiscard]] const BossOC2*  getOC2()  const noexcept { return oc2Pedal; }
    [[nodiscard]] const BossGEB7* getGEB7() const noexcept { return geb7Pedal; }
    [[nodiscard]] const BossCEB3* getCEB3() const noexcept { return ceb3Pedal; }
    [[nodiscard]] const BossNS1X* getNS1X() const noexcept { return ns1xPedal; }
    [[nodiscard]] const BossGE7*  getGE7()  const noexcept { return ge7Pedal; }
    [[nodiscard]] const BossIR2*   getIR2()   const noexcept { return ir2Pedal; }
    [[nodiscard]] const BossIR200* getIR200() const noexcept { return ir200Pedal; }

    [[nodiscard]] ExtraPedal* getExtraPedal(int tableIndex) noexcept { return extraPedals[static_cast<std::size_t>(tableIndex)]; }
    [[nodiscard]] BossRC5& getLooper() noexcept { return *looper; }

private:
    enum class FadePhase
    {
        Stable,
        FadingOut,
        FadingIn
    };

    static std::array<PedalID, kNumModularSlots> sanitizeSlots(
        const std::array<PedalID, kNumModularSlots>& input) noexcept;
    void processSlotConfiguration(juce::AudioBuffer<float>& buffer,
                                  const std::array<PedalID, kNumModularSlots>& slots) noexcept;
    void resetNewlyMountedPedals(const std::array<PedalID, kNumModularSlots>& oldSlots,
                                 const std::array<PedalID, kNumModularSlots>& newSlots) noexcept;

    std::array<std::unique_ptr<IPedalEffect>, kNumPedalModels> pool;

    std::array<ExtraPedal*, kNumExtraPedals> extraPedals {}; // same order as kExtraPedals
    BossRC5* looper = nullptr;
    SendReturnHost* sendReturn = nullptr; // the EX-4
    PedalID inLoop = PedalID::Empty;      // the pedal between its send and its return

    BossTU3w* tu3wPedal = nullptr;
    BossXS1*  xs1Pedal  = nullptr;
    BossCP1X* cp1xPedal = nullptr;
    BossMO2*  mo2Pedal  = nullptr;
    BossBP1w* bp1wPedal = nullptr;
    BossBD2*  bd2Pedal  = nullptr;
    BossPX1*  px1Pedal  = nullptr;
    BossCE2w* ce2wPedal = nullptr;
    BossDC2w* dc2wPedal = nullptr;
    BossRT2*  rt2Pedal  = nullptr;
    BossDM2w* dm2wPedal = nullptr;
    BossRV6*  rv6Pedal  = nullptr;
    BossAC2*  ac2Pedal  = nullptr;
    BossBC1X* bc1xPedal = nullptr;
    BossBB1X* bb1xPedal = nullptr;
    BossOC2*  oc2Pedal  = nullptr;
    BossGEB7* geb7Pedal = nullptr;
    BossCEB3* ceb3Pedal = nullptr;
    BossNS1X* ns1xPedal = nullptr;
    BossGE7*  ge7Pedal  = nullptr;
    BossIR2*   ir2Pedal   = nullptr;
    BossIR200* ir200Pedal = nullptr;
    BossOD1*  od1Pedal  = nullptr;
    BossSD1*  sd1Pedal  = nullptr;
    BossSD1w* sd1wPedal = nullptr;
    juce::AudioBuffer<float> keyInputBuffer;

    std::array<PedalID, kNumModularSlots> activeSlots  = kDefaultModularSlots;
    std::array<PedalID, kNumModularSlots> pendingSlots = kDefaultModularSlots;

    AmpCabStage ampStage;
    AmpCabSettings ampSettings;
    int activeLoopMode  = 0;
    int pendingLoopMode = 0;

    FadePhase fadePhase = FadePhase::Stable;
    int fadeSamples     = 192; // ~4 ms fade-out + ~4 ms fade-in = ~8 ms @ 48 kHz
    int fadePos         = 0;
};

} // namespace BossBD2Sim::DSP
