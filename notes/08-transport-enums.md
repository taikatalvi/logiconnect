# devio transport enums, protocol probing, HID collections

Supplements `03-transport-deep.md` (which already named `FeatureProtocol`,
`TransportProtocol`, `DeviceInterface` and outlined `probe_protocol`). New here:

- the full `BusType` table with names (closes "type 5 not identified": 5 = Accessory),
  plus the `ProtocolType` and `DeviceType` tables;
- the VLP `ProtocolCapabilities` continuation (closes that "not decoded" item);
- confirmation that `targetsw` has no effect (closes that "not decoded" item);
- usage page / usage → report ID → `DeviceInterface` / max payload in
  `MacOSDevice::getHidProperties` (closes the `01-transport.md` item).

Markers: **[code]** — read from code; **[?]** — not verified.

## 1. Enum value tables [code]

Every value below comes from the name tables used by the `devio::operator<<` /
`*_name()` stringifiers (pointer arrays in `__const`, indexed by the enum value).

| Stringifier | Table | Index base |
|---|---|---|
| `operator<<(ostream&, BusType const&)` @ 1001daedc | 0x102e5c550 | 0 |
| `operator<<(ostream&, DeviceType const&)` @ 1001daff4 | 0x102e5c8f8 | 1 |
| `operator<<(ostream&, ProtocolType const&)` @ 1001db080 | 0x102e5c960 | 1 |
| `operator<<(ostream&, FeatureProtocol const&)` @ 1001db10c | 0x102e5c9e0 | 1 |
| `transport_protocol_name(TransportProtocol const&)` @ 1001db16c | 0x102e5ca08 | 0 |
| `device_interface_name(DeviceInterface const&)` @ 1001db1f0 | 0x102e5ca20 | 1 |

Out-of-range values print `Unknown` (`Unknown Feature Protocol` for `FeatureProtocol`).

### FeatureProtocol

| Value | Name | Notes |
|---|---|---|
| 1 | Combined | |
| 2 | HID++ 1.0 | ping control byte at offset 4 |
| 3 | HID++ 2.0 | ping control byte at offset 6; probed with TargetSw |
| 4 | Centurion++ | |
| 5 | VLP | report ID 0x13, root feature is 0x0102; probed with ProtocolCapabilities |

This fills in the "Protocol (enum)" column of the ping table in `01-transport.md`:
3 = HID++ 2.0, 5 = VLP, "others" = HID++ 1.0 / Centurion++ / Combined.
`Feature::createFeatureCommand` picks report ID 0x13 for VLP features and 0x10/0x11 otherwise.

### DeviceInterface

| Value | Name | Report IDs (see §3) |
|---|---|---|
| 1 | NotVLP | 0x10 / 0x11 / 0x12 |
| 2 | NormalVLP | from the HID descriptor (loopback: 0x13) |
| 3 | ExtendedVLP | from the HID descriptor (loopback: 0x14) |

`Device::feature_payload_per_packet(DeviceInterface)` looks up the maximum payload
stored per interface by `MacOSDevice::set_report_id_type_payload`.

### BusType

| Value | Name | Returned by |
|---|---|---|
| 0 | USB | `MacOSDevice` (default / transport string not Bluetooth) |
| 1 | Unifying | `UnifyingDevice::bus_type` (constant) |
| 2 | Bluetooth | `MacOSDevice` (transport `"Bluetooth"`, or PID `0xBxxx` when the transport is empty); `BtSerialDevice` (constant) |
| 3 | BLE | `MacOSDevice` (transport `"Bluetooth Low Energy"` / `"BluetoothLowEnergy"`); `BleppDevice` (constant) |
| 4 | BLEpp | no constant return found [?] |
| 5 | Accessory | `AccessoryDevice::bus_type` (constant) |

So the "type 5" for which Centurion drops the report ID (`03-transport-deep.md`) is
**Accessory**. `BleppDevice` reports 3 (BLE), not 4. `Device::bus_type` returns the
cached field `+0xc68`; `PairingDevice` returns field `+0x4a8`; `AdapterDevice` and
`CombinerDevice` forward to the wrapped device.

### TransportProtocol

| Value | Name | Returned by |
|---|---|---|
| 0 | Unknown | |
| 1 | HID++ | `IIHardwareDevice`, `BleppDevice` |
| 2 | Centurion | `Centurion0003SubdevicePlain`, `BtSerialDevice` |

`MacOSDevice::transport_protocol` returns field `+0x3f8`, set by `getHidProperties`
(Centurion when the PID/usage matches the Centurion table).

### ProtocolType (receiver / radio link)

| Value | Name | Value | Name |
|---|---|---|---|
| 1 | Bluetooth | 9 | Gothard |
| 2 | TwentySevenMhz | 10 | DaggerRom |
| 3 | Quad | 11 | UnifyingV2 |
| 4 | EQuad | 12 | LightSpeed1 |
| 5 | DfuLite | 13 | LightSpeed2 |
| 6 | EQuadLite | 14 | LightSpeed2LLPM |
| 7 | EQuadHighReportRate | 15 | LightSpeed2CA |
| 8 | EQuadGamepad | 16 | BlePro |

### DeviceType

| Value | Name | Value | Name |
|---|---|---|---|
| 1 | Keyboard | 8 | Trackball |
| 2 | Mouse | 9 | Touchpad |
| 3 | Numpad | 10 | Tablet |
| 4 | Presenter | 11 | Gamepad |
| 5 | SpeakerPhone | 12 | Joystick |
| 6 | Unknown | 13 | Dial |
| 7 | RemoteControl | | |

## 2. `Device::probe_protocol(FeatureProtocol)` @ 1000db2fc [code]

Three branches by the requested protocol:

**HID++ 1.0, Centurion++, Combined (1, 2, 4)** — no I/O. Creates the root feature 0x0000
at index 0 with that protocol (`FeatureMap::set_feature_at_index(0, 0, root, proto)`),
calls `FeatureMap::add_probed_protocol(proto)` and resolves immediately.

**HID++ 2.0 (3) — "TargetSw probe"**:

1. Creates root 0x0000 and calls `Feature0000Root::TargetSw()` (vtable `+0x18`).
2. Request: root (index 0), function 1, parameters `00 00 00`.
3. Response parsing (`TargetSw()::$_0` @ 1002c00bc): parameter byte 0 → `protocol`,
   byte 1 → `targetsw` (`TargetSwResponse` = `{u8 protocol; u32 targetsw at +4}`).
4. Continuation `$_1` (`then_impl` @ 10015edb8) only calls `get()` on the result, then
   registers root at index 0 with protocol 3 and adds the probed protocol.

So TargetSw is a **HID++ 1.0 vs 2.0 discriminator** (the future label is literally
`process TargetSw results (HPP1 vs HPP2)`): a successful reply means HID++ 2.0, an
error reply (`0x8F`) or a timeout fails the future, and the probe fails. **The values of
`protocol` and `targetsw` are only logged** (`TargetSw() -> protocol = %d, targetsw = %d`) and
have no effect on later device behavior. The sync wrapper
`TargetSw(Byte*, TargetSwBitValue*)` @ 1002bbcd8 exposes them but no caller of it was found.

**VLP (5) — "ProtocolCapabilities probe"**:

1. Creates root **0x0102** (`create_feature(0x102, index 0, …, 5)`) and calls
   `Feature0102Root::ProtocolCapabilities` (function 1, empty request).
2. Continuation (`then_impl` @ 10015dbe4) logs `got major = %u, availableMemory = %u`,
   registers root 0x0102 at index 0 with protocol 5, adds the probed protocol.
3. `major`, `minor` and `availableMemory` are **not stored** — they are logged and dropped.

Failure paths in all branches throw `DevioExceptionFailure`:
`probe_protocol cannot create root feature` / `load_feature_root cannot cast root feature`.

## 3. HID collections → report IDs → interface (`MacOSDevice::getHidProperties`) [code]

The collection is selected by vendor usage page; the usage value says which report it carries.

**Usage page 0xFF00 — "legacy HID++ device"**

| Usage | Report ID | Max payload | Interface |
|---|---|---|---|
| 0x01 | 0x10 | 6 | NotVLP |
| 0x02 | 0x11 | 19 | NotVLP |

**Usage page 0xFF43 — "modern HID++ device"** (usage is a bit per report kind)

| Usage | Report ID | Max payload | Interface |
|---|---|---|---|
| 0x01 | 0x10 | 6 | NotVLP |
| 0x02 | 0x11 | 19 | NotVLP |
| 0x04 | 0x12 | 63 | NotVLP |
| 0x08 | from descriptor element data | from descriptor | NormalVLP |
| 0x10 | from descriptor element data | from descriptor | ExtendedVLP |

For 0x08/0x10 the report ID and output size come from
`get_report_info_from_element_data()` (keyed by usage page + usage). A single collection
that carries several report kinds is handled by testing the usage bits in order.

Special cases:

- PID `0x5800` uses the legacy collection (`using legacy HID++ collection for special pid 0x5800`).
- `VLP_LOOPBACK` (debug flag): registers 0x13 → NormalVLP, payload 31, and
  0x14 → ExtendedVLP, payload 4094.
- Centurion devices are matched by a PID + usage table; the report ID comes from the element
  data, and `transport_protocol` is set to Centurion (2).

Max payload is a per-interface maximum: each call keeps
`max(old, new)` for the interface.

## Still open

- `BusType` 4 (BLEpp): no producer found in the bus classes.
- Meaning of the individual `targetsw` bits (not interpreted anywhere in the agent).
- Centurion: control byte formula in `CenturionTransport::write`, field `+0x3b0`, the "more" bit.
- `set_vlp_response` (VLP reassembly) and the BLE bus (`BleppBus`).
