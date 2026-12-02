# 0x8370 MicrophoneGainAdjust

Class: `devio::Feature8370MicrophoneGainAdjust` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.
There are no traces (`xTrace2a`) in the class; field names cannot be inferred from the code and are marked [?]. Simple values are read as unsigned bytes (`(uint)`).

The functions `getMicFeatureInfo`/`getMicFeatureInfoComplex` use the same function number 2, and `setMicFeatureInfo`/`setMicFeatureInfoComplex` use number 3.

Request byte 1 of functions 2 and 3 is the `FeatureID` [code]: `setMicFeatureInfoComplex` switches on it to
choose the payload layout, and `getMicFeatureInfoComplex` sends it in the same position. The same enum
(`IIFeature8370MicrophoneGainAdjust::FeatureID`, values 0–7, see the parse_feature_info table) selects the
layout. Byte 0 is plausibly the microphone index (it ranges with `getNumberOfMics`), but no check or name
in the code confirms it [?].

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
| 1 | 1 | param_2 = FeatureID [code] (see below) | — |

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
| 1 | 1 | param_2 = FeatureID [code] (see below) | — |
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

The two 16-bit fields (offsets 3 and 5) are written in big-endian. Their meanings and signedness cannot be
determined: both directions copy them as raw 16-bit values without sign extension or range checks, and
there is no consumer [?]. Response is not decoded.

## Notifications (onFeatureReport)

Three events:

Three events (onFeatureReport @ 0x1004b8870; an empty payload sets error code 2) [asm]:

- **Event 2** → `Report::onMicFeatureInfoChanged(int, int, FeatureInfo)`: byte 0 → first `int`, byte 1 →
  second `int` = FeatureID; `FeatureInfo` is parsed by `parse_feature_info(FeatureID, payload, offset=2)`.
- **Event 1** → `Report::onMicMuteChanged(int, bool)`: byte 0 → `int`, byte 1 → `bool` (`byte == 1`). No array.
- **Event 0** → `Report::onMicLevelChanged(int, vector<unsigned char>)`: byte 0 → `int`, bytes 1..end are
  copied unchanged into the `vector<unsigned char>`.

The first `int` of every event is unnamed in the binary (plausibly the microphone index) [?].

## Not decoded

- Nothing structural remains. Resolved: `getMicFeatureInfoComplex` (function 2, @ 0x1004b813c) sends 2
  bytes (byte 0, FeatureID); the response must be at least 16 bytes (else error code 2); byte 0 → param_3,
  byte 1 → param_4, byte 2 → param_5, and **response byte 2** (not the request value) is passed as the
  FeatureID to `parse_feature_info(…, offset=3, FeatureInfo*)` [asm]. So `FeatureInfo` starts at response
  offset 3 and follows the table below. The arrays of events 0/1 are described above (event 1 has none).

## Additionally resolved: parse_feature_info

The body of `(anonymous namespace)::parse_feature_info` was obtained separately (0x1004b82b0). This is the common response parser for getMicFeatureInfoComplex (function 2) and notifications, branching by `FeatureID` (param_1). Offsets are relative to `param_3` inside the response.

| FeatureID | Layout (offsets relative to the start offset) → `FeatureInfo` field |
|---|---|
| 0 | +0: boolean, stored as `byte == 0` (inverted) → +0x0 |
| 1–4 | +0: value → +0x0 |
| 5 | +0 bits 0,1,2 → +0x0,+0x1,+0x2 (three flags); +1..+2 u16 BE → +0x4; +3..+4 u16 BE → +0x6; +5 → +0x8; +6 → +0x9; +7 → +0xa; +8 → +0xb |
| 6 | as 5 up to +6 only (+5 → +0x8, +6 → +0x9); +7/+8 not read |
| 7 | as 5, but +7 is taken as `& 0x0F` → +0xa; +8 → +0xb |

Other FeatureID values (> 7) return false [asm] (jump table @ 0x1029a5b09, verified for all eight cases).
This mirrors `setMicFeatureInfoComplex` for types 0–4, 6 and 7 (type 0 inverted bool; 1–4 single value;
6 → request bytes 2..8; 7 → bytes 2..10 with byte 9 masked to 4 bits). One asymmetry [asm]: for type 5
the parser also reads +7/+8, while the setter (type 5 falls through to type 6) writes only up to +6. The structure field names are not stated in the code [?].
