# 0x1983 KeyboardBacklight

Class: `devio::Feature1983KeyboardBacklight` (synchronous).
A separate class from 0x1981 (also KeyboardBacklight) — do not confuse.

Synchronous calls go through vtable slot `+0x18`. Offsets — from byte 4 of the packet.

## Function 0 — GetBacklightCapabilities

Request: no parameters.

Response (at least 1 byte needed), 4 individual flags in byte 0:

| Offset | Bits | Field | Order |
|---|---|---|---|
| 0 | 0 | cap0 (bool) [?] | — |
| 0 | 1 | cap1 (bool) [?] | — |
| 0 | 2 | cap2 (bool) [?] | — |
| 0 | 3 | cap3 (bool) [?] | — |

## Function 1 — GetBacklightConfig

Request: no parameters.

Response (at least 3 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | config (short) = hand-detection duration (`HandDetectionSettings.current_duration`) [asm] | big-endian |
| 2 | bit 0 | option 0 = backlight enabled (`Settings.enabled`) [asm] | — |
| 2 | bit 1 | option 1 (bool) [?] — preserved by the agent | — |
| 2 | bit 2 | option 2 (bool) [?] — preserved by the agent | — |
| 2 | bit 3 | option 3 = hand detection enabled (`HandDetectionSettings.enable_hand_detection`) [asm] | — |

## Function 2 — SetBacklightConfig

Request (3-byte buffer). Signature `SetBacklightConfig(short, bool, bool, bool, bool)`:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 2 | config (short) | big-endian |
| 2 | bit 0 | option 0 (param_2) | — |
| 2 | bit 1 | option 1 (param_3) | — |
| 2 | bit 2 | option 2 (param_4) | — |
| 2 | bit 3 | option 3 (param_5) | — |

Response: not decoded.

## Function 3 — GetBacklightInfo

Request: no parameters.

Response (at least 3 bytes needed):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | Byte (param_1) [?] — never used by the agent | — |
| 1 | 1 | current backlight level (→ `Backlight.Info.level`) [asm] | — |
| 2 | 1 | BacklightStatus | — |

## Notifications

`onFeatureReport @ 10037d550` (size=408). Event `Report::onBacklightEventChange`
(string `102bdbd84`: `"Feature1983KeyboardBacklight::Report::onBacklightEventChange"`).

Reception:
- The payload must be **at least 3 bytes** (check `end - begin < 3` → `errcode=2`,
 exit).
- Only `event_id == 0` (`param_1`) is accepted. Otherwise, with logging enabled, the
 trace `Received unsupported event_id = %d` and exit.

Payload parsing is purely scalar, with no NEON/reordering (the 0x8123 precedent is not about this code):

```c
uVar3 = *puVar1; // 2 bytes (ushort) at offset 0 — AS IS, without swap
uVar2 = *(undefined1 *)(puVar1 + 1); // puVar1 is ushort*, +1 = offset 2: 1 byte
*(undefined2 *)(report + 0x18) = uVar3;
*(undefined1 *)(report + 0x1a) = uVar2;
```

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | Byte (same as GetBacklightInfo byte 0) [asm] | — |
| 1 | 1 | current level [asm] | — |
| 2 | 1 | BacklightStatus [asm] | — |

Notes:
- Bytes 0–1 are copied **without byteswap** (`uVar3 = *puVar1`, direct write). Contrast: function 1
 `GetBacklightConfig` reads these same 2 bytes with a swap to big-endian (`*p >> 8 | *p << 8`), while
 the event does not. So in the event the order is the one that lies in memory (little-endian on arm64).
- The report lambda (@ 10037f54c) reads bytes 0x18, 0x19, 0x1a separately and calls
 `onBacklightEventChange(Byte, Byte, BacklightStatus)` [asm] — so the "2-byte value" is really two bytes;
 the agent maps them as for 0x1982 (status → `FirmwareStatus`: 0→SETTING_DISABLED, 1→LOW_POWER,
 2→ENABLED, 3→ALS_SATURATED, other→ENABLED; level forced to 0 unless status is 2).
- Hypothesis (NOT confirmed in the code): the layout matches the first 3 bytes of the
 `GetBacklightInfo` response — `Byte`(off0) + `Byte`(off1) as a 2-byte value and `BacklightStatus`(off2)
 as a byte at offset 2; but the event does not name them so.
- The Report is created as a 0x20-byte object; the values are placed at offsets `0x18` (short) and `0x1a`
 (byte) within it (not part of the HID++ packet layout, given for completeness).

## Agent usage (2026-12)

`logi::devices::feature_1983_keyboard_backlight::_set_backlight_settings(Settings)` @ 1009e2dec [asm]:
GetBacklightConfig(&dur, &o0, &o1, &o2, &o3), then
`SetBacklightConfig(hand_detection.current_duration (as short), Settings.enabled, o1, o2, hand_detection.enable_hand_detection)`.
Capabilities (function 0) bits stay [?]: the wrapper's settings path never reads them.
