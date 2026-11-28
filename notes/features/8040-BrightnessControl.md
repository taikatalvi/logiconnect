# 0x8040 BrightnessControl

Class: `devio::Feature8040BrightnessControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — getInfo

Request: empty. `cached = 0`.

Response (requires at least 8 bytes). Fields of the `Info` structure (offsets within the structure, not within the packet):

| Packet bytes | Size | Field (Info) | Byte order |
|---|---|---|---|
| 0–1 | 2 | Info+0 | big-endian |
| 3 | 1 | Info+4 | — |
| 4–5 | 2 | Info+6 | big-endian |

The `Info+2` field is assembled as `(byte6 << 8) | byte2` (CONCAT of byte 6 and byte 2) — this
mixing of bytes 2 and 6 cannot be read unambiguously from the code, see "Not decoded".
The structure field names are not visible in the code.

## Function 1 — getBrightness

Request: empty. `cached = 0`.

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | brightness | big-endian |

## Function 2 — setBrightness

Request (`cached = 0`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | brightness | big-endian |

The response is not decoded.

## Function 3 — getIllumination

Request: empty. `cached = 0`.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | illumination — bit 0 (`byte0 & 1`) | — |

## Function 4 — setIllumination

Request (`cached = 0`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | illumination (bool) | — |

The response is not decoded.

## Notifications

`onFeatureReport(int, vector)` — requires a payload ≥ 2 bytes and distinguishes by event number:

| Event (param_1) | Field | Size | Byte order | Report |
|---|---|---|---|---|
| 0 | brightness (bytes 0–1) | 2 | big-endian | `onBrightnessChanged` |
| 1 | illumination (bit 0 of byte 0) | 1 | — | `onIlluminationChanged` |

Other event numbers are ignored.
Sent via `Producer<IIFeature8040BrightnessControl::Report>`.

## Not decoded

- The `Info+2` field in `getInfo` (mixing of byte 6 and byte 2).
