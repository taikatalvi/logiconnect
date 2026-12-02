# 0x0020 ConfigChange

Class: `devio::Feature0020ConfigChange` (there are both asynchronous and synchronous variants of the methods).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — GetCookie / GetConfigurationCookie

`GetCookie` — asynchronous (slot +0x38, parsing in a lambda), `GetConfigurationCookie` — synchronous
(slot +0x18). The format is the same.

Request: no parameters.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cookie | big-endian |

Difference in the length check:

- `GetCookie` (lambda): if the response is shorter than 2 bytes, it is padded with zeros to 2 bytes.
 Trace: `GetCookie -> cookie=0x%04x`.
- `GetConfigurationCookie`: if the response is shorter than 2 bytes — error code 2 and returns false.

## Function 1 — SetComplete / SetConfigurationComplete

`SetComplete` — asynchronous (slot +0x38), `SetConfigurationComplete` — synchronous (slot +0x18).

Request (2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cookie (trace: `SetComplete(cookie=0x%04x`) | big-endian |

Response: not parsed. The `SetComplete` lambda takes the response vector and immediately frees it,
without reading a single byte; the synchronous variant returns only command success.

## Notifications

There is no `onFeatureReport` in the class. There is `onUnexpectedResponse(func, swid, data)`
(trace: `onUnexpectedResponse(func=%d, swid=0x%x)`) — a handler for a response that this
instance did not expect. When it is called [asm]: `devio::Device::onReadHandler` (@ 0x1000d3538 ff.)
logs "Report is a feature response from other SW using swid 0x%x" when a feature response carries a
software ID different from the agent's own, looks up the feature at that index and calls
`devio::Feature::processUnexpectedResponse(func = byte 3 >> 4, swid, data from byte 4)`, which
reaches this handler. So it reports a command that **another host application** sent to the
device:

- reacts only to `func == 1` (the response to SetComplete);
- generates the event `IIFeature0020ConfigChange::ConfigReport` with two fields: `swid`
 (32 bits, the second argument) and a 16-bit value from the data:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | cookie — the subscriber callback is `Feature0020ConfigChange::ConfigReport::onCookieSet` (string table) | big-endian |

The data length is not checked before reading these two bytes.

`onShutdown` only writes an empty string to the trace.

## Not decoded

- Nothing open (the 16-bit field is the cookie: callback `ConfigReport::onCookieSet`).
