# 0x1814 ChangeHost

Class: `devio::Feature1814ChangeHost` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
All commands are called through slot `+0x18` (caching disabled, last argument 0),
except the asynchronous SetCurrentHost branch (see below).

## Function 0 — GetHostInfo

Request: no parameters.

Response (at least 2 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | nbHost — number of hosts | — |
| 1 | 1 | currHost — current host | — |
| 2 | 1 | flags | — |

Trace string: `GetHostInfo( *nbHost = %d, *currHost = %d *flags = %d)`. Byte 2
(flags) is read without a separate length check — when the response is exactly 2 bytes the buffer
is padded with a zero before reading.

## Function 1 — SetCurrentHost

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | currHost | — |

The method's second argument (`bool`) selects the send method: when `true` — synchronously through
slot `+0x18`, when `false` — through slot `+0x28` (future, the response is not awaited directly).
Trace string: `SetCurrentHost(currHost = %d)`. The response is not decoded.

## Function 2 — GetCookies

Request: no parameters.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | whole response | cookies — block of bytes, copied to the caller as is | — |

The response length is returned via `*param_1` (limited by the caller's buffer size).
The large loop in the code is a byte-by-byte copy of the block, with no byte reordering.

## Function 3 — SetCookie

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex | — |
| 1 | 1 | cookie | — |

Trace string: `SetCookie(hostIndex = %d cookie = %d )`. The response is not decoded; on
success the class locally emits a `CookieChange` event (internal Producer, not a packet).

## Function 4 — GetCapabilities

Request: no parameters.

Response (at least 1 byte needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bit 0 | "firmware coupled-switch capable" flag (bool); the remaining bits are not read | — |

The only consumer, `logi::devices::feature_1814_change_host::is_fw_coupled_switch_capable`
@ 1009ba324, calls `GetCapabilities(bool*)` (interface slot +0x30) only when the feature version
(slot +0x78) is ≥ 2 and returns the bool as is. [asm] (Coupled switch = several devices that
follow each other's host change, see the `/coupled_easy_switch/...` routes.)

## Notifications

`onFeatureReport(event, data)` @ 10033bfcc: only the event with number 0 is handled,
at least 2 bytes needed. Trace string:
`Received ChangeHostRequestedEvent: from: %u to: %u`. Emits a `ChangeHost` event.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | from — source host | — |
| 1 | 1 | to — target host | — |

## Discrepancies with notes/02

None. The function numbers (0 GetHostInfo, 1 SetCurrentHost, 2 GetCookies, 3 SetCookie,
4 GetCapabilities) match the table.
