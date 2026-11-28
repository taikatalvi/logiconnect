# 0x1D4B WirelessStatus

Class: `devio::Feature1D4BWirelessStatus` (synchronous).

Offsets are counted from byte 4 of the packet (right after the header).

The class has only a notification handler — there are no request/response functions (the
function-number table for 0x1D4B is also absent in `notes/02-feature-functions.md`).

## Notifications — onFeatureReport

The method receives the event number as a ready argument (`onFeatureReport(int, const vector<Byte>&)`,
trace `Feature1D4BWirelessStatus::onFeatureReport`); the event number is not checked in the code
(it is parsed for any number). At least 3 bytes of payload are required.

| Data | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag (bool: `== 1`) → `Report+0x18` | — |
| 1 | 1 | flag (bool: `== 1`) → `Report+0x19` | — |
| 2 | 1 | flag (bool: `== 1`) → `Report+0x1a` | — |

Each byte is cast to bool by the comparison `== 1`. The names of the three fields are absent in the code [?].
The assembled `Report` is dispatched through `Producer<IIFeature1D4BWirelessStatus::Report>`.

## Not decoded

- The names and meaning of the three boolean fields (there are no trace strings with names).
