# 0x1800 GenericTest

Class: `devio::Feature1800GenericTest` (synchronous; commands through vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
There are no trace strings with field names in the class; the names are taken from the method signatures.

## Function 0 — sendCommand

Signature: `sendCommand(Byte command, std::vector<Byte> data, std::vector<Byte>* resp)`.
Function number 0 is hard-coded in the slot +0x18 call.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | command (the first argument `Byte`) | — |
| 1 | length of data | data — the vector bytes as is | — |

Response (minimum 1 byte required, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | echo of command: must match the sent byte (otherwise an error) | — |
| 1 | to end of response | payload data — copied into the output vector `resp` as is | — |

## Notifications

`onFeatureReport(int event, std::vector<Byte> const& payload)`:
the entire `payload` is copied without parsing fields and published as an
`IIFeature1800GenericTest::GenericResponse` object through `Producer` (this+0xb0).
The event number arrives as the `event` argument; the specific value is not fixed in the code.
No splitting of `payload` into fields is done in this class.

## Not decoded

- None. The values/meaning of the `command` byte and the format of `data` cannot be determined from this class.
