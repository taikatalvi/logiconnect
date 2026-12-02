# HID++ 1.0 — register protocol (`devio::HPP10Command`)

Commands are issued by `UnifyingBus` (the receiver itself, device index 0xFF) and by
`UnifyingDevice`. The receiver-side pairing / enumeration flows that use these registers are
described end to end in `notes/13-receiver-pairing.md`.

Markers: **[code]** — read from the agent's code (function bodies); **[asm]** — read from
the machine code instruction by instruction; **[?]** — inferred / not verified.
Unmarked statements in tables are [code].

## Report format

Unlike HID++ 2.0 features (where offsets are counted from byte 4), `HPP10Command` assembles
a **raw register report**, so below all offsets are counted **from byte 0 of the packet**.

```
byte 0   report ID   0x10 — short (7-byte buffer), 0x11 — long (20-byte buffer = 0x14)
byte 1   device index 0xFF by default; UnifyingDevice::write overwrites with (slot+1)
byte 2   sub-id      0x80 SetRegister, 0x81 GetRegister, 0x82 SetLongRegister, 0x83 GetLongRegister
byte 3   register address
byte 4+  register value (short — bytes 4–6, long — bytes 4–19)
```

- The device index in the buffer plays no role for device-side commands — it is overwritten
  by the bus (`+0x1c0 + 1`), see `notes/01-transport.md`. Commands sent to the receiver keep 0xFF.
- The response is matched by byte 3 (`resp[3] == req[3]`, i.e. the register address) —
  seen in `start_session`, `set_passwd0`, `mdf_*`, `read_software_extra_information`. [code]
- GetLongRegister (0x83) requests are 7-byte short reports (report 0x10); only the answer is long.
  Answers shorter than expected are zero-padded on the right before parsing (all parsers below
  resize the vector to 7 or 20 bytes first). [asm]

### Register header constants

Most methods write the first 4 bytes as one 32-bit word loaded from a constant in `__const`.
Each constant is `[report_id, device_index=0xFF, sub_id, register]`. [asm]

| Constant @ | report_id | sub_id | register | Methods |
|---|---|---|---|---|
| 0x10293ffd8 | 0x10 | 0x80 SetReg | 0x02 | set_receiver_connection_state |
| 0x10293ffe0 | 0x10 | 0x81 GetReg | 0x02 | read_receiver_connection_state |
| 0x10293ffe8 | 0x10 | 0x83 GetLong | 0xB5 | read_receiver_paired_device_name, read_pairing_info, ble_pro_read_pairing_info |
| 0x10293fff0 | 0x10 | 0x81 GetReg | 0x03 | set_config_pending (RMW: reads, then writes sub-id 0x80) |
| 0x10293fff8 | 0x10 | 0x80 SetReg | 0xB2 | open_lock, open_lock_LS2, close_lock, unpair |
| 0x102940000 | 0x10 | 0x83 GetLong | 0xB3 | get_activity |
| 0x102940008 | 0x10 | 0x81 GetReg | 0xC0 | ble_pro_read_discovery_status |
| 0x102940010 | 0x10 | 0x80 SetReg | 0xC0 | ble_pro_perform_discovery |
| 0x102940018 | 0x11 | 0x82 SetLong | 0xC1 | ble_pro_cancel_pairing, ble_pro_unpair, ble_pro_pair |
| 0x102940020 | 0x10 | 0x83 GetLong | 0xF5 | read_dfu_control |
| 0x102940028 | 0x11 | 0x82 SetLong | 0xF5 | set_dfu_control |
| 0x102940030 | 0x11 | 0x82 SetLong | 0xF7 | start_session |
| 0x102940038 | 0x11 | 0x82 SetLong | 0xF8 | set_passwd0 |
| 0x102940040 | 0x10 | 0x81 GetReg | 0xF9 | mdf_get_info |
| 0x102940048 | 0x10 | 0x80 SetReg | 0xF9 | mdf_disable_features |
| 0x102940050 | 0x10 | 0x80 SetReg | 0xFA | mdf_enable_features |
| 0x102940058 | 0x10 | 0x83 GetLong | 0xFB | read_unique_identifier_async |
| 0x102940060 | 0x10 | 0x83 GetLong | 0xF4 | read_receiver_firmware_info_async |
| 0x102940068 | 0x10 | 0x83 GetLong | 0xFC | read_software_extra_information (both overloads) |

Registers written without a constant: 0x00 (`short_register_bit_operation_async`, header built
byte by byte) and 0xF0 (`enter_dfu`).

### Device-slot numbering

`slot` below is the 0-based pairing slot (`UnifyingDevice +0x1c0`); the HID++ device index is
`slot + 1` (`UnifyingDevice::bus_port()` @ 1002af484 returns `+0x1c0` + 1). [asm]
`get_devname` / `get_pairing_info` / `get_ble_pro_pairing_info` pass the 0-based slot. [asm]

---

## Register 0x00 — notification flags (short_register_bit_operation[_async])

`short_register_bit_operation_async(dev, reg, set4, set5, set6, clr4, clr5, clr6)` —
read-modify-write over a short register. Trace string:
`short_register_bit_operation_async(%02x: set %02x %02x %02x clear %02x %02x %02x )`.
The synchronous wrapper calls the async version and waits.

Step 1 — GetRegister: `[0x10, 0xFF, 0x81, reg, 0, 0, 0]`.

Step 2 (continuation @ 100202d50) [asm]: the request buffer is reused, byte 2 ← `0x80`, and
for i = 4..6: `byte[i] = (resp[i] & ~clr[i]) | set[i]`. If all three bytes equal the read
values, nothing is written (trace `exit (true, no change)`); otherwise SetRegister
`[0x10, 0xFF, 0x80, reg, b4, b5, b6]` is sent.

Callers on register 0x00 [asm]:

| Caller | Bits set | Meaning (from caller name / trace) |
|---|---|---|
| `UnifyingBus::enable_receiver_notifications` @ 10028e500 | byte 5 \|= 0x01 | wireless (device connect/disconnect) notifications |
| `UnifyingBus::set_software_present` @ 100297640 | byte 5 \|= 0x08 | "software present" |
| `UnifyingBus::onRegisterZeroOverwritten` @ 10029779c | byte 5 \|= 0x09, or 0x01 when no device is configured | restore both bits (trace strings) |

The receiver echoes writes to register 0 made by other software as `[0x10, 0xFF, 0x80, 0x00, …]`;
`UnifyingBus::onRead` detects `byte1==0xFF && byte2==0x80 && byte3==0x00` and fires
`RegisterZeroOverwritten` (trace: "other software might have cleared software present and
wireless notification bits"). [code]

---

## Receiver / connection registers

### 0x02 — set_receiver_connection_state(dev, bool)
SetRegister `[0x10, 0xFF, 0x80, 0x02, v, 0, 0]`, `v = 0x02` if bool is true, else `0x00`.
Used with `true` by `UnifyingBus::enumerate_devices_attempt` (continuation @ 1002a7958) to
make the receiver re-announce every paired device as a 0x41 notification ("fake device
arrival"). [asm]

### 0x02 — read_receiver_connection_state(dev)
GetRegister `[0x10, 0xFF, 0x81, 0x02, 0, 0, 0]`.
Response (continuation @ 1001fecf4, trace
`read_receiver_connection_state got connectedDevices=%d remainingSlots=%d`) [asm]:

| Offset | Size | Field |
|---|---|---|
| 5 | 1 | connectedDevices — number of paired/connected devices |
| 6 | 1 | remainingSlots — free pairing slots |

`ReceiverConnectionStateResponse = { u32 connectedDevices; u32 remainingSlots }`.

### 0xB5 — read_receiver_paired_device_name(dev, slot, part)
GetLongRegister `[0x10, 0xFF, 0x83, 0xB5, sel, part, 0]`. The selector depends on
`IDevice::is_ble_pro_receiver()` (vtable slot +0x1d8) [asm]:

| Receiver | byte 4 (sel) | byte 5 |
|---|---|---|
| Unifying / other | `0x40 + slot` | `0x00` |
| BLE Pro (Bolt) | `0x61 + slot` (= `0x60 + device index`) | part number 1..n |

Response parsing (continuation @ 100201a9c) [asm]:

- Unifying: `resp[5]` = name length (capped at 14), name = `resp[6 .. 6+len)`.
- Bolt, part 1: `resp[6]` = total name length, name chars = `resp[7..19]` (13 bytes).
- Bolt, part ≥ 2: name chars = `resp[6..19]` (14 bytes).

For Bolt with `part == 0` the method first reads part 1, then (continuation @ 100200454)
computes `n = ceil((total_len − received)/14)` and reads parts 2..n+1, concatenating the chunks.
A zero total length logs `got device_name_length=0`. [asm]

### 0xB5 — read_pairing_info(dev, slot) — Unifying
GetLongRegister `[0x10, 0xFF, 0x83, 0xB5, 0x20 + slot, 0, 0]`. Response (continuation
@ 1002065ec, padded to 20 bytes) → `devio::PairingInfo` [asm]:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 7 | 2 | wireless PID (`PairingInfo+8`) | big-endian (`resp[7]<<8 \| resp[8]`) |
| 9 | 1 | `PairingInfo+4` — consumer not found [?] | — |
| 11 | 1 | device type (`PairingInfo+0`), `DeviceType` enum 1..13 | — |

The device-type use is confirmed by `logi::devices::devio_helper::dev_type` (continuation
@ 1008b8a24), which maps `PairingInfo+0` (1..13) through a table. [asm]

### 0xB5 — ble_pro_read_pairing_info(dev, slot) — Bolt
GetLongRegister `[0x10, 0xFF, 0x83, 0xB5, 0x51 + slot, 0, 0]` (= `0x50 + device index`).
Response (continuation @ 1002055f4, padded to 20 bytes) → `BleProPairing::Info` [asm]:

| Offset | Size | Field (Info offset) | Byte order / note |
|---|---|---|---|
| 5 | 1 | device type (`+4`), low nibble only (`& 0x0F`) | — |
| 6 | 2 | `+8` — wireless PID [?] | little-endian (`resp[6] \| resp[7]<<8`) |
| 8 | 4 | `+0x14` — unit id [?] | big-endian |
| 12 | 1 | `+0x18` [?] | — |
| 13 | 1 | `+0x1c` [?] | — |
| 14 | 1 | authentication method bitmask (`+0`) | see `notes/13` |
| 15 | 1 | entropy length (`+0xc`) | — |
| 16 | 1 | `+0x10 = (resp[16] == 0)` → `in_recovery_state` | — |

Confirmed by `device_base::add_interface` (continuation @ 1007e6fa4), which copies `+0` →
`Receiver.BleProPairingInfo.authentication_method`, `+0xc` → `entropy_length`, `+0x10` →
`in_recovery_state`, and `+4` → device type. [asm]

### 0x03 — set_config_pending(dev, bitN)
Read-modify-write over register 0x03:
1. GetRegister `[0x10, 0xFF, 0x81, 0x03, 0, 0, 0]`.
2. If the response length > 6: byte 2 ← `0x80`, byte 4 ← `resp[4] | (1 << (bitN & 0x1f))`,
   bytes 5–6 ← `resp[5..6]`; SetRegister is sent.

### 0xB3 — get_activity(dev)
GetLongRegister `[0x10, 0xFF, 0x83, 0xB3, 0, 0, 0]`. The response must be ≥ 10 bytes;
`resp[4..9]` are copied **as raw bytes** into a 6-byte vector (no integer decoding, so no byte
order applies) [code]. One byte per pairing slot (6 slots) [?].

### 0xB2 — pairing lock and unpair (Unifying)
SetRegister `[0x10, 0xFF, 0x80, 0xB2, action, p5, 0]` [asm]:

| Method | byte 4 (action) | byte 5 |
|---|---|---|
| open_lock | `0x01` | `0x00` |
| close_lock | `0x02` | `0x00` |
| unpair | `0x03` | device index (1-based, see below) |
| open_lock_LS2 | `0x07` | `0x00` |

`unpair` receives `IDevice::bus_port()` = slot + 1 from `device_base::on_unpair_device`
(@ 1007c75dc → `IIReceiver` slot +0x60 = `UnifyingBus::unpair`). `UnifyingBus::unpair`
sends this register only when `pairing_method() != 0`; for Bolt receivers it uses
`ble_pro_unpair` (0xC1) instead. [asm]
`open_lock` is used by `device_base::on_locking_status` (Locking.Status OPEN_LOCK);
`open_lock_LS2` is not called from that handler (caller not found [?]).

---

## BLE Pro (Bolt) registers

### 0xC0 — ble_pro_read_discovery_status(dev, &status)
GetRegister `[0x10, 0xFF, 0x81, 0xC0, 0, 0, 0]`; response needs ≥ 7 bytes, `status ← resp[4]`.

### 0xC0 — ble_pro_perform_discovery(dev, timeout, status)
SetRegister `[0x10, 0xFF, 0x80, 0xC0, timeout, status, 0]`. `UnifyingBus` passes
`(timeout_seconds, Status)`; `device_base::on_discovery_status` sends status 1 (discover) with
the request's `timeout_seconds`, and status 2 (cancel) with timeout 0. [asm]

### 0xC1 — ble_pro_pair(dev, address, auth, entropy)
SetLongRegister (report 0x11) [asm, stores @ 1001ea1a4..1001ea1e0]:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | `0x11 0xFF 0x82 0xC1` | — |
| 4 | 1 | `0x01` (pair) | — |
| 5 | 1 | `0x00` | — |
| 6 | 6 | BLE address; the text `"AA:BB:CC:DD:EE:FF"` is split on `:` and stored reversed (byte 6 = FF … byte 11 = AA) | little-endian |
| 12 | 1 | authentication method (devio bitmask, see `notes/13`) | — |
| 13 | 1 | entropy length: 20 for PASSKEY, 10 for TWO_BUTTONS, 0 otherwise | — |
| 14 | 6 | `0x00` | — |

### 0xC1 — ble_pro_cancel_pairing(dev)
`[0x11, 0xFF, 0x82, 0xC1, 0x02, 0 × 15]`.

### 0xC1 — ble_pro_unpair(dev, index)
`[0x11, 0xFF, 0x82, 0xC1, 0x03, index, 0 × 14]`; `index` is the 1-based device index
(same value as for `unpair`). [asm]

---

## DFU / session

### 0xF0 — enter_dfu(dev, index, c1, c2, c3)
`[0x10, index, 0x80, 0xF0, c1, c2, c3]` — byte 1 is the method's `int` argument (not 0xFF),
bytes 4–6 are the three `char` arguments. [asm @ 1001eaa6c..1001eaa88]
The three chars are a magic value supplied by the DFU layer; their values are not set in this
method [?].

### 0xF5 — read_dfu_control(dev)
GetLongRegister `[0x10, 0xFF, 0x83, 0xF5, 0, 0, 0]`. Response (continuation @ 100207e3c,
≥ 8 bytes) → `IIReceiver::DfuControlInfo` [asm]:

| Offset | Size | Field |
|---|---|---|
| 4 | bit 0 | enabled flag (`+0`) |
| 6 | 1 | `+4` [?] |
| 7 | 1 | `+8` [?] |

A 0x56 notification from the receiver fires `DfuControlTimeout` (see `notes/13`).

### 0xF5 — set_dfu_control(dev, enable, data)
`[0x11, 0xFF, 0x82, 0xF5, enable, 0, 0, 0, data[0], data[1], data[2], 0 …]` — up to 3 bytes of
`data` at offsets 8–10.

### 0xF7 — start_session(dev, payload, &out) / 0xF8 — set_passwd0(dev, payload, &out)
`[0x11, 0xFF, 0x82, 0xF7|0xF8, payload (≤16 bytes, zero-padded)]`. The response must have
`resp[3]` equal to the register; `out ← resp[4]`.

---

## MDF and information registers

### 0xF9 — mdf_get_info(dev, &b0, &b1, &b2)
GetRegister `[0x10, 0xFF, 0x81, 0xF9, 0, 0, 0]`; `b0..b2 ← resp[4..6]` (check on byte 3).

### 0xF9 / 0xFA — mdf_disable_features(dev, mask) / mdf_enable_features(dev, mask)
SetRegister `[0x10, 0xFF, 0x80, 0xF9|0xFA, mask, 0, 0]`.

### 0xFB — read_unique_identifier_async(dev)
GetLongRegister `[0x10, 0xFF, 0x83, 0xFB, 0, 0, 0]`. Result (continuation @ 100208e6c):
the bytes from `resp[4]` up to (not including) the first `0x00`, or to the end. [asm]

### 0xF4 — read_receiver_firmware_info_async(dev, entity)
GetLongRegister `[0x10, 0xFF, 0x83, 0xF4, entity, 0, 0]`. Response (continuation
@ 10020a6c4, padded to 20 bytes) → `ReceiverFirmwareInfo` [asm]:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 4 | 1 | `+0x150` — entity echo [?] | — |
| 5 | 1 | `+0x154` — major [?] | — |
| 6 | 1 | `+0x158` — minor [?] | — |
| 7 | 2 | `+0x15c` — build [?] | big-endian |
| 9 | 5 | `+0x160` — 5 raw bytes (vector) | as is |

(The offsets `+0x150…` are inside the future state; the field names are not present in the
code, only the positions.)

### 0xFC — read_software_extra_information
Both overloads send `[0x10, 0xFF, 0x83, 0xFC, 0, 0, 0]` and require a ≥ 20-byte answer with
`resp[3] == 0xFC`. `parse_software_extra_information(resp, parse_entries)` @ 1001f00f4 [asm]:

- raw vector = `resp[4..end]`;
- if `parse_entries`: walk from `resp[4]`; each entry is a tag byte `t` followed by a
  big-endian value whose size depends on the tag: `t < 0x80` → 1 byte, `0x80..0xBF` → 2 bytes,
  `0xC0..0xDF` → 3 bytes, `≥ 0xE0` → 4 bytes. A tag `0x00` ends the list. Entries are
  `pair<tag, value>`; the async overload stores them as
  `pair<uchar, DFU_FIRMWARE_ENTITY_UPDATE_STATUS>` (DFU update history).
- if an entry's value runs past the end of the packet, `optional<uchar>` (struct `+0x30`)
  is set to that tag (`0x100 | tag`) so the caller can continue.

The 16-bit "match key" in the `(…, bool)` overload `(param << 8) | req[3]` is internal and does
not change the packet.

---

## Still open

- `PairingInfo+4` (Unifying `resp[9]`, 0x1894 response byte 4): no consumer found.
- Bolt pairing info bytes 6–13: PID / unit id naming is by analogy with the discovery
  notification (see `notes/13`), not confirmed by a consumer.
- `DfuControlInfo` fields `+4` / `+8`, `ReceiverFirmwareInfo` field names, `enter_dfu` magic bytes.
- `get_activity`: per-slot meaning of the 6 bytes.
