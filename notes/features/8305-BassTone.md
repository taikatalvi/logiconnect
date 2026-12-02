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

Event 0 (`param_1 != 0` discards the rest). The length check requires at least 3 bytes, but only byte 0 is read
and dispatched as the single `unsigned int` argument of
`IIFeature8305BassTone::Report::onBassToneChangeEvent(unsigned int)` [asm] (onFeatureReport @ 0x1004a9bfc,
bound-callback body @ 0x1004abb98). Bytes 1–2 are not used.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bass tone level — the only argument of `onBassToneChangeEvent`; the argument is unnamed in the binary, "level" is by analogy with `getBassToneLevel(level = %d)` | — |
