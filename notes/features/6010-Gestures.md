# 0x6010 Gestures

Class: `devio::Feature6010Gestures` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

The feature works with "touchpad FW items" — a set of boolean flags, packed 8 at a time
into one byte (bit 7 = first element … bit 0 = eighth element).

## Function 0 — GetTouchpadFWItems

Request (1 byte, `operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reserved, always 0 | — |

Response (at least 4 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | items[0..7] — 8 boolean flags (bit 7 → element 0, … bit 0 → element 7) | — |
| 1 | 1 | items[8..15] — the same 8 bits | — |
| 2 | 1 | items[16..23] | — |
| 3 | 1 | items[24..31] | — |

Each byte is unpacked by the code into 8 separate boolean bytes of the output structure
`Gestures6010` (one per bit).

## Function 1 — SetTouchpadFWItems

Request (1 byte, `operator_new(1)`): 8 boolean flags are packed into one byte,
bit 7 = first flag … bit 0 = eighth.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | items[0..7] — 8 boolean flags (bit 7 → element 0, … bit 0 → element 7) | — |

Response: only the length is checked (at least 4 bytes), the fields are not read — the method returns
only a success flag.

## Notifications

`onFeatureReport` is present, but the body is an empty stub (size=4). There are no events.
