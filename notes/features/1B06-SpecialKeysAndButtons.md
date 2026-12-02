# 0x1B06 SpecialKeysAndButtons

Class: `devio::Feature1B06SpecialKeysAndButtons` (synchronous, commands through vtable slot `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The methods accept/return structures (`Capabilities`, `CIDReporting`, `Remap`). Flag meanings
below are bound from the agent's higher layer (`feature_1b06_special_keys`,
`feature_x1b06_special_keys`) [asm]; unbound bits stay [?].

## Function 0 — getCapabilities

Request: no parameters.

Response (needs at least 1 byte, otherwise error code 2) — two flags from byte 0:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 bit (bit 0) | cap0 — not read by the agent's higher layer [?] | — |
| 0 | 1 bit (bit 1) | cap1 — not read by the agent's higher layer [?] | — |

(Whether the Fn-layer bits are used is decided from a device-info flag, not from this response [asm].)

## Function 1 — getCIDReporting

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Response (needs at least 3 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid, echo) | big-endian |
| 2 | 1 bit (bit 0) | base layer: native / undivert | — |
| 2 | 1 bit (bit 1) | base layer: diverted | — |
| 2 | 1 bit (bit 2) | Fn layer: native / undivert | — |
| 2 | 1 bit (bit 3) | Fn layer: diverted | — |

Evidence [asm]: `feature_x1b06_special_keys::_undivert` @ 0x100b040d4 sends only bit 0;
`_divert` @ 0x100b03cec sends only bit 1; legacy `feature_1b06_special_keys::_divert(cid, base, fn)`
@ 0x100a35324 (log `cid %d _divert base:%d fn:%d`) sends bit0 = !base, bit1 = base, bit2 = !fn,
bit3 = fn (Fn bits only when the device has an Fn layer). A layer whose two bits are both 0 is
left unchanged [inference].

## Function 2 — setCIDReporting

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | flags: bit 0 = base native, bit 1 = base diverted, bit 2 = Fn native, bit 3 = Fn diverted | — |

The response is parsed the same way as function 1 (cid + 4 flag bits).

## Function 3 — getRemap

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Response (needs at least 4 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid, echo) | big-endian |
| 2 | 2 | remap — remapped cid | big-endian |

## Function 4 — setRemap

Request (4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 2 | remap | big-endian |

The response is parsed the same way as function 3 (cid + remap).

## Notifications

`onFeatureReport(int event, data)` handles two event numbers; both require at least
16 bytes of payload and read eight 16-bit control IDs (big-endian), producing the event
`IIFeature1B06SpecialKeysAndButtons::Report` with a `vector<unsigned short>`.

- event 0 → `onButtonReport`
- event 1 → `onFnLayerCIDReport`

The payload in both cases:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cid[0] | big-endian |
| 2 | 2 | cid[1] | big-endian |
| 4 | 2 | cid[2] | big-endian |
| 6 | 2 | cid[3] | big-endian |
| 8 | 2 | cid[4] | big-endian |
| 10 | 2 | cid[5] | big-endian |
| 12 | 2 | cid[6] | big-endian |
| 14 | 2 | cid[7] | big-endian |

If the payload is shorter than 16 bytes, no event is produced.
