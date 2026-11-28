# 0x8061 ExtendedAdjustableReportRate

Class: `devio::Feature8061ExtendedAdjustableReportRate` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetDeviceCapabilities

Request (`cached = 1`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | connectionType | — |

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 1 | supportedReportRates — bit mask | — |

Byte 0 of the response is not used (probably an echo of connectionType) [?].

## Function 1 — GetActualReportRateList

Request: empty. `cached = 1`.

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 1 | supportedReportRates — bit mask | — |

Byte 0 of the response is not used [?].

## Function 2 — GetReportRate

Request (`cached = 0`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | connectionType | — |

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportRate | — |

## Function 3 — SetReportRate

Request (`cached = 0`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportRate | — |

The response is not decoded.

## Notifications

`onFeatureReport(int, vector)` — only the event `param_1 == 0` with a payload
≥ 2 bytes is handled. The first 2 bytes of the payload are copied raw (without reordering) into the
`IIFeature8061ExtendedAdjustableReportRate::Event` object (`ReportRateInfoEvent`), sent
via `Producer<...::Event>`. Decoding of individual fields inside the payload is not performed;
the byte order is as in the packet (raw copy).
