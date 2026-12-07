cmake_minimum_required(VERSION 3.22)
project(PAJAKORVA_EQ VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# The repository currently contains the supplied originals as JPEG files in its
# root. JUCE embeds them in the plugin binary, so neither format nor runtime
# depends on external files or URLs.
juce_add_binary_data(PAJAKORVA_Assets SOURCES
    knob.jpg
    plugin-background.jpg
    plugin-logo.jpg)

juce_add_plugin(PAJAKORVA_EQ
    COMPANY_NAME "PAJAKORVA"
    BUNDLE_ID "com.pajak.orva.eq"
    PLUGIN_MANUFACTURER_CODE Pjkv
    PLUGIN_CODE PjEq
    PRODUCT_NAME "PAJAKORVA EQ"
    DESCRIPTION "Eight-band parametric equalizer with spectrum analyzer"
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx EQ)

target_sources(PAJAKORVA_EQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

target_compile_definitions(PAJAKORVA_EQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(PAJAKORVA_EQ PRIVATE
    PAJAKORVA_Assets
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
