# PC controller tester and ESP32-C3 relay

This package uses the Windows SDL/HID stack to read a paired iPega PG-SW038
and forwards controller state over USB serial. It does not require the ESP32-C3
to support Bluetooth Classic.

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
uv run --project package hover-relay --hid-dump --hid-index 0 --count 100
```

Move one control at a time while collecting the hexadecimal reports. This
confirms whether the PG-SW038 exposes usable input through its Windows HID
driver even when SDL does not classify it as a joystick.

The verified PG-SW038 gamepad interface is normally listed as HID index `2`
on this machine. Relay it directly, bypassing SDL:

```powershell
uv run --project package hover-relay --hid --hid-index 2 --port COM7
```

The default SDL layout is left stick axes 0/1, right stick axes 2/3, triggers
axes 4/5, and buttons as a bit mask. Use the printed values to confirm the
controller mapping before connecting the board.

## Relay to the ESP32-C3

Open `package\esp32_c3_relay\esp32_c3_relay.ino` in Arduino IDE, or compile it
with Arduino CLI after installing the ESP32 core and U8g2:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32c3 --board-options CDCOnBoot=cdc package\esp32_c3_relay
arduino-cli upload --fqbn esp32:esp32:esp32c3 --board-options CDCOnBoot=cdc --port COM7 package\esp32_c3_relay
```

Then start the relay:

```powershell
uv run --project package hover-relay --port COM7
```

The serial protocol is newline-delimited ASCII:

```text
JOY,sequence,leftX,leftY,rightX,rightY,leftTrigger,rightTrigger,buttons
```

The ESP32 stops movement input and returns throttle toward zero if no packet is
received for 250 ms.
