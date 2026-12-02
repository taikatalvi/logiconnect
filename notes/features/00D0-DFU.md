# 0x00D0 DFU

Class: `devio::Feature00d0DFU` (asynchronous). Driver that uses it: `logi::dfu::cDevioDevice`
(the agent's classic DFU path).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

Common result `DfuCmdDataResult` (the `DfuStart` and `DfuCmdData` lambdas are identical):

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | packet number, big-endian. The driver reads it with a byte swap (`rev`) after `DfuStart` and passes it to `SendNextPacket` [asm, 0x1017996d8] |
| 4 | 1 | `DfuStatus` (values below) |
| 0… | the whole response | copied in full as raw result data |

There is no minimum length check before reading byte 4 in the lambdas.

## DfuStatus values [asm]

Names from `devio::dfu_status_code_name` @ 0x10030c418 (jump table, values 0..0xA8). Bit 7 is a flag:
value `0x80 | s` prints as `<name of s>_With_Device_Params` for every `s` below.

| Value | Name | Value | Name |
|---|---|---|---|
| 0x00 | No_Status | 0x19 | Command_In_Progress |
| 0x01 | Packet_Success | 0x1A | Address_Size_Combo_Out_Of_Range |
| 0x02 | Dfu_Success | 0x1B | Unaligned_Address |
| 0x03 | Wait_For_Event | 0x1C | Bad_Size |
| 0x04 | Generic_Error | 0x1D | Missing_Program_Data |
| 0x05 | Entity_Restart_Required | 0x1E | Missing_Check_Data |
| 0x06 | System_Restart_Required | 0x1F | Data_Write_Failure |
| 0x10 | Unknown_Error | 0x20 | Data_Verify_Failure |
| 0x11 | Bad_Power | 0x21 | Bad_Firmware |
| 0x12 | Unsupported_Fw_Entity | 0x22 | Firmware_Check_Failure |
| 0x13 | Unsupported_Encryption_Mode | 0x23 | Blocked_Command_Restart_Required |
| 0x14 | Bad_Magic_String | 0x24 | Erase_abort_in_Progress |
| 0x15 | Erase_Failure | 0x25 | Bad_Incompatible_Flag_Field |
| 0x16 | Dfu_Not_Started | 0x26 | Program_Check_Data_Decryption_Failure |
| 0x17 | Bad_Sequence_Number | 0x27 | Bad_Incompatible_Security_Level |
| 0x18 | Unsupported_Cmd | 0x28 | Missing_Prerequisite |

Other values print `Unknown`.

`cDevioDevice::IsDfuError(s)` @ 0x10179c960 [asm]: returns false only for `s` in {0, 1, 2, 3, 0x19};
everything else (4..0x18 and anything above 0x19) is an error.

## Functions 0–3 — DfuCmdData0 … DfuCmdData3 (data packets)

`DfuCmdData(int n, vector<Byte> data)` @ 0x100307f00 forwards its `w1` (`n`) unchanged as the function
number of the generic send (vtable `+0x38`, first argument) [asm]. `DfuCmdData0..3` call it with `n` = 0, 1, 2, 3,
so these are functions 0–3.

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 16 | one 16-byte packet of the firmware image (see the sequence below) |

Response: `DfuCmdDataResult` (see above).

### DFUSendPacket / DFUSendPacketAsync / DFUSendPacketAsync_WithResult

There is no own function: they call `DfuCmdData((packetNum + 1) & 3, data)`, where `packetNum` is the first
parameter (`unsigned int`) [asm, 0x10030a4d4]. Trace string: `DFUSendPacket:Sending packet : 0x%04x`.

- `DFUSendPacketAsync`, after the response, gives to the subscribers of `IIFeature00d0DFU::Report`
  (method `IFeature00d0DFU::Report::onDfuStatus`, full name from the string table) a pair:
  `packetNum + 1` and the raw response data.
- `DFUSendPacketAsync_WithResult` returns `DfuStatus`, the raw data and `packetNum + 1`.
- `DFUSendPacket` — a synchronous wrapper over `DFUSendPacketAsync` (primary vtable `+0xb8`).

## Function 4 — DfuStart

The `+0x38` call with function number 4 is visible explicitly.

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 16 | packet 0 of the firmware image (the first 16 bytes). The driver also keeps byte 13 of this packet (`cDevioDevice+0x5e0`); its meaning is not named [?] |

Response: `DfuCmdDataResult` (see above).

## Function 5 — Restart / RestartAsync

Signature: `RestartAsync(int)`. Sending via slot `+0x28` (`future<void>`), function number 5.
`Restart` — a synchronous wrapper.

Request (1 byte):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | firmware entity index. The driver lambda `RestartDevice(bool,bool)::$_0(unsigned char)` passes its entity argument here and logs `restart attempt %d/%d for entity %d` [asm, 0x101795c34] |

Response: not parsed.

## Notifications

`onFeatureReport(event, data)` — the event number is not checked, any report is handled the same way.
At least 3 bytes are required (otherwise error code 2), although 4 are read:

| Offset | Size | Field |
|---|---|---|
| 0 | 4 | packet number, big-endian. The subscriber `cDevioDevice::onDfuStatus(unsigned int, vector)` logs it as `packetNumber` [asm, 0x10179eb00] |
| 4 | 1 | `DfuStatus` — read by the subscriber as `data[4]` [asm, 0x10179eab0] |
| 0… | the whole report | passed as raw data |

Subscriber method: `IFeature00d0DFU::Report::onDfuStatus`.

## DFU sequence used by the agent (`cDevioDevice`) [asm]

1. Put the device into bootloader mode through 0x00C1 / 0x00C2 / 0x00C3 (see those files;
   `cDevioDevice::EnterBootloaderMode` @ 0x10179129c).
2. The firmware image is cut into 16-byte packets: `packet(k)` = image bytes `[16k, 16k+16)`;
   an out-of-range `k` gives an empty packet (`cDevioDevice::packet` @ 0x10179c42c).
3. `StartDFU` @ 0x101798a54: send `DfuStart` (function 4) with `packet(0)`. Accepted if the status is
   0..3 or 0x19 (`Command_In_Progress`). Then `SendNextPacket(N)` with `N` = response bytes 0–3 (big-endian).
4. `SendNextPacket(N)` @ 0x10179d730: send `packet(N + 1)` through `DFUSendPacket(N, …)`, i.e. with function
   number `(N + 1) & 3`. An empty packet (end of image) is not sent; the log says
   `SendNextPacket Error: next packet is empty!`.
5. `onDfuStatus(packetNumber, data)` @ 0x10179ea6c dispatches on `data[4]` (jump table at 0x102a957f8):
   - 0x01 `Packet_Success` → `SendNextPacket(packetNumber)` unless a cooldown is active.
   - 0x03 `Wait_For_Event` → start a timer whose length comes from the agent's own setting
     (`cDevioDevice+0x32c`, logged as milliseconds), not from the packet.
   - 0x02 `Dfu_Success` and 0x05 `Entity_Restart_Required` share one branch; 0x06 `System_Restart_Required`
     has its own. These paths log `entity update success`, call `RestartDevice` (function 5 per entity) and
     `SelectNextFirmwareEntityToUpdate`. Which call belongs to which status was not separated [?].
   - 0x16 `Dfu_Not_Started` and 0x17 `Bad_Sequence_Number` share one branch (not followed further [?]).
   - 0x27 `Bad_Incompatible_Security_Level` (and 0xA7) → `OnBadOrIncompatibleSecurityLevel` with the bytes from offset 5.
   - everything else (including 0x00 and 0x04) → error log `Devio DFU status error %#x (%s) at packetNumber %d`.

## Not decoded

- The internal structure of packet 0 (the image header) beyond its length of 16 bytes.
- The exact per-status split of the success/restart branch (see step 5).
