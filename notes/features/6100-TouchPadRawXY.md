# 0x6100 TouchPadRawXY

Class: `devio::Feature6100TouchPadRawXY` (synchronous, with notifications).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetTouchPadInfo

Request: no parameters (empty vector).

Response (at least 16 bytes required, `touchPadInfo_s`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | field A [?] | big-endian |
| 2 | 2 | field B [?] | big-endian |
| 4 | 1 | field C [?] | — |
| 5 | 1 | field D [?] | — |
| 6 | 1 | field E [?] | — |
| 7 | 1 | field F [?] | — |
| 8 | 1 | field G [?] | — |
| 9 | 1 | flag H (bit 0) [?] | — |
| 12 | 1 | field I [?] | — |
| 13 | 2 | field J [?] | big-endian |
| 15 | 1 | field K [?] | — |

Field names are absent in the code (no trace strings); they are marked [?]. Bytes 10–11
are not read. The two 16-bit fields at the start and field J are read with byte swapping
(big-endian).

## Function 1 — GetRawReportState

Request: no parameters.

Response (at least 1 byte required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rawReportState — current state | — |

The value is cached in the object (this+0x1b8).

## Function 2 — SetRawReportStateNow

The method `SetRawReportState` is a thin wrapper that calls `SetRawReportStateNow` (it has no separate
function number). Before sending, `Feature::set_configured` is checked.

Request (1 byte, `operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rawReportState — new state | — |

Response: only a success flag; the value is cached in this+0x1b8.

## Function 3 — GetGesturesHandlingOutput

Request: no parameters.

Response (at least 5 bytes required): the first 5 bytes are copied as is into the output vector,
without interpreting the fields.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 5 | gesturesHandlingOutput — opaque blob | — |

## Function 4 — SetGesturesHandlingOutput

Before sending, `Feature::set_configured` is checked. The input vector must be
no shorter than 5 bytes (otherwise error 0x2e), and it is passed as parameters without repacking.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | ≥5 | gesturesHandlingOutput — opaque blob | — |

Response: only a success flag.

## Notifications — onFeatureReport(event_id, data)

Both events require a payload no shorter than 16 bytes. Unknown event_ids
are logged as "Invalid event_id: %d from device".

- **event_id = 0** — the "raw" touchpad report (raw XY). Coordinates and flags are decoded
 for up to two touch points; the bit layout depends on the cached `rawReportState`
 (a separate branch for the value 0x41). For the exact bit decoding — see "Not decoded".
- **event_id = 1** — a report assembled from a fixed `Report` template; the payload bytes
 are not decoded.

## onUnexpectedResponse(func, swid, data)

Forms a `Report` into which it places only the function number of the unexpected response
(`func`, int). The payload is not decoded.

## Bit decoding of the `event_id = 0` event (raw XY)

The payload is exactly 16 bytes (indices 0–15 of the `data` vector). Fully decoded
from the `onFeatureReport` code @ 10042c334; field names are absent in the code (no trace
strings, the target is fields of the `Report` structure without symbols), so all semantic
names are marked `[?]`. In parentheses the offset in the `Report` object (`local_88`) is given
to link the row to a specific `store`.

### Dependence on `rawReportState` (this+0x1b8)

The coordinate width and the presence of some flags depend on the cached state:

- `rawReportState == 0x41` → coordinates are **14-bit** signed; the high-byte mask is
 `0x3F` (bits 0–5 are part of the coordinate, bit 5 is part of the number, not a flag).
- otherwise → coordinates are **13-bit** signed; the high-byte mask is `0x1F`
 (bits 0–4 are the coordinate, bit 5 is a separate flag `[?]`).

General coordinate formula (high byte first, two's complement):
`coord = sign_extend( (high_byte & mask) << 8 | low_byte )`, where
`mask = 0x3F` (14 bits) or `0x1F` (13 bits). In the code this is folded into the idiom
`(int)(short)(lo<<s | hi<<S) >> s` / `(int)((...)<<16) >> m`.

### Bit layout

| Offset (byte.bit) | Size | Field | Sign | Byte order | Dependence |
|---|---|---|---|---|---|
| 0–1 | 16 bits | report header/counter `[?]` (+0x18) | unsigned | big-endian | — |
| 2.7–2.6 | 2 bits | field `[?]` (+0x1c) | unsigned | — | — |
| 2.5 | 1 bit | flag `[?]` (+0x28) | — | — | only when `state != 0x41` (at 0x41 — part of X1) |
| 2.{4..0 \| 5..0} + 3 | 13/14 bits | X of point 1 (+0x24) | signed | big-endian (byte 2 high, byte 3 low) | 14 bits when `state==0x41`, otherwise 13 |
| 4.7–4.6 | 2 bits | field `[?]` (+0x20) | unsigned | — | — |
| 4.5 | 1 bit | flag `[?]` (+0x30) | — | — | only when `state != 0x41` |
| 4.{…} + 5 | 13/14 bits | Y of point 1 (+0x2c) | signed | big-endian (byte 4 high, byte 5 low) | same as X1 |
| 6 | 8 bits | field `[?]` (+0x34) | unsigned | — | — |
| 7 | 8 bits | field `[?]` (+0x38) | unsigned | — | — |
| 8.7–8.4 | 4 bits | field `[?]` (+0x3c, high nibble of byte 8) | unsigned | — | — |
| 8.0 | 1 bit | flag `[?]` (+0x64) | — | — | — |
| 8.1 | 1 bit | flag `[?]` (+0x65) | — | — | — |
| 8.2 | 1 bit | flag `[?]` (+0x66) | — | — | — |
| 8.3 | 1 bit | flag `[?]` (+0x67) | — | — | — |
| 9.7–9.6 | 2 bits | field `[?]` (+0x40, high 2 bits of byte 9) | unsigned | — | — |
| 9.5 | 1 bit | flag `[?]` (+0x4c) | — | — | only when `state != 0x41` |
| 9.{…} + 10 | 13/14 bits | X of point 2 (+0x48) | signed | big-endian (byte 9 high, byte 10 low) | same as X1 |
| 11.7–11.6 | 2 bits | field `[?]` (+0x44) | unsigned | — | — |
| 11.{…} + 12 | 13/14 bits | Y of point 2 (+0x50) | signed | big-endian (byte 11 high, byte 12 low) | same as X1 |
| 13 | 8 bits | field `[?]` (+0x58) | unsigned | — | — |
| 14 | 8 bits | field `[?]` (+0x5c) | unsigned | — | — |
| 15.7–15.4 | 4 bits | field `[?]` (+0x60, high nibble of byte 15) | unsigned | — | — |
| 15.3–15.0 | 4 bits | field `[?]` (+0x68, low nibble of byte 15) | unsigned | — | — |

The structure is symmetric: point 1 uses bytes 2–5, point 2 — bytes 9–12; for both the
high byte of X/Y contains 2 bits of "field" (bits 6–7) and — in 13-bit mode — a flag
(bit 5). Byte 8 is purely flags: the low nibble = 4 separate boolean flags, the high
nibble is a 4-bit field.

### Machine-code notes

- **NEON — not a swap (precedent 0x8123).** The line
 `NEON_ushl((ulong)CONCAT14(byte9, byte8), DAT_102990e88, 4)` is NOT a vector
 swap. `DAT_102990e88 = fc ff ff ff fa ff ff ff` = two int32 lanes
 `-4` and `-6`; `USHL` with a signed shift = a **right** shift. The input is a vector of two
 32-bit lanes `{byte8, byte9}`, the result is `{byte8 >> 4, byte9 >> 6}`,
 written as 8 bytes at +0x3c (+0x3c = `byte8>>4`, +0x40 = `byte9>>6`). That is,
 two ordinary scalar shifts assembled by the compiler into one `ushl.2s`.
- **Flag of Y of point 2 (+0x54).** In the code `+0x54` is written with the same value
 `bVar17 = byte9 bit5` as `+0x4c` (the X flag of point 2). Bit 5 of byte 11 as a separate
 flag is read nowhere — this is either flag reuse by the firmware or an artifact,
 but what is extracted from the code is precisely `byte9 bit5`, not `byte11 bit5`.
- **Mode 0x41 and flags +0x28/+0x30.** In the `state==0x41` branch the variables `local_138`/
 `local_13c` (bit5 flags of bytes 2/4) are not initialized, but are still written to
 `Report` — in 14-bit mode bit 5 is part of the coordinate, so these fields carry
 no meaning there.

## Not decoded

- The field names of `touchPadInfo_s` (function 0) and the field names of the `Report` of the `event_id=0` event
 — absent in the code (no structure symbols or trace strings), so they remain
 `[?]`. Cannot be recovered from the binary without symbols.
