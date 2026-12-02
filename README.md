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
  - `tests/` — checks for `DevioEnums` and `HidppCodec` (run with `ctest --test-dir build`).
  - `qml/` — screens: device list, device detail (Point & Scroll / Lighting /
    Buttons), button-assignment modal, light/dark theme.
  - `fonts/` — UI and icon fonts.
- **`notes/`** — protocol documentation: `PROTOCOL.md` (single reference),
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
