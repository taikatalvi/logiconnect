# 0x4600 Crown

Class: `devio::Feature4600Crown` (synchronous methods via vtable `+0x18`; `onUnexpectedResponse` and `onFeatureReport` publish the event `CrownEvent`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
The fields populate members of the `IIFeature4600Crown::CrownInfo` / `CrownMode` / `CrownEvent` structures. Member names are absent in the devio code, but the agent's higher layer (`feature_x4600_crown`, `feature_4600_crown`, `crown_state_machine`) binds most of them through log strings and how it uses the values [asm]; see `../11-buttons-mapping.md` section 6. Short responses are zero-padded to the required length.

## Function 0 — GetInfo

Synchronous call `+0x18`, func 0. No parameters. The last call argument is 1 (cached).
Populates `CrownInfo*`. At least 6 bytes required (missing ones are zero-padded).

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | bit 0 | flag [?] | — |
| 0 | bit 1 | flag [?] | — |
| 0 | bit 2 | flag [?] | — |
| 0 | bit 3 | flag [?] | — |
| 0 | bit 4 | flag [?] | — |
| 0 | bit 5 | flag [?] | — |
| 1 | bit 0 | flag [?] | — |
| 1 | bit 1 | flag [?] | — |
| 1 | bit 2 | flag [?] | — |
| 1 | bit 3 | flag [?] | — |
| 2 | 2 | 16-bit value [?] | big-endian (`>>8 \| <<8`) |
| 4 | 2 | 16-bit value [?] | big-endian |

## Function 1 — GetMode

Synchronous call `+0x18`, func 1. No parameters. Populates `CrownMode*`. At least 5 bytes required (zero-padded).

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reporting mode: 1 = native (HID), 2 = diverted (HID++) | — |
| 1 | 1 | ratchet mode: 1 = free wheel, 2 = ratchet | — |
| 2 | 1 | byte field — not interpreted by the agent [?] | — |
| 3 | 1 | byte field — not interpreted by the agent [?] | — |
| 4 | 1 | byte field — not interpreted by the agent [?] | — |

Bytes 0–1 are copied as one 16-bit word, i.e. byte 0 → `CrownMode` byte 0 and byte 1 → byte 1.
Meanings [asm]: `feature_x4600_crown::_divert_input(divert, force)` @ 0x100b19f4c writes byte 0 =
`divert ? 2 : 1` (log `reporting diverted set to %d`); `_set_ratchet_mode(mode)` @ 0x100b1a708 writes
byte 1 = `mode == RATCHET(2) ? 2 : 1` (protobuf `CrownMode.RatchetMode FREEWHEEL=1, RATCHET=2`).
Each setter first calls GetMode and writes 0 into the other byte ("leave unchanged").

## Function 2 — SetMode

Synchronous call `+0x18`, func 2. Before sending, `Feature::set_configured` is called (on failure — trace `set_configured failed`). Argument `CrownMode*`; a 5-byte request is built from the same fields that GetMode reads, and the response reads the same structure (at least 5 bytes).

Request (5 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reporting mode (0 = keep, 1 = native, 2 = diverted) | — |
| 1 | 1 | ratchet mode (0 = keep, 1 = free wheel, 2 = ratchet) | — |
| 2 | 1 | byte field (from `CrownMode` offset 4), echoed from GetMode [?] | — |
| 3 | 1 | byte field (from `CrownMode` offset 8), echoed from GetMode [?] | — |
| 4 | 1 | byte field (from `CrownMode` offset 0xc), echoed from GetMode [?] | — |

Response: same as GetMode (at least 5 bytes, same offsets/fields).

## Notifications

### onUnexpectedResponse(func, swid, data) @ 100417880

Publishes `IIFeature4600Crown::CrownEvent`. (The trace string was erroneously copied from `Feature1B04SpecialKeys`: `onUnexpectedResponse(func=%d, swid=0x%x)`.) `swid` and the data bytes are placed into the event in the same layout as the GetMode response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reporting mode (1 native / 2 diverted) | — |
| 1 | 1 | ratchet mode (1 free wheel / 2 ratchet) | — |
| 2 | 1 | byte field [?] | — |
| 3 | 1 | byte field [?] | — |
| 4 | 1 | byte field [?] | — |

Consumer: `feature_4600_crown::onModeChanged(unsigned int swid, CrownMode)` (log `swid %d mode: %d  m_crown_mode: %d`) [code].

### onFeatureReport(event, data) @ 100418078

Publishes `IIFeature4600Crown::CrownEvent`. Condition: `event == 0` and data length ≥ 15 bytes, otherwise the event is not formed. Read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | rotation state: 1/2 = turning (→ `turn()`), 3 = stop | — |
| 1 | 1 | slot — rotation increments (signed, sign-extended to int) | — |
| 2 | 1 | ratchet — ratchet clicks (signed) | — |
| 3 | 1 | proximity state: 3 → `proximity_stop()` | — |
| 4 | 1 | touch state: 1 → `touch_start()`, 3 → `touch_stop()` | — |
| 5 | 1 | tap/gesture byte: 1 → state switch and a delegate call with this byte (probably `on_gesture`) [?] | — |
| 6 | 1 | button (press) state: 1 = start, 5 = stop → `press_stop()` (matches `CrownButtonState START=1 … STOP=5`) | — |
| 14 | 2 | speed | big-endian (`>>8 \| <<8`) |

Bytes 3–6 are copied as one 32-bit word into `CrownEventData` +0xc..+0xf. Usage [asm]:
`crown_state_machine::on_crown_state_changed` @ 0x1008982e8; field names from
`feature_4600_crown::on_turn(int slot, int ratchet, short speed, State, bool)` and its log
`%s_event (state: %d, slot: %d, ratchet: %d, speed: %d)` [code]. Bytes 7–13 are not read.

## Not decoded

- `CrownInfo` (function 0) — the agent's higher layer never reads these bits, so their names stay [?].
- `CrownMode` bytes 2–4 and event byte 5's exact delegate binding.
