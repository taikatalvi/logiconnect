# 0x40A3 FnInversion

Class: `devio::Feature40A3FnInversion` (synchronous, with an `onFeatureReport` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — GetGlobalFnInversion

Method parameters: `Byte& param_1` (both input and output), `bool& param_2`, `bool& param_3`, `int* param_4` (optional).

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | host index (`*param_1`) | — |

The agent (`devio_feature_40a3::feature::get_state(short host, FnInversion_Key&)` @ 0x100908610) passes the
host index (current host if negative; must be below the host count) [asm].

Response (at least 4 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | host index → `param_1` → `FnInversion.Key.index` | — |
| 1 | 1 | state → `param_2` → `FnInversion.Key.state` | — |
| 2 | 1 | default state → `param_3` → `FnInversion.Info.default_state` | — |
| 3 | 1 | lock → `param_4` (uint) → `FnInversion.Info.lock` | — |

Mapping into the protobuf message (`FnInversion.Key {index, state, info {default_state, lock}}`) [asm @ 0x100908610].
The agent special-cases the model signature `signature-k848-8c362` when filling `state` [asm; effect not analysed].

## Function 1 — SetGlobalFnInversion

Method parameters: `Byte param_2`, `bool param_3`.

Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte (`param_2`) | — |
| 1 | 1 | bool (`param_3`) | — |

Response: the data is not read, only the length is checked (> 3 bytes, i.e. at least 4).

## Notifications — `onFeatureReport(num, data)`

`num` (int) — the event number; it is not checked against a value in the code. At least 4 bytes required.
The layout matches the response of function 0:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | host index | — |
| 1 | 1 | state (`!= 0`) | — |
| 2 | 1 | default state (`!= 0`) | — |
| 3 | 1 | lock | — |

The event `IIFeature40A3FnInversion::Report` is generated.
