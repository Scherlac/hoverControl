# Build script for ESP32 C3 Xbox UI project
# Equivalent to Makefile, using PowerShell
# Requires Arduino CLI installed (run install.ps1 first)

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
$JOBS = 4  # Number of parallel jobs for compilation
$PORT = "COM3"  # Replace with your actual port

# Function to compile the sketch
function Compile {
    Write-Host "Compiling the sketch..."
    & arduino-cli compile --fqbn $FQBN --build-cache-path $BUILD_CACHE --jobs $JOBS $SKETCH_DIR
}

# Function to upload to board
function Upload {
    Write-Host "Uploading to board on port $PORT..."
    & arduino-cli upload --fqbn $FQBN --port $PORT $SKETCH_DIR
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

# Function to monitor serial output
function Monitor {
    Write-Host "Monitoring serial output on port $PORT..."
    & arduino-cli monitor --port $PORT --fqbn $FQBN
}

# Main logic: accept command line argument
param(
    [string]$Action = "compile"
)

switch ($Action.ToLower()) {
    "compile" { Compile }
    "upload" { Upload }
    "deploy" { Deploy }
    "clean" { Clean }
    "monitor" { Monitor }
    default { Write-Host "Usage: .\build.ps1 [compile|upload|deploy|clean|monitor]"; exit 1 }
}