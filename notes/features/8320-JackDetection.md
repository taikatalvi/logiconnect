# 0x8320 JackDetection

Class: `devio::Feature8320JackDetection` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — getJackStatus

Request: no parameters.

Response (at least 2 bytes are required), two separate bytes are read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | jackStatuses | — |
| 1 | 1 | jackAvailable | — |

Trace: `getJackStatus(jackStatuses = %d, jackAvailable = %d)`.

## Notifications (onFeatureReport)

Event 0 (`param_1 != 0` discards the rest). The payload is at least 2 bytes; they are read as a single 16-bit value by raw copy (`*(undefined2*)param_2`, without byte swap → little-endian) and placed into a `Report` object (string `Feature8320JackDetection::Report...`). By analogy with `getJackStatus` these are the same two bytes (byte 0 — jackStatuses, byte 1 — jackAvailable).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | jackStatuses+jackAvailable (raw 2 bytes) [?] | little-endian |
