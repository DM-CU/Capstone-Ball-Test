@echo off
REM Build and Run Basketball Tracker
REM This script must be run from Developer Command Prompt for Visual Studio

echo ========================================
echo Building Basketball Tracker
echo ========================================

REM Set ONNX Runtime path
set ONNXRUNTIME_ROOT_PATH=C:\Users\Dhruv Mitra\Downloads\onnxruntime-win-x64-1.23.2\onnxruntime-win-x64-1.23.2

REM Configure CMake
echo Configuring CMake...
set VCPKG_TOOLCHAIN=%CD%\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="%VCPKG_TOOLCHAIN%" -DONNXRUNTIME_ROOT_PATH="%ONNXRUNTIME_ROOT_PATH%"
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: CMake configuration failed
    pause
    exit /b 1
)

REM Build the project
echo Building project...
cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 (
    echo ERROR: Build failed
    pause
    exit /b 1
)

echo ========================================
echo Build complete!
echo ========================================
echo.
echo To run the tracker, use:
echo   build\Release\basketball_tracker.exe yolov8n.onnx "IMG_6854.MOV"
echo.
pause
