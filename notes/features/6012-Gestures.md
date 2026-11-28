# 0x6012 Gestures

Class: `devio::Feature6012Gestures` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

The feature works with "Win8 touchpad FW items" — a set of boolean flags, packed
4 at a time into one byte (only the low bits 3..0 are used).

## Function 0 — GetTouchpadWin8FWItems

Request (1 byte, `operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reserved, always 0 | — |

Response (at least 4 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | items[0..3] — 4 boolean flags (bit 3 → element 0, bit 2 → element 1, bit 1 → element 2, bit 0 → element 3) | — |
| 1 | 1 | items[4..7] — the same 4 bits | — |
| 2 | 1 | items[8..11] | — |
| 3 | 1 | items[12..15] | — |

Each byte is unpacked into 4 separate boolean bytes of the `Gestures6012` structure.

## Function 1 — SetTouchpadWin8FWItems

Request (1 byte, `operator_new(1)`): 4 boolean flags are packed into bits 3..0,
bit 3 = first flag … bit 0 = fourth. Bits 7..4 are not used.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | items[0..3] — 4 boolean flags (bit 3 → element 0 … bit 0 → element 3) | — |

Response: only the length is checked (at least 4 bytes), the fields are not read — the method returns
only a success flag.

## Notifications

`onFeatureReport` is present, but the body is an empty stub (size=4). There are no events.
