# 0x1B04 SpecialKeys (reprogrammable keys/buttons v4)

Class: `devio::Feature1B04SpecialKeys` (asynchronous, commands via vtable slot `+0x38`,
response parsing in lambdas; plus thin synchronous wrappers).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Function numbers 0–5 confirmed in notes/02.

Synchronous wrappers:
- `GetCount`, `GetCtrlIdInfo`, `GetCtrlIdReporting`, `GetCapabilities` (the second overloads,
 376/520/424/376 bytes) — await the corresponding asynchronous future and copy the result fields.
- `SetCtrlIdReporting`, `ResetAllCidReportSettings` — call the `*Async` variants.

The names of individual flag bits do not appear in the trace; where a bit's meaning is given below,
it is taken from the HID++ 0x1B04 standard and marked [?].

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
| 5 | 1 | pos [?] | — |
| 6 | 1 | group [?] | — |
| 7 | 1 | gmask [?] | — |
| 8 | 1 | additionalFlags [?] | — |

The names of the fields at offsets 5–8 are given per the 0x1B04 standard (the fields are unnamed in the code) [?].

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

The bits of `reportingFlags`/`reportingFlags2` are not broken out in the code (the bytes are stored whole).
Per the 0x1B04 standard, byte 2 contains divert/dvalid, persist/pvalid, rawXY/rawXYvalid, and
byte 5 — analytics flags [?].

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
| 0 | 1 | capabilities — flags byte (whole, bits not broken out [?]) | — |

## Function 5 — ResetAllCidReportSettingsAsync

Request: no parameters. Response: not decoded (future<void>).
The synchronous `ResetAllCidReportSettings` is a wrapper over this method.

## Notifications

### onUnexpectedResponse(func, swid, data)

Produces the event `IIFeature1B04SpecialKeys::KeyReport` (`OnKeyDiverted`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | bit 0 | flagA [?] | — |
| 2 | bit 1 | flagB [?] | — |
| 3 | 2 | value [?] (remapped cid / second cid) | big-endian |

Byte 2 is read as a ushort together with byte 3; the 16-bit value at offset 3 overlaps
the high byte of this ushort. The data length is not checked before reading.

### onFeatureReport(int event, data)

Requires at least 8 bytes of payload and dispatches by event number (0..4) through
a jump table (`&UNK_1003b5f18` / `&DAT_10297dcae`). The table is not recovered in the code, so the
exact payload parsing per event is not visible. Known events of the class (from strings):
`KeyReport::onKeyChange`, `KeyReport::OnKeyDiverted` and `RawXYReport::onRawXY`.
Callback signatures (from the mangled names):
`KeyReport` — `void(uint, uint, bool, bool, uint)` and `void(vector<uint>)`;
`RawXYReport` — a separate raw X/Y event.

## Not decoded

- Exact payload parsing of `onFeatureReport` by event numbers 0..4 — the jump table is not
 recovered from the code.
- Bit layout of `flags`/`additionalFlags` (function 1) and `reportingFlags`/`reportingFlags2`
 (functions 2/3) — the code does not break the bytes into bits.
