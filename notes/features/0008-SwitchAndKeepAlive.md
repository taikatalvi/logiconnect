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
The units of measurement are not visible from the code [?].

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

The name of the method called on the subscriber is in the string `IFeature0008SwitchAndKeepAlive::…`
(57 characters), which the code showed only as a reference to a symbol, the full text is not
visible [?].

## Not decoded

- The meaning of event 0 (the callback name is not visible) and the timeout units.
