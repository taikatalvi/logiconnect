# 0x807B RpmLedPattern

Class: `devio::Feature807BRpmLedPattern` (synchronous — calls through vtable slot `+0x18`,
no lambda file). Source:.

Offsets are counted from byte 4 of the packet (after the header).

Colors are packed by `LedHelper::{Pack,Unpack}{Rgb888,Mono8,Mono1}` according to the LED type from Info.ledType.

`this` caches the Info structure; it is handed out by the helper at vtable `+0xb0` (a wrapper over GetInfo),
which fills a 5-byte buffer (visible in the code as `undefined4 local_48` + `uchar local_44`).

## Function 0 — GetInfo

Signature: `GetInfo(Info*)`.

Request: empty (last transport argument `1`).

Response (requires at least 5 bytes): 4 bytes + 1 more byte are copied.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count A [?] | — |
| 1 | 1 | count B [?] | — |
| 2 | 1 | maxNameLength — max pattern name length | — |
| 3 | 1 | ledType: 1=Rgb888, 2=Mono8, 3=Mono1 | — |
| 4 | 1 | ledCount — number of LEDs in the pattern (count for Pack/Unpack) | — |

Valid pattern index check in other functions: `index <= byte0 + byte1`
(sum of count A and count B) [?].

## Function 1 — GetPatternColors

Signature: `GetPatternColors(unsigned char, PatternType*, std::vector<unsigned int>*)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | patternIndex | — |

Response (requires at least 3 bytes): byte 0 is skipped (echo of the index? [?]), byte 1 = PatternType,
bytes 2+ = packed colors (count = Info.ledCount, format by Info.ledType) → `uint` vector.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | echo/service byte [?] | — |
| 1 | 1 | patternType | — |
| 2 | ledCount×(1..3) | packed colors | — |

## Function 2 — SetPatternColors

Signature: `SetPatternColors(unsigned char patternIndex, PatternType, std::vector<unsigned int> const&)`.

Check: `patternIndex <= Info.byte0 + Info.byte1`, otherwise rejected. The buffer is assembled as follows:
colors are packed (PackRgb888/Mono8/Mono1 by ledType), then patternType is inserted at the front,
then the index at the front. Result:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | patternIndex | — |
| 1 | 1 | patternType | — |
| 2 | ledCount×(1..3) | packed colors | — |

The response is not decoded.

## Function 3 — GetPatternName

Signature: `GetPatternName(unsigned char, std::string*)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | patternIndex | — |

Response (requires at least 2 bytes): byte 0 is skipped [?], byte 1 = name length (nameLen),
bytes 2..2+nameLen = name characters → std::string.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | echo/service byte [?] | — |
| 1 | 1 | nameLen | — |
| 2 | nameLen | name characters (ASCII) | — |

## Function 4 — SetPatternName

Signature: `SetPatternName(unsigned char patternIndex, std::string const&)`.

Check: `patternIndex <= Info.byte0 + Info.byte1`. The name length is truncated to Info.maxNameLength.
Buffer: zeros, then:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | patternIndex | — |
| 1 | 1 | nameLen (truncated length) | — |
| 2 | nameLen | name characters (ASCII) | — |

The response is not decoded.

## Notifications

There is no `onFeatureReport` in the class.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature807BRpmLedPattern` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature807BRpmLedPattern>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
