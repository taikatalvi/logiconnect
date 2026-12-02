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

The flags bits are not decoded in the code (the byte is copied as is); no caller in the agent tests them [?].

## Function 4 — GetCtrlIdReporting

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Response (at least 3 bytes needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (echo; bytes 0–1 are not read by the code) | big-endian |
| 2 | 1 | reportingFlags — reporting flags byte | — |

Only byte 2 (reportingFlags) is read; bytes 0–1 are not read. The individual bits of
reportingFlags are not decoded in the code. By analogy with 0x1B04 (where the agent's own writes bind bit 0 = divert) bit 0 is the divert bit — consistent with the `diverted = bit 0` extraction in `onUnexpectedResponse` below [asm]; other bits [?].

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
the handler is not checked (the argument is never read) [asm]. The payload is four 16-bit fields (pressed control IDs):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cid[0] | big-endian |
| 2 | 2 | cid[1] | big-endian |
| 4 | 2 | cid[2] | big-endian |
| 6 | 2 | cid[3] | big-endian |

The payload length **is** checked (fewer than 8 bytes → no event) [asm @ 0x1003aec50]. The four values form the `vector<unsigned int>` of `KeyReport::onKeyChange` [code].

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature: there is no
`feature_1b03*` / `devio_feature_1b03*` symbol, no log string and no caller outside the devio class
itself [code]. The agent therefore never sends these commands in practice, and the remaining
field names cannot be bound from the agent's code; they stay [?]. For the closely related
0x1B04 layout as actually used see `1B04-SpecialKeys.md` and `../11-buttons-mapping.md`.
