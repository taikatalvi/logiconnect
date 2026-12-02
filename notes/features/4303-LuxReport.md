# 0x4303 LuxReport

Class: `devio::Feature4303LuxReport` (synchronous, with an `onFeatureReport` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — getCapabilities

The method output is a `DeviceCapabilities` structure.

Request: no parameters (empty vector).

Response (at least 4 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 — boolean flag (`byte0 & 1`); the remaining bits are not read. Name not established [?] — the agent's consumer never reads this field | — |
| 1 | 1 | structure field +0x4 → `max_reports_number` [code] | — |
| 2 | 1 | structure field +0x8 → `max_reports_period` [code] | — |
| 3 | 1 | structure field +0xC → `device_delta_value` [code] | — |

Names come from the consumer `logi::devices::feature_4303_lux_report::on_get_capabilities_handler`
(@ 0x100a72308): it calls `getCapabilities` and copies structure fields +0x4/+0x8 into protobuf
`logi.protocol.lux_report.Capabilities` offsets +0x10/+0x14 and field +0xC into +0x18. The protobuf
serializer (@ 0x10228c738) writes +0x10 as field 1, +0x14 as field 2, +0x18 as field 3, and the embedded
descriptor of `logi/protocol/lux_report.proto` names them `max_reports_number` (1), `max_reports_period` (2)
and `device_delta_value` (3), all `int32` [asm]. The bool at +0x0 is not copied anywhere.

## Function 1 — requestLightMeasurements

Method parameters: `int& param_1`, `int& param_2` (input and output).

Request (2-byte vector):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | low byte of `param_1` = `reports_number` [code] | — |
| 1 | 1 | low byte of `param_2` = `reports_period` [code] | — |

The route handler `on_request_light_measurement_handler` (@ 0x100a72438) passes protobuf
`LightMeasurementRequest.reports_number` (field 1) and `reports_period` (field 2) to
`request_light_measurements(int, int)` (@ 0x100a71204), which calls this function with them in that order [asm].

Response (at least 2 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | → `param_1` (uint) | — |
| 1 | 1 | → `param_2` (uint) | — |

## Notifications — `onFeatureReport(num, data)`

Handled only when `num == 0` and the data is non-empty.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit illuminance value; bytes are swapped (`byte0<<8 \| byte1`) | big-endian |

The event `IIFeature4303LuxReport::Report::onLightMeasureEvent(LuxReport)` is generated. The agent's listener
(`feature_4303_lux_report::onLightMeasureEvent` @ 0x100a735bc) stores the value as
`logi.protocol.lux_report.LightMeasurement.lux_value` and broadcasts it [asm].
