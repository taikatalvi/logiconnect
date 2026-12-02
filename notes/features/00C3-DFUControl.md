# 0x00C3 DFUControl

Class: `devio::Feature00c3DFUControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getDfuControl

Signature: `getDfuControl(bool*, Byte*, Byte*, ActionType*, vector<Byte>*)`.

Request: no parameters.

Response (at least 7 bytes required, otherwise error code 2):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | bit 0 → first output (`bool`) — DFU control enabled: after setting it the driver re-reads this bit and logs `0xc3 DFU control was not enabled` when it is 0 [asm, 0x101792210] |
| 1 | 1 | second output (`Byte`); the driver never requests it, name not visible [?] |
| 2 | 1 | third output (`Byte`) — timeout in seconds: logged as `Timeout: %d` and multiplied by 1000 for the bootloader wait timer (default 30 when not read) [asm, 0x101792730] |
| 3 | 1 | `ActionType` (driver behaviour per value below) |
| 4 | 3 | three bytes copied into the output vector as is; the driver never requests them, meaning not visible [?] |

## Function 1 — setDfuControl

Signature: `setDfuControl(bool, Byte, bool)`.

Request (7 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | first parameter (`bool`) — enable DFU control (the driver passes 1) [asm] |
| 1 | 1 | second parameter (`Byte`); the driver passes 0, name not visible [?] |
| 2 | 4 | constant `00 00 44 46` (the same as in 0x00C2 `startDFU`); with byte 6 this gives `00 00 'D' 'F' 'U'` [asm] |
| 6 | 1 | constant `0x55` |

The third parameter (`bool`) does not go into the packet, it selects the sending method:
- `false` — vtable slot `+0x28` (`future<void>`, the response is not read);
- `true` — the usual synchronous call `+0x18`, the response buffer is accepted but not read.

Response: not parsed.

### setDfuControlHelper

Does not build its own packet. If the first parameter is `false`, it immediately calls slot `+0xb8`
(this is `setDfuControl`: interface slot order `getDfuControl`, `setDfuControl`, `setDfuControlHelper` from the vtable [asm]) with the third argument `true`. Otherwise it first calls slot
`+0xb0` (`getDfuControl`), requesting only `ActionType`, and passes to
`setDfuControl` as the third argument `ActionType != 0`.

## Notifications

`onFeatureReport(event, data)`:

| Event | Data |
|---|---|
| 0 | the bytes are not read; a call without data from the packet goes to the subscribers of `IIFeature00c3DFUControl::Events`. The subscriber method is `Feature00c3DFUControl::Events::onDfuTimeoutEvent` (full name from the string table) |

Other event numbers are ignored. `onUnexpectedResponse` only writes the trace string.

## Not decoded

- The names of `getDfuControl` byte 1 and bytes 4–6, and the second `setDfuControl` parameter.
- The meaning of each `ActionType` value (only the driver's handling is known, see below).

## Use by the DFU driver (`cDevioDevice::EnterBootloaderMode` @ 0x10179129c) [asm]

1. `getDfuControl` requesting only `ActionType`.
2. `ActionType` 1 or 4–7: `setDfuControlHelper(1, 0)`, then `getDfuControl` for the enabled bit and the
   timeout byte; the bootloader wait timer is `timeout * 1000` ms.
3. `ActionType` 0: a flag is set in the driver, `setDfuControlHelper(1, 0)`, wait timer 15000 ms.
4. `ActionType` 2, 3 or above 7: a separate (error) branch, not followed [?].
5. The device signals the timeout through notification event 0 (`onDfuTimeoutEvent`).
