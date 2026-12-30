


# ESP32-C3 controller UI and relay

This project contains two controller paths:

1. The original ESP32-C3 BLE Xbox client in `hoverControl.ino`.
2. A PC HID-to-USB relay for the Bluetooth Classic iPega PG-SW038 in
   `package\`.

The relay path is currently the verified path for the PG-SW038. The PC pairs
with the controller over Bluetooth Classic, reads its HID reports, and sends
newline-delimited input packets to the ESP32-C3 over USB serial.

## System architecture

```text
iPega PG-SW038
    Bluetooth Classic HID
             |
             v
Windows PC / Python relay
    USB CDC serial, 115200 baud
             |
             v
ESP32-C3 relay sketch -> SSD1306 OLED over I2C
```

The ESP32-C3 supports Bluetooth Low Energy (BLE), but not Bluetooth Classic.
Therefore it cannot connect directly to the PG-SW038 in its documented
Bluetooth 3.0 mode. The controller-to-PC Bluetooth link and the
PC-to-ESP32 USB link are separate transports.

## Prerequisites

- **Windows 10/11** with PowerShell
- **Arduino CLI** (automatically installed via `install.ps1`)
- **ESP32 Board Support** (installed via Arduino CLI)
- **Required Libraries**:
  - BLE-Gamepad-Client by Tomasz Bekas
  - NimBLE-Arduino by h2zero
  - U8g2 by olikraus
  - Adafruit VL53L0X
  - DFRobot BMI160
- **Hardware**:
  - ESP32-C3 board
  - SSD1306 OLED display (72x40 pixels, I2C)
  - TOF200C-VL53L0X distance sensor
  - GY-BMI160 inertial sensor
  - Xbox controller (for BLE connection)
  - Optional iPega PG-SW038 bridge: see `package\README.md`

## ESP32-C3 development details

- Board FQBN: `esp32:esp32:esp32c3`
- The ESP32-C3 board uses GPIO 6 for SCL and GPIO 5 for SDA.
- `hoverControl.ino` shares that I2C bus between the OLED, VL53L0X, and
  BMI160. The VL53L0X uses address `0x29`; the BMI160 should use `0x68`
  (SDO connected to GND) or `0x69` (SDO connected to 3.3 V).
- The VL53L0X is configured with the Adafruit long-range profile. Distance
  values are 16-bit millimeters; only measurements with range status `0` and
  values from 0 to 2000 mm are accepted.
- Connect sensor grounds to ESP32 ground and power the sensors from 3.3 V.
  Do not connect a 5 V I2C pull-up to the ESP32-C3.
- The display driver is U8g2 with a 128x64 SSD1306 buffer; the physical
  72x40 display is drawn at an offset inside that buffer.
- The relay serial speed is `115200` baud.
- Analogue controller samples are decimated to 30 Hz by default while the
  Windows HID reader polls at up to 200 Hz. Button transitions use separate
  `BTN` packets, are queued ahead of analogue updates, and are discarded after
  350 ms if the serial link cannot keep up.
- **USB CDC On Boot must be enabled**. Without
  `--board-options CDCOnBoot=cdc`, flashing succeeds through the ROM
  bootloader but the running sketch does not receive data through the native
  USB Serial/JTAG COM port.
- The relay applies a 250 ms input timeout and clears the throttle and stick
  state if packets stop arriving.

## WireViz wiring guide

Open `schematics.yaml` in [WireViz Online](https://www.wireviz.app/) and
generate the diagram from the YAML source. The connector pin order in the
diagram is significant:

| Device | Connector order / relevant signals |
| --- | --- |
| ESP32-C3 connector | 1=5V, 2=3V3, 3=GND, 4=GPIO6/SCL, 5=GPIO5/SDA, 6=GPIO0/servo, 7=GPIO1/ESC |
| ToF module | 1=VIN, 2=GND, 3=SDA, 4=SCL |
| BMI160 header | 1=VIN, 2=GND, 3=SCL, 4=SDA |

The BMI160 connection is intentionally crossed in `schematics.yaml` so its
physical SCL/SDA header order reaches ESP32 GPIO6/GPIO5 correctly. The shared
I2C bus is therefore:

```text
ESP32 GPIO5 (SDA) ---- OLED SDA, ToF SDA, BMI160 SDA
ESP32 GPIO6 (SCL) ---- OLED SCL, ToF SCL, BMI160 SCL
ESP32 3V3        ----- sensor/module logic power
ESP32 GND        ----- sensor and signal ground
```

For the actuator wires, GPIO0 is the servo signal and GPIO1 is the ESC signal.
The servo red wire must be powered from a regulated 4.8–6.0 V supply; the
ESP32 3.3 V pin is not a servo supply. The ESC in this design has no BEC, so
its battery input must not be used to power the servo or sensors. Connect the
servo and ESC signal grounds to ESP32 GND, but keep motor and servo current
out of the ESP32 ground/power traces where possible. Never connect a 7.4 V
propulsion rail to an ESP32, sensor, or servo logic pin.

Before applying power, use the WireViz colors and labels as a continuity
check, then verify with a meter that the I2C idle-high level is 3.3 V. Keep
the propeller removed during all ESC tests.

Build and upload the relay explicitly with USB CDC enabled:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32c3 `
  --board-options CDCOnBoot=cdc package\esp32_c3_relay
arduino-cli upload --fqbn esp32:esp32:esp32c3 `
  --board-options CDCOnBoot=cdc --port COM4 package\esp32_c3_relay
```

The board may enumerate on a different COM port after reconnecting. Use
`.\build.ps1 listports` or inspect Windows Device Manager before uploading.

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

The direct Xbox sketch reports sensor initialization and readings at 9600 baud.
A missing sensor is reported but does not prevent the controller and OLED from
running.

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
.\build.ps1 debug      # Reset, print board details, and capture sensor startup
.\build.ps1 capture -Seconds 15 -LogFile tof-debug.log
```

The `debug` and `capture` actions use COM6 by default, reset the board through
USB CDC, print the I2C scan and sensor telemetry, and save the captured output
to `debug.log` (or the path supplied with `-LogFile`). They do not upload
firmware.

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

For the iPega PG-SW038, use the PC bridge in `package\README.md`. The
controller uses Bluetooth Classic while the ESP32-C3 supports BLE only.

## Project Structure

- `hoverControl.ino`: Original BLE Xbox client and OLED UI
- `package\esp32_c3_relay\esp32_c3_relay.ino`: PC relay receiver and OLED UI
- `package\src\hover_relay\`: Windows HID reader, protocol, and serial sender
- `package\tests\`: Python protocol and HID parsing tests
- `install.ps1`: Installation script
- `build.ps1`: Build and management script
- `Makefile`: Legacy makefile (replaced by `build.ps1`)
- `README.md`: This file

## Troubleshooting

- **Port not found**: Run `.\build.ps1 listports` to check available ports
- **Compilation errors**: Ensure all libraries are installed via `install.ps1`
- **Upload fails**: Try `.\build.ps1 reset` to reset the board
- **VL53L0X is found at `0x29` but initialization reports status `-6`**:
  the I2C wiring and address are working, but the sensor failed its internal
  reference-SPAD ranging calibration. Power-cycle the ToF board, keep its
  cover/window clear and pointed at a nearby matte target, and test with short
  SDA/SCL wires and a stable 3.3 V supply. If it continues to fail while the
  BMI160 and OLED work, verify that the module is a genuine VL53L0X-compatible
  board; an I2C acknowledgment alone does not prove full VL53L0X compatibility.
  Measure voltage directly between the ToF board's `VIN` and `GND`: the
  project's I2C bus is intended to be 3.3 V. A measured 3.9 V must not be
  connected to a bare VL53L0X VDD rail, and it can also overdrive ESP32 I2C
  pull-ups if the module ties SDA/SCL to VIN. Only apply 3.9 V when the exact
  breakout documentation confirms that its `VIN` input has a regulator and
  level shifting; otherwise use a regulated 3.3 V supply.
- **No BLE connection**: Ensure Xbox controller is in pairing mode
- **iPega connection**: Pair the controller with Windows, then run the PC
  tester or relay from `package\README.md`
- **COM port opens but relay writes time out**: Reflash with
  `--board-options CDCOnBoot=cdc`; the default ESP32-C3 board option disables
  application USB CDC even though upload still works.
- **Controller is paired but SDL lists no gamepad**: Use the raw HID mode
  documented in `package\README.md`. The PG-SW038 may appear as a generic
  Bluetooth HID device rather than an SDL joystick.

## Performance

- Compilation time: ~24-26 seconds (using `--build-path`)
- Memory usage: 54% program space, 7% RAM
- BLE stack: NimBLE for low power consumption

## Development Notes

This project uses Arduino CLI for building instead of the Arduino IDE, providing a command-line workflow suitable for automation and CI/CD. Key challenges encountered during setup included:

- **Arduino CLI Installation**: Chocolatey installation failed on Windows due to permissions; resolved with manual download and PATH configuration.
- **PATH Management**: Ensuring Arduino CLI is accessible across sessions required permanent user PATH updates.
- **Build Tooling**: Adapted Makefile to PowerShell (`build.ps1`) for Windows compatibility, translating targets to functions.
- **Build Paths**: Switched from deprecated `--build-cache-path` to `--build-path` for better performance and reliability.
- **Logging**: Implemented output redirection to `build.log` for clean console output and detailed error capture.
- **Device Reset**: Added serial port manipulation for hardware reset, as Arduino CLI lacks a built-in reset command.

The PG-SW038 was verified in Windows Android mode (`Y + Home` held for two
seconds). Windows exposes it as a ShanWan HID device with VID `0x1949` and PID
`0x0402`. Its gamepad HID interface uses report ID `7`, four unsigned 8-bit
axes, a 16-bit button field, and two 8-bit trigger values. The Python relay
normalizes axes to `-1.0..1.0`, triggers to `0.0..1.0`, and forwards the
resulting `JOY` packet to the ESP32-C3. `BTN` packets carry button-state
transitions independently so decimating analogue samples does not discard
short button presses.

The firmware now generates safe PWM outputs on GPIO0 (servo) and GPIO1 (ESC).
The left-stick X axis controls steering, the right-minus-left trigger value
controls throttle, and B toggles ESC arm/disarm. A cycles the selectable
throttle modes: mode 0 is direct, mode 1 is smooth (the default), and mode 2
is additive. Arming is accepted only with both triggers released, holds the
ESC at minimum for three seconds, and disarms when the controller disconnects.
Test with the propeller removed and the servo mechanically unloaded.

The setup prioritizes reliability, with automated installation, comprehensive logging, and cross-platform compatibility. Check `build.log` after compilation for diagnostics.
