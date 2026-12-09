cmake_minimum_required(VERSION 3.22)
project(AetherVerb VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

if(APPLE)
    set(AV_FORMATS VST3 AU Standalone)
else()
    set(AV_FORMATS VST3 Standalone)
endif()

juce_add_plugin(AetherVerb
    COMPANY_NAME "AetherVerb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Aeth
    PLUGIN_CODE Avrb
    FORMATS ${AV_FORMATS}
    PRODUCT_NAME "AetherVerb"
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(AetherVerb PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/Reverb.h)

target_compile_definitions(AetherVerb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(AetherVerb
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
