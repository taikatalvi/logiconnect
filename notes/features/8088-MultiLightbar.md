# 0x8088 MultiLightbar

Class: `devio::Feature8088MultiLightbar` (asynchronous). Command send — vtable slot
`+0x38`, response decoding — in lambdas. Sources:,
.

Offsets are counted from byte 4 of the packet (after the header). The trace strings are
`decoding Feature8088MultiLightba...` (they do not reveal the field names).

## Function 0 — getCapabilities

Request: empty.

Response (lambda @ 100473918, requires at least 1 byte, otherwise `CommandResponseTooShort`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | capabilities = `byte0 & 0x0F` (low nibble; cached) [?] | — |

## Function 1 — GetLightbarCapabilities

Signature: `GetLightbarCapabilities(unsigned char const&)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | lightbarIndex | — |

Response (lambda @ 100474824, requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | capabilities = `byte0 & 0x1F` (low 5 bits; cached) [?] | — |

## Function 2 — SetLightbarParams

Signature: `SetLightbarParams(IFeature8088MultiLightbar::Lightbar)`.

Request — a 16-byte buffer (zeroed). Byte 0 is packed from fields of the `Lightbar` structure,
then come RGB triples from the color vector (3 raw bytes r,g,b each, without byteswap):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `(f0 & 0x0F) \| ((f4 & 0x3) << 4) \| (f1 << 6)` — packed fields (f0 — nibble 0–3, f4 — bits 4–5, f1 — bits 6–7) [?] | — |
| 1 | 3×N | zone RGB colors (r, g, b per zone), up to 5 zones (15 bytes) | — |

The names of the `f0`/`f1`/`f4` fields of the Lightbar structure are not visible in the code [?]. The color vector has an
element of size 3 bytes (RGB). The response is not decoded (promise<void>).

## Notifications

There is no `onFeatureReport` in the class.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature8088MultiLightbar` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature8088MultiLightbar>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
