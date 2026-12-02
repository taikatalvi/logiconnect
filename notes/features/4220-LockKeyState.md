# 0x4220 LockKeyState

Class: `devio::Feature4220LockKeyState` (synchronous, with an `onFeatureReport` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,0,&params,&resp,0)`.

## Function 0 — GetLockState

Request: no parameters (empty vector).

Response (at least 1 byte required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `lockStates` — bit 0 = Num Lock, bit 1 = Caps Lock, bit 2 = Scroll Lock | — |

Bits [asm]: the agent's change callback (`devio_feature_4220::start()::$_0` @ 0x10090f3dc) XORs old and new
masks and emits `GenericNotification.num_lock` for bit 0, `caps_lock` for bit 1, `scroll_lock` for bit 2.

The field name is taken from the trace string `GetLockState(*lockStates = %d)`.

## Notifications — `onFeatureReport(num, data)`

`num` (int) — the event number; it is not checked against a value in the code. At least 1 byte required.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `lockStates` (the same mask as in function 0) | — |

The event `IIFeature4220LockKeyState::Report` is generated.
