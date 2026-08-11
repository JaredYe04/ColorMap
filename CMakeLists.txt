cmake_minimum_required(VERSION 3.22)

project(ColorMap
    VERSION 0.3.0
    DESCRIPTION "Polyphonic spectral pitch mapping & color-bass audio effect"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(COLORMAP_BUILD_TESTS "Build DSP/unit tests" ON)
option(COLORMAP_COPY_PLUGIN_AFTER_BUILD "Copy plugin after build" ON)

# ------------------------------------------------------------------------------
# JUCE
# Prefer local third_party/JUCE (vendored zip) when present — GitHub git clone
# is unreliable on some networks. Fallback: FetchContent URL zip via codeload.
# ------------------------------------------------------------------------------
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

set(COLORMAP_LOCAL_JUCE "${CMAKE_SOURCE_DIR}/third_party/JUCE")

if(EXISTS "${COLORMAP_LOCAL_JUCE}/CMakeLists.txt")
    message(STATUS "Using local JUCE at ${COLORMAP_LOCAL_JUCE}")
    add_subdirectory("${COLORMAP_LOCAL_JUCE}" "${CMAKE_BINARY_DIR}/juce-local")
else()
    include(FetchContent)
    set(FETCHCONTENT_QUIET OFF)
    # Prefer codeload zip over git protocol (more reliable through some firewalls)
    FetchContent_Declare(
        JUCE
        URL https://codeload.github.com/juce-framework/JUCE/zip/refs/tags/8.0.6
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# ------------------------------------------------------------------------------
# Shared DSP / Music / Parameter sources (also used by tests)
# ------------------------------------------------------------------------------
set(COLORMAP_CORE_SOURCES
    Source/Parameters/PluginParameters.cpp
    Source/Parameters/FactoryPresets.cpp
    Source/Music/MidiNoteSet.cpp
    Source/Music/NoteUtils.cpp
    Source/Music/Scale.cpp
    Source/Music/Chord.cpp
    Source/Music/TargetSetBuilder.cpp
    Source/DSP/FFTWrapper.cpp
    Source/DSP/STFTProcessor.cpp
    Source/DSP/NoiseFloorEstimator.cpp
    Source/DSP/SpectralPeakDetector.cpp
    Source/DSP/PitchTracker.cpp
    Source/DSP/HarmonicTracker.cpp
    Source/DSP/PitchMapper.cpp
    Source/DSP/SpectralResynthesizer.cpp
    Source/DSP/SpectralEngine.cpp
    Source/DSP/DelayLine.cpp
    Source/DSP/ColorEngine.cpp
    Source/DSP/TransientNoiseEstimator.cpp
    Source/Utils/MathUtils.cpp)

add_library(ColorMapCore STATIC ${COLORMAP_CORE_SOURCES})

target_include_directories(ColorMapCore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Source)

target_link_libraries(ColorMapCore
    PUBLIC
        juce::juce_audio_basics
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

target_compile_definitions(ColorMapCore
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        $<$<CONFIG:Debug>:COLORMAP_DEBUG=1>)

if(MSVC)
    target_compile_options(ColorMapCore PUBLIC /utf-8 /W4)
endif()

# ------------------------------------------------------------------------------
# Plugin
# ------------------------------------------------------------------------------
juce_add_plugin(ColorMap
    COMPANY_NAME "ColorMap"
    BUNDLE_ID com.colormap.plugin
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD ${COLORMAP_COPY_PLUGIN_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE Cmap
    PLUGIN_CODE Cmp1
    FORMATS VST3 Standalone
    PRODUCT_NAME "ColorMap"
    VST3_CATEGORIES "Fx Distortion Filter"
    VERSION ${PROJECT_VERSION})

target_sources(ColorMap
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/UI/PitchClassKeyboard.cpp
        Source/UI/SpectrumView.cpp)

target_include_directories(ColorMap
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source)

target_link_libraries(ColorMap
    PRIVATE
        ColorMapCore
        juce::juce_audio_utils
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

target_compile_definitions(ColorMap
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

juce_generate_juce_header(ColorMap)

# ------------------------------------------------------------------------------
# Tests
# ------------------------------------------------------------------------------
if(COLORMAP_BUILD_TESTS)
    enable_testing()

    add_executable(ColorMapStftRoundtrip
        Tests/DSP/StftRoundtripTest.cpp)

    target_link_libraries(ColorMapStftRoundtrip
        PRIVATE
            ColorMapCore)

    add_test(NAME StftRoundtrip COMMAND ColorMapStftRoundtrip)

    add_executable(ColorMapNoteUtilsTest
        Tests/Unit/NoteUtilsTest.cpp)

    target_link_libraries(ColorMapNoteUtilsTest
        PRIVATE
            ColorMapCore)

    add_test(NAME NoteUtils COMMAND ColorMapNoteUtilsTest)

    add_executable(ColorMapPitchTrackerTest
        Tests/DSP/PitchTrackerTest.cpp)

    target_link_libraries(ColorMapPitchTrackerTest
        PRIVATE
            ColorMapCore)

    add_test(NAME PitchTracker COMMAND ColorMapPitchTrackerTest)

    add_executable(ColorMapHarmonicTrackerTest
        Tests/DSP/HarmonicTrackerTest.cpp)

    target_link_libraries(ColorMapHarmonicTrackerTest
        PRIVATE
            ColorMapCore)

    add_test(NAME HarmonicTracker COMMAND ColorMapHarmonicTrackerTest)

    add_executable(ColorMapPitchMapperTest
        Tests/DSP/PitchMapperTest.cpp)

    target_link_libraries(ColorMapPitchMapperTest
        PRIVATE
            ColorMapCore)

    add_test(NAME PitchMapper COMMAND ColorMapPitchMapperTest)

    add_executable(ColorMapDelayLineTest
        Tests/DSP/DelayLineTest.cpp)

    target_link_libraries(ColorMapDelayLineTest
        PRIVATE
            ColorMapCore)

    add_test(NAME DelayLine COMMAND ColorMapDelayLineTest)

    add_executable(ColorMapColorEngineTest
        Tests/DSP/ColorEngineTest.cpp)

    target_link_libraries(ColorMapColorEngineTest
        PRIVATE
            ColorMapCore)

    add_test(NAME ColorEngine COMMAND ColorMapColorEngineTest)
endif()
