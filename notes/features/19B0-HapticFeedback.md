# 0x19B0 HapticFeedback

Class: `devio::Feature19B0HapticFeedback` (asynchronous). Higher-level consumers:
`logi::devices::feature_19b0_haptic_feedback` and `logi::devices::feature_x19b0_haptic_feedback`
(the "x" variant is the unified-profiles version; both read the device the same way).

Requests are sent through vtable slot `+0x38` (`&resp, this, <func>, &params, <flag>,...`). The function
numbers are visible directly in the calls and match notes/02. Response parsing is in lambdas.
Offsets — from byte 4 of the packet.

The UI-side messages are in `logi.protocol.haptics` (see `../12-pointer-mapping.md` for the
settings → bytes mapping).

## Function 0 — getCapabilities

Request: no parameters (the 5th argument of the `+0x38` call is 1 here, 0 in the other methods;
by analogy with the synchronous classes this is the "cacheable" flag [?]).

Response (`GetCapabilitiesResponse`, at least 8 bytes; shorter replies are zero-padded). Byte 0 is
not read. The consumer stores the struct at `feature_19b0_haptic_feedback+0x218`.

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | bit 3 | waveform-info-event capability [asm]: `play_haptic_waveform` (`0x100a0818c`) reads it and, if 0, forces `enable_waveform_info_event = false` ("Waveform info events requested but not supported by device") | — |
| 1 | bits 0–2 | three more capability flags; no reader in the agent [?] (candidates by order in `HapticCapabilities`: power-save, stop-waveform, get-playing-waveform — not confirmed) | — |
| 2 | 1 | haptic levels format [code]: 0 → `AllLevels`; 1 → `SpecificLevels`, and the parser then fills the level list with the constants **25, 50, 75, 100** (`0x10038aa34`, constants at `0x102975900`) | — |
| 3 | 1 | stored as u32 at `+0x240`; no reader found [?] (possibly the default haptic level) | — |
| 4..7 | 4 | supported-waveform bitmap, **big-endian u32**: bit N set ⇒ waveform id N supported [asm] | big-endian |

Bitmap details [asm] (`_set_supported_waveforms` `0x100a07624` builds an
`unordered_map<HapticWaveFormId,bool>` at `+0x278`): byte 7 bits 0–7 → ids 0–7; byte 6 bits 0–7 →
ids 8–15; byte 5 bits 0–3 → ids 16–19; byte 4 bit 3 → id 27. No other bits are read.
`play_haptic_waveform` refuses an id whose map entry is false ("Failed to play waveform with id:
%d … because it is not supported").

## Function 1 — getHapticConfig

Request: no parameters.

Response (`HapticConfigResponse`, at least 2 bytes):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | bit 0 | haptics enabled → `HapticConfig.is_haptics_enabled` [asm] | — |
| 0 | bit 1 | power-save enabled → `HapticConfig.is_power_save_enabled` [asm] | — |
| 1 | 1 | current haptic level → `HapticConfig.current_haptic_level` [asm] | — |

Mapping confirmed in `on_haptic_config_handler` (`0x1009fedd0`): the three values are copied into
the protobuf fields at +0x10, +0x11, +0x14 and cached at `+0x260/+0x261/+0x264`.

## Function 2 — setHapticConfig

Signature `setHapticConfig(HapticConfiguration&, int&)` [code]. `HapticConfiguration` is two bools.

Request (2-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | bit 0 | haptics enabled (`HapticConfig.is_haptics_enabled`) [asm] | — |
| 0 | bit 1 | power-save enabled (`HapticConfig.is_power_save_enabled`) [asm] | — |
| 1 | 1 | haptic level (`HapticConfig.current_haptic_level`, low byte) [asm] | — |

The error string at the call site names the three arguments in this order: "Failed to set haptic
config(haptic_enabled: %d, power_save_enabled: %d, haptic_level: %d)". When the level changes the
agent plays the waveform named `square` from the device haptic config as a preview [asm].

Response: the same parsing as function 1.

## Function 3 — getHapticInfo

Request: no parameters.

Response (`GetHapticInfoResponse`, at least 2 bytes needed; padded with zeros if insufficient):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | hapticInfo — most likely the same haptic status byte as event 0 (0 = enabled) [?] | — |

## Function 4 — playHapticWaveForm

Signature `playHapticWaveForm(HapticWaveFormId&, bool)` [code].

Request (2-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | HapticWaveFormId — the UI's `PlayWaveFormRequest.waveform_id` is passed through unchanged [asm] (ids in `../12-pointer-mapping.md`) | — |
| 1 | 1 | enable waveform-info event (event 1 reports playback progress); forced to 0 when capability byte 1 bit 3 is clear [asm] | — |

In `on_play_waveform_handler` (`0x1009ffab0`) the bool is not taken from the UI request: it is the
result of `has_breathing_exercise_capability()` ("enhanced single waveform playback"), otherwise 0
[asm].

Response (`PlayHapticWaveFormResponse`, at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | waveform id (echo) [?] by analogy with function 6 | — |
| 1 | 1 | play status (`PlayWaveFormStatus`: 0 started, 1 ignored in the protobuf) [?] | — |

## Function 5 — stopHapticWaveForm

Request: no parameters. Response: the lambda does not decode the payload.

## Function 6 — getPlayingWaveForm

Request: no parameters.

Response (`GetPlayingWaveFormResponse`, at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | waveform id [asm] | — |
| 1 | 1 | running status [asm] | — |

Order confirmed by `on_get_playing_waveform_handler` (`0x100a02128`), which logs "Waveform ID: %d,
Running Status: %d" from bytes 0 and 1. The protobuf enum `WaveformRunningStatus` is 0 none,
1 software waveform, 2 device waveform, 255 unknown; that the wire byte uses the same numbers is
not shown [?].

## Notifications

`onFeatureReport(event, data)` (needs ≥ 2 bytes of payload) [code]:

| Event | Handler | Payload | Order |
|---|---|---|---|
| 0 | `Report::onHapticInfoEvent(HapticReport)` | byte 0 = haptic status | — |
| 1 | `Report::onWaveformInfoEvent(HapticWaveFormReport)` | byte 0 = waveform id, byte 1 = running status | — |

The mapping comes from the trace names passed to `Producer::produce` in each branch
("Feature19B0HapticFeedback::Report::onWaveformInfoEvent" in the `param_1 == 1` branch) and from
the bind vtables (`0x102e82cf0` HapticReport, `0x102e82db0` HapticWaveFormReport) [code].

Event 0 consumer (`onHapticInfoEvent` `0x100a097cc`) [asm]: stores the byte at `+0x268`, reports
"haptics enabled" to analytics when the byte is 0, and broadcasts `Haptics.HapticStatusResponse`
with the byte as `haptic_status` (protobuf: 0 `HAPTIC_ENABLED`, 1 `HAPTIC_DISABLED`).
