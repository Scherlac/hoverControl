from __future__ import annotations

import serial

from .protocol import InputState


class SerialRelay:
    def __init__(self, port: str, baudrate: int = 115200) -> None:
        self._serial = serial.Serial(
            port,
            baudrate=baudrate,
            timeout=1,
            write_timeout=1,
        )

    def __enter__(self) -> "SerialRelay":
        return self

    def __exit__(self, *_: object) -> None:
        self.close()

    def send(self, state: InputState) -> None:
        self._serial.write(state.encode())

    def close(self) -> None:
        if self._serial.is_open:
            self._serial.close()
