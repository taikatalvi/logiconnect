# 0x2230 AngleSnapping

Class: `devio::Feature2230AngleSnapping` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetAngleSnapping

Request: empty.

Response (needs at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | angleSnapping enabled (`1` → true, otherwise false) | — |

## Function 1 — SetAngleSnapping

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | angleSnapping (bool) | — |

The response is not parsed.

## Notifications

None found in this class.
