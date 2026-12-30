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
$esp32IndexUrl = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"
$configPath = Join-Path $env:LOCALAPPDATA "Arduino15\arduino-cli.yaml"
if (!(Test-Path $configPath)) {
    arduino-cli config init
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Failed to initialize Arduino CLI configuration."
        exit 1
    }
}
arduino-cli config add board_manager.additional_urls $esp32IndexUrl
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to configure the ESP32 package index."
    exit 1
}
arduino-cli core update-index
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to update the Arduino core index."
    exit 1
}
arduino-cli core install esp32:esp32
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to install the ESP32 core."
    exit 1
}

# Update library index
Write-Host "Updating library index..."
arduino-cli lib update-index
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to update the Arduino library index."
    exit 1
}

# Install required libraries
Write-Host "Installing BLE-Gamepad-Client library..."
arduino-cli lib install "BLE-Gamepad-Client@0.11.0"
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to install BLE-Gamepad-Client."
    exit 1
}

Write-Host "Installing NimBLE-Arduino library..."
arduino-cli lib install "NimBLE-Arduino"
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to install NimBLE-Arduino."
    exit 1
}

Write-Host "Installing U8g2 library..."
arduino-cli lib install "U8g2"
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to install U8g2."
    exit 1
}

Write-Host "Installing Adafruit VL53L0X library..."
arduino-cli lib install "Adafruit_VL53L0X"
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to install Adafruit VL53L0X."
    exit 1
}

Write-Host "Installing DFRobot BMI160 library..."
arduino-cli lib install "DFRobot_BMI160"
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to install DFRobot BMI160."
    exit 1
}

Write-Host "Installation complete."