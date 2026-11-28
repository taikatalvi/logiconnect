# 0x1001 BatteryVoltage

Class: `devio::Feature1001BatteryVoltage` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — getBatteryInfo

Request: no parameters.

Response (minimum 3 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | voltage [?] (field of the `BatteryInfo+2` structure) | big-endian |
| 2 | 1 (bitwise) | flags (see below) | — |

Parsing of byte 2 (field names are absent in the code, given by bit positions [?]):

| Bits | Structure field | Value |
|---|---|---|
| bit 7 | `BatteryInfo+4` | 1 bit |
| bit 4 | `BatteryInfo+5` | 1 bit |
| bit 3 | `BatteryInfo+6` | 1 bit |
| bits 0–2 | `BatteryInfo+8` (uint) | `& 7` |

There are no trace strings with field names; the voltage names and units are not visible in the code [?].

## Function 1 — showBatteryStatus

Request: no parameters. The response is not parsed (only checked to be non-empty).

## Notifications — onFeatureReport

Only event 0 is handled (`param_1 != 0` → skip). Minimum 4 bytes of payload required
(the first 3 are used).

| Event | Data | Size | Field | Byte order |
|---|---|---|---|---|
| 0 | 0 | 2 | voltage [?] | big-endian |
| 0 | 2 | 1 (bitwise) | flags: bit 7, bit 4, bit 3, bits 0–2 (`& 7`) | — |
| others | — | — | ignored | — |

The flags-byte parsing matches function 0. The assembled `Report` is dispatched through
`Producer<IIFeature1001BatteryVoltage::Report>`.

## Not decoded

- The names and units of the `BatteryInfo` structure fields (there are no trace strings with names in the code).
