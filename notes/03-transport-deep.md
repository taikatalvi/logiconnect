# devio transport — in depth (Logi Options+ 2.9.1013853, agent, arm64)

Continuation of `01-transport.md`. Source — the agent's code plus targeted
reading of the agent's machine code to recover
constants that were not preserved in the code. Addresses — virtual addresses of the arm64 slice.

Marker status: **[code]** — read from the code, **[asm]** — recovered from
machine code, **[strings]** — from log strings, **[?]** — inferred/not proven.

---

## 1. Enumerations `FeatureProtocol`, `TransportProtocol`, `DeviceInterface` [asm]

Three separate enums have name functions, each of which indexes a table
of pointers to C strings. The values were recovered from these tables.

### `FeatureProtocol` — `devio::feature_protocol_name` @ 1001db0e0

Code: `w = *val; if ((w-1) u<= 4) return table[w-1]; else return "Unknown Feature Protocol"`.
That is, valid values 1..5.

| Value | String name | Explanation |
|---|---|---|
| 1 | `Combined` | combined/mixed mode [?] |
| 2 | `HID++ 1.0` | register protocol of the receiver (`HPP10Command`) |
| 3 | `HID++ 2.0` | feature protocol, report id 0x10/0x11 |
| 4 | `Centurion++` | Centurion protocol |
| 5 | `VLP` | Very Long Packet, report id 0x13 |
| 0 or >5 | `Unknown Feature Protocol` | |

Stored in `Feature+0xa4` (constructor `Feature::Feature` @ 1001db27c: `str w5,[x19,#0xa4]`).
Consistent with `01-transport.md`: `build_ping_request`/`createFeatureCommand` for protocol 5
yield report id 0x13 (VLP), for 3 — 0x10 (HID++ 2.0). Verified in `build_ping_request`
@ 1001cea60: `bVar5 = param_4 != 5` → length 0xc and report 0x13 for VLP, otherwise 7 and 0x10;
a separate branch `if (local_68 == 3)` places the control byte at offset 6.

### `TransportProtocol` — `devio::transport_protocol_name` @ 1001db16c

Code: `w = *val; if (w u<= 2) return table[w]; else return "Unknown Transport Protocol"`.
Direct indexing (without subtracting 1).

| Value | String name | Proof |
|---|---|---|
| 0 | `Unknown` | |
| 1 | `HID++` | `BleppDevice::transport_protocol` @ 1002354b0 returns 1 |
| 2 | `Centurion` | `Centurion0003SubdevicePlain::transport_protocol` @ 100096e3c returns 2 |
| >2 | `Unknown Transport Protocol` | |

This is the device's transport protocol (HID++ versus Centurion), not to be confused with
the `FeatureProtocol` of a specific feature.

### `DeviceInterface` — `devio::device_interface_name` @ 1001db1f0

Code: `w = *val; if ((w-1) u<= 2) return table[w-1]; else return "Unknown"`.
Valid values 1..3.

| Value | String name | Explanation |
|---|---|---|
| 1 | `NotVLP` | interface without VLP support |
| 2 | `NormalVLP` | normal VLP |
| 3 | `ExtendedVLP` | extended VLP |
| 0 or >3 | `Unknown` | |

That is, `DeviceInterface` classifies not the "bus kind" (USB/BT), but the interface's
capability for VLP. Used as the key of a `std::map` in `Device::feature_payload_per_packet` and
`BleppDevice::output_payload_sizes` @ 100235380 (`map<DeviceInterface, unsigned int>`),
and also in `MacOSDevice::set_report_id_type_payload` (xTrace "report id 0x%02x has
interface %s payload size %d").

**Correction to `01-transport.md`:** the names of `FeatureProtocol` are now known (there it was [?]):
protocol 3 in the ping table = HID++ 2.0, protocol 5 = VLP.

---

## 2. `Device::probe_protocol` @ 1000db2fc [code + disasm]

Signature: `future<void> probe_protocol(FeatureProtocol)` (argument — `local_204`).
Logs "enter, protocol %s". The entire branch selection is by the argument value.

### Overall structure

```
if (protocol != 5) { // non-VLP
 if (device+0x550 == 0) create the root feature Feature0000 on this protocol
 cast → IFeature0000Root (otherwise exception "cannot cast root feature")
 if (protocol != 3) { // Combined(1), HID++1.0(2), Centurion++(4)
 set root feature protocol to %s
 FeatureMap::set_feature_at_index(0, 0, root, protocol)
 FeatureMap::add_probed_protocol(protocol)
 "exit, probe complete" // done immediately, without an exchange with the device
 } else { // protocol == 3 (HID++ 2.0)
 "performing TargetSw probe"
 root->vtable+0x18 // Feature0000Root::TargetSw, function 1
.then(process_TargetSw_results)
 }
} else { // protocol == 5 (VLP)
 Feature::create_feature(0x102, 0, …, 5) // Feature0102Root — VLP root
 cast → IFeature0102Root (otherwise exception)
 "performing ProtocolCapabilities probe"
 root->vtable+0x18 // IFeature0102Root::ProtocolCapabilities
.then(process_VLP_ProtocolCapabilities)
}
```

Key observations:

- **The root feature depends on the protocol.** For HID++ (1/2/3) feature id `0x0000`
 is created (`Feature0000Root`); for VLP (5) — feature id `0x0102` (`Feature0102Root`,
 strings `create_feature(0x102,…)` @ Device.c:26143). For Centurion (4) the branch is the same
 as for 1/2, that is, root 0x0000 on protocol 4 is registered without a request [?].
- **An exchange with the device happens only for protocols 3 and 5.** For 1, 2, 4 the function
 registers the root feature on the given protocol and immediately completes the future
 (promise::set_value). No round-trip is performed.

### Step "TargetSw probe" (protocol == 3) [asm]

Continuation `process_TargetSw_results` — lambda
`probe_protocol::$_1`, actual body @ 10015edb8
(`…TargetSwResponse…probe_protocol…$_1…clEv`). Analyzed from the disasm:

1. Wait for `future<IFeature0000Root::TargetSwResponse>`, take the result
 (`future_shared_state::get`). The TargetSw response carries two bytes: `protocol` and `targetsw`
 (strings `Feature0000Root::TargetSw -> protocol = %d, targetsw = %d`).
2. Log `feature_protocol_name` (string `process_TargetSw_results, HPP1…` — this is the name
 of the step for tracing, not the selection logic).
3. `w4 = *(x20+0x18)` — **the protocol from the lambda capture**, not from the response. The capture was filled
 with the value `local_204` (= 3) when the continuation was created. That is, the registered
 `FeatureProtocol` equals the input one (HID++ 2.0), while the TargetSw response **does not override**
 the protocol in this build [asm].
4. `FeatureMap::set_feature_at_index(index=0, featureId=0, root, protocol=3)` @ 1001e411c.
5. `FeatureMap::add_probed_protocol(3)` @ 1001e22a8.
6. `promise<void>::set_value` — probe complete.

Conclusion: TargetSw serves as a check that the device really responds over HID++ 2.0
(function 1 of the root feature), and reads the `targetsw` field (the identifier of the target software/mode);
the choice of `FeatureProtocol` itself remains equal to the requested one. The `protocol`/`targetsw` values
from the response are logged and stored by the response handler; exactly how `targetsw` influences
further operation is **not analyzed [?]**.

### Step "ProtocolCapabilities probe" (protocol == 5)

For VLP, instead of TargetSw, `IFeature0102Root::ProtocolCapabilities` is called
(vtable+0x18 of Feature0102Root), the result — `ProtocolCapabilitiesResponse`, continuation
`process_VLP_ProtocolCapabilities`. The details of parsing the response were not read [?], but by symmetry
with the HID++ branch, registration of root 0x0102 on protocol 5 and `add_probed_protocol(5)` is expected.

Also, the function has a guard `if (device+0x550 == 0)` — the root feature is created only if
it does not yet exist.

---

## 3. Centurion: packet framing [code + disasm]

Centurion — a separate transport (TransportProtocol = 2). Above the hardware device
sit two layers: `CenturionTransport` (rewrites a "hidpp-like" buffer into the wire format)
and `CenturionPacketLayer` (slicing into packets with a sequence). Below —
`write` from top to bottom.

### `CenturionTransport::write(vector<Byte>, bool, DeviceInterface)` @ 1000a2774

The constructor `CenturionTransport(shared_ptr<IHardwareDevice>, vector<Byte> prefix, bool flag)`
@ 1000a11d4 stores: the underlying device in `this+0x318`; the prefix vector in
`this+0x350..0x360`; `flag` in `this+0x368`.

Transformation of the input buffer `buf` (a command in HID++-like layout):

1. Log "original [W] was: %s".
2. **Remove `buf[1]`** (the device index): `memmove(buf+1, buf+2, size-2)` → `[b0, b2, b3, …]`.
3. `if (bus_type == 5)` **remove `buf[0]`** (the report id): `memmove(buf, buf+1, size-1)`.
 `bus_type` — the virtual `AdapterDevice::bus_type` @ 100092020 (vtable+0x70),
 proxies to the underlying device `this+0x318`. This is the "skip_report_id": the report id
 is dropped when the bus has type 5 [asm]. (For BLE `bus_type==3`, see §4;
 bus 5 is Accessory, see `08-transport-enums.md`.)
4. `if (this+0x368 != 0)` insert one byte at position `buf+1`: a **length byte** equal to
 `(size - 1) & 0xFF`, i.e. the number of bytes that follow it [asm] (see
 [09-transport-tail.md](09-transport-tail.md) §2.3).
5. Insert the stored **prefix** (`this+0x350..0x358`) at position `buf+1`.
6. Log "converted [W] to: %s" and pass the result to the `write` of the underlying device
 (`this+0x318`, vtable+0x30).

So the Centurion transport throws out the hidpp header (the device index, and the report id on bus 5)
and sets a device-specific prefix (+ optionally a control byte).

### `CenturionPacketLayer::write` @ 10009c60c and `onRead` @ 10009e48c

The constructor `CenturionPacketLayer(shared_ptr<IHardwareDevice>, uint a, uint b)` @ 10009b8e8:
`this+0x3b0 = a`, `this+0x3b4 = b`. Correction (see [09-transport-tail.md](09-transport-tail.md) §2.2):
`b` (0x3b4) is the **header length copied into every packet** (always 2: report id + device index,
passed as a constant by `DeviceManager::applyDeviceAdapters`), and `a` (0x3b0) is the configured
**packet size**; the data chunk per packet is `a - 1` (one byte is the control byte) [asm].

**write** (slicing into packets):
- If `size(buf) < this+0x3b4` → exception "data too short".
- Every packet is `buf[0:2] + ctrl + next (a-1) bytes of buf[2:]`, with
 `ctrl = (seq << 1) | more`, `seq` counting from 0 modulo 128. `more` = 1 on every packet
 except the last one, where it is 0 [asm]; each packet is a separate write, chained after the
 previous one. Full algorithm: [09-transport-tail.md](09-transport-tail.md) §2.3.

**onRead** (assembly of the response) — here the packet layout is seen exactly:

```
offset size field
0 0x3b4 (=2) header (report id 0x12, device index 0xFF after CenturionTransport::onRead)
0x3b4 1 control byte ctrl
0x3b4+1 … data chunk
```

- Packet shorter than `0x3b4 + 1` → reset the accumulator and pass the packet up unchanged.
- `ctrl = buf[0x3b4]`; `seq = ctrl >> 1`, `more = ctrl & 1`
 (string "sequence is %d, more is %d").
- `if (ctrl < 2)` (seq==0, first packet): reset the expected number (`this+0x368=0`),
 copy the 2-byte header `[0.. 0x3b4)` into the accumulator `this+0x350`.
- `if (this+0x368 != seq)` → "ignoring packet with wrong sequence number, expecting %d",
 the packet is discarded.
- Otherwise append to the accumulator the tail of the packet `[0x3b4+1.. end)`
 (string "response size now %zu"); `this+0x368 = (seq+1) & 0x7f`.
- When assembly is complete — "final response size %zu", the accumulated buffer
 (`this+0x350..0x358`) is delivered upward, "converted [R] to: %s".

### Difference from HID++

HID++ 2.0 frames the command with a 4-byte header with report id 0x10/0x11/0x13, device
index, feature index and `(function<<4)|swid` (see `01-transport.md`). Centurion does not
use this header: `CenturionTransport` strips the device index (and the report id on
a bus of type 5) and sets a device-specific prefix (plus an optional length byte), while `CenturionPacketLayer`
cuts the payload into chunks of `packet_size - 1` bytes, repeating the 2-byte header and adding a
control byte `(seq<<1)|more` after it. Multi-packet in HID++ VLP is expressed by bits
in report id 0x13 (`next_command_packet`), in Centurion — by a separate sequence byte.

---

## 4. BLE directly: `BleppBus` / `BleppDevice` [code + disasm]

A BLE device works on top of CoreBluetooth (`CBPeripheral`, `CBCharacteristic`, `NSData`).
`BleppDevice::transport_protocol` @ 1002354b0 returns **1** (= HID++), `bus_type`
@ 100235370 returns **3** (= BLE, see `08-transport-enums.md`; BusType 4 "BLEpp" is only produced by
`PairingDevice` for cached "blepp" entries, see `09-transport-tail.md` §3). That is, over BLE the same HID++ runs,
but the report id is not transmitted in the GATT packet itself — it is implied by the characteristic.

### Write — `BleppDevice::write(vector<Byte>, bool, DeviceInterface)` @ 10023433c

- If `this+0x2d0 == 0` (not connected) → error `NotConnected` (code 5).
- `if (size < 3)` → "skipping short report", silent success (nothing is written).
- Otherwise **strip the first 2 bytes**: `memmove(buf, buf+2, size-2)` — the report id
 (byte 0) and the device index (byte 1) are removed. Log "writing last %zu bytes of report".
- The remainder is written via `dispatch_async` into the peer's GATT characteristic
 (block `BleppDevice::write_block_invoke`).

### Read — `BleppBus::on_report` @ 10021335c → `BleppDevice::on_blepp_report` @ 100233a24

- `on_report(shared_ptr<CBPeripheral>, shared_ptr<NSData>)`: `bytes`/`length` are taken from
 `NSData`, the needed `BleppDevice` is found in the tree by the peer (pointer key), and
 `on_blepp_report(bytes, length)` is called.
- `on_blepp_report(uchar*, int len)`:
 - `len < 1` → "invalid length", exit; `len > 0x12` (18) → "blepp report too long", exit.
 That is, the payload of a BLE report is ≤ 18 bytes.
 - **Reconstructs the HID++ frame**: a buffer of `len+2` bytes is formed, at the beginning is placed
 `0x11 0xFF` (`local_60 = 0xff11`, little-endian → byte0=0x11, byte1=0xFF), then
 the original `len` bytes. Thereby the response gets report id **0x11** (long HID++) and
 device index **0xFF**. The short report id 0x10 is not used on BLE [asm].
 - The ready vector is handed upward (`Producer<IIHardwareDevice::Read>`), in parallel it is
 recorded by an echo as Write traffic.

Symmetry: `write` strips the 2 leading bytes, `on_blepp_report` reconstructs the same ones (`11 FF`).
Subscription to characteristic notifications — `BleppDevice::set_notify`
@ 100233f70 (`dispatch_async` with block `set_notify_block_invoke`), thanks to which
reports arrive.

### Determining pairedness

- `BleppBus::is_paired_device_with_name(NSString*)` @ 100218db4: enumerates
 `[IOBluetoothDevice pairedDevices]` and compares the `name` of each paired device with
 the sought one. Returns true if found (log "bluetooth device: %s is paired"), otherwise false
 ("no paired device named %s"). That is, a device is considered its own by a name match in the
 system list of paired BT devices.
- There is a cache of paired BLE devices on disk: "loaded %zu paired BLE devices from persistent
 storage", "wrote paired cache to file %s".
- `BleppBus::detect_unpairings` / `detect_unpairings_after_delay` @ 10021b4b8 / 10021ab84:
 periodic check of drop-offs; a CoreBluetooth peer without a name is treated as
 unpaired — "uuid %s has no named peripheral devices, must be unpaired". Timings (100 ms
 delay, triggers) and cache reconciliation are decoded in
 [09-transport-tail.md](09-transport-tail.md) §4.

---

## Not analyzed

Resolved in [08-transport-enums.md](08-transport-enums.md): the `targetsw` byte (only logged,
no effect), the `process_VLP_ProtocolCapabilities` branch, and the full `bus_type` enum
(type 5 = Accessory).

Resolved in [09-transport-tail.md](09-transport-tail.md): the length byte in
`CenturionTransport::write` (step 4), the field `this+0x3b0` (packet size), the "more" bit
(0 on the last packet), and `detect_unpairings` (timings, cache reconciliation).

- Upper-layer source of the `CenturionDevice` config entries (PIDs, prefixes, packet sizes) [?].
