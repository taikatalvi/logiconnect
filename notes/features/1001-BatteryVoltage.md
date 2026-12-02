# 0x1001 BatteryVoltage

Class: `devio::Feature1001BatteryVoltage` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — getBatteryInfo

Request: no parameters.

Response (minimum 3 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | voltage in millivolts (field `BatteryInfo+2`; unit from the consumer, see below) | big-endian |
| 2 | 1 (bitwise) | flags (see below) | — |

Parsing of byte 2 (field names are absent in the code, given by bit positions [?]):

| Bits | Structure field | Value |
|---|---|---|
| bit 7 | `BatteryInfo+4` | 1 bit |
| bit 4 | `BatteryInfo+5` | 1 bit |
| bit 3 | `BatteryInfo+6` | 1 bit |
| bits 0–2 | `BatteryInfo+8` (uint) | `& 7` |

There are no trace strings with field names. How the agent's consumer uses the fields is
described under "Consumer" below; bit names there are descriptive, not from the binary.

## Function 1 — showBatteryStatus

Request: no parameters. The response is not parsed (only checked to be non-empty).

## Notifications — onFeatureReport

Only event 0 is handled (`param_1 != 0` → skip). Minimum 4 bytes of payload required
(the first 3 are used).

| Event | Data | Size | Field | Byte order |
|---|---|---|---|---|
| 0 | 0 | 2 | voltage, mV | big-endian |
| 0 | 2 | 1 (bitwise) | flags: bit 7, bit 4, bit 3, bits 0–2 (`& 7`) | — |
| others | — | — | ignored | — |

The flags-byte parsing matches function 0. The assembled `Report` is dispatched through
`Producer<IIFeature1001BatteryVoltage::Report>`.

## Consumer — how the agent interprets the values [asm]

`logi::devices::feature_1001_battery_voltage::info_to_state` (@ 0x1009af798) packs `BatteryInfo`
into `logi::devices::Battery_State` (8 bytes):

| Battery_State byte | Source |
|---|---|
| 0–3 | voltage (u32) |
| 4 | flags bit 7 |
| 5 | constant 1 |
| 6 | `(flags & 7) == 1` |
| 7 | flags bit 4 |

`logi::devices::battery_model::percentage(Battery_State)` (@ 0x100777b70):

- the voltage is multiplied by 0.001 (float constant `0x3a83126f`) — so the unit is **mV**, and
  the percentage comes from a per-device voltage→percent table (a map at `battery_model+0x10`);
- if byte 4 (flags bit 7) is set and byte 7 (flags bit 4) is clear, it calls
  `battery_model::percentage_left_while_charging(volts)` — so **bit 7 = charging** (descriptive name);
- in that charging path: if byte 6 is set (`flags & 7 == 1`), the result is forced to 100.0;
  otherwise a result ≥ 100 is capped at 99.0 — so **bits 0–2 value 1 = charge complete / full**
  (descriptive name);
- if bit 4 is set together with bit 7, the normal table lookup is used instead of the charging
  curve; the name of bit 4 is not in the binary [?]. Bit 3 (`BatteryInfo+6`) is not used by
  `info_to_state` [asm]. Other values of bits 0–2 are not distinguished by the agent.

## Not decoded

- Names of bit 4 and bit 3 and of bits 0–2 values other than 1 (no strings, not or barely used).
