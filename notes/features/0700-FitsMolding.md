# 0x0700 FitsMolding

Class: `devio::Feature0700FitsMolding` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).

Note: `SetMoldingPrepMode` and `StartMolding` both send **function 0**, differing by the payload
length (1 byte versus 5 bytes); this matches `notes/02-feature-functions.md`.

## Function 0 — SetMoldingPrepMode

The method argument is a single byte (mode).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | molding preparation mode | — |

Response: not parsed (`void` promise).

## Function 0 — StartMolding

The method argument is a 40-bit value (`param & 0xffffffffff`).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 5 | molding start parameter | little-endian (byte 0 — least significant, …, byte 4 — most significant) |

Response: not parsed (`void` promise).

## Function 1 — GetMoldingPrepMode

Request: empty.

Response (byte 0 is read; on an empty response it is padded with a zero, no exception is thrown):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | molding preparation mode | — |

## Notifications

`onFeatureReport` (@ 0x10051248c), event 0 (`param_1 == 0`) — `Event::onMoldingHaltEvent`
(`Producer<MoldingHaltEvent>`). The payload is copied, **padded with zeros to at least 2 bytes**, and the
first two bytes are loaded as one 16-bit word (raw `ldrh`, i.e. byte 0 = low byte) [asm]. The listener
callback (@ 0x100516384) passes that 16-bit value as the single argument of the listener's first virtual
method [asm].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | molding halt value (one 16-bit argument; may be a 2-byte structure). Meaning not established [?] — no consumer in the agent | little-endian |
