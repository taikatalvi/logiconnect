# 0x00C2 DFUControl

Class: `devio::Feature00c2DFUControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getDFUStatus

Request: no parameters.

Response (at least 3 bytes required, otherwise error code 2):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | not read |
| 2 | 1 | bit 0 — the single result (`bool&`); the name is not visible in the code and the DFU driver does not call this function [?]. The remaining bits are not read |

## Function 1 — startDFU

Signature: `startDFU(bool, unsigned int)`. Sending goes through vtable slot `+0x28`
(returns `future<void>`, the response buffer is not passed), not through the usual `+0x18`.

Request (7 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | first parameter (`bool`) — enable: the DFU driver calls `startDFU(1, 0)` when 0x00C1 is absent [asm, 0x101791a34] |
| 1 | 1 | second parameter, low byte; the driver sends 0, name not visible [?] |
| 2 | 4 | constant `00 00 44 46` — the 4 bytes at 0x102960850 [asm]; with byte 6 this gives `00 00 'D' 'F' 'U'` |
| 6 | 1 | constant `0x55` |

Response: not parsed (the method only waits for the completion of the `future<void>`).

## Notifications

There is no `onFeatureReport` in the class. `onUnexpectedResponse` only writes the trace string
`onUnexpectedResponse(func=%d, swid=0x%x)`.

## Not decoded

- The name of the second `startDFU` parameter and the meaning of the `getDFUStatus` bit.

Resolved: the 4-byte constant at offsets 2–5 is `00 00 44 46`, so the full request is
`[enable, p2, 0x00, 0x00, 'D', 'F', 'U']` [asm].
