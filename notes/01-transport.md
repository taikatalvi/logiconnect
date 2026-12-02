# devio transport (Logi Options+ 2.9.1013853, agent, arm64)

Addresses are virtual addresses of the arm64 slice.

Marker status: **[code]** — read from the code, **[strings]** — inferred from log
strings, **[?]** — not verified.

## Layers

| Layer | Classes | Purpose |
|---|---|---|
| OS | `MacOSBus`, `MacOSDevice` | IOKit HID: enumeration, reports, Bluetooth |
| Bus | `UnifyingBus`/`UnifyingDevice`, `BleppBus`/`BleppDevice`, `AccessoryBus`, `BtSerialBus`, `CombinerBus` | receivers, BLE directly, accessories |
| Request | `DeviceRequest` | one request-response, matching, multi-packet |
| Device | `Device`, `FeatureMap` | protocol detection, feature table, SWID |
| Feature | `Feature`, `FeatureXXXXName` | command assembly, response parsing |
| HID++ 1.0 | `HPP10Command` | receiver registers, pairing, DFU |
| Centurion | `CenturionPacketLayer`, `CenturionTransport`, `Feature0003CentPPBridge` | separate protocol [?] |

## Command header — `Feature::createFeatureCommand` @ 1001dc9c0 [code]

```
byte 0  report ID  0x10, 0x11 or 0x13
byte 1  device idx 0xFF by default
byte 2  feature idx  field Feature+0x8c
byte 3  (function << 4) | SWID
byte 4+ parameters
```

- The report ID is chosen by the feature's protocol field (`Feature+0xa4`): value 5 gives `0x13`,
  the rest — `0x10`.
- If the resulting length at `0x10` is more than 7 bytes, the report ID changes to `0x11`.
- The SWID is taken by a virtual call on the device (vtable slot `+0xc0`).

## Device index [code]

- `0xFF` — the default value in the header.
- `UnifyingDevice::write` @ 1002af02c overwrites byte 1 with the value
  `(field +0x1c0) + 1`, i.e. the receiver slot number plus one.

## SWID [code + strings]

- `DeviceRequest::set_swid` @ 1001c9a74: the low 4 bits of byte 3.
- `Device::swid_with_update` changes the SWID (`changing swid from 0x%x to 0x%x`).
- On an unexpected response carrying our SWID, the library changes the SWID and sends a ping; responses with a foreign
  SWID are treated as responses from other software and ignored.

## Ping — `DeviceRequest::build_ping_request` @ 1001cea60 [code]

| Protocol (enum) | Report ID | Length | Byte 3 | Control data |
|---|---|---|---|---|
| 3 | 0x10 | 7 | `0x10 \| swid` | byte 6 |
| 5 | 0x13 | 12 | `0x20 \| swid` | bytes 4–11: value, +1, … +7 |
| others | 0x10 | 7 | `0x10 \| swid` | byte 4 |

Bytes 1–2 are always `FF 00`: the default device index and the root feature.
The `FeatureProtocol` value names are not yet mapped [?].

## Response matching — `DeviceRequest::matches_response` @ 1001c9a94 [code]

- Normal response: bytes 1, 2, 3 of the request and response match (`matchCmdHeader`).
- Response byte 2 = `0xFF` — HID++ 2.0 error: response bytes 3 and 4 equal request bytes 2 and 3.
- Response byte 2 = `0x8F` — HID++ 1.0 error: the same matching; additionally a response with
  device index 0 is accepted for a request with index `0xFF`.
- A request may carry a list of parameter offsets (`+0x68..+0x70`) that must also
  match in the response (`sendFeatureCommandWithMatch`).

## Long messages, report ID 0x13 — `DeviceRequest::next_command_packet` @ 1001ced28 [code]

After the 4-byte header comes a sequence byte, then the data:

```
bit 7 (0x80) first packet
bit 6 (0x40) last packet
bit 5 (0x20) ACK request, set on every packet (see 09-transport-tail.md)
bits 0–3 packet number (0 for the first)
```

The chunk size is request field `+0x138` (= output payload size − 4), the number of packets `+0x134`
(= ceil((command length − 4) / chunk)), both computed in `DeviceRequest::set_device_interface`
@ 1001cf03c. Response reassembly — `DeviceRequest::set_vlp_response` @ 1001ca018 — is decoded in
[09-transport-tail.md](09-transport-tail.md) §1 [code].

## Payload size [code]

`Device::feature_payload_per_packet(DeviceInterface)` — a lookup in a `std::map` by interface.
The map is filled by `MacOSDevice::set_report_id_type_payload`, taking the maximum over the interface's
report IDs from the HID descriptor.

## Not decoded

- Nothing left from the original list: Centurion framing, VLP reassembly, BusType 4 and the
  BLE bus (`BleppBus`) are covered in `03-transport-deep.md` and
  [09-transport-tail.md](09-transport-tail.md).

Resolved since: the `FeatureProtocol` / `DeviceInterface` / `BusType` values,
`Device::probe_protocol` in full, and the usage page / report ID → interface mapping —
see [08-transport-enums.md](08-transport-enums.md). In the ping table above, protocol 3 is
HID++ 2.0 and 5 is VLP.
