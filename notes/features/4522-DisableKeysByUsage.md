# 0x4522 DisableKeysByUsage

Class: `devio::Feature4522DisableKeysByUsage` (synchronous methods via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Field names are absent in the code (arguments are unnamed, types are `int&`, `std::vector<int>`). There are no trace strings in the class.

## Function 0 — GetCapabilities

Synchronous call `+0x18`, func 0. No parameters.

Response (at least 1 byte required, otherwise `ErrorStatus = 2`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | number (argument `int&`); maximum number of disableable keys [?] | — |

## Function 1 — DisableKeys

Synchronous call `+0x18`, func 1. Argument — `std::vector<int>` (list of key usage codes).
From each `int` only the low byte is written into the parameters. No more than 15 usage bytes are sent per packet; if the vector has more elements, the remainder is sent recursively (a repeated call to `DisableKeys` via `+0xb8`).

Request (up to 15 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | usage code of key 0 (low byte of `int`) | — |
| 1 | 1 | usage code of key 1 | — |
| … | 1 | … (up to 15 of them) | — |

The response is not decoded.

## Function 2 — EnableKeys

Synchronous call `+0x18`, func 2. Argument — `std::vector<int>`.
Before sending, the maximum is read from `GetCapabilities` (call `+0xb0`); the number of sent bytes is limited to `min(vector size, maximum)`. The low byte of each `int` is written into the parameters.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | usage code of key 0 (low byte of `int`) | — |
| … | 1 | … (up to the value from GetCapabilities) | — |

The response is not decoded.

## Function 3 — EnableAllKeys

Synchronous call `+0x18`, func 3. No parameters. The response is not decoded.

## Notifications

None (`onFeatureReport`/`onUnexpectedResponse` are absent from the class).

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature (no `feature_4522*` /
`devio_feature_4522*` symbol, no log string, no caller outside the devio class) [code]. The remaining
[?] cannot be resolved from the agent's code.
