# 0x80D0 CombinedPedals

Class: `devio::Feature80D0CombinedPedals` (synchronous, has `onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
There are no trace strings.

## Function 0 — getCombinedPedals

Request: empty.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | "combined pedals" flag (bit 0 is read) | — |

## Function 1 — setCombinedPedals

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | "combined pedals" flag (bool) | — |

The response is not decoded.

## Notifications — `onFeatureReport(event, data)`

The event number is not checked in the code. Byte 0 of the payload is read, bit 0 is
the current "combined pedals" state; an `Event` is formed (`Producer<Event>`).

| Payload | Field |
|---|---|
| offset 0, bit 0 | "combined pedals" flag |
