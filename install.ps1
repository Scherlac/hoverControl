# Install script for ESP32 C3 Xbox UI project dependencies
# Run this script to install required tools

$arduinoCliPath = "${env:USERPROFILE}\bin\arduino-cli.exe"
$extractPath = "${env:USERPROFILE}\bin"

# Ensure PATH includes the bin directory
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if ($userPath -notlike "*$extractPath*") {
    $newPath = "$userPath;$extractPath"
    [Environment]::SetEnvironmentVariable("Path", $newPath, "User")
}
$env:PATH = [Environment]::GetEnvironmentVariable("Path", "User") + ";" + [Environment]::GetEnvironmentVariable("Path", "Machine")

# Install Arduino CLI if not already installed
if (!(Test-Path $arduinoCliPath) -and !(Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
    Write-Host "Installing Arduino CLI..."
    
    Write-Host "Downloading Arduino CLI manually..."
    $url = "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip"
    $zipPath = "${env:TEMP}\arduino-cli.zip"
    if (!(Test-Path $extractPath)) { 
        New-Item -ItemType Directory -Path $extractPath -Force
    }
    Invoke-WebRequest -Uri $url -OutFile $zipPath
    Expand-Archive -Path $zipPath -DestinationPath $extractPath -Force
    
    # Verify installation
    if (!(Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
        Write-Host "Failed to install Arduino CLI."
        exit 1
    }
} else {
    Write-Host "Arduino CLI is already installed."
}

# Install ESP32 core
Write-Host "Installing ESP32 core..."
arduino-cli core install esp32:esp32

# Update library index
Write-Host "Updating library index..."
arduino-cli lib update-index

# Install required libraries
Write-Host "Installing BLE-Gamepad-Client library..."
arduino-cli lib install "BLE-Gamepad-Client@0.11.0"

Write-Host "Installing NimBLE-Arduino library..."
arduino-cli lib install "NimBLE-Arduino"

Write-Host "Installing U8g2 library..."
arduino-cli lib install "U8g2"

Write-Host "Installation complete."