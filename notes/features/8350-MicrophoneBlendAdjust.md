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

Signature `setMode(int, Mode, int*, Mode*)` (@ 0x1004b29bc). Machine code: byte 0 = low byte of the `int`
argument, byte 1 = low byte of `Mode`; function 6 [asm]. Request (`operator_new(2)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `int` argument (same role as the `int` argument of `getMode`; unnamed in the binary) [asm] | — |
| 1 | 1 | Mode [asm] | — |

Response (at least 1 byte, else error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | → `int*` output [asm] | — |
| 1 | 1 | → `Mode*` output (stored as 16-bit) [asm] | — |

### Mode values (`getModeFromInt`)

| Value | Name |
|---|---|
| 0 | Microphone Gain |
| 1 | Headphone Volume |
| 2 | Sidetone Blend |
| other | `MODE_...` (default) |

## Notifications (onFeatureReport)

At least 1 byte of payload is required (otherwise an error). Two events:

Mapping confirmed in machine code (onFeatureReport @ 0x1004b2b04) [asm]:

- **Event 1** → `Report::onMicModeChanged(int, Mode)`: byte 0 → the `int`, byte 1 → `Mode`. Same shape as
  the `getMode`/`setMode` response (int, Mode).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `int` argument (the same index-like value as in `getMode`; name not in the binary) | — |
| 1 | 1 | Mode (values as in the table above) | — |

- **Event 0** → `Report::onMicBlendLevelChanged(int, int, int)`: bytes 0, 1, 2 → arguments 1, 2, 3.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (unnamed) [?] | — |
| 1 | 1 | argument 2 (unnamed) [?] | — |
| 2 | 1 | argument 3 (unnamed; probably the blend level, from the method name) [?] | — |

Other event numbers are ignored. The agent has no listener for this feature, so argument meanings beyond
the method names cannot be established.
