# 0x1890 RfTest

Class: `devio::Feature1890RfTest` (synchronous; commands via vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
Below only the on-the-wire byte layout is described. Field names are taken from the strings
of the checks (`xTrace2a`): the device rejects a channel outside the range 0 < channel < 78
(`param ≤ 0x4e`/`< 0x4f`) and the power value `0x10`. Unnamed fields are marked `[?]`.
All methods call `Feature::set_configured` before sending.

Note: in two methods (functions 0 and 5) the code mistook the first passed
parameter for `this`, so the signature has one extra `unsigned int`; the layout below
is given per the actual writes into the buffer.

## Function 0 — RFSendPeriodicMsg

Buffer 13 bytes. Returns a value via `unsigned int& out`.

Request (13 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | p_addr [?] | big-endian |
| 4 | 1 | [?] | — |
| 5 | 1 | channel (0 < channel < 78) | — |
| 6 | 1 | power (the value 0x10 is forbidden) | — |
| 7 | 1 | [?] | — |
| 8 | 1 | [?] | — |
| 9 | 2 | [?] | big-endian |
| 11 | 1 | [?] | — |
| 12 | 1 | [?] (value from the stack) | — |

Response (at least 2 bytes needed, otherwise error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | counter/result → `out` [?] | big-endian |

## Function 1 — RFTxCW

Buffer 6 bytes.

Request (6 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | channel (0 < channel < 78) | — |
| 1 | 1 | power (the value 0x10 is forbidden) | — |
| 2 | 2 | [?] | big-endian |
| 4 | 1 | [?] | — |
| 5 | 1 | [?] | — |

Response: not decoded.

## Function 2 — RFRxContinuous

Buffer 6 bytes, layout identical to function 1 (channel, power, 2-byte BE field, two bytes).

Response: not decoded.

## Function 3 — SetRfTxCWSweep

Buffer 8 bytes.

Request (8 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | channelMin (0 < channelMin < 78) | — |
| 1 | 1 | channelMax (0 < channelMax < 78) | — |
| 2 | 1 | power (the value 0x10 is forbidden) | — |
| 3 | 1 | [?] | — |
| 4 | 1 | [?] | — |
| 5 | 1 | [?] | — |
| 6 | 2 | [?] | big-endian |

Response: not decoded.

## Function 4 — SetRfRxContinuousSweep

Buffer 8 bytes, layout identical to function 3
(channelMin, channelMax, power, three bytes [?], 2-byte BE field).

Response: not decoded.

## Function 5 — RFSendPeriodicMsgNoAck

Buffer 13 bytes, layout identical to function 0:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | p_addr [?] | big-endian |
| 4 | 1 | [?] | — |
| 5 | 1 | channel (0 < channel < 78) | — |
| 6 | 1 | power (the value 0x10 is forbidden) | — |
| 7 | 1 | [?] | — |
| 8 | 1 | [?] | — |
| 9 | 2 | [?] | big-endian |
| 11 | 1 | [?] | — |
| 12 | 1 | [?] (value from the stack) | — |

Response: not decoded (unlike function 0).

## Function 6 — RFReceivePeriodicMsg

Buffer 11 bytes.

Request (11 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | p_addr [?] | big-endian |
| 4 | 1 | [?] | — |
| 5 | 1 | channel (0 < channel < 78) | — |
| 6 | 1 | power (the value 0x10 is forbidden) | — |
| 7 | 1 | [?] | — |
| 8 | 2 | [?] | big-endian |
| 10 | 1 | [?] | — |

Response: not decoded.

## Function 7 — RFSendPeriodicFullyDutyMsg

Buffer 6 bytes, layout identical to functions 1/2
(channel, power, 2-byte BE field, two bytes [?]).

Response: not decoded.

## Notifications

The class has no `onFeatureReport` handler.

## Not decoded

- Names and meaning of the unnamed bytes in all functions (the trace names only
 channel/channelMin/channelMax and power, via the range-check texts).
