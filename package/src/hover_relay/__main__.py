from __future__ import annotations

import argparse
from collections import deque
import time

from .controller import ControllerReader, list_controllers
from .hid_probe import HidControllerReader, dump_reports, list_hid_devices
from .protocol import ButtonEvent
from .serial_relay import SerialRelay


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", help="ESP32 serial port, for example COM7")
    parser.add_argument("--controller", type=int, default=0)
    parser.add_argument("--rate", type=float, default=30.0)
    parser.add_argument("--list", action="store_true", help="list detected controllers and exit")
    parser.add_argument("--test", action="store_true", help="print controller input without opening serial")
    parser.add_argument("--hid-list", action="store_true", help="list raw PG-SW038 HID interfaces")
    parser.add_argument("--hid-dump", action="store_true", help="print raw PG-SW038 HID input reports")
    parser.add_argument("--hid-index", type=int, default=0)
    parser.add_argument("--hid", action="store_true", help="relay the PG-SW038 raw HID gamepad interface")
    parser.add_argument("--input-rate", type=float, default=200.0,
                        help="maximum HID polling rate in Hz")
    parser.add_argument("--count", type=int, default=20)
    parser.add_argument("--timeout", type=int, default=1000, help="HID read timeout in milliseconds")
    args = parser.parse_args()

    if args.hid_list:
        for index, device in enumerate(list_hid_devices()):
            print(f"{index}: VID={device['vendor_id']:04x} PID={device['product_id']:04x} "
                  f"path={device['path']!r}")
        return
    if args.hid_dump:
        dump_reports(args.hid_index, args.count, args.timeout)
        return
    if args.hid:
        if not args.port and not args.test:
            raise SystemExit("--port is required when relaying.")
        if args.rate <= 0 or args.input_rate <= 0:
            raise SystemExit("--rate and --input-rate must be greater than zero.")
        reader = HidControllerReader(args.hid_index)
        analog_interval = 1.0 / args.rate
        input_timeout_ms = max(1, int(1000.0 / args.input_rate))
        sequence = 0
        last_buttons: int | None = None
        button_events: deque[tuple[float, ButtonEvent]] = deque()
        next_analog = 0.0
        relay = SerialRelay(args.port) if args.port else None
        print(f"Relaying PG-SW038 HID interface {args.hid_index} at {args.rate:g} Hz.")
        try:
            while True:
                now = time.monotonic()
                state = reader.read(sequence, input_timeout_ms)
                if last_buttons is None:
                    last_buttons = state.buttons
                elif state.buttons != last_buttons:
                    button_events.append((now, ButtonEvent(sequence, state.buttons)))
                    last_buttons = state.buttons

                cutoff = now - 0.350
                while button_events and button_events[0][0] < cutoff:
                    button_events.popleft()

                if relay:
                    for _ in range(min(4, len(button_events))):
                        relay.send(button_events.popleft()[1])
                    if now >= next_analog:
                        relay.send(state)
                        next_analog = now + analog_interval
                elif now >= next_analog or button_events:
                    print(state)
                    next_analog = now + analog_interval
                sequence += 1
        except KeyboardInterrupt:
            pass
        finally:
            if relay:
                relay.send(ButtonEvent(sequence, 0))
                relay.send(reader.neutral(sequence))
                relay.close()
            reader.close()
        return

    controllers = list_controllers()
    if args.list:
        for index, name in controllers:
            print(f"{index}: {name}")
        return
    if not controllers:
        raise SystemExit("No controller found. Put the PG-SW038 in pairing mode and try again.")
    if args.controller < 0 or args.controller >= len(controllers):
        raise SystemExit(f"Controller index must be between 0 and {len(controllers) - 1}.")
    if not args.test and not args.port:
        raise SystemExit("--port is required when relaying.")
    if args.rate <= 0:
        raise SystemExit("--rate must be greater than zero.")

    reader = ControllerReader(args.controller)
    interval = 1.0 / args.rate
    sequence = 0
    print(f"Testing {controllers[args.controller][1]!r} at {args.rate:g} Hz."
          if args.test else
          f"Relaying {controllers[args.controller][1]!r} to {args.port} at {args.rate:g} Hz.")
    relay = SerialRelay(args.port) if args.port else None
    try:
        while True:
            state = reader.read(sequence)
            if relay:
                relay.send(state)
            else:
                print(state)
            sequence += 1
            time.sleep(interval)
    except KeyboardInterrupt:
        pass
    finally:
        if relay:
            relay.send(reader.neutral(sequence))
            relay.close()


if __name__ == "__main__":
    main()
