# 10. Lighting: settings → HID++ bytes

How the agent turns lighting/backlight settings (JSON from the UI, protobuf messages on the
router) into HID++ feature calls. Markers: [code] = read from the agent's code at a known
function address, [asm] = read from machine code instructions, [?] = not verified.

## 1. Which lighting features the agent actually drives

The agent's higher layer obtains a feature with `devio::IIDevice::feature<devio::IFeatureXXXX>()`.
Among lighting features that template is instantiated **only** for 0x1300, 0x1981, 0x1982, 0x1983
and 0x1990 [asm]. For 0x18A1, 0x8070, 0x8071, 0x807A, 0x807B, 0x8080, 0x8081, 0x8088 and 0x8090 the
only machine-code reference to their interface `typeinfo` is the class's own static initializer [asm]:
the devio classes are compiled in, but **no setting is translated into their calls** in this
macOS build.

Consequences:
- There is **no effect-name → effect-ID table** for 0x8070/0x8071 in the agent. Effect IDs there are
  device-reported (0x8070 `GetZoneEffectInfo` bytes 2–3, matched by `SetZoneEffect`/`SetEffect`) [code].
- The protobuf `logi.protocol.firmware_lighting` schema (below) exists, but its `Effect` messages are
  only used for power-consumption estimates (`battery_power_block`, `wireless.Power_Consumption_Update`)
  and onboard-profile directory copies [asm: callers of the `Effects` constructor]. They never reach
  a devio call. Its enum values are therefore protobuf values, **not** proven HID++ effect IDs [?].
- The `/lighting/%s/...` route strings (`brightness`, `power_saving`, `low_battery`, `custom/effects`,
  `firmware/effects`, `firmware/battery/warning`) are only referenced from static-initializer and
  analytics/permission tables [asm]; no handler that sends HID++ was found.

## 2. Backlight (0x1982, 0x1983, 0x1981) — bound end to end

### 2.1 Settings JSON / protobuf

Stored per-device settings (`settings::configs::Backlight`, nlohmann JSON) use these keys [code]:
`enabled`, `powerSave`, `backlightEffect` (read as **unsigned int**), `backlightLevel`
{`currentBlLevel`, `currentBlMode`}, `backlightDuration` {`bldHandsin`, `bldHandsout`,
`bldPowered`, `bldNotpowered`}. The router uses `logi.protocol.backlight` messages
(`Settings`, `Backlight.State/Level/Duration/Effect/Info/PowerMode`) — schema recovered from the
embedded descriptor.

### 2.2 Enumerations (protobuf values = wire bytes where noted)

`BacklightEffect` — **sent to the device as the byte value with no translation** [asm]:

| Value | Name |
|---|---|
| 0 | StaticEffect |
| 1 | NoneEffect |
| 2 | BreathingLightEffect |
| 3 | ContrastEffect |
| 4 | ReactionEffect |
| 5 | RandomEffect |
| 6 | WavesEffect |
| 255 | DoNotChangeTheCurrentEffect (the agent passes 0xFF when it rewrites config without touching the effect) |

`BacklightMode` — written into 0x1982 config byte 1 bits 3–5 as is [asm]:
0 BLModeNone, 1 BLModeAutomatic, 2 BLModeTemporaryManual, 3 BLModePermanentManual, 4 BLModeBasicManual.

HID++ `BacklightStatus` (0x1982 info byte 2, 0x1983 info byte 2, both events) → `Backlight.FirmwareStatus`
(table @ 1029e7a40) [asm]: 0 → SETTING_DISABLED(2), 1 → LOW_POWER(3), 2 → ENABLED(1),
3 → ALS_SATURATED(4), other → ENABLED. Reported level is forced to 0 unless the status byte is 2 (or > 3).

### 2.3 0x1982 Backlight

All writes are read-modify-write: function 0 GetBacklightConfig → patch → function 1
SetBacklightConfig(config, effect = 0xFF) [asm] (`logi::devices::feature_1982_backlight`).

| Setting (protobuf) | Function / byte (request of fn 1, from byte 4 of the packet) | Encoding |
|---|---|---|
| `Settings.enabled` / `Backlight.NewState.enabled` | fn 1 byte 0 bit 0 | bool |
| `Settings.power_save` | fn 1 byte 1 bit 2 | bool |
| `Backlight.Level.bl_mode` | fn 1 byte 1 bits 3–5 | `BacklightMode` |
| `Backlight.Level.bl_level` | fn 1 byte 3 (only when mode is 3 or 4) | u8 |
| `Backlight.Duration.bld_handsout` | fn 1 bytes 4–5 | u16, copied in host order (little-endian) [code] |
| `Backlight.Duration.bld_handsin` | fn 1 bytes 6–7 | u16 LE |
| `Backlight.Duration.bld_powered` | fn 1 bytes 8–9 | u16 LE |
| `Backlight.Duration.bld_notpowered` | fn 1 bytes 10–11 | u16 LE |
| `BacklightEffect` | backlight version ≥ 3: fn 3 byte 0; else fn 1 byte 2 | byte = enum value |
| byte 1 bits 0, 1 | preserved | [?] |

Response of fn 0 uses the same fields shifted: byte 0 bit 0, byte 1 bits 0–5, byte 2 = SupportedOptions
bits, byte 3 = effect-list bits (7 bits; not read by the agent's wrapper [?]), byte 5 = level,
bytes 6–13 = four u16 durations. The duration unit is not fixed by the code [?].

Function 2 GetBacklightInfo / event 0: byte 0 = [?] (unused by the agent), byte 1 = current level,
byte 2 = BacklightStatus, byte 3 = BacklightEffect [asm].

### 2.4 0x1983 KeyboardBacklight

`_set_backlight_settings(Settings)` @ 1009e2dec [asm]: GetBacklightConfig, then
SetBacklightConfig:

| Request byte | Value |
|---|---|
| 0–1 | `Settings.hand_detection.current_duration`, u16 big-endian |
| 2 bit 0 | `Settings.enabled` |
| 2 bits 1, 2 | preserved from the device [?] |
| 2 bit 3 | `Settings.hand_detection.enable_hand_detection` |

GetBacklightInfo / event 0: byte 0 [?], byte 1 = level, byte 2 = BacklightStatus [asm].
Capabilities (function 0, 4 bits) are not consumed by the settings path [?].

### 2.5 0x1981 KeyboardBacklight

Only the event is used: byte 0 = backlight level (0..100); the agent derives a notification level
`0 → 0; 1–25 → 3; 26–50 → 4; 51–75 → 5; 76–100 → 6; > 100 → 7` [asm]. Bytes 1–2 are ignored [?].
Get/SetBacklightDuration are never called by the agent [asm].

## 3. 0x1990 IlluminationLight (Litra-type lights)

`logi.protocol.illumination_light.Settings` {`on`, `temperature`, `brightness`, `preset_name`,
`webcam_sync`} → [asm]:

| Field | Call | Encoding |
|---|---|---|
| `brightness` | fn 4 SetBrightness | uint32 truncated to u16, big-endian |
| `temperature` | fn 9 SetColorTemperature | uint32 truncated to u16, big-endian |
| `on` | fn 1 SetIllumination | bool byte |

Each call is skipped when the value equals the cached one. `preset_name`/`webcam_sync` stay in the agent.

## 4. 0x1300 LEDControl

Constructor: enumerate LEDs (fn 0, fn 1); the LED whose type (GetLEDInfo byte 1) is 2 = DPI is
remembered by its index (byte 0). `set_dpi_led_state(on)` → fn 5
`[index, 0x00, on ? 0x02 : 0x01, 0,0, 0,0, 0,0]` (mode u16 BE: 0x0001 Off, 0x0002 On) [asm].

LED type: 1 Battery, 2 DPI, 3 Profile, 4 Logo, 5 Cosmetic. State/capability bits: 0x01 Off, 0x02 On,
0x04 Blink, 0x08 Traveling, 0x10 RampUp, 0x20 RampDown, 0x40 HeartBeat, 0x80 Breathing.
NV config: 1 AlwaysOff, 2 AlwaysOn, 3 None, 4 OnThenOff [asm].

## 5. Colour encoding (devio helpers)

`LedHelper` (used by 0x807A/0x807B): colours are `uint32 0x00RRGGBB`; RGB888 is packed on the wire
as R, G, B [asm]; Mono8 / Mono1 variants exist. 0x8070/0x8071/0x8081 take raw r, g, b bytes.

## 6. firmware_lighting / lighting_support schema (not wired to HID++)

Recovered from the embedded descriptor; listed for completeness — **not** proven wire values [?]:

- `firmware_lighting.Effect.Id`: 0 INVALID, 1 OFF, 2 FIXED, 3 CYCLE, 4 COLORWAVE, 5 BREATHING, 6 RIPPLE,
  7 CUSTOM, 8 KITT, 9 DECOMPOSITION.
- Params: Fixed{color}; Breathing{color, period_in_ms, intensity(float)}; ColorCycle{period_in_ms,
  intensity}; ColorWave{period_in_ms, direction, intensity}; Ripple{color, period_in_ms};
  Custom{slot, frame_rate, intensity, name, software_id}; Kitt{color, overlap, period_in_ms, bg_color,
  intensity}; Decomposition{period_in_ms, intensity}.
- `ColorWave.Direction`: 0 INVALID, 1 HORIZONTAL, 2 VERTICAL, 3 CENTER_OUT, 4 INWARD, 5 OUTWARD,
  6 REVERSE_HORIZONTAL, 7 REVERSE_VERTICAL, 8 CENTER_IN.
- `Battery.Effect`: 0 BREATHING, 1 BRANDING_BREATHING, 2 PRIMARY_BREATHING, 3 FIXED, 4 OFF.
- `Devio.Zone.Type`: 0 INVALID, 1 PRIMARY, 2 LOGO, 3 LEFT_SIDE, 4 RIGHT_SIDE, 5 COMBINED, 6–12 ZONAL_ONE..SEVEN,
  13 BATTERY, 14 DPI, 15 PROFILE, 16 COSMETIC. `Devio.PerKey.Type`: 0 INVALID, 1 HID_KEYBOARD,
  2 HID_CONSUMER, 3 G_KEY, 4 GENERIC_BUTTON, 5 LOGO, 6 KEYBOARD_OTHER.
- `lighting_support.Zone.Type` (bit mask): ZONE_ALL 1, PRIMARY 2, BRANDING 4, ONE..SEVEN 8..512,
  LEFT_SIDE 1024, RIGHT_SIDE 2048, COMBINED 5632. `Lighting.Mode.Control`: 0 FIRMWARE, 1 SOFTWARE,
  2 POWER_SAVING, 3 LOW_BATTERY, 4 EDITOR, 5 SLEEP, 6 TEST.

## 7. Still open

- 0x8070/0x8071 effect-ID ↔ name and parameter-blob layout: not in this agent [?].
- 0x1982 config byte 1 bits 0–1, info byte 0, SupportedOptions / effect-list bit names [?].
- 0x1983 config bits 1–2 and the 4 capability bits [?]; duration units for 0x1982/0x1983 [?].
- 0x1990 ControlInfo flags and the levels protocol [?].
- UI token (`EFFECT_NONE`, `BREATHING_`, `RAINBOW`, `BACKLIGHT_EFFECT_WAVE`) ↔ `BacklightEffect` value:
  plausible by name (e.g. WAVE ↔ WavesEffect = 6) but the UI-side conversion was not traced [?].
