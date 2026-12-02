# 0x0011 PropertyAccess

Class: `devio::Feature0011PropertyAccess` (synchronous, all calls via vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
There are no trace strings with field names in the class (only error messages), so the field names are
taken from the method signatures and error texts; where there is no name — marked `[?]`.

## Function 0 — getPropertyInfo

Signature: `getPropertyInfo(Byte, bool&, bool&, bool&, unsigned short&)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier (first argument `Byte`) | — |

Response (at least 3 bytes required, otherwise error code 2 and returns false):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flags: bit 2 → 1st `bool&`, bit 1 → 2nd `bool&`, bit 0 → 3rd `bool&` | — |
| 1 | 2 | 4th output parameter `unsigned short&` — property size in bytes (this is how `readProperty(Byte, vector&)` uses it) | big-endian |

The flag names are not visible in `getPropertyInfo` itself. `readProperty(Byte, vector&)`
(@ 0x1002f6490) checks them in this order with these error texts [code]:

| Bit | Meaning | readProperty check |
|---|---|---|
| 0 | supported | 0 → "The property is not supported" |
| 1 | present | 0 → "The property is not present" |
| 2 | corrupted | 1 → "The property is corrupted" |

Only when supported = 1, present = 1, corrupted = 0 does it call `selectProperty(id, 0)` and
then function 2 repeatedly, appending `min(16, remaining)` bytes from each response until the
size from bytes 1–2 is consumed [code]. Each failure sets error code 1.

## Function 1 — selectProperty

Signature: `selectProperty(Byte, unsigned short)`.

Request (5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier | — |
| 1 | 2 | the second argument `unsigned short`; there is no name in the code, inferred to be the read offset [?] (`readProperty(Byte, …)` always passes 0) | big-endian |
| 3 | 2 | always 0 | — |

Response: not parsed (only command success is checked).

## Function 2 — readProperty

Signature: `readProperty(std::vector<Byte>&)`.

Request: no parameters (empty vector).

Response: the whole response parameter block is copied into the output vector as is, without a length check.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | to the end of the response | data of the selected property (the next portion) | — |

## Composite method readProperty(Byte, vector&)

Does not send its own commands, calls the three methods above via vtable (+0xb0, +0xb8, +0xc0):

1. `getPropertyInfo(id)` → flags and size; flag check (see above).
2. `selectProperty(id, 0)`.
3. A loop while the remaining size is not 0: `readProperty(chunk)`; from the response
 `min(remaining, 16)` of the first bytes are taken and appended to the result, the remaining is reduced by this number.

That is, per single call of function 2 no more than 16 bytes of data are used, and the device itself
advances the read position between calls (there is no position in the function 2 request).

## Notifications

There is no `onFeatureReport` handler in the class.

## Not decoded

- The exact names of the three flags in the function 0 response (derived only from the error texts).
- The meaning of the second argument of `selectProperty` (only the value 0 appears in the code).
