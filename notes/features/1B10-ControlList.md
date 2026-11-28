# 0x1B10 ControlList

Class: `devio::Feature1B10ControlList` (synchronous, commands through vtable slot `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — getCount

Request: no parameters.

Response (needs at least 1 byte, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of control IDs | — |

## Function 1 — getControlList

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index — start index in the list | — |

Response (needs at least 16 bytes, otherwise error code 2) — an array of eight control IDs:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId[0] | big-endian |
| 2 | 2 | controlId[1] | big-endian |
| 4 | 2 | controlId[2] | big-endian |
| 6 | 2 | controlId[3] | big-endian |
| 8 | 2 | controlId[4] | big-endian |
| 10 | 2 | controlId[5] | big-endian |
| 12 | 2 | controlId[6] | big-endian |
| 14 | 2 | controlId[7] | big-endian |

The result is returned as `std::array<unsigned short, 8>`.

## Notifications

There is no `onFeatureReport` in the class.
