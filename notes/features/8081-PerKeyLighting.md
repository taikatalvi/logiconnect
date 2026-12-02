# 0x8081 PerKeyLighting

Class: `devio::Feature8081PerKeyLighting` (there are both synchronous and asynchronous variants).

This is NOT the same as `0x8080 PerKeyLighting` — a separate class with a different protocol.

Each Set method has a synchronous form (`Set…`, via vtable `+0x18`), an asynchronous one
(`Set…_Async`, via vtable `+0x38`) and a common packet assembler `…_Command`, which forms
the buffer and calls `(**(code**)(*builder + 0x30))(builder, <func>, &buf, out)`. The function numbers
match `02-feature-functions.md`. Offsets are counted from byte 4 of the packet.

In all asynchronous Set/FrameEnd lambdas the response is discarded (`promise<void>`), that is, these are
just confirmations without useful data.

Colors are raw RGB bytes (r, g, b), without byteswap.

## Function 0 — GetInfo

Signature: `GetInfo(LightingInfo&)`.

Request, 2 bytes — taken from the first 2 bytes of the input `LightingInfo` structure (purpose
unclear, probably a selector/type) [?]:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | LightingInfo[0..1] on input [?] | — |

Response (requires at least 15 bytes, otherwise errcode=2): 16 bytes are copied into the `LightingInfo` structure.
The field breakdown is not revealed in the code — this is a raw block:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | LightingInfo (raw block, fields not named) [?] | — |

## Function 1 — SetIndividualRgbZones

Signature: `SetIndividualRgbZones(std::vector<RgbIndividualZones>)` (+ `_Async`).
Assembled in `IndividualRgbZones_Command`. 16-byte buffer. Each `RgbIndividualZones` element is
4 bytes, laid out consecutively from offset 0 (up to 4 zones):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4×N | for each zone: [zoneID, r, g, b] (N≤4) | — |

Response — confirmation (without data).

## Function 2 — SetConsecutiveRgbZones

Signature: `SetConsecutiveRgbZones(ConsecutiveRgbZones)` (+ `_Async`).
Assembled in `ConsecutiveRgbZones_Command`. 16-byte buffer: byte 0 — the start zone, then
RGB triples from the vector (up to 5 zones):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | startZoneID | — |
| 1 | 3×N | RGB consecutively (r, g, b per zone), N≤5 | — |

Response — confirmation.

## Function 3 — SetConsecutiveRgbZonesDeltaCompression_5bit

Signature: `SetConsecutiveRgbZonesDeltaCompression_5bit(ConsecutiveRgbZonesDeltaCompression_5bit)` (+ `_Async`).
Assembled in `ConsecutiveRgbZonesDeltaCompression_5bit_Command`. 16-byte buffer:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | startZoneID (struct+8) [?] | — |
| 1 | 15 | 5-bit delta-compressed RGB block (struct+9 and struct+0x10) [?] | — |

Response — confirmation.

## Function 4 — SetConsecutiveRgbZonesDeltaCompression_4bit

Signature: `SetConsecutiveRgbZonesDeltaCompression_4bit(ConsecutiveRgbZonesDeltaCompression_4bit)` (+ `_Async`).
Assembled in `ConsecutiveRgbZonesDeltaCompression_4bit_Command`. The same layout as the 5-bit
version, but function 4:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | startZoneID [?] | — |
| 1 | 15 | 4-bit delta-compressed RGB block [?] | — |

Response — confirmation.

## Function 5 — SetRangeRgbZones

Signature: `SetRangeRgbZones(RangeRgbZones)` (+ `_Async`).
Assembled in `RangeRgbZones_Command`. 16-byte buffer. Each element is 5 bytes, consecutively from offset 0
(up to 3 ranges):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 5×N | for each range: [firstZoneID, lastZoneID, r, g, b] (N≤3) | — |

Response — confirmation.

## Function 6 — SetRgbZonesSingleValue

Signature: `SetRgbZonesSingleValue(RgbZonesSingleValue)` (+ `_Async`).
Assembled in `RgbZonesSingleValue_Command`. 16-byte buffer: bytes 0..2 — a single RGB color, then
a list of zone IDs (bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 3 | single color: r, g, b | — |
| 3 | N | list of zoneID (N≤13) | — |

Response — confirmation.

## Function 7 — FrameEnd

Signature: `FrameEnd(PersistenceOptions, unsigned int, unsigned int)` (+ `_Async`).
Assembled in `FrameEnd_Command`. 5-byte buffer:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | persistenceOptions | — |
| 1 | 2 | param_4 [?] | big-endian |
| 3 | 2 | param_5 [?] | big-endian |

The purpose of the two 16-bit values (for example number of frames/delay) is not visible in the code [?].
Response — confirmation.

## Notifications

There is no `onFeatureReport` in the class.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature8081PerKeyLighting` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature8081PerKeyLighting>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.

The two 16-bit values of FrameEnd are the two `unsigned int` arguments of
`FrameEnd(PersistenceOptions, unsigned int, unsigned int)` (from the symbol); their meaning stays [?].
