# 0x80A4 AxisResponseCurve

Class: `devio::Feature80A4AxisResponseCurve` (synchronous, has `onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

The only trace strings in the class are the two notification names (see Notifications); other
field names are inferred from the C++ types (`Info`, `AxisInfo`, `AxisPointsInfo`, `AxisPoint`,
`CalculatedValue`) and marked [?] where no name exists. No higher-level code in the agent calls
this feature, so there are no consumers to name the fields either [code].

## Function 0 — getInfo

Request: empty (`cached=1`).

Response: the first 4 bytes are copied raw (without reordering) into the `Info` structure.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `Info` byte 0 — not used by the agent; name unknown [?] | — |
| 1 | 1 | max points per `getAxisPoints` request (`getAxisPoints` @ 100479148 uses `(info >> 8) & 0xff` as the page size) [code] | — |
| 2 | 1 | max points per `setAxisPoints` packet (`setAxisPoints` @ 100479628 uses `info._2_1_` as the packet size) [code] | — |
| 3 | 1 | `Info` byte 3 — not used by the agent; name unknown [?] | — |

The 4 bytes are copied as is into `Info`; both callers obtain it through vtable slot `+0xb0`
(`getInfo`) [code].

## Function 1 — getAxisInfo

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

Response (fields of `AxisInfo`, names unknown):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field A [?] | — |
| 1 | 2 | field B [?] | big-endian |
| 3 | 2 | field C [?] | big-endian |
| 5 | 1 | field D [?] | — |
| 6 | 2 | field E [?] | big-endian |
| 8 | 2 | field F [?] | big-endian |
| 10 | 1 | field G [?] | — |

## Function 2 — getAxisPoints

The client method reads the curve page by page: in a loop it sends function 2, requesting up to
`N` points at a time (`N` = the high byte of the value obtained from the virtual call of slot
`+0xb0`), until it gathers the requested number of points.

Request (one packet, 4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |
| 1 | 2 | index of the first point (startIndex) | big-endian |
| 3 | 1 | number of points in this request | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | copied into the first byte of `AxisPointsInfo` (by position, the axis index echo) [code] | — |
| 1 | 2 | not read by the agent (by position, the startIndex echo) [code] | big-endian |
| 3 | 1 | number of returned points (checked against the request) | — |
| 4.. | 4 per point | points: two 16-bit values (x, y) per point | big-endian |

## Function 3 — startUpdate

Opens an axis update session. Requires the internal field `this+0x150` to be
`0xFFFF` (no active session); on success the axis index is written there (under a mutex).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

The response is not decoded.

## Function 4 — setAxisPoints

Writes curve points. Requires an open session (`this+0x150 != 0xFFFF`). The client
splits the `AxisPoint` vector into packets of `M` points (`M` = byte 2 of the value from slot
`+0xb0`) and sends function 4 for each packet.

Request (one packet):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | number of points in the packet | — |
| 1.. | 4 per point | points: two 16-bit values (x, y) per point | big-endian |

The response is not decoded.

## Function 5 — stopUpdate

Request: empty. Resets `this+0x150` to `0xFFFF` (under a mutex).

Response (the length check in the code is at least 3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | → first `unsigned char*` out-parameter; name unknown [?] | — |
| 1 | 1 | → second `unsigned char*` out-parameter (the 2-argument overload `stopUpdate(uchar*, ulong*)` passes `nullptr` here, so this one is optional) [code]; name unknown [?] | — |
| 2 | 2 | → `unsigned long*` out-parameter, byte-swapped u16 [code]; name unknown [?] | big-endian |

## Function 6 — resetAxis

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

Resets `this+0x150` to `0xFFFF`. The response is not decoded.

## Function 7 — getCalculatedValue

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |
| 1 | 2 | input value | big-endian |

Response (requires at least 5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field A [?] | — |
| 1 | 2 | field B [?] | big-endian |
| 3 | 2 | field C [?] | big-endian |

## Function 8 — saveToNVS

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

The response is not decoded.

## Function 9 — reloadFromNVS

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

The response is not decoded.

## Notifications — `onFeatureReport(event, data)`

Two events (two `Producer<Event>::produce` branches); both require ≥2 bytes and copy bytes 0–1
with one `ldrh` into the two bound arguments of `Event::*(unsigned char, unsigned char)` [code],
i.e. two separate bytes, not a u16. Event 0 falls through to the branch that uses the string
`IFeature80A4AxisResponseCurve::report::onSaveComplete` (@ 102be271d); `cmp w1,#1; b.eq` jumps to
the branch with `IFeature80A4AxisResponseCurve::report::onReloadComplete` (@ 102be2753); other
event numbers are ignored (`cbnz w1` → exit) [asm]. The names of the two bytes are not in the
code; by analogy with the `saveToNVS(axis)`/`reloadFromNVS(axis)` requests, byte 0 is probably
the axis index [?].

| Event number | Payload | Event |
|---|---|---|
| 0 | bytes 0, 1 (two `unsigned char`) | `onSaveComplete` [asm] |
| 1 | bytes 0, 1 (two `unsigned char`) | `onReloadComplete` [asm] |
| other | — | ignored [asm] |
