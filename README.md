# logiconnect

A native C++ Qt/QML client that reproduces the Logi Options+ interface on top of
the local **LogiConn** protocol (how the app talks to the system agent), together
with documentation of the protocol itself.

> Unofficial project. Not affiliated with or endorsed by Logitech.

## Layout

- **`qt-native/`** — the client (Qt 6, QML) and a pure-C++ mock agent.
  - `src/` — `main.cpp`, `AgentClient` (a LogiConn client over `QLocalSocket`),
    `mock_agent.cpp` (mock agent: same framing/REST-JSON, two devices, live battery),
    `DevioEnums` (the agent's transport enums — bus, link, device type, feature protocol —
    and the HID usage page → report ID → interface mapping), `HidppCodec` (HID++ encoders and
    decoders that follow what the agent sends: VLP packetizing and reassembly, battery 0x1004 /
    0x1001, backlight 0x1982 / 0x1983, button reporting 0x1B04, pointer speed, haptics 0x19B0).
  - `src/hid/` — direct device access without the Logi agent: discovery (hidraw on Linux,
    hidapi on macOS / Windows), HID++ 2.0 requests and features, button actions (uinput,
    CGEvent, SendInput), and a simulated MX Anywhere 3S.
  - `src/hidagent/` — `hidagent`, a LogiConn server backed by real devices.
  - `linux/` — udev rules and a systemd user service for `hidagent`.
  - `tests/` — checks for `DevioEnums`, `HidppCodec` and the device layer against the
    simulated mouse (run with `ctest --test-dir build`).
  - `qml/` — screens: device list, device detail (Point & Scroll / Lighting /
    Buttons), button-assignment modal, light/dark theme.
  - `fonts/` — UI and icon fonts.
- **`notes/`** — protocol documentation: `PROTOCOL.md` (single reference), the device
  backend (`15-device-backend.md`),
  the devio transport, HID++ 1.0/2.0, the per-feature catalog
  (`notes/features/*.md`), and design tokens.
- **`proto/`** — the complete set of 84 protobuf schemas of the application model
  (`tools/extract_protos.py`); `proto_decoded/` holds the older partial decode.
- **`tools/`** — analysis helper scripts.

## The LogiConn protocol (in brief)

The app talks to the agent over a UNIX socket using frames:

```
[4B total length LE][4B protoLen BE]["json"][4B payloadLen BE][payload]
```

The payload is REST-over-socket JSON: a request is `{msg_id, verb, path, payload}`,
success is `response.result.code === "SUCCESS"`, and data lives in `payload`. See
[`notes/PROTOCOL.md`](notes/PROTOCOL.md) for the full description.

## Building the client

Requires Qt 6 (qtbase + qtdeclarative), CMake and Ninja.

```bash
cd qt-native
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
```

Run (client + mock agent):

```bash
cd qt-native
./build/mockagent & ./build/logiqt
```

Without a device, `hidagent --simulate` serves a simulated MX Anywhere 3S:

```bash
cd qt-native
./build/hidagent --simulate & ./build/logiqt
```

## Platforms

| | Linux | macOS | Windows |
|---|---|---|---|
| Client `logiqt` | yes | yes | yes |
| `hidagent` (real devices) | hidraw | hidapi | hidapi |
| Button actions | uinput | CGEvent | SendInput |

On macOS and Windows, CMake uses an installed hidapi, or fetches the official
`hidapi-0.14.0` release when none is installed.

## Configuring real devices

`hidagent` takes the place of the Logi agent. It talks HID++ directly to Logitech mice and
keyboards, through a Bolt or Unifying receiver or over Bluetooth. Supported settings:

- DPI and pointer speed;
- wheel mode (ratchet or free spin), SmartShift and its sensitivity;
- high-resolution and reversed scrolling;
- Easy-Switch channel;
- button and keyboard key assignments (native remaps, or key, media and mouse actions through
  input emulation);
- gestures: hold the gesture button and move the mouse up, down, left or right (or just click
  it), with a separate action for each;
- keyboard backlight: on/off, brightness, mode, effect and power saving (0x1982), or on/off,
  hand detection and its duration (0x1983);
- keyboard Fn inversion (0x40A0, 0x40A2, 0x40A3);
- battery.

Settings are saved and re-applied on every reconnect. See
[`notes/15-device-backend.md`](notes/15-device-backend.md).

### Linux (Ubuntu 24.04 or newer)

```bash
sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-declarative-dev \
     qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-window qml6-module-qtqml-workerscript
cd qt-native
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build && ctest --test-dir build
cmake --install build --prefix ~/.local
```

Give your user access to the devices and to `/dev/uinput`, then reconnect the receiver or
the Bluetooth device:

```bash
sudo cp linux/70-logiconnect.rules /etc/udev/rules.d/
sudo udevadm control --reload && sudo udevadm trigger
```

Run the backend as a user service, then start the client (it finds the hidagent socket in
`$XDG_RUNTIME_DIR` automatically):

```bash
mkdir -p ~/.config/systemd/user && cp linux/logiconnect-hidagent.service ~/.config/systemd/user/
systemctl --user daemon-reload && systemctl --user enable --now logiconnect-hidagent
logiqt
```

Logs: `journalctl --user -u logiconnect-hidagent -f`. Do not run Solaar or logiops at the
same time, because they set the same device settings.

### macOS

Quit Logi Options+ first: it holds the same devices. Then:

```bash
cd qt-native
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build
./build/hidagent & ./build/logiqt
```

Allow the terminal (or wherever `hidagent` runs) under **Input Monitoring**, so it can open the
devices, and under **Accessibility**, so emulated actions such as ⌘C reach other apps. After a
rebuild, remove `hidagent` (or the terminal) from Accessibility and add it again; macOS ties the
grant to the binary.

### Windows

Quit Logi Options+, build with Qt 6 and CMake (MSVC or MinGW), then start `hidagent.exe` and
`logiqt.exe`. The client connects to the `logiconnect-<user>` named pipe. No extra permissions are
needed.
