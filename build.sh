#!/bin/bash
# Voice to MIDI VST3 Build Script for macOS/Linux
# Requires: Xcode/Clang, VST3 SDK

if [ -z "$VST3_SDK_ROOT" ]; then
    echo "ERROR: VST3_SDK_ROOT environment variable not set"
    echo "Please download VST3 SDK from https://www.steinberg.net/vst3sdk"
    echo "Set VST3_SDK_ROOT to the path containing the vst3sdk folder"
    exit 1
fi

echo "Building Voice to MIDI VST3 plugin..."
echo "VST3 SDK Root: $VST3_SDK_ROOT"

# Create build directory
mkdir -p build
cd build

# Configure with CMake
cmake .. \
    -DVST3_SDK_ROOT="$VST3_SDK_ROOT" \
    -DCMAKE_BUILD_TYPE=Release

if [ $? -ne 0 ]; then
    echo "ERROR: CMake configuration failed"
    exit 1
fi

# Build
cmake --build . --config Release

if [ $? -ne 0 ]; then
    echo "ERROR: Build failed"
    exit 1
fi

echo ""
echo "Build successful!"
echo "Plugin location: build/VoiceToMidi.vst3"
echo ""
echo "To install:"
echo "  macOS: Copy to ~/Library/Audio/Plug-Ins/VST3/"
echo "  Linux: Copy to ~/.vst3/ or /usr/lib/vst3/"
echo ""

cd ..
