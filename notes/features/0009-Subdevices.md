# 0x0009 Subdevices

Class: `devio::Feature0009Subdevices` (mostly synchronous; `discover_async` — asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Functions 0–2 have no trace strings with field names; the names are taken from the method signatures.
The only string with names is in the event handler: `index %u, known=%d, on=%d, maxpacket=%u`.

## Function 0 — getInfo

Signature: `getInfo(unsigned char*, IIFeature0009Subdevices::DeviceFlags*)`.

Request: no parameters.

Response (at least 2 bytes required, otherwise returns false):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | the first output parameter `unsigned char*`; there is no name in the code — inferred to be the number of subdevices [?] | — |
| 1 | 1 | `DeviceFlags`: bit 6 → first field of the structure (byte 0), bit 7 → second field (byte 1); the remaining bits are discarded | — |

The names of the two `DeviceFlags` flags are not visible from the code [?].

## Function 1 — getSubdeviceInfo

Signature: `getSubdeviceInfo(unsigned char, IIFeature0009Subdevices::SubdeviceFlags*, unsigned char*)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | subdevice index (first argument; "index" — by analogy with event 0) | — |

Response (at least 2 bytes required, otherwise returns false):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `SubdeviceFlags` — four separate attributes: bit 4 → field 0, bit 5 → field 1, bit 6 → field 2, bit 7 → field 3 (each field is one byte of the structure) | — |
| 1 | 1 | the third output parameter `unsigned char*`; there is no name in the code — by analogy with event 0, probably maxpacket [?] | — |

The names of the four flags are not visible from this method. In event 0 the same bit layout is used, and there
the trace mentions `known` and `on` — which bit corresponds to which name is not unambiguously visible [?].

## Function 2 — discover / discover_async

`discover` — synchronous (slot +0x18), `discover_async` — asynchronous (slot +0x38).

Request: no parameters.

Response: not parsed. The `discover_async` lambda takes the response vector and frees it without
reading (trace: `completed`, then `success`). The results arrive as events (see below).

## Notifications (onFeatureReport)

The event number arrives in the method already as a ready argument (`int`); here it is not
computed from byte 3. Only event 0 is handled, for the rest — trace `unexpected id`.

### Event 0 — subdevice state (`IIFeature0009Subdevices::Event`)

Length check: fewer than 2 bytes → `too small`. In doing so byte 2 is read without a separate
check (the check is only for 2 bytes).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index (subdevice number) | — |
| 1 | 1 | flags, layout as in `SubdeviceFlags`: bit 4 → field 0, bit 5 → field 1, bit 6 → field 2, bit 7 → field 3 | — |
| 2 | 1 | maxpacket [?] — name from the trace string by argument order; the trace arguments themselves are not visible in the code | — |

What is done with the data:

- Byte 0 and the four flags from byte 1 are put into the `Event` event (byte 2 does not go into `Event`).
- If the hub is enabled (flag `this+0x170`, set in `enable_hub`) and the device has an accessory bus,
 the bus method is called with the arguments: index, bit 7 of byte 1 (twice — at two adjacent
 positions), some device identifier, the string `"Accessory #" + index`, byte 2, 0.
 That is, only bit 7 is passed to the bus from the flags.
- Otherwise the trace `hub not enabled` or `not an accessory bus`; the `Event` event is generated
 in any case.

## Methods without own commands

- `enable_hub` — the function number in `notes/02-feature-functions.md` is marked `?`, and this is correct:
 it does not send a HID++ command itself. It asks the device to become a hub (device object method, vtable
 +0x210), sets the flag `this+0x170`, subscribes to reenumeration requests, and calls
 virtual method +0xe0 (trace: `initial device enumeration`; judging by the fact that
 the result is `future<void>`, this is `discover_async` [?]).
- `disable_hub` — also without a command: it unsets the hub (device vtable +0x218) and clears the flag.
- `onReenumerate` — calls the same virtual method +0xe0 and ignores the result.

## Not decoded

- The names of the `DeviceFlags` flags (function 0) and `SubdeviceFlags` (function 1, event 0).
- The correspondence of `known` / `on` from the trace to specific bits of byte 1 of the event.
- The meaning of byte 0 of the function 0 response and byte 1 of the function 1 response (there are no names in the code).
