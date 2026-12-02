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

Response (decoded into the `IIFeature8132AxisMapping::AxisInfo` structure; the names of the individual fields are not visible in the code):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | struct+0: `ldrh`/`strh` copy without byte swap [asm] — either a host-order (little-endian) u16 or two adjacent byte fields at struct+0/+1; name unknown [?] | raw copy |
| 2 | 1 | struct+8: one byte (`strb`) [asm]; name unknown [?] | — |
| 3 | 1 | struct+4: widened to a 32-bit int (`str w`) [asm], i.e. likely an enum; name unknown [?] | — |
| 4 | 2 | struct+10: u16 stored with byte swap (`rev`) [asm]; name unknown [?] | big-endian |

No higher-level code in the agent reads `AxisInfo`, and there are no trace strings for its
fields, so the names cannot be recovered [code].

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

`onFeatureReport` @ 100495c4c — trace string `IFeature8132AxisMapping::Report::OnReportAxisUpdated`
(@ 102be3184) [asm]; handler signature `Event::*(unsigned char, unsigned char)` [code].
Handled only when `param_1 == 0` and the payload length is ≥ 2 bytes. The two bytes are copied
with one `ldrh`/`strh` into the two adjacent bound `unsigned char` arguments, so they are two
separate bytes, not a u16 [asm]. They mirror `setReportAxis` (axisIndex, reportAxis) [code, by
signature and name].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axisIndex | — |
| 1 | 1 | reportAxis (new mapping) | — |
