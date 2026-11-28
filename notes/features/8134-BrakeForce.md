# 0x8134 BrakeForce

Class: `devio::Feature8134BrakeForce` (synchronous, calls via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — GetInfo

Synchronous call `+0x18`, func 0. No parameters (the request vector is empty). The response buffer is pre-allocated to 1 byte.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (copied as is; no name in the code) | — |

## Function 1 — GetMaxLoadPoint

Synchronous call `+0x18`, func 1. No parameters. The response buffer is pre-allocated to 2 bytes.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `maxLoadPoint` (name from the method signature `GetMaxLoadPoint(unsigned short*)`; read with a byte swap) | big-endian |

## Function 2 — SetMaxLoadPoint

Synchronous call `+0x18`, func 2. The `unsigned short` argument is written into the request with a byte swap.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `maxLoadPoint` (name from the method signature `SetMaxLoadPoint(unsigned short)`) | big-endian |

Response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 10049a55c

Only the event with number 0 is handled (when `param_1 != 0` it returns). At least 2 bytes are required. The first 2 bytes are read with a byte swap and `IFeature8134BrakeForce::Report` is published.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | bytes 0–1 (no name in the code, the report string is `IFeature8134BrakeForce::Report`) | big-endian |
