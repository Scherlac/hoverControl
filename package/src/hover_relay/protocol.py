from __future__ import annotations

from dataclasses import dataclass


@dataclass(frozen=True)
class InputState:
    sequence: int
    left_x: float
    left_y: float
    right_x: float
    right_y: float
    left_trigger: float
    right_trigger: float
    buttons: int

    def encode(self) -> bytes:
        values = (
            "JOY",
            str(self.sequence),
            *(f"{value:.4f}" for value in (
                self.left_x,
                self.left_y,
                self.right_x,
                self.right_y,
                self.left_trigger,
                self.right_trigger,
            )),
            str(self.buttons),
        )
        return (",".join(values) + "\n").encode("ascii")

    @classmethod
    def neutral(cls, sequence: int) -> "InputState":
        return cls(sequence, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0)


@dataclass(frozen=True)
class ButtonEvent:
    sequence: int
    buttons: int

    def encode(self) -> bytes:
        return f"BTN,{self.sequence},{self.buttons}\n".encode("ascii")
