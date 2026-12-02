# 0x2202 ExtendedAdjustableDPI

Class: `devio::Feature2202ExtendedAdjustableDPI` (synchronous, with notifications through
`onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetSensorCount

Request: empty.

Response (needs at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorCount | — |

## Function 1 — GetSensorCapabilities

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |

Response (needs at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked against the request) | — |
| 1 | 1 | counter (number of DPI levels? [?]) | — |
| 2 | 1 | flags: bits 0,1,2,3 are decomposed into 4 separate boolean values [?] | — |

The purpose of byte 1 and the names of the bit flags are not visible from the code [?].

## Function 2 — GetSensorDpiRanges

Called in a loop: the third request byte (chunk index) is incremented until the
terminator `0x0000` appears in the response.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 1 | direction [?] | — |
| 2 | 1 | chunk index (dpiRangeReqIdx, grows in the loop) | — |

Response (needs ≥6 bytes, odd length → error):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked) | — |
| 1 | 1 | direction (checked) | — |
| 2 | 1 | chunk index (checked) | — |
| 3.. | 2 each | DPI range values, pair by pair | big-endian |

Parsing as in 0x2201: `0x0000` terminates; a pair with the high byte `0xE0` is the "step",
and goes into a separate vector.

## Function 3 — GetSensorDpiList

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 1 | direction [?] | — |

Response (needs ≥6 bytes, odd length → error):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked) | — |
| 1 | 1 | direction (checked) | — |
| 2.. | 2 each | DPI list, `0x0000` terminates | big-endian |

## Function 4 — GetSensorLodList

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |

Response: the number of expected bytes is taken from `GetSensorCapabilities` (slot `+0xb8`, byte 1 —
the number of DPI levels). The data length must cover this number.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked) | — |
| 1.. | 1 each | LOD list, one byte per DPI level | — |

## Function 5 — GetSensorDpiParameters

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |

Response (needs at least 10 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked) | — |
| 1 | 2 | dpi | big-endian |
| 3 | 2 | defaultDpi | big-endian |
| 5 | 2 | field [?] | big-endian |
| 7 | 2 | field [?] | big-endian |
| 9 | 1 | field [?] | — |

The names of the fields at offsets 5,7,9 cannot be unambiguously inferred from the code [?].

## Function 6 — SetSensorDpiParameters

The argument is a packed `DpiParameters` structure (passed in registers). Before assembly the
request reads `GetSensorCapabilities` (slot `+0xb8`): bytes 1 and 2 of the capabilities decide
whether to include the fields at offsets 3 and 5 (otherwise zeros are written). Buffer is 6 bytes.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 2 | dpi | big-endian |
| 3 | 2 | second dpi value (only if the capability allows, otherwise 0) [?] | big-endian |
| 5 | 1 | byte (lod? only if the capability allows) [?] | — |

Response: only offset 0 (sensorIndex) is checked.

## Function 7 — ShowSensorDpiStatus

The argument is a packed `SensorDpiStatus` structure (4 bytes). It is copied into the request as is,
byte by byte (without swapping).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 3 | fields of the SensorDpiStatus structure [?] | little-endian (raw copy) |

Response: only offset 0 (sensorIndex) is checked.

## Function 8 — GetDpiCalibrationInfo

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |

Response (needs at least 11 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (checked) | — |
| 1 | 1 | field [?] | — |
| 2 | 2 | field [?] | big-endian |
| 4 | 2 | field [?] | big-endian |
| 6 | 2 | field [?] | big-endian |
| 8 | 2 | field [?] | little-endian (raw copy, without swapping) |
| 10 | 1 | field [?] | — |

The field names cannot be inferred from the code [?]. Note: offset 8 is copied without
byte swapping, unlike 2/4/6.

## Function 9 — StartDpiCalibration

The argument is a packed `StartDpiCalibrationInfo` structure. Buffer is 8 bytes.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 1 | field [?] | — |
| 2 | 2 | field [?] | big-endian |
| 4 | 4 | fields [?] | little-endian (raw copy) |

The breakdown of the structure is not obvious (offsets 2–3 are written with swapping, 4–7 as is) [?].
Response: only offset 0 (sensorIndex) is checked.

## Function 10 — SetDpiCalibration

Signature `(uint8_t, uint8_t, int16_t)`. Buffer is 4 bytes.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex | — |
| 1 | 1 | field (calibration axis/direction?) [?] | — |
| 2 | 2 | calibration value (signed int16) | big-endian |

Response: only offset 0 (sensorIndex) is checked.

## Notifications — onFeatureReport

Event types [code] (from the `std::__bind` subtypes whose vtables the two branches install):

| Event id | Bound handler | Argument type |
|---|---|---|
| 0 | `Event::*(DpiParameters)` (vtable `0x102e90158`+0x10) | `DpiParameters` — the same struct that `SetSensorDpiParameters` (function 6) takes |
| 1 | `Event::*(CalibrationCompletedInfo)` (vtable `0x102e90218`+0x10) | `CalibrationCompletedInfo` |

So event 0 is a "DPI parameters changed" notification and event 1 is a "DPI calibration
completed" notification (the latter pairs with functions 8–10). Member names of both structs are
not present in the agent.

`onFeatureReport(int param_1, vector const& payload)`. `param_1` is the event number
(event id); exactly two are handled: `param_1 == 0` and `param_1 == 1`. Both branches
require at least 6 bytes of payload, otherwise they exit without publishing. The assembled `Event` object
(32 bytes: vtable + two constant type descriptors + one 8-byte data slot) is
published through `Producer<...::Event>` at `this + 0xb0`. The different branches use
different vtables (`PTR____func_102e90168` for event 0, `PTR____func_102e90228` for
event 1) — these are two different subtypes of `Event`.

The whole parse is scalar; `*p>>8 | *p<<8` (line 1582) is an ordinary u16 byte swap to
big-endian, there are no NEON/vector permutations (cf. the precedent 0x8123).

### Event 0 (`param_1 == 0`) — DpiParameters

The payload bytes `p0..p5` are decomposed scalarly (lines 1640–1652). u16 is big-endian.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensorIndex (same position as in function 6) [code] | — |
| 1 | 2 | dpi (same position as in function 6) [code] | big-endian |
| 3 | 2 | second u16 of `DpiParameters` (function 6 offset 3) [?] name | big-endian |
| 5 | 1 | byte of `DpiParameters` (function 6 offset 5, LOD?) [?] name | — |

The layout is identical to the `SetSensorDpiParameters` request (6 bytes) and both use the
`DpiParameters` type [code], so offsets 0 and 1 are sensorIndex and dpi.

Into the internal slot the data is placed as `p0` in byte 0, `BE(p1,p2)` in bytes 2–3,
`BE(p3,p4)` in bytes 4–5, `p5` in byte 6 (bytes 1 and 7 are zeros).

### Event 1 (`param_1 == 1`) — CalibrationCompletedInfo

Lines 1579–1595. Bytes `p2..p3` are explicitly expanded to big-endian (line 1582),
`p0`/`p1` are taken as separate bytes (without a swap pair).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | [?] (sensorIndex?) | — |
| 1 | 1 | [?] (direction / dpiLevel?) | — |
| 2 | 2 | [?] DPI; the special value `0x8000` see below | big-endian |
| 4 | 2 | [?] value | big-endian |

If the u16 at offset 2 equals `0x8000`, then the DPI value is zeroed, and in the internal
object a separate boolean flag is set (bit 32 of the data slot); bytes 4–5 are then not
copied. `0x8000` is a sentinel marker (its meaning is not inferred from the code [?]). In the normal
case the data is placed: `p0`→byte0, `p1`→byte1, `BE(p2,p3)`→bytes2–3, flag→byte4,
`BE(p4,p5)`→bytes6–7.

## Consumers in the agent

No higher-level code in the agent uses 0x2202 [code]: there is no `logi::devices::feature_2202_*`
wrapper, and no type outside `devio::` references `IFeature2202ExtendedAdjustableDPI`. Pointer
speed in Options+ is applied through 0x2205 or 0x2201 only (see `../12-pointer-mapping.md`).
That is why the struct member names below cannot be recovered from this binary.

## Not decoded

- The names of the `GetSensorCapabilities` bit flags (function 1) and the purpose of the counter byte.
- The names of the `GetSensorDpiParameters` fields (offsets 5,7,9), `GetDpiCalibrationInfo`,
 and the `StartDpiCalibrationInfo`, `SensorDpiStatus` structures.
- `onFeatureReport`: event types are known (0 = `DpiParameters`, 1 = `CalibrationCompletedInfo`)
 [code]; the member names of `CalibrationCompletedInfo`, the meaning of the sentinel `0x8000`
 and of its bytes `p0`/`p1` are not in the agent [?].
