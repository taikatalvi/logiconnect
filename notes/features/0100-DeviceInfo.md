# 0x0100 DeviceInfo

Class: `devio::Feature0100DeviceInfo` (asynchronous, calls via vtable slot `+0x38`).

Parameter and response offsets are counted from the first byte of the parameters (byte 4 of the packet).
There are no `xTrace` strings in this class, so the response field names are not recoverable from the code —
the fields are described by offset, the purpose is marked `[?]`.
No code in the agent outside this class calls its methods or reads the response structures
`GetHardwareInfoResponse`, `GetFirmwareVersionResponse`, `GetSerialNumberResponse`,
`GetUpTimeResponse` (checked by symbol search); the only strings are generic
(`decoding Feature0100DeviceInfo::getHardwareInfo`, etc.). So the `[?]` fields below cannot be
named from this binary.

## Function 0 — getHardwareInfo

Request: empty.

Response (at least 9 bytes required, missing ones are padded with zeros):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] | — |
| 1 | 1 | field [?] | — |
| 2 | 2 | field [?] | big-endian (`resp[2]<<8 \| resp[3]`) |
| 7 | 1 | flags: bit 0, bit 1 — two separate attributes [?] | — |
| 8 | 1 | field [?] | — |

## Function 1 — getFirmwareVersion

Request: empty if the feature version ≤ 5. If the feature version ≥ 6 — one byte:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | entity/firmware index (argument `unsigned char`) [?] | — |

Response (at least 5 bytes with version ≥ 3; otherwise 4/5 with zero padding):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] | — |
| 1 | 1 | field [?] | — |
| 2 | 2 | field [?] | big-endian (full expansion) |
| 4 | 1 | length of the string that follows | — |
| 5 | N | string (N = byte at offset 4) [?] | — |
| 5+N | 1 | only with feature version ≥ 6: bits 6–7 (field [?]), bit 5 (field [?]), bits 0–4 (field [?]) | — |

## Function 2 — getSerialNumber

Request: empty.

Response (at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | serial number length | — |
| 1 | N | serial number, ASCII (N = byte at offset 0) | — |

If a non-ASCII character is present, `DevioExceptionUnexpectedResponse` is thrown
("Serial number contains non-ASCII characters").

## Function 3 — getUpTime

Request: empty.

Response (at least 4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 4 | uptime [?] | big-endian (`resp[0]<<24 \| resp[1]<<16 \| resp[2]<<8 \| resp[3]`) |

## Function 4 — factoryReset

Request: the bytes of the string passed by the caller (`factoryReset(std::string)`) — apparently
a confirmation phrase/key [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | N | the argument string | — |

Response: absent (the lambda calls `promise<void>::set_value`).

## Notifications

There is no `onFeatureReport` in the class.
