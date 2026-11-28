# 0x8136 TorqueLimit

Class: `devio::Feature8136TorqueLimit` (synchronous, calls via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getInfo

Synchronous call `+0x18`, func 0. No parameters. At least 1 byte of response is required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (copied as is; no name in the code) | — |

## Function 1 — getTorqueLimit

Synchronous call `+0x18`, func 1. No parameters. At least 2 bytes of response are required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `torqueLimit` (name from the signature `getTorqueLimit(unsigned short*)`; read with a byte swap) | big-endian |

## Function 2 — setTorqueLimit

Synchronous call `+0x18`, func 2. The `unsigned short` argument is written with a byte swap.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `torqueLimit` (name from the signature `setTorqueLimit(unsigned short)`) | big-endian |

Response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 10049d438

Only the event with number 0 is handled (when `param_1 != 0` it returns). At least 2 bytes are required. The first 2 bytes are read with a byte swap and `IIFeature8136TorqueLimit::Event` is published (the string in the code is `feature8136TorqueLimit::Event::o…ated`).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | bytes 0–1 (no field name in the code) | big-endian |
