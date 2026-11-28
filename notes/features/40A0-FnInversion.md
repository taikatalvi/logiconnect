# 0x40A0 FnInversion

Class: `devio::Feature40A0FnInversion` (synchronous). Source:.
There is no lambda file — the response is decoded directly in the methods.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,<cached>)`; `<cached>=0` in both methods.

## Function 0 — GetGlobalFnInversion

Request: no parameters (empty vector).

Response (at least 1 byte required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Fn inversion state; `inverted = (byte0 & 0x0F) == 1` (the flag is only the low nibble) | — |

## Function 1 — SetGlobalFnInversion

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bool: new Fn inversion state (0/1) | — |

Response: the data is not read, only a non-empty length is checked (>= 1 byte).

## Notifications

None (`onFeatureReport`/`onUnexpectedResponse` are absent from the class).
