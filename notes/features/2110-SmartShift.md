# 0x2110 SmartShift

Class: `devio::Feature2110SmartShift` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

Function mapping (from the code): `GetRatchetControlMode` → function 0, `SetRatchetControlMode` → function 1. In `notes/02-feature-functions.md` both `Set*`/`GetCapabilities` are marked `?`; here the function number of `SetRatchetControlMode` is clarified as 1 (see below), and `GetCapabilities` is a stub with no command.

## Function 0 — GetRatchetControlMode

Request: no parameters.

Response (needs at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (`unsigned int&` argument, no name in the code) | — |
| 1 | 1 | byte 1 (`Byte&` argument, no name in the code) | — |

## Function 1 — SetRatchetControlMode

Request (2 bytes; arguments `Byte param_2`, `Byte param_3`, unnamed in the code):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_2 | — |
| 1 | 1 | param_3 | — |

Response (needs at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 (`unsigned int&` argument) | — |
| 1 | 1 | byte 1 (`Byte&` argument) | — |

## Notifications

The class has neither `onFeatureReport` nor `onUnexpectedResponse` — there are no notifications.

## Not decoded

- `GetCapabilities(bool*, Byte*, Byte*, Byte*, Byte*)` @ 1003e415c — a stub body `return 0;`, the device is not queried (no command is sent). The function number cannot be determined.
