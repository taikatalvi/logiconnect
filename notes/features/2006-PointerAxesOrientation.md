# 0x2006 PointerAxesOrientation

Class: `devio::Feature2006PointerAxesOrientation` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetOrientation

Request: no parameters.

Response (needs at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | orientation (`unsigned short&` argument, no name in the code) | big-endian (`>>8 \| <<8`) |

## Function 1 — SetOrientation

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | orientation (`unsigned short` argument) | big-endian |

Response (needs at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | orientation (echo of the value that was set) | big-endian |

## Notifications

The class has neither `onFeatureReport` nor `onUnexpectedResponse` — there are no notifications.
