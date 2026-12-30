cmake_minimum_required(VERSION 3.22)

project(BossBD2Sim VERSION 2.3.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment target" FORCE)
    set(BOSS_PLUGIN_FORMATS AU VST3 Standalone)
else()
    set(BOSS_PLUGIN_FORMATS VST3 Standalone)
endif()

option(BOSS_COPY_PLUGIN_AFTER_BUILD "Copy built plugins to system plugin directories" ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE)

set(NAM_CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/NeuralAmpModelerCore")
if(NOT EXISTS "${NAM_CORE_DIR}/NAM/dsp.cpp")
    FetchContent_Declare(
        NeuralAmpModelerCoreSrc
        GIT_REPOSITORY https://github.com/sdatkinson/NeuralAmpModelerCore.git
        GIT_TAG        0b3d3c97b0859a3a8c92a8628c4dd89a25eb5842
        GIT_SUBMODULES_RECURSE TRUE
    )
    FetchContent_Populate(NeuralAmpModelerCoreSrc)
    set(NAM_CORE_DIR "${neuralampmodelercoresrc_SOURCE_DIR}")
endif()

add_library(NeuralAmpModelerCore OBJECT
    ${NAM_CORE_DIR}/NAM/activations.cpp
    ${NAM_CORE_DIR}/NAM/container.cpp
    ${NAM_CORE_DIR}/NAM/conv1d.cpp
    ${NAM_CORE_DIR}/NAM/convnet.cpp
    ${NAM_CORE_DIR}/NAM/dsp.cpp
    ${NAM_CORE_DIR}/NAM/get_dsp.cpp
    ${NAM_CORE_DIR}/NAM/linear.cpp
    ${NAM_CORE_DIR}/NAM/lstm.cpp
    ${NAM_CORE_DIR}/NAM/nam_file.cpp
    ${NAM_CORE_DIR}/NAM/ring_buffer.cpp
    ${NAM_CORE_DIR}/NAM/sequential.cpp
    ${NAM_CORE_DIR}/NAM/util.cpp
    ${NAM_CORE_DIR}/NAM/wav.cpp
    ${NAM_CORE_DIR}/NAM/wavenet/a2_fast.cpp
    ${NAM_CORE_DIR}/NAM/wavenet/model.cpp
    ${NAM_CORE_DIR}/NAM/wavenet/slimmable.cpp
)

# Linked into shared plugin modules (VST3/AU), so it must be position independent.
set_target_properties(NeuralAmpModelerCore PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_include_directories(NeuralAmpModelerCore
    PUBLIC
        ${NAM_CORE_DIR}
        ${NAM_CORE_DIR}/Dependencies/eigen
        ${NAM_CORE_DIR}/Dependencies/nlohmann
)

target_compile_definitions(NeuralAmpModelerCore
    PUBLIC
        NAM_SAMPLE_FLOAT=1
        NAM_ENABLE_A2_FAST=1
)

if(MSVC)
    target_compile_options(NeuralAmpModelerCore
        PRIVATE
            /O2
            /W0
            /bigobj
    )
    target_compile_definitions(NeuralAmpModelerCore
        PUBLIC
            NOMINMAX
            _USE_MATH_DEFINES
    )
else()
    target_compile_options(NeuralAmpModelerCore
        PRIVATE
            -O3
            -Wno-unused-parameter
            -Wno-sign-conversion
            -Wno-shadow
    )
endif()

juce_add_plugin(BossBD2Sim
    COMPANY_NAME "JuniorAlmeidaAudio"
    PLUGIN_MANUFACTURER_CODE JAAu
    PLUGIN_CODE BD2S
    FORMATS ${BOSS_PLUGIN_FORMATS}
    PRODUCT_NAME "JP"
    COPY_PLUGIN_AFTER_BUILD ${BOSS_COPY_PLUGIN_AFTER_BUILD}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "O JP precisa acessar a entrada de audio para processar sua guitarra."
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/AppIcon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/AppIcon.png"
)

target_sources(BossBD2Sim
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Presets/PresetManager.cpp
        Source/Presets/PresetManager.h
        Source/Presets/SongPresets.cpp
        Source/Presets/SongPresets.h
        Source/Presets/SongPresetList.inc
        Source/Presets/BassSongPresetList.inc
        Source/UI/BD2LookAndFeel.cpp
        Source/UI/BD2LookAndFeel.h
        Source/UI/BoardQuickEditor.h
        Source/UI/ExtraPedalUI.h
    Source/UI/LooperLcd.h
    Source/UI/LooperUI.h
        Source/UI/PtBR.h
        Source/UI/CaseTextures.h
        Source/UI/JLogo.h
        Source/UI/LevelMeter.h
        Source/UI/AmpCabPanelComponent.h
        Source/UI/FootswitchButton.h
        Source/UI/GraphicEQSliderBank.h
        Source/UI/LibraryDrawerComponent.h
        Source/UI/ModularSlotComponents.h
        Source/UI/PX1Components.h
        Source/DSP/Amp/AmpDsp.h
        Source/DSP/Amp/IAmpModel.h
        Source/DSP/Amp/BossKatanaAmp.cpp
        Source/DSP/Amp/BossKatanaAmp.h
        Source/DSP/Amp/RolandJC120Amp.cpp
        Source/DSP/Amp/RolandJC120Amp.h
        Source/DSP/Amp/BossAcousticAmps.cpp
        Source/DSP/Amp/BossAcousticAmps.h
        Source/DSP/Amp/BossKatanaBassAmp.cpp
        Source/DSP/Amp/BossKatanaBassAmp.h
        Source/DSP/Amp/CabProcessor.cpp
        Source/DSP/Amp/CabProcessor.h
        Source/DSP/Amp/NamProcessor.cpp
        Source/DSP/Amp/NamProcessor.h
        Source/DSP/Amp/AmpCabStage.cpp
        Source/DSP/Amp/AmpCabStage.h
        Source/DSP/ModularPedalboard.cpp
        Source/DSP/ModularPedalboard.h
        Source/DSP/PedalID.h
        Source/DSP/LoudnessTrim.h
        Source/DSP/LoudnessTables.h
        Source/DSP/OutputLimiter.h
        Source/DSP/ExtraPedalSpecs.h
        Source/DSP/ExtraPedals.cpp
        Source/DSP/ExtraPedals.h
        Source/DSP/ExtraPedalParts.h
        Source/DSP/TimeModPedals.cpp
        Source/DSP/EX4.cpp
        Source/DSP/EX4Extra.cpp
        Source/DSP/FxCatalog.h
        Source/DSP/BossRC5.cpp
        Source/DSP/BossRC5.h
        Source/DSP/LooperRhythms.h
    Source/Presets/LoopMemories.h
        Source/DSP/SpliceShifter.h
        Source/DSP/BossAC2.cpp
        Source/DSP/BossAC2.h
        Source/DSP/BossBassDynamics.cpp
        Source/DSP/BossBassDynamics.h
        Source/DSP/BossCEB3.cpp
        Source/DSP/BossCEB3.h
        Source/DSP/BossNS1X.cpp
        Source/DSP/BossNS1X.h
        Source/DSP/BossGraphicEQ.cpp
        Source/DSP/BossGraphicEQ.h
        Source/DSP/BossIR2.cpp
        Source/DSP/BossIR2.h
        Source/DSP/BossIR200.cpp
        Source/DSP/BossIR200.h
        Source/DSP/BossOverdrive.cpp
        Source/DSP/BossOverdrive.h
        Source/DSP/BossOC2.cpp
        Source/DSP/BossOC2.h
        Source/DSP/BossTU3w.cpp
        Source/DSP/BossTU3w.h
        Source/DSP/BossXS1.cpp
        Source/DSP/BossXS1.h
        Source/DSP/BossCP1X.cpp
        Source/DSP/BossCP1X.h
        Source/DSP/BossBP1w.cpp
        Source/DSP/BossBP1w.h
        Source/DSP/BossPX1.cpp
        Source/DSP/BossPX1.h
        Source/DSP/BossBD2.cpp
        Source/DSP/BossBD2.h
        Source/DSP/BossCE2w.cpp
        Source/DSP/BossCE2w.h
        Source/DSP/BossDC2w.cpp
        Source/DSP/BossDC2w.h
        Source/DSP/BossMO2.cpp
        Source/DSP/BossMO2.h
        Source/DSP/BossRT2.cpp
        Source/DSP/BossRT2.h
        Source/DSP/BossRV6.cpp
        Source/DSP/BossRV6.h
        Source/DSP/BossDM2w.cpp
        Source/DSP/BossDM2w.h
        Source/DSP/PedalboardChain.cpp
        Source/DSP/PedalboardChain.h
        Source/DSP/AnalogModels.h
        Source/DSP/IPedalEffect.h
)

target_include_directories(BossBD2Sim
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(BossBD2Sim
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        BOSS_BUILD_CODENAME="Pedaleira completa - 46 pedais - IR-200 - NAM-1"
)

if(MSVC)
    target_compile_options(BossBD2Sim PRIVATE /utf-8 /bigobj /wd4100 /wd4244 /wd4305 /wd4458)
endif()

target_link_libraries(BossBD2Sim
    PRIVATE
        NeuralAmpModelerCore
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(TARGET BossBD2Sim_Standalone)
    target_sources(BossBD2Sim_Standalone PRIVATE Source/StandaloneMuteBridge.cpp)
    target_link_libraries(BossBD2Sim_Standalone PRIVATE NeuralAmpModelerCore)
endif()
if(TARGET BossBD2Sim_AU)
    target_link_libraries(BossBD2Sim_AU PRIVATE NeuralAmpModelerCore)
endif()
if(TARGET BossBD2Sim_VST3)
    target_link_libraries(BossBD2Sim_VST3 PRIVATE NeuralAmpModelerCore)
endif()

# --- Automated DSP Test Suite (CTest) ---
enable_testing()

add_executable(BossBD2Tests
    Tests/DSPTests.cpp
    Source/Presets/PresetManager.cpp
    Source/Presets/PresetManager.h
    Source/Presets/SongPresets.cpp
    Source/Presets/SongPresets.h
    Source/DSP/Amp/AmpDsp.h
    Source/DSP/Amp/IAmpModel.h
    Source/DSP/Amp/BossKatanaAmp.cpp
    Source/DSP/Amp/BossKatanaAmp.h
    Source/DSP/Amp/RolandJC120Amp.cpp
    Source/DSP/Amp/RolandJC120Amp.h
    Source/DSP/Amp/BossAcousticAmps.cpp
    Source/DSP/Amp/BossAcousticAmps.h
    Source/DSP/Amp/BossKatanaBassAmp.cpp
    Source/DSP/Amp/BossKatanaBassAmp.h
    Source/DSP/Amp/CabProcessor.cpp
    Source/DSP/Amp/CabProcessor.h
    Source/DSP/Amp/NamProcessor.cpp
    Source/DSP/Amp/NamProcessor.h
    Source/DSP/Amp/AmpCabStage.cpp
    Source/DSP/Amp/AmpCabStage.h
    Source/DSP/ModularPedalboard.cpp
    Source/DSP/ModularPedalboard.h
    Source/DSP/PedalID.h
    Source/DSP/ExtraPedalSpecs.h
    Source/DSP/ExtraPedals.cpp
    Source/DSP/ExtraPedals.h
    Source/DSP/TimeModPedals.cpp
    Source/DSP/EX4.cpp
    Source/DSP/EX4Extra.cpp
    Source/DSP/BossRC5.cpp
    Source/DSP/BossRC5.h
    Source/DSP/LooperRhythms.h
    Source/Presets/LoopMemories.h
    Source/DSP/SpliceShifter.h
    Source/DSP/BossAC2.cpp
    Source/DSP/BossAC2.h
    Source/DSP/BossBassDynamics.cpp
    Source/DSP/BossBassDynamics.h
    Source/DSP/BossCEB3.cpp
    Source/DSP/BossCEB3.h
    Source/DSP/BossNS1X.cpp
    Source/DSP/BossNS1X.h
    Source/DSP/BossGraphicEQ.cpp
    Source/DSP/BossGraphicEQ.h
    Source/DSP/BossIR2.cpp
    Source/DSP/BossIR2.h
    Source/DSP/BossIR200.cpp
    Source/DSP/BossIR200.h
    Source/DSP/BossOverdrive.cpp
    Source/DSP/BossOverdrive.h
    Source/DSP/BossOC2.cpp
    Source/DSP/BossOC2.h
    Source/DSP/BossTU3w.cpp
    Source/DSP/BossTU3w.h
    Source/DSP/BossXS1.cpp
    Source/DSP/BossXS1.h
    Source/DSP/BossCP1X.cpp
    Source/DSP/BossCP1X.h
    Source/DSP/BossBP1w.cpp
    Source/DSP/BossBP1w.h
    Source/DSP/BossPX1.cpp
    Source/DSP/BossPX1.h
    Source/DSP/BossBD2.cpp
    Source/DSP/BossBD2.h
    Source/DSP/BossCE2w.cpp
    Source/DSP/BossCE2w.h
    Source/DSP/BossDC2w.cpp
    Source/DSP/BossDC2w.h
    Source/DSP/BossMO2.cpp
    Source/DSP/BossMO2.h
    Source/DSP/BossRT2.cpp
    Source/DSP/BossRT2.h
    Source/DSP/BossRV6.cpp
    Source/DSP/BossRV6.h
    Source/DSP/BossDM2w.cpp
    Source/DSP/BossDM2w.h
    Source/DSP/PedalboardChain.cpp
    Source/DSP/PedalboardChain.h
    Source/DSP/AnalogModels.h
    Source/DSP/IPedalEffect.h
)

target_include_directories(BossBD2Tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(BossBD2Tests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=0
        BOSS_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(BossBD2Tests
    PRIVATE
        NeuralAmpModelerCore
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_audio_basics
        juce::juce_core
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(BossBD2Tests PRIVATE /utf-8 /bigobj /wd4100 /wd4244 /wd4305 /wd4458)
endif()

add_test(NAME BossBD2DSPTests COMMAND BossBD2Tests)
