# 0x8350 MicrophoneBlendAdjust

Class: `devio::Feature8350MicrophoneBlendAdjust` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.
There are no traces (`xTrace2a`) in the class, so the response field names cannot be inferred from the code and are marked [?]. All values are read as unsigned bytes unless stated otherwise.

## Function 0 — getNumberOfSignals

Request: no parameters. Response (at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | numberOfSignals | — |

## Function 1 — getBlendLevel

Signature `getBlendLevel(int, int, int*, int*, bool*, int*)`. Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 [?] | — |
| 1 | 1 | param_2 [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_3 (level?) [?] | — |
| 1 | 1 | out param_4 [?] | — |
| 2 | 1 | out param_5 (bool, `!=0`) [?] | — |
| 3 | 1 | out param_6 [?] | — |

## Function 2 — setBlendLevel

Signature `setBlendLevel(int, int, int, int*, int*, bool*, int*)`. Request (`operator_new(3)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 [?] | — |
| 1 | 1 | param_2 [?] | — |
| 2 | 1 | param_3 (level?) [?] | — |

Response (the parsing order is non-standard — the bool is taken from byte 3):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_4 [?] | — |
| 1 | 1 | out param_5 [?] | — |
| 2 | 1 | out param_7 [?] | — |
| 3 | 1 | out param_6 (bool, `!=0`) [?] | — |

## Function 3 — getModeChangeBtnCount

Request: no parameters. Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | modeChangeBtnCount | — |

## Function 4 — getModeCount

Signature `getModeCount(int, int*, int*)`. Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_2 [?] | — |
| 1 | 1 | out param_3 [?] | — |

## Function 5 — getMode

Signature `getMode(int, int*, Mode*)`. Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 [?] | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param_2 [?] | — |
| 1 | 1 | out Mode | — |

## Function 6 — setMode

Signature `setMode(int, Mode, int*, Mode*)`. The code analysis lost the first argument; two request bytes arrive in the code. Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param (signalId?) [?] | — |
| 1 | 1 | Mode | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | out param [?] | — |
| 1 | 1 | out Mode | — |

### Mode values (`getModeFromInt`)

| Value | Name |
|---|---|
| 0 | Microphone Gain |
| 1 | Headphone Volume |
| 2 | Sidetone Blend |
| other | `MODE_...` (default) |

## Notifications (onFeatureReport)

At least 1 byte of payload is required (otherwise an error). Two events:

- **Event 1**: byte 0 and byte 1 are read → two fields (uint, ushort) in `Report`. Names [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | [?] | — |
| 1 | 1 | [?] | — |

- **Event 0**: byte 0, byte 1, byte 2 are read → three fields in `Report`. Names [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | [?] | — |
| 1 | 1 | [?] | — |
| 2 | 1 | [?] | — |
