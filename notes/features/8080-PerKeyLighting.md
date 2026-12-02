# 0x8080 PerKeyLighting

Class: `devio::Feature8080PerKeyLighting`. Contains synchronous methods (via vtable `+0x18`)
and asynchronous ones (`…Async`, via vtable `+0x38`, the response is decoded in lambdas).

This is NOT the same as `0x8081 PerKeyLighting` — a separate class with a different protocol.

Offsets are counted from byte 4 of the packet. All asynchronous lambdas (SetKeyColorsAsync,
SetAllKeysToColorAsync, FlushAsync) discard the response (`promise<void>`) — these are confirmations.
Colors are raw bytes r, g, b (without byteswap). KeyType is passed as 16-bit big-endian.

## Function 0 — GetInfo

Signature: `GetInfo(LightingInfo&)`. Request empty.

Response (non-zero; bytes are read up to offset 6):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | fieldA [?] (on a device with product id 0xc32b, bit 1 is cleared) | big-endian |
| 3 | 2 | fieldB [?] | big-endian |
| 5 | 2 | fieldC [?] | big-endian |

Byte 2 is not read. The LightingInfo field names are not revealed in the code [?].

## Function 1 — GetKeyTypeInfo

Signature: `GetKeyTypeInfo(KeyType, KeyTypeInfo&)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |

Response (requires at least 4 bytes, otherwise errcode=2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | fieldA [?] | big-endian |
| 2 | 1 | fieldB [?] | — |
| 3 | 1 | fieldC [?] | — |
| 4 | 1 | fieldD [?] | — |

## Function 2 — GetKeyColors

Signature: `GetKeyColors(KeyType, PersistenceOptions, std::vector<KeyColorCombination>&)`.

Multi-packet read: the number of keys for the keyType is obtained via vtable `+0xb8`, then in a loop
of 14 keys per packet a request is sent:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |
| 2 | 2 | startIndex | big-endian |
| 4 | 1 | persistenceOptions | — |

Response: bytes 0..3 — header (echo of keyType and index), then records of 4 bytes per key,
starting at offset 4. Records with keyID==0 are skipped:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | echo: keyType (2, BE) + index (2, BE) | big-endian |
| 4 | 4×N | KeyColorCombination records: [keyID, r, g, b] (N≤14) | — |

## Function 3 — SetKeyColors / SetKeyColorsAsync

Signature: `SetKeyColors(KeyType, std::vector<KeyColorCombination> const&)` (+ Async).

The `KeyColorCombination` list is first passed through `c330Fix` (see below). Then
a request is formed from 14 records per packet; if there are more records, the remainder is sent recursively
(sync: vtable `+0xd0`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |
| 2 | 2 | count — number of records in this packet | big-endian |
| 4 | 4×count | records [keyID, r, g, b] (count≤14, buffer up to 60 bytes) | — |

Response — confirmation.

## Function 4 — SetAllKeysToColor / SetAllKeysToColorAsync

Signature: `SetAllKeysToColor(KeyType, Byte r, Byte g, Byte b)` (+ Async). Request, 5 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |
| 2 | 1 | r | — |
| 3 | 1 | g | — |
| 4 | 1 | b | — |

Response — confirmation.

## Function 5 — FlushLEDS / FlushAsync

Signature: `FlushLEDS` (+ `FlushAsync`). Request empty, response — confirmation.
(`FlushAsync` has two lambdas — retry/continuation, both discard the response.)

## c330Fix (helper, not a separate command)

Signature: `c330Fix(KeyType, std::vector<KeyColorCombination> const&)`. A quirk of a specific
device: if the device's product id (vtable `+0x48` → `+0xa8`) == `0xc330` and keyType == `0x40`,
the list is filtered — only records with keyID ∈ {1, 2} (`firstByte - 1 < 2`) remain; otherwise
a copy of the list is returned as is. The result is used in SetKeyColors.

## Notifications

There is no `onFeatureReport` in the class.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature8080PerKeyLighting` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature8080PerKeyLighting>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
