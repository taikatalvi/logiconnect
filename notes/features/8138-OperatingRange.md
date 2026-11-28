# 0x8138 OperatingRange

Class: `devio::Feature8138OperatingRange` (synchronous, calls via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getInfo

Synchronous call `+0x18`, func 0 (the call's last argument = 1 — caching). No parameters. At least 6 bytes of response are required.
Signature: `getInfo(uint16_t*, uint16_t*, uint16_t*)` — all three fields are read with a byte swap.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | field 1 — lower bound of the range (by its use in `setOperatingRange`: minimum [?]) | big-endian |
| 2 | 2 | field 2 — upper bound of the range (by its use in `setOperatingRange`: maximum [?]) | big-endian |
| 4 | 2 | field 3 (no name in the code) | big-endian |

## Function 1 — getOperatingRange

Synchronous call `+0x18`, func 1. No parameters. At least 2 bytes of response are required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `operatingRange` (name from the signature `getOperatingRange(unsigned short*)`; with a byte swap) | big-endian |

## Function 2 — setOperatingRange

Synchronous call `+0x18`, func 2. Argument `unsigned short`.
Before sending — a virtual call to slot `+0xb0` (`getInfo`) to obtain the bounds (min, max); the value must satisfy `min <= value <= max`, otherwise the request is not sent.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `operatingRange` (name from the signature `setOperatingRange(unsigned short)`) | big-endian |

Response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 1004a270c

Only the event with number 0 is handled (when `param_1 != 0` it returns). At least 2 bytes are required. The first 2 bytes are read with a byte swap and `IIFeature8138OperatingRange::Event` is published (the string in the code is `feature8138OperatingRange::repor…`).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | bytes 0–1 (no field name in the code) | big-endian |
