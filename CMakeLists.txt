cmake_minimum_required(VERSION 3.22)
project(TagGenerator VERSION 1.0.0 LANGUAGES CXX)

# ============================================================================
# JUCE Setup
# ============================================================================
set(JUCE_DIR "${CMAKE_SOURCE_DIR}/../../JUCE" CACHE PATH "Path to JUCE directory")
if(NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found at ${JUCE_DIR}. Clone JUCE or set JUCE_DIR.")
endif()

add_subdirectory("${JUCE_DIR}" juce_build)

# ============================================================================
# Plugin Configuration
# ============================================================================
set(PLUGIN_NAME "TagGenerator")
set(PLUGIN_MANUFACTURER "TagGeneratorAudio")
set(PLUGIN_CODE "TgGn")
set(PLUGIN_VERSION "1.0.0")
set(PLUGIN_DESCRIPTION "Producer Tag Generator for Trap & Hip-Hop")

# ============================================================================
# Sources
# ============================================================================
set(PLUGIN_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/TTS/TTSEngine.cpp
    Source/FX/FXModule.cpp
    Source/FX/PitchShift.cpp
    Source/FX/FormantShift.cpp
    Source/FX/Vocoder.cpp
    Source/FX/Distortion.cpp
    Source/FX/Delay.cpp
    Source/FX/Reverb.cpp
    Source/FX/Filter.cpp
    Source/FX/Compressor.cpp
    Source/Presets/PresetManager.cpp
    Source/Utils/AudioBufferUtils.cpp
    Source/Utils/DragAndDrop.cpp
)

# Platform-specific TTS
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(PLUGIN_SOURCES ${PLUGIN_SOURCES} Source/TTS/WindowsTTS.cpp)
    target_link_libraries(${PLUGIN_NAME} PRIVATE oleaut32 uuid)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    set(PLUGIN_SOURCES ${PLUGIN_SOURCES} Source/TTS/MacOSTTS.mm)
    set_source_files_properties(Source/TTS/MacOSTTS.mm PROPERTIES LANGUAGE OBJCXX)
endif()

# ============================================================================
# JUCE Plugin Target
# ============================================================================
juce_add_plugin(${PLUGIN_NAME}
    SOURCES ${PLUGIN_SOURCES}
    RESOURCES Source/Resources/Resources.r
    PRODUCT_NAME "${PLUGIN_NAME}"
    COMPANY_NAME "${PLUGIN_MANUFACTURER}"
    PLUGIN_CODE "${PLUGIN_CODE}"
    VERSION "${PLUGIN_VERSION}"
    DESCRIPTION "${PLUGIN_DESCRIPTION}"
    FORMATS VST3 AU Standalone
    BUNDLE_IDENTIFIER "com.taggeneratoraudio.${PLUGIN_NAME}"
    C_LANGUAGE_STANDARD 17
    CXX_LANGUAGE_STANDARD 20
)

# ============================================================================
# Dependencies
# ============================================================================
target_link_libraries(${PLUGIN_NAME} PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_dsp
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_product_unlocking
)

# ============================================================================
# Include directories
# ============================================================================
target_include_directories(${PLUGIN_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/Source
    ${CMAKE_SOURCE_DIR}/Source/TTS
    ${CMAKE_SOURCE_DIR}/Source/FX
    ${CMAKE_SOURCE_DIR}/Source/Presets
    ${CMAKE_SOURCE_DIR}/Source/Utils
)

# ============================================================================
# Copy resources to build dir
# ============================================================================
add_custom_command(TARGET ${PLUGIN_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/Resources/StylePresets.json
        $<TARGET_FILE_DIR:${PLUGIN_NAME}>/StylePresets.json
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/Resources/StylePresets.json
        $<TARGET_FILE_DIR:${PLUGIN_NAME}>/../Resources/StylePresets.json
)

# ============================================================================
# Enable C++20 features
# ============================================================================
target_compile_features(${PLUGIN_NAME} PRIVATE cxx_std_20)

# ============================================================================
# Install target (optional)
# ============================================================================
install(TARGETS ${PLUGIN_NAME}
    BUNDLE DESTINATION "."
)