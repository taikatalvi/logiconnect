# 0x8060 ReportRate

Class: `devio::Feature8060ReportRate` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetReportRateList

Request: empty. `cached = 0`.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportRateList — bit mask of supported rates | — |

## Function 1 — GetReportRate

Request: empty. `cached = 0`.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportRate — valid value 1..8 | — |

The check `*byte0 - 9 > 0xfffffff7` (unsigned) accepts only values 1..8, otherwise
the trace is "invalid report rate".

## Function 2 — SetReportRate

Request (`cached = 0`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportRate — valid value 1..8 | — |

The same 1..8 range check before sending. The response is not decoded.
Error trace: `SetReportRate failed (%dms)` — the rate value corresponds to the period in ms.

## Notifications

None found in this class (`onFeatureReport`/`onUnexpectedResponse` absent).
