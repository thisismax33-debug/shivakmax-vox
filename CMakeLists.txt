cmake_minimum_required(VERSION 3.15)
project(SHIVAKMAX VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

# VST3 SDK location - must be set before building
if(NOT DEFINED VST3_SDK_ROOT)
    # Try to find it
    find_path(VST3_SDK_ROOT NAMES "vst2sdk" HINTS
        "$ENV{VST3_SDK_ROOT}"
        "/Applications/VST3SDK"
        "C:/Program Files/Steinberg/vst3sdk"
        "/usr/local/vst3sdk"
        ".")
    if(NOT VST3_SDK_ROOT)
        message(FATAL_ERROR "VST3_SDK_ROOT not set. Please download the VST3 SDK from https://www.steinberg.net/vst3sdk and set VST3_SDK_ROOT environment variable.")
    endif()
endif()

message(STATUS "VST3 SDK found at: ${VST3_SDK_ROOT}")

# Include VST3 SDK headers
include_directories(
    ${VST3_SDK_ROOT}/public.sdk/source/vstnomic
    ${VST3_SDK_ROOT}/public.sdk/source/common
    ${VST3_SDK_ROOT}/public.sdk/source/vst/audioplayer
    ${VST3_SDK_ROOT}/pluginterfaces/vst
    ${VST3_SDK_ROOT}/pluginterfaces/gui
    ${VST3_SDK_ROOT}/base/source
    ${VST3_SDK_ROOT}/pluginterfaces/base
)

# Plugin source files
set(PLUGIN_SOURCES
    Source/ShivakMax.cpp
    Source/PitchDetector.cpp
    Source/MIDIGenerator.cpp
    Source/Note.cpp
    Source/PluginFactory.cpp
)

# Create the VST3 plugin library
add_library(ShivakMax SHARED ${PLUGIN_SOURCES})

# Platform-specific settings
if(WIN32)
    set_target_properties(ShivakMax PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ShivakMax.vst3/Contents/x86_64-win"
        PREFIX ""
        OUTPUT_NAME "ShivakMax"
        SUFFIX ".vst3/Contents/x86_64-win/ShivakMax.vst3"
    )
else()
    set_target_properties(ShivakMax PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ShivakMax.vst3/Contents/x86_64-mac"
        PREFIX ""
        SUFFIX ".vst3"
    )
endif()

# Print final plugin location
message(STATUS "Plugin will be built at: ${CMAKE_BINARY_DIR}/ShivakMax.vst3")