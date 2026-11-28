# 0x2400 HybridTracking

Class: `devio::Feature2400HybridTracking` (synchronous, with notifications via
`onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — IsHybridEngineEnabled

Request: empty.

Response (at least 1 byte required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | engine enabled (`1` → true) | — |

## Function 1 — EnableHybridEngine

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | enable (bool) | — |

The response is not decoded.

## Function 2 — GetHybridReportingMode

Request: empty.

Response (at least 1 byte required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportingMode (signed byte) | — |

The value is treated as signed: `-1, 0, 1` are valid (otherwise the trace `UnknownMode`),
then it is mapped to the `HybridReporting::Mode` enum via the table `DAT_10298ace8` at index
`(mode + 1) * 4`.

## Function 3 — SetHybridReportingMode

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportingMode (byte of enum `HybridReporting::Mode`) | — |

The response is not decoded.

## Notifications — onFeatureReport

All events require a payload of ≥ 16 bytes.

Event 15 (`0x0F`): the entire payload is copied as is into `Report` (raw buffer).

Event 1: handled by the `speedReport` method (marked `?` in `02-feature-functions.md` —
it is a notification parser, not a request function). Payload layout:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] | — |
| 1 | 2 | signed value [?] | big-endian |
| 3 | 2 | signed value [?] | big-endian |
| 5 | 2 | signed value [?] | big-endian |
| 7 | 2 | signed value [?] | big-endian |
| 9 | 2 | value (unsigned) [?] | big-endian |
| 11 | 2 | value (unsigned) [?] | big-endian |
| 13 | 1 | not read | — |
| 14 | 2 | value (unsigned) [?] | big-endian |

The field names (probably speed/delta components) are not recovered from the code [?].
The byte at offset 13 is skipped by the parser.

## Not decoded

- The field names of event 1 (`speedReport`).
- The mapping of `reportingMode` values (-1/0/1) to `HybridReporting::Mode` enum names
 (table `DAT_10298ace8`).
