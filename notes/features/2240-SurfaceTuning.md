# 0x2240 SurfaceTuning

Class: `devio::Feature2240SurfaceTuning` (synchronous, with notifications via
`onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetCalibrationData

Request: empty.

Response (at least 2 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0.. | ≥3 | `CalibrationData` (blob, copied as is) | little-endian (raw copy) |

The response is copied into the `CalibrationData` structure without byte swapping. The meaningful part
corresponds to the `SetCalibrationData` request (see below): a byte at offset 0 and a 16-bit value at
offsets 1–2. The exact field names are not visible in the code [?].

## Function 1 — SetCalibrationData

A 4-byte buffer, assembled from the `CalibrationData` structure (the argument is a pointer).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | CalibrationData structure field [?] | — |
| 1 | 2 | CalibrationData structure field [?] | little-endian (raw copy) |
| 3 | 1 | constant `0x01` | — |

The response is not decoded.

## Function 2 — InitializeCalibration

Request: empty. The response is not decoded.

## Function 3 — CalibrateShutter

Request: empty. The response is not decoded.

## Function 4 — CalibrateSqual

Request: empty. The response is not decoded.

## Function 5 — StopCalibration

Request: empty. The response is not decoded.

## Function 6 — ExitCalibrationMode

Request: empty. The response is not decoded.

## Notifications — onFeatureReport

Event 1 (`param_1 == 1`): assembles a `Report` from three payload bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | boolean flag, computed as `(byte == 0)` [?] | — |
| 1 | 1 | field [?] | — |
| 2 | 1 | field [?] | — |

Other event numbers (the `else` branch): assemble a different `Report` from two bytes — the same
boolean flag from offset 0 and the byte at offset 1 (offset 2 is not read). The event number
and the field names are not inferred from the code [?].

## Not decoded

- The field names of the `CalibrationData` structure.
- `onFeatureReport`: the event field names and the event number in the second branch.
