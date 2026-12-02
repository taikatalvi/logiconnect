# 0x1990 IlluminationLight

Class: `devio::Feature1990IlluminationLight` (synchronous). Source:.

Synchronous calls go through vtable slot `+0x18`. Offsets — from byte 4 of the packet.
All 16-bit brightness/color-temperature values are sent big-endian (the reorderings
`v>>8 | v<<8` are visible).

Function numbers (match notes/02): many public methods are wrappers over the common
helpers `getControlInfo` / `getControlLevels` / `setControlLevels`, to which the function number
is passed as a parameter.

## Function 0 — GetIllumination

Request: no parameters. Response (at least 1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | illumination (bool, byte != 0) | — |

## Function 1 — SetIllumination

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | illumination (bool) | — |

Response: not decoded.

## Functions 2 and 7 — getControlInfo (GetBrightnessInfo = 2, GetColorTemperatureInfo = 7)

`getControlInfo` accepts only functions 2 and 7. Request: no parameters.

Response (at least 8 bytes), structure `ControlInfo`:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | bit 0 | flag0 (ControlInfo+4) [?] | — |
| 0 | bit 1 | flag1 (ControlInfo+9) [?] | — |
| 0 | bit 2 | flag2 (ControlInfo+5) [?] | — |
| 0 | bit 3 | flag3 (ControlInfo+0xb) [?] | — |
| 1 | 2 | value0 | big-endian |
| 3 | 2 | value1 | big-endian |
| 5 | 2 | value2 | big-endian |
| 7 | 4 bits (0–3) | value3 | — |

## Function 3 — GetBrightness

Request: no parameters. Response (at least 2 bytes):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | brightness (uint16) | big-endian |

## Function 4 — SetBrightness

Request (2 bytes):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | brightness (uint16) | big-endian |

Response: not decoded.

## Functions 5 and 10 — getControlLevels (GetBrightnessLevels = 5, GetColorTemperatureLevels = 10)

## Functions 6 and 11 — setControlLevels (SetBrightnessLevels = 6, SetColorTemperatureLevels = 11)

Multi-packet exchange of a levels list (`ControlLevels`) — see "Not decoded".

## Function 6 — ResetBrightnessLevels / Function 11 — ResetColorTemperatureLevels

Request (16-byte buffer, the rest zeros):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | levelType = 2 (reset to defaults) [?] | — |

Response: not decoded. (`ResetBrightnessLevels` sends function 6, `ResetColorTemperatureLevels` — function 11.)

## Function 8 — GetColorTemperature

Request: no parameters. Response (at least 2 bytes):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | colorTemperature (uint16) | big-endian |

## Function 9 — SetColorTemperature

Request (2 bytes):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | colorTemperature (uint16) | big-endian |

Response: not decoded.

## Function 12 (0xc) — GetBrightnessEffectiveMax

Request: no parameters. Response (at least 2 bytes):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | effectiveMax (uint16) | big-endian |

## Notifications

`onFeatureReport(event, data)` — a jump table by event number (`event < 5`, at least
2 bytes of payload needed). The specific event handlers are not decoded (see below).

`onUnexpectedResponse(func, swid, data)` — trace `onUnexpectedResponse(func=%d, swid=0x%x)`;
only `func` (param_2) and `swid` (param_3) are placed into the `Report` structure. The payload bytes
are not decoded in this case.

## Not decoded

- `getControlLevels` (functions 5/10) and `setControlLevels` (functions 6/11): a multi-packet exchange of
 a `ControlLevels` levels list. The packet is a 16-byte buffer; in the `setControlLevels` request
 byte 0 = `count << 5`, byte 1 = `(total >> 1 & 0xf) | (index << 4)`, then up to 7 uint16 values
 big-endian in bytes 2,4,6,8,10,12,14; for `levelType == 1` there is a separate short form
 (byte 0 = 1, three uint16 big-endian). The `getControlLevels` response (at least 16 bytes) is parsed
 by a similar paged loop. The exact page/field semantics cannot be reliably derived from the code.
- `onFeatureReport`: jump table `DAT_102974e7f` → `UNK_100381430` for events 0–4;
 the handler bodies were not read.

## Agent usage (2026-12)

`logi::devices::feature_1990_illumination_light::on_set_light_settings_handler` @ 1009e9efc maps
`logi.protocol.illumination_light.Settings` [asm]:
- `brightness` (uint32, truncated to u16) → `_set_brightness` → function 4 SetBrightness (u16 BE);
- `temperature` (uint32, truncated to u16) → `_set_color_temperature` → function 9 SetColorTemperature (u16 BE);
- `on` → `_set_illumination` → function 1 SetIllumination;
- `preset_name` / `webcam_sync` stay in the agent.
Each setter is skipped when the value equals the cached one. The ControlInfo flag bits and
`levelType` were not seen consumed by the agent, so they stay [?]. Note: in `ControlInfo` the four
u16 values are at struct offsets 0/2/4/6 and the four flags at struct offsets 8/9/10/11 [code].
