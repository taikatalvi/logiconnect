# 0x2121 HiResWheel

Class: `devio::Feature2121HiResWheel` (mixed: most methods are synchronous through vtable `+0x18`, `Reset` is asynchronous through `+0x38`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Function numbers 0–4 are confirmed in `notes/02-feature-functions.md` and match the code.
Field names are absent in the code (the arguments are unnamed); the bit names are publicly known, but are not confirmed by the code, so they are not given here.

## Function 0 — GetWheelCapability

Synchronous call `+0x18`, func 0, cache argument = 1. No parameters.

Response (the minimum length is checked as ≥2 bytes; then the buffer is padded to 16 bytes, bytes 0–3 are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (`unsigned int&` argument) | — |
| 1 | 1 bit (bit 0) | flag (`bool&` argument) | — |
| 1 | 1 bit (bit 1) | flag (`bool&` argument) | — |
| 1 | 1 bit (bit 2) | flag (`bool&` argument) | — |
| 1 | 1 bit (bit 3) | flag (`bool&` argument) | — |
| 1 | 1 bit (bit 4) | flag (`bool&` argument) | — |
| 2 | 1 | byte 2 (`unsigned int&` argument) | — |
| 3 | 1 | byte 3 (`unsigned int&` argument) | — |

## Function 1 — GetWheelMode

Synchronous call `+0x18`, func 1. No parameters.

Response (needs at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 0) | flag byte, bit 0 (`bool&`) | — |
| 0 | 1 bit (bit 1) | flag byte, bit 1 (`bool&`) | — |
| 0 | 1 bit (bit 2) | flag byte, bit 2 (`bool&`) | — |
| 0 | 1 bit (bit 3) | flag byte, bit 3 (`bool&`) | — |
| 1 | 1 | byte 1 (`unsigned int&`) | — |
| 2 | 1 | byte 2 (`unsigned int&`) | — |

## Function 2 — SetWheelMode

Synchronous call `+0x18`, func 2. A trace is logged before sending.

Request (3 bytes). The flag byte is assembled bit by bit from the boolean arguments:
`bit0 = param_1`, `bit1 = param_2 (|2)`, `bit2 = param_3 (|4)`, `bit3 = param_6 (|8)`.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag byte (bits 0–3, see above) | — |
| 1 | 1 | byte 1 (`unsigned int param_4`, low byte) | — |
| 2 | 1 | byte 2 (`unsigned int param_5`, low byte) | — |

Response (echo, parsed the same way as function 1):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bits 0–3) | flag byte (`bool&` ×4) | — |
| 1 | 1 | byte 1 (`unsigned int&`) | — |
| 2 | 1 | byte 2 (`unsigned int&`) | — |

## Function 2 — Reset

Asynchronous call `+0x38`, func 2 (the same number as `SetWheelMode`). Returns `future<void>`.

Request (3 bytes, all zeros): `00 00 00`.

Response: the lambda body (`Reset lambda body @ 1003ea4e0`) only resolves the future with a vector result; no field parsing.

## Function 3 — GetRatchetSwitchState

Synchronous call `+0x18`, func 3. No parameters.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 0) | ratchet switch state (`bool&`) | — |

## Function 4 — GetAnalyticsData

Synchronous call `+0x18`, func 4. No parameters.

Response: the entire buffer is copied into `std::vector<Byte>` as a whole, without byte swapping (a raw copy, little-endian-like).

## Notifications

### onFeatureReport(event, data) @ 1003e7b8c

Event 0 — wheel movement report, published as `IIFeature2121HiResWheel::Report`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 4) | boolean flag (`byte0 >> 4 & 1`) | — |
| 0 | nibble (bits 0–3) | count/value (`byte0 & 0xf`, uint) | — |
| 1 | 2 | signed 16-bit (`(short)(b1<<8) \| b2`) | big-endian |
| 3 | 2 | signed 16-bit (`(short)(b3<<8) \| b4`) | big-endian |

Event 1 — ratchet switch, published as `IIFeature2121HiResWheel::RatchetSwitch`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 0) | switch state (`byte0 & 1`) | — |

### onUnexpectedResponse(func, swid, data) @ 1003e6c08

- `func == 4` → publishes `IIFeature2121HiResWheel::Report` (parsed as analytics/report).
- otherwise (wheel mode functions) → publishes `IIFeature2121HiResWheel::SettingChange`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 0) | flag (`byte0 & 1`) | — |
| 0 | 1 bit (bit 1) | flag (`byte0 >> 1 & 1`) | — |
| 0 | 1 bit (bit 2) | flag (`byte0 >> 2 & 1`) | — |
| 0 | 1 bit (bit 3) | flag (`byte0 >> 3 & 1`) | — |
| 1 | 1 | byte 1 (uint) | — |
| 2 | 1 | byte 2 (uint) | — |
