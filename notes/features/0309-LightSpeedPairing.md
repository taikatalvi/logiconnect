# 0x0309 LightSpeedPairing

Class: `devio::Feature0309LightSpeedPairing` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).

## Function 0 — startPairing

Request: empty.
Response: not parsed (`void` promise), the response body is discarded.

## Function 1 — stopPairing

Request: empty.
Response: not parsed (`void` promise).

## Function 2 — getConnectionStatus

Request: empty.

Response (on an empty response `DevioExceptionCommandResponseTooShort` is thrown):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | connection status; the value is clamped to the range 0..2 (`if (v>1) v=2`) | — |

## Function 3 — getLastConnectedDeviceSerialNum

Request: empty.

Response (on an empty response or if the length is ≤ the value of byte 0 — `DevioExceptionCommandResponseTooShort`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | serial number length (N) | — |
| 1 | N | serial number (string) | — |

## Notifications

`onFeatureReport`:

- Event 1 (`param_1 == 1`) — `Event::onConnectionStatusEvent` (trace "Connection status event %d").
 On an empty payload `DevioExceptionCommandResponseTooShort` is thrown.

 | Offset | Size | Field | Byte order |
 |---|---|---|---|
 | 0 | 1 | connection status | — |

- Event 0 (`param_1 == 0`) — `Event::onHaltEvent` (trace "Pairing halt event %d").
 On an empty payload `DevioExceptionCommandResponseTooShort` is thrown.

 | Offset | Size | Field | Byte order |
 |---|---|---|---|
 | 0 | 1 | pairing halt reason/code [?] | — |
