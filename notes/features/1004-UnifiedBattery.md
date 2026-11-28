# 0x1004 UnifiedBattery

Class: `devio::Feature1004UnifiedBattery` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

Several functions obtain the feature version via a virtual call (vtable slot `+0x78`) and use it
to decide which response bytes to read and what the minimum length is.

## Function 0 — GetCapabilities

Request: no parameters.

Response. Minimum: 2 bytes at version ≤ 2, 3 bytes at version ≥ 3.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | supportedLevels | — |
| 1 | 1 | capabilities | — |
| 2 | 1 | third field (uint) — read only at version ≥ 3, otherwise 0 | — |

Field names — from the argument types (`SupportedLevels`, `Capabilities`); the third argument
`unsigned int*` is unnamed [?].

## Function 1 — GetStatus

Request: no parameters.

Response. The minimum length is taken from a table by version (`DAT_1029656a0[version]` for
versions 0–4), at version ≥ 5 — 6 bytes.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | stateOfCharge [?] (argument `unsigned int*`, unnamed) | — |
| 1 | 1 (bitwise) | batteryLevel (see below) | — |
| 2 | 1 | chargingStatus | — |
| 3 | 1 | externalPowerStatus | — |
| 4 | 1 | fastChargingStatus — read only at version ≥ 4, otherwise 0 | — |
| 5 | 1 | removableBatteryStatus — read only at version ≥ 5, otherwise 0 | — |

Decoding of byte 1 into `batteryLevel` (priority of the low bits):

| Condition | batteryLevel value |
|---|---|
| bit 0 set | 0 |
| else bit 1 set | 1 |
| else bit 2 set | 2 |
| else bit 3 set | 3 |

Field names — from the argument types (`BatteryLevel`, `ChargingStatus`, `ExternalPowerStatus`,
`FastChargingStatus`, `RemovableBatteryStatus`).

## Function 2 — ShowBatteryStatus

Request: no parameters. The response is not parsed.

## Notifications — onFeatureReport

Only event 0 is handled (`param_1 != 0` → skip). There is no explicit minimum-length check
in this method [?]; bytes 0–5 are read.

| Event | Data | Size | Field | Byte order |
|---|---|---|---|---|
| 0 | 0 | 1 | stateOfCharge [?] | — |
| 0 | 1 | 1 (bitwise) | batteryLevel (decoded as in function 1) | — |
| 0 | 2 | 4 | chargingStatus / externalPowerStatus / fastChargingStatus / removableBatteryStatus [?] | — |
| others | — | — | ignored | — |

Bytes 2–5 are read as a single 32-bit word and masked with the constant `DAT_102964e48`,
then distributed across the structure fields. The field order matches function 1 [?].
The assembled `BatteryStatus` is dispatched through
`Producer<IIFeature1004UnifiedBattery::BatteryStatus>`.

## Not decoded

- The exact layout of the `DAT_102964e48` mask across bytes 2–5 in the notification.
- The values of the minimum-length table `DAT_1029656a0` by version.
