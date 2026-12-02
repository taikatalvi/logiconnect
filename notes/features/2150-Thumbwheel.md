# 0x2150 Thumbwheel

Class: `devio::Feature2150Thumbwheel` (synchronous methods through vtable `+0x18`; `onUnexpectedResponse` is asynchronous, with a lambda).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Field names are absent in the code (the arguments are unnamed, except the enum types `Direction`, `ReportingMode`).

## Function 0 — GetThumbwheelInfo

Synchronous call `+0x18`, func 0. No parameters.

Response (needs at least 8 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value (`unsigned short&` argument) | big-endian (`>>8 \| <<8`) |
| 2 | 2 | 16-bit value (`unsigned short&` argument) | big-endian |
| 4 | 1 bit (bit 0) | `Direction` (`Direction&` argument, `byte4 & 1`) | — |
| 5 | 1 bit (bit 0) | flag (`bool&` argument) | — |
| 5 | 1 bit (bit 1) | flag (`bool&` argument) | — |
| 5 | 1 bit (bit 2) | flag (`bool&` argument) | — |
| 5 | 1 bit (bit 3) | flag (`bool&` argument) | — |
| 6 | 2 | 16-bit value (`unsigned short&` argument) | big-endian |

## Function 1 — GetThumbwheelStatus

Synchronous call `+0x18`, func 1. No parameters.

Response (needs at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `ReportingMode` (`ReportingMode&` argument; valid values are 0 and 1, otherwise the error `invalid reporting mode value`) | — |
| 1 | 1 bit (bit 0) | flag (`bool&` argument) | — |
| 1 | 1 bit (bit 1) | flag (`bool&` argument) | — |
| 1 | 1 bit (bit 2) | flag (`bool&` argument) | — |

## Function 2 — SetThumbwheelReporting

Synchronous call `+0x18`, func 2. `Feature::set_configured` is called before sending.

Request (2 bytes; arguments `Byte param_2`, `Byte param_3`, unnamed in the code):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | diverted (reporting mode: 0 = native, 1 = diverted) | — |
| 1 | 1 | inverted | — |

Names [asm]: `devio_feature_2150::internal_set_reporting(bool* diverted, bool* inverted)` @ 0x1008fec44
calls this with `(diverted, inverted)` (log `internal_set_reporting (diverted = %s, inverted = %s)`).
`get_reporting` reads GetThumbwheelStatus byte 0 as diverted and byte 1 bit 0 as inverted.

The response is not parsed (a success flag is returned).

## Notifications

### onFeatureReport(event, data) @ 1003f2f08

Publishes `IIFeature2150Thumbwheel::Event` — a wheel movement report. Bytes 0–5 are read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value (rotation/delta) | big-endian (`>>8 \| <<8`) |
| 2 | 1 | byte field | — |
| 3 | 1 | byte field | — |
| 4 | 1 | byte field | — |
| 5 | 1 bit (bit 1) | flag | — |
| 5 | 1 bit (bit 2) | flag | — |
| 5 | 1 bit (bit 3) | flag | — |

Packing [asm @ 0x1003f2f08]: an 8-byte word `rotation(BE16) | byte3 << 32 | byte2 << 40` (i.e. bytes 2–3
form a second BE16 value at struct +4) and a 4-byte word `byte4 | bit1(byte5) << 8 | bit2(byte5) << 16 |
bit3(byte5) << 24`. The consumer signature is
`OnThumbwheelEvent(short rotation, unsigned int <bytes 2–3>, RotationStatus <byte 4>, bool <bit1>, bool <bit2>, bool <bit3>)` [code].
The names of the uint and of the three bools are not present in the agent (public spec: timestamp, touch, proximity, single tap) [?].

### onUnexpectedResponse(func, swid, data) @ 1003f2704

Asynchronous: creates a `future`, and in the lambda (`onUnexpectedResponse lambda body @ 1003f5fa8`) it **re-calls `GetThumbwheelStatus`** (vtable `+0xb8`, reads `ReportingMode` and the flag byte), after which it publishes `IIFeature2150Thumbwheel::Event` with the freshly read status. The bytes of the unexpected packet themselves are not carried into the event; on failure the trace `GetThumbwheelStatus failed` is written.

## Not decoded

- Names of the event's uint (bytes 2–3) and three bools (byte 5 bits 1–3).
