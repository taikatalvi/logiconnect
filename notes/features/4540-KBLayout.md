# 0x4540 KBLayout

Class: `devio::Feature4540KBLayout` (synchronous method via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetKeyboardLayout

Synchronous call `+0x18`, func 0. No parameters. The last call argument is 1 (the response is cached).
Trace: `GetKeyboardLayout(layout = %d)`.

Response (at least 1 byte required, otherwise `ErrorStatus = 2`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | layout (argument `int&`) | — |

## Notifications

None (`onFeatureReport`/`onUnexpectedResponse` are absent from the class).
