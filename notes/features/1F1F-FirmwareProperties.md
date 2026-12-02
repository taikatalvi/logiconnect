# 0x1F1F FirmwareProperties

Class: `devio::Feature1F1FFirmwareProperties` (synchronous). Calls through vtable slot `+0x18`, the function number is the second argument.

> Note: feature id `0x1F1F` is shared by two classes. The parsing of an individual property (buffer codecs, values, min/max) is in `1F1F-FirmwareProperty.md`.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Many methods accept an `IFeature1F1FFirmwareProperty` object and use its virtual methods:
`+0x18` — index, `+0xa8` — setName, `+0xb0` — setInfo, `+0xb8` — getCurrMinMaxFromBuffer,
`+0xc0` — getCurrFromBuffer, `+0xc8` — setCurrToBuffer. Their analysis is in the neighboring file.

## Function 0 — GetCount

Request: no parameters (empty vector).

Response (at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of properties | — |

Trace: `Feature1F1FFirmwareProperties::GetCount(*count = %d)`.

## Function 1 — GetInfo

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property index (from `property.index`) | — |

Response (at least 16 bytes; byte 0 must match the property index):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index (echo) | — |
| 1 | 1 | the whole byte → setInfo arg4 (type/size byte): low nibble = data size in bytes, bits 4–6 = type (0 int32, 1 float); bit 7 additionally → setInfo arg2 = `canPersist` [asm, 0x1003d9aac] | — |
| 2 | bit 0 | → setInfo arg3 (`this+0x98`): when it is 0, `getCurrMinMaxFromBuffer` replaces min/max with the full int32 range, i.e. "min/max are valid" [asm]; no getter names it [?] | — |
| 2 | bit 1 | → setInfo arg1 = `isReadOnly` (getter reads `this+0x90`) [asm] | — |
| 3 | 12 | buffer for `getCurrMinMaxFromBuffer`: current/min/max | see below |

`getCurrMinMaxFromBuffer` reads three 4-byte integers at sub-offsets 0/4/8 (i.e. response bytes 3–6, 7–10, 11–14) by direct dereference of `int*` → **little-endian**: current, min, max.
The data type/size byte that `setInfo` expects as its fourth argument is response byte 1 itself (`w4 = data[1]`) [asm, 0x1003d9aac].

## Function 2 — GetName

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property index | — |

Response (at least 16 bytes; byte 0 is the index echo):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index (echo) | — |
| 1 | to the end | ASCII name string (char by char, from byte 1) | — |

The assembled string is passed to `property.setName` (`+0xa8`).

## Function 3 — GetValue

Request (2-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property index | — |
| 1 | 1 | 0xFF | — |

Response (at least 16 bytes; byte 0 is the index echo):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index (echo) | — |
| 2 | 4 | current value (`getCurrFromBuffer`, offset 2) | little-endian (copied byte by byte, read as int32/float) |

## Function 4 — SetValue

Request (16-byte buffer, zeroed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property index | — |
| 1 | 1 | constant 4 (`mov w8,#4`), not taken from `dataSizeInBytes`; it equals the size of the value field, name not visible [?] | — |
| 2 | 4 | value to write (`setCurrToBuffer`, offset 2) | little-endian (byte by byte from int32/float) |
| 6 | 1 | 0xFF | — |
| 7 | 9 | zeros (padding) | — |

Response (at least 16 bytes; byte 0 is the index echo): the value is read by `getCurrFromBuffer` from offset 2 (4 bytes, little-endian), as in function 3.

## Function 5 — Subscribe

Request (2-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property index | — |
| 1 | 1 | 0xFF | — |

Response: at least 16 bytes, byte 0 must match the index. The fields are not parsed (a bool success is returned).

## Function 6 — Unsubscribe

Identical to function 5, but with function number 6.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | property index | — |
| 1 | 1 | 0xFF | — |

Response: at least 16 bytes, byte 0 is the index echo; the fields are not parsed.

## Notifications — onFeatureReport

`onFeatureReport(int event, vector<Byte>)`. Only event **0** is handled.
The payload is a list of entries, terminated by the byte `0xFF`:

- the byte at the current offset = property index (if `0xFF` — end of list);
- at offset `(current + 2)` the property value (`getCurrFromBuffer`) starts, of length `dataSizeInBytes` bytes;
- the next entry begins at offset `(current + 2 + dataSizeInBytes)`.

That is, each entry is: `[index][1 skip byte][value, dataSize bytes]`. The value is read little-endian.

## Not decoded / composite

- `GetAll` — not a separate HID++ command: it calls `GetCount`, creates property objects, and in a loop calls `GetValue`/`GetInfo` (`+0xc0`/`+0xb8`) for each index. Debug output `printf("props: %u\n")`.
- `GetPropertyCount`, `GetPropertyAt` — local accessors to the property vector (`this+0x110..0x118`), not commands.
- Resolved: the data size/type byte for `setInfo` is response byte 1 of function 1.
