# 0x1A01 3DSensor

Class: `devio::Feature1A013DSensor` (synchronous). Calls through vtable slot `+0x18`, the function number is the second argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
There are no field names in the code (no trace strings), so only the types and byte order are given; the purpose is marked [?].

## Function 0 — SetParameters

Signature: `SetParameters(Byte, Byte, short, Byte, Byte, short, short, short)`.
The response is only checked for a minimum length of 12 bytes (the fields are not decoded).

Request (12-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (Byte) [?] | — |
| 1 | 1 | argument 2 (Byte) [?] | — |
| 2 | 2 | argument 3 (short) [?] | big-endian |
| 4 | 1 | argument 4 (Byte) [?] | — |
| 5 | 1 | argument 5 (Byte) [?] | — |
| 6 | 2 | argument 6 (short) [?] | big-endian |
| 8 | 2 | argument 7 (short) [?] | big-endian |
| 10 | 2 | argument 8 (short) [?] | big-endian |

## Function 1 — GetParameters

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | fixed 0 [?] | — |

Response (at least 11 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Byte [?] | — |
| 1 | 2 | short [?] | big-endian |
| 3 | 1 | Byte [?] | — |
| 4 | 1 | Byte [?] | — |
| 5 | 2 | short [?] | big-endian |
| 7 | 2 | short [?] | big-endian |
| 9 | 2 | short [?] | big-endian |

The response structure matches the `SetParameters` arguments.

## Function 2 — GetNumOfModes

Request (1-byte buffer, fixed 0).

Response (at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | number of modes [?] | — |

## Function 3 — SetMode

Signature: `SetMode(Byte)`. The response is not decoded.

Request (1-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | mode number | — |

## Function 4 — Get3DSensorState

Request (1-byte buffer, fixed 0).

Response (at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | sensor state [?] | — |

## Notifications — onFeatureReport

`onFeatureReport(int event, vector<Byte> const&)` @ `1003a53dc`.

Offsets are counted from the start of the vector (`begin`), i.e. from the first byte of the payload (the header is already stripped by the caller).

### General unpacking mechanics

- **Length check (one for all branches):** `size(vector) < 8` → exit, no report is created. Minimum — 8 bytes.
- **Branching only by `event` (the caller's argument), not by configuration/mode.** Unpacking reads none of `this`'s fields: the stored mode (`SetMode`/`SetParameters`) does not affect the payload parsing here. `SetMode` only sends a packet (function 3) and caches nothing in the object.
- **Routing:**
 - `event == 2` → `Notif2Report`;
 - `event == 1` → `Notif1Report`;
 - `event == 0` → `RawXYZReport`;
 - **any other value** (3, 4, …) → jump to exit, no report is created (the previous wording "other events, including 0" was wrong — the Raw branch is given strictly by `event == 0`).
- **Signedness and byte order:** each field is read as `ushort` (unsigned 16-bit) and reversed `x>>8 | x<<8` — this is an ordinary scalar BE→host swap, two bytes per field. Thus on the wire — **big-endian unsigned 16-bit**. There are no NEON/vector operations (cf. the 0x8123 precedent): here each field is read and reversed by a separate scalar pair of instructions.
- There are no field names in the binary: the strings `s_Feature1A013DSensor__Notif2Repor…` etc. are trace labels of the callbacks (`Feature1A013DSensor::Notif2Report::onNotif2`, `…::onNotif1`, `RawXYZReport::onRawXYZReport`), not field names. So the field purposes are marked `[?]`, except X/Y/Z, which follow from the type name `RawXYZReport`.

### Event 2 → `Notif2Report` (5 fields, 10 bytes read)

Note: the branch reads 5 fields (offsets 0…9, i.e. 10 bytes) with only 8 bytes guaranteed by the common check. The 5th field (offset 8) may be read beyond the minimum 8-byte buffer.

| Offset | Size | Field | Signedness (API, [code]) | Byte order |
|---|---|---|---|---|
| 0 | 2 | field 1 [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 2 | 2 | field 2 [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 4 | 2 | field 3 [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 6 | 2 | field 4 [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 8 | 2 | field 5 [?] | signed (wire bytes read as u16 and swapped) | big-endian |

### Event 1 → `Notif1Report` (3 fields, 6 bytes read)

| Offset | Size | Field | Signedness (API, [code]) | Byte order |
|---|---|---|---|---|
| 0 | 2 | field 1 [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 2 | 2 | field 2 [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 4 | 2 | field 3 [?] | signed (wire bytes read as u16 and swapped) | big-endian |

### Event 0 → `RawXYZReport` (3 fields, 6 bytes read)

| Offset | Size | Field | Signedness (API, [code]) | Byte order |
|---|---|---|---|---|
| 0 | 2 | X [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 2 | 2 | Y [?] | signed (wire bytes read as u16 and swapped) | big-endian |
| 4 | 2 | Z [?] | signed (wire bytes read as u16 and swapped) | big-endian |

### What is not extracted

- **Purpose of fields 1–5 / X-Y-Z.** There are no trace strings with field names in the code (only report type names), so the semantics of the axes/flags cannot be recovered — marked `[?]`.
- **Signedness at the API level — resolved [code].** The report callbacks are bound as
 `RawXYZReport::*(short, short, short)`, `Notif1Report::*(short, short, short)` and
 `Notif2Report::*(short, short, short, short, short)` (the `std::__bind` signatures in the agent's symbols), so the
 swapped values are delivered to subscribers as **signed** 16-bit integers. Read the wire values as big-endian `int16`.
- **No consumer in the agent.** No higher-level `logi::devices::*` wrapper requests `IFeature1A013DSensor`, and there are
 no strings naming 0x1A01 outside the devio class itself, so neither the request fields nor the notification fields
 can be named from this binary. All remaining open markers in this file stay open for that reason.
