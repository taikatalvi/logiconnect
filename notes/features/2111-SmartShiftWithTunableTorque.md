# 0x2111 SmartShiftWithTunableTorque

Class: `devio::Feature2111SmartShiftWithTunableTorque` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetCapabilities

Request: no parameters.

Response (the minimum length is checked as ≥4 bytes, but byte 4 is also read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 → boolean (`bool* param_1 = byte0 & 1` argument); the other bits are not read | — |
| 1 | 1 | byte 1 (`Byte&` argument, no name) | — |
| 2 | 1 | byte 2 (`Byte&` argument) | — |
| 3 | 1 | byte 3 (`Byte&` argument) | — |
| 4 | 1 | byte 4 (`Byte&` argument) | — |

Note: the length check `< 4` only skips the first 4 bytes, whereas byte 4 (the fifth) is also read — if the response is exactly 4 bytes, the fifth byte is unreliable [?].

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
