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

Request (4 bytes, all zeros): `GetSettings` @ 10048e52c allocates a 4-byte parameter vector, stores `wzr` into it and passes it to func 2 unchanged; no argument is encoded, so this is just zero padding [asm]:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | 0x00000000 (padding) [asm] | — |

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

`onFeatureReport` @ 10048da7c — trace string `feature8127dualclutch::report::OnSettingsChanged`
(@ 102be311d); handler signature
`Report::*(bool, int, int, bool, IIFeature8127DualClutch::DualClutchState, bool)` [code].
Handled only when `param_1 == 0` and the payload length is ≥ 4 bytes, but bytes 4 and 5 are read
unconditionally (`ldrb [x8,#4]`, `ldrb [x8,#5]` after the `cmp x9,#4` check) [asm]. The check is
looser than the read; in practice HID++ payloads are zero-padded, so a 4-byte notification yields
state 0 / flag false. Offsets 0–3 have the same layout as the `GetSettings` response.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag (bool), ≠0 | — |
| 1 | 1 | value (byte) | — |
| 2 | 1 | value (byte) | — |
| 3 | 1 | flag (bool), ≠0 | — |
| 4 | 1 | `DualClutchState` (enum, stored as a 32-bit int; enumerator names not in the code) [code] | — |
| 5 | 1 | flag (bool), ≠0 | — |
