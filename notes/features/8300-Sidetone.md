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
| 0 | 1 | first argument (low byte) [code] | — |
| 1 | 1 | second argument (low byte) [code] | — |

The order is confirmed (@ 0x1004a76d4: `buf[0] = (char)*param_1; buf[1] = (char)*param_2`, function 3) [code].
The meanings stay open [?]: the signature is `setSidetoneMute(const int&, const int&)` with unnamed
arguments, there is no trace string, and the agent has no consumer of this feature. Note that
`getSidetoneMute` returns a single byte named `statuses`, so the setter's two bytes are not a mirror of it.

## Notifications (onFeatureReport)

Event 0 (the check `param_1 != 0` discards the rest). The payload is at least 3 bytes; bytes 0, 1, 2 are read
(@ 0x1004a77bc) and passed, in that order, as the three `unsigned int` arguments of
`IIFeature8300Sidetone::Report::onSidetoneChangeEvent(unsigned int, unsigned int, unsigned int)` — the
callback body @ 0x1004a9770 loads them into argument registers 1, 2, 3 [asm]. The arguments are unnamed in
the binary and the agent has no listener, so meanings stay open [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `onSidetoneChangeEvent` argument 1 [?] | — |
| 1 | 1 | `onSidetoneChangeEvent` argument 2 [?] | — |
| 2 | 1 | `onSidetoneChangeEvent` argument 3 [?] | — |
