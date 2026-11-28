# 0x8305 BassTone

Class: `devio::Feature8305BassTone` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — getBassToneLevel

Request: no parameters.

Response (byte 0 is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | level | — |

Trace: `getBassToneLevel(level = %d)`.

## Function 1 — setBassToneLevel

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | level | — |

Response is not decoded. Trace: `setBassToneLevel(level = %d)`.

## Notifications (onFeatureReport)

Event 0 (`param_1 != 0` discards the rest). The length check requires at least 3 bytes, but only byte 0 (`bVar1`) is read and extended to `ushort` into a `Report` object (string `Feature8305BassTone::Report::onB...`, probably onBassTone).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | level [?] | — |
