# 0x2250 AnalysisMode

Class: `devio::Feature2250AnalysisMode` (synchronous; unexpected/asynchronous responses
are handled by `onUnexpectedResponse`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — getAnalysisMode

Request: empty.

Response (at least 2 bytes required, missing ones are zero-padded):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | analysis mode enabled (`!= 0`) | — |
| 1 | 1 | bit 0 — additional boolean flag, returned through the optional `bool*` out-parameter of `getAnalysisMode(bool&, bool*)` [code]; its meaning is not named — no higher-level wrapper uses 0x2250 [?] | — |

## Function 1 — setAnalysisMode

Before sending, `Feature::set_configured` is called.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | analysis mode (bool) | — |

The response is not decoded.

## Function 2 — getAnalysisData

Request: empty.

Response (at least 16 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | posX | big-endian |
| 4 | 4 | negX | big-endian |
| 8 | 4 | posY | big-endian |
| 12 | 4 | negY | big-endian |

Names from the trace: `posX, negX, posY, negY` (the log string is erroneously labeled
`Feature2130RatchetWheel::getAnalysisData`, but the class here is 2250).

## Notifications — onUnexpectedResponse(func, swid, data)

When `func == 2` it decodes the payload the same way as `getAnalysisData` (4×u32
big-endian, at least 16 bytes required), and publishes `Event {posX, negX, posY, negY}`; `swid`
is also placed into the object. There is a branch for a short/empty `data` that builds an `Event`
from the boolean flag at offset 0. Trace: `func=%d, swid=0x%x`.

## Not decoded

- The meaning of bit 0 at offset 1 of the `getAnalysisMode` response.
- The full structure of `Event` in the short-response branch of `onUnexpectedResponse`.
