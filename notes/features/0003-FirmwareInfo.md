# 0x0003 FirmwareInfo

Class: `devio::Feature0003FirmwareInfo` (asynchronous, plus synchronous variants).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

In the whole file there are exactly five places where a command is sent: slot `+0x38` with numbers 0, 1, 2
(asynchronous `GetEntityCount`, `GetFwInfo`, `GetDeviceSerialNumber`) and slot `+0x18` with
numbers 1 and 2 (synchronous `GetFwInfo`, `GetDeviceSerialNumber`). The remaining methods do not send their own
commands.

## Function 0 — GetEntityCount

Request: no parameters (empty vector).

Response (a short response is padded with zeros to 16 bytes):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | count — the number of entities |
| 1 | 4 | unitId, big-endian |
| 5 | 2 | transport, big-endian |
| 7 | 2 | pid1, big-endian |
| 9 | 2 | pid2, big-endian |
| 11 | 2 | pid3, big-endian |
| 13 | 1 | extendedModelId |
| 14 | 1 | capabilities |

Trace string: `GetEntityCount(*count, *unitId, *transport, pid1, pid2, pid3,
extendedModelId, capabilities = 0x%02x)`. Byte 13 as `extendedModelId` is confirmed by the
`GetExtendedModelId` lambda (it reads the same field of the result). Byte 14 is the last trace
argument `capabilities = 0x%02x` [asm]: at 0x1002d3ea0 byte 14 is loaded and stored as the eighth
vararg (`[sp+0x38]`) of the trace call at 0x1002d3f44.

Detail: if the device PID captured by the lambda, after `| 0x20`, equals `0xb362`
(that is, `0xb342` or `0xb362`), unitId is forcibly zeroed
(trace `zeroing unitId for pid 0x%04x`).

The helper `DecodeFwEntityCountResponse` reads from such a response only
byte 0 (count) and bytes 1–4 (big-endian, 32 bits).

The synchronous `GetEntityCount(uint* ×7, Cached)` waits for the asynchronous one and returns the first seven fields
in the table order (count … extendedModelId).

Derived methods (do not send a command, compute from the `GetEntityCount` result):

- `GetModelId` = `(transport << 16) | pid1`. If `transport == 0`, the value is taken from the
 device object (virtual call), not from the response.
- `GetFullModelId` (64 bits) = `(transport << 48) | (pid3 << 32) | (pid2 << 16) | pid1`;
 with `transport == 0` — also a fallback path through the device.
- `GetExtendedModelId` = byte 13.

## Function 1 — GetFwInfo

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | entity — the entity number |

Response (the synchronous variant requires at least 16 bytes; the asynchronous one pads to 16):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | fwType (in the asynchronous trace — `type`) |
| 1 | 3 | prefix — three characters; each is checked with `isprint`, a non-printable byte is replaced by a space `0x20` [asm] |
| 4 | 2 | bcdVersion, big-endian (in the string variants printed as 4 hex digits — `version`) |
| 6 | 2 | bcdBuild, big-endian (similarly — `build`) |
| 8 | 1 | flags: bit 0 — active; bit 1 and bit 2 — two more attributes (see below) |
| 9 | 7 | extra_data — copied as is |

Trace strings:
synchronous — `GetFwInfo(entity, *fwType, *prefix, *bcdVersion, *bcdBuild, *active, *extra_data)`;
asynchronous — `GetFwInfo(entity, *type, *prefix, *version, *build, *active, *invalid, *slot_id)`.

Flags of byte 8 [asm] (asynchronous lambda @ 0x1002d56b8, trace call at 0x1002d5af0):

| Bit | Name | Stored as |
|---|---|---|
| 0 | active | byte |
| 1 | invalid | byte |
| 2 | slot_id | 16-bit value (0 or 1) |

The three values are stored at consecutive stack slots and passed as the `*active`, `*invalid`,
`*slot_id` varargs of the trace, in that order.
`DecodeFwInfo` (the synchronous path) reads bit 0 as active and, as a separate output parameter
without a name — bit 2.

## Function 2 — GetDeviceSerialNumber

Request: no parameters.

Response (the synchronous variant requires at least 12 bytes; the asynchronous one pads to 16):

| Offset | Size | Field |
|---|---|---|
| 0 | 12 | serialNumber — 12 characters; each is checked for printability |

`decodeSerialNumber` (@ 0x1002d1bac) assembles a string from these 12 bytes: each byte is checked
with `isprint` and a non-printable byte is replaced by a space `0x20` [asm]. If **all 12** bytes are
non-printable, an empty string is returned instead [code]. Besides the string, the result contains the
raw 12 bytes.
Trace string: `GetDeviceSerialNumber(*serialNumber = %s)`.

## Notifications

There is no `onFeatureReport` in the class.

## Not decoded

Methods without own commands, the logic was not read (large bodies with chains of futures):

- `FindFwInfo`, `GetFwInfoString` (several overloads and lambdas), `StringFromFwInfoResponse`,
 `FwInfoString` — iterating over entities via `GetFwInfo` and assembling a string. From
 `StringFromFwInfoResponse` it is only visible that the string is concatenated from a decimal type,
 the value of bit 2 of byte 8, prefix, version and build in hex (4 digits each) and, depending on a flag, another
 8 hex digits of an additional number.
- `GetFwFormattedVersion` (overloads), `GetFwVersionInfo`, `FormatFwVersion`,
 `convertToBCDIfNeeded`, `toBCDString` — version formatting on the host side.
- (Resolved: non-printable characters in prefix and serialNumber are replaced by spaces; an
 all-non-printable serial number gives an empty string.)
