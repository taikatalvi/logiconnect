# 0x8137 ConfigurationProfiles

Class: `devio::Feature8137ConfigurationProfiles` (synchronous, calls via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getInfo

Synchronous call `+0x18`, func 0 (the call's last argument = 1 — caching). No parameters. At least 2 bytes of response are required.
Signature: `getInfo(uint8_t* profileCount, uint8_t*, std::vector<ProfileInfo>*)`.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `profileCount` — number of profiles (name from the trace string `profileCount is nullptr`) | — |
| 1 | 1 | byte 1 (into the second `uint8_t*`; by its use in `setProfileName` — the upper bound on the profile name length [?]) | — |
| 2 + i | 1 | profile i: bit 0 and bit 1 are unpacked into two `ProfileInfo` fields (no names in the code) | — |

There are `profileCount` `ProfileInfo` records, one byte each; only bit 0 (field 0) and bit 1 (field 1) are read.

## Function 1 — getStatus

Synchronous call `+0x18`, func 1. No parameters. At least 2 bytes of response are required.
Output — `IIFeature8137ConfigurationProfiles::Status`.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 of `Status` (copied as is; no name in the code) | — |
| 1 | 1 | boolean flag (`byte 1 != 0`; no name in the code) | — |

## Function 2 — setProfile

Synchronous call `+0x18`, func 2. Argument `uchar` (profile index).

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | profile index | — |

The device response is not decoded. On success the class additionally publishes a local event `IIFeature8137ConfigurationProfiles::Event` (carrying the same index and the value 1) — this is not data from the device.

## Function 3 — getProfileName

Synchronous call `+0x18`, func 3. Argument `uchar` (profile index).
Output — `IIFeature8137ConfigurationProfiles::Profile`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | profile index | — |

Response (at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | profile index (echo; the requested index is placed into the output, the response byte is not read) | — |
| 1 | 1 | `nameLength` — name length | — |
| 2 | nameLength | profile name (string; copied byte by byte) | — |

## Function 4 — setProfileName

Synchronous call `+0x18`, func 4. Arguments `uchar` (profile index) and `std::string` (name).
Before sending, a virtual call to slot `+0xb0` is made with the signature `getInfo(&profileCount, &byte1, &vector)` (see function 0): the index must be `<= profileCount`, and the name length is limited by byte 1 from getInfo.

Request (nameLength + 2 bytes, buffer zeroed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | profile index | — |
| 1 | 1 | `nameLength` — name length (truncated to the bound from getInfo) | — |
| 2 | nameLength | profile name (string bytes) | — |

Response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 10049f92c

Only the event with number 0 is handled (when `param_1 != 0` it returns). At least 2 bytes are required. The first 2 bytes are copied as is (without a byte swap) and `IIFeature8137ConfigurationProfiles::Event` is published.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | bytes 0–1 (no field name in the code) | little-endian (raw copy) |
