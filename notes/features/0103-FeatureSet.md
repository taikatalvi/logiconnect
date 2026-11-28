# 0x0103 FeatureSet

Class: `devio::Feature0103FeatureSet` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
Field names are taken from `xTrace` strings.

## Function 0 — GetCount

Response string: `GetCount count = %u`.

Request: empty.

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count | — |

## Function 1 — GetFeatureId

Request string: `GetFeatureId(index = %d)`; response string:
`index = %d, id = 0x%04x, hidden = %d, version = %d, maxMemory = %u`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index | — |
| 1 | 2 | id | big-endian (`resp[1]<<8 \| resp[2]`) |
| 3 | 1 | flags: bit 6 — hidden | — |
| 4 | 1 | version | — |
| 5 | 4 | maxMemory | big-endian (full byte swap) |

## Function 2 — GetAllFeatureIds

Response string (header): `count = %u, record_size = %u`; response string (record):
`index = %d, id = 0x%04x, hidden = %d, version = %d, maxMemory = %u`.

Request: empty.

Response — header:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of records | — |
| 1 | 1 | record_size — size of one record, in bytes | — |

Then an array of `count` records, each `record_size` long, starting at offset 2.
Offsets within a record (fields identical to GetFeatureId):

| Offset within record | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | index | — |
| 1 | 2 | id | big-endian |
| 3 | 1 | flags: bit 6 — hidden | — |
| 4 | 1 | version | — |
| 5 | 4 | maxMemory | big-endian (full byte swap) |

The stride to the next record is `record_size` (not a fixed 9 bytes).

## Notifications

There is no `onFeatureReport` in this class.
