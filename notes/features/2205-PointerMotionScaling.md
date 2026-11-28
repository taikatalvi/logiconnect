# 0x2205 PointerMotionScaling

Class: `devio::Feature2205PointerMotionScaling` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetPointerScalingValue

Request: empty.

Response (needs at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | currentScalingValue | big-endian |

Field name from the trace: `currentScalingValue`.

## Function 1 — SetPointerScalingValue

`Feature::set_configured` is called before sending.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | currentScalingValue | big-endian |

The response is not parsed. Field name from the trace: `currentScalingValue`.

## Notifications

None found in this class.
