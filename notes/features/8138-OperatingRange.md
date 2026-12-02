# 0x8138 OperatingRange

Class: `devio::Feature8138OperatingRange` (synchronous, calls via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getInfo

Synchronous call `+0x18`, func 0 (the call's last argument = 1 — caching). No parameters. At least 6 bytes of response are required.
Signature: `getInfo(uint16_t*, uint16_t*, uint16_t*)` — all three fields are read with a byte swap.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `min` — lower bound of the range; `setOperatingRange` @ 1004a313c rejects `value < min` (`cmp`/`b.hi` on the first out-parameter) [asm] | big-endian |
| 2 | 2 | `max` — upper bound of the range; `setOperatingRange` rejects `value > max` (`cmp`/`b.lo` on the second out-parameter) [asm] | big-endian |
| 4 | 2 | field 3 (no name in the code; `setOperatingRange` passes `nullptr` for it, so the pointer is optional) [asm] | big-endian |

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

Only the event with number 0 is handled (when `param_1 != 0` it returns). At least 2 bytes are required. The first 2 bytes are read with a byte swap and `IIFeature8138OperatingRange::Event` is published (full trace string `feature8138OperatingRange::report::operatingRangeUpdated`; handler signature `Event::*(unsigned short)`) [code].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | new `operatingRange` value (operatingRangeUpdated) [code] | big-endian |
