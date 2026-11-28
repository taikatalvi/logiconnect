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

An honest limitation: reliably extracting all ~50 proto files with this method did not work — the binary
search for the blob boundary breaks off at the import list. The full name catalog (above) compensates for this
at the "what exists at all" level, but without field numbers for the undecoded files.
