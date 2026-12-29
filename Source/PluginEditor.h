#pragma once

#include "PluginProcessor.h"
#include "UpdateChecker.h"
#include "UI/AmpCabPanelComponent.h"
#include "UI/BD2LookAndFeel.h"
#include "UI/BoardQuickEditor.h"
#include "UI/BossSoloHeaderBar.h"
#include "UI/FootswitchButton.h"
#include "UI/GraphicEQSliderBank.h"
#include "UI/LibraryDrawerComponent.h"
#include "UI/PedalSelectorComponent.h"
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

class ProEditBarComponent final : public juce::Component
{
public:
    ProEditBarComponent()
    {
        setInterceptsMouseClicks(true, true);
    }

    void setBpm(double bpm) noexcept
    {
        if (std::abs(bpm - currentBpm) > 0.05)
        {
            currentBpm = bpm;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(juce::Colour(0xf812161e));
        g.fillRoundedRectangle(r, 9.0f);
        g.setColour(juce::Colour(0xff4c78a8));
        g.drawRoundedRectangle(r, 9.0f, 1.4f);

        g.setColour(juce::Colour(0xff84b8ff));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText(juce::String::fromUTF8("AVANÇADO"), 12, 8, 74, 26, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xffb4c2d4));
        g.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        g.drawText(juce::String(currentBpm, 1) + " BPM", 354, 8, 86, 26, juce::Justification::centredLeft, false);
    }

private:
    double currentBpm = 120.0;
};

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
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    bool keyPressed(const juce::KeyPress& key) override;

    bool isInterestedInDragSource(const SourceDetails& dragSourceDetails) override;
    void itemDragMove(const SourceDetails& dragSourceDetails) override;
    void itemDragExit(const SourceDetails& dragSourceDetails) override;
    void dragOperationStarted(const SourceDetails&) override { repaint(); }
    void dragOperationEnded(const SourceDetails&) override { dragGhostId = BossBD2Sim::PedalID::Empty; repaint(); }
    BossBD2Sim::PedalID dragGhostId = BossBD2Sim::PedalID::Empty;
    juce::Point<float> dragGhostPos;
    void itemDropped(const SourceDetails& dragSourceDetails) override;

private:
    void timerCallback() override;
    void configureKnob(juce::Slider& slider, double defaultValue);
    void buildChassisCaches();
    void updatePedalLayoutAndVisibility();
    void updateUtilityBarLabels();
    void showPedalSelectorMenu();
    void showSettingsMenu();
    [[nodiscard]] int nextSoloRouteIndex(int delta) const;
    [[nodiscard]] bool isPedalActive(BossBD2Sim::PedalID id) const;
    void showPresetSelectorMenu();
    void showPresetActionsMenu();
    void showCurrentSongInfo();
    void showSlotMoveMenu(int srcSlotIdx);
    void showIr200MemoryMenu();
    void applyIr200Memory(int memIndex);
    void showIr200AmpMenu();
    void showIr200CabMenu();
    void showNamPedalCaptureMenu(juce::Component* target = nullptr);
    void stepNamPedalCapture(int delta);
    void openSavePresetAsDialog();
    void setLibraryDrawerOpen(bool open, int targetSlot = -1, bool closeAfterSelect = false);
    void setPedalSelectorOpen(bool open);
    [[nodiscard]] juce::Rectangle<int> getModularSlotRect(int slotIndex) const noexcept;
    [[nodiscard]] juce::Rectangle<int> getStartupBannerRect() const noexcept { return { 240, 616, 500, 64 }; }
    void syncTopLevelWindowTitle();
    [[nodiscard]] int findSlotAtPoint(juce::Point<int> pt) const noexcept;
    [[nodiscard]] const juce::Image& getChassisCacheForPedal(BossBD2Sim::PedalID id) const noexcept;
    [[nodiscard]] const juce::Image& getPedalPreviewWithKnobs(BossBD2Sim::PedalID id) const;
    mutable std::array<juce::Image, static_cast<std::size_t>(BossBD2Sim::PedalID::Count)> pedalPreviewWithKnobsCache {};
    [[nodiscard]] juce::String getActiveReadoutText(int pedalIdx) const;

    BossBD2SimAudioProcessor& audioProcessor;
    BossBD2Sim::UI::BD2LookAndFeel lookAndFeel;

    // Top header - Row 1 (36 px): Board Overview + AMP + Categorized Pedal Selector + Routing/Engine + Library
    juce::TextButton routeChainBtn    { "PEDALEIRA" };
    juce::TextButton ampViewBtn       { "AMPS" };
    juce::TextButton pedalPrevBtn     { "<" };
    juce::TextButton pedalSelectBtn   { "Ver um pedal..." };
    juce::TextButton pedalNextBtn     { ">" };
    juce::TextButton topBypassBtn     { "LIGADO" };
    juce::TextButton namQuickBtn      { "NAM" };
    juce::TextButton proEditToggleBtn { "AVANCADO" };
    ProEditBarComponent proEditBar;
    juce::TextButton proEditStereoBtn { "ESTEREO" };
    juce::TextButton proEditSyncBtn   { "SINCRONIA" };
    juce::TextButton proEditSubdivBtn { "1/4" };
    juce::TextButton proEditAmpBtn    { "AMP / CAIXA" };
    std::unique_ptr<juce::FileChooser> namFileChooser;
    juce::TextButton oversamplingBtn  { "OS: 4x" };
    juce::TextButton muteLoopbackBtn  { "ENTRADA: MUDA" };
    juce::TextButton libraryToggleBtn { "+ PEDAIS" };
    juce::TextButton settingsBtn      { "AJUSTES" };

    // Side navigation arrows in single-pedal mode
    juce::TextButton navPrevPedalBtn { "<" };
    juce::TextButton navNextPedalBtn { ">" };

    // Roland Cloud "BOSS Effects Pedals" Solo Control Header Bar
    BossBD2Sim::UI::BossSoloHeaderBar soloHeaderBar;

    // Board view: docked editor for the clicked pedal (see openQuickEditor()).
    BossBD2Sim::UI::BoardQuickEditor quickEditor;
    // Table-driven pedals: one view each, same order as kExtraPedals.
    std::array<std::unique_ptr<BossBD2Sim::UI::ExtraPedalView>, BossBD2Sim::kNumExtraPedals> extraViews;
    mutable std::array<juce::Image, BossBD2Sim::kNumExtraPedals> extraChassisCache; // drawn on first use
    std::array<bool, BossBD2Sim::kNumExtraPedals> lastExtraActive {};
    BossBD2Sim::UI::LooperScreen looperScreen;
    BossBD2Sim::UI::Ex4Screen ex4Screen;
    [[nodiscard]] BossBD2Sim::UI::ExtraPedalView& multiView() const; // the EX-4's
    [[nodiscard]] BossBD2Sim::UI::LooperScreen readLooperScreen() const;
    void updateExtraPedals();
    bool quickEditorOpen = false;
    [[nodiscard]] juce::Rectangle<float> getQuickDisplayArea() const;
    void openQuickEditor(BossBD2Sim::PedalID id);
    void closeQuickEditor();
    // One board size while the editor is open, whatever pedal it shows, so the board never
    // jumps when switching pedals, opening the library or replacing a pedal.
    [[nodiscard]] float boardPedalScale() const noexcept { return quickEditorOpen ? 0.25f : 0.38f; }
    int quickEditorSlot = -1;
    juce::Time lastJackToggleTime; // board slot of the pedal in the editor; follows a replacement

    // Top header - Row 2 (40 px): Presets v2 + Quick AMP/CAB/FX LOOP pills + Trim
    juce::TextButton presetPrevBtn     { "<" };
    juce::TextButton presetNameBtn     { "Preset" };
    juce::TextButton presetNextBtn     { ">" };
    juce::TextButton presetSaveBtn     { "SALVAR" };
    juce::TextButton presetMenuBtn     { "..." };
    juce::TextButton cleanResetBtn     { "ZERAR" };
    juce::TextButton updateAvailableBtn { "ATUALIZAR" };
    juce::TextButton ampTogglePillBtn  { "AMP: DESLIGADO" };
    juce::TextButton cabTogglePillBtn  { "CAIXA: DESLIGADA" };
    juce::TextButton fxLoopPillBtn     { "LOOP DE EFEITOS: DESLIGADO" };
    juce::Slider inputTrimSlider;
    juce::Slider outputGainSlider;
    juce::TextButton trimDownBtn { "-" };
    juce::TextButton trimUpBtn   { "+" };

    // TU-3W Pedal controls
    struct Tu3wTactileButton final : public juce::Button, private juce::Timer
    {
        explicit Tu3wTactileButton(bool isLeftButton)
            : juce::Button(isLeftButton ? "STREAM/CENT" : "MODE"), leftSide(isLeftButton) {}

        std::function<void()> onLongPress;

        void mouseDown(const juce::MouseEvent& e) override
        {
            longPressFired = false;
            if (onLongPress != nullptr)
                startTimer(950);
            juce::Button::mouseDown(e);
        }

        void mouseUp(const juce::MouseEvent& e) override
        {
            stopTimer();
            if (longPressFired)
            {
                // Suppress normal click after press-and-hold
                setState(buttonNormal);
                return;
            }
            juce::Button::mouseUp(e);
        }

        void paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
        {
            const auto b = getLocalBounds().toFloat().reduced(1.0f);
            const float tilt = leftSide ? -0.10f : 0.10f;
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::rotation(tilt, b.getCentreX(), b.getCentreY()));

            const auto pill = b.reduced(1.0f, 3.0f);
            g.setColour(juce::Colour(0x88000000));
            g.fillRoundedRectangle(pill.translated(0.0f, shouldDrawButtonAsDown ? 0.5f : 1.8f), pill.getHeight() * 0.45f);

            const juce::Colour topCol(shouldDrawButtonAsDown ? 0xff1e2229 : (shouldDrawButtonAsHighlighted ? 0xff343a46 : 0xff282d36));
            const juce::Colour botCol(shouldDrawButtonAsDown ? 0xff0f1116 : 0xff13161c);
            juce::ColourGradient grad(topCol, pill.getX(), pill.getY(), botCol, pill.getX(), pill.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(pill, pill.getHeight() * 0.45f);

            g.setColour(juce::Colour(shouldDrawButtonAsHighlighted ? 0x66ffffff : 0x38ffffff));
            g.drawRoundedRectangle(pill, pill.getHeight() * 0.45f, 1.0f);
        }

    private:
        void timerCallback() override
        {
            stopTimer();
            longPressFired = true;
            if (onLongPress)
                onLongPress();
        }

        bool leftSide       = true;
        bool longPressFired = false;
    };

    Tu3wTactileButton tu3wStreamBtn { true };
    Tu3wTactileButton tu3wModeBtn   { false };
    juce::TextButton  tu3wPitchBtn  { "" };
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
    juce::TextButton px1PositionBtn { "PX-1: DEPOIS" };
    BossBD2Sim::UI::PX1DisplayComponent px1Display;
    BossBD2Sim::UI::PX1DisplayComponent px1QuickDisplay;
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
    juce::TextButton rt2SpeedBtn { "LENTO" };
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

    // IR-2 Amp & Cabinet controls (TYPE 11-pos + 3 concentric knobs: GAIN/LEVEL, AMBIENCE/BASS, MIDDLE/TREBLE + CH A/B)
    juce::Slider ir2TypeSlider;
    juce::Slider ir2LevelSlider;
    juce::Slider ir2GainSlider;
    juce::Slider ir2BassSlider;
    juce::Slider ir2AmbienceSlider;
    juce::Slider ir2TrebleSlider;
    juce::Slider ir2MiddleSlider;
    juce::TextButton ir2ChannelButton;
    BossBD2Sim::UI::FootswitchButton ir2FootswitchButton;

    // OD-1 OverDrive controls (LEVEL, OVER DRIVE)
    juce::Slider od1LevelSlider;
    juce::Slider od1DriveSlider;
    BossBD2Sim::UI::FootswitchButton od1FootswitchButton;

    // SD-1 Super OverDrive controls (LEVEL, TONE, DRIVE)
    juce::Slider sd1LevelSlider;
    juce::Slider sd1ToneSlider;
    juce::Slider sd1DriveSlider;
    BossBD2Sim::UI::FootswitchButton sd1FootswitchButton;

    // SD-1W Super OverDrive Waza Craft controls (S/C switch + LEVEL, TONE, DRIVE)
    BossBD2Sim::UI::WazaToggleSwitch sd1wModeSwitch;
    juce::Slider sd1wLevelSlider;
    juce::Slider sd1wToneSlider;
    juce::Slider sd1wDriveSlider;
    BossBD2Sim::UI::FootswitchButton sd1wFootswitchButton;

    // IR-200 Amp & Dual IR Cabinet controls (8 Guitar + 3 Bass amps, Dual IR, 3-band EQ, Ambience)
    juce::Slider ir200AmpSlider;
    juce::Slider ir200CabSlider;
    juce::TextButton ir200AmbButton;
    juce::TextButton ir200MenuButton;
    juce::TextButton ir200ExitButton;
    BossBD2Sim::UI::FootswitchButton ir200MemSwitch;
    juce::Slider ir200GainSlider;
    juce::Slider ir200LevelSlider;
    juce::Slider ir200BassSlider;
    juce::Slider ir200MiddleSlider;
    juce::Slider ir200TrebleSlider;
    juce::Slider ir200AmbienceSlider;
    juce::Slider ir200IrMixSlider;
    BossBD2Sim::UI::FootswitchButton ir200FootswitchButton;
    std::unique_ptr<juce::FileChooser> ir200FileChooser;

    // NAM-1 Neural Amp Modeler dedicated pedal controls
    juce::Slider namPedalInputSlider;
    juce::Slider namPedalOutputSlider;
    juce::Slider namPedalBassSlider;
    juce::Slider namPedalMidSlider;
    juce::Slider namPedalTrebleSlider;
    juce::TextButton namPedalPrevBtn   { "<" };
    juce::TextButton namPedalLoadBtn   { "CARREGAR .NAM" };
    juce::TextButton namPedalNextBtn   { ">" };
    juce::TextButton namPedalGateBtn   { "GATE" };
    juce::TextButton namPedalEqBtn     { "EQ" };
    BossBD2Sim::UI::FootswitchButton namPedalFootswitchButton;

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
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputGainAttachment;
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

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2TypeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2GainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2LevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2BassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2MiddleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2TrebleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir2AmbienceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ir2ChannelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ir2BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> od1LevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> od1DriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> od1BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sd1LevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sd1ToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sd1DriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sd1BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sd1wLevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sd1wToneAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sd1wDriveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sd1wModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sd1wBypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200AmpAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200CabAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200GainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200LevelAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200BassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200MiddleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200TrebleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200AmbienceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ir200IrMixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ir200BypassAttachment;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> namPedalInputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> namPedalOutputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> namPedalBassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> namPedalMidAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> namPedalTrebleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> namPedalGateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> namPedalEqAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> namPedalEnableAttachment;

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
    juce::Image ir2ChassisCache;
    juce::Image od1ChassisCache;
    juce::Image sd1ChassisCache;
    juce::Image sd1wChassisCache;
    juce::Image ir200ChassisCache;
    juce::Image namChassisCache;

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
    int lastTu3MidiNote      = -1;
    float lastTu3Cents       = 0.0f;
    bool lastTu3HasSignal    = false;
    int lastTu3DisplayMode   = 0;
    int lastTu3TuningMode    = 0;
    int lastTu3RefPitch      = 440;
    bool lastTu3HighBright   = false;
    float tu3wStreamPhase    = 0.0f;
    int tu3wModeOverlayFrames = 0;
    int tu3wPitchCalibFrames  = 0;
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
    int lastIr2Type          = 5;
    bool lastIr2ChannelB     = false;
    bool lastIr2Bypassed     = true;
    juce::String lastReadoutIr2;
    bool lastOd1Bypassed     = true;
    juce::String lastReadoutOd1;
    bool lastSd1Bypassed     = true;
    juce::String lastReadoutSd1;
    int lastSd1wMode         = 0;
    bool lastSd1wBypassed    = true;
    juce::String lastReadoutSd1w;
    int ir200MemoryIndex     = 6; // 0..31 -> 001..032 (default 007 BRITISH STACK 1)
    int lastIr200AmpType     = 6;
    int lastIr200AmbType     = 0;
    int lastIr200CabA        = 151;
    int lastIr200CabB        = 151;
    int ir200LcdPage         = 0; // 0=Play, 1=EQ Curve, 2=Dual IR, 3=Ambience
    bool lastIr200Bypassed   = true;
    juce::String lastReadoutIr200;
    bool lastNamPedalBypassed = true;
    bool lastNamGateOn        = false;
    bool lastNamEqOn          = false;
    float lastNamInMeter      = 0.0f;
    float lastNamOutMeter     = 0.0f;
    juce::String lastNamCaptureName;
    juce::String lastReadoutNam;
    bool lastPresetDirty       = false;
    juce::String lastPresetDisplayText;
    int saveFeedbackTicks      = 0;
    int lastActivePedalCount   = -1;
    int lastOversamplingMode   = -1;
    float lastTrimDb           = 0.0f;
    float lastOutputGainDb     = 0.0f;
    BossBD2Sim::UI::MeterBallistics inputMeter, outputMeter;
    bool lastMeterMuted        = false;
    bool lastStandaloneMuted   = true;
    bool proEditOpen           = false;
    bool lastStereoMono        = false;
    bool lastTempoSync         = false;
    int lastTempoSubdiv        = 0;
    double lastDisplayedBpm    = 120.0;
    // Top bar wells, in the editor's 980-wide logical space. Painting and repainting share them, so a
    // well that moves cannot leave its live value outside the redrawn area.
    inline static const juce::Rectangle<float> kHeaderMeterWell { 338.0f, 44.0f, 262.0f, 26.0f };
    inline static const juce::Rectangle<float> kHeaderOutPill   { 610.0f, 44.0f, 112.0f, 26.0f };
    inline static const juce::Rectangle<float> kHeaderTrimPill  { 732.0f, 44.0f, 144.0f, 26.0f };
    void repaintHeaderArea(juce::Rectangle<float> logicalArea);

    void updateMuteLoopbackButton(bool force = false);
    void showIr2TypeMenu();
    void selectCompareSlot(int slot);
    void copyCompareSlot();
    void captureUndoSnapshotIfChanged(bool forceImmediate = false);
    void performUndo();
    void performRedo();
    void showSoloHeaderMenu();
    void syncSoloHeaderBar();
    void triggerUpdateCheck(bool manualUserTrigger);

    BossBD2Sim::UpdateInfo latestUpdateInfo;

    // Solo A/B Compare + Undo/Redo snapshot history
    int soloCompareSlot = 0;
    std::array<juce::ValueTree, 2> compareSlots;
    std::array<bool, 2> compareSlotValid { false, false };
    std::vector<juce::ValueTree> undoHistory;
    int undoHistoryIndex = -1;
    juce::String lastUndoFingerprint;
    bool suppressUndoCapture = false;
    int undoIdleTicks = 0;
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
    // Transparent layer over the board while the library or the pedal selector is open: a
    // click on the board closes the overlay (and opens that pedal's editor) instead of
    // reaching the pedal's own switches underneath.
    struct OverlayClickCatcher final : public juce::Component
    {
        OverlayClickCatcher() { setInterceptsMouseClicks(true, false); }
        std::function<void(juce::Point<float>)> onClick;
        void mouseUp(const juce::MouseEvent& e) override
        {
            if (!e.mouseWasDraggedSinceMouseDown() && onClick != nullptr)
                onClick(getBoundsInParent().getPosition().toFloat() + e.position);
        }
    };
    OverlayClickCatcher overlayCatcher;
    juce::TextButton infoBtn { "i" };
    void tagControl(juce::Component& comp, const juce::String& paramId);
    juce::String currentValueText(const juce::String& paramId) const;
    static bool loadTipsEnabled();
    static void saveTipsEnabled(bool on);
    void styleInfoButton();
    void updateOverlayCatcher();
    void handleOverlayClick(juce::Point<int> logicalPt);
    BossBD2Sim::UI::LibraryDrawerComponent libraryDrawer;
    BossBD2Sim::UI::PedalSelectorComponent pedalSelector;
    BossBD2Sim::UI::AmpCabPanelComponent ampCabPanel;
    // Tooltip balloon that fades in rather than popping up.
    struct FadingTooltipWindow final : public juce::TooltipWindow
    {
        using juce::TooltipWindow::TooltipWindow;
        bool tipsEnabled = true;
        std::function<juce::String(const juce::String&)> valueFor;

        // Off switch, and the control's current value as a last line.
        juce::String getTipFor(juce::Component& c) override
        {
            if (!tipsEnabled)
                return {};
            auto tip = juce::TooltipWindow::getTipFor(c);
            if (auto* lf = dynamic_cast<BossBD2Sim::UI::BD2LookAndFeel*>(&getLookAndFeel()))
            {
                lf->tipAnchor = getLocalArea(&c, c.getLocalBounds()) + getPosition(); // same space as the tip's bounds
                auto* top = c.getTopLevelComponent();
                lf->tipArea = getLocalArea(top, top->getLocalBounds()) + getPosition();
            }
            const auto id = c.getProperties().getWithDefault("paramId", {}).toString();
            if (tip.isNotEmpty() && id.isNotEmpty() && valueFor != nullptr)
            {
                const auto v = valueFor(id);
                if (v.isNotEmpty())
                    tip << "\nAgora: " << v;
            }
            return tip;
        }
        void visibilityChanged() override
        {
            juce::TooltipWindow::visibilityChanged();
            if (!isVisible())
                return;
            toFront(false);
            setAlpha(0.0f);
            juce::Component::SafePointer<juce::Component> safe(this);
            for (int i = 1; i <= 6; ++i)
                ::juce::Timer::callAfterDelay(16 * i, [safe, i] { if (safe != nullptr) safe->setAlpha(static_cast<float>(i) / 6.0f); });
        }
    };
    // Own little window above everything (the editor paints its dimming over its children).
    FadingTooltipWindow tooltipWindow { nullptr, 350 };

    std::array<BossBD2Sim::PedalID, BossBD2Sim::kNumModularSlots> lastSlotIds {};
    bool ampViewOpen          = false;
    int startupBannerTicks    = 90;
    bool windowTitleSynced    = false;
    bool lastAmpEnabled       = false;
    bool lastCabEnabled       = false;
    int lastFxLoopMode        = 0;
    bool libraryOpen          = false;
    bool closeLibraryOnSelect = false;
    BossBD2Sim::PedalID hoveredLibraryPedal = BossBD2Sim::PedalID::Empty;
    int hoveredLibraryCardY   = 0;
    float libraryBalloonAnim  = 0.0f;
    bool pedalSelectorOpen    = false;
    BossBD2Sim::PedalID hoveredSelectorPedal = BossBD2Sim::PedalID::Empty;
    int hoveredSelectorCardY  = 0;
    float selectorBalloonAnim = 0.0f;
    int libraryTargetSlot     = -1;
    int hoveredSlot           = -1;
    int dragHoverSlot         = -1;
    int pendingDragSlot       = -1;
    juce::Point<int> pendingDragStart;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BossBD2AudioProcessorEditor)
};
