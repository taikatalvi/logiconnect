# 0x1982 Backlight

Class: `devio::Feature1982Backlight` (synchronous). Source:.

Synchronous calls go through vtable slot `+0x18`. Offsets — from byte 4 of the packet.
Multi-byte configuration values are copied as `*(undefined2/4 *)` without byte reordering
— that is, little-endian (as they lie in the structures).

## Function 0 — GetBacklightConfig

Request: no parameters.

Response (at least 14 bytes needed). Three output structures: `Configuration`, `SupportedOptions`,
`BacklightEffectList`.

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | bit 0 | Configuration: config[0] | — |
| 1 | bit 0 | Configuration: config[1] | — |
| 1 | bit 1 | Configuration: config[2] | — |
| 1 | bit 2 | Configuration: config[3] | — |
| 1 | bits 3–5 | Configuration: config[4] (3 bits) | — |
| 2 | bits 0–7 | SupportedOptions (8 individual bits) | — |
| 3 | bits 0–6 | BacklightEffectList (7 individual bits) | — |
| 5 | 1 | Configuration: config[5] | — |
| 6 | 2 | Configuration: value | little-endian |
| 8 | 2 | Configuration: value | little-endian |
| 10 | 2 | Configuration: value | little-endian |
| 12 | 2 | Configuration: value | little-endian |

Byte 4 is not read. The names of the individual `Configuration` fields cannot be derived from the code [?].

## Function 1 — SetBacklightConfig

Request (12-byte buffer), assembled from `Configuration` (param_1) and `BacklightEffect` (param_3):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | config[0] | — |
| 1 | 1 | packing: `(config[4]&7)<<3 \| config[1] \| config[2]<<1 \| config[3]<<2` | — |
| 2 | 1 | BacklightEffect | — |
| 3 | 1 | config[5] | — |
| 4 | 4 | configuration value | little-endian |
| 8 | 2 | configuration value | little-endian |
| 10 | 2 | configuration value | little-endian |

Response: not decoded.

## Function 2 — GetBacklightInfo

Request: no parameters.

Response (at least 12 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | Byte (param_1) [?] | — |
| 1 | 1 | Byte (param_2) [?] | — |
| 2 | 1 | BacklightStatus | — |
| 3 | 1 | BacklightEffect | — |
| 4 | 2 | BacklightDuration[0] | little-endian |
| 6 | 2 | BacklightDuration[1] | little-endian |
| 8 | 2 | BacklightDuration[2] | little-endian |
| 10 | 2 | BacklightDuration[3] | little-endian |

The names of the first two bytes are not visible in the code [?].

## Function 3 — SetBacklightEffect

Request (1-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | BacklightEffect | — |

Response: not decoded.

## Notifications

`onFeatureReport @ 10037adb8` (size=400). Event `Report::onBacklightInfoEvent`
(string `102bdbcc4`: `"Feature1982Backlight::Report::onBacklightInfoEvent"`).

Reception:
- The payload must be **at least 3 bytes** (check `end - begin < 3` → `errcode=2`,
 exit).
- Only `event_id == 0` (`param_1`) is accepted. Otherwise, with logging enabled, the
 trace `Received unsupported event_id = %d` and exit.

Payload parsing is purely scalar, with no NEON/reordering (the 0x8123 precedent is not about this code):

```c
uVar1 = **(undefined4 **)param_2; // one 32-bit load at offset 0
*(undefined4 *)(report + 0x18) = uVar1; // stored as is into Report
```

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 4 | event value [?] → `Report+0x18` | little-endian |

Notes:
- Read as **a single 32-bit word** (native load on arm64 ⇒ little-endian), the bytes are not
 reordered nor split into fields in the code — there are no individual names, hence `[?]`.
- Quirk: the presence of ≥3 bytes is checked, but 4 are read — the fourth byte may be beyond
 the boundary of the guaranteed data (over-read / extension in the code).
- Hypothesis (NOT confirmed in the code): these 4 bytes probably correspond to the first 4 bytes
 of the `GetBacklightInfo` response (`Byte`, `Byte`, `BacklightStatus`, `BacklightEffect`), but the event
 does not decompose them — so it is left as a single value `[?]`.
- The Report is created as a 0x20-byte object; the value is placed at offset `0x18` within it
 (not part of the HID++ packet layout, given for completeness).
