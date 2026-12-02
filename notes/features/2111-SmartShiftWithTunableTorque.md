# 0x2111 SmartShiftWithTunableTorque

Class: `devio::Feature2111SmartShiftWithTunableTorque` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetCapabilities

Request: no parameters.

Response (the minimum length is checked as ≥4 bytes, but byte 4 is also read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 → has_tunable_torque (`bool*`); the other bits are not read | — |
| 1 | 1 | auto_disengage_default (`Byte*`) | — |
| 2 | 1 | default_tunable_torque (`Byte*`) | — |
| 3 | 1 | max_force (`Byte*`) | — |
| 4 | 1 | byte 4 (`Byte*`) — the agent passes NULL, never read | — |

Names [asm]: `devio_feature_xsmartshift::read_capabilities` @ 0x1009940c8 calls
`GetCapabilities(&b0, &b1, &b2, &b3, NULL)` and logs them as
`has_tunable_torque: %d, auto_disangage_default: %d, default_tunable_torque: %d, max_force: %d`
(spelling as in the agent).

Note: the length check `< 4` only skips the first 4 bytes, whereas byte 4 (the fifth) is also read
when its pointer is non-null; since the agent always passes NULL for it, this has no effect in practice [asm].

## Function 1 — GetRatchetControlMode

Request: no parameters.

Response (needs at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (`unsigned int&` argument, no name) | — |
| 1 | 1 | byte 1 (`Byte&` argument) | — |
| 2 | 1 | byte 2 (`Byte&` argument) | — |

## Function 2 — SetRatchetControlMode

Request (3 bytes; arguments `Byte param_2`, `Byte param_3`, `Byte param_4`, unnamed in the code):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_2 | — |
| 1 | 1 | param_3 | — |
| 2 | 1 | param_4 | — |

Response (needs at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (`unsigned int&` argument) | — |
| 1 | 1 | byte 1 (`Byte&` argument) | — |
| 2 | 1 | byte 2 (`Byte&` argument) | — |

## Notifications

The class has neither `onFeatureReport` nor `onUnexpectedResponse` — there are no notifications.
