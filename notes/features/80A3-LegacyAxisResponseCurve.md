# 0x80A3 LegacyAxisResponseCurve

Class: `devio::Feature80A3LegacyAxisResponseCurve` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

There are no trace strings in the class, it has no notifications, and no higher-level code in the
agent calls it [code]. Field names are inferred from the C++ parameter types (`axis_properties`,
`axis_parameters`) and marked [?] where there is no explicit name in the code; these remain open
because nothing in the agent names them.

## Function 0 — GetInfo

Request: empty.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | → `GetInfo(int*)` out-parameter, zero-extended [code]; by position the number of axes [?] | — |

## Function 1 — GetAxisInfo

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | → first `int*` out-parameter (byte-swapped u16) [code]; name unknown [?] | big-endian |
| 2 | 2 | → second `int*` out-parameter (byte-swapped u16) [code]; name unknown [?] | big-endian |
| 4 | 1 | → third `int*` out-parameter (zero-extended) [code]; name unknown [?] | — |
| 5 | 1 | → `axis_properties*` — a 1-byte type, copied as one byte [code]; meaning unknown [?] | — |

## Function 2 — GetAxisParameters

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |

Response (fields of `axis_parameters`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | parameter 0 [?] | — |
| 1 | 1 | parameter 1 [?] | — |
| 2 | 1 | parameter 2 [?] | — |
| 3 | 1 | flag (only bit 0 is read) [?] | — |

## Function 3 — SetAxisParameters

Request (5 bytes; the fields mirror the response of function 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |
| 1 | 1 | parameter 0 [?] | — |
| 2 | 1 | parameter 1 [?] | — |
| 3 | 1 | parameter 2 [?] | — |
| 4 | 1 | flag [?] | — |

The response is not decoded (only a success indicator).

## Function 4 — GetCalculatedValue

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | axis index | — |
| 1 | 2 | input value | big-endian |

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | calculated value | big-endian |

## Notifications

None found in this class (`onFeatureReport`/`onUnexpectedResponse` absent).
