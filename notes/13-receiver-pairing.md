# 13 — Receiver pairing, enumeration and notifications (Unifying / Bolt)

How the agent drives a USB receiver over HID++ 1.0 registers: enabling notifications,
enumerating paired devices, pairing a Unifying device (lock window), pairing a Bolt
(BLE Pro) device (discovery + passkey), unpairing, and the receiver notifications it parses.
Register-level byte layouts are in `notes/hidpp10.md`; this note gives the sequences.

Markers: **[code]** — read from the agent's code; **[asm]** — read from the machine code
instruction by instruction; **[?]** — inferred / not verified. All addresses are function
addresses in the macOS arm64 agent.

All receiver traffic is HID++ 1.0 with device index `0xFF` (receiver) unless stated.
Short report = `0x10` (7 bytes), long report = `0x11` (20 bytes). "slot" = 0-based pairing
slot, "index" = HID++ device index = slot + 1.

## 1. Who does what

| Layer | Function | Role |
|---|---|---|
| UI request handlers | `logi::devices::device_base::on_pair_device` @ 1007cb0d4, `on_cancel_pair_device` @ 1007cb6ac, `on_discovery_status` @ 1007ca8fc, `on_locking_status` @ 1007cba38, `on_unpair_device` @ 1007c75dc | translate `devices::Receiver.*` protobuf requests into `IIReceiver` calls |
| `IIReceiver` impl | `devio::UnifyingBus` (`open_lock`, `close_lock`, `unpair`, `ble_pro_*`, `pairing_method`) | pick the register command |
| Register encoder | `devio::HPP10Command::*` | build the packets (`notes/hidpp10.md`) |
| Notification parser | `devio::UnifyingBus::onRead` @ 1002942c0 | decode receiver notifications, emit `IIReceiver::*` events |
| Event sink | `logi::devices::devio_interface::on*` @ 1008c1eb0…1008c52e8 | convert events into protobuf messages for the UI |

`IIReceiver` vtable slots used by the handlers (secondary vtable of `UnifyingBus`) [asm]:
+0x38 `pairing_method`, +0x48 `open_lock`, +0x50 `open_lock_LS2`, +0x58 `close_lock`,
+0x60 `unpair(int)`, +0x68 `ble_pro_read_discovery_status`, +0x70 `ble_pro_perform_discovery`,
+0x78 `ble_pro_pair`, +0x80 `ble_pro_cancel_pairing`, +0x88 `ble_pro_unpair`.

### Receiver family — `UnifyingBus::pairing_method()` @ 100297b10 [asm]

| Receiver PID | devio `PairingMethod` | protobuf `Receiver.PairingMethod` |
|---|---|---|
| 0xC548, 0xC546 | 0 | BLE_PRO (3) |
| 0xC52F, 0xC534 | 2 | UNIFYING_READY (2) |
| any other | 1 | UNIFYING (1) |

(Proto mapping table @ 0x1029e0134 = `[3, 1, 2]`.) `pairing_method() == 0` selects the
Bolt (BLE Pro) commands, e.g. in `UnifyingBus::unpair` @ 100297f50.

## 2. Bring-up: notifications on

1. Register 0x00, read-modify-write, byte 5 |= `0x01` (wireless notifications) —
   `enable_receiver_notifications` @ 10028e500. [asm]
   - `→ [10 FF 81 00 00 00 00]`, `← [10 FF 81 00 r4 r5 r6]`
   - `→ [10 FF 80 00 r4 (r5|01) r6]` (skipped if unchanged)
2. Register 0x00, byte 5 |= `0x08` ("software present") — `set_software_present` @ 100297640. [asm]
3. If the receiver later reports `[10 FF 80 00 …]` (another program wrote register 0), the
   agent restores byte 5 bits `0x09` (or only `0x01` when no device is configured). [code]

## 3. Enumeration of paired devices

`UnifyingBus::enumerate_devices_attempt` @ 1002918c0 and its continuations [asm]:

1. `→ [10 FF 81 02 00 00 00]` (GetRegister 0x02).
   `← [10 FF 81 02 xx N S]` — `N = resp[5]` connected/paired device count,
   `S = resp[6]` remaining slots (trace `connectedDevices=%d remainingSlots=%d`).
2. The arrival set is cleared, then `→ [10 FF 80 02 02 00 00]`
   (`set_receiver_connection_state(true)`, trace `===> Starting receiver enumeration...`).
3. The receiver answers with one **0x41 notification per paired device** (§6); each is handled
   by `perform_arrival`. No explicit delay is coded; the count of unique arrivals is checked when
   the SetRegister future completes (trace `===> ...receiver enumeration complete.`).
4. If the number of unique arrival indices ≠ `N`: error
   `Unifying device arrival unique count mismatch` (trace
   `%d devices reported by receiver but only %zu arrival reports received`) and the attempt
   fails (the caller retries [?]).
5. Per device, on demand:
   - Unifying name: `→ [10 FF 83 B5 (40+slot) 00 00]`, `← … resp[5]=len, resp[6..]=name`.
   - Unifying pairing info: `→ [10 FF 83 B5 (20+slot) 00 00]`, `←` wpid = `resp[7..8]` BE,
     device type = `resp[11]`.
   - Bolt name: `→ [10 FF 83 B5 (60+index) 01 00]`, `← resp[6]=total len, resp[7..19]=chars`;
     further parts `→ [10 FF 83 B5 (60+index) p 00]` for p = 2.., `resp[6..19]` = 14 chars each.
   - Bolt pairing info: `→ [10 FF 83 B5 (50+index) 00 00]` (layout in `notes/hidpp10.md`).

## 4. Unifying pairing (lock window)

Driven by `device_base::on_locking_status` (Locking.Status OPEN_LOCK=2 → `open_lock`,
CLOSE_LOCK=3 → `close_lock`) [asm]:

1. Open: `→ [10 FF 80 B2 01 00 00]`.
2. `← [10 FF 4A 01 err …]` — lock open (byte 3 = 1). `UnifyingBus` caches `is_lock_open`
   (`+0x11e0 = (byte3 == 1)`) and emits `LockingChange(state=byte3, error=byte4)`. [code]
3. The user switches the device on / presses connect. A newly paired device appears as
   `← [10 idx 41 proto info pidL pidH]` (§6) → `perform_arrival`.
4. `← [10 FF 4A 00 err …]` — lock closed (timeout, success or failure); `err` per §6.
5. Optional early close: `→ [10 FF 80 B2 02 00 00]`.

The lock-open argument bytes 5–6 (device number / timeout) are always 0 in the agent; their
meaning is not used [?]. `open_lock_LS2` (`[10 FF 80 B2 07 00 00]`) exists but is not called from
`on_locking_status` [?]. LIGHTSPEED receivers that expose feature 0x1894 use the same actions
through `openLock(1,0,0)` / `openLock(7,0,0)` (`AccessoryBus::open_lock` @ 10005ab28,
`open_lock_LS2` @ 10005aedc). [code]

## 5. Bolt (BLE Pro) pairing

### 5.1 Sequence

1. **Start discovery** (`on_discovery_status`, Discovery.Status DISCOVER_HID_DEVICES=2):
   `→ [10 FF 80 C0 T 01 00]`, `T` = `timeout_seconds` from the request. [asm]
2. `← [10 FF 53 st err …]` — discovery status: `st` 0 = start, 1 = cancel, 2 = stop;
   `err` 0 = none, 1 = timeout, 2 = failed (protobuf value = raw + 1). [asm]
3. For each advertising device: `← 0x4F` part 0 (device data) then parts 1..3 (name),
   see §5.2. When the name is complete the agent emits `onDiscoveryDeviceAdvertise` and keeps the
   record keyed by address string.
4. **Cancel discovery** (Discovery.Status CANCEL_DISCOVERY=3): `→ [10 FF 80 C0 00 02 00]`.
   Discovery state can be polled with `→ [10 FF 81 C0 00 00 00]`, `← resp[4]` = status.
5. **Pair** (`on_pair_device`): `→ [11 FF 82 C1 01 00 a0 a1 a2 a3 a4 a5 M E 00 00 00 00 00 00]`
   where `a0..a5` is the address little-endian (text `AA:…:FF` reversed), `M` = authentication
   method, `E` = entropy length. The handler maps protobuf `Pairing.AuthenticationMethod`
   (`from_pairing_authentication_method` @ 1008b5c7c): PASSKEY(1) → `M=1, E=20`;
   TWO_BUTTONS(2) → `M=2, E=10`; anything else → `M=0, E=0`. [asm]
6. Receiver events during pairing (§5.3):
   - `← 0x54` pairing status, state 0 (start).
   - `← 0x4D` passkey to display (keyboard: type it; mouse: click sequence) — `onPassKeyDisplay`.
   - `← 0x4E` key-press progress (start / digit in / digit out / clear / end) — `onPassKeyEntry`.
   - `← 0x54` state 2 (stop) with `err` = 0 → success; byte 11 = new device index.
     The agent then calls `perform_arrival(index−1, pid, device type, protocol)` using the
     data from the 0x4F discovery record (trace if missing:
     `cannot send device arrival for paired device %s. Discovery info is missing`) and erases
     the record. [code]
7. **Cancel pairing** (`on_cancel_pair_device`): `→ [11 FF 82 C1 02 00 …]`.
8. **Unpair**: `→ [11 FF 82 C1 03 index 00 …]`.

### 5.2 Discovery advertisement 0x4F / recovery 0x52

Both are long reports (20 bytes) from the receiver; `UnifyingBus::onRead` keys partial records
by the 16-bit value in bytes 3–4 and uses byte 5 as the part number. [code]

Part 0 of **0x4F** (device advertisement, needs ≥ 19 bytes):

| Offset | Size | Field (→ event argument) | Byte order |
|---|---|---|---|
| 3 | 2 | record key | little-endian |
| 5 | 1 | part = 0 | — |
| 6 | 1 | protocol type (`ProtocolType`, 16 = BlePro) | — |
| 7 | 1 | device type, low nibble (`DeviceType`) | — |
| 8 | 2 | PID → `Receiver.Advertise.pid` | little-endian |
| 10 | 6 | device address → `device_address` (bytes 15..10 printed as text) | little-endian |
| 16 | 1 | int argument not copied into `Receiver.Advertise` [?] | — |
| 17 | 1 | → `Receiver.Advertise.psd` | — |
| 18 | 1 | authentication method bitmask → `authentication_method` | — |

Part 0 of **0x52** (device recovery):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 6 | 1 | protocol type | — |
| 7 | 2 | PID → `Receiver.Recovery.pid` | little-endian |
| 9 | 6 | device address | little-endian |
| 15 | 1 | int argument [?] | — |
| 16 | 4 | unit id → `Receiver.Recovery.unit_id` | big-endian |

Name parts (byte 5 = 1..3): part 1 — byte 6 = name length, name characters from byte 7
(up to 13); parts 2–3 — characters from byte 6 [?: exact continuation offsets]. Trailing
spaces are trimmed; then `onDiscoveryDeviceAdvertise` / `onDiscoveryDeviceRecovery` fire. [code]
A 0x53 notification clears all partial and complete discovery records. [code]

Authentication method bitmask (`from_authentication_method` @ 1008b1a60) [asm]:
bit 0 → PASSKEY, else bit 1 → TWO_BUTTONS, else bit 7 → PREPARING, else UNKNOWN.

### 5.3 Passkey notifications

**0x4D — passkey display** (≥ 14 bytes) [code]:

| Offset | Size | Field |
|---|---|---|
| 3 | 1 | number of passkey bytes `n` |
| 4 | n | passkey characters (copied as is into `Receiver.PassKeyDisplay.passkey`; ASCII digits [?]) |
| len−10 | 6 | device address, little-endian (bytes 10–15 of a 20-byte report) |

**0x4E — passkey entry progress** (≥ 20 bytes) [code]:

| Offset | Size | Field |
|---|---|---|
| 3 | 1 | code: 0 START, 1 DIGIT_IN, 2 DIGIT_OUT, 3 CLEAR, 4 END (protobuf = raw + 1) |
| 4 | 6 | device address, little-endian |

**0x54 — pairing status** [code]:

| Offset | Size | Field |
|---|---|---|
| 3 | 1 | state: 0 start, 1 cancel, 2 stop (protobuf = raw + 1) |
| 4 | 1 | error: 0 none, 1 timeout, 2 failed (protobuf = raw + 1; raw ≥ 3 → UNKNOWN) |
| 5 | 6 | device address, little-endian (bytes `len−15 .. len−10`) |
| 11 | 1 | device index of the paired device (1-based) |

## 6. Receiver notifications parsed by `UnifyingBus::onRead` @ 1002942c0

Only packets ≥ 7 bytes are examined; byte 2 is the sub-id. [code]

| Sub-id | Name (event) | Fields | Agent action |
|---|---|---|---|
| 0x40 | device disconnection | byte 1 = index; handled only when byte 3 = `0x02` | `perform_removal(index−1)` (device unpaired) |
| 0x41 | device connection | byte 1 = index (1..max), byte 3 = protocol (`ProtocolType`), byte 4: low nibble = device type, bit 6 set = link **not** established; bytes 5–6 = PID little-endian | `perform_arrival(index−1, pid, type, protocol, connected = !(b4 & 0x40))`; protocol `0x02` (27 MHz) is ignored |
| 0x4A | lock change | byte 3: 1 = open, 0 = closed; byte 4 = error | `LockingChange::onLockingChange` |
| 0x4D | passkey display | §5.3 | `BleProPairing::onPassKeyDisplay` |
| 0x4E | passkey entry | §5.3 | `BleProPairing::onPassKeyEntry` |
| 0x4F | discovery advertise | §5.2 | `BleProDiscovery::onDiscoveryDeviceAdvertise` |
| 0x52 | discovery recovery | §5.2 | `BleProDiscovery::onDiscoveryDeviceRecovery` |
| 0x53 | discovery status | byte 3 state, byte 4 error | `BleProDiscovery::onDiscoveryStatusChange` |
| 0x54 | pairing status | §5.3 | `BleProPairing::onPairingStatusChange` (+ arrival on success) |
| 0x56 | DFU control timeout | — | `DfuControlTimeout::onDfuControlTimeout` |
| 0x80 (reg 0x00, index 0xFF) | register 0 written | — | `RegisterZeroOverwritten` (§2) |

Lock-change error codes (`from_locking_change_error` @ 1008b1a9c, protobuf = raw + 1) [asm]:
0 none, 1 timeout, 2 unsupported device, 3 too many devices, 4 receiver out of OTP memory,
5 device out of OTP memory, 6 connection sequence timeout. Lock state: raw 1 → OPENED,
raw 0 → CLOSED (`from_locking_change_state` @ 1008b1aa8).

## 7. Unpair

- Unifying / Unifying-ready: `→ [10 FF 80 B2 03 index 00]`; the receiver confirms with
  `← [10 index 40 02 …]` → device removed. [asm / code]
- Bolt: `→ [11 FF 82 C1 03 index 00 …]`. [asm]
- `index` = `IDevice::bus_port()` = slot + 1 (from `device_base::on_unpair_device`). [asm]

## 8. Host switching (devices, not receivers)

Host switching is a device feature, not a receiver register: 0x1814 ChangeHost
(`SetCurrentHost(host)`, function 1, byte 0 = host) and 0x1815 HostsInfos for host
metadata — see `features/1814-ChangeHost.md` and `features/1815-HostsInfos.md`. The
`logi::devices::feature_1814_change_host` layer only uses `GetCapabilities` bit 0 as
"firmware coupled-switch capable" (`is_fw_coupled_switch_capable` @ 1009ba324). [asm]
Whether the host number sent by `on_change_host_handler` is 0- or 1-based was not traced [?].

## Open items

- Bytes 5–6 of the Unifying open-lock command (always 0 here).
- 0x4F byte 16 / 0x52 byte 15 meaning; exact name-chunk offsets for parts 2–3.
- Whether 0x41 arrivals during enumeration always precede the SetRegister 0x02 acknowledgement.
- Callers of `open_lock_LS2` and of `enter_dfu`.
