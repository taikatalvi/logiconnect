# 15 — Device backend (`hidagent`)

`hidagent` replaces the Logi agent. It talks HID++ 2.0 to the devices directly and serves the
same LogiConn socket protocol, so the Qt client needs no changes to configure real hardware.

```
logiqt ──LogiConn──> hidagent ──HID++──> receiver / Bluetooth device
                         └──input emulation──> emulated key / button events
```

| | Linux | macOS | Windows |
|---|---|---|---|
| Device I/O | hidraw + sysfs | hidapi (IOHIDManager) | hidapi (SetupAPI / HID) |
| Input emulation | uinput | CGEvent, NSEvent media keys | SendInput |
| LogiConn endpoint | `$XDG_RUNTIME_DIR/logiconnect.sock` | `/tmp/logiconnect-$USER.sock` | named pipe `logiconnect` |
| Permissions | udev rule (`linux/70-logiconnect.rules`) | Input Monitoring + Accessibility | none |

The HID++ layer is the same on every platform. Only `HidEnum*.cpp` (discovery and I/O) and
`Input*.cpp` (emulation) differ. hidapi comes from the system when CMake finds it; otherwise
CMake fetches the `hidapi-0.14.0` release.

## Code

| Path | Role |
|---|---|
| `src/hid/HidIo.h` | byte-level report I/O interface |
| `src/hid/HidEnum.h` | discovery and open, per platform: `HidEnumLinux.cpp`, `HidEnumHidapi.cpp`, `HidEnumNone.cpp` |
| `src/hid/Hidraw.*` | sysfs enumeration (`/sys/class/hidraw/*/device/{uevent,report_descriptor}`) and `/dev/hidrawN` I/O; plain POSIX |
| `src/hid/HidDescriptor.*` | finds HID++ report IDs 0x10/0x11/0x12 on usage pages 0xFF00/0xFF43, maps hidapi collections to report IDs |
| `src/hid/Hidpp.*` | request/response matching, feature table, per-feature getters/setters, event decoding |
| `src/hid/Actions.*` | button action table with per-platform shortcuts |
| `src/hid/Input*.cpp` | input emulation: `InputLinux.cpp`, `InputMac.mm`, `InputWin.cpp`, `InputNone.cpp` |
| `src/hid/SimDevice.*` | simulated MX Anywhere 3S for tests and `--simulate` |
| `src/hidagent/*` | Qt event loop, device lifecycle, JSON model, settings file |

The `src/hid` layer has no Qt dependency and is covered by `tests/hid_device_test.cpp`.

## Discovery

- Linux: every Logitech (`046D`) hidraw node whose descriptor has HID++ reports is opened.
- macOS / Windows: hidapi entries with usage page 0xFF00 (usage 1 = short 0x10, usage 2 =
  long 0x11) or 0xFF43 (Bluetooth, long reports). Windows lists each top-level collection as
  its own path (`…&col01#…&0000`, `…&col02#…&0001`). These are grouped back into one interface,
  and every report ID is written to the handle of its own collection; reads poll all handles.
  Handles without a file descriptor are pumped every 20 ms.
- Receivers (Unifying `C52B/C532`, Bolt `C548`, Nano and Lightspeed IDs) are probed at device
  indices 1–6. Wireless notifications are switched on (register 0x00 = `00 09 00`) so that
  sub-ID 0x41 connection reports arrive. A connect report re-initialises that index
  after 600 ms.
- Linux: nodes bound to `logitech-djdevice` are skipped, because those devices are reached
  through the receiver.
- Other nodes (Bluetooth, USB cable) use device index 0xFF.
- sysfs is rescanned every 3 s. Nodes that vanish mark their devices offline.
- A device is identified by its 0x0003 unit ID (`hidpp-<unitid>`). The same physical device
  therefore keeps its settings across receiver and Bluetooth connections.

Requests use software ID 0x0B–0x0F (the kernel driver uses 0x01). Reports that do not match a
pending request are queued as events. Both HID++ 2.0 (`FF`) and HID++ 1.0 (`8F`) error frames
are recognised.

## Features used

| Feature | Use |
|---|---|
| 0x0000 / 0x0001 | ping (protocol version), feature table |
| 0x0003 | unit ID, model ID |
| 0x0005 | name, device kind |
| 0x1004 (else 0x1000, 0x1001) | battery; 0x1004 event 0 updates it live |
| 0x2201 | DPI list or range (`0xE000 \| step`), current and default value, set with snapping |
| 0x2205 | pointer speed, UI 0–10 mapped through the agent's curve (min 32, default 256, max 768) |
| 0x2110 / 0x2111 | wheel mode (1 free spin, 2 ratchet), SmartShift threshold (0xFF = off), torque |
| 0x2121 | high-resolution and inverted scrolling (the divert bit is kept) |
| 0x1814 | Easy-Switch channel count and current channel, switch (the device usually does not answer) |
| 0x1B04 | control list, divert, remap, undivert; event 0 lists held diverted controls |

## Button actions

For each control (left and right click are not offered), the backend picks the first of these
that applies:

1. **Default**, or the control's own function: undivert and remap the control to itself.
2. **Native remap**: when the action maps to a control ID whose group is in the source's group
   mask (`gmask & (1 << (group − 1))`). This works without the daemon running.
3. **Divert**: the daemon gets 0x1B04 events and emulates the action (key combinations,
   media keys, mouse buttons), or toggles ratchet/free spin for *SmartShift Toggle*.
   *Disabled* diverts the control and does nothing.

Shortcuts follow the platform:

| Action | Linux | macOS | Windows |
|---|---|---|---|
| Copy, Paste, Cut, Undo, Select All | Ctrl+… | ⌘+… | Ctrl+… |
| Redo | Ctrl+Shift+Z | ⌘+Shift+Z | Ctrl+Y |
| Activities Overview | Super | Mission Control (Ctrl+↑) | Task View (Win+Tab) |
| Show Desktop | Super+D | F11 | Win+D |
| Previous / Next Workspace | Super+PgUp/PgDn | Ctrl+←/→ | Ctrl+Win+←/→ |
| Switch Application | Alt+Tab | ⌘+Tab | Alt+Tab |
| Screenshot | Print | ⌘+Shift+4 | Win+Shift+S |
| Brightness Up / Down | brightness keys | brightness keys | — (no virtual key) |

Diverts and remaps are lost when the device powers off, so all saved settings are re-applied
on every (re)connect.

## Device JSON

On top of the mock agent's fields: `online`, `unitId`, `modelId`, `protocol`,
`dpi.{min,max,step,levels,default}`, `wheel.{mode,smartShift,sensitivity,tunable,torque}`,
`scroll.{hiRes,inverted,multiplier}`, `hosts.{count,current}`, and `actions` (the names valid in
`setButton`). SET accepts `dpi.current`, `pointerSpeed`, `wheel.*`, `scroll.*`, `hosts.current`
and `setButton`.

Settings are stored in the per-user config folder (`~/.config/logiconnect/hidagent.json` on
Linux, `~/Library/Preferences/logiconnect/hidagent.json` on macOS,
`%LOCALAPPDATA%\logiconnect\hidagent.json` on Windows), keyed by device ID.

## Known limits

- Logi Options+ (macOS / Windows), Solaar or logiops must not run at the same time: they set
  the same device settings and divert the same controls.
- macOS: the terminal or app that runs `hidagent` needs Input Monitoring (to open the devices)
  and Accessibility (for emulated actions).
- Linux: when the kernel's `hid-logitech-hidpp` driver enables high-resolution scrolling itself,
  switching it off from here can make scrolling slower until the device reconnects.
- Only the settings above are supported. There is no gesture button movement (raw XY), no
  keyboard backlight and no firmware update.
- `--simulate` serves one simulated mouse. `SET /simulate/press {"cids": ["0x0053"]}` presses
  controls on it.
