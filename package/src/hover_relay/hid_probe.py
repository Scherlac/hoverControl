from __future__ import annotations

from typing import Any

import hid

from .protocol import InputState


def list_hid_devices() -> list[dict[str, Any]]:
    devices = [
        device for device in hid.enumerate()
        if device.get("vendor_id") == 0x1949
        and device.get("product_id") == 0x0402
    ]
    return sorted(
        devices,
        key=lambda device: (
            device.get("usage_page") != 1 or device.get("usage") != 2,
            device.get("usage_page", 0),
        ),
    )


def dump_reports(device_index: int, count: int, timeout_ms: int) -> None:
    devices = list_hid_devices()
    if not devices:
        raise SystemExit("No PG-SW038 HID interface found.")
    if device_index < 0 or device_index >= len(devices):
        raise SystemExit(f"HID index must be between 0 and {len(devices) - 1}.")
    if count <= 0 or timeout_ms <= 0:
        raise SystemExit("--count and --timeout must be greater than zero.")

    device = hid.device()
    device.open_path(devices[device_index]["path"])
    try:
        print("Reading raw HID reports; move sticks and press buttons.")
        for _ in range(count):
            report = device.read(64, timeout_ms)
            if report:
                print(" ".join(f"{byte:02x}" for byte in report))
    finally:
        device.close()


def decode_report(report: list[int], sequence: int) -> InputState | None:
    if len(report) < 11 or report[0] != 7:
        return None

    def axis(offset: int) -> float:
        return max(-1.0, min(1.0, (report[offset] - 128) / 127.0))

    return InputState(
        sequence,
        axis(1),
        axis(2),
        axis(3),
        axis(4),
        report[9] / 255.0,
        report[10] / 255.0,
        report[6] | (report[7] << 8),
    )


class HidControllerReader:
    """Read the verified ShanWan PG-SW038 gamepad HID report."""

    def __init__(self, device_index: int = 0) -> None:
        devices = list_hid_devices()
        if device_index < 0 or device_index >= len(devices):
            raise SystemExit(f"HID index must be between 0 and {len(devices) - 1}.")
        self._device = hid.device()
        self._device.open_path(devices[device_index]["path"])
        self._last = InputState.neutral(0)

    def read(self, sequence: int, timeout_ms: int = 100) -> InputState:
        try:
            report = self._device.read(64, timeout_ms)
        except OSError as error:
            raise RuntimeError("Could not read the PG-SW038 HID report.") from error
        state = decode_report(report, sequence)
        if state is None:
            return InputState(
                sequence, self._last.left_x, self._last.left_y,
                self._last.right_x, self._last.right_y,
                self._last.left_trigger, self._last.right_trigger,
                self._last.buttons,
            )

        self._last = state
        return self._last

    @staticmethod
    def neutral(sequence: int) -> InputState:
        return InputState.neutral(sequence)

    def close(self) -> None:
        self._device.close()
