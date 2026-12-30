# Build script for ESP32 C3 Xbox UI project
# Equivalent to Makefile, using PowerShell
# Requires Arduino CLI installed (run install.ps1 first)

param(
    [string]$Action = "compile"
)

# Ensure PATH includes the bin directory
$extractPath = "${env:USERPROFILE}\bin"
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if ($userPath -notlike "*$extractPath*") {
    $newPath = "$userPath;$extractPath"
    [Environment]::SetEnvironmentVariable("Path", $newPath, "User")
}
$env:PATH = [Environment]::GetEnvironmentVariable("Path", "User") + ";" + [Environment]::GetEnvironmentVariable("Path", "Machine")

# Board configuration
$FQBN = "esp32:esp32:esp32c3"
$SKETCH_DIR = "."
$BUILD_CACHE = ".build_cache"
$JOBS = 16  # Number of parallel jobs for compilation
$PORT = "COM6"  # Replace with your actual port
$BOARD_OPTIONS = "CDCOnBoot=cdc"
$COMPILER_FLAGS = "compiler.cpp.extra_flags=-include Arduino.h"

# Function to compile the sketch
function Compile {
    Write-Host "Compiling the sketch..."
    $logFile = "build.log"
    & arduino-cli compile --fqbn $FQBN --board-options $BOARD_OPTIONS --build-path $BUILD_CACHE --jobs $JOBS --build-property $COMPILER_FLAGS --log-file $logFile --log-level info $SKETCH_DIR
    if ($LASTEXITCODE -eq 0) {
        Write-Host "Compilation successful. Check $logFile for details."
    } else {
        Write-Host "Compilation failed. Check $logFile for errors."
    }
}

# Function to upload to board
function Upload {
    Write-Host "Uploading to board on port $PORT..."
    & arduino-cli upload --fqbn $FQBN --board-options $BOARD_OPTIONS --port $PORT --input-dir $BUILD_CACHE $SKETCH_DIR
}

# Function to compile and upload
function Deploy {
    Compile
    if ($LASTEXITCODE -eq 0) {
        Upload
    }
}

# Function to clean build cache
function Clean {
    Write-Host "Cleaning build cache..."
    & arduino-cli cache clean
}

# Function to list available boards/ports
function ListPorts {
    Write-Host "Listing available boards and ports..."
    & arduino-cli board list
}

# Function to monitor serial output
function Monitor {
    Write-Host "Monitoring serial output on port $PORT..."
    & arduino-cli monitor --port $PORT --fqbn $FQBN --board-options $BOARD_OPTIONS
}

# Function to reset the device
function ResetDevice {
    Write-Host "Resetting device on port $PORT..."
    try {
        $serialPort = New-Object System.IO.Ports.SerialPort $PORT, 9600, None, 8, One
        $serialPort.Open()
        $serialPort.DtrEnable = $false  # DTR low to reset
        $serialPort.RtsEnable = $true   # RTS high
        Start-Sleep -Milliseconds 100
        $serialPort.DtrEnable = $true   # DTR high
        $serialPort.RtsEnable = $false  # RTS low
        Start-Sleep -Milliseconds 100
        $serialPort.Close()
        Write-Host "Device reset complete."
    } catch {
        Write-Host "Failed to reset device: $_"
    }
}

switch ($Action.ToLower()) {
    "compile" { Compile }
    "upload" { Upload }
    "deploy" { Deploy }
    "clean" { Clean }
    "monitor" { Monitor }
    "listports" { ListPorts }
    "reset" { ResetDevice }
    default { Write-Host "Usage: .\build.ps1 [compile|upload|deploy|clean|monitor|listports|reset]"; exit 1 }
}