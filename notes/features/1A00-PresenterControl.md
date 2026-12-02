# 0x1A00 PresenterControl

Class: `devio::Feature1A00PresenterControl` (synchronous). Calls through vtable slot `+0x18`, the function number is the second argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The devio class itself has no field names. Names below come from the higher-level wrapper
`logi::devices::feature_1A00_presenter_control` (start @ 0x100a15a80, `_set_presenter_settings` @ 0x100a16e64,
`_vibrate` @ 0x100a17440, `_get_activate_vibration_flags` @ 0x100a17658) and its trace strings,
and from the protobuf message `logi.protocol.presenter.Settings` (fields `capabilities`=1 int32,
`time_alert`=2 bool, `battery_alert`=3 bool, `connection_alert`=4 bool, `vibration_intensity`=5 int32)
and `VibrationInfo` (`duration`=1 int32, `intensity`=2 int32, `presentation_alert`=3 bool, `device_id`=4 string),
whose descriptor is embedded in the agent [code]. The wrapper caches a `Settings` at `this+0x198`.

## Function 0 — GetFeatureInfo

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | fixed 0 (meaning unknown; always 0) [?] | — |

Response (at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | capabilities — stored sign-extended into `Settings.capabilities` (`this+0x1a8`) [asm]; individual bits not interpreted by the agent [?] | big-endian |

## Function 1 — Vibrate

Signature: `Vibrate(short, devio::Byte)`. The response is not decoded. Called from `_vibrate(VibrationInfo)` [asm]:
if `presentation_alert` is true and the cached "vibrate" flag (`time_alert`, bit 0 of the flags byte) is set →
`Vibrate(duration, 0)`; otherwise, if `intensity >= 1` → `Vibrate(duration, intensity & 0xFF)`; otherwise nothing is sent.

Request (3-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | duration (`VibrationInfo.duration`; unit not stated in the code [?]) [asm] | big-endian |
| 2 | 1 | intensity (`VibrationInfo.intensity`; 0 = presentation-alert vibration, presumably at the stored `vibration_intensity` [?]) [asm] | — |

## Function 2 — SetPresenterSettings

Signature: `SetPresenterSettings(Byte, Byte, short, Byte, short, Byte, Byte, Byte, Byte)`. The response is not decoded.

Request (11-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 — selector of what is written; observed values 8, 1, 4 (see below) [asm]; exact semantics [?] | — |
| 1 | 1 | argument 2 (= GetPresenterSettings response byte 0) — always 0 in the agent's calls; meaning [?] | — |
| 2 | 2 | argument 3 (= response bytes 1–2) — always 0; meaning [?] | big-endian |
| 4 | 1 | argument 4 (= response byte 3) — always 0; meaning [?] | — |
| 5 | 2 | argument 5 (= response bytes 4–5) — always 0; meaning [?] | big-endian |
| 7 | 1 | argument 6 (= response byte 6) — always 0; meaning [?] | — |
| 8 | 1 | argument 7 — vibration_intensity (= response byte 7) [asm] | — |
| 9 | 1 | argument 8 — vibration flags (= response byte 8) [asm] | — |
| 10 | 1 | argument 9 (= response byte 9) — always 0; meaning [?] | — |

Bytes 1..10 of the request mirror bytes 0..9 of the GetPresenterSettings response (shifted by the selector byte) [asm].

`_set_presenter_settings(Settings)` (and the same sequence in `feature_x1a00_presenter_control::SetPresenterSettings`
@ 0x100ae4350) issues three calls in a row, stopping at the first failure [asm]:

1. selector `0x08`, byte 9 = flags, all other bytes 0;
2. selector `0x01`, all other bytes 0 (purpose not stated [?]);
3. selector `0x04`, byte 8 = `Settings.vibration_intensity & 0xFF`, all other bytes 0.

Flags byte (`_get_activate_vibration_flags` @ 0x100a17658 / `GetActivateVibrationFlags` @ 0x100ae4b7c) [asm]:

| Bit | Meaning (from the trace string `vibrate=%s, connect_vibrate=%s, low_batt_vibrate=%s`) | Settings field |
|---|---|---|
| 0 | vibrate (timer alert vibration). Always written as 1 by the setter | `time_alert` |
| 1 | connect_vibrate | `connection_alert` |
| 2 | low_batt_vibrate | `battery_alert` |

## Function 3 — GetPresenterSettings

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | fixed 0 (meaning unknown; always 0) [?] | — |

Response (at least 9 bytes; the 10th byte is read only if length ≥ 10):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte — not used by the agent [?] | — |
| 1 | 2 | short — not used [?] | big-endian |
| 3 | 1 | Byte — not used [?] | — |
| 4 | 2 | short — not used [?] | big-endian |
| 6 | 1 | Byte — not used [?] | — |
| 7 | 1 | vibration_intensity → `Settings.vibration_intensity` [asm] | — |
| 8 | 1 | vibration flags: bit0 vibrate → `time_alert`, bit1 connect_vibrate → `connection_alert`, bit2 low_batt_vibrate → `battery_alert` [asm] | — |
| 9 | 1 | Byte (only when length ≥ 10) — not used [?] | — |

Read once in `feature_1A00_presenter_control::start` (@ 0x100a15a80), right after GetFeatureInfo [asm].
The set of response fields matches the structure of the `SetPresenterSettings` arguments.

## Notifications

The class has no `onFeatureReport`/`onUnexpectedResponse` handler.
