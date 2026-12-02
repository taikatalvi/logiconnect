# 0x8320 JackDetection

Class: `devio::Feature8320JackDetection` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — getJackStatus

Request: no parameters.

Response (at least 2 bytes are required), two separate bytes are read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | jackStatuses | — |
| 1 | 1 | jackAvailable | — |

Trace: `getJackStatus(jackStatuses = %d, jackAvailable = %d)`.

## Notifications (onFeatureReport)

Event 0 (`param_1 != 0` discards the rest). The payload must be at least 2 bytes. The two bytes are copied
together but delivered as **two separate arguments**: the callback is
`IIFeature8320JackDetection::Report::onJackChange(short, short)`, bound with two `devio::Byte` values; the
callback body (@ 0x1004af354) loads byte 0 into the first argument and byte 1 into the second [asm]
(onFeatureReport @ 0x1004ad3c0).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | first `onJackChange` argument — jackStatuses by analogy with `getJackStatus` (argument unnamed in the binary) | — |
| 1 | 1 | second `onJackChange` argument — jackAvailable by analogy with `getJackStatus` | — |
