# 0x1807 ConfigurableProperties

Class: `devio::Feature1807ConfigurableProperties` (synchronous; commands via vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The device is close to 0x0011 PropertyAccess: individual commands + composite wrapper methods
that call them in sequence through the vtable (+0xb0 getPropertyInfo, +0xb8 selectProperty,
+0xc0 readProperty, +0xc8 writeProperty).

## Function 0 — getPropertyInfo

Signature: `getPropertyInfo(Byte id, bool& b1, bool& b2, bool& b3, unsigned short& size)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier (`id`) | — |

Response (at least 3 bytes needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flags: bit 2 → `b1`, bit 1 → `b2`, bit 0 → `b3` | — |
| 1 | 2 | `size` — property size in bytes | big-endian |

The meaning of the flags is confirmed by the error texts in the composite `readProperty(Byte, vector&)`:
- bit 0 = 0 → "The property is not supported";
- bit 1 = 0 → "The property is not present";
- bit 2 ≠ 0 → "The property is corrupted".

## Function 1 — selectProperty

Signature: `selectProperty(Byte id, unsigned short arg2, unsigned short arg3)`.

Request (5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier (`id`) | — |
| 1 | 2 | `arg2` — inferred to be the read offset [?] (composite methods pass 0) | big-endian |
| 3 | 2 | `arg3` [?] (composite methods pass 0) | big-endian |

Response: not decoded.

## Function 2 — readProperty

Signature: `readProperty(std::vector<Byte>& out)`.

Request: no parameters.

Response: the entire response parameter block is copied into `out` as is, without a length check.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | to end of response | next chunk of data for the selected property | — |

## Function 3 — writeProperty

Signature: `writeProperty(std::vector<Byte> const& data)`.

Request: the bytes of `data` are copied as is.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | length of data | bytes to write | — |

Response: not decoded.

## Function 4 — deleteProperty

Signature: `deleteProperty(Byte id)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier (`id`) | — |

Response: not decoded.

## Composite method readProperty(Byte id, vector& out)

Sends no commands of its own:
1. `getPropertyInfo(id)` → flags and `size`; on bit0=0/bit1=0/bit2≠0 — error (texts above).
2. `selectProperty(id, 0, 0)`.
3. Loop until the remaining `size` is 0: `readProperty(chunk)`; takes `min(remaining, 16)` bytes,
 appends to `out`, decreases the remainder.

## Composite method writeProperty(Byte id, vector const& data)

1. `getPropertyInfo(id)` → on bit0=0 error "The property is not supported".
2. `selectProperty(id, 0, 0)`.
3. Loop: send `data` in 16-byte chunks via `writeProperty(chunk)`.

## Notifications

The class has no `onFeatureReport` handler.

## Not decoded

- Exact meaning of `arg2`/`arg3` in `selectProperty` (only the value 0 appears in the code).
