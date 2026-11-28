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
| 0 | 1 bit (bit 0) | cap0 [?] | — |
| 0 | 1 bit (bit 1) | cap1 [?] | — |

## Function 1 — GetSupportedCIDList

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index — start offset in the list | — |

Response (needs at least 16 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | cidBytes — 16 raw bytes of the CID list (copied into `vector<unsigned char>`) | — |

## Function 2 — SetMouseReporting

Accepts a `MouseReporting` structure (ushort at offset 0, byte at offset 2).

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | reporting — flag byte | — |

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
| 0 | 2 | x [?] | big-endian |
| 2 | 2 | y [?] | big-endian |

### event 1 — RawWheelReport

Needs at least 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | low 4 bits (bits 0–3) | field0 [?] (wheel count/direction) | — |
| 0 | bit 4 | flag [?] | — |
| 1 | 2 | value [?] | big-endian |

The field names x/y/value/flag are given by inference (the individual fields are not named in the trace) [?].
