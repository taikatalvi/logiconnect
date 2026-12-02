# 15 — Linux backend (`hidagent`)

`hidagent` replaces the Logi agent on Linux. It talks HID++ 2.0 to the devices through
`/dev/hidraw*` and serves the same LogiConn socket protocol, so the Qt client needs no
changes to configure real hardware.

```
logiqt ──LogiConn (UNIX socket)──> hidagent ──HID++ over hidraw──> receiver / BLE device
                                       └──uinput──> emulated key / button events
```

## Code

| Path | Role |
|---|---|
| `src/hid/HidIo.h` | byte-level report I/O interface |
| `src/hid/Hidraw.*` | sysfs enumeration (`/sys/class/hidraw/*/device/{uevent,report_descriptor}`) and `/dev/hidrawN` I/O; plain POSIX |
| `src/hid/HidDescriptor.*` | finds HID++ report IDs 0x10/0x11/0x12 on usage pages 0xFF00/0xFF43 |
| `src/hid/Hidpp.*` | request/response matching, feature table, per-feature getters/setters, event decoding |
| `src/hid/Actions.*` | button action table and the uinput virtual device |
| `src/hid/SimDevice.*` | simulated MX Anywhere 3S for tests and `--simulate` |
| `src/hidagent/*` | Qt event loop, device lifecycle, JSON model, settings file |

The `src/hid` layer has no Qt dependency and is covered by `tests/hid_device_test.cpp`.

## Discovery

- Every Logitech (`046D`) hidraw node whose descriptor has HID++ reports is opened.
- Receivers (Unifying `C52B/C532`, Bolt `C548`, Nano and Lightspeed IDs) are probed at device
  indices 1–6. Wireless notifications are switched on (register 0x00 = `00 09 00`) so that
  sub-ID 0x41 connection reports arrive. A connect report re-initialises that index
  after 600 ms.
- Nodes bound to `logitech-djdevice` are skipped: those devices are reached through the receiver.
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
3. **Divert**: the daemon gets 0x1B04 events and sends the action through uinput
   (key combinations, media keys, mouse buttons), or toggles ratchet/free spin for
   *SmartShift Toggle*. *Disabled* diverts the control and does nothing.

Diverts and remaps are lost when the device powers off, so all saved settings are re-applied
on every (re)connect.

## Device JSON

On top of the mock agent's fields: `online`, `unitId`, `modelId`, `protocol`,
`dpi.{min,max,step,levels,default}`, `wheel.{mode,smartShift,sensitivity,tunable,torque}`,
`scroll.{hiRes,inverted,multiplier}`, `hosts.{count,current}`, and `actions` (the names valid in
`setButton`). SET accepts `dpi.current`, `pointerSpeed`, `wheel.*`, `scroll.*`, `hosts.current`
and `setButton`.

Settings are stored in `~/.config/logiconnect/hidagent.json`, keyed by device ID.

## Known limits

- When the kernel's `hid-logitech-hidpp` driver enables high-resolution scrolling itself,
  switching it off from here can make scrolling slower until the device reconnects.
- Only the settings above are supported. There is no gesture button movement (raw XY), no
  keyboard backlight and no firmware update.
- `--simulate` serves one simulated mouse. `SET /simulate/press {"cids": ["0x0053"]}` presses
  controls on it.
