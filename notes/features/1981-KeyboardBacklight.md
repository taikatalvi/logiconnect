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
| 0 | 1 | [?] | — |
| 1 | 1 | [?] | — |
| 2 | 1 | [?] | — |

All three bytes are stored in the `Report` structure (three `ushort` fields). Field names are not visible in the code [?].
