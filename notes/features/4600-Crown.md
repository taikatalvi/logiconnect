# 0x4600 Crown

Class: `devio::Feature4600Crown` (synchronous methods via vtable `+0x18`; `onUnexpectedResponse` and `onFeatureReport` publish the event `CrownEvent`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The fields populate members of the `IIFeature4600Crown::CrownInfo` / `CrownMode` / `CrownEvent` structures, but the member names are absent in the code. Short responses are zero-padded to the required length.

## Function 0 — GetInfo

Synchronous call `+0x18`, func 0. No parameters. The last call argument is 1 (cached).
Populates `CrownInfo*`. At least 6 bytes required (missing ones are zero-padded).

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bit 0 | flag [?] | — |
| 0 | bit 1 | flag [?] | — |
| 0 | bit 2 | flag [?] | — |
| 0 | bit 3 | flag [?] | — |
| 0 | bit 4 | flag [?] | — |
| 0 | bit 5 | flag [?] | — |
| 1 | bit 0 | flag [?] | — |
| 1 | bit 1 | flag [?] | — |
| 1 | bit 2 | flag [?] | — |
| 1 | bit 3 | flag [?] | — |
| 2 | 2 | 16-bit value [?] | big-endian (`>>8 \| <<8`) |
| 4 | 2 | 16-bit value [?] | big-endian |

## Function 1 — GetMode

Synchronous call `+0x18`, func 1. No parameters. Populates `CrownMode*`. At least 5 bytes required (zero-padded).

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value [?] | direct copy (no swapping) |
| 2 | 1 | byte field [?] | — |
| 3 | 1 | byte field [?] | — |
| 4 | 1 | byte field [?] | — |

## Function 2 — SetMode

Synchronous call `+0x18`, func 2. Before sending, `Feature::set_configured` is called (on failure — trace `set_configured failed`). Argument `CrownMode*`; a 5-byte request is built from the same fields that GetMode reads, and the response reads the same structure (at least 5 bytes).

Request (5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value (from `CrownMode`, offset 0) [?] | direct copy |
| 2 | 1 | byte field (from `CrownMode` offset 4) [?] | — |
| 3 | 1 | byte field (from `CrownMode` offset 8) [?] | — |
| 4 | 1 | byte field (from `CrownMode` offset 0xc) [?] | — |

Response: same as GetMode (at least 5 bytes, same offsets/fields).

## Notifications

### onUnexpectedResponse(func, swid, data) @ 100417880

Publishes `IIFeature4600Crown::CrownEvent`. (The trace string was erroneously copied from `Feature1B04SpecialKeys`: `onUnexpectedResponse(func=%d, swid=0x%x)`.) `swid` and the data bytes are placed into the event in the same layout as the GetMode response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value [?] | direct copy |
| 2 | 1 | byte field [?] | — |
| 3 | 1 | byte field [?] | — |
| 4 | 1 | byte field [?] | — |

### onFeatureReport(event, data) @ 100418078

Publishes `IIFeature4600Crown::CrownEvent`. Condition: `event == 0` and data length ≥ 15 bytes, otherwise the event is not formed. Read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte field [?] | — |
| 1 | 1 | byte field [?] | — |
| 2 | 1 | byte field [?] | — |
| 3 | 4 | 32-bit value [?] | direct copy (no swapping) |
| 14 | 2 | 16-bit value [?] | big-endian (`>>8 \| <<8`) |

## Not decoded

- The mapping of the read bytes to the member names of the `CrownInfo`/`CrownMode`/`CrownEvent` structures — the names are absent in the code.
