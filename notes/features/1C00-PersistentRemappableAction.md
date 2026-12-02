# 0x1C00 PersistentRemappableAction

Class: `devio::Feature1C00PersistentRemappableAction` (synchronous, commands through vtable slot `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Field names do not appear in the trace; the names below are given by inference / by the HID++ standard
and are marked [?] where not confirmed by the code.

## Function 0 — getFeatureInfo

Request: no parameters.

Response (needs at least 2 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | capabilities/flags [?] | big-endian |

## Function 1 — getCount

Request: no parameters.

Response (needs at least 2 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of entries | — |
| 1 | 1 | field1 [?] | — |

Both values are returned as `int` (initialized to -1 on error).

## Function 2 — getCidInfo

Signature: `getCidInfo(Byte, Byte, unsigned int&)`.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | arg0 [?] (index/cid) | — |
| 1 | 1 | arg1 [?] | — |

Response (needs at least 2 bytes, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

## Function 3 — getPersistentAction

Signature: `getPersistentAction(unsigned int cid, Byte, PersistentAction&)`.

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | arg [?] | — |

Response (needs at least 8 bytes, otherwise error code 2) — the `PersistentAction` structure:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | field0 [?] (cid/remap) | big-endian |
| 2 | 1 | field2 [?] | — |
| 3 | 1 | field3 [?] | — |
| 4 | 2 | field4 [?] (remapped value) | big-endian |
| 6 | 1 | field6 [?] | — |
| 7 | 1 | field7 [?] | — |

## Function 4 — setPersistentAction

Signature: `setPersistentAction(unsigned int cid, Byte, Byte, unsigned int, Byte)`.

Request (7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | arg2 [?] | — |
| 3 | 1 | arg3 [?] | — |
| 4 | 2 | value [?] | big-endian |
| 6 | 1 | arg6 [?] | — |

Corresponds to bytes 0–6 of the `PersistentAction` structure from function 3 (byte 7 is absent in the request).
The response is not parsed.

## Function 5 — resetPersistentAction

Signature: `resetPersistentAction(unsigned int cid, Byte)`.

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | arg [?] | — |

The response is not parsed.

## Function 6 — resetToFactorySettings

Signature: `resetToFactorySettings(Byte)`.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | arg [?] | — |

The response is not parsed.

## Notifications

There is no `onFeatureReport` in the class.

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature: there is no
`feature_1c00*` / `devio_feature_1c00*` symbol, no log string and no caller outside the devio class
itself [code]. The agent therefore never sends these commands in practice, and the remaining
field names cannot be bound from the agent's code; they stay [?]. For the closely related
0x1B04 layout as actually used see `1B04-SpecialKeys.md` and `../11-buttons-mapping.md`.

The method signatures are the only typed evidence [code]: `getCount(int&, int&)`,
`getCidInfo(Byte, Byte, unsigned int& cid)`, `getPersistentAction(unsigned int cid, Byte,
PersistentAction&)`, `setPersistentAction(unsigned int cid, Byte, Byte, unsigned int, Byte)`,
`resetPersistentAction(unsigned int cid, Byte)`, `resetToFactorySettings(Byte)`. Button
remapping in the agent is done exclusively through 0x1B04/0x1B06 (`_remap`), never through 0x1C00.
