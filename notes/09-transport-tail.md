# 09 — Transport tail: VLP reassembly, Centurion framing, BusType 4, BleppBus unpairing

Markers: [code] read from the agent's code, [asm] read from machine code, [?] not verified. Names in quotes are the agent's own log strings.

Closes the open items of 01-transport.md, 03-transport-deep.md and 08-transport-enums.md:
`set_vlp_response`, chunk size/count of `next_command_packet`, the Centurion control byte,
`CenturionPacketLayer+0x3b0`, the "more" bit, BusType 4, `detect_unpairings`.

---

## 1. VLP (report 0x13 / 0x14) — send and reassembly [code]

Sources: `DeviceRequest::set_device_interface` @ 1001cf03c, `next_command_packet` @ 1001ced28,
`ready_to_send_more` @ 1001cef34, `more_to_send` @ 1001ceff8, `response_complete` @ 1001cf01c,
`set_response_packet` @ 1001c9f38, `set_vlp_response` @ 1001ca018, `matches_response` @ 1001c9a94
and `Device::wt_process_request_once` @ 1000c8234, `Device::onReadHandler` @ 1000d2ff8.

### 1.1 DeviceRequest fields

| Offset | Meaning | Set by |
|---|---|---|
| +0x30..0x38 | command bytes `[rid, dev, feat, fn|swid, params...]` | ctor |
| +0x80..0x88 | response (reassembled) | `set_vlp_response` / `set_response_packet` |
| +0x12c (300) | request options; bit 3 = VLP request | ctor `param_6` |
| +0x134 | total packet count | `set_device_interface` |
| +0x138 | chunk size (bytes of command data per packet) | `set_device_interface` |
| +0x13c | window (max un-acked packets) | `set_device_interface` (ctor: 1) |
| +0x140 | packets sent | `next_command_packet` |
| +0x144 | packets acked / response packets accepted | `set_vlp_response` |
| +0x148 | response complete flag | `set_vlp_response` |
| +0x14c | DeviceInterface | `set_device_interface` |

### 1.2 Interface selection, chunk size and count

`wt_process_request_once`: if option bit 3 is set, take the hardware
device's `map<DeviceInterface, uint>` of output payload sizes (hw vtable +0xe0; filled by
`MacOSDevice::set_report_id_type_payload`, see 08-transport-enums.md §3):

- no NormalVLP(2) and no ExtendedVLP(3) entry → request fails with error 1;
- only one of them → that one;
- both → ExtendedVLP if `payload[NormalVLP] < len(command)`, else NormalVLP.

Then `set_device_interface(req, iface, payload, window)` with `window = Device+0xaa0`.
Non-VLP requests call `set_device_interface(req, 1, 0, 1)` which returns early (count stays 0;
`next_command_packet` then returns the command unchanged because option bit 3 is clear).

`set_device_interface(iface, payload P, window W)`:

```
sent = acked = 0
chunk = (P > 4) ? P - 4 : 1              // +0x138
window = max(W, 1)                       // +0x13c
if P == 0: return
if iface == 2: cmd[0] = 0x13             // NormalVLP
if iface == 3: cmd[0] = 0x14             // ExtendedVLP
count = len(cmd) > 4 ? ceil((len(cmd) - 4) / chunk) : 1   // +0x134
```

(the code computes `(chunk + len - 5) / chunk`). `P` is the HID output payload size without
the report-id byte (loopback: 31 for 0x13, 4094 for 0x14), so a full packet is
`1 + 3 + 1 + chunk = P + 1` bytes.

Window: `Device+0xaa0 = Configuration item 0x12 ? 4 : 1` (log "ConfigItem VlpWindow for pid
0x%x initialized to %d"; string "VlpWindow4" exists in the binary) [code, `Device::Device`].

### 1.3 Outgoing packets — `next_command_packet` [code]

Packet `i` (0-based, `i < count`), always `chunk + 5` bytes, zero-padded:

```
byte 0..3  = cmd[0..3]            (report id 0x13/0x14, device index, feature index, fn|swid)
byte 4     = SEQ:
             0x80 if i == 0 else (i & 0x0F)        // BEGIN / packet number
             | 0x40 if i == count-1                // END
             | 0x20                                // ACK request, set on every packet
byte 5..   = cmd[4 + i*chunk : 4 + (i+1)*chunk]    (last one shorter, padded with 0)
```

Note: packet 0 carries number 0 implicitly (only 0x80). Packet 16 would carry nibble 0
without 0x80. The names BEGIN / END / ACK / SEQN come from the log strings of
`set_vlp_response` ("got ACK without BEGIN field set", "... END field set", "... ACK field set",
"got ACK with unexpected SEQN").

Flow control: `ready_to_send_more = (opt bit3) && sent < count && sent < acked + window`.
`wt_process_request_once` loops: reap writes (window_count-1), send next packet, if
`ready_to_send_more` keep sending, otherwise wait on the condition variable until
`onReadHandler` signals (it sets `Device+0x6b8 = 1` when `ready_to_send_more` turns true after
an incoming packet) or the response is complete. With the default window 1 this is
stop-and-wait.

### 1.4 Incoming — `set_vlp_response(pkt)` [code]

Called from `set_response_packet` when option bit 3 is set; `set_response_packet` is called
by `onReadHandler` only for a report that `matches_response` the in-flight request.

`matches_response` for VLP: bytes 1..3 of the report must equal bytes 1..3 of the command
(device index, feature index, fn|swid); the per-request extra match offsets (+0x68..0x70) are
only checked when `pkt[4] & 0x80` (BEGIN) and are shifted by one (offset+5 instead of +4).
HID++ error frames (`pkt[2] == 0xFF` / `0x8F`) match exactly as for non-VLP
(01-transport.md).

Algorithm (exact):

```
if len(pkt) < 3:                        log "VLP response too short", ignore
if pkt[2] in (0xFF, 0x8F):              response = pkt (whole), complete = true   // error
                                        (then vtable+0x28 check / capture_error)
elif len(pkt) < 5:                      "VLP response too short", ignore
else:
  s = pkt[4]
  if (s & 0x0F) != (acked & 0x0F):      "got ACK with unexpected SEQN", ignore (no state change)
  elif acked >= sent:                   // response continuation
      acked += 1
      response += pkt[5:]
      warn if s & 0x80 ("continuation with BEGIN"), warn if s & 0x20 ("... with ACK")
      if s & 0x40: complete = true
  else:                                 // we still have un-acked command packets
      acked += 1
      if acked != count:                // pure ACK of command packet (acked-1)
          warn unless s has 0x80, 0x40 and 0x20 all set (expected ACK = 0xE0 | n)
          (payload ignored)
      else:                             // reply to the last command packet = response begin
          warn unless s & 0x80; warn if s & 0x20
          response = pkt[0:4] + pkt[5:]
          if s & 0x40: complete = true
```

Consequences for a client:

- Sequence numbers are one shared counter: the device ACKs command packets
  `0 .. count-2` with `0xE0 | n`; the first response packet carries the number of the last
  command packet (`count-1`, plus 0x80, plus 0x40 if single-packet); continuation packets carry
  `count, count+1, ...` (low nibble only).
- Strictly in order; out-of-order or duplicate packets are dropped silently (only logged);
  there is no re-request. Recovery is only via the request timeout.
- No length field: the reassembled response is `4-byte header + concatenation of pkt[5:]` of
  every response packet, including each packet's zero padding. Parsers must know their
  lengths.
- Completion is the END bit (0x40). `onReadHandler` then delivers the whole buffer as a
  `Device::Report` (ReportType 1) and clears the in-flight command.

Notifications on a VLP feature (feature_protocol 5) in `onReadHandler`: only accepted if
`pkt[4] >= 0xC0` (BEGIN+END in one packet); payload is `pkt[5:]`. Multi-packet VLP
notifications are not reassembled [code].

### 1.5 Timeouts and retries [code]

- Wait for "in-flight request to ack or complete": deadline `now + Device+0x73c ms`,
  default 3000 (`Device+0x73c = 0x900000bb8` → +0x73c = 3000, +0x740 = 9).
- On timeout: `onCommandFailed(4)`, request error 4 ("no response!"), and if the timeout was
  still 3000 it is raised once to 6000 ("OS X: we timed out. Increasing once command timeout
  to 6s.").
- `+0x740` is written by `Device::set_retries` @ 1000b8d18 and is the loop bound in
  `wt_process_request_with_retry` @ 1000c4490, so the default retry count is 9 [code]; per-attempt
  semantics of a retried VLP request (whether it restarts from packet 0) [?] — a retry creates a
  new `wt_process_request_once` call, and `set_device_interface` resets `sent/acked` to 0 [code].
- "brb workaround" (extra 7-byte get-protocol request after a timeout on receivers with pid
  0xc52b) only applies to non-VLP requests (`(opt >> 3 & 1) == 0`).

---

## 2. Centurion framing [code + asm]

Stack built by `DeviceManager::applyDeviceAdapters` @ 10018ed30 when the hardware device's
`transport_protocol` (vtable +0xd8) is 2 (Centurion) and a matching `CenturionDevice` config
entry exists:

```
Device -> CenturionPacketLayer(hw', a = entry.packet_size, b = 2) -> [CenturionTransport(hw, entry.prefix, entry.length_flag)] -> hw
```

`CenturionTransport` is inserted only if `entry.prefix` is non-empty or `entry.length_flag`
is set (or the entry is bus 5 with matching pid) [code]. `CenturionPacketLayer` is always
inserted, with the constant `b = 2` (`local_84 = 2`).

### 2.1 `CenturionDevice` config entry (0x48 bytes) [code]

From `applyDeviceAdapters` and `MacOSDevice::getHidProperties` @ 10025c6f4:

| Offset | Meaning |
|---|---|
| +0x00 | BusType the entry applies to (0 = USB for the MacOSDevice match) |
| +0x04 | compared with hw vtable +0x78 (0 = any) — meaning [?] |
| +0x10 | PID (0 = any) |
| +0x14 / +0x18 | HID usage page / usage of the Centurion collection |
| +0x20..0x30 | prefix bytes (`vector<Byte>`) for `CenturionTransport` |
| +0x38 | bool: insert length byte (`CenturionTransport+0x368`) |
| +0x3c | packet size → `CenturionPacketLayer+0x3b0` |
| +0x40 | alternative PID, overrides +0x10 when non-zero |
| +0x44 | mode; 1 → report id 0xF2 and a 47-byte input buffer; otherwise report id/size from the HID element data |

Entries come from `CDevio::config_add_centurion_device` @ 1002b7a18 (virtual API; no direct
caller in devio) → `Configuration::add_centurion_device`. Who feeds them from the upper layer
(and with which values) is [?].

### 2.2 `CenturionPacketLayer` (CPL) — fields

`ctor(hw, a, b)` @ 10009b8e8: `+0x3b0 = a` (packet size), `+0x3b4 = b` (header length, always 2).
`+0x350..0x360` reassembly buffer, `+0x368` expected sequence. The old note had the roles of
`a`/`b` swapped: `+0x3b4` is NOT the chunk size, it is the number of leading bytes copied
into every packet; the chunk size is `+0x3b0 - 1`.

### 2.3 Write path (outermost first)

`CPL::write(B)` @ 10009c60c [asm 10009c784..10009d4a0], with `H = +0x3b4 = 2`,
`L = +0x3b0 - 1`:

```
if len(B) < H: error 1 "data too short"
off = H; seq = 0
while len(B) > off + L:
    packet = B[0:H] + [(seq << 1) | 1] + B[off : off+L]     // more = 1
    send(packet) chained after previous write
    seq = (seq + 1) & 0x7F; off += L
packet = B[0:H] + [(seq << 1) | 0] + B[off:]                // last: more = 0
send(packet)
```

So "more" = 1 on every packet except the last; the earlier statement "always 1 on write" was
wrong (the final packet is built at 10009d2ec with `lsl w19, w21, #1`, no `| 1`).
`B[0:H]` = report id + device index of the HID++-like frame.

`CenturionTransport::write(P)` @ 1000a2774 [asm 1000a2818..1000a28c4], applied to each packet:

```
del P[1]                                  // device index
if bus_type() == 5 (Accessory): del P[0]  // report id ("skip_report_id")
if length_flag: P.insert(1, (len(P) - 1) & 0xFF)   // count of bytes after this byte
P[1:1] = prefix                           // prefix goes before the length byte
hw.write(P)
```

The "control byte" of step 4 in 03-transport-deep.md is a length byte:
`mvn w8, begin_lo; add w8, w8, end_lo` = `end - begin - 1` = `len(P) - 1` [asm] (pointer
arithmetic on the vector bounds, not `~buf[0] + size` on the data).

Resulting wire packet:

- non-Accessory bus: `[report_id, prefix..., (len), ctrl, chunk...]`
- Accessory bus (5): `[ctrl, prefix..., (len), chunk...]`

### 2.4 Read path (innermost first)

`CenturionTransport::onRead(P)` @ 1000a2c90 [code]:

```
if len(P) >= len(prefix) + length_flag + 1:
    del P[1 : 1+len(prefix)]
    if length_flag: n = P[1]; del P[1]; truncate P to 1 + n bytes
    if bus_type() == 5: P.insert(0, 0x00)
    P.insert(1, 0xFF); P[0] = 0x12
pass P up (shorter packets are passed up unchanged)
```

So upward every Centurion packet looks like `[0x12, 0xFF, ctrl, chunk...]`.

`CPL::onRead(P)` @ 10009e48c [code]:

```
if len(P) < H + 1: expected = 0; acc.clear(); pass P up unchanged; return
ctrl = P[H]; seq = ctrl >> 1; more = ctrl & 1      ("sequence is %d, more is %d")
if ctrl < 2: expected = 0; acc = P[0:H]            // seq 0 restarts reassembly
if seq != expected: drop ("ignoring packet with wrong sequence number, expecting %d")
acc += P[H+1:]
if more: expected = (seq + 1) & 0x7F               ("response size now %zu")
else: deliver acc upward, acc = [], expected = 0   ("final response size %zu")
```

`onFastDisconnect` @ 10009e2f8 also resets `expected = 0` and clears `acc`.

### 2.5 Centurion features

`register_feature(typeinfo, id, creator, protocol)` calls in the static initializers [asm]:

| Initializer | id | FeatureProtocol | Class |
|---|---|---|---|
| 1004bfadc | 0x0000 | 4 (Centurion++) | `Feature0000CenturionRoot` |
| 1004c03d0 | 0x0001 | 4 | `Feature0001CenturionFeatureSet` |
| 1004d2420 | 0x0003 | 4 | `Feature0003CentPPBridge` |

vtables (`vtable for devio::Feature0000CenturionRoot` @ 102eae658,
`...Feature0001CenturionFeatureSet` @ 102eaec50) [asm]: the only own
entries are the destructors; every other slot points to `Feature0000Root::*`
(GetFeature, TargetSw, Ping, TestPingWithMerge, GetProtocolVersion, ...) resp.
`Feature0001FeatureSet::*` (GetCount, GetFeatureId, GetFeatureID). The construction vtables
"Feature0000Root-in-Feature0000CenturionRoot" / "Feature0001FeatureSet-in-..." confirm the
base classes. So the Centurion Root/FeatureSet are byte-for-byte the HID++ 2.0 functions, run
with feature_protocol 4; the protocol-4 branch inside `Feature0001FeatureSet` (multi-record
GetFeatureId response, GetCount adjustment, see features/0001-FeatureSet.md) is the Centurion
variant.

`Feature0003CentPPBridge` (vtable @ 102eaf758; object vptr = vtable + 0x18, so a call
`[vptr + X]` is vtable slot `X + 0x18`):

| vptr offset | Method |
|---|---|
| +0xb0 | `getConnectionInfo` @ 1004c5c38 |
| +0xb8 | `sendFragment` @ 1004c6660 |
| +0xc0 | `enableHub` @ 1004c77e8 |
| +0xc8 | `onReenumerate` @ 1004c5274 |

Resolved items:

- Event 0 with value != 0 while the hub is not enabled calls vptr+0xc0 = **`enableHub()`**,
  result ignored [asm 1004c2620..1004c263c].
- `ConnectionInfo` layout, from `announceDeviceChanges` @ 1004c2b54 [asm]:
  +0x00 u16 MTU; +0x08 **connected-devices bitmask** (bit i = remote device index i, i = 0..15;
  the 16-bit value of function 0 bytes 2..3 and of event 0); +0x10 **remote device type**
  (only type 1 is handled; otherwise "Feature0003CentPPBridge: remote device type unknown or not
  yet implemented").
- `announceDeviceChanges`: requires hub enabled ("hub not enabled" otherwise); loops
  `idx = 0..15`; an index is processed if its bit is set or the accessory bus already has a
  device at that index (bus vtable +0x18); log "0x%04x - index %u, connected=%d, MTU=%u"
  (0x%04x = parent device PID via vtable +0xa8); name "Accessory #<idx>"; for type 1 it adds /
  removes a `Centurion0003SubdevicePlain` on the accessory bus (lambdas "Adding remote
  Centurion device of 0x%04x to manager" / "... (index %u) to the accessory bus"). Device
  manager missing → "could not get device manager".
- The 4-bit field of `Message` / `MessageEvent` is the **remote device index**:
  `Centurion0003SubdevicePlain::onMessageEvent` @ 100096ab4 compares it with
  `this+0x3d8` (the sub-device index passed to the ctor) and logs "Received a message from
  device %d" [code].
- `sendFragment` request data after the 2-byte header is the `Message` data vector
  (`__insert_with_size(..., msg+8, msg+0x10)` at 1004c690c) [asm]; header byte 0 =
  `(msg.index << 4) | ((len >> 8) & 0xF)`, byte 1 = `len & 0xFF` [asm 1004c68ec..1004c68fc].
- `Centurion0003SubdevicePlain::write` @ 10009587c rejects frames longer than `this+0x3dc`
  (the MTU passed at construction) with `DevioExceptionCentppInvalidSize` (0x61) and the log
  "Packet too large to transmit, this may be a misconfiguration of the overarching CPL
  adapter". `transport_protocol` returns 2, so the CPL/Transport adapters are stacked on top of
  it (bus 5 → report id dropped).

---

## 3. BusType 4 (BLEpp) — the only producer [asm]

All `bus_type()` implementations: Unifying 1, BtSerial 2, Blepp 3, Accessory 5 (constants);
MacOSDevice computed (0/2/3); Device `+0xc68` (copied from hw vtable +0x70 in the ctor); Adapter/Combiner forward; PairingDevice `+0x4a8`.

`PairingDevice::PairingDevice(..., shared_ptr<IBluetoothDevice> bt, string, BusType bt_arg)`
@ 10027dc28:

```
+0x4a8 = 6                                  (initial, overwritten below)
if bt:   +0x4a8 = bt->vtable+0x30()          // bus type of the BT device
         if +0x4a8 == 3: +0x468 = (bt_arg == 4); log "is bluetooth low energy (%s)",
                         "blepp" if +0x468 else "blehidpp"
         else log "is bluetooth classic"
else:    +0x4a8 = bt_arg; +0x468 = (hw->vtable+0x78() == 2)
         log "non bluetooth bus type %d"
```

Callers of `PairingDevice::create` @ 10027d7a4:

| Call site | Function | BusType argument |
|---|---|---|
| 100274664 | `PairingBus::devices()` | `hw->bus_type()` (vtable +0x70) |
| 100278008 | `PairingBus::onPlug(hw)` | `hw->bus_type()` |
| 10027c434 | `PairingBus::persistent_data_directory(dir)` (loading `paired.xml`) | `(zinterface == "blepp") << 2` → 4 or 0 [asm 10027c0d4..10027c0ec, 10027c40c] |

So BusType 4 is produced only for a paired device restored from the PairingBus cache file
`paired.xml` whose `interface` attribute is `"blepp"` ("xml read     zinterface=%s"). If
there is no live `IBluetoothDevice`, `PairingDevice::bus_type()` returns 4; with a live BLE
device it returns 3 and the 4 only survives as the "blepp" flag `+0x468`. No hardware device
returns 4 directly.

---

## 4. BleppBus / BleppDevice remaining parts [code + asm]

### 4.1 `detect_unpairings_after_delay` @ 10021ab84

- Returns immediately if `this+0x108` (the `CBCentralManager`) is null.
- Otherwise `delay(100 ms)` (`run_impl<delay::duration<ms>>(…, 100, "")`), then on the bus
  executor (`this+0xf0`) calls `detect_unpairings()` (lambda $_0 → bl 10021b4b8 at 100230340).
- Callers: `on_device_disconnect` $_0 (100223d20), `on_state` $_0 (100228280),
  `persistent_data_directory` (10021eeb8, after loading the cache). No periodic timer.

### 4.2 `detect_unpairings` @ 10021b4b8

For every entry `(uuid string → device)` of the paired cache `std::map` at `this+0x190`:

1. Run a block synchronously on the CoreBluetooth dispatch queue (`this+0x110`)
   (`detect_unpairings_block_invoke` @ 10021bd10). Inputs: the uuid, the cached device object,
   `flag = device->vtable+0x10()` (meaning [?]).
2. Block logic [asm]:
   - if `central.state != 5` (PoweredOn) → **keep** (found = 1);
   - `peripherals = [central retrievePeripheralsWithIdentifiers:@[uuid]]` ("peripherals with
     uuid %s: %@"); for each peripheral:
     - no name → "has no name", next;
     - has a name ("has a name"):
       - if `flag` → keep;
       - else if `BleppBus::m_iobluetooth_api_works` (global @ 103018320) and
         `is_paired_device_with_name(name)` is false → "disconnected device name not in
         [IOBluetooth isPaired], so removing device", next (not kept);
       - otherwise ("disconnected device name in [IOBluetooth isPaired]" or "skipping
         pairedDevices check, API unproven") scan the connected-device list
         (`central-side object +0x178`); if a connected entry with the same identity strings
         exists → "found a connected duplicate instance %s" / "disconnected device is a
         duplicate of a connected one", not kept; else keep.
3. If not kept → "uuid %s has no named peripheral devices, must be unpaired", "sending
   onUnplug(pid = 0x%04x)" → `IHardwareBus::PlugUnplug::onUnplug` produced on `this+0x80`,
   uuid appended to a removal list.
4. After the loop: each listed uuid is erased from the map; if anything was erased →
   `save_persistent_data()` @ 10021c708 rewrites the cache file.

`m_iobluetooth_api_works` is set to 1 in `complete_peripheral` after the first successful
`is_paired_device_with_name` probe ("testing pairedDevices API using %s" → "pairedDevices API
works"), or in `persistent_data_directory` when the cache was not loaded this session
(`m_paired_device_cache_loaded_this_session` @ 103018321 == 0 → "assuming pairedDevices API
works").

### 4.3 Persistent cache [code]

`BleppBus::persistent_data_directory(dir)` @ 10021eb0c reads `<dir>/paired.xml` with
rapidxml, `save_persistent_data` writes it: root "devices" with attribute version="1.0"
(encoding utf-8), one "device" per entry with path / pid / name / serial (log "xml write
zpath / zpid / zname / zserial"). For each loaded entry it emits onPlug ("sending
onPlug(pid = 0x%04x)"), then "loaded %zu paired BLE devices from persistent storage,
paired_device_cache_loaded_this_session=%d" and schedules `detect_unpairings_after_delay`.
(PairingBus uses its own `paired.xml` with the extra radio / interface attributes, §3.)
Whether path/pid/... are XML attributes or child elements [?].

### 4.4 BleppDevice small methods [code]

| Method | Result |
|---|---|
| `output_payload_sizes` @ 100235380 | map `{NotVLP(1): 19}` (constant pair (1, 19) at 102948f78) [asm] — no VLP over BLEpp |
| `connected`, `verify_connection_following_timeout` | `this+0x2d0` (connected flag) |
| `denied`, `activity`, `hardware_reset` | 0 / 0 / false |
| `bus_type` / `transport_protocol` | 3 / 1 |
| `on_did_write` | log only |

19 = the HID++ long-report payload; on the GATT side the frame loses report id and device
index (18 bytes max, matches "blepp report too long" for `len > 0x12`).

---

## Still open

- Upper-layer source of `CenturionDevice` entries (which PIDs, prefixes, packet sizes) [?].
- `CenturionDevice+0x04` and `+0x468` / hw vtable +0x78 meaning [?].
- Meaning of the cached-device flag (vtable +0x10) used by `detect_unpairings` [?].
- Whether a retried VLP request reuses any state [?] (likely not: counters reset).
