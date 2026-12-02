# 0x1806 ConfigurableDeviceProperties

Class: `devio::Feature1806ConfigurableDeviceProperties` (synchronous; commands via vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
There are no trace strings with field names in the class; names are taken from method signatures,
and where a field's meaning is not visible in the code it is marked `[?]`.

## Function 0 — getDeviceNameMaxCount

Signature: `getDeviceNameMaxCount(unsigned int& out)`. Called with cached=1.

Request: no parameters.

Response (at least 1 byte needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | maximum number of name characters → `out` | — |

## Function 1 — setDeviceName

Signature: `setDeviceName(unsigned int charOffset, std::vector<Byte> data, unsigned int param4)`.
The method sends the name in chunks: one packet holds the offset byte + at most 15 name bytes.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | charOffset — index of the first character in this chunk (low byte of `charOffset`) | — |
| 1 | up to 15 | name bytes (`min(len(data), 15)` of them) | — |

Response: not decoded (only success is checked). The remaining data (if longer than 15) is sent
recursively [asm]: slot `+0xb8` is `setDeviceName` itself (vtable address point = symbol + 0x18),
called with `charOffset = (param4 + 1) * n` (n = this chunk's length, 15 for every non-final chunk),
the remaining bytes, and `param4 + 1`. So `param4` is a chunk counter that callers start at 0;
the `charOffset` of later chunks does not depend on the caller's first `charOffset`.

## Function 2 — setDeviceNameCommit

Signature: `setDeviceNameCommit(unsigned int length)`.
Before sending it reads the maximum via +0xb0 (getDeviceNameMaxCount) and clamps `length` to it.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | length — number of written characters, not more than the maximum (low byte) | — |

Response: not decoded.

## Function 3 — setDeviceProperties

Signature: `setDeviceProperties(unsigned int param1)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier/selector [?] (low byte of `param1`) | — |

Response: not decoded.

## Function 4 — setDevicePropertiesV5

Signature: `setDevicePropertiesV5(unsigned int param1, bool flag, unsigned int param3, std::vector<Byte> data)`.
Buffer is exactly 16 bytes.

Request (16 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier/selector [?] (low byte of `param1`) | — |
| 1 | 1 | bit 7 = `flag` [?]; bits 0–6 = `param3 & 0x7f` [?] | — |
| 2 | 14 | data — first 14 bytes of `data` | — |

Response: not decoded.

## Function 5 — getDeviceProperties

Signature: `getDeviceProperties(unsigned int& io1, bool& io2, unsigned int& io3, std::vector<Byte>& outData)`.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier/selector [?] (low byte of `io1`) | — |
| 1 | 1 | bit 7 = `io2` [?]; bits 0–6 = `io3 & 0x7f` [?] | — |

Response (the first 16 bytes are read; there is **no** length check [asm] — @ 0x1003394fc ff.
bytes 0..15 are loaded directly after a successful send; the 14 data bytes are written into
`outData`'s existing buffer without resizing it, so the caller must pre-size it):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property identifier/selector → `io1` [?] | — |
| 1 | 1 | bit 7 → `io2` [?]; bits 0–6 → `io3` [?] | — |
| 2 | 14 | data → `outData` (14 bytes) | — |

The byte 0–1 layout of the request and response matches function 4.

## Notifications

The class has no `onFeatureReport` handler.

## Not decoded

- Names and exact meaning of the property fields (selector, bit 7 flag, 7-bit field) — there is no
 trace with names; derived only from the bit layout.
- Purpose of the `param4` argument in `setDeviceName` (used as an offset multiplier
 during recursive sending).
