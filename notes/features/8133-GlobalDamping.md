# 0x8133 GlobalDamping

Class: `devio::Feature8133GlobalDamping` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getGlobalDamping

Request: no parameters.

Response (at least 2 bytes are required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | damping (argument `unsigned short*`) | big-endian |

## Function 1 — setGlobalDamping

Request (argument `unsigned short`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | damping | big-endian |

Response is not read.

## Notifications

`onFeatureReport` @ 1004981c0 — event `IFeature8133GlobalDamping::Event`.
Handled only when `param_1 == 0` and the payload length is ≥ 2 bytes.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | damping (value stored with byte order swapped) | big-endian |
