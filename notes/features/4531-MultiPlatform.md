# 0x4531 MultiPlatform

Class: `devio::Feature4531MultiPlatform` (synchronous methods via vtable `+0x18`; `onFeatureReport` publishes an event).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Field names are taken from the `xTrace2a` trace strings.

## Function 0 — GetFeatureInfos

Synchronous call `+0x18`, func 0. No parameters.
Trace: `GetFeatureInfos(*capabilityMask = %d, numPlatforms = %d numPlatformDescr=%d numHosts=%d currentHost=%d currentHostPlatform=%d )`.

Response (at least 7 bytes required, otherwise `ErrorStatus = 2`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | capabilityMask (argument `int&`) | big-endian (`b0<<8 \| b1`) |
| 2 | 1 | numPlatforms | — |
| 3 | 1 | numPlatformDescr | — |
| 4 | 1 | numHosts | — |
| 5 | 1 | currentHost | — |
| 6 | 1 | currentHostPlatform | — |

## Function 1 — GetPlatformDescriptor

Synchronous call `+0x18`, func 1. Argument — `short` platform index (the low byte is written).
The trace gives no field names: `GetPlatformDescriptor`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | platform index (low byte of `short`) | — |

Response (at least 16 bytes required): the entire response body is copied as is into a `std::vector<Byte>` (argument `vector<Byte>*`); the descriptor structure is not decoded in the code.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | ≥16 | platform descriptor (raw bytes) | direct copy (no swapping) |

## Function 2 — GetHostPlatform

Synchronous call `+0x18`, func 2. Argument — `short` host index (the low byte is written).
Trace: `GetHostPlatform(*hostIndex= %d *status = %d platform = %d *platformSource=%d *autoplatform =%d *autoDescr=%d )`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex (low byte of `short`) | — |

Response (at least 6 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex | — |
| 1 | 1 | status | — |
| 2 | 1 | platform | — |
| 3 | 1 | platformSource | — |
| 4 | 1 | autoplatform | — |
| 5 | 1 | autoDescr | — |

## Function 3 — setHostPlatform

Synchronous call `+0x18`, func 3. Arguments `(short, short)`; the trace gives no names (`setHostPlatform`). The field order follows the argument order.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex (param_1, low byte) [?] | — |
| 1 | 1 | platform (param_2, low byte) [?] | — |

The response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 100414758

Publishes `IIFeature4531MultiPlatform::Report`. The event number (`event`) is not checked in the code. At least 3 bytes required; bytes 0–2 are read (stored as `ushort` in the Report fields). There are no field names in the code.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | host_index | — |
| 1 | 1 | platform | — |
| 2 | 1 | platform_src | — |

Names [code]: the three `ushort` fields (Report +0x18/+0x1a/+0x1c, filled from bytes 0/1/2 in order [asm])
are delivered to `feature_4531_multi_platform::onPlatformChangeEvent(short, short, short)`, which logs
`onPlatformChangeEvent host_index = %d platform = %d platform_src = %d`.

If there are fewer than 3 bytes of data, `ErrorStatus = 2` is set.

Function 3 argument names remain [?]: the caller `feature_4531_multi_platform::_update_platform`
(log `set_platform returned %d`) was not traced argument by argument.
