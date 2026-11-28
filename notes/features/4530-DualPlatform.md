# 0x4530 DualPlatform

Class: `devio::Feature4530DualPlatform` (synchronous methods via vtable `+0x18`; `onFeatureReport` publishes an event).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetPlatform

Synchronous call `+0x18`, func 0. No parameters.
Trace: `GetPlatform(*platform = %d)`.

Response (at least 1 byte required, otherwise `ErrorStatus = 2`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | platform (argument `short&`) | — |

## Function 1 — SetPlatform

Synchronous call `+0x18`, func 1. Argument — `short platform`; the low byte is written into the parameters.
Trace: `SetPlatform(*platform = %d)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | platform (low byte of `short`) | — |

The response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 100411f54

Publishes `IIFeature4530DualPlatform::Report`. The event number (`event`) is not checked in the code. Only byte 0 of the data is read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | platform (stored as `ushort` in the Report field) | — |

If the data is empty, `ErrorStatus = 2` is set.
