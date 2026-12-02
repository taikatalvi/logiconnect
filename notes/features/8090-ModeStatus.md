# 0x8090 ModeStatus

Class: `devio::Feature8090ModeStatus` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetModeStatus

Request: empty. `cached = 0`.

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | ModeStatus — raw copy (without reordering) | little-endian |

## Function 1 — SetModeStatus

Request (`cached = 0`) — 4 bytes, raw copy of the `ModeStatus` structure
(`vector::__append` of 4 zeros, then `*buf = *(uint32*)ModeStatus`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | ModeStatus (4 bytes from the structure) | little-endian |

The read (function 0) takes only 2 bytes from the structure, while the write sends 4 —
the purpose of the upper 2 bytes is not visible in the code [?]. The response is not decoded.

## Function 2 — GetDevConfig

Request: empty. `cached = 0`.

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | DevCapability — raw copy (without reordering) | little-endian |

## Notifications

`onFeatureReport(int, vector)` — only the event `param_1 == 0` with a payload
≥ 2 bytes is handled. A 4-byte word is read from the start of the payload (although the check
requires only 2 bytes) and passed by raw copy into the `IIFeature8090ModeStatus::Report` object
(`onStatusReport` callback). Sent via `Producer<...::Report>`.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature8090ModeStatus` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature8090ModeStatus>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
