# 0x0001 FeatureSet

Class: `devio::Feature0001FeatureSet` (asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

In both methods the behavior depends on the value returned by the virtual call
`this->vtable[+0x88]` (judging by its use — the feature protocol). The special branch is value 4.
Below it is called "protocol 4"; that it is Centurion is a guess [?].

## Function 0 — GetCount

The function number is taken from `notes/02-feature-functions.md`: in the code the call arguments
of slot `+0x38` are not recovered (`(**(code **)(*in_x0 + 0x38))(&local_260)`), so in the code the
number is not directly visible [?].

Request: no parameters (the parameter vector stays empty) [?] — for the same reason.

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
key — the feature index); what happens on a hit was not read [?].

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

Correspondence of bits to names: in the result structure, after featureID the attributes lie in the order
bit 5, bit 6, bit 7, bit 4. If the order of the structure fields matches the order in the trace,
then bit 5 = engineeringHidden, bit 6 = swHidden, bit 7 = obsolete, bit 4 = profile [?] —
the code analysis did not reveal the arguments of the trace call, so this is only a matching of orders.

The synchronous wrapper `GetFeatureID(index, uint* id, bool*, bool*, bool*, uint* version, bool*)`
(marked `?` in the number table) does not send its own command: it calls the asynchronous
`GetFeatureId` (slot `+0xb8`) and unpacks the result: three `bool`s in a row — bits 5, 6, 7,
the last `bool` — bit 4.

## Notifications

There is no `onFeatureReport` in the class.

## Not decoded

- The function number and the emptiness of the `GetCount` parameters are not directly visible in the code (see above).
- The cache-hit branch in `GetFeatureId` with protocol 4.
- The correspondence of the flag bits to the names from the trace.
