# PC controller tester and ESP32-C3 relay

This package uses the Windows SDL/HID stack to read a paired iPega PG-SW038
and forwards controller state over USB serial. It does not require the ESP32-C3
to support Bluetooth Classic.

## Development transport details

The PG-SW038 is paired with Windows in Bluetooth Classic Android HID mode.
The ESP32-C3 is not paired with the controller. Python reads the controller
through the Windows HID stack and opens the ESP32 native USB Serial/JTAG CDC
port.

```text
PG-SW038 --Bluetooth Classic HID--> Windows
Windows --USB CDC serial, 115200 baud--> ESP32-C3
```

The ESP32-C3 has BLE but not Bluetooth Classic, so a direct PG-SW038-to-C3
connection is not used by this implementation.

## Test the controller on the PC

Put the PG-SW038 in Android mode (`Y + Home` for two seconds), pair it in
Windows, then run:

```powershell
uv run --project package --group test hover-relay --list
uv run --project package hover-relay --test
```

If `--list` reports no SDL gamepad, inspect the raw Windows HID interface:

```powershell
uv run --project package hover-relay --hid-list
uv run --project package hover-relay --hid-dump --hid-index 2 --count 100
```

Move one control at a time while collecting the hexadecimal reports. This
confirms whether the PG-SW038 exposes usable input through its Windows HID
driver even when SDL does not classify it as a joystick.

The verified PG-SW038 gamepad interface is normally listed as HID index `2`
on this machine. Interface `0` is a mouse-style collection; the other
interfaces expose keyboard, media, and gamepad collections. Relay the gamepad
interface directly, bypassing SDL:

```powershell
uv run --project package hover-relay --hid --hid-index 2 --port COM7
```

The default SDL layout is left stick axes 0/1, right stick axes 2/3, triggers
axes 4/5, and buttons as a bit mask. Use the printed values to confirm the
controller mapping before connecting the board.

For the verified raw HID path, report ID `7` contains four unsigned 8-bit
axes, a 16-bit button mask, and two 8-bit trigger values. The reader maps the
first four values to left X/Y and right X/Y, normalizes the triggers, and
preserves the button bits.

## Relay to the ESP32-C3

Open `package\esp32_c3_relay\esp32_c3_relay.ino` in Arduino IDE, or compile it
with Arduino CLI after installing the ESP32 core and U8g2:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32c3 --board-options CDCOnBoot=cdc package\esp32_c3_relay
arduino-cli upload --fqbn esp32:esp32:esp32c3 --board-options CDCOnBoot=cdc --port COM4 package\esp32_c3_relay
```

Replace `COM4` with the port reported for the board. The `CDCOnBoot=cdc`
option is required for the running sketch to receive data through the native
USB Serial/JTAG port. Upload can appear successful even when this option is
omitted, because the bootloader uses the USB interface independently.

Start the verified PG-SW038 relay with:

```powershell
uv run --project package hover-relay --hid --hid-index 2 --port COM4 --rate 30 --input-rate 200
```

The serial protocol is newline-delimited ASCII:

```text
JOY,sequence,leftX,leftY,rightX,rightY,leftTrigger,rightTrigger,buttons
BTN,sequence,buttons
```

Analogue values are decimated to `--rate` (30 Hz by default), while HID input
is sampled up to `--input-rate` (200 Hz by default). Button-state transitions
are sent as `BTN` packets so short presses are not lost between analogue
samples. Up to four queued button events are sent per relay cycle; events older
than 350 ms are discarded to prevent stale input from flooding the serial
link. The ESP32 stops movement input and returns throttle toward zero if no
packet is received for 250 ms.

## Development and diagnostics

Use this sequence when bringing up a new board or controller:

1. Pair the PG-SW038 with Windows using `Y + Home` for two seconds.
2. Run `--hid-list` and confirm the ShanWan device (`VID 1949`, `PID 0402`).
3. Run `--hid-dump --hid-index 2` and move one control at a time.
4. Compile and upload with `CDCOnBoot=cdc`.
5. Confirm the board's COM port, then start the `--hid` relay.
6. Stop the relay before opening a serial monitor because the relay owns the
   COM port.

The ESP32 relay only updates the OLED and applies input safety behavior. It
does not currently generate motor-control signals. Malformed packets are
ignored; if no valid packet arrives for 250 ms, the firmware clears the stick
state and returns throttle to zero.
