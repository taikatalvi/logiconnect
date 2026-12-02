# 0x1981 KeyboardBacklight

Class: `devio::Feature1981KeyboardBacklight` (synchronous).
A separate class from 0x1983 (also KeyboardBacklight) — do not confuse.

Synchronous calls go through vtable slot `+0x18`. Offsets — from byte 4 of the packet.

## Function 0 — GetBacklightDuration

Request: no parameters.

Response (at least 1 byte needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | duration | — |

Trace: `GetBacklightDuration(*duration = %d)`.

## Function 1 — SetBacklightDuration

Request (1-byte buffer; the low byte of a `short` is sent):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | duration | — |

Response: not decoded. Trace: `SetBacklightDuration(*duration = %d)`.

## Notifications

`onFeatureReport` — `Report::onBacklightChangeEvent`. The event number is not checked;
the payload is read directly (at least 3 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | backlight level (0..100, see below) [asm] | — |
| 1 | 1 | [?] (ignored by the agent) | — |
| 2 | 1 | [?] (ignored by the agent) | — |

All three bytes are zero-extended into three `short` fields and passed as
`onBacklightChangeEvent(short b0, short b1, short b2)` [asm]. The agent
(`feature_1981_keyboard_backlight::onBacklightChangeEvent` @ 1009d2c70) uses only `b0`: it becomes
`backlight.Backlight.Info.level`, broadcast as is, and a notification level is derived as
`v == 0 → 0; else ceil(v/25) + 2`, capped to 7 when `ceil(v/25) > 3` (so 1–25→3, 26–50→4, 51–75→5,
76–100→6) [asm] — consistent with a 0..100 percentage. Names of bytes 1 and 2 remain [?].
The agent never calls Get/SetBacklightDuration [asm: no route handler in the 1981 wrapper].
