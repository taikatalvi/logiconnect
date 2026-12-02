# 0x0001 FeatureSet

Class: `devio::Feature0001FeatureSet` (asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

In both methods the behavior depends on the value returned by vtable slot `+0x88`, which is
`devio::Feature::feature_protocol()` [asm] (from `vtable for devio::Feature0001FeatureSet`,
address point = symbol + 0x18). The special branch is value 4 = `Centurion++` (see
`08-transport-enums.md`). Below it is called "protocol 4". In the response parser the same
condition is a bool captured in the closure (`closure+0xc`) [asm].

## Function 0 — GetCount

Function number 0 [asm]: the call through slot `+0x38` (`devio::Feature::send(int, vector, ...)`)
at 0x1002c2690 passes `w1 = 0`.

Request: no parameters [asm] — the parameter vector passed in `x2` is zero-initialised
(`stp xzr, xzr, [sp,#0x90]; str xzr, [sp,#0xa0]`) and never filled.

Response (at least 1 byte required; an empty response is padded to 1 byte):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | count |

Trace string: `GetCount(* count = %d)`.
With protocol 4 and a nonzero value, the library returns `count - 1`.

The synchronous wrapper `GetCount(unsigned int*)` simply waits for the result of the asynchronous one.

## Function 1 — GetFeatureId

Request (the call of `+0x38` with number 1 is visible in the code):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | featureIndex |

With protocol 4, before sending, the cache is examined under a mutex (a tree at `this+0xf8`,
key — the feature index). On a hit no command is sent: the cached record (featureID, the four
flag bytes, version) is copied into a new promise, which is made ready immediately, and its future
is returned [code].

Response, normal case (protocol not 4; a response shorter than 5 bytes is padded to 5):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | featureID, big-endian |
| 2 | 1 | flags: bit 7, bit 6, bit 5 — three separate attributes |
| 3 | 1 | version |

Response with protocol 4 (several records in one response):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | number of records N |
| 1 + 4·i | 2 | featureID of record i, big-endian |
| 3 + 4·i | 1 | flags of record i: bits 7, 6, 5 and additionally bit 4 |
| 4 + 4·i | 1 | version of record i |

Record 0 is the response to the requested index. Records 1..N-1 are placed into the cache under keys
`featureIndex + i` (so the following indices need not be requested).
Bit 4 is read only with protocol 4, otherwise the attribute is always 0.

Trace string:
`GetFeatureID(featureIndex, *featureID, *engineeringHidden, *swHidden, *obsolete, *profile, *version)`.

Correspondence of bits to names [asm] — read from the varargs stored for the trace call at
0x1002c7438 (`[sp]` = featureIndex, `[sp+8]` = featureID, `[sp+0x10]` = bit 5,
`[sp+0x18]` = bit 6, `[sp+0x20]` = bit 7, `[sp+0x28]` = bit 4, `[sp+0x30]` = version):

| Flags bit | Name |
|---|---|
| 7 | obsolete |
| 6 | swHidden |
| 5 | engineeringHidden |
| 4 | profile (read only with protocol 4) |

In the result structure (`+0x14c` featureID u32, `+0x150..+0x153` = bit 5, bit 6, bit 7, bit 4,
`+0x154` version) the order is the same as in the trace. This matches the `devio::Feature`
accessors `obsolete()`, `sw_hidden()`, `eng_hidden()`, `profile()` (vtable slots +0x50..+0x68).

The synchronous wrapper `GetFeatureID(index, uint* id, bool*, bool*, bool*, uint* version, bool*)`
(marked `?` in the number table) does not send its own command: it calls the asynchronous
`GetFeatureId` (slot `+0xb8`) and unpacks the result: three `bool`s in a row — bits 5, 6, 7,
the last `bool` — bit 4.

## Notifications

There is no `onFeatureReport` in the class.

## Not decoded

Nothing open in this note (all three earlier items resolved, see above).
