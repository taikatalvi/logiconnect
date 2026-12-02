# 0x1816 BleProPrepairing

Class: `devio::Feature1816BleProPrepairing` (asynchronous).
.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Commands go out through vtable slot `+0x38` (the function number is the first numeric argument
of the call), response parsing is in lambda bodies. For all Set functions the lambda only does
`promise<void>::set_value` — the response body is not decoded.

## Function 0 — PrepairingManagement

Request (2-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (`int`; name not established) [?] | — |
| 1 | 1 | control — a `PrepairingManagementControl` value | — |

Response: `future<void>`, the body is not decoded.

## Function 1 — SetLTK

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — byte vector from the caller (LTK key); not formed in the method | — |

Response: `future<void>`.

## Function 2 — SetIRKRemote

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — byte vector from the caller (IRK remote) | — |

Response: `future<void>`.

## Function 3 — SetIRKLocal

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — byte vector from the caller (IRK local) | — |

Response: `future<void>`.

## Function 4 — SetCSRKRemote

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — byte vector from the caller (CSRK remote) | — |

Response: `future<void>`.

## Function 5 — SetCSRKLocal

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — byte vector from the caller (CSRK local) | — |

Response: `future<void>`.

## Function 6 — SetPrepairingData

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole vector | payload — byte vector from the caller (copied via memcpy) | — |

Response: `future<void>`.

## Function 7 — GetPrepairingData

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | dataType — a `PrepairingDataType` value (method argument) | — |

Response (lambda @ 10034e1c0): returns `PrepairingData`. The response bytes are normalized to
16 bytes (padded/shifted to length 0x10); the internal field breakdown of
`PrepairingData` is not exposed in the lambda — the block is opaque [?].

## Notifications

The class has no `onFeatureReport`.

## Discrepancies with notes/02

None. Function numbers 0–7 (PrepairingManagement, SetLTK, SetIRKRemote, SetIRKLocal,
SetCSRKRemote, SetCSRKLocal, SetPrepairingData, GetPrepairingData) match the table.

## Not decoded

- The name of PrepairingManagement argument 1 and the composition of the key payloads (formed outside the class).
- The field breakdown of the `PrepairingData` structure.

## Related

Bolt receivers advertise a "PREPARING" authentication method (bit 7 of the method bitmask in
the 0x4F discovery notification, `from_authentication_method` @ 1008b1a60), see
`notes/13-receiver-pairing.md`. The link between that method and this feature was not traced [?].
