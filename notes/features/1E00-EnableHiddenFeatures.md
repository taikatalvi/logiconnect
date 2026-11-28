# 0x1E00 EnableHiddenFeatures

Class: `devio::Feature1E00EnableHiddenFeatures` (synchronous; commands through vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetEnableHiddenFeatures

Signature: `GetEnableHiddenFeatures(bool& out)`. Function number 0 is hard-coded in the slot +0x18 call.

Request: no parameters.

Response (needs at least 1 byte, otherwise error code 2 and the string "response too short"):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | state: `out = (byte == 1)` | — |

## Function 1 — SetEnableHiddenFeatures

Signature: `SetEnableHiddenFeatures(bool enable)`. Function number 1 is hard-coded.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | enable (0/1) | — |

Response: only the presence of at least 1 byte is checked (otherwise error code 2); the value is not parsed.

## Notifications

There is no `onFeatureReport` handler in the class.

## Not decoded

- None (both methods are decoded).
