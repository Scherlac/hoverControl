from hover_relay.protocol import ButtonEvent, InputState
from hover_relay.hid_probe import decode_report


def test_encode_is_ascii_newline_delimited() -> None:
    state = InputState(7, -1.0, 0.25, 0.0, 1.0, 0.5, 1.0, 5)

    assert state.encode() == b"JOY,7,-1.0000,0.2500,0.0000,1.0000,0.5000,1.0000,5\n"


def test_neutral_state_clears_all_inputs() -> None:
    assert InputState.neutral(12).encode() == b"JOY,12,0.0000,0.0000,0.0000,0.0000,0.0000,0.0000,0\n"


def test_button_event_is_compact_and_ordered() -> None:
    assert ButtonEvent(8, 0x0105).encode() == b"BTN,8,261\n"


def test_decodes_pg_sw038_gamepad_report() -> None:
    report = [7, 255, 0, 128, 64, 136, 0x05, 0x01, 0, 128, 255]

    assert decode_report(report, 3) == InputState(
        3, 1.0, -1.0, 0.0, -64 / 127, 128 / 255, 1.0, 0x0105
    )
