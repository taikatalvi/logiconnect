# 0x6100 TouchPadRawXY

Class: `devio::Feature6100TouchPadRawXY` (synchronous, with notifications).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetTouchPadInfo

Request: no parameters (empty vector).

Response (at least 16 bytes required, `touchPadInfo_s`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | field A → `TouchDeviceInfo[0]` (likely X extent) [?] | big-endian |
| 2 | 2 | field B → `TouchDeviceInfo[1]` (likely Y extent) [?] | big-endian |
| 4 | 1 | field C — not used by the agent [?] | — |
| 5 | 1 | field D — not used by the agent [?] | — |
| 6 | 1 | field E — not used by the agent [?] | — |
| 7 | 1 | field F → `TouchDeviceInfo[5]` [?] | — |
| 8 | 1 | field G → `TouchDeviceInfo[4]` via map {1→1, 2→4, 3→3, 4→2}; other values throw `map::at` (likely origin/orientation) [?] | — |
| 9 | 1 | flag H (bit 0) — not used by the agent [?] | — |
| 12 | 1 | field I — not used by the agent [?] | — |
| 13 | 2 | field J → `TouchDeviceInfo[2]` and `[3]` (same value twice; likely resolution X/Y) [?] | big-endian |
| 15 | 1 | field K — not used by the agent [?] | — |

Struct `touchPadInfo_s`: +0 = A, +2 = B, +4..+8 = C..G, +9 = H, +0xa = I, +0xc = J, +0xe = K.
Bytes 10–11 are not read. The only consumer is `GestureEngineAdapter::set_touch_pad_info`
@ 0x1014e607c, which builds `TouchDeviceInfo {A, B, J, J, map(G), F, -1}` and passes it to
`GestureEngine::SetTouchDeviceInfo` [asm]. `TouchDeviceInfo` field names are not present in the
agent, so the semantic names above remain [?].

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
names are now bound from the consumer `logi::devices::devio_feature_6100::onDualXYData(DualXYData)`
@ 0x10091aed8, whose log prints the `DualXYData` members in order:
`timeStamp, finger1(x, y, width, height, fingerId), finger2(x, y, width, height, fingerId),
endOfFrame, button, numFingers` [asm]. `DualXYData` starts at `Report`+0x18, so a member at
`DualXYData+N` is the `Report` offset `N+0x18` given in parentheses below. Fields not printed by
that log stay `[?]`.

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
| 0–1 | 16 bits | timeStamp (+0x18) | unsigned | big-endian | — |
| 2.7–2.6 | 2 bits | 2-bit field (byte 2), not logged `[?]` (+0x1c) | unsigned | — | — |
| 2.5 | 1 bit | finger 1 X flag, not logged `[?]` (+0x28) | — | — | only when `state != 0x41` (at 0x41 — part of X1) |
| 2.{4..0 \| 5..0} + 3 | 13/14 bits | finger1.x (+0x24) | signed | big-endian (byte 2 high, byte 3 low) | 14 bits when `state==0x41`, otherwise 13 |
| 4.7–4.6 | 2 bits | 2-bit field (byte 4), not logged `[?]` (+0x20) | unsigned | — | — |
| 4.5 | 1 bit | finger 1 Y flag, not logged `[?]` (+0x30) | — | — | only when `state != 0x41` |
| 4.{…} + 5 | 13/14 bits | finger1.y (+0x2c) | signed | big-endian (byte 4 high, byte 5 low) | same as X1 |
| 6 | 8 bits | finger1.width (+0x34) | unsigned | — | — |
| 7 | 8 bits | finger1.height (+0x38) | unsigned | — | — |
| 8.7–8.4 | 4 bits | finger1.fingerId (+0x3c, high nibble of byte 8) | unsigned | — | — |
| 8.0 | 1 bit | endOfFrame (+0x64) | — | — | — |
| 8.1 | 1 bit | flag, not logged `[?]` (+0x65) | — | — | — |
| 8.2 | 1 bit | button (+0x66) | — | — | — |
| 8.3 | 1 bit | flag, not logged `[?]` (+0x67) | — | — | — |
| 9.7–9.6 | 2 bits | 2-bit field (byte 9), not logged `[?]` (+0x40, high 2 bits of byte 9) | unsigned | — | — |
| 9.5 | 1 bit | finger 2 X flag, not logged `[?]` (+0x4c) | — | — | only when `state != 0x41` |
| 9.{…} + 10 | 13/14 bits | finger2.x (+0x48) | signed | big-endian (byte 9 high, byte 10 low) | same as X1 |
| 11.7–11.6 | 2 bits | 2-bit field (byte 11), not logged `[?]` (+0x44) | unsigned | — | — |
| 11.{…} + 12 | 13/14 bits | finger2.y (+0x50) | signed | big-endian (byte 11 high, byte 12 low) | same as X1 |
| 13 | 8 bits | finger2.width (+0x58) | unsigned | — | — |
| 14 | 8 bits | finger2.height (+0x5c) | unsigned | — | — |
| 15.7–15.4 | 4 bits | finger2.fingerId (+0x60, high nibble of byte 15) | unsigned | — | — |
| 15.3–15.0 | 4 bits | numFingers (+0x68, low nibble of byte 15) | unsigned | — | — |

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

- `touchPadInfo_s` semantic names (the consumer `TouchDeviceInfo` has no named members in the agent).
- The 2-bit fields in the high bits of bytes 2/4/9/11, the bit-5 flags, and byte 8 bits 1 and 3 of
  the raw frame — not printed or used by name in the agent.
