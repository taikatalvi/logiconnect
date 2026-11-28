# 0x812C WheelCenterPosition

Class: `devio::Feature812cWheelCenterPosition` (synchronous; in the file name the hex is lowercase).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getCapabilities

Request: no parameters. The call's fifth argument (`cached`) = 1.

Response (at least 1 byte is required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | capabilities (argument `unsigned char&`) | — |

## Function 1 — getWheelPosition

Request: no parameters.

Response (at least 2 bytes are required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | wheelPosition (argument `unsigned short&`) | big-endian |

## Function 2 — getCenterPosition

Request: no parameters.

Response (at least 2 bytes are required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | centerPosition (argument `unsigned short&`) | big-endian |

## Function 3 — setCenterPosition

Request (argument `unsigned short`; a 2-byte vector, initialized to zeros, then the value is written):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | centerPosition | big-endian |

Response is not read.

## Function 4 — resetFactory

Request: no parameters. Response is not read.

## Notifications

The class has neither `onFeatureReport` nor `onUnexpectedResponse` — there are no notifications.
