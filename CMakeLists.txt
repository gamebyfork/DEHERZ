cmake_minimum_required(VERSION 3.24)

set(DEHERZ_RELEASE_VERSION "1.1.0" CACHE STRING "DEHERZ release version")
project(DEHERZ VERSION ${DEHERZ_RELEASE_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

FetchContent_Declare(
    signalsmith-stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG 57b93f4e9206a089a45387eaa39bdc9f310d3308
    GIT_SHALLOW FALSE
)
FetchContent_MakeAvailable(signalsmith-stretch)

if (WIN32)
    set(DEHERZ_PLUGIN_FORMATS VST3)
elseif (APPLE)
    set(DEHERZ_PLUGIN_FORMATS VST3 AU)
elseif (UNIX)
    set(DEHERZ_PLUGIN_FORMATS VST3 LV2)
else()
    message(FATAL_ERROR "Unsupported platform for DEHERZ plug-in formats")
endif()

juce_add_binary_data(DEHERZ_Fonts
    SOURCES
        Assets/NotoSans-VF.ttf
)

juce_add_plugin(DEHERZ
    COMPANY_NAME "fork"
    BUNDLE_ID "audio.fork.deherz"
    PLUGIN_MANUFACTURER_CODE Frk1
    PLUGIN_CODE Dhe1
    PRODUCT_NAME "DEHERZ"
    DESCRIPTION "Reference tuning correction"
    VERSION ${PROJECT_VERSION}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${DEHERZ_PLUGIN_FORMATS}
    VST3_CATEGORIES Pitch\ Shift
    LV2URI "urn:fork:deherz"
)

juce_generate_juce_header(DEHERZ)

target_sources(DEHERZ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(DEHERZ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(DEHERZ PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    DEHERZ_Fonts
    signalsmith-stretch
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)


