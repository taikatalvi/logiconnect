# 0x1895 ReceiverNotifications

Class: `devio::Feature1895ReceiverNotifications` (asynchronous).
.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Commands go out through vtable slot `+0x38` (the function number is the first numeric argument
of the call), response parsing is in lambda bodies. The lambdas throw
`DevioExceptionCommandResponseTooShort` on insufficient length.

## Function 0 — getCapabilities

Request: no parameters.

Response (lambda @ 10036d880): only non-emptiness is checked (otherwise
`getCapabilities: response too short`); the bytes are not decoded, fields are not extracted [?].

## Function 1 — getConnectionState

Request: no parameters.

Response (lambda @ 10036f01c; at least 2 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | connectionState — value [?] | raw bytes (as is) |

## Function 2 — fakeDeviceArrival

Request: no parameters. Before sending it checks that the receiver is enabled (otherwise
the exception `fakeDeviceArrival: receiver not enabled`).

Response (lambda @ 10036ff14): `future<void>`, the bytes are not decoded.

## Function 3 — getHidppReporting

Request: no parameters.

Response (lambda @ 100372498, `ReceiverStatusFlags`; at least 1 byte needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flags — only bits 0 and 2 are kept (`flags & 5`) | — |

(The second lambda @ 1003733ac — a nested then, only forwards the value.)

## Function 4 — _setHidppReporting

Called through `+0x38`, but the result is awaited synchronously (`future::get`).

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flags — a `ReceiverStatusFlags` value (as is) | — |

Response (at least 1 byte needed; error string `setHidppReporting: response too short`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | returned flags — bits 0 and 1 are interpreted to update internal state (fields +0x2f0/+0x2f1) | — |

## Function 5 — getRSSI

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex (method argument) | — |

Response (lambda @ 100375f5c; at least 2 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex — checked against the request (otherwise mismatch) | — |
| 1 | 1 | RSSI — value [?] | — |

## Notifications

### onFeatureReport(event, data) @ 100365b34

Event 1 — `deviceConnectionNotification` (at least 5 bytes needed). Trace string:
`deviceConnectionNotification: idx=%u, proto=0x%02x, info=0x%02x, pid=0x%04x`.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | idx | — |
| 1 | 1 | proto | — |
| 2 | 1 | info (low nibble `& 0xf`, high nibble `>> 4`; bit 6 — a flag) | — |
| 3 | 2 | pid | raw bytes (as is) |

Event 0 — `deviceDisconnectionNotification` (at least 2 bytes needed). Trace
string: `deviceDisconnectionNotification: idx=%u, type=0x%02x`.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | idx | — |
| 1 | 1 | type | — |

Other event numbers → log `unexpected id`; insufficient length → `... invalid data size`.

### onUnexpectedResponse(func, swid, data) @ 100368b0c

Logs `onUnexpectedResponse(func=%d, swid=0x%x)`. Handles only `func == 4` with
non-empty data: lambda @ 100376ee4 reads the byte at offset 2 of the data (flags) and from its
bits (`& 3`, `& 0xc`) reassembles `ReceiverStatusFlags`, synchronizing the internal
HID++ reporting state. It emits no separate event outward (an internal
state reset) [?].

## Discrepancies with notes/02

None. Function numbers 0, 1, 2, 3, 4, 5 (getCapabilities, getConnectionState,
fakeDeviceArrival, getHidppReporting, _setHidppReporting, getRSSI) match; the methods
marked `?` in notes/02 are service methods (see below).

## Not decoded

- `enableReceiver`, `disableReceiver`, `isReceiverEnabled`, `enumerate`, `onReenumerate`,
 `ensureWirelessNotificationsEnabled`, `_updateInternalFlags`,
 `updateHidppReportingByFlags` — orchestration and access to receiver registers (HID++ 1.0),
 not 0x1895 feature functions; the wire format of feature packets does not apply to them, not decoded.

## Relation to HID++ 1.0 receiver registers [?]

By analogy only (no consumer confirms the field names): function 1 getConnectionState looks like
the HID++ 1.0 register 0x02 read (connected devices, remaining slots), function 2
fakeDeviceArrival like the register 0x02 write `0x02`, and event 1 like the 0x41 device-connection
notification (low nibble of `info` = device type, bit 6 = link not established). See
`notes/13-receiver-pairing.md`.
