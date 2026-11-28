# 0x8020 Mkeys

Class: `devio::Feature8020Mkeys` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Function 0 — GetCount

Request: empty. `cached = 1`.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of M-keys | — |

Trace: `GetCount(count = %d)`.

## Function 1 — SetMkeyLED

Request (`cached = 0`), 1 byte — bit mask of enabled M-key LEDs:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | LED mask | — |

The `Mkey` parameter (0..3) is converted to a mask: `byte = (0x04020100 >> (mkey*8)) & 0xFF`,
that is, mkey 1 → 0x01, mkey 2 → 0x02, mkey 3 → 0x04 (mkey 0 → 0x00). The method executes
only when `mkey < 4`. Only the bit for the given key is set.
The response is not decoded.

## Notifications

`onFeatureReport(int, vector)` — only the event with number `param_1 == 0`
and a non-empty payload is handled. Byte 0 of the payload is passed to the `IFeature8020Mkeys::Report`
object (`onButtonReport` callback); this is the mask of pressed M-keys.
