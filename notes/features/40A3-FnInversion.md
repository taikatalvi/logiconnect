# 0x40A3 FnInversion

Class: `devio::Feature40A3FnInversion` (synchronous, with an `onFeatureReport` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — GetGlobalFnInversion

Method parameters: `Byte& param_1` (both input and output), `bool& param_2`, `bool& param_3`, `int* param_4` (optional).

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | input Byte (`*param_1`); its purpose is not visible in the code [?] | — |

Response (at least 4 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte → `param_1` | — |
| 1 | 1 | bool → `param_2` (`!= 0`) | — |
| 2 | 1 | bool → `param_3` (`!= 0`) | — |
| 3 | 1 | → `param_4` (uint), read only if the pointer is non-null | — |

## Function 1 — SetGlobalFnInversion

Method parameters: `Byte param_2`, `bool param_3`.

Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte (`param_2`) | — |
| 1 | 1 | bool (`param_3`) | — |

Response: the data is not read, only the length is checked (> 3 bytes, i.e. at least 4).

## Notifications — `onFeatureReport(num, data)`

`num` (int) — the event number; it is not checked against a value in the code [?]. At least 4 bytes required.
The layout matches the response of function 0:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte | — |
| 1 | 1 | bool (`!= 0`) | — |
| 2 | 1 | bool (`!= 0`) | — |
| 3 | 1 | uint | — |

The event `IIFeature40A3FnInversion::Report` is generated.
