# 0x8300 Sidetone

Class: `devio::Feature8300Sidetone` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Transport call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — getSidetoneLevel

Request: no parameters.

Response (byte 0 is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | level | — |

Trace: `getSidetoneLevel(level = %d)`.

## Function 1 — setSidetoneLevel

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | level | — |

Response is not decoded. Trace: `setSidetoneLevel(level = %d)`.

## Function 2 — getSidetoneMute

Request: no parameters.

Response (byte 0 is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | statuses | — |

Trace: `getSidetoneMute(statuses = %d)`.

## Function 3 — setSidetoneMute

Request (`operator_new(2)`), two separate parameters `(int, int)`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 [?] | — |
| 1 | 1 | param_2 [?] | — |

The names of the two bytes are not visible in the code (signature `setSidetoneMute(const int&, const int&)`), there is no trace [?]. By analogy with get, byte 0 is probably statuses [?].

## Notifications (onFeatureReport)

Event 0 (the check `param_1 != 0` discards the rest). The payload is at least 3 bytes; bytes 0, 1, 2 are read, each extended to `ushort` into a `Report` object (string `Feature8300Sidetone::Report::onS...`). The names of the three fields are not visible in the code [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | [?] | — |
| 1 | 1 | [?] | — |
| 2 | 1 | [?] | — |
