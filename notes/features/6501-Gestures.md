# 0x6501 Gestures

Class: `devio::Feature6501Gestures` (synchronous — all calls go through the vtable slot
`+0x18`; there are no async variants in the code). With notifications.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Field names are taken from the `xTrace2a` trace strings.

The feature describes gestures via a "descriptor": the device returns a list of descriptor fields,
from which the library builds an array of `GestureInfo` (cache in this+0x168, stride 0x90 bytes).
Each gesture has a bit position of the enable field (GestureInfo+0x64) and a field of the
redirection/divert (GestureInfo+0x68). enable/divert requests address a single bit:
`byte0 = position >> 3` (byte index), `byte2 = 1 << (position & 7)` (bit mask).

## Mapping of methods to function numbers (from the code)

Exactly 9 wire calls, one per function 0–8:

| Function | Method (sync) |
|---|---|
| 0 | read_descriptor |
| 1 | IsEnabled |
| 2 | EnableNow |
| 3 | IsDiverted |
| 4 | DivertNow |
| 5 | GetSpec |
| 6 | ParamDefault |
| 7 | GetParam |
| 8 | SetParamNow |

## Function 0 — read_descriptor

Reads the gesture descriptor in chunks. Request (2 bytes, `operator_new(2)`), where
`idx` is the number of descriptor fields already read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | descriptor field index (`idx`: byte0 = idx>>8, byte1 = idx&0xff) | big-endian |

Response: a stream of descriptor field bytes. A first byte of 0 → no data
("Device returned no data for a descriptor request"). Each field starts with a
type byte (value 1 — gesture marker, 2 and 3 — other field types). The descriptor
word bytes accumulate in the buffer this+0x130; if there are too many fields (>0x7ce),
error 0x38 is returned. For detailed field decoding — see "Not decoded".

## Function 1 — IsEnabled

Arguments: `(gesture_index, bool* out, group)`. Request (3 bytes), where `off` is
the position of the enable field (GestureInfo+0x64):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | off >> 3 — byte index in the field map | — |
| 1 | 1 | 1 — number of bytes (constant) | — |
| 2 | 1 | 1 << (off & 7) — bit mask | — |

Response (at least 1 byte required): `enabled = (mask & response[0]) != 0` — offset 0.

## Function 2 — EnableNow

(`Enable` — a wrapper over `EnableNow`.) Before sending — `Feature::set_configured`.
Arguments `(gesture_index, bool enable)`. Request (4 bytes), `off` = enable position:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | off >> 3 | — |
| 1 | 1 | 1 — number of bytes (constant) | — |
| 2 | 1 | 1 << (off & 7) — bit mask | — |
| 3 | 1 | value: the bit mask if enable, otherwise 0 | — |

Response: not decoded (only a success flag).

## Function 3 — IsDiverted

Arguments `(gesture_index, bool* out, group)`. First it calls
`GetDivertFieldWidths`. Request (3 bytes), `off` = divert position (GestureInfo+0x68):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | off >> 3 | — |
| 1 | 1 | 1 — number of bytes (constant) | — |
| 2 | 1 | 1 << (off & 7) — bit mask | — |

Response (at least 1 byte required): `diverted = (mask & response[0]) != 0` — offset 0.

## Function 4 — DivertNow

(`Divert` — a wrapper over `DivertNow`.) Before sending — `Feature::set_configured`
and `GetDivertFieldWidths`. Arguments `(gesture_index, bool divert)`. Request (4 bytes),
`off` = divert position:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | off >> 3 | — |
| 1 | 1 | 1 — number of bytes (constant) | — |
| 2 | 1 | 1 << (off & 7) — bit mask | — |
| 3 | 1 | value: the bit mask if divert, otherwise 0 | — |

Response: not decoded (only a success flag).

## Function 5 — GetSpec

Arguments `(spec_index, vector* out, group)`. Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | spec_index | — |
| 1 | 1 | 0xFF — constant | — |

Response: an opaque blob; the returned vector is truncated/padded to the expected
length of the spec (cache this+0x188, a word per spec_index). The fields are not interpreted.

## Function 6 — ParamDefault

Arguments `(param_index, vector* out, group)`. Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_index | — |
| 1 | 1 | 0xFF — constant | — |

Response: an opaque blob of default values; truncated/padded to the expected
length of the parameter (cache this+0x1a0, a word per param_index).

## Function 7 — GetParam

Arguments `(param_index, vector* out, group)`. Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_index | — |
| 1 | 1 | 0xFF — constant | — |

Response: an opaque blob of the current parameter value; truncated/padded to
the expected length (cache this+0x1a0, a word per param_index).

## Function 8 — SetParamNow

(`SetParam` — a wrapper over `SetParamNow`.) Before sending — `Feature::set_configured`.
Checks that the length of the input vector equals the expected length of the parameter (otherwise error
0x3b). Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_index | — |
| 1 | 1 | 0xFF — constant | — |
| 2 | N | parameter value (from the input vector) | — |

Response: not decoded (only a success flag).

## Notifications — onFeatureReport

The `event_id` argument (param_1) **is not used**: the payload itself is decoded,
which contains several consecutive records. Record format:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | high nibble = EventType, low nibble = payload length (N) | — |
| 1 | N | payload | — |

A byte of 0 → end. When N==0 or there are not enough bytes — the log "device sent 6501 packet with bad
length". For each record `SendReport(EventType, payload)` is called.

`SendReport` decodes from the payload the index of the diverted gesture (`dvi`, the field width is
cached in this+0x1e8, via `decode_field`), finds the corresponding `GestureInfo`
and, depending on the gesture's report type (GestureInfo+0x60: case 1, 2, …), forms
different `GestureReport`s. For detailed field decoding — see "Not decoded".

## onUnexpectedResponse(func, swid, data)

Handles unsolicited responses with `func == 2` (enable) and `func == 4` (divert) as
state-change notifications. Decoding:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | base byte index (bitBase = byte0 << 3) | — |
| 1 | 1 | count — number of byte pairs that follow | — |
| 2 | 2×count | pairs (mask, …): for each set bit of the mask, gesture_index = bitBase + bit position is computed, and an enable/divert change report is formed | — |

## Internal functions (without their own numbers)

`GroupOpen/GroupClose/GroupIsEnabled/GroupIsDiverted/GroupGetSpec/GroupParamDefault/
GroupGetParam` — management of gesture "groups" (cache this+0x118, combining
IsEnabled/IsDiverted/GetParam, etc.), they send no wire commands. `GetDivertFieldWidths`,
`decode_field`, `width_of_field`, `copy_modifiers`, `clear_modifiers`,
`process_group_field`, `save_gesture`, `validate_group`, `GetRawDescriptor`,
`GetGestureInfo` read the descriptor cache (and/or call `read_descriptor`), but themselves
send no new functions to the device. `GetDivertFieldWidths` reads the descriptor field
widths via a separate vtable slot `+0xe0` (an internal field-reading mechanism, not a
feature function number).

## The descriptor structure and GestureInfo (`read_descriptor` @ 100433314)

The descriptor is a stream of fields; each field starts with a type byte `T`. Decoding goes by
the high nibble `T>>4` (for `T<0x10` — by the value itself). The gesture currently being built
accumulates in the scratch buffer `this+0x148` (`operator_new(0x90)`), the fields are saved into its
vectors, and a terminator field (`T>>4 ∈ {1,5}` or `T>=0x80`) commits the gesture via
`save_gesture` (push into the vector `this+0x168`, stride 0x90).

| Type byte `T` | Purpose |
|---|---|
| `0x00` | continuation ID (skip, "continuation ID…") |
| `0x01` | end-of-gesture-list marker → `this[0x180]=1`, the descriptor is complete |
| `0x02` | high byte of gesture-ID: `accA` (scratch+0x00), goes `<<8` into the ID of the next record |
| `0x03` | second accumulator `accB` (scratch+0x04) |
| `0x04` | group field → `process_group_field` |
| `0x1x` / `0x5x` / `≥0x80` | **gesture record**: usage-ID, report-type, enable/divert; calls `save_gesture` |
| `0x2x` / `0x3x` | `ParamInfo` element (+ nibble in `this+0x1a0`); `0x3x` sets a bool |
| `0x4x` | `SpecInfo` element (+ nibble in `this+0x188`) |
| `0x6x` / `0x7x` | `button_usage` element (`0x6x`→kind `0x100`, `0x7x`→kind `1`) |

The field word byte (`T<<8 | data`) accumulates in the buffer `this+0x130` (limit `0x7ce`,
otherwise error `0x38`). A field with a type from `{0,1}` is allowed to be incomplete, the rest — not.

### GestureInfo (0x90 bytes)

Offsets confirmed by the copying in `GetGestureInfo` @ 100434988 and the scratch
writes in `read_descriptor`.

| Offset | Size | Field | Source |
|---|---|---|---|
| 0x00 | 4 | `[?]` accumulator A | type byte `0x02`; reset to 0 on committing the gesture |
| 0x04 | 4 | `[?]` accumulator B | type byte `0x03` |
| 0x08 | 2 | gesture usage ID | `(accA<<8) | data` of the gesture record |
| 0x0c | 1 | "has enable field" flag | bit0 of the gesture record type byte |
| 0x0d | 1 | "has divert field" flag | bit1 of the type byte (bit reversal, see NEON) |
| 0x0e–0x10 | 3 | `[?]` boolean flags | bits2..4 of the type byte |
| 0x11 | 1 | `[?]` flag | bit5 of the type byte |
| 0x18 | 0x18 | `vector<SpecInfo>` (elem 0xc) | `0x4x` fields |
| 0x30 | 0x18 | `vector<ParamInfo>` (elem 0x10) | `0x2x`/`0x3x` fields |
| 0x48 | 0x18 | `vector<button_usage>` (elem 8) | `0x6x`/`0x7x` fields |
| 0x60 | 4 | report type (gesture report type) | usage-ID → table `DAT_1029923e8`, otherwise `7` |
| 0x64 | 4 | enable field position index | when the +0x0c flag is set; index in the list `this+0x1b8` |
| 0x68 | 4 | divert field position index | when the +0x0d flag is set; index in the list `this+0x1d0` |
| 0x70 | 0x18 | `vector<Byte>` — field widths (in bits) / modifiers | `SpecInfo` of type 2 (filled in `GetDivertFieldWidths`) |
| 0x88 | 1 | "divert widths computed" flag | `GetDivertFieldWidths` |
| 0x8c | 4 | divert report index (16-bit word, **big-endian**) | `SpecInfo` of type 3 |

Report type (+0x60) defaults to `7`; for known usage-IDs it is taken from the table
`DAT_1029923e8` (pairs `{report_type, usage_id}`), values `1..6`. The mapping of
report-type → report class — see the SendReport section below.

### Sub-structures

- **SpecInfo (0xc, 3×int):** `[0]` = sub-field type `1/2/3`, `[1]` = `[?]` low nibble
 of the type byte, `[2]` = field id for reading widths via vtable `+0xe0`.
- **ParamInfo (0x10, 4×int):** `[0]` = value, `[1]` = `[?]` subtype nibble,
 `[2]` = `[?]` index, `[3]` = bool (`1` for `0x3x`, `0` for `0x2x`).
- **button_usage (8):** the low 32 bits = kind (`0x100` for `0x6x`, `1` for `0x7x`),
 the high 32 bits = 12-bit usage value (`data & 0xfff | accA<<12`).

### SpecInfo sub-field types (1/2/3)

Interpreted in `GetDivertFieldWidths` @ 100435540 by `SpecInfo[0]`:

| Type | What it encodes | Where it is written |
|---|---|---|
| 1 | width of the enable/divert bit field ("dvi_width") | first byte → `this+0x1e8` |
| 2 | report field width bytes (modifiers) | into `GestureInfo+0x70` |
| 3 | divert report index | 16-bit byte swap (big-endian) → `GestureInfo+0x8c` |

Packing of +0x8c (line 2594):
`*(uint*)(gi+0x8c) = (ushort)(*p >> 8) | ((ushort)*p & 0xff00) << 8` — a swap of
the two bytes of the read value, i.e. reading the 16-bit word as big-endian.

### NEON / vector code

The precedent `0x8123` is confirmed: in `read_descriptor` the "NEON" operations carry
no swap meaning.
- `NEON_ushl(...)` on line 1400 is the unpacking of individual bits of the gesture type byte into
 boolean bytes +0x0c..+0x11 (verified against the scalar branches: +0x0c=bit0 is read as
 "has enable", +0x0d is read as "has divert").
- The long loops with `puVar11[-3]/[-4]…` are an ordinary reallocate+move of elements of a
 `std::vector` (libc++), not a data swap.

## SendReport / GestureReport (`SendReport` @ 100438998)

`onFeatureReport` slices the payload into records `(high nibble = EventType,
low nibble = length)` and calls `SendReport(EventType, payload)` on each.

Common prologue (for all types):
1. `dvi = decode_field(payload, &bitpos, width=this+0x1e8 (dvi_width), signed=true)` —
 the index of the diverted gesture (trace "decoding dvi_width %d val=%d").
2. Check `dvi < size(this+0x1d0)`, otherwise the log "device sent dvi %d which doesn't
 exist…" and exit.
3. `uVar5 = (this+0x1d0)[dvi]` — the gesture index in the array `this+0x168`;
 `gi = this+0x168 + uVar5*0x90`; `usage_id = gi+0x8` (→ into the report).
4. Branch by `gi+0x60` (report type).

Decoding of values: the widths are taken from `GestureInfo+0x70` (one byte per
field, with clamping as in `width_of_field`); `width==0` switches `decode_field` into
variable-length mode. When `gi+0x8c != 0` (there is a divert report index), types 3(else)
/4/5/6 decode an additional leading unsigned field and shift the width index by 1.

`decode_field` @ 100439940:
- `width>0`: reads `width` bits big-endian (MSB-first), on `signed` — sign
 extension.
- `width==0`: variable length — groups of 4 bits, bit3 = continuation, the low 3 bits
 = payload; on `signed` a zig-zag at the end (`-(x&1) ^ (x>>1)`).

Common header of the GestureReport object: `+0x18` = gesture index `uVar5`, `+0x1c` =
usage-ID, `+0x20` = EventType (in type 3/start — the constant `1`).

| `gi+0x60` | Report class | Decoded fields (after the header) |
|---|---|---|
| 1 | `GestureReport::OnGesture` | none (only index/ID/EventType) |
| 2 | `GestureReport::OnGestureTriggerXY` | 2 unsigned: X (+0x24), Y (+0x28); widths = bytes[0],[1] |
| 3, EventType==1 | `GestureReport::OnGestureFingerStart` | 4 signed (+0x24,+0x28,+0x2c,+0x30); widths = bytes[0..3] |
| 3, otherwise | `GestureReport::OnGestureFingerProgress` | opt. divert field (+0x24) + 4 signed (+0x28,+0x2c,+0x30,+0x34) |
| 4 | `GestureReport::OnGestureDxDy` | opt. divert field (+0x24), dx (+0x28), dy (+0x2c), byte +0x30=0 |
| 5 | `GestureReport::OnGestureDxDy` | opt. divert field (+0x24), dx (+0x28), +0x2c=0, dy (+0x30), +0x34=0 |
| 6 | `GestureReport::OnGestureDxDy` | opt. divert field (+0x24), dx (+0x28), +0x2c=+0x30=0, dy (+0x34) |
| otherwise (incl. 7) | `GestureReport::OnGestureUnknown` | the raw remainder of the payload is copied as `vector<Byte>` |

The class names are from the strings `s_Feature6501Gestures__GestureRepo_*` (read from `__DATA`).
Types 4/5/6 give the same class `OnGestureDxDy`, but lay dx/dy into different
slots of the object (apparently the "both axes / single axis" configurations); the exact member names
dx/dy/"divert field" are absent in the code — `[?]`.

## Not decoded

- The exact member names of `GestureReport` (X/Y, dx/dy, the leading field when `+0x8c != 0`) —
 the code has only offsets, no names. The purpose of the boolean flags `GestureInfo+0x0e..0x11`
 (bits2..5 of the type byte) is not used further in the code — `[?]`.
- The fields `SpecInfo[1]` / `ParamInfo[1],[2]` (nibble/index) — the purpose is not traced.
- **Contradiction with `notes/02-feature-functions.md`:**
 the table assigns `IsEnabled` to function 2 (and marks it
 asynchronous). In the code the synchronous `IsEnabled` uses function **1**,
 and function 2 is `EnableNow` (set). There is no asynchronous `IsEnabled` in the class.

## Agent usage: GestureId → CID and index lookup (2026-12 review)

- `devio_feature_6501::get_control_id(GestureId)` @ 0x100928478 (also used by `devio_feature_x6501`)
  maps device gesture IDs to 0x1B04 control IDs [asm]: 0x2762 → CID 0x52, 0x27D3 → CID 0xC3,
  0x27D4 → CID 0xC4, anything else → 0. These are the gestures that the agent treats like buttons
  (`feature_x1b04_special_keys::on_x6501_gesture_key_event`).
- `devio_feature_x6501::get_index(GestureId)` @ 0x100978960 calls `GetGestureInfo(i)` for
  i = 0, 1, … until the info's id field equals the requested GestureId; the gesture index used by
  the enable/divert bitmaps is that `i` [asm].
- When a 0x6501 gesture is relied on (`set_rely_on_6501_gesture_event(true)`), 0x1B04 does not divert
  raw XY for the same control (see `../11-buttons-mapping.md` section 3.3).
