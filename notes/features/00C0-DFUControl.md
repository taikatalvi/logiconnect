# 0x00C0 DFUControl

Class: `devio::Feature00c0DFUControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — SetDFUMode

Call via vtable slot `+0x18` (synchronous request-response), function number 0.

Request (3 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 3 | constant `44 46 55` (ASCII `DFU`); in the code — a 16-bit write `0x4644` (little-endian) and the byte `0x55` |

Response: the response buffer is accepted, but not a single byte is read.

## Notifications

There is no `onFeatureReport` in the class. There is `onUnexpectedResponse(func, swid, data)`: it writes the trace
string `onUnexpectedResponse(func=%d, swid=0x%x)` and passes to the subscribers of
`IIFeature00c0DFUControl::ConfigReport` the function number and a copy of the response bytes in full, without parsing
the fields. The subscriber method is `IFeature00c0DFUControl::ConfigReport::onCookieSet` (full name from the string table).

## Not decoded

- None.
