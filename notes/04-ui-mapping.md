# Logi Options+ UI → HID++: mapping of settings to feature ids

The bundles are minified and obfuscated (obfuscator.io-like: a self-decoding string array +
"string splitting"), so string literals are cut into pieces and partly hidden in the decoder
array. The JS was **not executed**: every token below was obtained only by reading the file as
text (pieces `'...'+'...'` concatenated in sequence).

Marker status: **[code]** — token read verbatim in the bundle; **[concat]** —
reconstructed from adjacent literal pieces (the original piece form is given);
**[?]** — a guess / not confirmed.

> An important limitation that shapes the whole document: **nowhere in the UI are there hex
> identifiers of HID++ features in readable form** (neither `"1b04"`, nor `0x1b04`, nor `logi.protocol.*`, nor
> `protobuf` — all `grep` hits on "1b04/2201/8071" turned out to be parts of
> obfuscated variable names `_0x1b04e4` and decoder indices). The UI operates on
> **high-level setting keys**, and the key→feature id translation is done by the native
> agent. So the "feature id" column below is taken from the native code
> (`notes/features/*`) and bound to the UI token **by name-meaning match**
> (in task terms — "an obviously named handler"), not by an id reference in JS.
> Where the meaning-based binding is not unambiguous there is a **[?]**.

## 1. UI architecture (brief)

Three processes:

1. **Renderer** — a React app (`index.html` → `runtime.min.js`, `vendors.min.js`,
   `app.min.js`; lazy chunks `46.min.js`, `520.min.js`, `166.min.js`, `426.min.js`).
   A separate "Control Center" window — `cc.html` → `cc.min.js`; the profile store —
   `marketplace.html` → `marketplace.min.js`. The device-settings logic lives
   mostly in `app.min.js` (+ lazy `46`/`520`); `cc.min.js` is the Control Center overlay
   (a separate webpack build, the same obfuscation).
2. **Main (Electron)** — `main.js`: holds the sockets to the agent, the settings store,
   windows/dialogs.
3. **Native agent** — `logioptionsplus_agent` (see `notes/01-transport.md`): HID++.

### Renderer ↔ Main: Electron IPC

`preload.bundle.js`, via `contextBridge.exposeInMainWorld`, publishes seven objects:
`electronOn`, `electronSend`, `electronInvoke`, `electronStore`, `electronNet`,
`electronVoice`, `electronCC`, `electronProcess`. All on top of `ipcRenderer.send/on/invoke`.
The channel names are in preload enum modules **[code]**:

- `electronStore` → `ChannelsForStore`: `GET_SETTINGS`, `SET_SETTINGS` (the settings store).
- `electronNet` → `SocketEvent`: `CREATE_CONNECTION`, `CONNECT_AGENT`, `SOCKET_SEND`,
  `SOCKET_ON_MESSAGE`, `SOCKET_OPEN/CLOSE/ERROR`, `SOCKET_GET_STATE`. This is the channel to
  the device agent. In parallel — three independent sockets: agent (`SocketEvent.*`),
  voice (`SOCKET_VOICE_*`, `CONNECT_VOICE_AGENT`), Control Center (`SOCKET_CC_*`).

So the renderer does not open the socket itself: it sends `SOCKET_SEND` to main, main writes to
the agent socket and returns responses via the `SOCKET_ON_MESSAGE` event.

### Main ↔ Agent: local domain socket + length-prefixed frame, payload is JSON

`main.js`, the `CREATE_CONNECTION` handler builds the path
`connectionPath = N("logitech_kiros_agent")`, where **[code]**:

```
r = MD5(os.userInfo.username)
path = "\\\\.\\pipe\\" + name + "-" + r // Windows (named pipe)
       "/tmp/" + name + "-" + r         // macOS/Linux (unix socket)
```

(the voice socket — the same way: `N("logitech_kiros_logivoice")`.)

The transport is Node `require("net")` (not WebSocket: `grep WebSocket main.js` = 0). The frame
is assembled in `send` **[code]**:

```
route = Buffer.from("json") // channel tag
frame:
 [uint32 LE len(route)+len(msg)+8] // total size
 [uint32 BE len(route)] [ route="json" ]
 [uint32 BE len(msg)] [ msg ] // msg — JSON string in bytes
```

Receiving — the `onData` state machine (states read lengths via `readUInt32BE`).
The route tag is the literal `"json"` **[code]**, i.e. **the payload between the renderer
and the agent is JSON, there is no protobuf anywhere** (`logi.protocol` and `protobuf` do not
appear in the bundles). The message level is visible from the UI tokens: `REQUEST`, `NOTIFICATION`,
`SUBSCRIBE`, the `"type"` field, `payload`, `"Settings response"` **[code]** — this is a
request/notification/subscribe protocol over JSON, not raw HID++ packets.

Architecture conclusion: **renderer↔main IPC — Electron `ipcRenderer`; main↔agent —
JSON over a local unix socket / named pipe `logitech_kiros_agent-<md5(user)>`
with a simple binary frame `[LE total][BE len "json"]["json"][BE len msg][msg]`.**

## 2. Feature id → UI setting

ids are from `notes/features/*`; bound by UI-token meaning (the JS id does not name it).
The token source file is `app.min.js` unless stated otherwise.

| HID++ id | Feature (native) | UI setting / capability | JS token (quote) | Status |
|---|---|---|---|---|
| 2201 | AdjustableDPI | DPI levels/range, step | `dpiLevel`, `dpiRange`, `pointerSpeedDpi` [code]; `'DPISpeedSt'`+… (→ `DPISpeedStepSize`) [concat] | binding reliable |
| 2110 / 2111 | SmartShift / with tunable torque | wheel SmartShift threshold/toggle | `smartshift`, `'smartshift'`, `SMARTSHIFT` [code]; `scrollwheel-smartshift`, `readDeviceSmartshift` [concat] | binding reliable |
| 2130 | RatchetWheel | ratchet / freespin mode | `RATCHET`, `FREESPIN`, `freeSpin`/`freespin` [code] | binding reliable |
| 2150 | Thumbwheel | side roller settings | `thumbwheel`, `ThumbWheel` [code]; `'mouseThumbWheelSetti'`+… [concat] | binding reliable |
| 2121 | HiResWheel | scroll speed/inertia | `scroll-speed-value`, `DefaultScrollSpeedPercent`, `scrollWheelCapabilit`(y) [concat] | [?] may share with 2130/2150 |
| 1982 | Backlight (mouse/keyboard) | backlight: toggle/timeout/effect | `'BACKLIGHTI'+'NG_SETTING'+'S'` (→ `BACKLIGHTING_SETTINGS`), `BACK_LIGHTING_TIMEOUT`, `'BACKLIGHT_'+'EFFECT_WAV'+'E'` [concat] | binding reliable |
| 1981 / 1983 | KeyboardBacklight | same for keyboards | the same `BACKLIGHT*` tokens [concat] | [?] which exactly of 1981/1982/1983 |
| 8071 / 8070 | RGBEffects / ColorLEDEffects | backlight effect selection | `EFFECT_LIST`, `'EFFECT_NON'+'E'` (→ `EFFECT_NONE`), `BREATHING_`, `RAINBOW` [code/concat] | binding reliable; the effect number — no (see §3) |
| 1B04 | SpecialKeys (reprog CID) | button remapping, divert | `activeAssignment(s)`, `actionType`, `KEYSTROKE`, `divert` [code] | binding reliable; CID↔name — no |
| 1C00 | PersistentRemappableAction | stored button assignments | `activeAssignment`, `assignmentSlots`, `/macro_assignments/update` [code/concat] | [?] shares tokens with 1B04 |
| 6501 | Gestures | gestures (zones/actions) | `gestureActions`, `gestureZone`, `UI_GESTURE_3_FINGER_`, `ZOOM_GESTURE` [code/concat] | binding reliable; the gesture number — no |
| 8100 | OnboardProfiles | onboard/host memory mode | `onboardMode` [code] | binding reliable |
| 1814 / 1815 | ChangeHost / HostsInfos | host switching, Flow | `FLOW_CONFIG`(`'FLOW_CONFI'`+…), `FLOW_DISABLED_HOST`, `onSetDeviceFlowConf`(ig) [concat] | [?] Flow — over the network, not only HID++ |
| 1000 / 1004 | Battery(Unified) | charge / saving mode | `BATTERY_PERCENTAGE`, `BATTERY_SAVING_MODE` [code] | [?] "saving mode" may be 1010 |
| 19B0 | HapticFeedback | response / waveform playback | `HAPTIC_PLAY_WAVEFORM`, `hasHapticCapabilities` [concat] | binding reliable |
| 1A00 | PresenterControl | presenter laser/spotlight | `ASSIGNMENT_NAME_LASER_POINTER` [concat] | [?] presenter mode |
| — (CID/divert) | "crown" MX Master | crown-wheel mode | `hasCrownCapability`, `CROWN_MODE`, `DialControl`, `DIAL_SPEED` [code] | [?] the crown has no separate id; goes through 1B04 divert |

Total with a referencing UI token: **≈14 feature ids** (not counting the [?]-marked duplicates
1981/1983 and "crown"; with them — 17 table rows).

## 3. Recovered names for native `[?]`

**There is almost no direct recovery.** Native `[?]` fields are **byte fields at
offsets** (`fieldA/B/C`, `pos/group/gmask`, `byte0..6`, numeric `effectId`,
`gesture_index`, `controlId`). The UI is obfuscated and works one level higher: it carries
neither the numeric enum values nor the byte-field names. So linking a concrete number to a
name via JS is **impossible**, and the honest answer is that most of the `[?]` from
`notes/features/{8071,8070,8100,1B04,6501}.md` are not revealed by the UI.

What can still be extracted is **sets of human-readable concept names** that the
native enum numbers (the name exists, but no name↔number binding). Given here as candidates:

| Native `[?]` (where) | What the UI reveals | JS token (quote) | Status |
|---|---|---|---|
| backlight effect `effectId` (8071 `GetEffectInfo` / 8070 `GetZoneEffectInfo`) | a set of effect names: "none", "breathing", "rainbow/spectrum", "wave" | `'EFFECT_NON'+'E'`(→`EFFECT_NONE`), `BREATHING_`, `RAINBOW`, `'BACKLIGHT_'+'EFFECT_WAV'+'E'`(→`…WAVE`) [concat] | [?] names exist, **the effect number is not bound** |
| `controlId (cid)` list/assignment (1B04) | the type of assignable action, not the CID name | `actionType`, `KEYSTROKE`, `divert`, `ASSIGNMENT_NAME_NONE`, `ASSIGNMENT_NAME_TIMER`, `ASSIGNMENT_NAME_CROP`, `ASSIGNMENT_NAME_LASER_POINTER` [concat] | [?] these are **action** names, not the `pos/group/gmask` fields |
| `gesture_index` (6501) | gesture zones/modifiers | `gestureZone`, `UI_GESTURE_3_FINGER_`, `ZOOM_GESTURE`, `SLOT_NAME_ZOOM_GESTURE` [concat] | [?] a zone/gesture name, **the number is not bound** |
| onboard flags/bytes (8100 `byte0..6`) | only the concept of a mode | `onboardMode` [code] | does not reveal the byte fields |
| microphone polar pattern | — | only a generic `STEREO` found; `cardioid/omni/bidirectional` are absent | **not recovered** |
| `pos/group/gmask/additionalFlags` (1B04 offsets 5–8); `fieldA/B/C` (8070/8071); sector/sectorAddr (8100) | — | there are no corresponding tokens in the UI | **not recovered** |

Total of actually recovered **numeric** field/enum names with a value binding: **0**.
Only **sets of concept names** were recovered (backlight effects, button actions, gesture
zones) without a number binding — listed above as `[?]` candidates.

## Caveats

- Tokens with status **[concat]** are assembled from adjacent literal pieces; parts that go
  into the decoder array (`_0x…(0xNNNN)`) cannot be read statically, so some
  names are truncated (the text gives the `grep -F`-confirmed piece form).
- The "feature id ↔ setting" binding is done by the meaning of the UI token's name and checked against
  `notes/features/*`; it is not an id reference in JS (there are none there). Disputed bindings are marked `[?]`.
- The numeric values of enums/byte fields from the native `[?]` could not be recovered
  by UI means — the agent translates the high-level JSON to HID++ itself.
