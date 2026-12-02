# 0x1F20 ADCMeasurement

Class: `devio::Feature1F20ADCMeasurement` (synchronous). Calls through vtable slot `+0x18`, the function number is the second argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Functions 3 and 4 are available only at feature version ≥ 4 (`this+0x110`, see `hasExtendedSettings`).

## Function 0 — GetDeviceState

Signature: `GetDeviceState(DeviceState&, int param)`. The request is sent only if `(param & 0xF0) == 0`.

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | low nibble of param (`param & 0xF`). The only caller in the agent (`feature_1f20_adc_measurement::_state` @ 0x100a4f448) passes 0 [asm]; the meaning of other values is not visible [?] | — |

Response (at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | measured value (ADC) | big-endian |
| 2 | bit 0 | flag → DeviceState[3]; not used by the agent's consumer [?] | — |
| 2 | bit 1 | flag → DeviceState[2]; the consumer copies it into byte 4 of `logi::devices::Battery_State` (`devio_to_state` @ 0x100a4fd2c) [asm]; name not visible [?] | — |
| 2 | bit 2 | flag → DeviceState[4]; the consumer sets byte 6 of `Battery_State` only if this flag and an agent-side setting (`+0x1c9`, also copied to byte 5) are both set [asm]; name not visible [?] | — |
| 2 | bit 3 | flag → DeviceState[5]; not used by the agent's consumer [?] | — |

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

- The names of the four status flags (byte 2 bits 0–3): only the consumer's use of bits 1 and 2 is known.
  The agent's consumer passes the ADC value (bytes 0–1) as the low 16 bits of `Battery_State`.

- `hasExtendedSettings` — a local helper (`version ≥ 4`), not a command.
- `cacheFeatureVersion`, `version`, destructors are skipped (per the task rules).
