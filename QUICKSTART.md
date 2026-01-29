# Quick Start Guide

## Step 1: Install Dependencies

### Windows (PowerShell)

```powershell
# Install vcpkg (if not already installed)
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# Install OpenCV
.\vcpkg install opencv:x64-windows

# Download ONNX Runtime
$url = "https://github.com/microsoft/onnxruntime/releases/download/v1.16.3/onnxruntime-win-x64-1.16.3.zip"
Invoke-WebRequest -Uri $url -OutFile "onnxruntime.zip"
Expand-Archive -Path "onnxruntime.zip" -DestinationPath "."
mv onnxruntime-win-x64-1.16.3 onnxruntime

# Download Eigen3
$url = "https://gitlab.com/libeigen/eigen/-/archive/3.4.0/eigen-3.4.0.zip"
Invoke-WebRequest -Uri $url -OutFile "eigen.zip"
Expand-Archive -Path "eigen.zip" -DestinationPath "."
```

## Step 2: Export YOLOv8 Model

```powershell
# Install ultralytics
pip install ultralytics

# Export model
python export_yolo.py
```

## Step 3: Build the Project

```powershell
# Create build directory
mkdir build
cd build

# Configure (adjust paths)
cmake .. `
  -DONNXRUNTIME_ROOT_PATH="C:\path\to\onnxruntime" `
  -DCMAKE_TOOLCHAIN_FILE="C:\path\to\vcpkg\scripts\buildsystems\vcpkg.cmake"

# Build
cmake --build . --config Release
```

## Step 4: Run the Tracker

```powershell
# Run on video
cd Release
.\basketball_tracker.exe ..\..\yolov8n.onnx ..\..\test_video.mp4
```

## Troubleshooting

### Missing DLLs

Copy these to your Release folder:
- `opencv_world4XX.dll` (from vcpkg)
- `onnxruntime.dll` (from ONNX Runtime download)

### Can't find includes

Make sure Eigen3 is in your include path or set:
```powershell
$env:EIGEN3_INCLUDE_DIR = "C:\path\to\eigen-3.4.0"
```

## Test Video

Download a basketball game video or use:
```powershell
# Example: Download from YouTube (requires yt-dlp)
pip install yt-dlp
yt-dlp -f "best[height<=720]" "https://www.youtube.com/watch?v=BASKETBALL_VIDEO_ID" -o test_video.mp4
```

## Expected Output

```
Loading YOLOv8 model...
YOLOv8 Model loaded successfully
Input shape: [1, 3, 640, 640]
Initializing ByteTrack...
Video info: 1920x1080 @ 30.0 FPS, Total frames: 900

Processing video...
Processed 30/900 frames (3%) - Avg FPS: 25.3
Processed 60/900 frames (6%) - Avg FPS: 26.1
...

Processing complete!
Total frames: 900
Average FPS: 25.8
Output saved to: basketball_tracked.mp4
```
