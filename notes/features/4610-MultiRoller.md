# 0x4610 MultiRoller

Class: `devio::Feature4610MultiRoller` (asynchronous). All methods send the command via vtable `+0x38`, and the response is decoded in lambdas.
The function numbers match `notes/02-feature-functions.md`.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The lambdas throw `DevioExceptionCommandResponseTooShort` on insufficient length. The member names of the structures (`Roller`, `RollerSettings`, `GetCapabilitiesResponse`, etc.) are absent in the devio code; they are bound below from the log strings and usage in the agent's higher layer `logi::devices::feature_4610_multi_roller` [asm/code].

## Function 0 — getCapabilities

Async `+0x38`, func 0. No parameters. Promise `GetCapabilitiesResponse`.
Lambda @ 10041fc2c — at least 1 byte required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | number of rollers (stored at this+0x288, used as the loop bound; log `capabilities initialized: %d rollers`) [asm] | — |
| 0 | bit 4 | flag — not read by the agent [?] | — |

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
| 0 | 1 | increments [asm: log `roller %d: increments=%d, ratchet_increments=%d`, `_initialize_capabilities` @ 0x100a90bc8] | — |
| 1 | 1 | ratchet_increments [asm: same log] | — |
| 2 | bits 0–3 | field — not logged/used [?] | — |
| 2 | bit 4 | flag — not logged/used [?] | — |
| 3 | 1 | byte field — not logged/used [?] | — |
| 4 | 1 | byte field — not logged/used [?] | — |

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
| 0 | bit 0 | ReportingMode (`byte0 & 1`): 0 = native, 1 = diverted (protobuf `RollerMode.ReportingMode NATIVE=0, DIVERTED=1`) [code] | — |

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
| 1 | bit 0 | direction: 0 = normal, 1 = inverted | — |
| 2 | 1 | increments_per_rotation_conf | — |
| 3 | 1 | ratchets_per_increment_conf | — |

(Bytes 2 and 3 are placed into adjacent structure fields; in the `setRollerSettings` request these same two bytes are copied as a single 16-bit word.)
Names [asm]: `_initialize_settings` @ 0x100a91340 logs `RollerSettings` bytes 0/1/2 as
`direction=%d, increments_per_rotation_conf=%d, ratchets_per_increment_conf=%d`; direction values
from protobuf `RollerSettings.Direction NORMAL=0, INVERTED=1` [code].

## Function 5 — setRollerSettings

Async `+0x38`, func 5. Arguments `(unsigned char const& rollerId, RollerSettings const&)`.
Request (4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | rollerId (`& 0xf`) | — |
| 1 | 1 | direction (`RollerSettings[0] == 1` → inverted) | — |
| 2 | 1 | increments_per_rotation_conf (`RollerSettings[1]`) | — |
| 3 | 1 | ratchets_per_increment_conf (`RollerSettings[2]`) | — |

Promise `RollerSettingsResponse`. Lambda @ 100426130 — decoding is identical to getRollerSettings (at least 4 bytes, same offsets/fields).

## Notifications

### onFeatureReport(event, data) @ 10041db30

Publishes `IIFeature4610MultiRoller::RotationEvent`. Trace: `Event::onRotationEvent, invalid event packet size %d bytes`. Condition: `event == 0` and length ≥ 2 bytes. Bytes 2–5 are read only when the length is ≥ 6.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bits 0–3 | roller_id | — |
| 1 | 1 | delta (signed) | — |
| 2 | 4 | timestamp (unsigned), only if the packet length is ≥ 6 | big-endian (full byte swap) |

Names [code]: consumer `feature_4610_multi_roller::onRotationEvent(unsigned char, signed char, unsigned int)`
with log `onRotationEvent: roller_id=%d, delta=%d, timestamp=%u`.

## Not decoded

- getCapabilities bit 4 and getRollerCapabilities bytes 2–4 — not used by the agent.
