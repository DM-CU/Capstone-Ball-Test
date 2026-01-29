# Basketball Tracker - YOLOv8 + ByteTrack

A C++ implementation for tracking basketballs in video using YOLOv8 object detection and ByteTrack multi-object tracking.

## Features

- **YOLOv8 Detection**: Fast and accurate basketball detection using ONNX Runtime
- **ByteTrack**: State-of-the-art multi-object tracking algorithm
- **Real-time Processing**: Optimized for performance with configurable parameters
- **Visual Output**: Annotated video with tracking IDs and bounding boxes

## Prerequisites

### Required Dependencies

1. **OpenCV** (4.x or higher)
   - Image/video processing and visualization
   - Download: https://opencv.org/releases/

2. **ONNX Runtime** (1.14.0 or higher)
   - For YOLOv8 inference
   - Download: https://github.com/microsoft/onnxruntime/releases

3. **Eigen3** (3.3 or higher)
   - Linear algebra for Kalman filter
   - Download: https://eigen.tuxfamily.org/

4. **CMake** (3.15 or higher)
   - Build system
   - Download: https://cmake.org/download/

5. **C++ Compiler** with C++17 support
   - MSVC 2019+ (Windows)
   - GCC 7+ (Linux)
   - Clang 5+ (macOS)

## Installation

### Windows

1. **Install OpenCV**:
   ```powershell
   # Download pre-built binaries from opencv.org
   # Extract and set environment variable
   $env:OpenCV_DIR = "C:\opencv\build"
   ```

2. **Install ONNX Runtime**:
   ```powershell
   # Download from GitHub releases
   # Extract and note the path
   ```

3. **Install Eigen3**:
   ```powershell
   # Download header-only library
   # Extract to C:\eigen3
   ```

### Linux

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install -y \
    libopencv-dev \
    libeigen3-dev \
    cmake \
    build-essential

# Download ONNX Runtime
wget https://github.com/microsoft/onnxruntime/releases/download/v1.14.0/onnxruntime-linux-x64-1.14.0.tgz
tar -xzf onnxruntime-linux-x64-1.14.0.tgz
```

## Building the Project

```powershell
# Create build directory
mkdir build
cd build

# Configure CMake (adjust paths as needed)
cmake .. -DONNXRUNTIME_ROOT_PATH="C:\path\to\onnxruntime" `
         -DOpenCV_DIR="C:\opencv\build"

# Build
cmake --build . --config Release

# Or use Visual Studio solution
cmake .. -G "Visual Studio 16 2019"
```

## Exporting YOLOv8 to ONNX

Before running the tracker, you need to export a YOLOv8 model to ONNX format:

```python
pip install ultralytics

python export_yolo.py
```

Or manually:

```python
from ultralytics import YOLO

# Load YOLOv8 model
model = YOLO('yolov8n.pt')  # or yolov8s.pt, yolov8m.pt, etc.

# Export to ONNX
model.export(format='onnx', imgsz=640, simplify=True)
```

This creates `yolov8n.onnx` in the current directory.

## Usage

### Basic Usage

```powershell
# Run tracker on video
.\basketball_tracker.exe yolov8n.onnx basketball_video.mp4
```

### Configuration

Edit tracker parameters in [src/main.cpp](src/main.cpp):

```cpp
BYTETrackerConfig tracker_config;
tracker_config.track_thresh = 0.5f;    // Minimum detection confidence
tracker_config.high_thresh = 0.6f;     // High confidence threshold
tracker_config.match_thresh = 0.8f;    // IoU matching threshold
tracker_config.frame_rate = 30;        // Video frame rate
tracker_config.track_buffer = 30;      // Lost track buffer (frames)
```

### GPU Acceleration (Optional)

To enable CUDA acceleration, uncomment in [src/YOLOv8Detector.cpp](src/YOLOv8Detector.cpp):

```cpp
OrtCUDAProviderOptions cuda_options;
session_options_.AppendExecutionProvider_CUDA(cuda_options);
```

And build with CUDA-enabled ONNX Runtime.

## Project Structure

```
Test-Ball/
├── CMakeLists.txt              # Main CMake configuration
├── README.md                   # This file
├── config/
│   └── tracker_config.yaml     # Tracker configuration
├── include/
│   ├── YOLOv8Detector.h        # YOLOv8 detector interface
│   ├── utils.h                 # Utility functions
│   └── bytetrack/              # ByteTrack headers
│       ├── BYTETracker.h
│       ├── STrack.h
│       ├── KalmanFilter.h
│       ├── dataType.h
│       └── lapjv.h
└── src/
    ├── main.cpp                # Main application
    ├── YOLOv8Detector.cpp      # YOLOv8 implementation
    ├── utils.cpp               # Utility implementations
    └── bytetrack/              # ByteTrack implementations
        ├── BYTETracker.cpp
        ├── STrack.cpp
        ├── KalmanFilter.cpp
        └── lapjv.cpp
```

## Output

The tracker produces:
- **basketball_tracked.mp4**: Annotated video with tracking boxes and IDs
- **Console output**: Frame-by-frame statistics and FPS

## Troubleshooting

### Common Issues

1. **"Cannot find ONNX Runtime"**
   - Set `ONNXRUNTIME_ROOT_PATH` in CMake
   - Ensure onnxruntime.dll/lib is in the correct location

2. **"OpenCV not found"**
   - Set `OpenCV_DIR` to your OpenCV build directory
   - Add OpenCV bin folder to PATH

3. **Low FPS**
   - Reduce input resolution
   - Use a smaller YOLOv8 model (yolov8n vs yolov8x)
   - Enable GPU acceleration

4. **No detections**
   - Check if basketball is class 32 in your COCO model
   - Adjust confidence threshold
   - Verify ONNX model is loaded correctly

## Performance

Typical performance on different hardware:

| Hardware | Model | Resolution | FPS |
|----------|-------|------------|-----|
| CPU (i7-10700) | YOLOv8n | 640x640 | 25-30 |
| CPU (i7-10700) | YOLOv8s | 640x640 | 15-20 |
| GPU (RTX 3060) | YOLOv8n | 640x640 | 100+ |
| GPU (RTX 3060) | YOLOv8m | 640x640 | 60-70 |

## References

- **YOLOv8**: https://github.com/ultralytics/ultralytics
- **ByteTrack**: https://github.com/ifzhang/ByteTrack
- **ONNX Runtime**: https://onnxruntime.ai/

## License

This project is for educational purposes. Please refer to individual component licenses:
- YOLOv8: AGPL-3.0
- ByteTrack: MIT
- ONNX Runtime: MIT

## Contributing

Feel free to submit issues and enhancement requests!
