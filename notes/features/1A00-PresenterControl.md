# 0x1A00 PresenterControl

Class: `devio::Feature1A00PresenterControl` (synchronous). Calls through vtable slot `+0x18`, the function number is the second argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
There are no field names in the code (no trace strings), so below only the types and byte order are given; the purpose is marked [?].

## Function 0 — GetFeatureInfo

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | fixed 0 (index/reserved?) [?] | — |

Response (at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value (featureInfo?) [?] | big-endian |

## Function 1 — Vibrate

Signature: `Vibrate(short, devio::Byte)`. The response is not decoded.

Request (3-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | short argument (duration/pattern?) [?] | big-endian |
| 2 | 1 | Byte argument [?] | — |

## Function 2 — SetPresenterSettings

Signature: `SetPresenterSettings(Byte, Byte, short, Byte, short, Byte, Byte, Byte, Byte)`. The response is not decoded.

Request (11-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (Byte) [?] | — |
| 1 | 1 | argument 2 (Byte) [?] | — |
| 2 | 2 | argument 3 (short) [?] | big-endian |
| 4 | 1 | argument 4 (Byte) [?] | — |
| 5 | 2 | argument 5 (short) [?] | big-endian |
| 7 | 1 | argument 6 (Byte) [?] | — |
| 8 | 1 | argument 7 (Byte) [?] | — |
| 9 | 1 | argument 8 (Byte) [?] | — |
| 10 | 1 | argument 9 (Byte) [?] | — |

## Function 3 — GetPresenterSettings

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | fixed 0 (index/reserved?) [?] | — |

Response (at least 9 bytes; the 10th byte is read only if length ≥ 10):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte [?] | — |
| 1 | 2 | short [?] | big-endian |
| 3 | 1 | Byte [?] | — |
| 4 | 2 | short [?] | big-endian |
| 6 | 1 | Byte [?] | — |
| 7 | 1 | Byte [?] | — |
| 8 | 1 | Byte [?] | — |
| 9 | 1 | Byte (only when length ≥ 10) [?] | — |

The set of response fields matches the structure of the `SetPresenterSettings` arguments.

## Notifications

The class has no `onFeatureReport`/`onUnexpectedResponse` handler.
