# Application protobuf model

This is the application's data/IPC layer, **not** the HID++ wire. The HID++ wire works its own way
(see `01-transport.md`); protobuf is not used here — IPC goes over JSON frames
(see `04-ui-mapping.md`).

## Type catalog

The full list of message and enum names (990 of them), extracted from the binary's strings, is in
[`_protobuf_types.txt`](_protobuf_types.txt). It shows the whole data model: `accounts`,
`applications`, `audio`, `devices`, `macros`, `profiles_v2`, `firmware_lighting`,
`integrations`, `presentation`, `siminput`, `settings_backup`, `touchpad`, `wireless`, etc.

## Decoded descriptors

The `FileDescriptorProto`s embedded in the agent were pulled by the script
[`tools/carve_protos.py`](../tools/carve_protos.py) and decoded with `protoc` into
`proto_decoded/*.fdp.txt`. The method is partial: for most files only the
header could be extracted (name, package, imports); with message bodies, `applications`, `offer`,
and `multiroller` decoded (their `.fdp.txt` contain `message_type`/`field` with real field names).
The remaining `.fdp.txt` are useful only for their header and dependency list.

That older method is superseded by the complete extraction below; `proto_decoded/` is kept only
for history.

## Complete schema set (`proto/`)

All **84** embedded `.proto` files are now recovered in full into [`proto/`](../proto), laid out by
their original import paths (`proto/logi/protocol/devices.proto`, `proto/google/protobuf/any.proto`,
...), so `protoc -I proto` compiles the whole tree as-is.

Method ([`tools/extract_protos.py`](../tools/extract_protos.py), usage
`extract_protos.py <binary> <out_dir> [--raw]`): protobuf's generated C++ code keeps one static
`DescriptorTable` per `.proto` file, exported in the symbol table as
`_descriptor_table_<mangled path>` (e.g. `_descriptor_table_logi_2fprotocol_2fdevices_2eproto`).
The script parses the Mach-O symbol table, reads `size` (offset 4) and the `descriptor` pointer
(offset 8) straight from each struct in the data segment (decoding dyld chained-fixup pointers),
cross-checks the pointer against the matching `descriptor_table_protodef_*` symbol, parses each blob
as `google.protobuf.FileDescriptorProto` and renders it back to `.proto` source: messages and
nested types, fields with numbers/types/labels, `oneof`s, `map<>`s, proto3 `optional`, enums with
values, field/enum options (e.g. `deprecated`), packages and imports. No length guessing is needed,
so there are no truncated files.

Verification: the rendered tree was recompiled with `protoc` and every resulting descriptor compared
with the original blob — all 84 are identical (up to the declaration order of synthetic map-entry
types). Every one of the 990 names in `_protobuf_types.txt` is present; the recovered set has 1591
message/enum types in total (string carving missed nested ones).

Contents: 7 bundled `google/protobuf/*` well-known types, 8 files under `logi/common_protocol/`
(packages `logi.protocol`, `logi.protocol.api`, `.installer`, `.updates`, `.manifest`, `.settings`,
...), 68 under `logi/protocol/` (one package each, `logi.protocol.<file>`, except `offer.proto` ->
`logi.protocol.offer_redemption`) and `schema/radial_menu.proto` (`logi.radial_menu.protocol`).
All Logitech files are proto3; none declare `service`s (RPC routing is by verb + path in
`logi.protocol.Message`, see `logi/common_protocol/message.proto`).

Files most relevant to device settings:

| File | Key messages |
|---|---|
| `logi/protocol/devices.proto` | `Device.Info` (id, pid, state, connection type, capabilities, `battery_status`, firmware), `Device.BatteryStatus` (`state_of_charge`, `ChargingStatus`), `Capabilities`, `DeviceButtonMap`/`SpecialKeyUsage` (slot_id -> control_id, divert type) |
| `logi/protocol/mouse.proto` | `Dpi` (`State`, `Table` levels/default/shift, `Info.Range`, `Shift`), SmartShift/scroll-wheel settings |
| `logi/protocol/backlight.proto` | `Settings`, `BacklightLevel`, `BacklightDuration`, `HandDetectionSettings`, `Backlight.*` |
| `logi/protocol/firmware_lighting.proto`, `lighting_support.proto` | `Effect` (oneof of fixed/breathing/cycle/wave/ripple/custom params), `Zone.Type`, `PerKey.Type`, power saving, battery warning |
| `logi/protocol/profiles_v2.proto` | `Profile`, `Assignment` (slot_id -> card), `Card`, defaults and macro assignment refs |
| `logi/protocol/unified_profiles.proto` | `Configuration` (`map<string, AssignmentData> assignments`), activities |
| `logi/protocol/keyboard.proto`, `touchpad.proto`, `haptics.proto`, `crown.proto`, `multiroller.proto`, `onboard_profiles.proto` | per-device-class settings |
