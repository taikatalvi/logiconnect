# 0x1004 UnifiedBattery

Class: `devio::Feature1004UnifiedBattery` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

Several functions read the feature version through vtable slot `+0x78`, which is
`devio::Feature::version()` [asm] (vtable address point = `vtable for ...` + 0x18, after the
virtual-base offset, offset-to-top and typeinfo words; the
slot list was read from `vtable for devio::Feature0001FeatureSet`, which shares the `devio::Feature`
base). The version decides which response bytes are read and the minimum length.

## Function 0 — GetCapabilities

Request: no parameters [code].

Response. Minimum: 2 bytes at version ≤ 2, 3 bytes at version ≥ 3 [code].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | supportedLevels | — |
| 1 | 1 | capabilities | — |
| 2 | 1 | third field (uint) — read only at version ≥ 3, otherwise 0 | — |

Field names come from the argument types (`SupportedLevels`, `Capabilities`). The third argument
is a plain `unsigned int*`; the binary gives it no name [?]. The agent's battery consumer
(`logi::devices::feature_1004_unified_battery_status`) never calls GetCapabilities [asm], so the
bit meanings of `supportedLevels`/`capabilities` are not visible in this binary [?].

## Function 1 — GetStatus

Request: no parameters [code].

Response minimum length by feature version [asm] (table @ 0x1029656a0, 8-byte entries):

| Version | Minimum bytes |
|---|---|
| 0–3 | 4 |
| 4 | 5 |
| ≥ 5 | 6 |

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | state of charge, percent (first argument, `unsigned int*`) | — |
| 1 | 1 (bit field) | batteryLevel (see below) | — |
| 2 | 1 | chargingStatus (whole byte, no mask) | — |
| 3 | 1 | externalPowerStatus (whole byte, no mask) | — |
| 4 | 1 | fastChargingStatus — read only at version ≥ 4, otherwise 0 | — |
| 5 | 1 | removableBatteryStatus — read only at version ≥ 5, otherwise 0 | — |

Byte 0 is a percentage: the consumer converts it to float and uses it as the battery percent,
and fires `/low_battery/notify` when it is ≤ 30 [asm] (see "Consumer" below). The binary does not
name the argument; "state of charge" is a descriptive name.

Decoding of byte 1 into `batteryLevel` in GetStatus [code]:

| Condition | batteryLevel value |
|---|---|
| bit 0 set | 0 |
| else bit 1 set | 1 |
| else bit 2 set | 2 |
| else bit 3 set | 3 |
| no bit 0–3 set | output left unchanged |

Field names come from the argument types (`BatteryLevel`, `ChargingStatus`, `ExternalPowerStatus`,
`FastChargingStatus`, `RemovableBatteryStatus`).

## Function 2 — ShowBatteryStatus

Request: no parameters. The response is not parsed.

## Notifications — onFeatureReport (@ 0x10031ea84)

Only event 0 is handled (`event != 0` → ignored). There is no minimum-length check: bytes 0–5
are read directly [asm]. Unlike GetStatus, the notification path does **not** look at the
feature version: bytes 4 and 5 are always read [asm].

| Event | Data offset | Size | Field | Decoding [asm] |
|---|---|---|---|---|
| 0 | 0 | 1 | state of charge (percent) | whole byte |
| 0 | 1 | 1 | batteryLevel | bit 0 → 0, else bit 1 → 1, else bit 2 → 2, else **3** (bit 3 is not tested) |
| 0 | 2 | 1 | chargingStatus | `& 0x07` |
| 0 | 3 | 1 | externalPowerStatus | `& 0x07` |
| 0 | 4 | 1 | fastChargingStatus | `& 0x01` |
| 0 | 5 | 1 | removableBatteryStatus | `& 0x01` |
| others | — | — | ignored | — |

The masks come from the 8-byte constant at 0x102964e48 = halfwords `0x0007, 0x0007, 0x0001, 0x0001`,
applied to bytes 2–5 after widening each byte to 16 bits [asm]. The resulting six 32-bit values are
stored as `{soc, level, charging, external, fast, removable}` and passed in that order to
`IIFeature1004UnifiedBattery::BatteryStatus::onBatteryStatus(unsigned, BatteryLevel, ChargingStatus,
ExternalPowerStatus, FastChargingStatus, RemovableBatteryStatus)` through
`Producer<IIFeature1004UnifiedBattery::BatteryStatus>` [asm] (closure @ 0x100320b3c loads
`w1..w6` from +0x18..+0x2c).

## Consumer — how the agent interprets the values [asm]

`logi::devices::feature_1004_unified_battery_status`:

- `_current_battery()` @ 0x1009b3fd8 calls GetStatus(soc, level, charging, external). If
  `chargingStatus == 4` the read is treated as a failure and no state is produced.
- `onBatteryStatus(...)` @ 0x1009b4638 handles notifications. It ignores a notification whose
  **first argument (soc) equals 4** — by comparison with `_current_battery` this looks like a
  check meant for `chargingStatus == 4`, but the machine code compares the soc register [asm];
  a client should not copy this.
- Both build the same battery state:

| Output | Source |
|---|---|
| percentage (float) | soc byte |
| charging (bool) | `chargingStatus == 1` |
| constant `true` flag | always 1 (meaning not named) [?] |
| critical (bool) | `batteryLevel == 0` |
| approximate percent from level | table @ 0x1029e6580: level 0 → 15, 1 → 30, 2 → 50, 3 → 100; level > 3 → 0 |

- `/battery/%s/state` and `/battery/state/changed` are published; `/low_battery/notify` is sent
  when soc ≤ 30 (`cmp #0x1e; b.hi skip`) and either the stored percent changed or more than
  86400 s passed since the last report.
- `externalPowerStatus`, `fastChargingStatus` and `removableBatteryStatus` are not used by this
  consumer.

So, from the agent's code: chargingStatus 1 = charging, 4 = error/invalid; batteryLevel
0 = critical, 1 = low, 2 = good, 3 = full (names inferred from the 15/30/50/100 mapping and the
`critical` flag; the binary has no level name strings [?]). Values 0, 2, 3 of chargingStatus are not
distinguished by the agent [?].

## Not decoded

- Names/bits of `supportedLevels`, `capabilities` and the third GetCapabilities byte (unused by the agent).
- The meaning of the constant `true` flag in the battery state.
