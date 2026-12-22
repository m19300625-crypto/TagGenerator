cmake_minimum_required(VERSION 3.22)
project(TagGenerator VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT DEFINED JUCE_DIR)
    set(JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
endif()
add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
juce_add_plugin(TagGenerator
    COMPANY_NAME "TagGenerator"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    PLUGIN_MANUFACTURER_CODE TagG
    PLUGIN_CODE TGen
    FORMATS VST3
    PRODUCT_NAME "TagGenerator")
juce_generate_juce_header(TagGenerator)
target_sources(TagGenerator PRIVATE Source/Tag.cpp)
target_compile_definitions(TagGenerator PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(TagGenerator
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags)
