# 0x8130 DisplayGameData

Class: `devio::Feature8130DisplayGameData` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
No trace strings.

General scheme: `initialize` queries the device about the available layouts and
caches, for each one, its command byte and the data-field sizes. The `setLayoutA..J`
methods then send function 3 with that cached command byte and the layout data.
`layout?Supported` are client-side checks (they call `initialize` and look at a cache flag),
not separate wire functions.

## Function 0 — initialize (number of layouts)

Request (`cached=1`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `0` (constant) | — |

Response (at least 1 byte is required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of layouts | — |

## Function 1 — initialize (layout description by index)

For each index `0..count-1` the client sends function 1.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | layout index | — |

Response (at least 6 bytes are required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | layout command byte (cached, sent as byte 0 in `setLayout?`) | — |
| 1 | 1 | layout type (0..10 → A..J; index into the jump table) | — |
| 2 | 4 | layout parameters (per-layout sizes, cached; see the table below) [asm] | — |

Per-type caching in `initialize` (jump table at 10049123c, index table at 1029a01be) [asm].
`rN` is response byte N. Each layout also has a "supported" flag byte that is set to 1 after
caching. `LayoutXInfo` fields are `size_t` values returned by `layoutXSupported`.

| Type (byte 1) | Layout | Command byte cache | Cached parameters | `LayoutXInfo` fields (in order) | Supported flag |
|---|---|---|---|---|---|
| 0 | — | — | the scan loop stops at the first type-0 entry | — | — |
| 1 | A | `+0xF8` = r0 | none | — | `+0xF9` |
| 2 | B | `+0xFA` = r0 | none | — | `+0xFB` |
| 3 | C | `+0xFC` = r0 | none | — | `+0xFD` |
| 4 | D | `+0xFE` = r0 | `+0xFF` = r2 | [r2] | `+0x100` |
| 5 | E | `+0x101` = r0 | `+0x102` = r3, `+0x103` = r2 | [r3, r2] | `+0x104` |
| 6 | F | `+0x105` = r0 | `+0x106` = r2, `+0x107` = r3 | [r2, r3] | `+0x108` |
| 7 | G | `+0x109` = r0 | `+0x10A` = r2, `+0x10B` = r3 | [r2, r3] | `+0x10C` |
| 8 | H | `+0x10D` = r0 | `+0x10E` = r2, `+0x10F` = r3 | [r3, r2] | `+0x110` |
| 9 | I | `+0x111` = r0 | `+0x112..0x115` = r2..r5 (4-byte copy) | [r3, r2, r5, r4] | `+0x116` |
| 10 | J | `+0x117` = r0 | `+0x118..0x11B` = r2..r5 (4-byte copy) | (more complex getter, not broken down) | — |
| >10 | — | entry skipped | — | — | — |

The 4-byte copies for I and J use `ushll`/`xtn` on a 32-bit load; that is a plain byte copy,
not a permutation. The cached values are the per-zone lengths that `setLayoutD..J` use to size
the request (`setLayoutD` allocates `r2 + 3` bytes). The field names of `LayoutXInfo` are not
in the agent's code.

The handler by type (byte 1) unpacks the command byte and the sizes into the cache
(`this+0xF8` and onward). The exact correspondence of the remaining bytes to the field sizes for each
layout is poorly extracted from the code — see "Not decoded".

## Function 2 — setIdle

Request: empty. Response is not decoded.

## Function 3 — setLayoutA..J

All `setLayout?` send function 3. Before sending, layout support is checked
with a virtual call (its own vtable slot per layout: A=+0xB8, B=+0xC8, C=+0xD8,
D=+0xE8, E=+0xF8, F=+0x108, G=+0x118, H=+0x128, I=+0x138). Byte 0 of the request is the command
byte of that layout, cached during `initialize`.

### setLayoutA — request 1 byte

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | command byte of layout A (cache `this+0xF8`) | — |

### setLayoutB — request 1 byte

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | command byte of layout B (cache `this+0xFA`) | — |

### setLayoutC — request 2 bytes

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | command byte of layout C (cache `this+0xFC`) | — |
| 1 | 1 | parameter (uint8) | — |

### setLayoutD..J — variable length

Common request prefix:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | layout command byte (cache) | — |
| 1 | 2 | 16-bit value from the `Layout?` structure (copied raw) | little-endian |
| 3.. | variable | layout zone data (see "Not decoded") | — |

None of the `setLayout?` responses are decoded.

## Client-side helpers (not wire functions)

- `layoutASupported..layoutJSupported` — call `initialize` and return the cached flag indicating
 support for the corresponding layout.

## Notifications

Not found in this class (`onFeatureReport`/`onUnexpectedResponse` are absent).

## Not decoded

- The full layout of zone data in the `setLayoutD..J` requests (function 3). The request body
 is assembled with variable length: after the prefix (command byte + 16-bit value) come
 one or more groups of bytes whose lengths are taken from the sizes cached during
 `initialize` (`this+0xFF` for D; `this+0x102`/`0x103` for E; `this+0x112..0x115` for I
 and so on). Each group is copied from the `Layout?` structure (a vector or scalar field,
 chosen by the sign bit of a flag in the structure), the element type being
 `IFeature8081PerKeyLighting::RgbIndividualZones`. The specific offsets and the semantics of the
 fields cannot be reliably reconstructed.
- (Resolved: see the per-type table under function 1.) The names of the `LayoutXInfo` fields.
