# 0x8131 CenterSpring

Class: `devio::Feature8131CenterSpring` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getCenterSpring

Request: no parameters.

Response (at least 2 bytes are required; otherwise an error is returned):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | centerSpring (argument `unsigned short*`) | big-endian |

## Function 1 — setCenterSpring

Request (argument `unsigned short`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | centerSpring | big-endian |

Response is not read.

## Notifications

`onFeatureReport` @ 10049387c — event `feature8131CenterSpring::Event`.
Handled only when `param_1 == 0` and the payload length is ≥ 2 bytes.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | value (stored with byte order swapped) | big-endian |
