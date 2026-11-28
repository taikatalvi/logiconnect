# 0x8132 AxisMapping

Class: `devio::Feature8132AxisMapping` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getInfo

Request: no parameters. The call's fifth argument (`cached`) = 1.

Response (1 byte is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | info (argument `unsigned char*`) | — |

## Function 1 — getAxisInfo

Request (1 byte; argument `unsigned char param_1`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axisIndex | — |

Response (decoded into the `IIFeature8132AxisMapping::AxisInfo` structure; the names of the individual fields are not visible in the code [?]):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | field struct+0 (copied without byte swap) [?] | little-endian [?] |
| 2 | 1 | field struct+8 [?] | — |
| 3 | 1 | field struct+4 [?] | — |
| 4 | 2 | field struct+10 (stored with byte swap) [?] | big-endian |

## Function 2 — getReportAxis

Request (1 byte; argument `unsigned char param_1`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axisIndex | — |

Response (only the byte at offset 1 is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 1 | reportAxis (argument `unsigned char*`) | — |

The byte at offset 0 is not read.

## Function 3 — setReportAxis

Request (2 bytes; arguments `unsigned char param_1`, `unsigned char param_2`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axisIndex (param_1) | — |
| 1 | 1 | reportAxis (param_2) | — |

Response is not read.

## Notifications

`onFeatureReport` @ 100495c4c — event `IFeature8132AxisMapping::Report` (string `...ated` in the body, probably "Reported" [?]).
Handled only when `param_1 == 0` and the payload length is ≥ 2 bytes.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | value (copied without byte order swap — unlike 0x8131/0x8133) | little-endian [?] |
