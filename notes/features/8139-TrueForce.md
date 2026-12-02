# 0x8139 TrueForce

Class: `devio::Feature8139TrueForce` (synchronous, calls via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getGainKF

Synchronous call `+0x18`, func 0. No parameters. At least 2 bytes of response are required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `gainKF` (name from the signature `getGainKF(unsigned short*)`; with a byte swap) | big-endian |

## Function 1 — setGainKF

Synchronous call `+0x18`, func 1. The `unsigned short` argument with a byte swap.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `gainKF` (name from the signature `setGainKF(unsigned short)`) | big-endian |

Response is not decoded.

## Function 2 — getGainTF

Synchronous call `+0x18`, func 2. No parameters. At least 2 bytes of response are required.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `gainTF` (name from the signature `getGainTF(unsigned short*)`; with a byte swap) | big-endian |

## Function 3 — setGainTF

Synchronous call `+0x18`, func 3. The `unsigned short` argument with a byte swap.

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | `gainTF` (name from the signature `setGainTF(unsigned short)`) | big-endian |

Response is not decoded.

## Notifications

### onFeatureReport(event, data) @ 1004a4c88

Two events are handled — number 0 and number 1 (the rest are ignored). Both require at least 2 bytes, read the first 2 bytes with a byte swap, and publish `IIFeature8139TrueForce::Event`. The full trace strings are `feature8139TrueForce::report::onGainKFUpdated` (event 0, string @ 102be33a6) and `feature8139TrueForce::report::onGainTFUpdated` (event 1, string @ 102be33d4) [asm]. The handler signature is `Event::*(unsigned short)` [code].

| Event | Offset | Size | Field | Byte order |
|---|---|---|---|---|
| 0 | 0 | 2 | `gainKF` (onGainKFUpdated) [asm] | big-endian |
| 1 | 0 | 2 | `gainTF` (onGainTFUpdated) [asm] | big-endian |
