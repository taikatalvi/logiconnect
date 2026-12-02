# 0x1B04 SpecialKeys (reprogrammable keys/buttons v4)

Class: `devio::Feature1B04SpecialKeys` (asynchronous, commands via vtable slot `+0x38`,
response parsing in lambdas; plus thin synchronous wrappers).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Function numbers 0–5 confirmed in notes/02.

Synchronous wrappers:
- `GetCount`, `GetCtrlIdInfo`, `GetCtrlIdReporting`, `GetCapabilities` (the second overloads,
 376/520/424/376 bytes) — await the corresponding asynchronous future and copy the result fields.
- `SetCtrlIdReporting`, `ResetAllCidReportSettings` — call the `*Async` variants.

The devio layer stores flag bytes whole. Bit meanings below are bound from how the agent's
higher layer (`logi::devices::feature_x1b04_special_keys`, `ctrlid_xflags_manager`) builds and
tests these bytes [asm]; see also `../11-buttons-mapping.md`. Names taken only from the public
HID++ spec are marked [?].

## Function 0 — GetCount

Request: no parameters.

Response (lambda; if empty — padded with 1 zero byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of control IDs | — |

## Function 1 — GetCtrlIdInfo

Request (command cached flag = 1):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index — ordinal of the control ID | — |

Response (lambda; padded with zeros to 10 bytes) — structure `GetCtrlIdInfoResponse`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 2 | taskId (tid) | big-endian |
| 4 | 1 | flags | — |
| 5 | 1 | pos (copied to a `uint*`; fetched but unused by the agent) | — |
| 6 | 1 | group (`uint*`; the agent passes NULL) | — |
| 7 | 1 | gmask (`Byte*`; the agent passes NULL) | — |
| 8 | 1 | xflags / additional flags (cached per CID by `ctrlid_xflags_manager`) | — |

Synchronous signature [code]: `GetCtrlIdInfo(index, uint* cid, uint* tid, Byte* flags, uint* pos,
uint* group, Byte* gmask, Byte* xflags)`. The names pos/group/gmask follow the public spec
(the agent never reads them) [?]. Byte 8 is named "xflags" by the agent's class
`ctrlid_xflags_manager` [code]; its bits as used by the agent [asm]:

| Byte 8 bit | Meaning | Evidence |
|---|---|---|
| 0 | raw-XY capable | `_has_rawxy_flag` @ 0x100af14c8 = `xflags & 1` |
| 2 | analytics-key-events capable | `_is_analytics_capable` @ 0x100a243b0 = `(xflags >> 2) & 1` |

Byte 4 (`flags`) is cached too, but no bit of it is tested by the agent.

## Function 2 — GetCtrlIdReporting

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Response (lambda; padded with zeros to 6 bytes) — structure `GetCtrlIdReportingResponse`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid, echo) — present, but not copied into the result | big-endian |
| 2 | 1 | reportingFlags — reporting flags byte | — |
| 3 | 2 | remap — remapped cid | big-endian |
| 5 | 1 | reportingFlags2 — second flags byte | — |

Bit meanings as written by the agent [asm] (`_divert` @ 0x100af0d6c, `_undivert` @ 0x100af09d0,
`_remap` @ 0x100af1150, `_enable_control_analytics` @ 0x100a23da8):

| Byte | Bit | Meaning |
|---|---|---|
| 2 | 0 | divert (logged as `diverted` in `OnKeyDiverted`) |
| 2 | 1 | change-divert, written with every divert/undivert/remap (name "dvalid" per public spec [?]) |
| 2 | 4 | raw XY |
| 2 | 5 | change-raw-XY |
| 5 | 0–1 | analytics key events enable + change (OR 0x03) |
| 5 | 2 | raw wheel |
| 5 | 3 | change-raw-wheel (always written) |

Bits 2–3 and 6–7 of byte 2 are never set by the agent.

## Function 3 — SetCtrlIdReportingAsync

Signature: `SetCtrlIdReportingAsync(unsigned int cid, Byte, unsigned int, Byte)`.

Request (6 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | reportingFlags | — |
| 3 | 2 | remap — remapped cid | big-endian |
| 5 | 1 | reportingFlags2 | — |

Response (lambda): not decoded (future<void>, success only).
The synchronous `SetCtrlIdReporting` is a wrapper over this method.

## Function 4 — GetCapabilities

Request: no parameters.

Response (lambda; if empty — padded with 1 zero byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | capabilities — flags byte (stored whole; no bit is tested by the agent's higher layer, so bit names stay unconfirmed [?]) | — |

## Function 5 — ResetAllCidReportSettingsAsync

Request: no parameters. Response: not decoded (future<void>).
The synchronous `ResetAllCidReportSettings` is a wrapper over this method.

## Notifications

### onUnexpectedResponse(func, swid, data)

Produces the event `IIFeature1B04SpecialKeys::KeyReport` (`OnKeyDiverted`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | bit 0 | diverted [asm: log `OnKeyDiverted(swid, control, diverted, remap)`] | — |
| 2 | bit 1 | second bool of the callback (unnamed; "dvalid" per public spec [?]) | — |
| 3 | 2 | remap — remapped cid [asm: same log] | big-endian |

Handled only for `func == 3` (a SetCtrlIdReporting response with a foreign swid). Callback:
`(uint swid, uint control, bool bit1, bool bit0, uint remap)` [asm @ 0x1003b567c].

Byte 2 is read as a ushort together with byte 3; the 16-bit value at offset 3 overlaps
the high byte of this ushort. The data length is not checked before reading.

### onFeatureReport(int event, data)

Requires at least 8 bytes of payload and dispatches by event number (0..4) through the jump table
at 0x10297dcae (targets recovered) [asm @ 0x1003b5eac]:

| Event | Payload | Produced callback |
|---|---|---|
| 0 | four CIDs, BE16 at 0, 2, 4, 6 (0 = empty) | `KeyReport::onKeyChange(vector<uint>)` |
| 1 | dx = int16 BE at 0, dy = int16 BE at 2 | `RawXYReport::onRawXY(int, int)` |
| 2 | five records `{cid BE16, event byte}` at offsets 0, 3, 6, 9, 12 | `onAnalyticsKeyEvents(vector<uint> cids, vector<uint> events)` |
| 3 | not handled | — |
| 4 | byte 0 bits 0–3 = periods, bit 4 = hi-res; bytes 1–2 = delta (int16 BE) | `RawWheelReport::onRawWheel(bool hires, uint periods, int delta)` |

## Not decoded

- Bits of `flags` (function 1, byte 4) and of `GetCapabilities` byte 0 — not tested anywhere in the agent.
- Meaning of the analytics event byte in event 2.

How assignments become these bytes: see `../11-buttons-mapping.md` section 3.
