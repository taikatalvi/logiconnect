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

Byte 0 of the response is not read by the parser [code]; whether it echoes connectionType is not visible [?].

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

The event handler type is `Event::*(ConnectionType, ReportRate)` [code] (bind vtable
`0x102e9d1a8`), so the two payload bytes are:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | connectionType (same enum as the function 0/2 request byte) [code] | — |
| 1 | 1 | reportRate (same encoding as function 2/3) [code] | — |

## Consumers in the agent

No higher-level code in the agent uses 0x8061 (or 0x8060) [code]: there is no
`logi::devices::feature_8061_*` wrapper and nothing outside `devio::` references the interface. The
UI-side `logi.protocol.mouse.ReportRate { uint32 value }` / `ReportRates { repeated uint32 rates }`
messages exist, but no code path in this agent converts them to 0x8061 bytes. Therefore the
numeric values of `ReportRate` / `ConnectionType` and the meaning of each bit of the
`supportedReportRates` mask cannot be confirmed from this binary [?]. (Public HID++ documentation
describes a rate index and a bit-per-rate mask; that is not verified here.)
