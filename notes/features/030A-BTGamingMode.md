# 0x030A BTGamingMode

Class: `devio::Feature030ABTGamingMode` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).

## Function 0 — getGamingMode

Request: empty.

Response (on an empty response `DevioExceptionCommandResponseTooShort` is thrown):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | gaming mode, bit 0 (`resp[0] & 1`) | — |

## Function 1 — setGamingMode

The method argument is a `bool`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | gaming mode (0/1) | — |

Response: not parsed (`void` promise).

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`, on a non-empty payload) —
`Report::onGamingModeStateChanged`.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | gaming mode, bit 0 (`payload[0] & 1`) | — |
