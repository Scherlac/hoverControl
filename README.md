


# ESP32 C3 Xbox UI

This project implements a BLE (Bluetooth Low Energy) gamepad client for the ESP32-C3 microcontroller, displaying Xbox controller input on an OLED screen. It uses the NimBLE stack for efficient BLE communication and U8g2 for graphics.

## Prerequisites

- **Windows 10/11** with PowerShell
- **Arduino CLI** (automatically installed via `install.ps1`)
- **ESP32 Board Support** (installed via Arduino CLI)
- **Required Libraries**:
  - BLE-Gamepad-Client by Tomasz Bekas
  - NimBLE-Arduino by h2zero
  - U8g2 by olikraus
- **Hardware**:
  - ESP32-C3 board
  - SSD1306 OLED display (72x40 pixels, I2C)
  - Xbox controller (for BLE connection)

## Installation

Run the installation script to set up Arduino CLI, ESP32 core, and required libraries:

```powershell
.\install.ps1
```

This script:
- Downloads and installs Arduino CLI if not present
- Installs the ESP32 core
- Installs necessary Arduino libraries
- Updates the system PATH for Arduino CLI

## Building and Uploading

Use the build script for all compilation and upload tasks:

```powershell
# Compile the project
.\build.ps1 compile

# Upload to board
.\build.ps1 upload

# Compile and upload in one step
.\build.ps1 deploy

# Other actions
.\build.ps1 clean      # Clean build cache
.\build.ps1 monitor    # Monitor serial output
.\build.ps1 listports  # List available boards/ports
.\build.ps1 reset      # Reset the ESP32 device
```

### Configuration

Edit `build.ps1` to adjust:
- `$PORT`: Serial port (e.g., "COM7")
- `$FQBN`: Board FQBN ("esp32:esp32:esp32c3")
- `$JOBS`: Parallel compilation jobs (default 16)

## Usage

1. Connect the ESP32-C3 and OLED display
2. Run `.\build.ps1 deploy` to build and upload
3. The device will scan for Xbox controllers via BLE
4. Connect an Xbox controller; input will display on the OLED
5. Left stick position shown as a circle on screen
6. Right trigger controls throttle visualization

## Project Structure

- `esp32_c3_xbox_ui.ino`: Main Arduino sketch
- `install.ps1`: Installation script
- `build.ps1`: Build and management script
- `Makefile`: Legacy makefile (replaced by `build.ps1`)
- `README.md`: This file

## Troubleshooting

- **Port not found**: Run `.\build.ps1 listports` to check available ports
- **Compilation errors**: Ensure all libraries are installed via `install.ps1`
- **Upload fails**: Try `.\build.ps1 reset` to reset the board
- **No BLE connection**: Ensure Xbox controller is in pairing mode

## Performance

- Compilation time: ~24-26 seconds (using `--build-path`)
- Memory usage: 54% program space, 7% RAM
- BLE stack: NimBLE for low power consumption
