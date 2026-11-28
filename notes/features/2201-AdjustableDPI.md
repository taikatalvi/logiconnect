# 0x2201 AdjustableDPI

Class: `devio::Feature2201AdjustableDPI` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetSensorCount

Request: empty.

Response (needs at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorCount | — |

## Function 1 — GetSensorDPIList

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |

Response (needs at least 5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked against the request) | — |
| 1.. | 2 each | list of DPI values, pair by pair | big-endian |

List parsing: byte pairs are read as 16-bit big-endian; the value `0x0000` terminates the
list. If the high byte of a pair equals `0xE0`, then the low byte is the "step" for the
DPI range (it goes into a separate output parameter, not into the list). The trace calls
it `step`.

## Function 2 — GetSensorDPI / GetDefaultDPI

Both methods send function 2 with one parameter and differ in how the response is parsed and in the
`cached` flag (`GetSensorDPI` — 0, `GetDefaultDPI` — 1).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked against the request) | — |
| 1 | 2 | current DPI (read by `GetSensorDPI`, needs ≥3 bytes) | big-endian |
| 3 | 2 | default DPI (read by `GetDefaultDPI`, needs ≥5 bytes) | big-endian |

## Function 3 — SetSensorDPI

The request length depends on the feature version (virtual call of slot `+0x78`):
at version < 2 — 3 bytes (without `dpiLevel`), at version ≥ 2 — 4 bytes.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 2 | dpi | big-endian |
| 3 | 1 | dpiLevel (only at version ≥ 2) | — |

The response is not parsed (only a success flag is returned).
The trace calls the fields `index`, `dpi`, `dpiLevel`.

## SetSensorDPIwithClamping

Not a separate wire function, but a client-side wrapper: it calls `GetSensorDPIList`
(slot `+0xb8`), clamps the requested DPI between the first and last value of the list,
then calls `SetSensorDPI` (slot `+0xd0`). `dpiLevel` is passed only at version ≥ 2.
It has no function number of its own (in `02-feature-functions.md` it is marked `?` — confirmed).

## Notifications

None found in this class (`onFeatureReport`/`onUnexpectedResponse` are absent).
