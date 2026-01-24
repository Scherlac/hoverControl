# Install script for ESP32 C3 Xbox UI project dependencies
# Run this script to install required tools

# Install Arduino CLI if not already installed
if (!(Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
    Write-Host "Installing Arduino CLI..."
    
    # Try using Chocolatey if available
    if (Get-Command choco -ErrorAction SilentlyContinue) {
        choco install arduino-cli -y
    } else {
        Write-Host "Chocolatey not found. Please install Chocolatey or download Arduino CLI manually from https://arduino.github.io/arduino-cli/installation/"
        exit 1
    }
} else {
    Write-Host "Arduino CLI is already installed."
}

# Install ESP32 core
Write-Host "Installing ESP32 core..."
arduino-cli core install esp32:esp32

# Install required libraries
Write-Host "Installing BLE-Gamepad-Client library..."
arduino-cli lib install "BLE-Gamepad-Client"

Write-Host "Installing NimBLE-Arduino library..."
arduino-cli lib install "NimBLE-Arduino"

Write-Host "Installing U8g2 library..."
arduino-cli lib install "U8g2"

Write-Host "Installation complete."