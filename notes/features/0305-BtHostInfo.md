# 0x0305 BtHostInfo

Class: `devio::Feature0305BtHostInfo` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
There are no `xTrace` strings with field names in the requests/responses — names are by offset, purpose `[?]`.

## Function 0 — getConnectedDeviceNum

Request: empty.

Response (byte 0 is read; ≥2 bytes required, otherwise the result is 0):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | number of connected devices [?] | — |

## Function 1 — getConnectedDeviceAddress

The method argument is an `unsigned char` (device index), goes into the request.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | device index | — |

Response (minimum 7 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 6 | device Bluetooth address | bytes 0,1 and 2–5 are repacked by SIMD into a 6-byte field; the resulting byte order is unclear [?] |

Byte 6 is present (length check ≥7), but it is not used in the parsing [?].

## Function 2 — getConnectedDeviceName

The method argument is an `unsigned char` (device index), goes into the request.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | device index | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] (stored as the first field of the ConnectedDeviceName structure) | — |
| 1 | 1 | name length (N) | — |
| 2 | N | device name (string) | — |

Missing bytes up to `2 + N` are padded with zeros.

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`) — `BtHostConnectionEvent::onBtHostConnection`.
The payload is copied in full; byte 0 is read from it:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] | — |

## Not decoded

- The exact correspondence of the 6 BT-address bytes (func 1) to the original response bytes after the SIMD repack.
- The purpose of byte 0 in the getConnectedDeviceName response and byte 6 in the getConnectedDeviceAddress response.
