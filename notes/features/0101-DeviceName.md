# 0x0101 DeviceName

Class: `devio::Feature0101DeviceName` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
There are no `xTrace` strings in this class — field names are by offset, purpose `[?]`.
No code in the agent outside this class calls its methods or reads its response structures
(checked by symbol search), so the unnamed fields cannot be named from the agent.

## Function 0 — getName

Request: empty.

Response (minimum 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] (stored as a separate number in the response) | — |
| 1 | 1 | length of the name string | — |
| 2 | N | name, ASCII (N = byte at offset 1) | — |

Note: offsets 0 and 1 hold two different bytes; byte 1 is used by the code as the string
length, while the purpose of byte 0 is not clear from the code [?].

## Function 1 — setName

Request: the bytes of the name string passed by the caller (`setName(std::string)`); a
terminating null byte is appended to the buffer.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | N | name (string argument) | — |

There is no separate index/offset byte in the request.

Response: none (the lambda calls `promise<void>::set_value`).

## Function 2 — getDefaultName

Request: empty.

Response (minimum 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | N | default name, ASCII (the entire payload, with no length prefix) | — |

## Function 3 — getMaxLength

Request: empty.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | maximum name length | — |

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`) — name change.
Produces the event `Feature0101DeviceName::Event::onDeviceNameChange` (full callback name from
the string table). Payload:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | name length | — |
| 1 | N | name, ASCII (N = byte at offset 0) | — |

If the payload length is ≤ the value in byte 0, `CommandResponseTooShort` is thrown.
