# 0x1B03 SpecialKeys

Class: `devio::Feature1B03SpecialKeys` (synchronous, commands via vtable slot `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetCount

Request: no parameters.

Response (at least 1 byte needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of control IDs | — |

## Function 1 — GetCtrlIdInfo

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index — ordinal of the control ID | — |

Response (at least 5 bytes needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 2 | taskId (tid) | big-endian |
| 4 | 1 | flags | — |

The flags bits are not decoded in the code (the byte is copied as is) [?].

## Function 4 — GetCtrlIdReporting

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Response (at least 3 bytes needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (echo) [?] | big-endian |
| 2 | 1 | reportingFlags — reporting flags byte | — |

Only byte 2 (reportingFlags) is read; bytes 0–1 are not read. The individual bits of
reportingFlags are not decoded in the code [?].

## Function 5 — SetCtrlIdReporting

First `Feature::set_configured` is called; on failure the command is not sent
(trace `set_configured failed`).

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | reportingFlags | — |

Response: not decoded (only the command's success is returned).

## Notifications

### onUnexpectedResponse(func, swid, data)

Trace: `onUnexpectedResponse(func=%d, swid=0x%x)`, then
`sending OnKeyDiverted(swid=0x%x control=%d, diverted=%d)`.

Produces the event `IIFeature1B03SpecialKeys::KeyReport` (`OnKeyDiverted`) with fields:
`swid` = the swid argument (param_2) and from the data:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | control (cid) | big-endian |
| 2 | 1 | diverted — bit 0 of the byte at offset 2 | — |

The data length is not checked before reading.

### onFeatureReport(int, data)

Produces the event `IIFeature1B03SpecialKeys::KeyReport` (`onKeyChange`). The event number in
the handler is not checked [?]. The payload is four 16-bit fields (pressed control IDs):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cid1 [?] | big-endian |
| 2 | 2 | cid2 [?] | big-endian |
| 4 | 2 | cid3 [?] | big-endian |
| 6 | 2 | cid4 [?] | big-endian |

The payload length is not checked before reading 8 bytes. The names cid1..cid4 are given by inference [?].
