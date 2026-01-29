# Basketball Tracker - Build Requirements

## System Requirements

- **OS**: Windows 10/11, Ubuntu 20.04+, or macOS 11+
- **RAM**: 4GB minimum, 8GB recommended
- **Disk Space**: ~2GB for dependencies and build artifacts
- **GPU** (optional): NVIDIA GPU with CUDA 11.x or 12.x for GPU acceleration

## Software Dependencies

### Required

| Dependency | Version | Purpose |
|------------|---------|---------|
| CMake | 3.15+ | Build system |
| C++ Compiler | C++17 support | Code compilation (MSVC 2019+, GCC 7+, Clang 5+) |
| OpenCV | 4.0+ | Image/video processing |
| ONNX Runtime | 1.14+ | Deep learning inference |
| Eigen3 | 3.3+ | Linear algebra (Kalman filter) |

### Optional

| Dependency | Version | Purpose |
|------------|---------|---------|
| CUDA Toolkit | 11.x/12.x | GPU acceleration |
| Python | 3.8+ | Model export (ultralytics) |
| pip | Latest | Python package management |

## Installation Instructions

### Windows

#### Option 1: Using vcpkg (Recommended)

```powershell
# Install vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install

# Install OpenCV
.\vcpkg install opencv:x64-windows

# The build script will auto-download ONNX Runtime
cd ..\Test-Ball
.\build.ps1
```

#### Option 2: Manual Installation

1. **Install CMake**: Download from https://cmake.org/download/
2. **Install Visual Studio 2019/2022** with C++ desktop development
3. **Install OpenCV**: 
   - Download from https://opencv.org/releases/
   - Extract to `C:\opencv`
   - Set `OpenCV_DIR` environment variable
4. **Install Eigen3**: 
   - Download from https://eigen.tuxfamily.org/
   - Extract headers to `C:\eigen3`
5. **Run build script**: `.\build.ps1`

### Linux (Ubuntu/Debian)

```bash
# Install system dependencies
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    git \
    libopencv-dev \
    libeigen3-dev

# Build project (auto-downloads ONNX Runtime)
chmod +x build.sh
./build.sh
```

### macOS

```bash
# Install Homebrew (if not installed)
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install dependencies
brew install cmake opencv eigen

# Build project
chmod +x build.sh
./build.sh
```

## Python Environment (for Model Export)

```bash
# Create virtual environment
python -m venv venv

# Activate
# Windows:
venv\Scripts\activate
# Linux/macOS:
source venv/bin/activate

# Install ultralytics
pip install ultralytics onnx
```

## Verifying Installation

### Check CMake
```bash
cmake --version
# Should show 3.15 or higher
```

### Check OpenCV
```bash
# Linux/macOS
pkg-config --modversion opencv4

# Windows (in CMake GUI)
# Look for OpenCV_DIR
```

### Check Compiler
```bash
# Windows (in VS Developer Command Prompt)
cl

# Linux
g++ --version

# macOS
clang --version
```

## Build Configurations

### Release Build (Default)
```bash
# Windows
.\build.ps1

# Linux/macOS
./build.sh
```

### Debug Build
```bash
# Windows
.\build.ps1 -Debug

# Linux/macOS
./build.sh
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make
```

### Clean Build
```bash
# Windows
.\build.ps1 -Clean

# Linux/macOS
./build.sh clean
```

## GPU Support (CUDA)

### Requirements
- NVIDIA GPU (Compute Capability 5.0+)
- CUDA Toolkit 11.x or 12.x
- cuDNN 8.x

### Installation

1. **Install CUDA Toolkit**: https://developer.nvidia.com/cuda-downloads
2. **Install cuDNN**: https://developer.nvidia.com/cudnn
3. **Download GPU-enabled ONNX Runtime**:
   - Windows: `onnxruntime-win-x64-gpu-{version}.zip`
   - Linux: `onnxruntime-linux-x64-gpu-{version}.tgz`

4. **Uncomment GPU code** in [src/YOLOv8Detector.cpp](src/YOLOv8Detector.cpp):
   ```cpp
   OrtCUDAProviderOptions cuda_options;
   session_options_.AppendExecutionProvider_CUDA(cuda_options);
   ```

5. **Rebuild**: 
   ```bash
   ./build.ps1 -Clean  # Windows
   ./build.sh clean    # Linux/macOS
   ```

## Troubleshooting

### "CMake Error: Could not find OpenCV"

**Windows**:
```powershell
$env:OpenCV_DIR = "C:\opencv\build"
```

**Linux**:
```bash
export OpenCV_DIR=/usr/local/lib/cmake/opencv4
```

### "Cannot find onnxruntime.dll"

Copy `onnxruntime.dll` to the same directory as the executable:
```powershell
# Windows
copy onnxruntime\lib\onnxruntime.dll build\Release\
```

### "Eigen3 headers not found"

**CMake option**:
```bash
cmake .. -DEIGEN3_INCLUDE_DIR=/path/to/eigen3
```

**Environment variable**:
```bash
export EIGEN3_INCLUDE_DIR=/usr/include/eigen3
```

### Build fails with C++17 errors

Ensure you're using a modern compiler:
- Windows: Visual Studio 2019 or later
- Linux: GCC 7+ or Clang 5+
- macOS: Xcode 10+ (Clang 5+)

### Low FPS / Slow inference

1. **Use smaller model**: `yolov8n.onnx` instead of `yolov8x.onnx`
2. **Reduce resolution**: Resize input video
3. **Enable GPU**: Follow GPU support instructions above
4. **Use Release build**: `cmake .. -DCMAKE_BUILD_TYPE=Release`

## Getting Help

If you encounter issues:

1. Check [README.md](README.md) for usage instructions
2. Check [QUICKSTART.md](QUICKSTART.md) for quick setup
3. Review error messages carefully
4. Ensure all dependencies are correctly installed
5. Try a clean build: `./build.ps1 -Clean` or `./build.sh clean`

## Minimum Working Example

To verify your build works:

```bash
# 1. Export a model
python export_yolo.py

# 2. Download a test video (or use your own)
# Place it in the project root

# 3. Run tracker
# Windows:
.\build\Release\basketball_tracker.exe yolov8n.onnx test_video.mp4

# Linux/macOS:
./build/basketball_tracker yolov8n.onnx test_video.mp4
```

If this completes without errors, your installation is working correctly!
