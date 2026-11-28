# 0x1F20 ADCMeasurement

Class: `devio::Feature1F20ADCMeasurement` (synchronous). Calls through vtable slot `+0x18`, the function number is the second argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Functions 3 and 4 are available only at feature version ≥ 4 (`this+0x110`, see `hasExtendedSettings`).

## Function 0 — GetDeviceState

Signature: `GetDeviceState(DeviceState&, int param)`. The request is sent only if `(param & 0xF0) == 0`.

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | low nibble of param (`param & 0xF`) — selector [?] | — |

Response (at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | measured value (ADC) | big-endian |
| 2 | bit 0 | flag → DeviceState[3] [?] | — |
| 2 | bit 1 | flag → DeviceState[2] [?] | — |
| 2 | bit 2 | flag → DeviceState[4] [?] | — |
| 2 | bit 3 | flag → DeviceState[5] [?] | — |

## Function 1 — GetNvSleepTimeout

Request: no parameters (empty vector).

Response (at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | timeout | — |

## Function 2 — SetNvSleepTimeout

Signature: `SetNvSleepTimeout(uchar)`. The response is not parsed.

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | timeout | — |

## Function 3 — GetExtendedSettings

Only at feature version ≥ 4. Request: no parameters.

Response (at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | SettingsFlags (whole byte) | — |
| 1 | bit 0 | setting value — read only if bit 0 of byte 0 is set [?] | — |

## Function 4 — SetExtendedSetting

Signature: `SetExtendedSetting(SettingsFlags param_2, uchar param_3)`. Only at version ≥ 4.
The command is sent only if `param_2 == 1`. The response is not parsed.

Request (2-byte buffer, zeroed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | 1 (setting identifier = value of `param_2`) [?] | — |
| 1 | 1 | value (`param_3`) | — |

## Notifications — onFeatureReport

`onFeatureReport(int event, vector<Byte>)`: only event **0** is handled, at a length ≥ 4 bytes.
Publishes `IIFeature1F20ADCMeasurement::Report`. The structure matches the response of function 0:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | measured value (ADC) | big-endian |
| 2 | bit 0 | flag [?] | — |
| 2 | bit 1 | flag [?] | — |
| 2 | bit 2 | flag [?] | — |
| 2 | bit 3 | flag [?] | — |

## Not decoded

- `hasExtendedSettings` — a local helper (`version ≥ 4`), not a command.
- `cacheFeatureVersion`, `version`, destructors are skipped (per the task rules).
