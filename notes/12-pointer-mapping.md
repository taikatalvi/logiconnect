# 12 — Pointer, report-rate and haptic settings: UI → HID++ bytes

How the UI's settings (protobuf messages in `logi.protocol.mouse` and `logi.protocol.haptics`,
carried as JSON/protobuf over the agent's router) become HID++ requests. Markers: [code] = from
symbol/type names and the agent's code structure, [asm] = traced instruction by instruction in the
machine code, [?] = not confirmed.

## 1. Which features the agent actually drives

| Setting | Feature used by Options+ | Code |
|---|---|---|
| Pointer speed (slider) | **0x2205 PointerMotionScaling** if present, else **0x2201 AdjustableDPI** | `mouse_xmanager::_apply_pointer_speed` `0x100b4f834` [asm] |
| Precision mode (temporary slow pointer) | same path, with the slider forced to −1.0 | `mouse_xmanager::_toggle_precision_mode` `0x100b4fe9c` [asm] |
| DPI table from a profile | 0x2201 | `mouse_xmanager::_set_2201_dpi_table`, `feature_2201_adjustable_dpi::_set_dpi_table` `0x100a55178` [asm] |
| Haptics on/off, power save, level | 0x19B0 function 2 | `feature_19b0_haptic_feedback::on_haptic_config_handler` `0x1009fedd0` [asm] |
| Play / stop / query a waveform | 0x19B0 functions 4, 5, 6 | `on_play_waveform_handler` `0x1009ffab0`, `on_get_playing_waveform_handler` `0x100a02128` [asm] |
| Extended DPI (0x2202), report rate (0x8060/0x8061) | **not used** — the `devio` classes exist, but nothing outside `devio::` calls them | [code] |

So for 0x2202 and 0x8061 this binary only shows the wire layout (see `features/2202-…`,
`features/8061-…`); it does not show how a UI value would be encoded for them.

## 2. Pointer speed

### 2.1 UI input

`logi.protocol.mouse.Settings.pointer_speed` → `PointerSpeed.active` → `PointerSpeedValue`:

| Field | Type | Use |
|---|---|---|
| `value` | float | slider position **s ∈ [−1, 1]**; 0 = device default. Precision mode writes −1.0 (`0xBF800000`) [asm] |
| `high_resolution_sensor_active` | bool | selects the "sensor on" DPI range (2201 path) [asm] |
| `dpi_level` | uint32 | copied into the 2201 request byte `dpiLevel` [asm] |
| `advanced_sensor_active` | bool | selects the "advanced sensor" DPI range (2201 path) [asm] |

### 2.2 Common curve [asm]

Both paths use the same geometric interpolation between a default value `D` and an end point:

```
E      = (s < 0) ? MIN : MAX
result = round( pow(D, 1 − |s|) * powf(E, |s|) )      // round = nearest, ties away from zero
```

`s = 0` gives `D`, `s = +1` gives `MAX`, `s = −1` gives `MIN`. `pow` is double, `powf` is float;
the product is converted with `fcvtas` (round to nearest, ties away).

### 2.3 Path A — 0x2205 PointerMotionScaling (preferred)

- `MIN, D, MAX` come from the device capabilities message `PointerSpeedInfo`
  (`pointer_speed_min`, `pointer_speed_default`, `pointer_speed_max`) [asm].
- If the capabilities have no `PointerSpeedInfo`, the fallback is
  `logi::devices::shared::get_scale_ranges_for_f2205` (`0x101aa95fc`): **MIN = 32, D = 256,
  MAX = 768** [asm].
- The result is sent as **0x2205 function 1 `SetPointerScalingValue`, u16 big-endian** at
  request offset 0 [asm] (`0x1003fbc4c`: `strb w>>8` then `strb w`). It is only sent if it differs
  from the cached value.
- If the PointerSpeed message is absent, the agent calls `clear_value()` instead.

Example with the fallback range: s = 0.5 → round(256^0.5 × 768^0.5) = 443 → bytes `01 BB`.

### 2.4 Path B — 0x2201 AdjustableDPI (no 0x2205)

1. Range selection [asm], from the device's `Dpi.Info`:
   - `range` present → `MIN = range.min`, `MAX = range.max`, snapping step = `range.steps`;
   - else `levels` present → `MIN = levels[0]`, `MAX = levels[last]`, snapping to the list;
   - `D = Dpi.Info.default_dpi.value`.
   - If the device has a high-resolution sensor and `high_resolution_sensor_active` is set,
     `Dpi.Info.HighResolutionSensor.{min,max,default}_dpi_value_sensor_on` override (non-zero
     values only); if the device has the sensor but the flag is clear, the `_sensor_off` triple is
     used. Only when the device has no high-resolution sensor: with an advanced sensor and `advanced_sensor_active`, `AdvancedResolutionSensor.
     {min,max,default}_dpi_value` override.
   - If MIN, MAX or D is 0, nothing is sent.
2. `dpi = round(pow(D, 1−|s|) * powf(E, |s|))` (§2.2).
3. Snapping [asm]:
   - range: `dpi = MIN + floor((dpi − MIN + steps/2) / steps) * steps` (integer division,
     `steps/2` truncated);
   - list: the closest list entry (first one wins on a tie).
   - Result 0 → nothing is sent.
4. A one-entry `Dpi.Table` is built: `levels = [dpi]`, `default_dpi = shift_dpi = active_dpi = dpi`,
   `dpi_level = PointerSpeedValue.dpi_level`, and passed to
   `feature_2201_adjustable_dpi::set_dpi_table`.
5. `_set_dpi_table` [asm] finds `active_dpi` in `levels`, skips the call if dpi and level did not
   change, and otherwise calls `IFeature2201AdjustableDPI` slot `+0x30` =
   `SetSensorDPI(dpi, sensorIndex = 0, dpiLevel)` [code: slot order of the interface vtable].
6. Wire bytes (0x2201 function 3): `[0] sensorIndex = 0`, `[1..2] dpi` **u16 big-endian**,
   `[3] dpiLevel` (only when the feature version ≥ 2).

There is no extra scaling: the DPI number goes on the wire as is.

## 3. Report rate

The agent contains `logi.protocol.mouse.ReportRate { uint32 value }` and
`ReportRates { repeated uint32 rates }`, but no code that converts them to 0x8060/0x8061
requests [code]. The 0x8061 event payload is `(ConnectionType, ReportRate)` (one byte each)
[code]. The numeric encoding of `ReportRate` and of the `supportedReportRates` bit mask is not
visible in this binary [?].

## 4. Haptics (0x19B0)

### 4.1 Configuration — function 2 `setHapticConfig` [asm]

UI message `Haptics.HapticConfig`:

| UI field | Byte | Encoding |
|---|---|---|
| `is_haptics_enabled` | request byte 0 bit 0 | 1 = enabled |
| `is_power_save_enabled` | request byte 0 bit 1 | 1 = enabled |
| `current_haptic_level` | request byte 1 | low byte of the uint32, no scaling |

Function 1 (`getHapticConfig`) returns the same two bytes. The level is a number used directly;
when capabilities byte 2 = 1 (`SpecificLevels`) the agent offers exactly **25, 50, 75, 100**
(hard-coded in the capabilities parser [asm]); with `AllLevels` (byte 2 = 0) no list is built and
the allowed range is not visible in the agent [?]. When the level changes the agent plays the
waveform the device config calls `square` as a preview.

### 4.2 Waveform IDs — functions 4 and 6, event 1

`PlayWaveFormRequest.waveform_id` is passed through unchanged as the request byte 0 of
function 4 [asm]. The device advertises support in capabilities bytes 4..7 as a big-endian u32
bitmap, bit N = id N [asm]. The agent checks bits 0–19 and 27. Names (protobuf
`Haptics.WaveformId`; the agent has no other names for them):

| Id | Name | Id | Name |
|---|---|---|---|
| 0 | SHARP_STATE_CHANGE | 10 | FIREWORK |
| 1 | DAMP_STATE_CHANGE | 11 | MAD |
| 2 | SHARP_COLLISION | 12 | KNOCK |
| 3 | DAMP_COLLISION | 13 | JINGLE |
| 4 | SUBTLE_COLLISION | 14 | RINGING |
| 5 | HAPPY_ALERT | 15 | SIMPLE_BREATHING |
| 6 | ANGRY_ALERT | 16 | BOX_BREATHING |
| 7 | COMPLETED | 17 | BELLY_BREATHING |
| 8 | SQUARE | 18 | TIMER |
| 9 | WAVE | 19 | START_END_BREATHING_SIGNAL |
| 27 | (no name; capability byte 4 bit 3) [?] | 255 | NONE (protobuf only) |

Event names (`sharp_state_change`, …) used by haptic event sources are mapped to ids by the
per-device haptic config (`Config.HapticDeviceConfig.haptic_waveforms`: name → uint32), which is
loaded from data files, not from the binary.

Function 4 byte 1 ("send waveform-info events") is 1 only if the device has breathing-exercise
configuration and capability byte 1 bit 3 is set [asm].

### 4.3 Status bytes

- Event 0 / `HapticStatusResponse.haptic_status`: 0 = enabled, non-zero = disabled [asm].
- Function 6 and event 1: byte 0 = waveform id, byte 1 = running status [asm]. The protobuf enum
  is 0 none, 1 software, 2 device, 255 unknown; that the device uses these numbers is not shown [?].
