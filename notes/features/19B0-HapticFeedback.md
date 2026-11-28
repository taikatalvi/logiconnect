# 0x19B0 HapticFeedback

Class: `devio::Feature19B0HapticFeedback` (asynchronous).

Requests are sent through vtable slot `+0x38` (`&resp, this, <func>, &params, <flag>,...`). The function
numbers are visible directly in the calls and match notes/02. Response parsing is in lambdas.
Offsets — from byte 4 of the packet.

## Function 0 — getCapabilities

Request: no parameters (the 5th argument of the `+0x38` call is 1 here, 0 in the other methods [?]).

Response (`GetCapabilitiesResponse`, at least 8 bytes needed). Byte 0 is not read:

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | bits 0–3 | 4 individual flags [?] | — |
| 2 | 1 | mode/enum (there is a switch over the value) [?] | — |
| 3 | 1 | count [?] | — |
| 4 | bit 3 | flag [?] | — |
| 5 | bits 0–3 | flags [?] | — |
| 6 | bits 0–7 | flags [?] | — |
| 7 | bits 0–7 | flags [?] | — |

All fields are capability bits/bytes; names cannot be derived from the code [?]. There is additional
processing of a list (vector), not put into the table.

## Function 1 — getHapticConfig

Request: no parameters.

Response (`HapticConfiguration`, at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | bit 0 | flag0 [?] | — |
| 0 | bit 1 | flag1 [?] | — |
| 1 | 1 | value [?] | — |

## Function 2 — setHapticConfig

Request (2-byte buffer), from `HapticConfiguration` (param) and an `int`:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | config: byte 0; bit 1 is set if the second configuration field != 0 [?] | — |
| 1 | 1 | int parameter (low byte) [?] | — |

Response: the same parsing as function 1 (byte0 bit0, byte0 bit1, byte1).

## Function 3 — getHapticInfo

Request: no parameters.

Response (`GetHapticInfoResponse`, at least 2 bytes needed; padded with zeros if insufficient):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | hapticInfo [?] | — |

## Function 4 — playHapticWaveForm

Request (2-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | HapticWaveFormId | — |
| 1 | 1 | bool (param_2) [?] | — |

Response (at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | [?] | — |
| 1 | 1 | [?] | — |

## Function 5 — stopHapticWaveForm

Request: no parameters. Response: the lambda does not decode the payload.

## Function 6 — getPlayingWaveForm

Request: no parameters.

Response (at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | waveFormId [?] | — |
| 1 | 1 | [?] | — |

## Notifications

`onFeatureReport(event, data)` — two events (`Report::onHapticInfoEvent`,
`Report::onWaveformInfoEvent`):

| Event | Payload | Order |
|---|---|---|
| 1 | byte 0, byte 1 | — |
| other (0) | byte 0 | — |

Which name corresponds to which event number is not unambiguously visible in the code [?].
