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

The bits of the flags field are not decoded in the code (the byte is simply copied into the output parameter); no caller in the agent tests them, so bit names stay unconfirmed [?].

## Notifications

`onFeatureReport(int, vector<Byte>)` — produces the event
`IIFeature1B00SpecialKeys::KeyReport` (trace `Feature1B00SpecialKeys::KeyReport::onKeyChange`).
The event number is not checked in the handler — the `int` argument is never read [asm @ 0x1003ab9c4].

The payload is four 16-bit fields in a row (list of currently pressed control IDs):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cid[0] | big-endian |
| 2 | 2 | cid[1] | big-endian |
| 4 | 2 | cid[2] | big-endian |
| 6 | 2 | cid[3] | big-endian |

The payload length **is** checked: fewer than 8 bytes → no event [asm @ 0x1003ab9f4]. The four values
are pushed into the `vector<unsigned int>` passed to `KeyReport::onKeyChange` [code: callback type];
the same 4×BE16 layout is 0x1B04 event 0, whose consumer treats it as the set of currently
pressed (diverted) controls [asm].

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature: there is no
`feature_1b00*` / `devio_feature_1b00*` symbol, no log string and no caller outside the devio class
itself [code]. The agent therefore never sends these commands in practice, and the remaining
field names cannot be bound from the agent's code; they stay [?]. For the closely related
0x1B04 layout as actually used see `1B04-SpecialKeys.md` and `../11-buttons-mapping.md`.
