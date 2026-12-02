# 0x8360 MicrophoneHeadphoneAdjust

Class: `devio::Feature8360MicrophoneHeadphoneAdjust` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.
There are no traces (`xTrace2a`) in the class; field names cannot be inferred from the code and are marked [?]. All values are read as unsigned bytes (`(uint)`).

## Function 0 — getNumberOfJacks

Request: no parameters. Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | numberOfJacks | — |

## Function 1 — getJackInfo

Signature `getJackInfo(int, int*, int*)`. Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | jackIndex [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_2 [?] | — |
| 1 | 1 | out param_3 [?] | — |

## Function 2 — getJackFeatureInfo

Signature `getJackFeatureInfo(int, int, int*, int*, int*, int*)`. Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 (jackIndex?) [?] | — |
| 1 | 1 | param_2 (featureId?) [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_3 [?] | — |
| 1 | 1 | out param_4 [?] | — |
| 2 | 1 | out param_5 [?] | — |
| 3 | 1 | out param_6 [?] | — |

## Function 3 — setJackFeatureInfo

Signature `setJackFeatureInfo(int, int, int, int*, int*, int*)`. Request (`operator_new(3)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 (jackIndex?) [?] | — |
| 1 | 1 | param_2 (featureId?) [?] | — |
| 2 | 1 | param_3 (value) [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_4 [?] | — |
| 1 | 1 | out param_5 [?] | — |
| 2 | 1 | out param_6 [?] | — |

## Notifications (onFeatureReport)

Only event 0 (`param_1 != 0` discards the rest). Payload:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `int` argument (unnamed; plausibly the jack index, by analogy with `getJackInfo`) [?] | — |
| 1 | 1 | `bool` argument (`byte == 1`) [code] — meaning unnamed [?] | — |
| 2… | 1×N | `vector<int>` argument (each byte → `int`), when length > 2 — the levels, by the method name | — |

The event is `IIFeature8360MicrophoneHeadphoneAdjust::Report::onJackLevelChanged(int, bool, vector<int>)`
(the bound-callback signature lists exactly these types) [code]; bytes starting at offset 2 are collected
into the `vector<int>` (one unsigned byte per element).
