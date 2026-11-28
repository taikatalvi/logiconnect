# 0x00D0 DFU

Class: `devio::Feature00d0DFU` (asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

Common result `DfuCmdDataResult` (the `DfuStart` and `DfuCmdData` lambdas are identical):

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | not read separately in these lambdas (in the notification this is a 32-bit number, see below) |
| 4 | 1 | `DfuStatus` (the type is visible from the `DfuStart`/`DfuCmdDataN` signatures; the enumeration values are not visible) |
| 0… | the whole response | copied in full as raw result data |

There is no minimum length check before reading byte 4 in the lambdas.

## Functions 0–3 — DfuCmdData0 … DfuCmdData3 [?]

`DfuCmdData(int n, vector<Byte> data)` sends a request via vtable slot `+0x38`, but the arguments
of this call are lost in the code, so the function number is not directly visible. `DfuCmdData0..3`
call `DfuCmdData` with `n` = 0, 1, 2, 3. That `n` is the function number is an inference, not an
observation [?].

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | variable | the caller's data vector, passed unchanged; the internal structure is not built in this class |

Response: `DfuCmdDataResult` (see above).

### DFUSendPacket / DFUSendPacketAsync / DFUSendPacketAsync_WithResult

There is no own function: they call `DfuCmdData((packetNum + 1) & 3, data)`, where `packetNum` is the first
parameter (`unsigned int`). Trace string: `DFUSendPacket:Sending packet : 0x%04x`.

- `DFUSendPacketAsync`, after the response, gives to the subscribers of `IIFeature00d0DFU::Report` (method
 `onDfuSt…atus`, the name in the string is truncated [?]) a pair: `packetNum + 1` [?] and the raw response data.
- `DFUSendPacketAsync_WithResult` returns `DfuStatus`, the raw data and `packetNum + 1`.
- `DFUSendPacket` — a synchronous wrapper over slot `+0xb8`.

## Function 4 — DfuStart

The `+0x38` call with function number 4 is visible explicitly.

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | variable | the caller's data vector, passed unchanged; the structure is not built in this class |

Response: `DfuCmdDataResult` (see above).

## Function 5 — Restart / RestartAsync

Signature: `RestartAsync(int)`. Sending via slot `+0x28` (`future<void>`), function number 5.
`Restart` — a synchronous wrapper (slot `+200`).

Request (1 byte):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | low byte of the `int` parameter; the name is not visible in the code [?] |

Response: not parsed.

## Notifications

`onFeatureReport(event, data)` — the event number is not checked, any report is handled the same way.
At least 3 bytes are required (otherwise error code 2), although 4 are read:

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | a 32-bit number, big-endian. It goes to the subscriber in the same place where `DFUSendPacketAsync` puts the packet number — probably the packet number [?] |
| 0… | the whole report | copied in full as raw data (in it, by analogy with the response, byte 4 is the status [?], here it is not read separately) |

The subscriber method `IIFeature00d0DFU::Report::onDfuSt…atus` is called (the name is truncated [?]).

## Not decoded

- The function number in `DfuCmdData` — the arguments of the `+0x38` call are not preserved in the code.
- The format of the data inside the `DfuStart` and `DfuCmdData` vectors — formed outside this class.
- The values of the `DfuStatus` enumeration.
