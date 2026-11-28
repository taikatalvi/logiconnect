# 0x1805 OOBState

Class: `devio::Feature1805OOBState` (synchronous; command via vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — SetOobState

Signature: `SetOobState`. Function number 0 is hard-coded in the slot +0x18 call.

Request: no parameters (empty vector).

Response: not decoded. Only the command's success is checked.

## Notifications

The class has no `onFeatureReport` handler.

## Not decoded

- None (the only method is decoded).
