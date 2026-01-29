# Basketball Tracker - Project Overview

## 🏀 What is This?

A high-performance C++ application that tracks basketballs in video using:
- **YOLOv8** for real-time object detection
- **ByteTrack** for robust multi-object tracking
- **ONNX Runtime** for optimized inference
- **OpenCV** for video processing

## 📁 Project Structure

```
Test-Ball/
│
├── 📄 CMakeLists.txt           # Main build configuration
├── 📄 README.md                # Comprehensive documentation
├── 📄 QUICKSTART.md            # Quick setup guide
├── 📄 BUILDING.md              # Detailed build instructions
├── 📄 .gitignore               # Git ignore rules
│
├── 🔧 build.ps1                # Windows build script
├── 🔧 build.sh                 # Linux/macOS build script
├── 🐍 export_yolo.py           # YOLOv8 → ONNX export script
│
├── 📂 config/
│   └── tracker_config.yaml     # Tracker configuration
│
├── 📂 include/                 # Header files
│   ├── YOLOv8Detector.h        # YOLO detector interface
│   ├── utils.h                 # Utility functions
│   └── bytetrack/              # ByteTrack headers
│       ├── BYTETracker.h       # Main tracker
│       ├── STrack.h            # Single track
│       ├── KalmanFilter.h      # Kalman filter
│       ├── dataType.h          # Data structures
│       └── lapjv.h             # Linear assignment
│
└── 📂 src/                     # Source files
    ├── main.cpp                # Main application
    ├── YOLOv8Detector.cpp      # YOLO implementation
    ├── utils.cpp               # Utility implementations
    └── bytetrack/              # ByteTrack implementations
        ├── BYTETracker.cpp     # Tracker logic
        ├── STrack.cpp          # Track management
        ├── KalmanFilter.cpp    # Motion prediction
        └── lapjv.cpp           # Hungarian algorithm
```

## 🚀 Quick Start

### 1. Install Dependencies
```powershell
# Windows (PowerShell)
.\build.ps1
```

```bash
# Linux/macOS
chmod +x build.sh
./build.sh
```

### 2. Export YOLOv8 Model
```bash
pip install ultralytics
python export_yolo.py
```

### 3. Run Tracker
```bash
# Windows
.\build\Release\basketball_tracker.exe yolov8n.onnx video.mp4

# Linux/macOS
./build/basketball_tracker yolov8n.onnx video.mp4
```

## 🎯 Key Features

### Detection (YOLOv8)
- ✅ Fast and accurate basketball detection
- ✅ ONNX Runtime inference (CPU/GPU)
- ✅ Configurable confidence thresholds
- ✅ Non-Maximum Suppression (NMS)
- ✅ Multi-scale detection

### Tracking (ByteTrack)
- ✅ Multi-object tracking
- ✅ Kalman filter motion prediction
- ✅ Occlusion handling
- ✅ ID consistency across frames
- ✅ Lost track recovery
- ✅ Configurable tracking parameters

### Video Processing
- ✅ Real-time video processing
- ✅ Live visualization
- ✅ Output video generation
- ✅ Frame-by-frame statistics
- ✅ FPS monitoring

## 🔧 Configuration

Edit parameters in [src/main.cpp](src/main.cpp):

```cpp
// Detector settings
YOLOv8Detector detector(
    model_path,
    0.4f,    // Confidence threshold
    0.5f,    // NMS threshold
    640      // Input size
);

// Tracker settings
BYTETrackerConfig config;
config.track_thresh = 0.5f;    // Tracking threshold
config.high_thresh = 0.6f;     // High confidence threshold
config.match_thresh = 0.8f;    // IoU matching threshold
config.frame_rate = 30;        // Video FPS
config.track_buffer = 30;      // Lost track buffer
```

## 📊 Performance

| Hardware | Model | Resolution | FPS |
|----------|-------|------------|-----|
| i7-10700 (CPU) | YOLOv8n | 640x640 | 25-30 |
| i7-10700 (CPU) | YOLOv8s | 640x640 | 15-20 |
| RTX 3060 (GPU) | YOLOv8n | 640x640 | 100+ |
| RTX 3060 (GPU) | YOLOv8m | 640x640 | 60-70 |

## 🏗️ Architecture

### Detection Pipeline
```
Video Frame
    ↓
Preprocessing (resize, normalize)
    ↓
YOLOv8 ONNX Inference
    ↓
Postprocessing (NMS, filtering)
    ↓
Detections [bbox, confidence, class]
```

### Tracking Pipeline
```
Detections
    ↓
High/Low Confidence Split
    ↓
Kalman Prediction (existing tracks)
    ↓
Data Association (IoU matching)
    ↓
Track Update / Creation / Removal
    ↓
Output Tracks [id, bbox, score]
```

## 📦 Dependencies

### Core
- **CMake** 3.15+ - Build system
- **C++17** compiler - MSVC/GCC/Clang
- **OpenCV** 4.0+ - Computer vision
- **ONNX Runtime** 1.14+ - Deep learning
- **Eigen3** 3.3+ - Linear algebra

### Optional
- **CUDA** 11.x/12.x - GPU acceleration
- **Python** 3.8+ - Model export
- **ultralytics** - YOLOv8 framework

## 📝 Documentation

- **[README.md](README.md)** - Full documentation and usage
- **[QUICKSTART.md](QUICKSTART.md)** - Fast setup guide
- **[BUILDING.md](BUILDING.md)** - Detailed build instructions
- **[config/tracker_config.yaml](config/tracker_config.yaml)** - Configuration reference

## 🐛 Troubleshooting

### Build Issues
```bash
# Clean rebuild
.\build.ps1 -Clean  # Windows
./build.sh clean    # Linux
```

### Missing DLLs (Windows)
```powershell
# Copy ONNX Runtime DLL
copy onnxruntime\lib\onnxruntime.dll build\Release\
```

### Low Performance
- Use smaller YOLOv8 model (n < s < m < l < x)
- Enable GPU acceleration
- Reduce input video resolution
- Build in Release mode

## 🔬 Technical Details

### YOLOv8 Output Format
- Shape: `[1, 84, 8400]`
- Format: `[x_center, y_center, width, height, class_0_conf, ..., class_79_conf]`
- Basketball class ID: 32 (COCO dataset)

### ByteTrack Algorithm
1. **Prediction**: Kalman filter predicts track positions
2. **Association**: High-confidence detections matched to tracks
3. **Recovery**: Low-confidence detections matched to remaining tracks
4. **Management**: Create new tracks, remove lost tracks

### Kalman Filter State
- State vector: `[x, y, aspect_ratio, height, vx, vy, va, vh]`
- 8D state space (position + velocity)
- Constant velocity motion model

## 🎓 References

- **YOLOv8**: https://github.com/ultralytics/ultralytics
- **ByteTrack Paper**: "ByteTrack: Multi-Object Tracking by Associating Every Detection Box"
- **ONNX Runtime**: https://onnxruntime.ai/
- **OpenCV**: https://opencv.org/

## 📄 License

Educational project. Component licenses:
- YOLOv8: AGPL-3.0
- ByteTrack: MIT
- ONNX Runtime: MIT
- OpenCV: Apache 2.0

## 🤝 Contributing

This is a capstone/educational project. For issues or improvements:
1. Review documentation thoroughly
2. Check existing similar issues
3. Provide detailed error messages and system info
4. Include steps to reproduce

## 💡 Tips

### For Best Results
- Use high-quality video (1080p+)
- Ensure good lighting and minimal motion blur
- Adjust confidence thresholds for your specific video
- Use GPU acceleration for real-time processing

### Model Selection
- **yolov8n.pt**: Fastest, good for real-time (15-30 FPS on CPU)
- **yolov8s.pt**: Balanced speed/accuracy (10-20 FPS on CPU)
- **yolov8m.pt**: Higher accuracy (5-15 FPS on CPU, 50+ FPS on GPU)
- **yolov8l.pt/x.pt**: Best accuracy but slower (GPU recommended)

### Tracking Parameters
- `track_thresh`: Lower = track more objects (more false positives)
- `match_thresh`: Higher = stricter matching (fewer ID switches)
- `track_buffer`: Higher = keep lost tracks longer (better occlusion handling)

---

**Built with ❤️ for basketball tracking**
