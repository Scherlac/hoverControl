from __future__ import annotations

import pygame

from .protocol import InputState


def list_controllers() -> list[tuple[int, str]]:
    pygame.init()
    pygame.joystick.init()
    return [
        (index, pygame.joystick.Joystick(index).get_name())
        for index in range(pygame.joystick.get_count())
    ]


def _axis(joystick: pygame.joystick.Joystick, index: int) -> float:
    return joystick.get_axis(index) if index < joystick.get_numaxes() else 0.0


def _trigger(value: float) -> float:
    # SDL commonly reports triggers as -1..1, but some HID drivers report 0..1.
    return max(0.0, min(1.0, (value + 1.0) / 2.0 if value < 0.0 else value))


class ControllerReader:
    """Read the standard SDL layout used by most generic gamepads."""

    def __init__(self, index: int) -> None:
        pygame.init()
        pygame.joystick.init()
        self._joystick = pygame.joystick.Joystick(index)
        self._joystick.init()

    def read(self, sequence: int) -> InputState:
        pygame.event.pump()
        buttons = sum(
            (1 << button)
            for button in range(self._joystick.get_numbuttons())
            if self._joystick.get_button(button)
        )
        return InputState(
            sequence,
            _axis(self._joystick, 0),
            _axis(self._joystick, 1),
            _axis(self._joystick, 2),
            _axis(self._joystick, 3),
            _trigger(_axis(self._joystick, 4)),
            _trigger(_axis(self._joystick, 5)),
            buttons,
        )

    @staticmethod
    def neutral(sequence: int) -> InputState:
        return InputState.neutral(sequence)
