# 0x1300 LEDControl

Class: `devio::Feature1300LEDControl` (synchronous; `SetLEDState` also has an asynchronous variant).

Synchronous methods send the command through vtable slot `+0x18` (`this,<func>,&params,&resp,0`).
The asynchronous `SetLEDState_Async` — through slot `+0x38`.
Offsets are counted from byte 4 of the packet (the first parameter byte).

## Function 0 — GetLEDCount

Request: no parameters.

Response (minimum 1 byte required):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | count — number of LEDs | — |

## Function 1 — GetLEDInfo

Request:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | ledIndex | — |

Response (minimum 6 bytes required):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | type | — |
| 1 | 1 | [?] | — |
| 2 | 1 | [?] | — |
| 3 | 2 | capabilities | big-endian |
| 5 | 1 | nvCapabilities | — |

Trace string: `LED[%d]: type=%s physicalLEDs=%d capabilities=( %s) nvCapabilities=%s`.
The `physicalLEDs` field is either byte 1 or byte 2, not unambiguously visible from the code [?].

## Function 2 — HasSWControl

Request: no parameters.

Response (minimum 1 byte required):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | swControl (bool, byte != 0) | — |

## Function 3 — SetSWControl

Request:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | swControl (bool) | — |

Response: not parsed (only the command success is checked).

## Function 4 — GetLEDState / GetLEDStateAdditionalInfo

Both methods send function 4 and differ in how the response is parsed.

Request:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | ledIndex | — |

`GetLEDState` — response (minimum 2 bytes required):

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | 1 | state (LEDCapability) | — |

`GetLEDStateAdditionalInfo` — response (if fewer than 4 bytes arrive, it is padded with zeros to 6):

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | 1 | state (LEDCapability) | — |
| 3 | 1 | param3 [?] | — |
| 4 | 1 | presence flag for param5 (== 1) | — |
| 5 | 1 | param5 (read only if byte 4 == 1) | — |

## Function 5 — SetLEDState / SetLEDState_Async

Request (9-byte buffer; identical for the synchronous and asynchronous variants):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | ledIndex | — |
| 1 | 2 | LEDCapability (mode) | big-endian |
| 3 | 2 | param1 [?] | big-endian |
| 5 | 2 | param2 [?] | big-endian |
| 7 | 2 | param3 [?] | big-endian |

Signature: `SetLEDState(int index, LEDCapability, int, int, int, bool force)`. The `force` flag in
the synchronous method selects the path: `false` — slot `+0x18`, `true` — slot `+0x38` (asynchronously).
The response is not parsed.

The asynchronous `SetLEDState_Async(int, LEDCapability, int, int, int)` builds the same 9-byte
request and sends function 5 through slot `+0x38`. The lambda (`@ 10032495c`) only resolves `promise<void>`;
it does not read the response payload.

## Function 6 — GetNvConfig

Request:

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | ledIndex | — |

Response (minimum 2 bytes required):

| Offset | Size | Field | Order |
|---|---|---|---|
| 1 | 1 | nvConfig | — |

## Function 7 — SetNvConfig

Request (2-byte buffer):

| Offset | Size | Field | Order |
|---|---|---|---|
| 0 | 1 | ledIndex | — |
| 1 | 1 | nvConfig | — |

Response: not parsed.

## Notifications

There is no `onFeatureReport` in this class.
