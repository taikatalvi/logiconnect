# 0x2005 ButtonSwapCancel

Class: `devio::Feature2005ButtonSwapCancel` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetSwapMode

Request: no parameters.

Response (needs at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | swapMode — boolean (`*param_1 = byte0 != 0`), no name in the code | — |

## Function 1 — SetSwapMode

Before sending, `Feature::set_configured` is called; on failure the command is not sent.

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | swapMode — boolean (`bool` argument) | — |

Response: only the minimum length is checked (at least 1 byte); the content is not parsed (a success flag is returned).

## Notifications

`onUnexpectedResponse(func, swid, data)` @ 1003e15d8. Parses byte 0 of the payload as a boolean (`cVar1 = data[0] != 0`) and publishes the event `IIFeature2005ButtonSwapCancel::SettingChange` (Producer at offset `this+0xb0`); the function number (`param_2`) is stored in the event object.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | swapMode — boolean (new state) | — |
