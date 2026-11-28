# 0x1010 ChargingControl

Class: `devio::Feature1010ChargingControl` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — GetChargingControlMode

Request: no parameters.

Response (minimum 2 bytes required; only byte 0 is read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | chargingControlMode (argument `Byte&`, with no separate name in the code) | — |

## Function 1 — SetChargingControlMode

Request (1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | chargingControlMode (argument `Byte`) | — |

The response is not parsed (only the request success flag is returned).

## Notifications

This class has neither `onFeatureReport` nor `onUnexpectedResponse` — there are no notifications.
