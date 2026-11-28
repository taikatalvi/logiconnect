# 0x8127 DualClutch

Class: `devio::Feature8127DualClutch` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — GetInfo

Request: no parameters.

Response (1 byte is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | info (argument `int*`) | — |

## Function 1 — GetButtonUsage

Request (1 byte; argument `int param_1`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | buttonIndex (param_1) | — |

Response (the vector is padded to 4 bytes, then a 32-bit word is byte-swapped):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | buttonUsage (argument `int*`) | big-endian |

## Function 2 — GetSettings

Request (4 bytes, all zeros; the purpose of the fields is unclear [?]):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | 0x00000000 [?] | — |

Response (the vector is padded to 4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag (argument `bool*`), ≠0 | — |
| 1 | 1 | value (argument `int*`) | — |
| 2 | 1 | value (argument `int*`) | — |
| 3 | 1 | flag (argument `bool*`), ≠0 | — |

## Function 3 — SetSettings

Request (4 bytes; arguments `bool param_1`, `int param_2`, `int param_3`, `bool param_4`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag (param_1) | — |
| 1 | 1 | value (param_2) | — |
| 2 | 1 | value (param_3) | — |
| 3 | 1 | flag (param_4) | — |

Response is not read.

## Notifications

`onFeatureReport` @ 10048da7c — event `feature8127dualclutch::report` (string `...report...O`).
Handled only when `param_1 == 0` and the payload length is ≥ 4 bytes, but 6 bytes are read
(offsets 4 and 5 go beyond the verified minimum [?]).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag (bool), ≠0 | — |
| 1 | 1 | value (byte) | — |
| 2 | 1 | value (byte) | — |
| 3 | 1 | flag (bool), ≠0 | — |
| 4 | 1 | value (byte) | — |
| 5 | 1 | flag (bool), ≠0 | — |
