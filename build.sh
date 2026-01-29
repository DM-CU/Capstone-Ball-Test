#!/bin/bash

# Build script for Basketball Tracker (Linux/macOS)

set -e

ONNX_VERSION="1.16.3"

if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    ONNX_URL="https://github.com/microsoft/onnxruntime/releases/download/v$ONNX_VERSION/onnxruntime-linux-x64-$ONNX_VERSION.tgz"
    ONNX_ARCHIVE="onnxruntime-linux-x64-$ONNX_VERSION.tgz"
elif [[ "$OSTYPE" == "darwin"* ]]; then
    ONNX_URL="https://github.com/microsoft/onnxruntime/releases/download/v$ONNX_VERSION/onnxruntime-osx-arm64-$ONNX_VERSION.tgz"
    ONNX_ARCHIVE="onnxruntime-osx-arm64-$ONNX_VERSION.tgz"
else
    echo "Unsupported OS: $OSTYPE"
    exit 1
fi

echo "===== Basketball Tracker Build Script ====="
echo ""

# Check for CMake
if ! command -v cmake &> /dev/null; then
    echo "ERROR: CMake not found. Please install CMake first."
    exit 1
fi

# Install dependencies (Linux only)
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "Installing system dependencies..."
    sudo apt-get update
    sudo apt-get install -y libopencv-dev libeigen3-dev build-essential
fi

# Download ONNX Runtime if not exists
if [ ! -d "onnxruntime" ]; then
    echo "Downloading ONNX Runtime $ONNX_VERSION..."
    wget -q "$ONNX_URL" -O "$ONNX_ARCHIVE"
    tar -xzf "$ONNX_ARCHIVE"
    mv "onnxruntime-"* "onnxruntime"
    rm "$ONNX_ARCHIVE"
    echo "✓ ONNX Runtime downloaded"
fi

ONNX_PATH="$(pwd)/onnxruntime"
echo "Using ONNX Runtime: $ONNX_PATH"

# Clean build directory
if [ "$1" == "clean" ]; then
    echo "Cleaning build directory..."
    rm -rf build
fi

# Create build directory
mkdir -p build
cd build

# Configure and build
echo ""
echo "Configuring CMake..."
cmake .. -DONNXRUNTIME_ROOT_PATH="$ONNX_PATH" -DCMAKE_BUILD_TYPE=Release

echo ""
echo "Building project..."
cmake --build . --config Release -j$(nproc 2>/dev/null || sysctl -n hw.ncpu)

echo ""
echo "✓ Build successful!"
echo ""
echo "Executable location:"
echo "  $(pwd)/basketball_tracker"

# Copy shared libraries
echo ""
echo "Setting up runtime libraries..."
if [[ "$OSTYPE" == "linux-gnu"* ]]; then
    cp "$ONNX_PATH/lib/libonnxruntime.so"* . 2>/dev/null || true
elif [[ "$OSTYPE" == "darwin"* ]]; then
    cp "$ONNX_PATH/lib/libonnxruntime"*.dylib . 2>/dev/null || true
fi

echo ""
echo "===== Build Complete ====="
echo ""
echo "Next steps:"
echo "1. Export YOLOv8 model: python3 export_yolo.py"
echo "2. Run tracker: ./build/basketball_tracker yolov8n.onnx video.mp4"
