# Build script for ESP32 C3 Xbox UI project
# Equivalent to Makefile, using PowerShell
# Requires Arduino CLI installed (run install.ps1 first)

param(
    [string]$Action = "compile",
    [int]$Seconds = 10,
    [string]$LogFile = "debug.log"
)

# Make the local Arduino CLI available for this process without changing the
# user's persistent PATH.
$extractPath = "${env:USERPROFILE}\bin"
$env:PATH = "$extractPath;$env:PATH"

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

function CaptureSerial {
    if ($Seconds -lt 1) {
        throw "Seconds must be at least 1."
    }

    Write-Host "Resetting and capturing COM output for $Seconds second(s)..."
    $serialPort = New-Object System.IO.Ports.SerialPort $PORT, 9600, None, 8, One
    $serialPort.ReadTimeout = 250
    $serialPort.DtrEnable = $false
    $serialPort.RtsEnable = $false
    try {
        $serialPort.Open()
        $serialPort.DiscardInBuffer()
        $serialPort.RtsEnable = $true
        Start-Sleep -Milliseconds 150
        $serialPort.DtrEnable = $true
        $serialPort.RtsEnable = $false

        $deadline = (Get-Date).AddSeconds($Seconds)
        $output = New-Object System.Text.StringBuilder
        while ((Get-Date) -lt $deadline) {
            $chunk = $serialPort.ReadExisting()
            if ($chunk.Length -gt 0) {
                [void]$output.Append($chunk)
                Write-Host -NoNewline $chunk
            }
            Start-Sleep -Milliseconds 100
        }

        [System.IO.File]::WriteAllText($LogFile, $output.ToString())
        Write-Host "`nSaved serial diagnostics to $LogFile"
    } finally {
        if ($serialPort.IsOpen) {
            $serialPort.Close()
        }
        $serialPort.Dispose()
    }
}

function Diagnose {
    Write-Host "=== Arduino board/port ==="
    & arduino-cli board list
    Write-Host "`n=== Firmware configuration ==="
    Write-Host "FQBN: $FQBN"
    Write-Host "Port: $PORT"
    Write-Host "USB:  $BOARD_OPTIONS"
    Write-Host "I2C: SDA=GPIO5, SCL=GPIO6, expected ToF=0x29, BMI160=0x68/0x69"
    CaptureSerial
}

switch ($Action.ToLower()) {
    "compile" { Compile }
    "upload" { Upload }
    "deploy" { Deploy }
    "clean" { Clean }
    "monitor" { Monitor }
    "listports" { ListPorts }
    "reset" { ResetDevice }
    "capture" { CaptureSerial }
    "debug" { Diagnose }
    "diagnose" { Diagnose }
    default { Write-Host "Usage: .\build.ps1 [compile|upload|deploy|clean|monitor|listports|reset|capture|debug] [-Seconds N] [-LogFile path]"; exit 1 }
}