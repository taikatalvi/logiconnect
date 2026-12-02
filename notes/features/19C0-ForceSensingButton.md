# 0x19C0 ForceSensingButton

Class: `devio::Feature19C0ForceSensingButton` (asynchronous).

Requests are sent through vtable slot `+0x38` (`&resp, this, <func>, &params, <flag>,...`). The function
numbers are visible directly in the calls and match notes/02. Response parsing is in lambdas.
Offsets — from byte 4 of the packet. Pairs of value bytes are read big-endian
(`CONCAT11(hi,lo)` / shifts).

Field names below come from the consumer `logi::devices::feature_19C0_force_sensing_button`
(`_populate_capability` @ 0x1009f12f8, `map_level_to_force` @ 0x1009f37bc, `map_current_force_to_level`
@ 0x1009f36ec, request handlers in 0x1009f2000–0x1009f3400) and from the protobuf messages in
`logi/protocol/force_sensing.proto` (embedded descriptor): `ButtonForceSensingCapability` {1 button_index,
2 min_force, 3 default_force, 4 max_force, 5 high_force, 6 force_change_capability, 7 layer_config_capability,
8 num_thresholds, 9 default_l2_force}, `ButtonForceSensing` {1 button_index, 2 current_force},
`ButtonLayerConfig` {1 button_index, 2 layer1_enabled, 3 layer2_enabled} [code].

## Function 0 — getCapabilities

Request: no parameters (the 5th argument of the `+0x38` call = 1 [?]).

Response (`GetCapabilitiesResponse`, at least 2 bytes needed, padded with zeros if insufficient):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | number of force-sensing buttons — `_populate_capability` loops `buttonId = 0 .. n-1` calling getButtonCapabilities [asm] | — |

## Function 1 — getButtonCapabilities

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |

Response (`GetButtonCapabilitiesResponse`, at least 11 bytes are used — the buffer is zero-padded to 11; byte 0 is not read):

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | bit 0 | force-change capability (matches proto `force_change_capability`) [code] — not tested by the agent [?] | — |
| 1 | bit 1 | layer-config capability: gates every getLayerConfig/setLayerConfig call [asm] | — |
| 2 | 2 | default force: level 50 in the four-level model, and the base of the three-level model [asm] | big-endian |
| 4 | 2 | force for level 100 in the four-level model (max force) [asm] | big-endian |
| 6 | 2 | force for level 0 in the four-level model (min / lightest force) [asm] | big-endian |
| 8 | 1 | number of thresholds: if ≥ 2 and bit 1 above is set, the agent enables both layers by default (`setLayerConfig(button, 0x03)`, trace "Enabled 2 layers of pressure by default") [asm] | — |
| 9 | 2 | 16-bit value, stored but not used by the agent; by proto order likely `default_l2_force` [?] | big-endian |

In-memory struct (12 bytes) [code]: `bool f0; bool f1; u16 @2; u16 @4; u16 @6; u8 @8; u8 pad; u16 @10`.
The earlier "non-trivial packing" of bytes 8–10 is just this: byte 8 is a `u8`, bytes 9–10 are one big-endian `u16`.

Level ↔ force mapping (`map_level_to_force`; `Capabilities.haptic_force_model`: `FOUR_LEVELS`=0, `THREE_LEVELS`=1) [asm]:

| Model | Level 0 | Level 50 | Level 60 | Level 100 |
|---|---|---|---|---|
| FOUR_LEVELS (0) | `@6` | `@2` | `round(@2 × 1.2)` | `@4` |
| THREE_LEVELS (1) | `@2` | `trunc(@2 × 1.2)` | — | `trunc(@2 × 1.45)` |

Any other level maps to 0 (nothing is sent). The reverse mapping (`map_current_force_to_level`) returns 0/50/60/100
by equality with the same values and falls back to 50.

## Function 2 — getButtonConfig

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |

Response (`GetButtonConfigResponse`, at least 4 bytes needed, padded to 5):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | current force (compared against the level table to get `current_force` level) [asm] | big-endian |
| 2 | 2 | second value (the agent writes `force × 2.5` here, see function 3); not read back [asm] | big-endian |

## Function 3 — setButtonconfig

Request (5-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |
| 1 | 2 | force (from `map_level_to_force`) [asm] | big-endian |
| 3 | 2 | `(u16)trunc(force × 2.5)` — derived second threshold, meaning not named in the code [asm]; purpose [?] | big-endian |

The agent skips the call when the mapped force is 0 [asm].

Response (`SetButtonconfigResponse`, at least 5 bytes needed, padded to 6):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId → `ButtonForceSensing.button_index` [asm] | — |
| 1 | 2 | force now in effect → converted to `current_force` level [asm] | big-endian |
| 3 | 2 | second value (echo of request bytes 3–4) — not read [?] | big-endian |

## Function 4 — resetButtonConfig

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |

Response: the same parsing as function 2 (`GetButtonConfigResponse`: bytes 0–1 BE, bytes 2–3 BE).

## Function 5 — getLayerConfig

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId [asm] | — |

Response (`GetLayerConfigResponse`, at least 2 bytes needed; only byte 0 is read):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | layer config: bit 0 → `layer1_enabled`, bit 1 → `layer2_enabled` [asm] | — |

## Function 6 — setLayerConfig

Request (2-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId [asm] | — |
| 1 | 1 | layer config: bit 0 = layer1_enabled, bit 1 = layer2_enabled (`0x03` = both) [asm] | — |

Response (`SetLayerConfigResponse`, at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId → `button_index` [asm] | — |
| 1 | 1 | resulting layer config (bit 0 layer1, bit 1 layer2) [asm] | — |

(The 2 bytes are copied as one little-endian `u16` in memory; the consumer splits it back into byte 0 / byte 1.)

## Notifications

This class has no `onFeatureReport` / `onUnexpectedResponse`.
