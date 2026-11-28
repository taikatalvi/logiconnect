# 0x1801 ManufacturingMode

Class: `devio::Feature1801ManufacturingMode` (synchronous; commands through vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
There are no trace strings with field names in the class; the names are taken from the method signatures.

## Function (number — argument) — sendCommand

In `notes/02-feature-functions.md` the function number is marked `?`. In the code the HID++
function number is **not fixed**: it is taken from the first argument `command` and passed as
the function number directly into slot +0x18:
`(**(code**)(*this+0x18))(this, command, &params, &resp, 0)`.

Signature: `sendCommand(Byte command, std::vector<Byte> data, std::vector<Byte>* resp)`.

Request (the parameter vector = only data; the command byte goes into the header as the function number, not into the body):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | length of data | data — the vector bytes as is | — |

Response (minimum 1 byte required, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | to end of response | payload data — copied into the output vector `resp` as is | — |

## Notifications

`onFeatureReport(int event, std::vector<Byte> const& payload)`:
the entire `payload` is copied without parsing fields and published as an
`IIFeature1801ManufacturingMode::GenericResponse` object through `Producer` (this+0xb0).
The event number arrives as the `event` argument; the specific value is not fixed in the code.

## Not decoded

- Which `command` value corresponds to which device operation — cannot be determined from this
 class (the byte is forwarded by the caller).
