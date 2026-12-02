# 0x8111 LatencyMonitoring

Class: `devio::Feature8111LatencyMonitoring` (synchronous, has `onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
There are no trace strings; field names are partly from the types (`Capabilities`, `LatencyEventInfo`).
No higher-level `logi::devices::*` wrapper requests `IFeature8111` (checked against every
`IIDevice::feature<IFeature…>` instantiation in the agent), so nothing names the individual fields [code].

## Function 0 — GetCapabilities

Request: empty.

Response (requires at least 2 bytes; the `Capabilities` structure):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field A [?] | — |
| 1 | 2 | field B (copied raw, without reordering) [?] | raw / little-endian |

## Function 1 — EnableNotifications

Method arguments: `(bool enable, uint8 param_2, vector<uint32> list)`. When enabling
(`enable == true`) the vector must contain exactly 6 elements (24 bytes). The elements
are sorted in ascending order, and the low byte is taken from each.

Request (8 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | enable (bool) | — |
| 1 | 1 | parameter 2 [?] | — |
| 2 | 6 | list: 1 byte each (low byte of each of the 6 uint, sorted) [?] | — |

The response is not decoded. The purpose of `param_2` and the list elements is unclear from the code [?].

## Notifications — `onFeatureReport(event, data)`

Only event `0` is handled; a payload of at least 16 bytes is required.
8 consecutive 16-bit values are read (each big-endian) into a `LatencyEventInfo` and delivered via
`Report::*(LatencyEventInfo const&)` (bound callback signature) [code].

| Event number | Payload | Event |
|---|---|---|
| 0 | offsets 0,2,4,…,14 — eight 16-bit values | `Report::onLatencyEvent` |

Each value is big-endian. The names of the individual values are not visible in the code [?].
