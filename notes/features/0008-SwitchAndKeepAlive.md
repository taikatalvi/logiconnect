# 0x0008 SwitchAndKeepAlive

Class: `devio::Feature0008SwitchAndKeepAlive` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Function 0 — getTimeoutRange

Request: no parameters.

Response (at least 4 bytes required):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | timeoutMin, big-endian |
| 2 | 2 | timeoutMax, big-endian |

Trace string: `getTimeoutRange(*timeoutMin = %d, *timeoutMax = %d)`.
Units: milliseconds [asm]. The consumer `logi::devices::feature_0008_switch_and_keep_alive`
stores the two values at `+0x18a`/`+0x18c` in `start()` (@ 0x1009a3898, call with
`x1 = this+0x18a, x2 = this+0x18c`). `on_set_keep_alive_handler` (@ 0x1009a4108) takes the
protobuf field `logi.protocol.devices.KeepAlive.keep_alive_time_out_in_ms` (uint32), rejects it
with "The keep alive timeout is not valid" if it is `< timeoutMin` or `> timeoutMax`, and passes
it unchanged (as `unsigned short`) to `_send_keep_alive` → function 1. So timeoutMin/Max,
requestedTimeout and finalTimeout share the unit of `keep_alive_time_out_in_ms`.

## Function 1 — keepAlive

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | requestedTimeout, big-endian |

Response (at least 2 bytes required):

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | finalTimeout, big-endian |

Trace string: `keepAlive(*requestedTimeout = %d, *finalTimeout = %d)`.

## Function 2 — terminate

Request: no parameters. The response is not parsed.

## Notifications — onFeatureReport

The method receives the event number as a ready argument (`onFeatureReport(int event_id, const
vector<Byte>&)`, trace `onFeatureReport(event_id=%d)`).

| Event | Data | Action |
|---|---|---|
| 0 | not read | an event without parameters is dispatched to the `Producer<IIFeature0008SwitchAndKeepAlive::Event>` subscribers |
| others | — | ignored |

The method called on the subscriber is `IFeature0008SwitchAndKeepAlive::Event::onKeepAliveTimeout`
(full string found in the binary's string table) — event 0 means the keep-alive timeout expired.

## Not decoded

- Nothing open (event 0 = keep-alive timeout; units = ms).
