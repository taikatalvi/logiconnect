# Logi Options+ device protocol — single reference

Reverse engineering of the transport and application protocol of the **logioptionsplus_agent**
agent (Logi Options+ 2.9.1013853, macOS, arm64 slice). Source — the agent's code
plus targeted reading of machine code and the `__DATA` section (`tools/readvm.py`)
wherever constants were not preserved in the code.

This is a consolidated document: it is self-contained for the big picture and references the
detailed notes (`notes/01-transport.md`, `03-transport-deep.md`, `hidpp10.md`, `02-feature-functions.md`,
`00-index.md`, `features/*.md`) for byte-level breakdowns.

Markers: no marker — read from the code; **[asm]** — recovered from machine code;
**[strings]** — inferred from log strings; **[?]** — not proven by code / not in the binary.

---

## 1. Overview: three protocols, one stack

The agent talks to devices through the `devio` library. On top of the OS transport (IOKit HID /
CoreBluetooth) there are **three different wires**, selected by the `FeatureProtocol` field:

| FeatureProtocol | Name (from the binary) | Wire | Report ID |
|---|---|---|---|
| 1 | `Combined` | combined mode [?] | — |
| 2 | `HID++ 1.0` | receiver register protocol | `0x10`/`0x11` |
| 3 | `HID++ 2.0` | feature protocol | `0x10`/`0x11` |
| 4 | `Centurion++` | Centurion protocol (audio) | own framing |
| 5 | `VLP` | Very Long Packet | `0x13` |

- **HID++ 2.0** — the main protocol (mice, keyboards, gaming). Features are addressed by index,
  functions by number. Section 3.
- **HID++ 1.0** — register-based, for Unifying/BLE Pro receivers (pairing, DFU, sessions). Section 4.
- **Centurion++ / VLP** — for audio devices and long packets. Sections 2.4, 2.5.
- **App↔agent** — a separate external layer above the device wire: Electron UI ↔ daemon
  over a local socket (LogiConn framing, REST-JSON), client authentication by code signature. Section 2.7.

Layers (from `01-transport.md`):

| Layer | Classes | Purpose |
|---|---|---|
| OS | `MacOSBus`, `MacOSDevice` | IOKit HID: enumeration, reports, BT |
| Bus | `UnifyingBus`, `BleppBus`, `AccessoryBus`, `BtSerialBus`, `CombinerBus` | receivers, BLE, accessories |
| Request | `DeviceRequest` | one request-response, matching, multi-packet |
| Device | `Device`, `FeatureMap` | protocol selection, feature table, SWID |
| Feature | `Feature`, `FeatureXXXXName` | command assembly, response parsing |
| HID++ 1.0 | `HPP10Command` | receiver registers |
| Centurion | `CenturionPacketLayer`, `CenturionTransport` | separate wire |

---

## 2. Transport

### 2.1 HID++ 2.0 command header — `Feature::createFeatureCommand` @ 1001dc9c0

```
byte 0  report ID  0x10 (short, 7 bytes) | 0x11 (long, 20) | 0x13 (VLP)
byte 1  device idx 0xFF by default
byte 2  feature idx  field Feature+0x8c (NOT the feature-id itself — the index from the feature table)
byte 3  (function << 4) | SWID
byte 4+ parameters ← all offsets in features/*.md are counted from here
```

- The report ID is chosen by the feature's `FeatureProtocol` (`Feature+0xa4`): 5 → `0x13` (VLP), otherwise `0x10`;
  if at `0x10` the length is > 7 bytes → it is promoted to `0x11`.
- The device index is `0xFF` in the header; `UnifyingDevice::write` @ 1002af02c overwrites it
  with `(receiver slot)+1`.
- **SWID** (software id) — the low 4 bits of byte 3 (`DeviceRequest::set_swid` @ 1001c9a74). Taken
  from the device (vtable+0xc0). On an unexpected response with its own SWID the library changes the SWID and sends
  a ping; responses with a foreign SWID are treated as belonging to other software and ignored.

### 2.2 Feature index and function (HID++ 2.0)

- Feature-id (e.g. `0x1b04`) → an **index** in the device's feature table via the root feature
  `0x0000 Root` (`GetFeature`). The index is placed in byte 2; the id itself never goes over the wire.
- The function number is encoded in the high nibble of byte 3: `(function<<4)|SWID`.
- **Sync vs async** (`02-feature-functions.md`): a synchronous call goes through `vtable+0x18`
  (`(**(this+0x18))(this,<func>,&params,&resp,<cached>)`), an asynchronous one through `vtable+0x38`.
  The function number for async methods is recovered from the `mov w1,#<n>` before the call.

### 2.3 Response matching, ping, multi-packet

- **Matching** — `DeviceRequest::matches_response` @ 1001c9a94: bytes 1/2/3 must match.
  Response byte 2 = `0xFF` → HID++ 2.0 error (bytes 3,4 = bytes 2,3 of the request); `0x8F` → HID++ 1.0
  error.
- **Ping** — `build_ping_request` @ 1001cea60: protocol 3 → `0x10`, 7 bytes, byte 3 `0x10|swid`;
  protocol 5 → `0x13`, 12 bytes, byte 3 `0x20|swid`, control in bytes 4–11; bytes 1–2 are always
  `FF 00` (default index + root feature).
- **VLP (report 0x13 NormalVLP / 0x14 ExtendedVLP)** — `next_command_packet` @ 1001ced28: after the
  4-byte header comes a sequence byte: bit7 BEGIN (first), bit6 END (last), bit5 ACK (always set on
  writes), bits0–3 packet number. Chunk = payload − 4; the device acks each command packet with `0xE0|n`;
  responses are reassembled in order by `set_vlp_response`, with no length field and no re-request.
  Full algorithm, window and timeouts: [09-transport-tail.md](09-transport-tail.md).

### 2.4 Centurion (audio, TransportProtocol=2)

Two layers above the device (`03-transport-deep.md` §3):
- `CenturionTransport::write` @ 1000a2774 — strips the device index (`buf[1]`), and for a bus
  of type 5 also the report id (`buf[0]`), inserts a device-specific **prefix** and an optional length byte `(len − 1) & 0xFF`.
- `CenturionPacketLayer` @ 10009c60c — splits the payload into chunks of (packet size `+0x3b0`) − 1
  bytes, each given a control byte `ctrl=(seq<<1)|more` (`more` = 0 on the last packet); `+0x3b4` is the
  2-byte header repeated in every packet. On read frames are rebuilt as `[0x12, 0xFF, ctrl, data]`
  before reassembly. Details: [09-transport-tail.md](09-transport-tail.md).

### 2.5 BLE directly (`BleppBus`/`BleppDevice`, TransportProtocol=1=HID++, bus_type=3)

Over BLE the same HID++ 2.0 is used, but the report id is not transmitted in the GATT packet (`03-transport-deep.md` §4):
- `write` @ 10023433c — strips the first 2 bytes (report id + index), writes the rest to
  the GATT characteristic; payload ≤ 18 bytes.
- `on_blepp_report` @ 100233a24 — reconstructs the HID++ frame, prepending `0x11 0xFF`
  (long report + index `0xFF`). The short `0x10` is not used over BLE.
- Pairing — by name match in the system BT list (`is_paired_device_with_name`).
- One non-VLP payload size (19 bytes): there is no VLP over BLE. `BusType` 4 (BLEpp) appears only
  for devices reloaded from the paired-devices cache; live BLE devices report 3.

### 2.6 Enumerations and protocol probing [asm]

Enum names were recovered from string tables (`03-transport-deep.md` §1):

| enum | values |
|---|---|
| `FeatureProtocol` (Feature+0xa4) | 1 Combined, 2 HID++ 1.0, 3 HID++ 2.0, 4 Centurion++, 5 VLP |
| `TransportProtocol` | 0 Unknown, 1 HID++, 2 Centurion |
| `DeviceInterface` (key of the payload-size map) | 1 NotVLP, 2 NormalVLP, 3 ExtendedVLP |
| `BusType` | 0 USB, 1 Unifying, 2 Bluetooth, 3 BLE, 4 BLEpp, 5 Accessory |

HID collections (macOS): usage page `0xFF00` (legacy) carries 0x10/0x11; usage page `0xFF43`
(modern) uses usage bits 0x01/0x02/0x04 → reports 0x10/0x11/0x12 (payload 6/19/63, NotVLP),
0x08 → NormalVLP and 0x10 → ExtendedVLP with the report ID taken from the descriptor.
Full tables, plus `ProtocolType` and `DeviceType`: [08-transport-enums.md](08-transport-enums.md).

**`Device::probe_protocol` @ 1000db2fc:** for protocols 1/2/4 the root feature `0x0000` is registered
immediately, without any exchange with the device. For 3 — a "TargetSw probe" is done (function 1 of the root feature,
reads `protocol`/`targetsw`); the registered protocol stays equal to the requested one.
The reply only tells HID++ 2.0 from 1.0 (an error or timeout fails the probe); `targetsw` is logged
and otherwise unused.
For 5 (VLP) the root is feature `0x0102`, probed via `ProtocolCapabilities`.

### 2.7 Local app↔agent transport — LogiConn [asm of main.js + agent, empirically 2026-11-27]

This is the **external** layer sitting above the device wire: Electron UI ↔ native daemon
`logioptionsplus_agent`. The daemon itself talks to the hardware per §2.1–2.6; the UI talks only to the daemon.
Decoded by running the extracted renderer against the live agent through a home-made proxy.

**Socket address.** `main.js:N(name)` builds the path `/tmp/<name>-<MD5(username)>` (macOS/unix domain
socket) or `\\.\pipe\<name>-<md5>` (Windows named pipe). Separate sockets per service:
`logitech_kiros_agent` (main), `logitech_kiros_logivoice` (voice), plus the CC socket of the configuration
window. The client is a **raw `net.createConnection`**; there is no WebSocket/HTTP on this socket.

**Framing (LogiConn).** Length-prefixed frames, a state machine
`START → PROTO_HEADER → PROTO_PAYLOAD → MESSAGE_HEADER → PAYLOAD`:

```
[4B total length, LE] = protoLen + payloadLen + 8 (on RX the field is read and ignored)
[4B protoLen, BE]
[protoLen bytes] protocol tag, in practice "json"
[4B payloadLen, BE]
[payloadLen bytes] payload
```

Only the `json` tag is handled; others → log `network - processPayload - Unsupported Protocol`.
(The magic `4C6F6769436F6E6E` = ASCII "LogiConn" appears in a neighbouring framer variant.)

**Message layer — REST over the socket (JSON).** The renderer's first real request:
`{"msg_id":"1","verb":"GET","path":"/permissions"}`. Fields: `msg_id` (counter string), `verb`
(GET/…), `path` (the route: `/permissions`, `/flow/<id>/device_peer_status[_changed]`, …). The response is
JSON, which `main.js` parses and hands to the renderer over IPC.

**Bridge in the renderer.** `preload` exposes `electronNet`/`electronCC`/`electronVoice` as
`{connect, createConnection, getState, onOpen, onClose, onError, onMessage, send}` — thin wrappers
over `ipcRenderer`; the entire socket and framer live in the main process (events `SOCKET_OPEN/CLOSE/ERROR/
ON_MESSAGE`, `SOCKET_SEND`, `SOCKET_GET_STATE`).

**Client authentication — by code signature, not by token.** The agent accepts the connection, reads
the first request and checks the **signature of the connecting process**, then drops foreign ones. Agent
strings: `-- unauthorized remote connection: %s`, `Connection rejected`, `BUNDLE_ID`,
`(bundleId) detected application path (%s): %s`, `Options app is whitelisted? %d`, flags
`:VRFY-PEER` / `:NO-VRFY-PEER` / `:VRFY-STATUS`, and the Designated Requirement
`anchor apple generic and certificate leaf[subject.O] = "<Logitech organization>"`. Flow: accept →
read frame → via the audit token get the peer PID → path/bundle-id → `SecCode` against the DR →
`reject` if the process is not signed by Logitech. An unsigned client (e.g. a relay) is dropped
right after the first frame. **Empirically:** the agent accepted the frame and `GET /permissions` on the wire, but
closed the connection at the codesign check.

> A separate string `' does not match temporary token='` + `Sec-WebSocket-Protocol` belongs to a
> **different** endpoint — the agent's TCP WebSocket server (listening on `*:59869`, probably for
> web/plugin integrations). The local UI does not use it: its socket is closed by the codesign gate, not by a token.

---

## 3. HID++ 2.0 — feature model

- A device publishes a set of features; each is a `devio::FeatureXXXXName` class. The build contains
  **147 feature classes** (142 unique ids — five ids share two classes each: 0000, 0001, 0003, 0103,
  1F1F — a regular HID++ and a Centurion variant).
- **Request:** header (2.1) + parameters from byte 4. Numbers are **big-endian** by default; floats
  are encoded as integers with a fixed scale and saturation (see 5).
- **Response:** matched by the header, fields read from byte 4.
- **Notifications** (device→host) arrive in `onFeatureReport(int event, vector<Byte> payload)`:
  `event` is the subtype selector, then the payload layout follows (see 6).

The full function map per feature is in `02-feature-functions.md`; byte-level requests/responses are
in `features/<id>-<Name>.md`. The catalog is section 7.

---

## 4. HID++ 1.0 — register protocol (`HPP10Command`)

A raw register report, offsets **from byte 0** (`hidpp10.md`):

```
byte 0  report ID  0x10 short (7 bytes) | 0x11 long (20 = 0x14)
byte 1  device idx 0xFF (overwritten by the bus with slot+1)
byte 2  sub-id  0x80 SetReg · 0x81 GetReg · 0x82 SetLongReg · 0x83 GetLongReg
byte 3  register address
byte 4+ value
```

The headers of most methods sit as a constant in `__DATA` — resolved by reading the section
(`tools/readvm.py`), each = `[report_id, 0xFF, sub_id, register]`. Key ones:

| Register | sub-id | Methods |
|---|---|---|
| 0x02 | Set/Get | receiver_connection_state |
| 0xB5 | GetLong | paired_device_name, pairing_info, ble_pro pairing_info |
| 0xB2 | SetReg | open_lock / close_lock / unpair |
| 0xC0 | Get/Set | ble_pro discovery |
| 0xC1 | SetLong | ble_pro pair / unpair / cancel |
| 0xF5 | Get/SetLong | read/set_dfu_control |
| 0xF7 | SetLong | start_session |
| 0xF8 | SetLong | set_passwd0 |
| 0xF9/0xFA | Set/Get | mdf features |
| 0xF4/0xFB/0xFC | GetLong | receiver firmware / unique id / software extra info |
| 0xF0 | SetReg | enter_dfu |

- `ble_pro_pair`: the BLE address (6 bytes) is placed **reversed** into offsets 6–11.
- `start_session`/`set_passwd0`: payload (≤16 bytes) into offsets 4–19, response `out←resp[4]`.
- Response parsing, device enumeration (notifications 0x41) and the full Unifying / Bolt pairing
  sequences (0xB2 lock, 0xC0 discovery, 0xC1 pair, events 0x4A/0x4D/0x4E/0x4F/0x53/0x54):
  [13-receiver-pairing.md](13-receiver-pairing.md).

---

## 5. Field encoding conventions

A digest from `features/*.md` — how values are laid into bytes:

- **Byte order:** **big-endian** by default (most significant byte first). Exceptions are noted
  in the specific feature (e.g. HID++ 1.0 activity data — little-endian [?]; the 1982 backlight event
  — an LE copy without a swap).
- **float → integer:** fixed scale with saturation. Typical: `×65535` (0..1 in u16),
  `×32767` (signed s16, e.g. ForceFeedback magnitude), `×255` (u8, brightness/level).
  Saturation by clamping to the range bounds.
- **Flags in one byte:** packing of the form `type&0xf | (axis&7)<<4 | bit7`.
- **"NEON permutations" are a myth.** Machine code often looks like a SIMD permutation of ordinary operations.
  Checked on **6 features** (8123, 6100, 6501, 1A01, 2202, 8071): in every case it turned out to be
  either a byte-to-u32 extension (`TBL` zero-extend), or a scalar BE swap (`x>>8|x<<8`), or
  a signed shift (`USHL` with a negative constant), or an inline `std::vector` growth. There is **no** real
  packed/shuffled layout in the protocol — see section 6.

---

## 6. Decoded non-trivial spots

Spots where the unpacking was hidden behind SIMD/jump tables and recovered explicitly:

- **0x8123 ForceFeedback** ([details](features/8123-ForceFeedback.md)):
  - the `onFeatureReport` notification — an array of force samples: byte 0 = N, then N bytes, each
    extended to u32 (`TBL` zero-extend, not a permutation);
  - the magnitude in `downloadEffect*` — a pair of `float×32767` s16 BE (2 bytes) + `float×255` u8 (1 byte),
    fused into a single `smin`/`smax`; bounds read from `__DATA`.
- **0x6100 TouchPadRawXY** ([details](features/6100-TouchPadRawXY.md)): two contact points,
  X/Y with signed extension of **13 or 14 bits** per `rawReportState==0x41`; "NEON" =
  `NEON_ushl` with constant `−4/−6` = two scalar shifts.
- **0x6501 Gestures** ([details](features/6501-Gestures.md)): the `GestureInfo` structure (0x90 bytes),
  field types 1/2/3, 7 branches of `GestureReport`, `decode_field` (N bits MSB-first / variable length
  with zig-zag). divert report index — a BE swap in `GestureInfo+0x8c`.
- **0x8070 / 0x8071 RGB** ([8070](features/8070-ColorLEDEffects.md) ·
  [8071](features/8071-RGBEffects.md)): both hand the whole payload to `Report` without parsing fields.
  For 8071 the jump table (4 events) could not be recovered automatically — recovered by hand from machine code: all
  four handlers copy the payload wholesale, **zero** field extractions. The effect descriptor is an
  opaque `std::vector<Byte>` from the upper layer.
- **0x1A01 3DSensor** ([details](features/1A01-3DSensor.md)): routing by `event` 0/1/2,
  u16 BE fields (scalar, not NEON); a potential OOB is noted.
- **0x2202 ExtendedAdjustableDPI** ([details](features/2202-ExtendedAdjustableDPI.md)): events 0/1,
  DPI u16 BE, sentinel `0x8000` (zeroing + an internal flag).
- **0x1982 / 0x1983 backlight**: event `id==0`, scalar, copied without a swap. `GetBacklightConfig`
  of 0x1983 reads its duration as BE; 0x1982 copies its four u16 durations in host (little-endian)
  order [code] ([10-lighting-mapping.md](10-lighting-mapping.md)).

### External parsers (not feature commands)

- **0x0103 Memfault** ([details](features/0103-Memfault.md)): `submoduleInfoFromBytes`
  (byte0=N, then N flags), `chunkDataFromBytes` (u16 gate at 0, data from offset 2).
- **0x8370 MicrophoneGainAdjust** ([details](features/8370-MicrophoneGainAdjust.md)):
  `parse_feature_info` — a switch over FeatureID (0=bool, 1–4=byte, 5/6/7=flags+two u16 BE).

---

## 7. Feature catalog (by range)

142 unique ids. "F" — number of functions. The full table with links is `00-index.md`.

**0x00xx — root, feature set, DFU, identification, pairing:** 0000 Root(3), 0001 FeatureSet(3),
0002 EngTest(3), 0003 FirmwareInfo(11), 0005 DeviceNameType(1), 0007 DeviceFriendlyName(3),
0008 SwitchAndKeepAlive(2), 0009 Subdevices(3), 0011 PropertyAccess(3), 0020 ConfigChange(1),
0021 CryptoIdentifier(1), 00C0–00C3 DFUControl, 00D0 DFU(2), 00D1 ResumableDFU(6).
Centurion variants: 0000 CenturionRoot, 0001 CenturionFeatureSet, 0003 CentPPBridge(4).

**0x01xx — Centurion (audio):** 0100 DeviceInfo(7), 0101 DeviceName(3), 0102 Root(6),
0103 FeatureSet(5)/Memfault(1), 0104 BatterySOC(7).

**0x03xx–0x07xx:** 0305 BtHostInfo(3), 0309 LightSpeedPairing(2), 030A BTGamingMode(1),
0631 TifaDoNotDisturb(1), 0700 FitsMolding(1), 0701 TWBudsTapControl(3).

**0x1xxx — battery, backlight, keys, hosts, firmware, sensors:** 1000 BatteryUnifiedLevelStatus(4),
1001 BatteryVoltage(2), 1004 UnifiedBattery(6), 1010 ChargingControl(1), 1300 LEDControl(7),
1500 ForcePairing(2), 1701 UserActivityMonitoring(3), 1800 GenericTest(2), 1801 ManufacturingMode(1),
1802 DeviceReset, 1805 OOBState, 1806/1807 Configurable(Device)Properties(3), 1814 ChangeHost(3),
1815 HostsInfos(6), 1816 BleProPrepairing(2), 1890 RfTest(13), 1894 LightspeedDevicePairing(8),
1895 ReceiverNotifications(4), 18A1 LEDState(5), 1981/1983 KeyboardBacklight(3), 1982 Backlight(10),
1990 IlluminationLight(5), 19B0 HapticFeedback(8), 19C0 ForceSensingButton(8), 1A00 PresenterControl(11),
1A01 3DSensor(11), 1B00/1B03/1B04 SpecialKeys, 1B06 SpecialKeysAndButtons(8), 1B07 SpecialMouse(3),
1B10 ControlList(8), 1BC0 ReportHIDUsages(4), 1C00 PersistentRemappableAction(7), 1D4B WirelessStatus(3),
1E00 EnableHiddenFeatures(1), 1F1F FirmwareProperties(6), 1F20 ADCMeasurement(3).

**0x2xxx — mouse (wheels, DPI, tracking):** 2005 ButtonSwapCancel(1), 2006 PointerAxesOrientation(1),
2110 SmartShift(2), 2111 SmartShiftWithTunableTorque(5), 2121 HiResWheel(4), 2130 RatchetWheel(2),
2150 Thumbwheel(7), 2201 AdjustableDPI(3), 2202 ExtendedAdjustableDPI(11), 2205 PointerMotionScaling(1),
2230 AngleSnapping(1), 2240 SurfaceTuning(4), 2250 AnalysisMode(5), 2400 HybridTracking(9).

**0x4xxx — keyboard:** 40A0/40A2/40A3 FnInversion, 4220 LockKeyState(1), 4303 LuxReport(4),
4521 DisableKeys(1), 4522 DisableKeysByUsage(2), 4530 DualPlatform(1), 4531 MultiPlatform(7),
4540 KBLayout(1), 4600 Crown(6), 4610 MultiRoller(5).

**0x6xxx — gestures and touchpad:** 6010/6012 Gestures(4), 6100 TouchPadRawXY(11), 6500 Gestures(5),
6501 Gestures(9).

**0x8xxx — gaming, RGB, wheel/pedals, audio:** 8010 Gkey, 8020 Mkeys, 8030 MR, 8040 BrightnessControl(3),
8060 ReportRate, 8061 ExtendedAdjustableReportRate(2), 8070 ColorLEDEffects(7), 8071 RGBEffects(10),
807A RpmIndicator(4), 807B RpmLedPattern(5), 8080/8081 PerKeyLighting, 8088 MultiLightbar(2),
8090 ModeStatus, 80A3 LegacyAxisResponseCurve(6), 80A4 AxisResponseCurve(8), 80D0 CombinedPedals,
8100 OnboardProfiles(9), 8110 MouseButtonSpy, 8111 LatencyMonitoring(3), 8120 GamingAttachments,
8123 ForceFeedback(10), 8127 DualClutch(6), 812C WheelCenterPosition, 8130 DisplayGameData(3),
8131 CenterSpring, 8132 AxisMapping(5), 8133 GlobalDamping, 8134 BrakeForce, 8135 PedalStatus,
8136 TorqueLimit, 8137 ConfigurationProfiles(3), 8138 OperatingRange(3), 8139 TrueForce(2),
8300 Sidetone(3), 8305 BassTone, 8310 Equalizer(5), 8320 JackDetection(2), 8330 MicrophonePolarPattern(5),
8350 MicrophoneBlendAdjust(4), 8360 MicrophoneHeadphoneAdjust(4), 8370 MicrophoneGainAdjust(4).

**0x9xxx — sensor tests:** 9001 TestPMW3816(2).

---

## 8. Limits of the analysis

What is **not recoverable from these artifacts** (and why that is not a gap in the analysis):

- **Semantic names of some `[?]` fields** — they are not in the binary: arguments are nameless
  (`param_N`), trace strings name methods/callbacks rather than fields, and device descriptions the agent
  pulls over the network from a depot at runtime. Bit positions / sizes / signedness / byte order are
  nevertheless decoded everywhere.
- **Features the agent never calls** — 8070/8071, per-key lighting, 1C00, 6500, several sensor and
  gaming features are implemented in the device-I/O layer but have no caller, so their unnamed fields
  cannot be bound from usage. Each such note says so in an "Agent usage" section.
- **CID names** — the agent has no CID → name table; only button-number → CID and a few system
  action CIDs are hard-coded ([11-buttons-mapping.md](11-buttons-mapping.md)).
- **The Windows build** — the downloaded file contains only the WiX Burn online loader, not the product itself.
- **Transport** — resolved in [08-transport-enums.md](08-transport-enums.md) and
  [09-transport-tail.md](09-transport-tail.md); open: where the Centurion device config entries come from.

All the bit-packing code of the report handlers is decoded; there is no "mysterious" NEON packing left in the
protocol (section 5).

---

## Appendix: tools and sources

- `tools/readvm.py` — reads bytes at a VM address from the Mach-O (`__DATA` constants); `tools/carve_protos.py` — the old partial protobuf carver; `tools/extract_protos.py` — reads all 84 descriptor tables and writes the complete schema set to [`../proto/`](../proto/).
- Detailed notes: [00-index.md](00-index.md) (catalog + links), [01-transport.md](01-transport.md),
  [03-transport-deep.md](03-transport-deep.md), [02-feature-functions.md](02-feature-functions.md),
  [hidpp10.md](hidpp10.md), [features/](features/), [08-transport-enums.md](08-transport-enums.md),
  [09-transport-tail.md](09-transport-tail.md).
- Settings → HID++ (what the agent actually sends): [10-lighting-mapping.md](10-lighting-mapping.md),
  [11-buttons-mapping.md](11-buttons-mapping.md), [12-pointer-mapping.md](12-pointer-mapping.md),
  [13-receiver-pairing.md](13-receiver-pairing.md), [14-core-battery-dfu.md](14-core-battery-dfu.md).
- Application layer (not the wire): [04-ui-mapping.md](04-ui-mapping.md) (Electron IPC),
  [05-protobuf.md](05-protobuf.md), [07-design.md](07-design.md).
