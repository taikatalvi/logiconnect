# 0x00C3 DFUControl

Class: `devio::Feature00c3DFUControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getDfuControl

Signature: `getDfuControl(bool*, Byte*, Byte*, ActionType*, vector<Byte>*)`.

Request: no parameters.

Response (at least 7 bytes required, otherwise error code 2):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | bit 0 → first output (`bool`); the name is not visible in the code [?] |
| 1 | 1 | second output (`Byte`) [?] name |
| 2 | 1 | third output (`Byte`) [?] name |
| 3 | 1 | `ActionType` (the type is visible from the signature; the enumeration values are not visible) |
| 4 | 3 | three bytes copied into the output vector as is; the meaning is not visible [?] |

## Function 1 — setDfuControl

Signature: `setDfuControl(bool, Byte, bool)`.

Request (7 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | first parameter (`bool`) [?] name |
| 1 | 1 | second parameter (`Byte`) [?] name |
| 2 | 4 | constant: a 32-bit value from `DAT_102960850` (the same as in 0x00C2 `startDFU`), copied as is. The value is not visible in the code [?] |
| 6 | 1 | constant `0x55` |

The third parameter (`bool`) does not go into the packet, it selects the sending method:
- `false` — vtable slot `+0x28` (`future<void>`, the response is not read);
- `true` — the usual synchronous call `+0x18`, the response buffer is accepted but not read.

Response: not parsed.

### setDfuControlHelper

Does not build its own packet. If the first parameter is `false`, it immediately calls slot `+0xb8`
(by the signature this is `setDfuControl` [?]) with the third argument `true`. Otherwise it first calls slot
`+0xb0` (by the signature `getDfuControl` [?]), requesting only `ActionType`, and passes to
`setDfuControl` as the third argument `ActionType != 0`.

## Notifications

`onFeatureReport(event, data)`:

| Event | Data |
|---|---|
| 0 | the bytes are not read; a call without data from the packet goes to the subscribers of `IIFeature00c3DFUControl::Events`. The subscriber method name in the string is truncated (`Feature00c3DFUControl::Events::o…`) [?] |

Other event numbers are ignored. `onUnexpectedResponse` only writes the trace string.

## Not decoded

- The value of the 4-byte constant at offsets 2–5 of the `setDfuControl` request.
- The names of the `getDfuControl` response fields and the `ActionType` values.
