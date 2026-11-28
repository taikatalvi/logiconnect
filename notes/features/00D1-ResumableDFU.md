# 0x00D1 ResumableDFU

Class: `devio::Feature00d1ResumableDFU` (asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Common status parsing — CreateDfuStatusData

Used for the responses of functions going through `SendStatusCommand`, and for the notification.
At least 3 bytes required, otherwise `DevioExceptionCommandResponseTooShort`.

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | the first result field; the name is not visible in the code [?] |
| 1 | 1 | the second result field; it also selects the format of the remainder (status code [?]) |
| 2… | variable | depends on byte 1, see below |

| Byte 1 | Numeric field | Raw result data |
|---|---|---|
| 6 | offset 2, 4 bytes, big-endian | from offset 6 to the end |
| 3 | offset 2, 2 bytes, big-endian | from offset 2 to the end (including these two bytes) |
| 2 | offset 2, 2 bytes, big-endian | from offset 4 to the end |
| other | none (0) | from offset 2 to the end |

The meaning of the numeric field and of the values 2, 3, 6 is not named in the code [?].

## Function 0 — GetCapabilities

The `+0x38` call with function number 0 is visible explicitly.

Request: no parameters.

Response (there is no length check in the lambda):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | the single byte of the `Capabilities` structure, saved as is; the breakdown into bits is not visible [?] |

## Functions 1–4 — via SendStatusCommand [?]

`SendStatusCommand(int n, vector<Byte> params)` sends a request via slot `+0x38`, but the arguments of this
call are lost in the code. The methods below call it with `n` = 1, 2, 3, 4; that `n` is the function
number is an inference, not an observation [?]. The response in all four cases is parsed by
`CreateDfuStatusData` (see above).

### n = 1 — StartDfu

Request (16 bytes, the buffer is zeroed):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | the first byte of `StartDfuParams`; the name is not visible [?] |
| 1 | up to 10 | bytes from the vector into `StartDfuParams` (+8); no more than 10 are copied, the remainder — zeros |
| 11 | 5 | zeros |

### n = 2 — GetDfuStatus

Request (1 byte):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | the single byte of `GetDfuStatusParams`; the name is not visible [?] |

### n = 3 — ApplyDfu

Request (2 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | byte 0 of `ApplyDfuParams`; the name is not visible [?] |
| 1 | 1 | bit 0 — byte 1 of `ApplyDfuParams`, bit 1 — byte 2 of `ApplyDfuParams` (in the code `p[2] << 9 \| p[1] << 8` in a 16-bit little-endian word); the names are not visible [?] |

### n = 4 — TransferDfuData

The method is a 12-byte wrapper, immediately calling `SendStatusCommand(…, 4)`. Which bytes of
`TransferDfuDataParams` go into the request is not visible in the code.

## Notifications

`onFeatureReport(event, data)`:

| Event | Data |
|---|---|
| 0 | an empty report → error code 2; otherwise parsed by `CreateDfuStatusData` (the tables above), the result goes to the subscribers of `IIFeature00d1ResumableDFU::Report` (the method name in the string is truncated [?]) |

Other event numbers are ignored.

## Not decoded

- The function number in `SendStatusCommand` (the arguments of the `+0x38` call are not preserved in the code).
- `TransferDfuData` — the request layout.
- The names of the status fields, `Capabilities`, `StartDfuParams`, `GetDfuStatusParams`, `ApplyDfuParams`.
