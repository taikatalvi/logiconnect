# 0x2130 RatchetWheel

Class: `devio::Feature2130RatchetWheel` (mixed: `GetWheelMode`/`SetWheelMode` are synchronous through vtable `+0x18`, `Reset` is asynchronous through `+0x38`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetWheelMode

Synchronous call `+0x18`, func 0. No parameters. The response buffer is pre-allocated to 1 byte.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `divert` (mode; name from the trace string `GetWheelMode(*divert = %d)`) | — |

## Function 1 — SetWheelMode

Synchronous call `+0x18`, func 1. `Feature::set_configured` is called before sending.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `divert` (mode; `short` argument, low byte) | — |

The response is not parsed (on failure only a trace is written).

## Function 1 — Reset

Asynchronous call `+0x38`, func 1 (the same number as `SetWheelMode`). Returns `future<void>`.

Request (1 byte): `00`.

Response: the lambda (`Reset lambda body @ 1003f1a8c`) only resolves the future; no field parsing.

## Notifications

### onFeatureReport(event, data) @ 1003eeda4

Parsed without dispatching on the event number: for a non-empty buffer, bytes 0 and 1 are read and `IIFeature2130RatchetWheel::Report` is published.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (no name in the code) | — |
| 1 | 1 | byte 1 (no name in the code) | — |

### onUnexpectedResponse(func, swid, data) @ 1003ee5d0

Reads byte 0 of the payload and publishes `IIFeature2130RatchetWheel::Report`, carrying the function number (`param_2`) and byte 0 of the data.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| — | — | function number (`func`) | — |
| 0 | 1 | byte 0 of the data | — |
