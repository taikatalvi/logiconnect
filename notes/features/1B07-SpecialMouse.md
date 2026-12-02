# 0x1B07 SpecialMouse

Class: `devio::Feature1B07SpecialMouse` (asynchronous, commands through vtable slot `+0x38`,
response parsing in lambdas).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The function numbers match notes/02 (0..3).

## Function 0 — GetCapabilities

Request: no parameters.

Response (needs at least 1 byte, otherwise error code 2) — two bits of byte 0:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 0) | raw XY supported | — |
| 0 | 1 bit (bit 1) | raw wheel supported | — |

[asm] `feature_1b07_special_mouse::build_capability` @ 0x100a3f134 logs them as
`device caps raw_xy=%d raw_wheel=%d` and requests CID list 1 when bit 0 is set, list 2 when bit 1 is set.

## Function 1 — GetSupportedCIDList

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | list selector: **1** = raw-XY-capable controls, **2** = raw-wheel-capable controls [asm] | — |

Response (needs at least 16 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | bitmap over the 0x1B10 control list: bit `j` of byte `i` set → control index `8*i + j` is capable [asm, lambda @ 0x100a43ea0] | — |

## Function 2 — SetMouseReporting

Accepts a `MouseReporting` structure (ushort at offset 0, byte at offset 2).

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | reporting — bit 0 = raw XY, bit 1 = raw wheel [asm, `enable_reporting` @ 0x100a42d0c] | — |

The CID must be present in the 0x1B10 control list (log `not in 0x1B10 control list; cannot enable reporting`).

Response (lambda, needs at least 3 bytes): checks the echo — the cid (0–1, big-endian) and byte 2
must match what was sent; it has no output fields of its own.

## Function 3 — GetMouseReporting

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Response (lambda, needs at least 3 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) — must match the request, otherwise error | big-endian |
| 2 | 1 | reporting — flag byte | — |

## Notifications

`onFeatureReport(int event, data)` — two event numbers, both producing the event
`IIFeature1B07SpecialMouse::Report`.

### event 0 — RawXYReport

Needs at least 4 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | x (signed) | big-endian |
| 2 | 2 | y (signed) | big-endian |

Consumer: `feature_1b07_special_mouse::RawXYReport(short, short)` (log `RawXYReport(%d, %d)`) [code].

### event 1 — RawWheelReport

Needs at least 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | low 4 bits (bits 0–3) | periods | — |
| 0 | bit 4 | hires | — |
| 1 | 2 | delta (signed) | big-endian |

Consumer: `RawWheelReport(unsigned char periods, bool hires, short delta)` with log
`RawWheelReport(periods=%d, hires=%d, delta=%d)` [code]; the bit split is the same as 0x1B04 event 4 [asm].
