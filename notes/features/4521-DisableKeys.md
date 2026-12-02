# 0x4521 DisableKeys

Class: `devio::Feature4521DisableKeys` (synchronous, with an `onUnexpectedResponse` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,<cached>)`.

All three methods work with a single mask byte of 5 boolean flags. The specific key
assignments are bound from the agent's higher layer (below).

## Function 0 — GetCapabilities

Method output: `bool& p1, bool& p2, bool& p3, bool& p4, bool& p5`. `<cached>=1`.

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte, initialized to zero; its purpose is not visible in the code [?] | — |

Response (at least 2 bytes required); only byte 0 is read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0, bit 4 | — | `p1` | — |
| 0, bit 3 | — | `p2` | — |
| 0, bit 2 | — | `p3` | — |
| 0, bit 1 | — | `p4` | — |
| 0, bit 0 | — | `p5` | — |

## Function 1 — GetDisabledKeys

Method output: `bool& p1..p5`. `<cached>=0`. The request and response decoding are identical to function 0
(`operator_new(1)`, byte 0 = 0; response >= 2 bytes; bits 4..0 of byte 0 → `p1..p5`).

## Function 2 — SetDisabledKeys

Before sending, `Feature::set_configured` is called; on failure the command is not sent.
Method input: `bool& p1..p5`. `<cached>=0`.

Request (`operator_new(1)`) — byte 0 is assembled from the same bits:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0, bit 4 | — | `p1` | — |
| 0, bit 3 | — | `p2` | — |
| 0, bit 2 | — | `p3` | — |
| 0, bit 1 | — | `p4` | — |
| 0, bit 0 | — | `p5` | — |

Response: the data is not read, only the length is checked (> 1 byte, i.e. at least 2).

## Notifications — `onUnexpectedResponse(func, swid, data)`

Handled only when `func == 2` and the data is non-empty.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | mask byte; unpacked into separate boolean event fields | — |

The storing of `byte0 & 1` into one field is explicitly visible; the remaining bits are distributed into fields
via a vector (NEON) operation; it reflects the same 5-bit mask as functions 0–2 (bit order assumed
identical to SetDisabledKeys [?]).
`swid` is stored as is. The event `IIFeature4521DisableKeys::SettingChange` is generated.

## Key assignment of the bits [asm]

`feature_x4521_disable_keys::apply_configuration` @ 0x100b174e4 reads
`DisableKeys::GetDisableWinKey/InsertKey/ScrollLockKey/NumLockKey/CapsLockKey` and calls
`apply_disable_keys_settings(win, insert, scroll, num, caps)` @ 0x100b1711c, which passes them
in that order as `p1..p5` of `SetDisabledKeys`:

| Bit | Parameter | Key |
|---|---|---|
| 4 | p1 | Win |
| 3 | p2 | Insert |
| 2 | p3 | Scroll Lock |
| 1 | p4 | Num Lock |
| 0 | p5 | Caps Lock |

The same order is used by the protobuf messages `DisableKeysCapabilities {winKey, insertKey,
scrollLockKey, numLockKey, capsLockKey}` and `DisableKeysSettings {disableWinKey, …}` [code].
