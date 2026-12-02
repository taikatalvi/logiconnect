# 0x807A RpmIndicator

Class: `devio::Feature807ARpmIndicator` (synchronous — calls go through vtable
slot `+0x18`, no lambda file). Source:.

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
All methods call `(**(code**)(*(long*)this+0x18))(this, <func>, &params, &resp, <flag>)`.

Colors are packed/unpacked by the helpers `LedHelper::{Pack,Unpack}{Rgb888,Mono8,Mono1}`
depending on the LED type (`LedType`), which is cached in `this[0x110]` by GetInfo:
`1` = Rgb888 (3 bytes r,g,b, without byteswap), `2` = Mono8, `3` = Mono1. The color
byte order is R, G, B: colors are held as `0x00RRGGBB` (`LedHelper::BuildRgb888` @ 1004beb84) and
`PackRgb888` writes `>>16`, `>>8`, then the low byte [asm].

## Function 0 — GetInfo

Signature from code analysis: `GetInfo(LedHelper::LedType*, int*, int*)`.

Request: empty.

Response (no minimum is explicitly checked, 3 bytes are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | ledType (cached in `this[0x110]`): 1=Rgb888, 2=Mono8, 3=Mono1 | — |
| 1 | 1 | param_2 [?] — purpose not revealed | — |
| 2 | 1 | number of modes (modeCount); cached in `this[0x114]` | — |

## Function 0 + 1 — GetModeInfo

Signature: `GetModeInfo(std::vector<mode>*)`.

First, when the cache `this[0x114]` is empty, function 0 is called to learn modeCount
(byte 2 of the response is taken). Then function 1.

Request of function 1: empty.

Response of function 1: an array of `modeCount` bytes, each one a `mode`, copied as is.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | modeCount | array of mode bytes (1 byte per mode) | — |

## Function 2 — GetMode

Signature: `GetMode(mode*)`.

Request: empty.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 [?] | mode (copied with a single assignment `*param_1 = *resp`, the size of the `mode` structure is not visible in the code, probably 1 byte) | — |

## Function 3 — SetMode

Signature: `SetMode(mode, mode*)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | mode | — |

Response: byte 0 — the applied mode (copied into the out-parameter).

## Function 4 — GetLedColor

Signature: `GetLedColor(int, int, std::vector<unsigned int>*)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 — index (LED/zone?) [?] | — |
| 1 | 1 | param_2 [?] | — |

Response: byte 0 is skipped (echo of the index? [?]), byte 1 = count (number of colors),
bytes 2+ = packed colors; unpacked by `UnpackRgb888/Mono8/Mono1(count, out, data)`
according to ledType into a `uint` vector.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | echo/service byte [?] | — |
| 1 | 1 | count — number of colors | — |
| 2 | count×(1..3) | packed colors (format by ledType) | — |

## Function 5 — SetLedColor

Signature: `SetLedColor(int, int, std::vector<unsigned int> const&)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 — index [?] | — |
| 1 | 1 | param_2 — count (number of colors) | — |
| 2 | count×(1..3) | packed colors (PackRgb888/Mono8/Mono1 by ledType) | — |

The response is not decoded.

## Function 6 — SetRpm

Signature: `SetRpm(int, int, int)`.

Request, 6 bytes — three 16-bit big-endian values:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | param_1 [?] | big-endian |
| 2 | 2 | param_2 [?] | big-endian |
| 4 | 2 | param_3 [?] | big-endian |

The names of the three values (for example current/max RPM) are not visible in the code [?]. The response is not decoded.

## Function 7 — GetRpm

Signature: `GetRpm(int*, int*, int*)`.

Request: empty.

Response — three 16-bit big-endian values (byteswap `>>8 | <<8`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | param_1 [?] | big-endian |
| 2 | 2 | param_2 [?] | big-endian |
| 4 | 2 | param_3 [?] | big-endian |

## Notifications — onFeatureReport

Event with number `param_1 == 0`: payload non-empty, byte 0 is taken and placed
into a `Report` (`Producer<IIFeature807ARpmIndicator::Report>::produce`). The trace
string is `Feature807ARpmIndicator::report`.

| Event | Offset | Size | Field |
|---|---|---|---|
| 0 | 0 | 1 | report value [?] |

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature807ARpmIndicator` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature807ARpmIndicator>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
