# 0x0003 CentPPBridge

Class: `devio::Feature0003CentPPBridge` (asynchronous, commands via vtable slot +0x38).
Registered for feature id 0x0003 with FeatureProtocol 4 (Centurion++) by the static initializer
@ 1004d2420 [asm].

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

Note: the identifier 0x0003 appears twice in `notes/02-feature-functions.md`
(CentPPBridge and FirmwareInfo) — these are different classes; only CentPPBridge is described here.

There are no trace strings with field names of requests/responses in the class. The name "MTU" is taken from
error texts (`Fragment size (…) is greater than MTU (…)`, `mtu is 0. No devices are connected…`).

## Function 0 — getConnectionInfo

Request: no parameters.

Response (if shorter than 5 bytes — padded with zeros to 5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | MTU — `ConnectionInfo` field +0x00 (16 bits); 0 means "no connected devices" (exception text in `enableHub`) | big-endian |
| 2 | 2 | `ConnectionInfo` field +0x08: **connected remote devices bitmask**, bit i = remote device index i (0..15) [asm, `announceDeviceChanges`]. The same value arrives in event 0 | big-endian |
| 4 | 1 | `ConnectionInfo` field +0x10 (extended to 32 bits): **remote device type**; only type 1 is handled, others log "remote device type unknown or not yet implemented" [asm] | — |

Fields +0x00 and +0x10 are cached in the object (`this+0x1d0` — MTU, `this+0x1d4` — byte 4).

## Function 1 — sendFragment

Signature: `sendFragment(IIFeature0003CentPPBridge::Message)`. `Message` is a byte (+0) and a vector
of bytes (+8/+0x10).

Before sending: if the cached MTU equals 0, `getConnectionInfo` is executed synchronously and
the cache is updated. If the data length is greater than the MTU — the command is not sent, the exception
`DevioExceptionCentppInvalidSize` (code 0x61) is returned.

Request (2 bytes of header + data):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | upper 4 bits — the first byte of `Message` = **remote device index** (the same nibble in event 1) [code, see below]; lower 4 bits — bits 11..8 of the data length [asm] | — |
| 1 | 1 | bits 7..0 of the data length | — |
| 2 | length | `Message` data: the vector `Message+8..+0x10` is inserted after the two header bytes [asm 1004c6900..1004c690c] | as is |

The length is thus 12-bit, big-endian, sharing byte 0 with a 4-bit field.

Response: not parsed (the lambda takes the response vector and frees it without reading).

## Notifications (onFeatureReport)

The event number arrives in the method as a ready argument (`int`); here it is not computed from byte 3.
Events 0 and 1 are handled, the rest are silently ignored.

### Event 0 — connection state change (`ConnectionStateChangedEvent`)

The data is coerced to exactly 2 bytes (shorter — padded with zeros, longer — truncated).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | connected remote devices bitmask (bit i = index i). It goes into `ConnectionInfo` +0x08, i.e. it corresponds to bytes 2–3 of the function 0 response | big-endian |

Then:

- if the hub is enabled (flag `this+0x1d8`, set in the `enableHub` lambda): a
 `ConnectionInfo` is assembled {MTU from the cache, value from the event, cached byte 4} and
 `announceDeviceChanges` is called;
- if the hub is not enabled and the value ≠ 0: `enableHub()` is called (object vtable pointer
 +0xc0; the pointer is vtable + 0x18, and that slot holds `enableHub` @ 1004c77e8), the result
 (`future<void>`) is ignored [asm 1004c2620..1004c263c] (`getConnectionInfo` is +0xb0);
- in any case a `ConnectionStateChangedEvent` with this value is generated.

### Event 1 — incoming fragment (`MessageEvent`)

The format mirrors the function 1 request.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | upper 4 bits — the first field of `MessageEvent` = remote device index (the same nibble as in `Message`); lower 4 bits — bits 11..8 of the length | — |
| 1 | 1 | bits 7..0 of the length | — |
| 2 | length | data, copied into the `MessageEvent` vector | as is |

A detail of the length handling: the buffer is first coerced to the size `byte1 + 2` (padded with zeros
or truncated; an empty/one-byte packet — to 2 bytes), i.e. here only the low byte of the length is taken into
account. Then `((byte0 & 0x0F) << 8) | byte1` bytes are copied starting from offset 2.
If the low nibble of byte 0 is nonzero, the copy will go beyond the boundary of the prepared buffer —
there is no check for this visible in the code.

## Methods without own commands

- `enableHub` — marked `?` in `notes/02-feature-functions.md`, and this is correct: there is no own command.
 It asks the device to become a hub (device vtable +0x210), then calls
 `getConnectionInfo` (function 0); in the lambda: MTU == 0 → exception `mtu is 0. No devices are
 connected so cannot enable hub.`, otherwise it caches MTU and byte 4, sets the flag `this+0x1d8`,
 subscribes to reenumeration requests, and calls `announceDeviceChanges`.
- `onReenumerate` — calls `getConnectionInfo` (function 0), passes the result to
 `announceDeviceChanges`.

## Remote devices — `announceDeviceChanges` @ 1004c2b54 [asm]

- Requires the hub to be enabled (otherwise log "hub not enabled" and return).
- Loops over remote device indexes 0..15. An index is processed if its bit is set in the
  `ConnectionInfo` bitmask or the accessory bus already holds a device at that index. Log:
  `0x%04x - index %u, connected=%d, MTU=%u` (0x%04x = PID of the parent device).
- The sub-device is named `Accessory #<index>`.
- Only remote device type 1 is handled: a `Centurion0003SubdevicePlain` for that index is
  added to the device manager / accessory bus (traces `Adding remote Centurion device of
  0x%04x to manager`, `... (index %u) to the accessory bus`). Other types: "remote device type
  unknown or not yet implemented". No device manager: "could not get device manager".
- The sub-device (`Centurion0003SubdevicePlain`, transport protocol 2) accepts only
  `MessageEvent`s whose index equals its own index ("Received a message from device %d")
  [code], and rejects writes longer than the MTU given at construction with
  `DevioExceptionCentppInvalidSize` (0x61) [code]. Its frames are framed by the Centurion
  packet layer, see [../09-transport-tail.md](../09-transport-tail.md) §2.

## Not decoded

- The add/remove lambdas of `announceDeviceChanges` were read only through their trace strings.
- What remote device type values other than 1 mean [?].
