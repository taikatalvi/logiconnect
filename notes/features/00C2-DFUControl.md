# 0x00C2 DFUControl

Class: `devio::Feature00c2DFUControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getDFUStatus

Request: no parameters.

Response (at least 3 bytes required, otherwise error code 2):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | not read |
| 2 | 1 | bit 0 — the single result (`bool&`); the name is not visible in the code [?]. The remaining bits are not read |

## Function 1 — startDFU

Signature: `startDFU(bool, unsigned int)`. Sending goes through vtable slot `+0x28`
(returns `future<void>`, the response buffer is not passed), not through the usual `+0x18`.

Request (7 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | first parameter (`bool`) [?] name |
| 1 | 1 | second parameter, low byte [?] name |
| 2 | 4 | constant: a 32-bit value from `DAT_102960850`, copied as is. The value itself is not visible in the code [?] |
| 6 | 1 | constant `0x55` |

Response: not parsed (the method only waits for the completion of the `future<void>`).

## Notifications

There is no `onFeatureReport` in the class. `onUnexpectedResponse` only writes the trace string
`onUnexpectedResponse(func=%d, swid=0x%x)`.

## Not decoded

- The value of the 4-byte constant at offsets 2–5 of the `startDFU` request (the data at address `102960850` did not
 make it into the dump).
- The names of the `startDFU` parameters and the meaning of the status bit.
