cmake_minimum_required(VERSION 3.22)

# MSVC C++ runtime linked statically (/MT): the plugin does not need the
# "Visual C++ Redistributable" on the target PC.
# Must be set before project() to apply to every target, JUCE included.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(WaveSketch VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "WaveSketch se compile uniquement en 64 bits (utilise -A x64).")
endif()

# --- JUCE ---------------------------------------------------------------------
# Fetched automatically at configure time, pinned to an exact version.
# To avoid the download, point to a local copy with
#   -DFETCHCONTENT_SOURCE_DIR_JUCE=C:/path/to/JUCE
include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.5
    GIT_SHALLOW    TRUE
    GIT_PROGRESS   TRUE)
FetchContent_MakeAvailable(JUCE)

# --- Plugin -------------------------------------------------------------------
juce_add_plugin(WaveSketch
    COMPANY_NAME                "WaveSketch Audio"
    PLUGIN_MANUFACTURER_CODE    Wskt
    PLUGIN_CODE                 Wvsk
    PRODUCT_NAME                "WaveSketch"
    BUNDLE_ID                   com.wavesketchaudio.wavesketch
    DESCRIPTION                 "Wavetable synth with a hand-drawn waveform"
    FORMATS                     VST3 Standalone
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    VST3_CATEGORIES             "Instrument" "Synth"
    # No automatic copy into C:\Program Files\Common Files\VST3:
    # that folder is protected and would require building as administrator.
    COPY_PLUGIN_AFTER_BUILD     FALSE)

# All the plugin code, compiled into the plugin AND into the tests (which also check
# saving/restoring the complete processor).
set(WAVESKETCH_SOURCES
    Source/dsp/Wavetable.cpp
    Source/dsp/WaveShapes.cpp
    Source/dsp/WaveformOps.cpp
    Source/dsp/Voice.cpp
    Source/dsp/SynthEngine.cpp
    Source/model/WaveformState.cpp
    Source/model/Presets.cpp
    Source/i18n/Strings.cpp
    Source/Parameters.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Theme.cpp
    Source/ui/Sketch.cpp
    Source/ui/IconButton.cpp
    Source/ui/UiSettings.cpp
    Source/ui/UiResources.cpp
    Source/ui/WaveformEditor.cpp)

target_sources(WaveSketch PRIVATE ${WAVESKETCH_SOURCES})

# Standalone app: our own application (borderless window, only the sheet is visible)
# instead of the one provided by JUCE.
target_sources(WaveSketch PRIVATE Source/StandaloneApp.cpp)
target_compile_definitions(WaveSketch PUBLIC JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

# Resources embedded in the plugin (no file to install next to it): the handwritten font.
juce_add_binary_data(WaveSketchData
    HEADER_NAME BinaryData.h
    NAMESPACE   BinaryData
    SOURCES     Resources/fonts/WaveSketchHand-Regular.ttf
                Resources/fonts/WaveSketchHand2-Regular.ttf)

target_include_directories(WaveSketch PRIVATE Source)

target_compile_definitions(WaveSketch
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

# Source files are UTF-8 (accents in the UI texts).
target_compile_options(WaveSketch PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(WaveSketch
    PRIVATE
        WaveSketchData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# --- Tests --------------------------------------------------------------------
# Console program that checks the audio logic. Run by build.bat through CTest.
enable_testing()

juce_add_console_app(WaveSketchTests PRODUCT_NAME "WaveSketchTests")

target_sources(WaveSketchTests
    PRIVATE
        ${WAVESKETCH_SOURCES}
        Tests/TestMain.cpp
        Tests/DspTests.cpp
        Tests/WaveformOpsTests.cpp
        Tests/MipmapTests.cpp
        Tests/StateTests.cpp
        Tests/LanguageTests.cpp
        Tests/Snapshots.cpp)

target_include_directories(WaveSketchTests PRIVATE Source)

target_compile_definitions(WaveSketchTests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="WaveSketch"
        JucePlugin_VersionString="${PROJECT_VERSION}")

target_compile_options(WaveSketchTests PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(WaveSketchTests
    PRIVATE
        WaveSketchData
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

add_test(NAME WaveSketchTests COMMAND WaveSketchTests)
