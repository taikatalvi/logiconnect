# 0x1500 ForcePairing

Class: `devio::Feature1500ForcePairing` (asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Commands go through vtable slot `+0x38`; response parsing is in the lambda bodies.

## Function 0 — getCapabilities

Request: no parameters (code analysis discarded the arguments of the `+0x38` call; function
number 0 is taken from `notes/02` [?]).

Response (parsed in the lambda @ 1003284d8; the first 2 bytes of the response vector are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | response byte 0 — name not established [?] | — |
| 1 | 1 | response byte 1 — name not established [?] | — |

In the lambda both bytes are placed into `GetCapabilitiesResponse` as
`resp[0x14c] = byte0 | (byte1 << 32)` (two separate single-byte values, not a
16-bit number). No explicit minimum-length check is visible in the lambda [?].

## Function 1 — setForcePairing

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — the byte vector passed by the caller (`param_2`); it is not built in this method | — |

Call: `(**(code**)(*this+0x38))(&out, this, 1, param_2, 0, …)` — function 1, the payload
is taken as is from the method argument.

Response: `future<void>` — the response body is not read (the lambda @ 100329324 only sets
`promise<void>::set_value`).

## Notifications

`onFeatureReport(event, data)` @ 100326440: only the event with number 0 is handled;
for it `IFeature1500ForcePairing::Report` is emitted through `Producer::produce`. The `data`
bytes are not parsed in this function (the event payload is not decoded here) [?].

## Not decoded

- The names of the getCapabilities response fields and the decoding of the setForcePairing payload
 (assembled outside the class).
- The contents of the Report event payload (the produce function does not parse the input vector).
