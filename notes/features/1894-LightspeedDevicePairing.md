# 0x1894 LightspeedDevicePairing

Class: `devio::Feature1894LightspeedDevicePairing` (asynchronous).
.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Commands go out through vtable slot `+0x38` (the function number is the first numeric argument
of the call), response parsing is in lambda bodies. The lambdas throw
`DevioExceptionCommandResponseTooShort` on insufficient length.

## Function 0 — getCapabilities

Request: no parameters.

Response (lambda @ 1003570d0): only non-emptiness is checked (otherwise
`getCapabilities: response too short`); the bytes are not decoded, field values are not
extracted [?]. `future<void>`.

## Function 1 — getReceiverInfo

Request: no parameters.

Response (lambda @ 100358870, `ReceiverInfo`; at least 7 bytes needed; error string
`getConnectionState: response too short`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | value [?] | big-endian |
| 2 | 1 | value [?] | — |
| 3 | 4 | value [?] (probably an identifier/serial) | big-endian |

Field names are not visible in the code [?].

## Function 2 — openLock

Request (3-byte buffer; method `openLock(uchar, uchar, uchar)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | action — `0x01` open lock, `0x07` open lock "LS2" (same values as HID++ 1.0 register 0xB2 byte 4) [code] | — |
| 1 | 1 | argument 2 — always 0 in the agent; meaning not used [?] | — |
| 2 | 1 | argument 3 — always 0 in the agent; meaning not used [?] | — |

The only callers are `devio::AccessoryBus::open_lock` @ 10005ab28 → `openLock(1, 0, 0)` and
`AccessoryBus::open_lock_LS2` @ 10005aedc → `openLock(7, 0, 0)`. [code]
`AccessoryBus` is the LIGHTSPEED-receiver counterpart of `UnifyingBus`; see
`notes/13-receiver-pairing.md`.

Response (lambda @ 100359f1c, `OpenLockResponse`; at least 3 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | value [?] | raw bytes (as is) |
| 2 | 1 | value [?] | — |

The lambda also sets the "lock open" cache (field +0x150 = 1).

## Function 3 — closeLock

Request: no parameters.

Response (lambda @ 10035ae3c): `future<void>`, the bytes are not decoded; sets the
"lock closed" cache (field +0x150 = 0).

## Function 4 — unPairDevice

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex (method argument) | — |

Response (lambda @ 10035c408, `future<unsigned char>`; at least 1 byte needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | result/status [?] | — |

## Function 5 — getDeviceName

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex | — |

Response (lambda @ 10035d314, `DeviceNameResponse`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex — checked against the request (otherwise mismatch) | — |
| 1 | to end | name characters (ASCII), appended to the string until a null byte | — |

## Function 6 — getDevicePairingInfo

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex | — |

Response (lambda @ 10035e534; at least 13 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex — checked against the request | — |
| 1 | 1 | value (struct byte 1) [?] | — |
| 2 | 2 | wireless PID → `PairingInfo+8` | big-endian (byte 2 = MSB) [asm] |
| 4 | 1 | → `PairingInfo+4` (same slot as HID++ 1.0 0xB5/0x20 `resp[9]`; no consumer found) [?] | — |
| 5 | 1 | value [?] | — |
| 6 | 1 | device type → `PairingInfo+0` (`DeviceType` enum) [asm] | — |
| 7 | 1 | value [?] | — |
| 8 | 5 | value [?] | raw bytes (as is) |

The lambda stores the response as struct bytes `[r0, r1, r3, r2, r4..r7, r8..r11, r12]` (bytes 2 and 3
swapped). `AccessoryBus::get_pairing_info` continuation @ 10007932c converts it to the common
`devio::PairingInfo`: device type = struct byte 6, `+4` = struct byte 4, wpid = struct bytes 2–3
as a little-endian u16, i.e. response bytes 2–3 big-endian. [asm] This matches the HID++ 1.0
Unifying pairing-info register (wpid BE, device type 4 bytes after it); see `notes/hidpp10.md`.

## Function 7 — getDeviceExtendedPairingInfo

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex | — |

Response (lambda @ 10035fde0; at least 10 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | deviceIndex — checked against the request | — |
| 1 | 4 | value [?] | big-endian |
| 5 | 4 | value [?] | raw bytes (as is) |
| 9 | 1 | value [?] | — |

Field names are not visible in the code [?].

## isLockOpen

Sends no packet: returns the cached lock state (field +0x150), which the
openLock/closeLock lambdas and the notification set. Consistent with the `?` marking in
notes/02.

## Notifications

`onFeatureReport(event, data)` @ 10035531c: event with number 0 —
`lockChangeNotification`, at least 3 bytes needed. Trace string:
`lockChangeNotification: lockingInfo=%u, errorType=0x%02x, remaining=%u`.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | lockingInfo — `IIReceiver::LockingChange::State`: 1 = open, 0 = closed (also cached as "lock open") | — |
| 1 | 1 | errorType — `IIReceiver::LockingChange::ErrorType`, same codes as HID++ 1.0 notification 0x4A byte 4 | — |
| 2 | 1 | remaining (`unsigned char`, third argument of the bus event) — free pairing slots [?] | — |

The values reach `AccessoryBus::lockChangeNotificationEvent(LockingChange::State,
LockingChange::ErrorType, unsigned char)` @ 10005b828, i.e. the same `LockingChange` event as the
Unifying 0x4A notification (error codes in `notes/13-receiver-pairing.md` §6). [code]

Emits `IIFeature1894LightspeedDevicePairing::Event`. Events with a different number are
ignored (log `unexpected id`); length < 3 → `lockChangeNotification: invalid data size`.

## Discrepancies with notes/02

None. Function numbers 0–7 match; `isLockOpen` (marked `?`) is a cache read, not a command.
