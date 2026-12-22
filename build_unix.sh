#!/bin/bash
# Build script for TagGenerator on macOS/Linux
# Requires: CMake 3.22+, JUCE cloned nearby

set -e

JUCE_DIR="${JUCE_DIR:-$(dirname "$(pwd)")/JUCE}"

if [ ! -f "$JUCE_DIR/CMakeLists.txt" ]; then
    echo "JUCE not found at $JUCE_DIR"
    echo "Please clone JUCE: git clone https://github.com/juce-framework/JUCE.git $JUCE_DIR"
    echo "Or set JUCE_DIR environment variable"
    exit 1
fi

echo "Building TagGenerator..."
echo "JUCE_DIR = $JUCE_DIR"

# Detect platform
UNAME=$(uname)
if [ "$UNAME" = "Darwin" ]; then
    # macOS - Universal binary
    CMAKE_ARGS="-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
    echo "Building universal macOS binary (ARM64 + x86_64)"
else
    # Linux
    CMAKE_ARGS=""
    echo "Building for Linux"
fi

# Configure
cmake -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR="$JUCE_DIR" $CMAKE_ARGS

# Build
cmake --build build --config Release --parallel $(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)

echo ""
echo "Build successful!"
if [ "$UNAME" = "Darwin" ]; then
    echo "Outputs:"
    echo "  VST3:  build/TagGenerator_artefacts/Release/VST3/TagGenerator.vst3"
    echo "  AU:    build/TagGenerator_artefacts/Release/AU/TagGenerator.component"
    echo "  App:   build/TagGenerator_artefacts/Release/Standalone/TagGenerator.app"
    echo ""
    echo "To install:"
    echo "  cp -R build/TagGenerator_artefacts/Release/VST3/TagGenerator.vst3 ~/Library/Audio/Plug-ins/VST3/"
    echo "  cp -R build/TagGenerator_artefacts/Release/AU/TagGenerator.component ~/Library/Audio/Plug-ins/Components/"
else
    echo "Output: build/TagGenerator_artefacts/Release/VST3/TagGenerator.vst3"
    echo ""
    echo "To install:"
    echo "  cp -R build/TagGenerator_artefacts/Release/VST3/TagGenerator.vst3 ~/.vst3/"
    echo "  # or ~/.clap/ for CLAP (when supported)"
fi