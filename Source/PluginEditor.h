#pragma once

#include "PluginProcessor.h"
#include "UI/AmpCabPanelComponent.h"
#include "UI/BD2LookAndFeel.h"
#include "UI/FootswitchButton.h"
#include "UI/GraphicEQSliderBank.h"
#include "UI/LibraryDrawerComponent.h"
#include "UI/ModularSlotComponents.h"
#include "UI/PX1Components.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>

namespace BossBD2Sim::UI
{

/**
 * @brief Horizontal recessed 3D metallic toggle switch for Waza Craft S / C voicing.
 */
class WazaToggleSwitch final : public juce::ToggleButton
{
public:
    WazaToggleSwitch()
    {
        setClickingTogglesState(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(false);
    }

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        juce::ignoreUnused(shouldDrawButtonAsDown);
        const auto bounds = getLocalBounds().toFloat().reduced(2.0f);

        g.setColour(juce::Colour(0xff0b0e14));
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(juce::Colour(0x448cb4ff));
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        const bool isCustom = getToggleState();
        const float pinW    = bounds.getWidth() * 0.44f;
        const float pinX    = isCustom ? (bounds.getRight() - pinW - 2.0f) : (bounds.getX() + 2.0f);
        const auto pinRect  = juce::Rectangle<float>(pinX, bounds.getY() + 2.0f, pinW, bounds.getHeight() - 4.0f);

        juce::ColourGradient pinGrad(
            juce::Colour(shouldDrawButtonAsHighlighted ? 0xfff0f4fa : 0xffd8dee8),
            pinRect.getX(), pinRect.getY(),
            juce::Colour(0xff6b7482),
            pinRect.getX(), pinRect.getBottom(),
            false);
        g.setGradientFill(pinGrad);
        g.fillRoundedRectangle(pinRect, 2.5f);

        g.setColour(juce::Colour(0x88000000));
        g.drawRoundedRectangle(pinRect, 2.5f, 0.8f);
    }
};

/**
 * @brief 3-position horizontal Waza Craft switch for CE-2w (S | CE-1 | V).
 */
class CE2wThreeWaySwitch final : public juce::Component
{
public:
    CE2wThreeWaySwitch()
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setWantsKeyboardFocus(false);
    }

    void setModeIndex(int idx) noexcept
    {
        const int clamped = juce::jlimit(0, 2, idx);
        if (modeIndex != clamped)
        {
            modeIndex = clamped;
            repaint();
        }
    }

    std::function<void(int)> onModeSelected;

    void mouseDown(const juce::MouseEvent& e) override
    {
        const float relX  = static_cast<float>(e.x) / static_cast<float>(std::max(1, getWidth()));
        const int clicked = (relX < 0.34f) ? 0 : (relX < 0.67f ? 1 : 2);
        setModeIndex(clicked);
        if (onModeSelected)
            onModeSelected(clicked);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced(2.0f);

        g.setColour(juce::Colour(0xff0b0e14));
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(juce::Colour(0x55ffffff));
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        const float slotW  = (bounds.getWidth() - 4.0f) / 3.0f;
        const float pinX   = bounds.getX() + 2.0f + static_cast<float>(modeIndex) * slotW;
        const auto pinRect = juce::Rectangle<float>(pinX, bounds.getY() + 2.0f, slotW, bounds.getHeight() - 4.0f);

        juce::ColourGradient pinGrad(
            juce::Colour(0xffe8edf5), pinRect.getX(), pinRect.getY(),
            juce::Colour(0xff6b7482), pinRect.getX(), pinRect.getBottom(),
            false);
        g.setGradientFill(pinGrad);
        g.fillRoundedRectangle(pinRect, 2.5f);
        g.setColour(juce::Colour(0x88000000));
        g.drawRoundedRectangle(pinRect, 2.5f, 0.8f);
    }

private:
    int modeIndex = 0;
};

} // namespace BossBD2Sim::UI

class BossBD2AudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         public juce::DragAndDropContainer,
                                         public juce::DragAndDropTarget,
                                         private juce::Timer
{
public:
    explicit BossBD2AudioProcessorEditor(BossBD2SimAudioProcessor& p);
    ~BossBD2AudioProcessorEditor() override;

    void paint(juce::Graphics& g) override;
    void paintOverChildren(juce::Graphics& g) override;
    void resized() override;
    void parentHierarchyChanged() override;

    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;

    bool isInterestedInDragSource(const SourceDetails& dragSourceDetails) override;
    void itemDragMove(const SourceDetails& dragSourceDetails) override;
    void itemDragExit(const SourceDetails& dragSourceDetails) override;
    void itemDropped(const SourceDetails& dragSourceDetails) override;

private:
    void timerCallback() override;
    void configureKnob(juce::Slider& slider, double defaultValue);
    void buildChassisCaches();
    void updatePedalLayoutAndVisibility();
    void updateUtilityBarLabels();
    void showPedalSelectorMenu();
    void showPresetSelectorMenu();
    void showPresetActionsMenu();
    void showSlotMoveMenu(int srcSlotIdx);
    void openSavePresetAsDialog();
    void setLibraryDrawerOpen(bool open, int targetSlot = -1, bool closeAfterSelect = false);
    [[nodiscard]] juce::Rectangle<int> getModularSlotRect(int slotIndex) const noexcept;
    [[nodiscard]] juce::Rectangle<int> getStartupBannerRect() const noexcept { return { 240, 616, 500, 64 }; }
    void syncTopLevelWindowTitle();
    [[nodiscard]] int findSlotAtPoint(juce::Point<int> pt) const noexcept;
    [[nodiscard]] const juce::Image& getChassisCacheForPedal(BossBD2Sim::PedalID id) const noexcept;
    [[nodiscard]] juce::String getActiveReadoutText(int pedalIdx) const;

    BossBD2SimAudioProcessor& audioProcessor;
    BossBD2Sim::UI::BD2LookAndFeel lookAndFeel;

    // Top header - Row 1 (36 px): Board Overview + AMP + Categorized Pedal Selector + Routing/Engine + Library
    juce::TextButton routeChainBtn    { "BOARD (8 SLOTS)" };
    juce::TextButton ampViewBtn       { "AMP" };
    juce::TextButton pedalPrevBtn     { "<" };
    juce::TextButton pedalSelectBtn   { "Select Pedal..." };
    juce::TextButton pedalNextBtn     { ">" };
    juce::TextButton topBypassBtn     { "ACTIVE" };
    juce::TextButton oversamplingBtn  { "OS: 4x" };
    juce::TextButton muteLoopbackBtn  { "IN: MUTED" };
    juce::TextButton libraryToggleBtn { "LIBRARY" };

    // Side navigation arrows in single-pedal mode
    juce::TextButton navPrevPedalBtn { "<" };
    juce::TextButton navNextPedalBtn { ">" };

    // Top header - Row 2 (40 px): Presets v2 + Quick AMP/CAB/FX LOOP pills + Trim
    juce::TextButton presetPrevBtn     { "<" };
    juce::TextButton presetNameBtn     { "Classic Blues" };
    juce::TextButton presetNextBtn     { ">" };
    juce::TextButton presetSaveBtn     { "SAVE" };
    juce::TextButton presetMenuBtn     { "..." };
    juce::TextButton ampTogglePillBtn  { "AMP: OFF" };
    juce::TextButton cabTogglePillBtn  { "CAB: OFF" };
    juce::TextButton fxLoopPillBtn     { "FX LOOP: OFF" };
    juce::Slider inputTrimSlider;
    juce::TextButton trimDownBtn { "-" };
    juce::TextButton trimUpBtn   { "+" };

    // TU-3W Pedal controls
    juce::TextButton tu3wStreamBtn { "STREAM" };
    BossBD2Sim::UI::FootswitchButton tu3wFootswitchButton;

    // XS-1 Poly Shifter Pedal controls
    juce::Slider xs1BalanceSlider;
    juce::Slider xs1ShiftSlider;
    BossBD2Sim::UI::WazaToggleSwitch xs1SwitchModeSwitch;
    BossBD2Sim::UI::CE2wThreeWaySwitch xs1DirectionSwitch;
    BossBD2Sim::UI::FootswitchButton xs1FootswitchButton;

    // CP-1X Pedal controls
    juce::Slider cp1xLevelSlider;
    juce::Slider cp1xAttackSlider;
    juce::Slider cp1xRatioSlider;
    juce::Slider cp1xCompSlider;
    BossBD2Sim::UI::FootswitchButton cp1xFootswitchButton;

    // BP-1W Pedal controls
    juce::Slider bp1wLevelSlider;
    juce::Slider bp1wGainSlider;
    BossBD2Sim::UI::CE2wThreeWaySwitch bp1wModeSwitch;
    BossBD2Sim::UI::FootswitchButton bp1wFootswitchButton;

    // BD-2w Pedal controls (declared before attachments)
    juce::Slider levelSlider;
    juce::Slider gainSlider;
    juce::Slider toneSlider;
    BossBD2Sim::UI::WazaToggleSwitch wazaSwitch;
    BossBD2Sim::UI::FootswitchButton footswitchButton;

    // PX-1 Plugout FX Pedal controls (Top bar PRE/POST + Central 4-screen OLED + 3 Blue Push-Encoders)
    juce::TextButton px1PositionBtn { "PX-1: POST" };
    BossBD2Sim::UI::PX1DisplayComponent px1Display;
    BossBD2Sim::UI::PX1EncoderSlider px1P1Slider;
    BossBD2Sim::UI::PX1EncoderSlider px1P2Slider;
    BossBD2Sim::UI::PX1EncoderSlider px1P3Slider;
    BossBD2Sim::UI::FootswitchButton px1FootswitchButton;

    // CE-2w Pedal controls
    juce::Slider ce2wRateSlider;
    juce::Slider ce2wDepthSlider;
    BossBD2Sim::UI::CE2wThreeWaySwitch ce2wModeSwitch;
    BossBD2Sim::UI::FootswitchButton ce2wFootswitchButton;

    // DM-2w Pedal controls
    juce::Slider dm2wRepeatRateSlider;
    juce::Slider dm2wIntensitySlider;
    juce::Slider dm2wEchoSlider;
    BossBD2Sim::UI::WazaToggleSwitch dm2wModeSwitch;
    BossBD2Sim::UI::FootswitchButton dm2wFootswitchButton;

    // DC-2W Dimension C (Modulation Suite) controls
    BossBD2Sim::UI::WazaToggleSwitch dc2wModeSwitch;
    std::array<juce::TextButton, 4> dc2wModeBtns { {
        juce::TextButton("1"), juce::TextButton("2"), juce::TextButton("3"), juce::TextButton("4")
    } };
    BossBD2Sim::UI::FootswitchButton dc2wFootswitchButton;

    // RT-2 Rotary Ensemble (Modulation Suite) controls
    juce::Slider rt2LevelSlider;
    juce::Slider rt2DriveSlider;
    juce::Slider rt2SlowSlider;
    juce::Slider rt2FastSlider;
    BossBD2Sim::UI::CE2wThreeWaySwitch rt2ModeSwitch;
    juce::TextButton rt2SpeedBtn { "SLOW" };
    BossBD2Sim::UI::FootswitchButton rt2FootswitchButton;

    // MO-2 Multi Overtone (Modulation Suite) controls
    juce::Slider mo2BalanceSlider;
    juce::Slider mo2ToneSlider;
    juce::Slider mo2DetuneSlider;
    juce::Slider mo2ModeSlider;
    BossBD2Sim::UI::FootswitchButton mo2FootswitchButton;

    // RV-6 Digital Reverb controls
    juce::Slider rv6ELevelSlider;
    juce::Slider rv6ToneSlider;
    juce::Slider rv6TimeSlider;
    juce::Slider rv6ModeSlider;
    BossBD2Sim::UI::FootswitchButton rv6FootswitchButton;

    // AC-2 Acoustic Simulator controls
    juce::Slider ac2LevelSlider;
    juce::Slider ac2TopSlider;
    juce::Slider ac2BodySlider;
    juce::Slider ac2ModeSlider;
    BossBD2Sim::UI::FootswitchButton ac2FootswitchButton;

    // BC-1X Bass Comp controls
    juce::Slider bc1xLevelSlider;
    juce::Slider bc1xReleaseSlider;
    juce::Slider bc1xRatioSlider;
    juce::Slider bc1xThresholdSlider;
    BossBD2Sim::UI::FootswitchButton bc1xFootswitchButton;

    // BB-1X Bass Driver controls (4 knobs: LEVEL, BLEND, LOW/HIGH concentric, DRIVE)
    juce::Slider bb1xLevelSlider;
    juce::Slider bb1xBlendSlider;
    juce::Slider bb1xLowSlider;
    juce::Slider bb1xHighSlider;
    juce::Slider bb1xDriveSlider;
    BossBD2Sim::UI::FootswitchButton bb1xFootswitchButton;

    // OC-2 Octave controls (3 knobs: OCT 2, OCT 1, DIRECT LEVEL)
    juce::Slider oc2Oct2Slider;
    juce::Slider oc2Oct1Slider;
    juce::Slider oc2DirectSlider;
    BossBD2Sim::UI::FootswitchButton oc2FootswitchButton;

    // GEB-7 Bass Equalizer controls (7-band + LEVEL reusable fader bank)
    BossBD2Sim::UI::GraphicEQSliderBank geb7SliderBank;
    BossBD2Sim::UI::FootswitchButton geb7FootswitchButton;
    BossBD2Sim::UI::GraphicEQSliderBank ge7SliderBank;
    BossBD2Sim::UI::FootswitchButton ge7FootswitchButton;

    juce::Slider ns1xThresholdSlider;
    juce::Slider ns1xDecaySlider;
    juce::Slider ns1xDampSlider;
    juce::Slider ns1xModeSlider;
    juce::TextButton ns1xKeyButton;
    BossBD2Sim::UI::FootswitchButton ns1xFootswitchButton;

    // CEB-3 Bass Chorus controls (4 knobs: E.LEVEL, LOW FILTER, RATE, DEPTH)
    juce::Slider ceb3ELevelSlider;
    juce::Slider ceb3LowFilterSlider;
    juce::Slider ceb3RateSlider;
    juce::Slider ceb3DepthSlider;
    BossBD2Sim::UI::FootswitchButton ceb3FootswitchButton;

    // APVTS Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tu3wBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> xs1BalanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> xs1ShiftAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> xs1SwitchModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> xs1BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cp1xLevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cp1xAttackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cp1xRatioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> cp1xCompAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cp1xBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bp1wLevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bp1wGainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bp1wBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputTrimAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> wazaModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> px1P1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> px1P2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> px1P3Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> px1BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ce2wRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ce2wDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ce2wBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dm2wRepeatRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dm2wIntensityAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dm2wEchoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dm2wModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dm2wBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dc2wModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dc2wBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rt2LevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rt2DriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rt2SlowAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rt2FastAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rt2BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mo2BalanceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mo2ToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mo2DetuneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mo2ModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mo2BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rv6ELevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rv6ToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rv6TimeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rv6ModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rv6BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ac2LevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ac2TopAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ac2BodyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ac2ModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ac2BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bc1xLevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bc1xReleaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bc1xRatioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bc1xThresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bc1xBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bb1xLevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bb1xBlendAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bb1xLowAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bb1xHighAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bb1xDriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bb1xBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> oc2Oct2Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> oc2Oct1Attachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> oc2DirectAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> oc2BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> geb7BypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ge7BypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ns1xThresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ns1xDecayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ns1xDampAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ns1xModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ns1xKeyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ns1xBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceb3ELevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceb3LowFilterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceb3RateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ceb3DepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ceb3BypassAttachment;

    // Cached 2x Retina studio backgrounds + stepped pedal chassis
    juce::Image tu3wChassisCache;
    juce::Image xs1ChassisCache;
    juce::Image cp1xChassisCache;
    juce::Image bp1wChassisCache;
    juce::Image bd2wChassisCache;
    juce::Image px1ChassisCache;
    juce::Image ce2wChassisCache;
    juce::Image dm2wChassisCache;
    juce::Image dc2wChassisCache;
    juce::Image rt2ChassisCache;
    juce::Image mo2ChassisCache;
    juce::Image rv6ChassisCache;
    juce::Image ac2ChassisCache;
    juce::Image bc1xChassisCache;
    juce::Image bb1xChassisCache;
    juce::Image oc2ChassisCache;
    juce::Image geb7ChassisCache;
    juce::Image ceb3ChassisCache;
    juce::Image ns1xChassisCache;
    juce::Image ge7ChassisCache;

    int lastRoutingMode      = -1;
    bool lastTu3Bypassed     = true;
    bool lastXs1Bypassed     = true;
    bool lastCp1Bypassed     = false;
    bool lastBp1Bypassed     = false;
    bool lastBd2Bypassed     = false;
    bool lastPx1Bypassed     = true;
    bool lastCe2Bypassed     = false;
    bool lastDm2Bypassed     = false;
    float lastCp1GrDb        = 0.0f;
    int lastTu3Note          = -1;
    float lastTu3Cents       = 0.0f;
    bool lastTu3HasSignal    = false;
    int lastTu3DisplayMode   = 0;
    int lastXs1Direction     = 0;
    int lastXs1SwitchMode    = 0;
    int lastBp1Mode          = -1;
    int lastPx1Model         = -1;
    int lastPx1Position      = -1;
    int lastCe2Mode          = -1;
    int lastDm2Mode          = -1;
    int lastDc2wMode         = -1;
    int lastDc2wButton       = -1;
    bool lastDc2wBypassed    = true;
    juce::String lastReadoutDc2w;
    int lastRt2Mode          = -1;
    bool lastRt2SpeedFast    = false;
    bool lastRt2Bypassed     = true;
    float lastRt2HornPhase   = 0.0f;
    float lastRt2DrumPhase   = 0.25f;
    juce::String lastReadoutRt2;
    int lastMo2Mode          = -1;
    bool lastMo2Bypassed     = true;
    juce::String lastReadoutMo2;
    int lastRv6Mode          = -1;
    bool lastRv6Bypassed     = true;
    juce::String lastReadoutRv6;
    int lastAc2Mode          = -1;
    bool lastAc2Bypassed     = true;
    juce::String lastReadoutAc2;
    bool lastBc1xBypassed    = true;
    float lastBc1xGrDb       = 0.0f;
    juce::String lastReadoutBc1x;
    bool lastBb1xBypassed    = true;
    juce::String lastReadoutBb1x;
    bool lastOc2Bypassed     = true;
    juce::String lastReadoutOc2;
    bool lastGeb7Bypassed    = true;
    juce::String lastReadoutGeb7;
    bool lastCeb3Bypassed    = true;
    juce::String lastReadoutCeb3;
    bool lastNs1xBypassed    = true;
    float lastNs1xRedDb      = 0.0f;
    juce::String lastReadoutNs1x;
    bool lastGe7Bypassed     = true;
    juce::String lastReadoutGe7;
    bool lastPresetDirty       = false;
    juce::String lastPresetDisplayText;
    int saveFeedbackTicks      = 0;
    int lastActivePedalCount   = -1;
    int lastOversamplingMode   = -1;
    float lastTrimDb           = 0.0f;
    bool lastStandaloneMuted   = true;
    void updateMuteLoopbackButton(bool force = false);
    juce::Component::SafePointer<juce::AlertWindow> activeSaveDialog;
    juce::String lastReadoutTu3;
    juce::String lastReadoutXs1;
    juce::String lastReadoutCp1;
    juce::String lastReadoutBp1;
    juce::String lastReadoutBd2;
    juce::String lastReadoutPx1;
    juce::String lastReadoutCe2;
    juce::String lastReadoutDm2;

    // Modular 2x4 board slot overlays, collapsible Library drawer & AMP/CAB stage panel
    std::array<std::unique_ptr<BossBD2Sim::UI::EmptySlotCard>, BossBD2Sim::kNumModularSlots> emptySlotCards;
    std::array<std::unique_ptr<BossBD2Sim::UI::SlotHoverBar>, BossBD2Sim::kNumModularSlots>  slotHoverBars;
    BossBD2Sim::UI::LibraryDrawerComponent libraryDrawer;
    BossBD2Sim::UI::AmpCabPanelComponent ampCabPanel;

    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> lastSlotIds {};
    bool ampViewOpen          = false;
    int startupBannerTicks    = 90;
    bool windowTitleSynced    = false;
    bool lastAmpEnabled       = false;
    bool lastCabEnabled       = false;
    int lastFxLoopMode        = 0;
    bool libraryOpen          = false;
    bool closeLibraryOnSelect = false;
    int libraryTargetSlot     = -1;
    int hoveredSlot           = -1;
    int dragHoverSlot         = -1;
    int pendingDragSlot       = -1;
    juce::Point<int> pendingDragStart;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BossBD2AudioProcessorEditor)
};
