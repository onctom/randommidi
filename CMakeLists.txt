cmake_minimum_required(VERSION 3.22)

project(RandomMidi
    VERSION 1.0.0
    DESCRIPTION "Random MIDI note generator plugin"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

#===============================================================================
# JUCE dependency
#
# Priority:
#   1. -DJUCE_DIR=/path/to/JUCE
#   2. JUCE_DIR environment variable
#   3. ./JUCE or $HOME/JUCE
#   4. FetchContent download of JUCE 9.0.7
#===============================================================================
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE source tree (9.0.7 recommended)")

set(_randommidi_juce_dir "")

if(JUCE_DIR)
    set(_randommidi_juce_dir "${JUCE_DIR}")
elseif(DEFINED ENV{JUCE_DIR} AND EXISTS "$ENV{JUCE_DIR}/CMakeLists.txt")
    set(_randommidi_juce_dir "$ENV{JUCE_DIR}")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    set(_randommidi_juce_dir "${CMAKE_CURRENT_SOURCE_DIR}/JUCE")
elseif(DEFINED ENV{HOME} AND EXISTS "$ENV{HOME}/JUCE/CMakeLists.txt")
    set(_randommidi_juce_dir "$ENV{HOME}/JUCE")
endif()

if(_randommidi_juce_dir)
    if(NOT EXISTS "${_randommidi_juce_dir}/CMakeLists.txt")
        message(FATAL_ERROR "JUCE_DIR does not point to a JUCE source tree: ${_randommidi_juce_dir}")
    endif()

    message(STATUS "RandomMidi: using local JUCE at ${_randommidi_juce_dir}")
    add_subdirectory("${_randommidi_juce_dir}" "${CMAKE_BINARY_DIR}/_juce" EXCLUDE_FROM_ALL)
else()
    message(STATUS "RandomMidi: local JUCE not found, fetching JUCE 9.0.7")
    include(FetchContent)

    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

#===============================================================================
# Tutorial step selection
#===============================================================================
set(RANDOMMIDI_STEP "step02" CACHE STRING "Source step to build (step01, step02, ...)")
set_property(CACHE RANDOMMIDI_STEP PROPERTY STRINGS step01 step02)
set(RANDOMMIDI_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Source/${RANDOMMIDI_STEP}")

if(NOT EXISTS "${RANDOMMIDI_SOURCE_DIR}/PluginProcessor.cpp"
   OR NOT EXISTS "${RANDOMMIDI_SOURCE_DIR}/PluginEditor.cpp")
    message(FATAL_ERROR "Unknown RandomMidi step '${RANDOMMIDI_STEP}': ${RANDOMMIDI_SOURCE_DIR} does not contain the plugin sources")
endif()

message(STATUS "RandomMidi: building tutorial step '${RANDOMMIDI_STEP}'")

#===============================================================================
# Embedded assets
#===============================================================================
juce_add_binary_data(RandomMidiAssets
    SOURCES
        Assets/module_2u.jpeg
    NAMESPACE RandomMidiAssets
    HEADER_NAME RandomMidiAssets.h
)

#===============================================================================
# Plugin target
#===============================================================================
set(RANDOMMIDI_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND RANDOMMIDI_FORMATS AU)
endif()

juce_add_plugin(RandomMidi
    PRODUCT_NAME              "RandomMidi"
    COMPANY_NAME              "oncTom"
    BUNDLE_ID                 "com.oncTom.RandomMidi"
    VERSION                   ${PROJECT_VERSION}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         TRUE
    IS_MIDI_EFFECT            TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    PLUGIN_MANUFACTURER_CODE  Onct
    PLUGIN_CODE               Xcri
    VST3_CATEGORIES           Fx
    FORMATS                   ${RANDOMMIDI_FORMATS}
)

target_sources(RandomMidi PRIVATE
    "${RANDOMMIDI_SOURCE_DIR}/PluginProcessor.cpp"
    "${RANDOMMIDI_SOURCE_DIR}/PluginEditor.cpp"
    "${RANDOMMIDI_SOURCE_DIR}/PluginProcessor.h"
    "${RANDOMMIDI_SOURCE_DIR}/PluginEditor.h"
)

target_include_directories(RandomMidi PRIVATE "${RANDOMMIDI_SOURCE_DIR}")

target_compile_definitions(RandomMidi PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(RandomMidi
    PRIVATE
        RandomMidiAssets
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

juce_generate_juce_header(RandomMidi)
