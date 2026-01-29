#!/usr/bin/env pwsh
<#
.SYNOPSIS
    Build script for Basketball Tracker (Windows)

.DESCRIPTION
    Automatically downloads dependencies and builds the project

.PARAMETER Clean
    Clean build directory before building

.PARAMETER Release
    Build in Release mode (default)

.PARAMETER Debug
    Build in Debug mode

.EXAMPLE
    .\build.ps1
    .\build.ps1 -Clean
    .\build.ps1 -Debug
#>

param(
    [switch]$Clean,
    [switch]$Debug,
    [switch]$Release = $true
)

$ErrorActionPreference = "Stop"

$ONNX_VERSION = "1.16.3"
$ONNX_URL = "https://github.com/microsoft/onnxruntime/releases/download/v$ONNX_VERSION/onnxruntime-win-x64-$ONNX_VERSION.zip"

Write-Host "===== Basketball Tracker Build Script =====" -ForegroundColor Cyan
Write-Host ""

# Check for CMake
if (!(Get-Command cmake -ErrorAction SilentlyContinue)) {
    Write-Host "ERROR: CMake not found. Please install CMake first." -ForegroundColor Red
    Write-Host "Download from: https://cmake.org/download/" -ForegroundColor Yellow
    exit 1
}

# Check for vcpkg
$vcpkgPath = ""
if (Test-Path "vcpkg\vcpkg.exe") {
    $vcpkgPath = (Resolve-Path "vcpkg").Path
} elseif ($env:VCPKG_ROOT) {
    $vcpkgPath = $env:VCPKG_ROOT
} else {
    Write-Host "WARNING: vcpkg not found. Attempting to find OpenCV manually..." -ForegroundColor Yellow
}

# Download ONNX Runtime if not exists
if (!(Test-Path "onnxruntime")) {
    Write-Host "Downloading ONNX Runtime $ONNX_VERSION..." -ForegroundColor Yellow
    try {
        Invoke-WebRequest -Uri $ONNX_URL -OutFile "onnxruntime.zip"
        Expand-Archive -Path "onnxruntime.zip" -DestinationPath "." -Force
        Rename-Item "onnxruntime-win-x64-$ONNX_VERSION" "onnxruntime"
        Remove-Item "onnxruntime.zip"
        Write-Host "✓ ONNX Runtime downloaded" -ForegroundColor Green
    } catch {
        Write-Host "ERROR: Failed to download ONNX Runtime: $_" -ForegroundColor Red
        exit 1
    }
}

$ONNX_PATH = (Resolve-Path "onnxruntime").Path
Write-Host "Using ONNX Runtime: $ONNX_PATH" -ForegroundColor Cyan

# Clean build directory
if ($Clean -and (Test-Path "build")) {
    Write-Host "Cleaning build directory..." -ForegroundColor Yellow
    Remove-Item -Recurse -Force "build"
}

# Create build directory
if (!(Test-Path "build")) {
    New-Item -ItemType Directory -Path "build" | Out-Null
}

# Configure build type
$buildType = if ($Debug) { "Debug" } else { "Release" }
Write-Host "Build type: $buildType" -ForegroundColor Cyan

# Run CMake
Write-Host "`nConfiguring CMake..." -ForegroundColor Yellow
Push-Location "build"

try {
    $cmakeArgs = @(
        "..",
        "-DONNXRUNTIME_ROOT_PATH=$ONNX_PATH"
    )
    
    if ($vcpkgPath) {
        $toolchainFile = Join-Path $vcpkgPath "scripts\buildsystems\vcpkg.cmake"
        if (Test-Path $toolchainFile) {
            $cmakeArgs += "-DCMAKE_TOOLCHAIN_FILE=$toolchainFile"
            Write-Host "Using vcpkg toolchain: $toolchainFile" -ForegroundColor Cyan
        }
    }
    
    & cmake @cmakeArgs
    
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configuration failed"
    }
    
    Write-Host "`nBuilding project..." -ForegroundColor Yellow
    & cmake --build . --config $buildType
    
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed"
    }
    
    Write-Host "`n✓ Build successful!" -ForegroundColor Green
    Write-Host "`nExecutable location:" -ForegroundColor Cyan
    $exePath = Join-Path (Get-Location) "$buildType\basketball_tracker.exe"
    Write-Host "  $exePath" -ForegroundColor White
    
    # Copy DLLs
    Write-Host "`nCopying required DLLs..." -ForegroundColor Yellow
    $dllDest = Join-Path (Get-Location) $buildType
    
    # Copy ONNX Runtime DLL
    $onnxDll = Join-Path $ONNX_PATH "lib\onnxruntime.dll"
    if (Test-Path $onnxDll) {
        Copy-Item $onnxDll $dllDest -Force
        Write-Host "✓ Copied onnxruntime.dll" -ForegroundColor Green
    }
    
    Write-Host "`n===== Build Complete =====" -ForegroundColor Green
    Write-Host "`nNext steps:" -ForegroundColor Cyan
    Write-Host "1. Export YOLOv8 model: python export_yolo.py" -ForegroundColor White
    Write-Host "2. Run tracker: .\build\$buildType\basketball_tracker.exe yolov8n.onnx video.mp4" -ForegroundColor White
    
} catch {
    Write-Host "`nERROR: $_" -ForegroundColor Red
    Pop-Location
    exit 1
}

Pop-Location
