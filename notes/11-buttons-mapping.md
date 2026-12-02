# 11 — Buttons, key remapping, divert, gestures, crown: how the agent translates assignments

This note describes how the agent turns a button/key/gesture/crown assignment (JSON from the UI,
stored as `profiles_v2.Card` protobuf messages) into HID++ calls on features 0x1B04, 0x1B06,
0x1B07, 0x4600, 0x4610, 0x2150, 0x6100, 0x6501.

Markers: **[code]** — taken from symbol names, signatures, log format strings or protobuf
descriptors embedded in the agent; **[asm]** — read from the agent's machine code (function
addresses given); **[?]** — not verified. Protobuf enum values below come from the
`FileDescriptorProto` blobs embedded in the agent (fully recovered, see `05-protobuf.md`).

All byte offsets are counted from byte 4 of the HID++ packet (first parameter byte).

---

## 1. What a client needs (summary)

1. **There is no CID → name table in the agent.** No stringifier, map or switch on control IDs
   exists; all logs print CIDs as decimal numbers (`cid %d`). The agent learns the CID list from
   the device (0x1B04 `GetCtrlIdInfo`, 0x1B10 `ControlList`). Only a few hard-coded CID tables
   exist (section 2). CID *names* such as "left click" are therefore not confirmed by the agent [?].
2. **An assignment is a `Card` keyed by decimal CID.** The 0x1B04 handler reads
   `settings.control_id_mappings = { "<cid as decimal string>": <Card JSON> }` [asm].
3. **Three outcomes per CID** [asm, `feature_x1b04_special_keys::_internal_apply_button_map` @ 0x100aea9c8]:
   - target CID == own CID → **undivert** (native behaviour);
   - target CID == another CID → **native remap** (firmware sends the other control's HID);
   - target 0 → **divert** (firmware reports the press over HID++; the agent executes the card).
   The target is computed by `native_control_id_from_card` (section 3.2). Almost every action
   (keystroke, app, media other than play/pause, gestures, ...) ends up as **divert**.
4. **Exact 0x1B04 SetCtrlIdReporting bytes** — section 3.4.
5. **Gesture, crown, roller, thumbwheel values** — sections 5–8.

---

## 2. Hard-coded CID tables

### 2.1 Mouse button number → CID [asm]

`Macro.Mouse.action == BUTTON (6)`: `Macro.Mouse.hid_usage` is used as an index into a static
`vector<devio::ControlId>` of 26 entries (built from 24 words at 0x1029f07b8 plus two immediates,
`native_control_id_from_card` @ 0x100af33b4). Index ≥ 26 → target 0 (divert).

| hid_usage (button #) | CID | | hid_usage | CID |
|---|---|---|---|---|
| 0 | 0x0000 | | 13 | 0x0062 |
| 1 | 0x0050 | | 14 | 0x0063 |
| 2 | 0x0051 | | 15 | 0x0064 |
| 3 | 0x0052 | | 16 | 0x0065 |
| 4 | 0x0053 | | 17 | 0x0066 |
| 5 | 0x0056 | | 18 | 0x0067 |
| 6 | 0x0059 | | 19 | 0x0068 |
| 7 | 0x005A | | 20 | 0x0069 |
| 8 | 0x005C | | 21 | 0x006A |
| 9 | 0x005E | | 22 | 0x006B |
| 10 | 0x005F | | 23 | 0x006C |
| 11 | 0x0060 | | 24 | 0x006D |
| 12 | 0x0061 | | 25 | 0x00C4 |

Interpretation (button 1 = primary click, 2 = secondary, 3 = middle, 4 = back, 5 = forward)
follows the usual HID button numbering and is **not** confirmed by the agent [?].

### 2.2 System / media actions that have a native CID [asm]

Same function, `Card.attribute == MACRO_PLAYBACK (1)`:

| Card content | Target CID |
|---|---|
| `Macro.System.action == BACKLIGHT_DOWN (32)` | 0x00E2 |
| `Macro.System.action == BACKLIGHT_UP (33)` | 0x00E3 |
| `Macro.System.action == EJECT (39)` | 0x000D |
| `Macro.System.action == LANGUAGE_SWITCH (63)` | 0x0121 |
| `Macro.System.action == FROW (61)` | the slot's own CID (undivert; log "special frow key") |
| `Macro.Media.usage == PLAY_PAUSE (1)` | 0x0141 |

The `Macro` sub-message offsets were confirmed from the `Macro` copy constructor
(+0x58 = mouse, +0x60 = system, +0x78 = media) [asm].

### 2.3 0x6501 GestureId → CID [asm]

`devio_feature_6501::get_control_id` @ 0x100928478 (shared with `devio_feature_x6501`):

| 0x6501 GestureId | CID |
|---|---|
| 0x2762 (10082) | 0x0052 |
| 0x27D3 (10195) | 0x00C3 |
| 0x27D4 (10196) | 0x00C4 |
| anything else | 0 |

`get_index(GestureId)` (@ 0x100978960) walks `GetGestureInfo(i)` until the info's id equals the
GestureId and returns that index [asm].

---

## 3. 0x1B04 assignment pipeline

### 3.1 JSON → map [asm]

`feature_x1b04_special_keys::apply_configuration` @ 0x100af2294:

1. `settings::configs::SpecialKeys(AssignmentData)`;
   `GetControlIdList()` (@ 0x100c4caac) returns the keys of `"control_id_mappings"` parsed as
   **decimal** numbers; `GetControlIdSetting(cid)` (@ 0x100c4d0fc) returns the value.
2. Each value is parsed with `proto_from_json_string` into a `profiles_v2.Card`.
   If `Card.attribute == ONE_OF (24)` the card named by `selected_nested_card` is used
   (log "configuring using selected nested card %s").
3. `target = native_control_id_from_card(card, cid, &rawXY)`; the entry
   `{cid → target, rawXY, rawWheel = false}` is stored in a map (this+0x3c0).
4. `_apply_button_map()` is called.

When the device is in "delayed mode" the configuration is remembered and applied later
(log "-- we are in delayed mode, remember to update configuration later").

### 3.2 `native_control_id_from_card` [asm] @ 0x100af33b4

| `Card.attribute` | Result |
|---|---|
| `MACRO_PLAYBACK (1)` | table lookups of section 2.1/2.2; otherwise 0 |
| `ADAPTER_4WAYS (19)` | 0, and `rawXY = true` (gesture button: divert with raw XY) |
| anything else | 0 |

### 3.3 Decision per CID [asm] @ 0x100aea9c8

```
if (oob_mode)            target = cid, rawXY = rawWheel = false
if (entry == last applied entry)  -> "unchanged", nothing sent
if (rely_on_6501_gesture && rawXY) -> _undivert(cid)      // this+0x4f8, set_rely_on_6501_gesture_event()
else if (target == 0 || rawWheel)  -> _divert(cid, rawXY, rawWheel)
else if (target == cid)            -> _undivert(cid)
else                               -> _remap(cid, target)
```

### 3.4 Exact SetCtrlIdReporting bytes [asm]

0x1B04 function 3 request: `cid (BE16) | flags | remap (BE16) | flags2`.
`xf0` = bit 0 of the control's GetCtrlIdInfo byte 8 ("xflags", raw-XY capable, see 3.5).
`A` = 0x03 when the analytics state (this+0x2f8) equals 2, otherwise 0 [asm; meaning of value 2 [?]].

| Operation (function, address) | flags | remap | flags2 |
|---|---|---|---|
| `_divert(cid, rawXY=0, rawWheel=0)` @ 0x100af0d6c | `xf0 ? 0x23 : 0x03` | cid | `0x08 \| A` |
| `_divert(cid, rawXY=1, ...)` | `0x33` | cid | `0x08 \| A` (or `0x0C \| A` with rawWheel) |
| `_divert(cid, rawXY=0, rawWheel=1)` | `xf0 ? 0x23 : 0x03` | cid | `0x0C \| A` |
| `_undivert(cid)` @ 0x100af09d0 | `xf0 ? 0x22 : 0x02` | cid | `A ? 0x0B : 0x08` |
| `_remap(cid, T)` @ 0x100af1150 | `xf0 ? 0x22 : 0x02` | T | `0x08` |
| legacy `_enable_control_analytics(cid)` @ 0x100a23da8 | `0x00` | 0 | (current flags2) `\| 0x03` |

Bit meaning as used by the agent:

| Byte | Bit | Meaning | Evidence |
|---|---|---|---|
| flags | 0 | divert | [asm] set only by `_divert`; logged as `diverted` in `OnKeyDiverted` |
| flags | 1 | "change divert" (written with every divert/undivert/remap) | [asm] pattern; name "dvalid" from the public HID++ spec [?] |
| flags | 4 | raw XY | [asm] set iff `_divert(..., rawXY=true)` |
| flags | 5 | "change raw XY" | [asm] written when rawXY is requested or the control is raw-XY capable |
| flags2 | 0–1 | analytics key events enable + change | [asm] `_enable_control_analytics` ORs 0x03 |
| flags2 | 2 | raw wheel | [asm] set iff `_divert(..., rawWheel=true)` |
| flags2 | 3 | "change raw wheel" | [asm] always written |

flags bits 2–3 (persist / its valid bit in the public spec) and 6–7 are never set by the agent [asm].

### 3.5 GetCtrlIdInfo bytes used by the agent [asm]

`ctrlid_xflags_manager::_populate` @ 0x100af4074 calls
`GetCtrlIdInfo(index, &cid, &tid, &flags, &pos, NULL, NULL, &xflags)` and caches per CID
`flags` (response byte 4) and `xflags` (response byte 8).

| Byte 8 bit | Meaning | Evidence |
|---|---|---|
| 0 | raw-XY capable | `_has_rawxy_flag` @ 0x100af14c8 returns `xflags & 1` |
| 2 | analytics-key-events capable | `_is_analytics_capable` @ 0x100a243b0 returns `(xflags >> 2) & 1` |

### 3.6 Events coming back [asm] (devio `onFeatureReport` @ 0x1003b5eac, jump table 0x10297dcae)

| Event | Payload | Callback |
|---|---|---|
| 0 | four CIDs, BE16 at 0,2,4,6 (0 = empty slot) | `KeyReport::onKeyChange(vector<uint>)` |
| 1 | dx = int16 BE at 0, dy = int16 BE at 2 | `RawXYReport::onRawXY(int, int)` |
| 2 | five records `{cid BE16, event byte}` at 0/3/6/9/12 | `onAnalyticsKeyEvents(vector<uint> cids, vector<uint> events)` |
| 3 | ignored | — |
| 4 | byte0 bits 0–3 = periods, bit 4 = hi-res; delta = int16 BE at 1 | `RawWheelReport::onRawWheel(bool hires, uint periods, int delta)` |

`onUnexpectedResponse(func == 3, swid)` (another host software changed reporting):
`OnKeyDiverted(swid, control = BE16@0, diverted = byte2 bit0, remap = BE16@3)`; bit 1 of
byte 2 is passed as a second bool [asm @ 0x1003b567c].

`feature_x1b04_special_keys::onKeyChange` → `get_keys_changes` (pressed/released sets) →
`_process_key_event(cid, TriggerEvent_State)` → the card's macro is executed in software [code].

---

## 4. 0x1B06 and 0x1B07

### 4.1 0x1B06 CIDReporting flags [asm]

Struct `CIDReporting {u16 cid; bool b0, b1, b2, b3}`, packed as bits 0..3 of request byte 2.

| Bit | Meaning | Evidence |
|---|---|---|
| 0 | base layer: native (undivert) | `feature_x1b06_special_keys::_undivert` @ 0x100b040d4 sends only bit 0 |
| 1 | base layer: diverted | `feature_x1b06_special_keys::_divert` @ 0x100b03cec sends only bit 1 |
| 2 | Fn layer: native | legacy `_divert(cid, base, fn)` @ 0x100a35324 writes `!fn` |
| 3 | Fn layer: diverted | legacy `_divert` writes `fn` (only when the device has an Fn layer) |

Legacy `_divert(cid, base, fn)` writes bit0 = `!base`, bit1 = `base`, bit2 = `!fn'`,
bit3 = `fn'` where `fn' = fn` if the device info flag (Device_Info +0x280) is set, else 0.
A pair with both bits 0 therefore means "leave this layer unchanged" [asm + inference].

### 4.2 0x1B07 [asm]

- `GetCapabilities` byte 0: bit 0 = raw XY supported, bit 1 = raw wheel supported (log
  `device caps raw_xy=%d raw_wheel=%d`, `build_capability` @ 0x100a3f134).
- `GetSupportedCIDList(selector)`: selector **1** = raw-XY capable list, **2** = raw-wheel capable list.
  The 16 response bytes are a **bitmap** of indices into the 0x1B10 control list:
  bit `j` of byte `i` → control index `8*i + j` → CID from 0x1B10 (lambda @ 0x100a43ea0).
- `SetMouseReporting {cid BE16, byte}`: byte bit 0 = raw XY, bit 1 = raw wheel
  (`enable_reporting(cid, raw_xy, raw_wheel)` @ 0x100a42d0c). The CID must be in the 0x1B10 list.
- Events: event 0 `RawXYReport(short x, short y)`; event 1
  `RawWheelReport(uchar periods = bits 0–3, bool hires = bit 4, short delta = BE16 @1)` (log names).

---

## 5. Touchpad and gesture values

### 5.1 `logi.protocol.touchpad.Gestures` [code: embedded descriptor]

| # | Name | # | Name |
|---|---|---|---|
| 0 | GESTURE_NONE | 19 | GESTURE_2_FINGER_ROTATE |
| 1 | GESTURE_1_FINGER_MOVE | 20 | GESTURE_2_FINGER_DOUBLE_TAP |
| 2 | GESTURE_1_FINGER_CLICK | 21 | GESTURE_3_FINGER_DRAG |
| 3 | GESTURE_1_FINGER_DOUBLE_CLICK | 22 | GESTURE_3_FINGER_HORIZONTAL_SWIPE |
| 4 | GESTURE_1_FINGER_CLICK_HOLD_AND_MOVE | 23 | GESTURE_3_FINGER_VERTICAL_SWIPE |
| 5 | GESTURE_1_FINGER_CLICK_HOLD_AND_OTHER_FINGERS_MOVE | 24 | GESTURE_3_FINGER_SINGLE_TAP |
| 6 | GESTURE_1_FINGER_TAP | 25 | GESTURE_4_FINGER_HORIZONTAL_SWIPE |
| 7 | GESTURE_1_FINGER_DOUBLE_TAP | 26 | GESTURE_4_FINGER_VERTICAL_SWIPE |
| 8 | GESTURE_1_FINGER_DOUBLE_TAP_HOLD_AND_MOVE | 27 | GESTURE_4_FINGER_SPREAD_PINCH |
| 9 | GESTURE_1_FINGER_CLICK_ON_THE_RIGHT_CORNER | 28 | GESTURE_LAST |
| 10 | GESTURE_1_FINGER_CLICK_ON_THE_LEFT_CORNER | 29 | GESTURE_2_FINGERS_3RD_FINGER_TAP |
| 11 | GESTURE_2_FINGER_SINGLE_TAP | 30 | GESTURE_2_FINGER_VERTICAL_SWIPE |
| 12 | GESTURE_2_FINGER_SINGLE_CLICK | 31 | GESTURE_2_FINGER_ON_TAP_AREA |
| 13 | GESTURE_2_FINGER_SLIDE_IN_ANY_DIRECTION | 32 | GESTURE_3_FINGER_DOUBLE_TAP |
| 14 | GESTURE_2_FINGER_VERTICAL_SCROLL | 33 | GESTURE_3_FINGERS_4TH_FINGER_TAP |
| 15 | GESTURE_2_FINGER_HORIZONTAL_SLIDE | 34 | GESTURE_FLICK |
| 16 | GESTURE_2_FINGER_HORIZONTAL_SWIPE | 35 | GESTURE_2_FINGER_STOP_TAP |
| 17 | GESTURE_2_FINGER_EDGE_SWIPE | 36 | GESTURE_3_FINGER_STOP_TAP |
| 18 | GESTURE_2_FINGER_SPREAD_PINCH | 37 | GESTURE_4_FINGER_STOP_TAP |

### 5.2 `logi.protocol.touchpad.GesturesUI` (UI tokens `UI_GESTURE_*`) [code: embedded descriptor]

| # | Name | # | Name |
|---|---|---|---|
| 0 | UI_GESTURE_INVALID | 12 | UI_GESTURE_3_FINGER_DRAG |
| 1 | UI_GESTURE_2_FINGER_TAP_CLICK | 13 | UI_GESTURE_3_FINGER_HORIZONTAL_SWIPE |
| 2 | UI_GESTURE_2_FINGER_SINGLE_TAP | 14 | UI_GESTURE_3_FINGER_SWIPE_UP |
| 3 | UI_GESTURE_2_FINGER_SINGLE_CLICK | 15 | UI_GESTURE_3_FINGER_SWIPE_DOWN |
| 4 | UI_GESTURE_2_FINGER_SLIDE_IN_ANY_DIRECTION | 16 | UI_GESTURE_3_FINGER_SINGLE_TAP |
| 5 | UI_GESTURE_2_FINGER_VERTICAL_SCROLL | 17 | UI_GESTURE_2_OR_3_FINGER_HORIZONTAL_SWIPE |
| 6 | UI_GESTURE_2_FINGER_HORIZONTAL_SLIDE | 18 | UI_GESTURE_4_FINGER_HORIZONTAL_SWIPE |
| 7 | UI_GESTURE_2_FINGER_HORIZONTAL_SWIPE | 19 | UI_GESTURE_4_FINGER_SWIPE_UP |
| 8 | UI_GESTURE_2_FINGER_EDGE_SWIPE | 20 | UI_GESTURE_4_FINGER_SWIPE_DOWN |
| 9 | UI_GESTURE_2_FINGER_SPREAD_PINCH | 21 | UI_GESTURE_4_FINGER_SPREAD |
| 10 | UI_GESTURE_2_FINGER_ROTATE | 22 | UI_GESTURE_4_FINGER_PINCH |
| 11 | UI_GESTURE_2_FINGER_DOUBLE_TAP | | |

These enums are computed in software (the agent's own gesture engine fed by 0x6100 raw
frames); they are **not** device indices. Device-side 0x6501 gesture indices are discovered at
run time via `GetGestureInfo` (section 2.3).

### 5.3 0x6100 raw frame → `DualXYData` [asm]

See `features/6100-TouchPadRawXY.md` — field names are now bound from the agent's log
`onDualXYData: timeStamp, finger1(x, y, width, height, fingerId), finger2(...), endOfFrame, button, numFingers`.

---

## 6. Crown (0x4600) [asm]

`CrownMode` request/response bytes as used by `feature_x4600_crown`:

| Byte | Meaning | Values |
|---|---|---|
| 0 | reporting / divert | 0 = keep, **1 = native (HID)**, **2 = diverted (HID++)** (`_divert_input` @ 0x100b19f4c) |
| 1 | ratchet mode | 0 = keep, **1 = free wheel**, **2 = ratchet** (`_set_ratchet_mode` @ 0x100b1a708; protobuf `CrownMode.RatchetMode FREEWHEEL=1, RATCHET=2`) |
| 2–4 | not interpreted by the agent; echoed from GetMode | [?] |

Crown event (event 0, ≥ 15 bytes) → `CrownEventData` → `crown_state_machine::on_crown_state_changed` @ 0x1008982e8:

| Byte | Meaning | Values seen in code |
|---|---|---|
| 0 | rotation state | 1/2 = turning (→ `turn()`), 3 = stop |
| 1 | slot (signed) — rotation increments | passed as `slot` to `on_turn` |
| 2 | ratchet (signed) — ratchet clicks | passed as `ratchet` to `on_turn` |
| 3 | proximity state | 3 → `proximity_stop()` |
| 4 | touch state | 1 → `touch_start()`, 3 → `touch_stop()` |
| 5 | tap / gesture | 1 → state switch + delegate call with this byte [?] (likely `on_gesture`) |
| 6 | button (press) state | 1 = start, 5 = stop (`press_stop()`); matches `CrownButtonState START=1 … STOP=5` |
| 14–15 | speed, BE16 | passed as `speed` to `on_turn` |

`on_turn(int slot, int ratchet, short speed, State, bool)` and the log
`%s_event (state: %d, slot: %d, ratchet: %d, speed: %d)` name the fields [code].

Protobuf crown enums [code: embedded descriptor]: `CrownTurnEvent.RotationState INACTIVE=0,
START=1, ACTIVE=2, STOP=3`; `CrownTouchEvent.State` same values; `CrownGestureEvent.GestureType
NONE=0, SINGLE_TAP=1, DOUBLE_TAP=2`; `CrownButtonState INACTIVE=0, START=1, SHORT=2,
LONG_TRIGGER=3, LONG=4, STOP=5`. Card attributes for crown slots: `ADAPTER_CROWN=26`,
`CROWN_MODE_SETTINGS=55`, `ADAPTER_CROWN_TURN=56`, `ADAPTER_CROWN_PRESS_TURN=57`,
`ADAPTER_CROWN_PRESS=58`.

---

## 7. Rollers (0x4610) and thumbwheel (0x2150) [asm]

0x4610 (`feature_4610_multi_roller`):
- getCapabilities byte 0 bits 0–3 = number of rollers (loop count, log `capabilities initialized: %d rollers`).
- getRollerCapabilities byte 0 = `increments`, byte 1 = `ratchet_increments` (log).
- get/setRollerSettings: byte 1 bit 0 = `direction` (0 normal, 1 inverted), byte 2 =
  `increments_per_rotation_conf`, byte 3 = `ratchets_per_increment_conf` (log).
- setMode byte 1 bit 0: `ReportingMode` 0 = native, 1 = diverted (protobuf `RollerMode.ReportingMode`).
- Rotation event: byte 0 bits 0–3 = roller_id, byte 1 = delta (signed), bytes 2–5 = timestamp (BE32)
  (`onRotationEvent(uchar roller_id, schar delta, uint timestamp)`).

0x2150 (`devio_feature_2150`):
- SetThumbwheelReporting(byte0 = diverted, byte1 = inverted) (`internal_set_reporting` @ 0x1008fec44).
- GetThumbwheelStatus: byte 0 = reporting mode (diverted), byte 1 bit 0 = inverted.
- Event: rotation BE16 @0, BE16 @2 (second argument, uint), byte 4 = `RotationStatus`,
  byte 5 bits 1/2/3 = three bools → `OnThumbwheelEvent(short, uint, RotationStatus, bool, bool, bool)`.

---

## 8. Other keyboard features (short)

- 0x4521 DisableKeys bits: 0 = Caps Lock, 1 = Num Lock, 2 = Scroll Lock, 3 = Insert, 4 = Win [asm].
- 0x4220 LockKeyState bits: 0 = Num Lock, 1 = Caps Lock, 2 = Scroll Lock [asm].
- 0x40A2: GetGlobalFnInversion byte 0 = current state, byte 1 = default state [asm].
- 0x40A3: request byte 0 = host index; response byte 0 = host index, 1 = state, 2 = default state,
  3 = lock [asm].
- 0x4531 event: byte 0 = host_index, 1 = platform, 2 = platform_src [code: log].

---

## 9. Numeric values for UI tokens [code: embedded descriptor]

`Macro.Type` (UI `actionType`): INVALID 0, KEYSTROKE 1, TEXT_BLOCK 2, MOUSE 3, SYSTEM 4, APP 5,
AUDIO 6, MEDIA 7, SEQUENCE 8, LIGHTING 9, GHUB 10, ACTION 11, DEVICE 12, QUICK_LAUNCH 13,
DO_NOTHING 14, DPI 15, OPEN_FILE_FOLDER 16, OPEN_WEB_PAGE 17, ADVANCED_CLICK 18,
SCREEN_CAPTURE 19, DPI_SETTINGS 20, DELAY 21, INPUT_SEQUENCE 22, APP_WINDOWS_MANAGEMENT 23,
ARTIFICIAL_INTELLIGENCE 24, LPS_ACTION 25, WEBCAM 26.

`Macro.Mouse.Action`: DPI_UP 1, DPI_DOWN 2, DPI_SHIFT 3, DPI_CYCLE 4, DPI_DEFAULT 5, BUTTON 6,
BUTTON_DOUBLE_CLICK 8, WHEEL_UP 9, WHEEL_DOWN 10, WHEEL_LEFT 11, WHEEL_RIGHT 12,
DPI_GO_TO_SHIFT 14, OSX_GESTURE_BACK 15, OSX_GESTURE_FORWARD 16, WIN_BACK 17, WIN_FORWARD 18.

`Card.Attribute` (selected): MACRO_PLAYBACK 1, MOUSE_SETTINGS 4, MOUSE_THUMB_WHEEL_SETTINGS 16,
MOUSE_SCROLL_WHEEL_SETTINGS 17, ADAPTER_2WAYS 18, ADAPTER_4WAYS 19, KEYBOARD_SETTINGS 20,
GESTURE 21, FN_INVERSION_SETTINGS 23, ONE_OF 24, MACRO_REF 25, ADAPTER_CROWN 26,
TOUCHPAD_SETTINGS 32, TOUCHPAD_ACTION_GESTURE_MAP 33, WHEEL_MODE_SHIFT 51,
CROWN_MODE_SETTINGS 55, SPECIAL_KEYS_DIVERT_STATE 61, LAYER_PERSONALIZATION 63,
MULTI_ROLLER_SETTINGS 64, ADAPTER_ROTARY 65.

`profiles_v2.CidsWithoutOOBActions {repeated uint32 base, fn; bool roller_adapter_base, roller_adapter_fn}`
— the CIDs for which an out-of-box (OOB) action is not available.

---

## 10. Still open

- Names of individual CIDs (no table in the agent).
- Meaning of the analytics state value 2 at this+0x2f8 (only "== 2 → set analytics bits" is known).
- 0x4600 GetInfo bits and CrownMode bytes 2–4; crown event byte 5 binding to `on_gesture` [?].
- 0x4610 getCapabilities bit 4 and getRollerCapabilities bytes 2–4.
- 0x1B00, 0x1B03, 0x1BC0, 0x1C00, 0x6500, 0x8010, 0x8110, 0x4522: the devio classes exist, but
  nothing in the agent's higher layer calls them, so their remaining field names cannot be
  confirmed from the agent.
