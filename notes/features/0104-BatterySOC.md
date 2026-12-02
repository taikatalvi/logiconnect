# 0x0104 BatterySOC

Class: `devio::Feature0104BatterySOC` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
There are no `xTrace` strings in this class — field names are by offset, purpose `[?]`.
The response types are `IIFeature0104BatterySOC::BatteryStatus` (functions 0 and the event) and
`IIFeature0104BatterySOC::VoltageInfo` (function 1); the event callback is
`Feature0104BatterySOC::Event::onBatteryStatusChange` (string table). No code in the agent outside
this class uses the feature (checked by symbol search), so the fields cannot be named from this
binary.

## Function 0 — getBatteryStatus

Request: empty.

Response (minimum 3 bytes, missing bytes are padded with zeros):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] (likely charge level) | — |
| 1 | 1 | field [?] | — |
| 2 | 1 | field [?] | — |

## Function 1 — getVoltageInfo

Request: empty.

Response (minimum 8 bytes, missing bytes are padded with zeros):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | field [?] (likely voltage) | big-endian (`resp[0]<<8 \| resp[1]`) |
| 2 | 1 | field [?] | — |
| 3 | 1 | field [?] | — |
| 4 | 2 | field [?] | big-endian (`resp[4]<<8 \| resp[5]`) |
| 6 | 1 | field [?] | — |
| 7 | 1 | field [?] | — |

(The result is packed into two 64-bit slots of the response structure; the order of fields within
the structure is indirect, but it is exactly these bytes that are read.)

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`) — battery state change.
Payload (padded to 3 bytes), fields match `getBatteryStatus`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] | — |
| 1 | 1 | field [?] | — |
| 2 | 1 | field [?] | — |
