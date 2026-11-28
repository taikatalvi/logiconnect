# 0x8330 MicrophonePolarPattern

Class: `devio::Feature8330MicrophonePolarPattern` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

### PolarPattern values (`helperGetPatternName`, switch over id 1..4)

| id | Name |
|---|---|
| 1 | Cardioid Stereo |
| 2 | Cardioid Mono |
| 3 | Bidirectional |
| 4 | Omnidirectional |

Decoding a byte into an id (`getPatternIdFromByte`, the same technique in get/set): if `(b-1) & 0xfc == 0` (i.e. `b ∈ {1,2,3,4}`), id = `b`, otherwise `0` (invalid).

## Function 0 — getInfo

Request: no parameters.

Response: byte 0 — a bitmask of supported patterns. For each set bit, the corresponding id is added to the output `vector<PolarPattern>`:

| Bit of byte 0 | Added id | Pattern |
|---|---|---|
| 0 (0x01) | 1 | Cardioid Stereo |
| 1 (0x02) | 2 | Cardioid Mono |
| 2 (0x04) | 3 | Bidirectional |
| 3 (0x08) | 4 | Omnidirectional |

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bitmask of supported patterns | — |

## Function 1 — getMicPolarPattern

Request: no parameters.

Response (byte 0 is decoded into a pattern id, see above):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | current PolarPattern (1..4, otherwise 0) | — |

## Function 2 — setMicPolarPattern

Signature `setMicPolarPattern(PolarPattern, PolarPattern*)`. Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | PolarPattern (id value) | — |

Response (echo/confirmation, byte 0 is decoded into an id):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | the set PolarPattern | — |

## Notifications (onFeatureReport)

Event 0 (`param_1 == 0`). Byte 0 is decoded by the same technique (`(b-1) & 0xfc == 0` → id = b, otherwise 0) and placed into `Report` as the current PolarPattern.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | PolarPattern (1..4) | — |

## Other

The helper methods `helperGetIntFromPattern`, `helperGetPatternFromInt` are trivial enum↔int conversions (bodies of 8–20 bytes), not involved in the protocol.
