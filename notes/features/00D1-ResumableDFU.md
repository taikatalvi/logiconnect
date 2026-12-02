# 0x00D1 ResumableDFU

Class: `devio::Feature00d1ResumableDFU` (asynchronous). Driver that uses it: `logi::dfu::BdfuDevioDevice`
("BDFU", background DFU), source file name in the log strings: `bdfu_devio_device.cpp`.

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Status codes — RDfuStatus [asm]

Names from `devio::dfu_status_code_name(RDfuStatus const&)` @ 0x100314f0c (jump table at 0x102962d5c):

| Value | Name | Value | Name |
|---|---|---|---|
| 0x00 | RESERVED | 0x80 | INVALID_MAGIC_STRING |
| 0x01 | DFU_NOT_STARTED | 0x81 | INVALID_FW_ENTITY |
| 0x02 | DATA_TRANSFER_READY | 0x82 | DEVICE_BUSY |
| 0x03 | DATA_TRANSFER_WAIT | 0x83 | DEVICE_OPERATION_FAILURE |
| 0x04 | DFU_TRANSFER_COMPLETE | 0x84 | NOT_SUPPORTED |
| 0x05 | DFU_APPLY_PENDING | 0x85 | DFU_STATE_ERROR |
| 0x06 | DFU_TRANSFER_PKT_ACK | 0x86 | INVALID_BLOCK |
| 0x07 | DFU_ABORT | 0xFF | GENERIC_ERROR |

Other values print `Unknown`.

## Common status parsing — CreateDfuStatusData

Used for the responses of functions 1–4 and for the notification.
At least 3 bytes required, otherwise `DevioExceptionCommandResponseTooShort`.
Result structure `DfuStatusData`: `+0` entity, `+4` status, `+8` numeric field, `+0x10` raw bytes.

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | firmware entity index. The driver passes it to `StartBdfu(entity)`, `StartTransfer(entity, …)` and `SwitchFirmware(entity)` [asm, 0x101772874 / 0x101772958 / 0x101772ac0] |
| 1 | 1 | `RDfuStatus` (table above); also selects the format of the remainder |
| 2… | variable | depends on byte 1, see below |

| Byte 1 | Numeric field (`+8`) | Raw result data | Meaning in the driver [asm] |
|---|---|---|---|
| 6 `DFU_TRANSFER_PKT_ACK` | offset 2, 4 bytes, big-endian | from offset 6 to the end | progress value passed to `DFUStats::UpdateProgress` |
| 3 `DATA_TRANSFER_WAIT` | offset 2, 2 bytes, big-endian | from offset 2 to the end (including these two bytes) | passed to `BdfuTransferDataWait` (a wait timer) |
| 2 `DATA_TRANSFER_READY` | offset 2, 2 bytes, big-endian | from offset 4 to the end | block id requested by the device (`[BDFU] DATA_TRANSFER_READY for block %d`) |
| other | none (0) | from offset 2 to the end | for errors: logged as "Additional parameter … payload" |

## Function 0 — GetCapabilities

The `+0x38` call with function number 0 is visible explicitly.

Request: no parameters.

Response (there is no length check in the lambda):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | `Capabilities` byte |

Bits, from `BdfuDevioDevice::GetCapabilities` @ 0x10176d0fc and its log string
`Resumable DFU: %d, Deferrable DFU: %d, Forcible DFU: %d` [asm]:

| Bit | Meaning |
|---|---|
| 0 | Resumable DFU |
| 1 | Deferrable DFU |
| 2 | Forcible DFU |

## Functions 1–4 — via SendStatusCommand

`SendStatusCommand(int n, vector<Byte> params)` @ 0x100312f74 forwards its `w1` (`n`) unchanged as the function
number of the generic send (vtable `+0x38`) [asm]. The methods below call it with `n` = 1, 2, 3, 4, so these are
functions 1–4. The response in all four cases is parsed by `CreateDfuStatusData` (see above).

### Function 1 — StartDfu

Request (16 bytes, the buffer is zeroed):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | firmware entity index |
| 1 | up to 10 | the `magicStr` of the firmware file, as bytes; no more than 10 are copied, the remainder — zeros |
| 11 | 5 | zeros |

Source [asm]: `BdfuDevioDevice::StartBdfu` @ 0x10176e228 fills `StartDfuParams` with the entity (byte 0) and the
vector at `ContentJson+0x50`; `D1FirmwareData::ContentJson` @ 0x1017b24a8 fills that vector from the JSON key
`magicStr`, a hex string (an optional `0x` prefix is skipped) converted two characters per byte.

### Function 2 — GetDfuStatus

Request (1 byte):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | firmware entity index (`BdfuDevioDevice::GetBdfuStatus(int entity)` @ 0x10176f20c) [asm] |

### Function 3 — ApplyDfu

Request (2 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | firmware entity index |
| 1 | 1 | bit 0 — `ApplyDfuParams` byte 1; bit 1 — `ApplyDfuParams` byte 2 (in the code `p[2] << 9 \| p[1] << 8` in a 16-bit little-endian word) |

Only caller: `BdfuDevioDevice::SwitchFirmware(entity)` @ 0x101773730 [asm]. It always sends bit 0 = 0, and
bit 1 = the "Forcible DFU" capability bit (capability bit 2). The name of bit 0 is not visible [?];
by its position next to the "Deferrable DFU" capability it is probably a "defer" flag [?].

### Function 4 — TransferDfuData

`TransferDfuData(params)` @ 0x1003146b4 is a tail call `SendStatusCommand(4, params)`: the start of
`TransferDfuDataParams` is itself the byte vector sent as is [asm].

Request (as built by `BdfuDevioDevice::RunTransfer` @ 0x1017759f0) [asm]:

| Offset | Size | Field |
|---|---|---|
| 0 | up to 16 | the next 16 bytes of the requested block. The block data is stored as a hex string in the firmware file; each request takes up to 32 hex characters from the current offset and converts them two characters per byte |

There is no header (no block id, no offset) in the request. On a write error the driver retries
(`WriteError on TransferDfuData. Retry %u of %u`), then aborts.

## Notifications

`onFeatureReport(event, data)`:

| Event | Data |
|---|---|
| 0 | an empty report → error code 2; otherwise parsed by `CreateDfuStatusData` (the tables above), the result goes to the subscribers of `IIFeature00d1ResumableDFU::Report` (method `IFeature00d1ResumableDFU::Report::onDfuStatus`, full name from the string table) |

Other event numbers are ignored.

## BDFU sequence used by the agent (`BdfuDevioDevice::onDfuStatus` @ 0x1017723a8) [asm]

The driver is event-driven: it reacts to the status in each response/notification (jump table at 0x102a93060):

| Status | Driver action |
|---|---|
| 0x01 DFU_NOT_STARTED | `StartBdfu(entity)` → function 1 `StartDfu(entity, magicStr)` |
| 0x02 DATA_TRANSFER_READY | `StartTransfer(entity, blockId)` → the transfer thread sends the block with function 4, 16 bytes per request |
| 0x03 DATA_TRANSFER_WAIT | `BdfuTransferDataWait(…, value)` — start a wait timer |
| 0x06 DFU_TRANSFER_PKT_ACK | stop the ack timer, `UpdateProgress(value)`, wake the transfer thread for the next 16 bytes |
| 0x04 DFU_TRANSFER_COMPLETE | report progress, then `SwitchFirmware(entity)` → function 3 `ApplyDfu`, then `ProcessDfu(false)` |
| 0x05 DFU_APPLY_PENDING | log only |
| 0x86 INVALID_BLOCK | counted as a non-critical issue (retry counter at `+0x420`, limit at `+0x421`); under the limit it re-reads the status with function 2, otherwise aborts |
| 0x00, 0x07, 0x80–0x85, 0xFF | `AbortBdfu` with the status and the extra payload |
| any other | `AbortBdfu` (`Unknown RDfuStatus {} received payload {}`) |

The capabilities (function 0) are read before, together with feature 0x1701 (user idle monitoring), which the
driver uses to pause/resume the transfer while the user is active.

## Not decoded

- The name of `ApplyDfu` bit 0 (the agent always sends 0).
- The meaning of the 16-bit value of `DATA_TRANSFER_WAIT` (unit not visible).
