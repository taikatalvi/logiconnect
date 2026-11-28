# 0x1B00 SpecialKeys

Class: `devio::Feature1B00SpecialKeys` (synchronous, commands via vtable slot `+0x18`).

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
| 0 | 1 | index — ordinal of the control ID (0..count-1) | — |

Response (at least 5 bytes needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 2 | taskId (tid) | big-endian |
| 4 | 1 | flags | — |

The bits of the flags field are not decoded in the code (the byte is simply copied into the output parameter) [?].

## Notifications

`onFeatureReport(int, vector<Byte>)` — produces the event
`IIFeature1B00SpecialKeys::KeyReport` (trace `Feature1B00SpecialKeys::KeyReport::onKeyChange`).
The event number is not checked in the handler (the function argument is ignored) [?].

The payload is four 16-bit fields in a row (list of currently pressed control IDs):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cid1 [?] | big-endian |
| 2 | 2 | cid2 [?] | big-endian |
| 4 | 2 | cid3 [?] | big-endian |
| 6 | 2 | cid4 [?] | big-endian |

The payload length is not checked before reading 8 bytes. The names cid1..cid4 are given by inference
(the trace does not name the individual fields) [?].
