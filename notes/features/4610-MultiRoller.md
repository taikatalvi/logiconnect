# 0x4610 MultiRoller

Class: `devio::Feature4610MultiRoller` (asynchronous). All methods send the command via vtable `+0x38`, and the response is decoded in lambdas.
The function numbers match `notes/02-feature-functions.md`.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The lambdas throw `DevioExceptionCommandResponseTooShort` on insufficient length. The member names of the structures (`Roller`, `RollerSettings`, `GetCapabilitiesResponse`, etc.) are absent in the code; only the enum types (`ReportingMode`) and `rollerId` from the signatures are named.

## Function 0 — getCapabilities

Async `+0x38`, func 0. No parameters. Promise `GetCapabilitiesResponse`.
Lambda @ 10041fc2c — at least 1 byte required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | number (number of rollers [?]) | — |
| 0 | bit 4 | flag [?] | — |

## Function 1 — getRollerCapabilities

Async `+0x38`, func 1. Argument `unsigned char const& rollerId`.
Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rollerId (low 4 bits) | — |

Promise `Roller`. Lambda @ 100421408 — at least 5 bytes required. `rollerId` in the event is taken from the request argument, not from the response.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte field [?] | — |
| 1 | 1 | byte field [?] | — |
| 2 | bits 0–3 | field [?] | — |
| 2 | bit 4 | flag [?] | — |
| 3 | 1 | byte field [?] | — |
| 4 | 1 | byte field [?] | — |

## Function 2 — getMode

Async `+0x38`, func 2. Argument `unsigned char const& rollerId`.
Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rollerId (low 4 bits) | — |

Promise `ReportingMode`. Lambda @ 100422c14 — at least 1 byte required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bit 0 | ReportingMode (`byte0 & 1`) | — |

## Function 3 — setMode

Async `+0x38`, func 3. Arguments `(unsigned char const& rollerId, ReportingMode const&)`.
Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rollerId (low 4 bits) | — |
| 1 | bit 0 | ReportingMode (`& 1`) | — |

Promise `void`. Lambda @ 100423b00 — the response is not decoded (only a success check).

## Function 4 — getRollerSettings

Async `+0x38`, func 4. Argument `unsigned char const& rollerId`.
Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rollerId (low 4 bits) | — |

Promise `RollerSettingsResponse`. Lambda @ 1004251fc — at least 4 bytes required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | rollerId | — |
| 1 | bit 0 | flag [?] | — |
| 2 | 2 | 16-bit value [?] | direct copy (no swapping) |

(Bytes 2 and 3 are placed into adjacent structure fields; in the `setRollerSettings` request these same two bytes are copied as a single 16-bit word.)

## Function 5 — setRollerSettings

Async `+0x38`, func 5. Arguments `(unsigned char const& rollerId, RollerSettings const&)`.
Request (4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | rollerId (`& 0xf`) | — |
| 1 | 1 | flag (`RollerSettings[0] == 1`) [?] | — |
| 2 | 2 | 16-bit value (`RollerSettings[1..2]`) [?] | direct copy (no swapping) |

Promise `RollerSettingsResponse`. Lambda @ 100426130 — decoding is identical to getRollerSettings (at least 4 bytes, same offsets/fields).

## Notifications

### onFeatureReport(event, data) @ 10041db30

Publishes `IIFeature4610MultiRoller::RotationEvent`. Trace: `Event::onRotationEvent, invalid event packet size %d bytes`. Condition: `event == 0` and length ≥ 2 bytes. Bytes 2–5 are read only when the length is ≥ 6.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | rollerId [?] | — |
| 1 | 1 | byte field [?] | — |
| 2 | 4 | 32-bit value (rotation delta [?]), only if the packet length is ≥ 6 | big-endian (full byte swap) |

## Not decoded

- The mapping of the read bytes to the member names of the `Roller`, `RollerSettings`, `GetCapabilitiesResponse`, `RollerSettingsResponse`, `RotationEvent` structures — the names are absent in the code.
