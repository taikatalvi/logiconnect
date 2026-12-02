# 0x8135 PedalStatus

Class: `devio::Feature8135PedalStatus` (synchronous, call via vtable `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getPedalStatus

Synchronous call `+0x18`, func 0. No parameters (the request vector is empty).

Returns `std::vector<IIFeature8135PedalStatus::PortInfo>` to the calling code.

Response — a list of variable-length records:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `count` — number of records | — |
| 1 + 2·i | 1 | record i, byte 0 (first field of `PortInfo`; no name in the code) | — |
| 2 + 2·i | 1 | record i, byte 1 (second field of `PortInfo`; no name in the code) | — |

Each `PortInfo` record is 2 bytes; both bytes are copied as separate fields without a byte swap.
Minimum length check: the response buffer must be at least `count·2 + 1` bytes.
There are no trace strings with field names for 0x8135 in the agent's code (string table checked; only the class/RTTI names exist), and no higher-level code consumes `PortInfo` [code]. The field names remain unknown.

## Notifications

The class has neither `onFeatureReport` nor `onUnexpectedResponse` — notifications are not handled.
