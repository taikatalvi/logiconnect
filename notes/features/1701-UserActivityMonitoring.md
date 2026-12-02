# 0x1701 UserActivityMonitoring

Class: `devio::Feature1701UserActivityMonitoring` (asynchronous). Calls go through vtable slot `+0x38`, the function number is the third argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
In all three responses a minimum-length check applies: fewer than 16 bytes (0x10) → exception `CommandResponseTooShort`.

## Function 0 — GetCapabilities

Request: no parameters (empty vector).

Response (minimum 16 bytes, the first 3 are actually read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 — customizable timeout supported | — |
| 1 | 2 | default timeout (`word >> 16` = `byte1 << 8 \| byte2`) | big-endian |

The result is placed into a single 32-bit state field as `(byte0 & 1) | (byte1 << 24) | (byte2 << 16)`.
Names [asm]: the DFU driver `logi::dfu::BdfuDevioDevice` (@ 0x10176d184 ff.) stores `word & 1` at
`+0x268` and `word >> 16` at `+0x26c` and logs them with
`BDFU Capabilities for %#x: Customizable Timeout: %d, Default Timeout: %d, ...`. The unit of the
timeout is not visible [?].

## Function 1 — SetUserIdleThreshold

Request (3-byte buffer, `operator_new(3)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `SetUserIdleThresholdParameters+0` — enable; the DFU driver always sets 1 [asm] | — |
| 1 | 2 | `parameters+2` — idle threshold; the DFU driver sends its own value (`+0x41c`) only when "customizable timeout" is supported, otherwise 0 [asm] | big-endian |

(`BdfuDevioDevice::StartUserActivityMonitor` @ 0x10176d5a0: `strb #1, [sp+0xc4]`,
`strh 0, [sp+0xc6]`, then `if (+0x268) strh (+0x41c), [sp+0xc6]`.) The name "enable" is
descriptive; the threshold unit is not visible [?].

Response (minimum 16 bytes, the first 2 are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value (probably the applied threshold; the DFU driver does not use it) [?] | big-endian |

The byte at offset 0 is placed in the high byte of the 16-bit field, byte 1 — in the low byte (`CONCAT11(byte0, byte1)`).

## Function 2 — GetUserActivityStatus

Request: no parameters.

Response: parsing is identical to function 0 (minimum 16 bytes, bytes 0–2 are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 — user monitoring enabled | — |
| 1 | 2 | idle time elapsed (`word >> 16`) | big-endian |

Names [asm]: `BdfuDevioDevice::GetUserActivityMonitorStatus` continuation (@ 0x101783a38) logs
`word & 1` with "User monitoring enabled: %s" and `word >> 16` with "Idle time elapsed: %d".

## Notifications — onFeatureReport

`onFeatureReport(int, vector<Byte>)`: minimum 2 bytes. Reads bytes 0–1 as a 16-bit big-endian value (`byte0<<8 | byte1`) and publishes `IIFeature1701UserActivityMonitoring::Report`.
The event number is not checked separately — the handler immediately treats the first 2 bytes as the payload.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | idle value: nonzero = user idle | big-endian |

The subscriber callback is `IFeature1701UserActivityMonitoring::Report::onUserIdle`.
`BdfuDevioDevice::onUserIdle` (@ 0x101772348) sets its "user idle" flag (`+0x32a`) to
`value != 0` and calls `ControlBdfu()` [asm] — the DFU driver uses this to start a deferred
update while the user is idle.
