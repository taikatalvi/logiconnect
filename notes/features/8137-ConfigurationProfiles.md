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
| 1 | 1 | maximum profile-name length (into the second `uint8_t*`; `setProfileName` @ 1004a09bc returns false without sending when `name.size() > byte1`) [asm] | — |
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
Before sending, a virtual call to slot `+0xb0` is made with the signature `getInfo(&profileCount, &byte1, &vector)` (see function 0): the index must be `<= profileCount` (`csel ... lo` on `profileCount < index`), and a name longer than byte 1 from getInfo makes the call fail without sending anything (it is not truncated) [asm].

Request (nameLength + 2 bytes, buffer zeroed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | profile index | — |
| 1 | 1 | `nameLength` — name length (must not exceed the bound from getInfo) | — |
| 2 | nameLength | profile name (string bytes) | — |

Response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 10049f92c

Only the event with number 0 is handled (when `param_1 != 0` it returns). At least 2 bytes are required. The first 2 bytes are copied as is (without a byte swap) and `IIFeature8137ConfigurationProfiles::Event` is published. Trace string: `IFeature8137ConfigurationProfiles::Report::OnStatusChanged`; handler signature `Event::*(unsigned char, unsigned char)` [code]. These are therefore two separate bytes, not a u16, and the event carries the same two bytes as `getStatus`. `setProfile` publishes the same event locally as `(index, 1)`, so byte 0 is the profile index [code, by that use]; byte 1 is the second `Status` byte (name not in the code).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | profile index (see above) | — |
| 1 | 1 | status byte (`setProfile` uses 1; name not in the code) | — |
