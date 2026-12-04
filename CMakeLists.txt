cmake_minimum_required(VERSION 3.22)
project(SolarPan VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SolarPan
    COMPANY_NAME "solaraudio"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Slra
    PLUGIN_CODE Spn3
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "SolarPan"
)

juce_generate_juce_header(SolarPan)

set(SOLARPAN_ASSETS Assets/SolarPanLogo.svg)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Fonts/NexaBold.otf")
    list(APPEND SOLARPAN_ASSETS Assets/Fonts/NexaBold.otf)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Fonts/NexaLight.otf")
    list(APPEND SOLARPAN_ASSETS Assets/Fonts/NexaLight.otf)
endif()

juce_add_binary_data(SolarPanAssets SOURCES ${SOLARPAN_ASSETS})

target_sources(SolarPan PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(SolarPan PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(SolarPan PRIVATE
    SolarPanAssets
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
