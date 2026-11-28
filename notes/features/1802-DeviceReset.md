# 0x1802 DeviceReset

Class: `devio::Feature1802DeviceReset` (synchronous; command through vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

## Function 0 — forceDeviceReset

Signature: `forceDeviceReset`. Function number 0 is hard-coded in the slot +0x18 call.

Request: no parameters (empty vector).

Response: not parsed. Only the command success is checked; on failure the trace
string `Feature1802DeviceReset::forceDeviceReset failed` is written.

## Notifications

There is no `onFeatureReport` handler in the class.

## Not decoded

- None (the sole method is fully decoded).
