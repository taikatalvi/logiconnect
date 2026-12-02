# 0x1982 Backlight

Class: `devio::Feature1982Backlight` (synchronous). Source:.

Synchronous calls go through vtable slot `+0x18`. Offsets — from byte 4 of the packet.
Multi-byte configuration values are copied as `*(undefined2/4 *)` without byte reordering
— that is, little-endian (as they lie in the structures).

## Function 0 — GetBacklightConfig

Request: no parameters.

Response (at least 14 bytes needed). Three output structures: `Configuration`, `SupportedOptions`,
`BacklightEffectList`.

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | bit 0 | Configuration: config[0] | — |
| 1 | bit 0 | Configuration: config[1] | — |
| 1 | bit 1 | Configuration: config[2] | — |
| 1 | bit 2 | Configuration: config[3] | — |
| 1 | bits 3–5 | Configuration: config[4] (3 bits) | — |
| 2 | bits 0–7 | SupportedOptions (8 individual bits) | — |
| 3 | bits 0–6 | BacklightEffectList (7 individual bits) | — |
| 5 | 1 | Configuration: config[5] | — |
| 6 | 2 | Configuration: value | little-endian |
| 8 | 2 | Configuration: value | little-endian |
| 10 | 2 | Configuration: value | little-endian |
| 12 | 2 | Configuration: value | little-endian |

Byte 4 is not read. Field meanings from the agent's use (`logi::devices::feature_1982_backlight`) [asm]:

| Configuration field | Response bits | Meaning (protobuf `logi.protocol.backlight`) |
|---|---|---|
| config[0] | byte 0 bit 0 | backlight enabled (`Settings.enabled` / `Backlight.State`) |
| config[1] | byte 1 bit 0 | [?] — never touched by the agent |
| config[2] | byte 1 bit 1 | [?] — never touched by the agent |
| config[3] | byte 1 bit 2 | power save (`Settings.power_save`) |
| config[4] | byte 1 bits 3–5 | backlight mode = `BacklightMode` (0 None, 1 Automatic, 2 TemporaryManual, 3 PermanentManual, 4 BasicManual) |
| config[5] | byte 5 | manual backlight level (`Backlight.Level.bl_level`), written only when mode is 3 or 4 |
| u16 @6 | bytes 6–7 | duration `bld_handsout` |
| u16 @8 | bytes 8–9 | duration `bld_handsin` |
| u16 @10 | bytes 10–11 | duration `bld_powered` (written by the agent; its getter reads bytes 12–13 instead) |
| u16 @12 | bytes 12–13 | duration `bld_notpowered` |

The duration unit is not fixed by the code [?]. SupportedOptions (byte 2) and BacklightEffectList
(byte 3) are not read by the agent's backlight wrapper [?].

## Function 1 — SetBacklightConfig

Request (12-byte buffer), assembled from `Configuration` (param_1) and `BacklightEffect` (param_3):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | config[0] | — |
| 1 | 1 | packing: `(config[4]&7)<<3 \| config[1] \| config[2]<<1 \| config[3]<<2` | — |
| 2 | 1 | BacklightEffect | — |
| 3 | 1 | config[5] | — |
| 4 | 4 | configuration value | little-endian |
| 8 | 2 | configuration value | little-endian |
| 10 | 2 | configuration value | little-endian |

Response: not decoded.

## Function 2 — GetBacklightInfo

Request: no parameters.

Response (at least 12 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | Byte (param_1) [?] — never used by the agent | — |
| 1 | 1 | current backlight level (→ `Backlight.Info.level`) [asm] | — |
| 2 | 1 | BacklightStatus | — |
| 3 | 1 | BacklightEffect | — |
| 4 | 2 | BacklightDuration[0] | little-endian |
| 6 | 2 | BacklightDuration[1] | little-endian |
| 8 | 2 | BacklightDuration[2] | little-endian |
| 10 | 2 | BacklightDuration[3] | little-endian |

Byte 1 is the current level [asm]; byte 0 is unused by the agent and its name stays [?].

`BacklightStatus` (byte 2) → protobuf `Backlight.FirmwareStatus` (table @ 1029e7a40) [asm]:
0 → SETTING_DISABLED, 1 → LOW_POWER, 2 → ENABLED, 3 → ALS_SATURATED, any other → ENABLED.
The level is reported as 0 unless the status is 2 (or >3).

`BacklightEffect` (byte 3, also SetBacklightConfig byte 2 and SetBacklightEffect byte 0) is the
protobuf `logi.protocol.backlight.BacklightEffect` value cast to a byte with no table [asm]:
0 Static, 1 None, 2 BreathingLight, 3 Contrast, 4 Reaction, 5 Random, 6 Waves, 0xFF = do not change.

## Function 3 — SetBacklightEffect

Request (1-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | BacklightEffect | — |

Response: not decoded.

## Notifications

`onFeatureReport @ 10037adb8` (size=400). Event `Report::onBacklightInfoEvent`
(string `102bdbcc4`: `"Feature1982Backlight::Report::onBacklightInfoEvent"`).

Reception:
- The payload must be **at least 3 bytes** (check `end - begin < 3` → `errcode=2`,
 exit).
- Only `event_id == 0` (`param_1`) is accepted. Otherwise, with logging enabled, the
 trace `Received unsupported event_id = %d` and exit.

Payload parsing is purely scalar, with no NEON/reordering (the 0x8123 precedent is not about this code):

```c
uVar1 = **(undefined4 **)param_2; // one 32-bit load at offset 0
*(undefined4 *)(report + 0x18) = uVar1; // stored as is into Report
```

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | Byte (same as GetBacklightInfo byte 0) [asm] | — |
| 1 | 1 | current level [asm] | — |
| 2 | 1 | BacklightStatus [asm] | — |
| 3 | 1 | BacklightEffect [asm] | — |

Notes:
- Read as a single 32-bit word, but the report lambda (@ 10037cdac) splits it into four bytes
 `onBacklightInfoEvent(Byte, Byte, BacklightStatus, BacklightEffect)` [asm].
- Quirk: the presence of ≥3 bytes is checked, but 4 are read — the fourth byte may be beyond
 the boundary of the guaranteed data (over-read / extension in the code).
- Confirmed [asm]: the 4 bytes are the first 4 bytes of the `GetBacklightInfo` response
 (`Byte`, level, `BacklightStatus`, `BacklightEffect`); the agent maps them exactly as for function 2.
- The Report is created as a 0x20-byte object; the value is placed at offset `0x18` within it
 (not part of the HID++ packet layout, given for completeness).

## Agent usage (2026-12)

`logi::devices::feature_1982_backlight` (the protobuf-facing wrapper) does every write as
read-modify-write: GetBacklightConfig → patch fields → SetBacklightConfig(config, effect=0xFF) [asm]:
- `_set_backlight_state(bool)` @ 1009daa1c → config[0].
- `_set_backlight_power_save(bool)` @ 1009dad78 → config[3].
- `_set_backlight_level(Level)` @ 1009daf54 → config[4] = `bl_mode`; config[5] = `bl_level` only if `bl_mode` is 3 or 4.
- `_set_backlight_duration(Duration)` @ 1009db22c → the four u16 durations (handsout, handsin, powered, notpowered), each truncated from uint32.
- `_set_backlight_effect(BacklightEffect)` @ 1009db414 → if the cached backlight version (`this+0x280`) ≥ 3:
  function 3 SetBacklightEffect(byte); otherwise SetBacklightConfig(current config, effect byte).
See `../10-lighting-mapping.md`.
