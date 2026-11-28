# 0x19C0 ForceSensingButton

Class: `devio::Feature19C0ForceSensingButton` (asynchronous).

Requests are sent through vtable slot `+0x38` (`&resp, this, <func>, &params, <flag>,...`). The function
numbers are visible directly in the calls and match notes/02. Response parsing is in lambdas.
Offsets — from byte 4 of the packet. Pairs of value bytes are read big-endian
(`CONCAT11(hi,lo)` / shifts).

## Function 0 — getCapabilities

Request: no parameters (the 5th argument of the `+0x38` call = 1 [?]).

Response (`GetCapabilitiesResponse`, at least 2 bytes needed, padded with zeros if insufficient):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | capabilities [?] | — |

## Function 1 — getButtonCapabilities

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |

Response (`GetButtonCapabilitiesResponse`, at least 8 bytes needed; byte 0 is not read):

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | bit 0 | flag0 [?] | — |
| 1 | bit 1 | flag1 [?] | — |
| 2 | 2 | value (bytes 2–3) [?] | big-endian |
| 4 | 2 | value (bytes 4–5) [?] | big-endian |
| 6 | 2 | value (bytes 6–7) [?] | big-endian |
| 8 | 1 | value [?] | — |
| 9 | 2 | value (bytes 9–10) [?] | see below |

Bytes 8–10 are packed into a separate 32-bit field in a non-trivial way; the exact grouping cannot be
derived [?]. There is also a length check `< 0x40` for a linked list/vector.

## Function 2 — getButtonConfig

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |

Response (`GetButtonConfigResponse`, at least 4 bytes needed, padded to 5):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | value0 (bytes 0–1) [?] | big-endian |
| 2 | 2 | value1 (bytes 2–3) [?] | big-endian |

## Function 3 — setButtonconfig

Request (5-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |
| 1 | 2 | value0 [?] | big-endian |
| 3 | 2 | value1 [?] | big-endian |

Response (`SetButtonconfigResponse`, at least 5 bytes needed, padded to 6):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | value [?] | — |
| 1 | 2 | value (bytes 1–2) [?] | big-endian |
| 3 | 2 | value (bytes 3–4) [?] | big-endian |

## Function 4 — resetButtonConfig

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | buttonId | — |

Response: the same parsing as function 2 (`GetButtonConfigResponse`: bytes 0–1 BE, bytes 2–3 BE).

## Function 5 — getLayerConfig

Request (1 byte):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | index (layer/button) [?] | — |

Response (`GetLayerConfigResponse`, at least 2 bytes needed; only byte 0 is read):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | layerConfig [?] | — |

## Function 6 — setLayerConfig

Request (2-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | arg0 [?] | — |
| 1 | 1 | arg1 [?] | — |

Response (`SetLayerConfigResponse`, at least 2 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | value (copied as is) | little-endian |

## Notifications

This class has no `onFeatureReport` / `onUnexpectedResponse`.
