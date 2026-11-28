# 0x1000 BatteryUnifiedLevelStatus

Class: `devio::Feature1000BatteryUnifiedLeveStatus` (synchronous; the class name in the binary
is misspelled — "Leve" without the "l").

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetBatteryLevelStatus

Request: no parameters (called with an empty vector, cache flag 0).

Response (minimum 3 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | batteryDischargeLevel | — |
| 1 | 1 | batteryDischargeNextLevel | — |
| 2 | 1 | batteryStatus | — |

Trace string: `GetBatteryLevelStatus(*BatteryDischargeLevel = %d, *BatteryDischargeNextLevel = %d, *BatteryStatus = %d)`.

## Function 1 — GetBatteryCapability

Request: no parameters (called with an empty vector, cache flag 1).

Response (minimum 5 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | numberOfLevels | — |
| 1 | 1 | flags | — |
| 2 | 2 | nominalBatteryLife | big-endian |
| 4 | 1 | batteryCriticalLevel | — |

Trace string: `GetBatteryCapability(*NumberOfLevels = %d, *Flags = %d, *NominalBatteryLife = %d, *BatteryCriticalLevel = %d)`.

## Notifications — onFeatureReport

The method receives the event number as a ready argument (`onFeatureReport(int, const vector<Byte>&)`);
in the code the event number is not checked (it is parsed for any number).

| Data | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | batteryDischargeLevel | — |
| 1 | 1 | batteryDischargeNextLevel | — |
| 2 | 1 | batteryStatus | — |

Minimum 3 bytes of payload required. The structure matches the function 0 response.
The assembled `Report` is dispatched through `Producer<IIFeature1000BatteryUnifiedLevelStatus::Report>`.
