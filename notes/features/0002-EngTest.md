# 0x0002 EngTest

Class: `devio::Feature0002EngTest` (asynchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — sendTestCommand

Signature: `sendTestCommand(IIFeature0002EngTest::Command command, vector<Byte> data)`.
Function number 0 is visible in the call of slot `+0x38`.

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | command, big-endian |
| 2 | 1 | length of data (low byte of the vector size) |
| 3 | length of data | data — bytes as is |

The field names are from the names/types of the method arguments; there is no trace string in the method.
The values of the `Command` enumeration do not appear in this code.

Response: not parsed. The lambda takes the response vector, frees it, and completes
the `promise<void>`.

## Notifications

There is no `onFeatureReport` in the class.

## Not decoded

- None (the only method is decoded). The `Command` values and the format of `data` cannot be
 determined from this class.
