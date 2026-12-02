# 0x8110 MouseButtonSpy

Class: `devio::Feature8110MouseButtonSpy` (synchronous, has `onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
There are no trace strings.

## Function 0 — GetButtonCount

Request: empty.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | number of buttons | — |

## Function 1 — StartSpy

Request: empty. The response is not decoded (only an indicator of a non-empty response).

## Function 2 — StopSpy

Request: empty. The response is not decoded.

## Function 3 — GetButtonMap

Request: empty.

Response (requires at least 16 bytes): 16 bytes of the button map are copied into the output vector.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | button map (16 bytes) | — |

## Function 4 — SetButtonMap

Request: 16 bytes of the button map (the buffer is allocated for 16 bytes, the input vector is copied into
it). The vector's end pointer in the code is at +2 bytes and is not updated after the
copy — probably a code artifact, the payload is the 16-byte map [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | button map (16 bytes) | — |

Response: requires at least 16 bytes (only a success indicator).

## Notifications — `onFeatureReport(event, data)` — button-press spy

Only event `0` is handled; a payload of at least 8 bytes is required.
A 16-bit value is read from offset 0 (big-endian) — the button state; a
`Report::onButtonReport` is formed. The remaining payload bytes are not decoded in this build.

| Event number | Payload | Event |
|---|---|---|
| 0 | offset 0, 2 bytes, big-endian (button state) | `Report::onButtonReport` |

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature (no `feature_8110*` /
`devio_feature_8110*` symbol, no log string, no caller outside the devio class) [code]. The remaining
[?] cannot be resolved from the agent's code.
