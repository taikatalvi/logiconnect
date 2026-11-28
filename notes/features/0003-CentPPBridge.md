# 0x0003 CentPPBridge

Class: `devio::Feature0003CentPPBridge` (asynchronous, commands via vtable slot +0x38).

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
| 2 | 2 | `ConnectionInfo` field +0x08; there is no name in the code [?]. The same value by meaning arrives in event 0. In the `announceDeviceChanges` lambdas there is a trace `remote Centurion device of 0x%04x` — possibly this is it [?] | big-endian |
| 4 | 1 | `ConnectionInfo` field +0x10 (extended to 32 bits); there is no name in the code [?] | — |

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
| 0 | 1 | upper 4 bits — the first byte of `Message` (no name [?]; the same nibble in event 1); lower 4 bits — bits 11..8 of the data length | — |
| 1 | 1 | bits 7..0 of the data length | — |
| 2 | length | `Message` data [?] — after the two header bytes there is an insert into the vector, but its arguments are lost in the code; that it is the message data that is inserted is inferred | as is |

The length is thus 12-bit, big-endian, sharing byte 0 with a 4-bit field.

Response: not parsed (the lambda takes the response vector and frees it without reading).

## Notifications (onFeatureReport)

The event number arrives in the method as a ready argument (`int`); here it is not computed from byte 3.
Events 0 and 1 are handled, the rest are silently ignored.

### Event 0 — connection state change (`ConnectionStateChangedEvent`)

The data is coerced to exactly 2 bytes (shorter — padded with zeros, longer — truncated).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value; no name [?]. It goes into `ConnectionInfo` +0x08, i.e. it corresponds to bytes 2–3 of the function 0 response | big-endian |

Then:

- if the hub is enabled (flag `this+0x1d8`, set in the `enableHub` lambda): a
 `ConnectionInfo` is assembled {MTU from the cache, value from the event, cached byte 4} and
 `announceDeviceChanges` is called;
- if the hub is not enabled and the value ≠ 0: virtual method +0xc0 is called, the result
 (`future<void>`) is ignored; which method this is was not determined [?] (`getConnectionInfo` is
 +0xb0);
- in any case a `ConnectionStateChangedEvent` with this value is generated.

### Event 1 — incoming fragment (`MessageEvent`)

The format mirrors the function 1 request.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | upper 4 bits — the first field of `MessageEvent` (the same nibble as in `Message`); lower 4 bits — bits 11..8 of the length | — |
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

## Not decoded

- `announceDeviceChanges` (marked `?` in the number table) — the main body is not decoded in the code:
 its body is not recovered in the file (the automatic analysis finished with an error).
 Whether it sends any commands is unknown. Its two lambdas exist, I only read the trace
 strings: `Adding remote Centurion device of 0x%04x to manager` and
 `Adding remote Centurion device of 0x%04x (index %u) to the accessory bus`; no parsing of HID++
 response bytes is visible from these strings, I did not read the bodies line by line.
- The names of the `ConnectionInfo` fields +0x08 and +0x10 and of the 4-bit field in `Message` / `MessageEvent`.
- Which method stands behind vtable +0xc0 in the handling of event 0.
