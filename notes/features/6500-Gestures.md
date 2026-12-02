# 0x6500 Gestures

Class: `devio::Feature6500Gestures` (synchronous, with notifications).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Field names are taken from the `xTrace2a` trace strings.

## Function 0 — GetGestureCount

Request: no parameters (the last argument of the vtable call = 1, i.e. cached).

Response (at least 1 byte required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | gesture_count | — |

## Function 1 — GetGestureIDInfo

Request (2 bytes, `operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | gesture_index | — |
| 1 | 1 | reserved, 0 | — |

Response (at least 5 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | gesture_id | big-endian |
| 2 | 2 | task_id | big-endian |
| 4 | 1 | flags | — |

## Function 2 — IsEnabled

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | gesture_id | big-endian |

Response (at least 3 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 2 | 1 | enabled | — |

(Bytes 0–1 of the response are not read.)

## Function 3 — Enable

Request (3 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | gesture_id | big-endian |
| 2 | 1 | enable | — |

Response: not decoded (only a success flag).

## Function 4 — GetGestureParam

Request (4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | param_1 [?] (probably gesture_id) | big-endian |
| 2 | 2 | param_2 [?] (probably parameter index) | big-endian |

The names of these two arguments are not named in the trace — marked [?].

Response: the bytes starting from offset 4 (after the 4-byte echo of the request header)
are copied as is into the output vector (`param[...]`), without interpretation.

## Notifications — onFeatureReport

The `event_id` argument (param_1) **is not used**: the payload itself is decoded
(at least 4 bytes), which may contain several consecutive records.

Format of a single record:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | gesture_id | big-endian |
| 2 | 1 | high nibble = EventType, low nibble = payload length (N) | — |
| 3 | N | payload | — |

The next record begins at offset `3 + N`; on crossing the boundary it prints
"additional uncompressed packet coming up!" (decoding up to 16 bytes).

Dispatch by `gesture_id`:

| gesture_id | Handler |
|---|---|
| 0x7101 | handleTapEvent |
| 0x7801, 0x7802 | handleScrollEvent |
| 0x7902, 0x7903, 0x7904 | handleSwipeEvent |
| 0x7b02 | handleZoomEvent |
| 0x7c02 | handleRotateEvent |

EventType values (from the handler logic): 1 = start, 2 = continuation (accumulation),
3 = update with coordinates.

Payload decoding by handler (all 16-bit values are big-endian, signed):

- **handleTapEvent** (0x7101): coordinates are not decoded; gesture_id and
 EventType go into the report.
- **handleScrollEvent** (0x7801/0x7802): when EventType==3 it reads
 payload[0..1] = dx, payload[2..3] = dy, payload[4] = additional byte.
- **handleSwipeEvent** (0x7902..0x7904): when EventType==3 it reads
 payload[0..1] = dx, payload[2..3] = dy, payload[4] = additional byte; when EventType==1
 it computes the direction (up/down/left/right by the sign and magnitude of dx/dy), caches it in this+0x110
 and places it in the report.
- **handleZoomEvent** (0x7b02): when EventType==1 the initial value = payload[0..1]
 (cache this+0x114/+0x118); when EventType==2 it accumulates this+0x118 += payload[0..1];
 the initial and current values go into the report.
- **handleRotateEvent** (0x7c02): same as zoom, but with the cache this+0x11c/+0x120.

## Not decoded

- `SetGestureParam` is listed in `notes/02-feature-functions.md`, but in the class code
 there is no separate function with that name (no header); the function number is not determined.

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature (no `feature_6500*` /
`devio_feature_6500*` symbol, no log string, no caller outside the devio class) [code]. The remaining
[?] cannot be resolved from the agent's code.
