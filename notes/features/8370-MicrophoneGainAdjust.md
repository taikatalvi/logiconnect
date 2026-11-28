# 0x8370 MicrophoneGainAdjust

Class: `devio::Feature8370MicrophoneGainAdjust` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.
There are no traces (`xTrace2a`) in the class; field names cannot be inferred from the code and are marked [?]. Simple values are read as unsigned bytes (`(uint)`).

The functions `getMicFeatureInfo`/`getMicFeatureInfoComplex` use the same function number 2, and `setMicFeatureInfo`/`setMicFeatureInfoComplex` use number 3.

## Function 0 — getNumberOfMics

Request: no parameters. Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | numberOfMics | — |

## Function 1 — getMicInfo

Signature `getMicInfo(int, int*, int*, int*)`. Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | micIndex [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_2 [?] | — |
| 1 | 1 | out param_3 [?] | — |
| 2 | 1 | out param_4 [?] | — |

## Function 2 — getMicFeatureInfo

Signature `getMicFeatureInfo(int, int, int*, int*, int*, int*)`. Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 (micIndex?) [?] | — |
| 1 | 1 | param_2 (featureId?) [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_3 [?] | — |
| 1 | 1 | out param_4 [?] | — |
| 2 | 1 | out param_5 [?] | — |
| 3 | 1 | out param_6 [?] | — |

## Function 3 — setMicFeatureInfo

Signature `setMicFeatureInfo(int, int, int, int*, int*, int*)`. Request (`operator_new(3)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 (micIndex?) [?] | — |
| 1 | 1 | param_2 (featureId?) [?] | — |
| 2 | 1 | param_3 (value) [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_4 [?] | — |
| 1 | 1 | out param_5 [?] | — |
| 2 | 1 | out param_6 [?] | — |

## Function 3 — setMicFeatureInfoComplex

Signature `setMicFeatureInfoComplex(int micIndex, int featureType, FeatureInfo const*)`. Buffer `operator_new(0xf)` = 15 bytes. Bytes 0–1 are always:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | micIndex (param_1) | — |
| 1 | 1 | featureType (param_2) | — |

The further layout depends on `featureType` (switch over param_2 & 0xff):

- **type 0**: byte 2 = `(*param_3) ^ 1` (inverted bool).
- **type 1–4**: byte 2 = param_3 (single value).
- **type 5 and 6** (type 5 falls through into 6): byte 2 = bit-packing of three flags `b0 | b1<<1 | b2<<2` (from param_3[0..2]); bytes 3–4 = u16 **big-endian** (byte swap); bytes 5–6 = u16 **big-endian**; byte 7 = param_3[8]; byte 8 = param_3[9].
- **type 7**: byte 2 = the same bit-packing; bytes 3–4 = u16 **big-endian**; bytes 5–6 = u16 **big-endian**; bytes 7–8 = raw u16 (param_3[8], little-endian); byte 9 = `param_3[10] & 0x0f`; byte 10 = param_3[0xb].

The two 16-bit fields (offsets 3 and 5) are probably gain/bound values; written in big-endian. Signedness cannot be determined from the code [?]. Response is not decoded.

## Notifications (onFeatureReport)

Three events:

- **Event 2**: byte 0, byte 1 = type; further parsing via `(anonymous namespace)::parse_feature_info(type, payload, offset=2,...)` — the body of this function is absent from the code (see "Not decoded").
- **Event 1**: byte 0 (and byte 1) + an array of bytes are read; collected into a buffer/vector and placed into `Report`.
- **Event 0**: byte 0 + an array of bytes starting at offset 1 are read (copied into `Report`).

The exact fields of events 0/1 are not revealed because of the array handling — see "Not decoded".

## Not decoded

- `getMicFeatureInfoComplex` (function 2): the request is 2 bytes (micIndex, featureType, as in `getMicFeatureInfo`); the response requires at least 16 bytes, byte 0 → param_3, byte 1 → param_4, byte 2 → param_5 (type) are read, after which `(anonymous namespace)::parse_feature_info(type, resp, offset=3, FeatureInfo*)` is called. The body of `parse_feature_info` is absent from the available code (only calls), so the `FeatureInfo` layout in the response is not documented. By inference from `setMicFeatureInfoComplex` the fields are probably the same (bit flags + two big-endian u16 + extra bytes), but this is a conjecture [?].
- The detailed element-by-element layout of the arrays in events 0 and 1 of `onFeatureReport`.

## Additionally resolved: parse_feature_info

The body of `(anonymous namespace)::parse_feature_info` was obtained separately (0x1004b82b0). This is the common response parser for getMicFeatureInfoComplex (function 2) and notifications, branching by `FeatureID` (param_1). Offsets are relative to `param_3` inside the response.

| FeatureID | Layout |
|---|---|
| 0 | 1 byte: boolean (`byte==0`) |
| 1–4 | 1 byte: value |
| 5 | byte0: bits 0,1,2 — three flags; +1..+2 u16 BE; +3..+4 u16 BE; +5 byte; +6 byte; +7 byte |
| 6 | like 5, but without the trailing +7 byte |
| 7 | like 5, but +7 is taken as `& 0x0F` |

In all branches 5/6/7, additionally: the `+8` byte is written to the tail of the structure. The field names are not stated in the code — marked [?].
