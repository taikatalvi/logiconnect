# 0x4303 LuxReport

Class: `devio::Feature4303LuxReport` (synchronous, with an `onFeatureReport` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — getCapabilities

The method output is a `DeviceCapabilities` structure.

Request: no parameters (empty vector).

Response (at least 4 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 — boolean flag (`byte0 & 1`); the remaining bits are not read. Name not established [?] | — |
| 1 | 1 | structure field +0x4 (uint). Name not established [?] | — |
| 2 | 1 | structure field +0x8 (uint). Name not established [?] | — |
| 3 | 1 | structure field +0xC (uint). Name not established [?] | — |

## Function 1 — requestLightMeasurements

Method parameters: `int& param_1`, `int& param_2` (input and output).

Request (2-byte vector):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | low byte of `param_1` | — |
| 1 | 1 | low byte of `param_2` | — |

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

The event `IIFeature4303LuxReport::Report` is generated.
