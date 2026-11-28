# 0x1701 UserActivityMonitoring

Class: `devio::Feature1701UserActivityMonitoring` (asynchronous). Calls go through vtable slot `+0x38`, the function number is the third argument.

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
In all three responses a minimum-length check applies: fewer than 16 bytes (0x10) → exception `CommandResponseTooShort`.

## Function 0 — GetCapabilities

Request: no parameters (empty vector).

Response (minimum 16 bytes, the first 3 are actually read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 — some flag (`byte0 & 1`) [?] | — |
| 1 | 1 | byte, packed into bits 24–31 of the resulting word [?] | — |
| 2 | 1 | byte, packed into bits 16–23 of the resulting word [?] | — |

The result is placed into a single 32-bit state field as `(byte0 & 1) | (byte1 << 24) | (byte2 << 16)`.
The field names are not visible in the code (there are no trace strings) [?].

## Function 1 — SetUserIdleThreshold

Request (3-byte buffer, `operator_new(3)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | parameter from `SetUserIdleThresholdParameters+0` [?] | — |
| 1 | 2 | 16-bit value from `parameters+2` (threshold?) [?] | big-endian |

Response (minimum 16 bytes, the first 2 are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | 16-bit value (echo of the threshold?) [?] | big-endian |

The byte at offset 0 is placed in the high byte of the 16-bit field, byte 1 — in the low byte (`CONCAT11(byte0, byte1)`).

## Function 2 — GetUserActivityStatus

Request: no parameters.

Response: parsing is identical to function 0 (minimum 16 bytes, bytes 0–2 are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bit 0 — flag (`byte0 & 1`) [?] | — |
| 1 | 1 | bits 24–31 of the resulting word [?] | — |
| 2 | 1 | bits 16–23 of the resulting word [?] | — |

## Notifications — onFeatureReport

`onFeatureReport(int, vector<Byte>)`: minimum 2 bytes. Reads bytes 0–1 as a 16-bit big-endian value (`byte0<<8 | byte1`) and publishes `IIFeature1701UserActivityMonitoring::Report`.
The event number is not checked separately — the handler immediately treats the first 2 bytes as the payload.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | report payload (purpose not named) [?] | big-endian |
