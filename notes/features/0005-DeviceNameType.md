# 0x0005 DeviceNameType

Class: `devio::Feature0005DeviceNameType` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
All three functions are called via slot `+0x18` with the last argument 1 (response caching
enabled).

## Function 0 — GetCount

Request: no parameters.

Response (at least 1 byte required, an empty response is an error):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | count — the name length in characters |

Trace string: `GetCount(*count = %d)`. That count is the name length is visible from
`GetDeviceName(std::string*)` (see below).

## Function 1 — GetDeviceName

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | offset of the first character of the requested chunk (in the code an argument without a name) |

Response:

| Offset | Size | Field |
|---|---|---|
| 0 | the whole response | a chunk of the name — given to the caller in full, without a length check |

The overload `GetDeviceName(std::string*)` assembles the whole name: it takes count with function 0,
then in a loop calls function 1 with an offset equal to the number of bytes already received, and
appends the whole response; an empty response is an error. At the end the buffer is truncated/padded
to exactly count bytes (this discards the tail of the last packet).

## Function 2 — GetDeviceType

Request: no parameters.

Response (at least 1 byte required):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | type — a value of the `IFeature0005DeviceNameType::Type` enumeration |

Trace string: `GetDeviceType(*type = %d)`. Two overloads (`Byte*` and `Type&`)
send the same command. The enumeration values are not decoded in this code.

## Notifications

There is no `onFeatureReport` in the class.

## Not decoded

- The tail of `GetDeviceName(std::string*)` (converting the buffer to a string, about 60 lines) —
 not related to the packet format, not read.
