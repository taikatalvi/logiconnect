# HID++ 1.0 — register protocol (`devio::HPP10Command`)

Commands are issued by `UnifyingBus`/`UnifyingDevice`.

Marker status: read from the code — no marker; inferred/not verified — **[?]**.

## Report format

Unlike HID++ 2.0 features (where offsets are counted from byte 4), `HPP10Command` assembles
a **raw register report**, so below all offsets are counted **from byte 0 of the packet**.

```
byte 0 report ID 0x10 — short (7-byte buffer), 0x11 — long (20-byte buffer = 0x14)
byte 1 device index 0xFF by default; UnifyingDevice::write overwrites with (slot+1)
byte 2 sub-id 0x80 SetRegister, 0x81 GetRegister, 0x83 GetLongRegister
byte 3 register address
byte 4+ register value (for short — bytes 4–6, for long — bytes 4–19)
```

- The report ID is not written directly in the code for "canonical" commands (see below), but it unambiguously
 follows from the size of the `operator_new` buffer: 7 → `0x10`, `0x14` → `0x11`.
- The device index in the buffer plays no role here — it is overwritten by the bus (`+0x1c0 + 1`),
 see `notes/01-transport.md`.
- The response is checked by byte 3 (`*(char*)(resp+3) == *(char*)(req+3)`), that is, by the
 (function/sub-id) pair — this is seen in `start_session`, `mdf_*`, `read_software_extra_information`.

### Header constants `DAT_*` (not resolved in the code)

Most methods write the first 4 bytes as a single word: `*buf = (int)DAT_1029XXXXX`.
The actual bytes (and hence the exact sub-id and register address) lie in the data section of the binary
and **are not visible in the pseudo-code [?]**. The report ID (byte 0) is reliably inferred from the buffer size.
The symbol → method(s) correspondence table — a guide for subsequent analysis:

The `DAT_*` headers are resolved by reading the `__DATA` section of the binary (`tools/readvm.py`). Each one — 4 bytes `[report_id, device_index=0xFF, sub_id, register]`. Sub-id: `0x80`=SetRegister (short), `0x81`=GetRegister (short), `0x82`=SetLongRegister (long, report 0x11), `0x83`=GetLongRegister (long).

| Symbol | report_id | sub_id | register | Methods |
|---|---|---|---|---|
| `DAT_10293ffd8` | 0x10 | 0x80 SetReg | 0x02 | set_receiver_connection_state |
| `DAT_10293ffe0` | 0x10 | 0x81 GetReg | 0x02 | read_receiver_connection_state |
| `DAT_10293ffe8` | 0x10 | 0x83 GetLong | 0xB5 | read_receiver_paired_device_name, read_pairing_info, ble_pro_read_pairing_info |
| `DAT_10293fff0` | 0x10 | 0x81 GetReg | 0x03 | set_config_pending (RMW: reads, then writes sub-id 0x80) |
| `DAT_10293fff8` | 0x10 | 0x80 SetReg | 0xB2 | open_lock, open_lock_LS2, close_lock, unpair |
| `DAT_102940000` | 0x10 | 0x83 GetLong | 0xB3 | get_activity |
| `DAT_102940008` | 0x10 | 0x81 GetReg | 0xC0 | ble_pro_read_discovery_status |
| `DAT_102940010` | 0x10 | 0x80 SetReg | 0xC0 | ble_pro_perform_discovery |
| `DAT_102940018` | 0x11 | 0x82 SetLong | 0xC1 | ble_pro_cancel_pairing, ble_pro_unpair, ble_pro_pair |
| `DAT_102940020` | 0x10 | 0x83 GetLong | 0xF5 | read_dfu_control |
| `DAT_102940028` | 0x11 | 0x82 SetLong | 0xF5 | set_dfu_control |
| `DAT_102940030` | 0x11 | 0x82 SetLong | 0xF7 | start_session |
| `DAT_102940038` | 0x11 | 0x82 SetLong | 0xF8 | set_passwd0 |
| `DAT_102940040` | 0x10 | 0x81 GetReg | 0xF9 | mdf_get_info |
| `DAT_102940048` | 0x10 | 0x80 SetReg | 0xF9 | mdf_disable_features |
| `DAT_102940050` | 0x10 | 0x80 SetReg | 0xFA | mdf_enable_features |
| `DAT_102940058` | 0x10 | 0x83 GetLong | 0xFB | read_unique_identifier_async |
| `DAT_102940060` | 0x10 | 0x83 GetLong | 0xF4 | read_receiver_firmware_info_async |
| `DAT_102940068` | 0x10 | 0x83 GetLong | 0xFC | read_software_extra_information (both overloads) |

Within a shared symbol, the methods differ only by the value in byte 4 (action/index),
that is, they share one register.

Below, for `DAT` methods the header is written as: byte 0 — from the buffer size, bytes 1–3 — **[?]**
(in the constant).

---

## short_register_bit_operation / short_register_bit_operation_async

The only method where the header is read in full. The synchronous wrapper
(`short_register_bit_operation`) simply calls the async version and waits for the result.

`short_register_bit_operation_async(dev, reg, set0, set1, set2, clr0, clr1, clr2)` —
read-modify-write over a short register. Trace string:
`short_register_bit_operation_async(%02x: set %02x %02x %02x clear %02x %02x %02x )`.

Step 1 — reads the register (GetRegister), 7-byte request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0x10` report ID | — |
| 1 | 1 | device index = `0xFF` | — |
| 2 | 1 | sub-id = `0x81` (GetRegister) | — |
| 3 | 1 | register address = `reg` (param_2) | — |
| 4 | 3 | `0x00` | — |

(`*buf = 0xff10` places bytes 0–1; `buf+2 = 0x81`; `buf+3 = reg`.)

Step 2 — from the read value, a SetRegister (`0x80`) is built: the read bytes are
OR'd with the mask `set0..set2` and AND-NOT'd with the mask `clr0..clr2`, then written back.
The exact assembly of the second packet — in the async continuation (lambda), not traced [?].

---

## Receiver / connection registers

### set_receiver_connection_state(dev, bool)
Short SetRegister. Header — `DAT_10293ffd8` [?]. Request (7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0x10` (from the buffer size) | — |
| 1 | 3 | header from `DAT_10293ffd8` [?] (index, sub-id, register) | — |
| 4 | 1 | value = `0x02` if bool=true, otherwise `0x00` | — |
| 5 | 2 | `0x00` | — |

### read_receiver_connection_state(dev)
Short GetRegister, header `DAT_10293ffe0` [?]. Request (7 bytes): bytes 0–3 — header,
bytes 4–6 = 0. The response is parsed in the async continuation (lambda) — not traced [?].

### read_receiver_paired_device_name(dev, index)
Header `DAT_10293ffe8` [?] (the same symbol as `read_pairing_info`). Request (7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0x10` | — |
| 1 | 3 | header from `DAT_10293ffe8` [?] | — |
| 4 | 1 | `0x00` | — |
| 5 | 1 | device index (param_4) | — |
| 6 | 1 | `0x00` | — |

Note: the index here is placed in byte **5**, whereas in `read_pairing_info` the value
is written in byte 4 (see below) — a discrepancy with the same register, not explained [?].
The response is multi-packet (name assembly), assembled in the continuation — not traced [?].

### read_pairing_info(dev, index)
Header `DAT_10293ffe8` [?]. Request (7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0x10` | — |
| 1 | 3 | header from `DAT_10293ffe8` [?] | — |
| 4 | 1 | `index + 0x20` (param_3 + 0x20) | — |
| 5 | 2 | `0x00` | — |

The response is long (`0x11`); parsing — in the continuation, not traced [?].

### set_config_pending(dev, bitN)
Read-modify-write over a short register, header `DAT_10293fff0` [?].
1. GetRegister (header as is), reads the response.
2. If the response length > 6: edits the same buffer — **byte 2 ← `0x80`** (switching
 the sub-id to SetRegister, directly in the code), and copies the value from the response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 4 | 1 | `resp[4] \| (1 << (bitN & 0x1f))` — sets bit number `bitN` | — |
| 5 | 1 | `resp[5]` | — |
| 6 | 1 | `resp[6]` | — |

3. Sends SetRegister. Confirms that byte 2 = sub-id, byte 3 = register.

### get_activity(dev)
Short GetRegister, header `DAT_102940000` [?]. Request (7 bytes): bytes 4–6 = 0.
Response (needs ≥ 10 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 4 | 4 | activity data (`undefined4`) | little-endian [?] |
| 8 | 2 | activity data (`undefined2`) | little-endian [?] |

(The output structure — 6 bytes: `[4..7]` then `[8..9]`.)

### unpair(dev, slot)
Header `DAT_10293fff8` [?] — shared with open/close_lock (the register "device
connection/disconnection", string `HPP_DEVICE_CONNECTION_AND_DISCONNECTION`). Request (7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0x10` | — |
| 1 | 3 | header `DAT_10293fff8` [?] | — |
| 4 | 1 | action = `0x03` (unpair) | — |
| 5 | 1 | device slot (param_2) | — |
| 6 | 1 | `0x00` | — |

### open_lock(dev) / open_lock_LS2(dev) / close_lock(dev)
The same register `DAT_10293fff8` [?]. Short SetRegister. Differ only in byte 4:

| Method | Byte 4 (action) |
|---|---|
| open_lock | `0x01` |
| close_lock | `0x02` |
| open_lock_LS2 | `0x07` |

Request (7 bytes): byte 4 — the value from the table, bytes 5–6 = 0.

---

## BLE Pro

### ble_pro_read_discovery_status(dev, &out)
Short GetRegister, header `DAT_102940008` [?]. Request (7 bytes), bytes 4–6 = 0.
Response: byte 4 → status (`out`).

### ble_pro_perform_discovery(dev, a, b)
Short SetRegister, header `DAT_102940010` [?]. Request (7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 4 | 1 | param_2 (a) | — |
| 5 | 1 | param_3 (b) | — |
| 6 | 1 | `0x00` | — |

### ble_pro_cancel_pairing(dev)
Long (20 bytes) SetRegister, header `DAT_102940018` [?] (shared for the three ble_pro).
Byte 4 = `0x02` (action), bytes 5–19 = 0.

### ble_pro_unpair(dev, index)
Long (20 bytes), `DAT_102940018` [?]. Byte 4 = `0x03`, byte 5 = index (param_2),
the rest zeros.

### ble_pro_pair(dev, info, param_3, param_4)
Long (20 bytes) SetRegister, `DAT_102940018` [?]. Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | header `DAT_102940018` [?] | — |
| 4 | 1 | action = `0x01` (pair) | — |
| 5 | 1 | `0x00` | — |
| 6 | 6 | BLE address, bytes in reverse order: `addr[5],addr[4],addr[3],addr[2],addr[1],addr[0]` (6→11) | big-endian relative to the array |
| 12 | 1 | param_3 (address type? [?]) | — |
| 13 | 1 | param_4 | — |
| 14 | 6 | `0x00` | — |

(`info` — a BLE device structure; the 6-byte address is read from `puVar7[0..5]` and placed
reversed.)

### ble_pro_read_pairing_info(dev, index)
Header `DAT_10293ffe8` [?] (the same register as read_pairing_info). Short GetLong.
Request (7 bytes): byte 4 = `index + 0x51` (param_3 + 0x51), bytes 5–6 = 0.
Response — in the continuation, not traced [?].

---

## DFU / session (analysis of the wire layout only)

### enter_dfu(dev, p2, p3, p4, p5)
**The only DFU method with a fully readable header** (written byte by byte, not from `DAT`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0x10` report ID | — |
| 1 | 1 | device index = `0x00` (bzero; overwritten by the bus) | — |
| 2 | 1 | sub-id = `0x80` (SetRegister) | — |
| 3 | 1 | register address = `0xF0` | — |
| 4 | 3 | `0x00` | — |

(`*buf = 0x10`; `*(u16*)(buf+2) = 0xf080` → byte 2 = `0x80`, byte 3 = `0xF0`.)
The parameters p2..p5 do not reach the buffer in this fragment; a possible write of the value —
in the unprocessed part [?].

### read_dfu_control(dev)
Short GetRegister, header `DAT_102940020` [?]. Request (7 bytes), bytes 4–6 = 0.
Default value in the absence of a response: `0x1e` (in field `+0x14c`) [?]. Parsing of the response —
in the continuation, not traced [?].

### set_dfu_control(dev, enable, &data)
Long (20 bytes = 0x14) SetRegister, header `DAT_102940028` [?]. Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | header `DAT_102940028` [?] | — |
| 4 | 1 | enable (param_3) | — |
| 5 | 3 | `0x00` | — |
| 8 | 1 | data[0] | — |
| 9 | 1 | data[1] (if length > 1) | — |
| 10 | 1 | data[2] (if length > 2) | — |

(data — a vector; up to 3 "magic" bytes are copied into offsets 8–10.)

### start_session(dev, payload, &out)
Long (20 bytes) SetRegister, header `DAT_102940030` [?]. Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | header `DAT_102940030` [?] | — |
| 4 | 16 | payload (vector, up to 0x10 bytes; the tail is padded with zeros) | — |

Response: byte 3 is checked; `out ← resp[4]`.

### set_passwd0(dev, payload, &out)
Identical to `start_session` in layout, header `DAT_102940038` [?]:
payload (up to 16 bytes) in offsets 4–19, response `out ← resp[4]`, check by byte 3.

---

## MDF (multi-device features) and reading of information

### mdf_get_info(dev, &b0, &b1, &b2)
Short GetRegister, header `DAT_102940040` [?]. Request (7 bytes), bytes 4–6 = 0.
Response (check by byte 3):

| Offset | Size | Field |
|---|---|---|
| 4 | 1 | b0 |
| 5 | 1 | b1 |
| 6 | 1 | b2 |

### mdf_disable_features(dev, mask) / mdf_enable_features(dev, mask)
Short SetRegister, headers `DAT_102940048` / `DAT_102940050` [?]. Request (7 bytes):
byte 4 = mask (param_2), bytes 5–6 = 0. Differ only in register (different `DAT`).

### read_unique_identifier_async(dev)
Short GetRegister, header `DAT_102940058` [?]. Request (7 bytes), bytes 4–6 = 0.
Parsing of the response — in the continuation, not traced [?].

### read_receiver_firmware_info_async(dev, entity)
Short GetRegister, header `DAT_102940060` [?]. Request (7 bytes):
byte 4 = entity (param_3), bytes 5–6 = 0. Parsing of the response — in the continuation [?].

### read_software_extra_information (two overloads)
Both use header `DAT_102940068` [?], short (7 bytes), bytes 4–6 = 0.
- Overload `@1001ef39c (…, int)`: builds a 16-bit match key `(param_3<<8) | req[3]`
 (byte 3 of the request) — service, does not affect the packet layout.
- Overload `@1001efdd8 (…, &vec1, &vec2, &u16)`: checks byte 3 and parses the response into two
 strings/vectors (vec1, vec2) and a 16-bit value (u16). The exact offsets of the response fields — in
 the unprocessed part [?].

---

## Not analyzed

- **The exact bytes of all `DAT_1029xxxxx`** — that is, the real sub-ids and register addresses for
 all methods except `enter_dfu` and `short_register_bit_operation_async` (otool/reading of the
 binary is out of scope for the task — "text files only"). Structurally: byte 0 — report ID
 (from the buffer size), byte 1 — device index, byte 2 — sub-id, byte 3 — register.
- **Parsing of responses in async continuations (lambdas)**: read_receiver_connection_state,
 read_pairing_info, ble_pro_read_pairing_info, read_dfu_control, read_unique_identifier_async,
 read_receiver_firmware_info_async, read_receiver_paired_device_name (name assembly), and the second
 step (SetRegister) in short_register_bit_operation_async.
- **enter_dfu**: the fate of parameters p2..p5 (they are not written to the buffer in the read fragment).
- **read_receiver_paired_device_name vs read_pairing_info**: index in byte 5 versus byte 4
 with the same register `DAT_10293ffe8`.
- **ble_pro_pair**: the meaning of param_3 (presumably the BLE address type) and param_4.
- **read_software_extra_information** (overload @1001efdd8): the exact offsets of the response fields.
