# 0x00C1 DFUControl

Class: `devio::Feature00c1DFUControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — GetDFUControl

Request: no parameters.

Response (there is no minimum length check in the code):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | not read |
| 1 | 1 | the single returned value (`unsigned int*`); the field name is not visible in the code [?] |

## Function 1 — SetDFUControl

Signature: `SetDFUControl(bool, unsigned int, unsigned int, unsigned int)`. There are no parameter names in the code
(trace strings are absent).

Request (7 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | first parameter (`bool`) [?] name |
| 1 | 1 | second parameter, low byte [?] name |
| 2 | 1 | third parameter, low byte [?] name |
| 3 | 1 | fourth parameter, low byte [?] name |
| 4 | 3 | constant `44 46 55` (ASCII `DFU`); in the code — a 16-bit write `0x4644` (little-endian) and the byte `0x55` |

Response: the buffer is accepted, the bytes are not read.

## Notifications

There is no `onFeatureReport` in the class. `onUnexpectedResponse` only writes the trace string
`onUnexpectedResponse(func=%d, swid=0x%x)`.

## Not decoded

- The meaning of byte 1 of the `GetDFUControl` response and the three numeric parameters of `SetDFUControl` — there are no names in the code.
