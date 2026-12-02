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
| 0 | 1 | ledIndex (echo; printed as `LED[%d]`, and the agent uses it as the `ledIndex` of SetLEDState) [asm] | — |
| 1 | 1 | type (LEDType): 1=Battery, 2=DPI, 3=Profile, 4=Logo, 5=Cosmetic [asm] | — |
| 2 | 1 | physicalLEDs [asm] | — |
| 3 | 2 | capabilities (bit mask, see below) | big-endian |
| 5 | 1 | nvCapabilities: 1=AlwaysOff, 2=AlwaysOn, 3=None, 4=OnThenOff [asm] | — |

Trace string: `LED[%d]: type=%s physicalLEDs=%d capabilities=( %s) nvCapabilities=%s`.
The trace arguments are, in order: `LEDInfo+0` (byte 0), the name table indexed by byte 1 − 1,
`LEDInfo+8` (byte 2), `LEDCapabilityToString(bytes 3–4)`, the name table indexed by byte 5 − 1 [asm].
So `physicalLEDs` is byte 2, and `type` is byte 1 (not byte 0).

LEDCapability / LED state bits (from `LEDCapabilityToString` @ 100321dc4 and `LEDStateToString`
@ 10032385c) [asm]: 0x01=Off, 0x02=On, 0x04=Blink, 0x08=Traveling, 0x10=RampUp, 0x20=RampDown,
0x40=HeartBeat, 0x80=Breathing. The capability word is a mask of these bits; a state is one bit.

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
| 3 | 2 | param1 [?] (the agent sends 0) | big-endian |
| 5 | 2 | param2 [?] (the agent sends 0) | big-endian |
| 7 | 2 | param3 [?] (the agent sends 0) | big-endian |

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

## Agent usage (2026-12)

`logi::devices::feature_1300_led_control` [asm]:
- constructor @ 1009b9058: GetLEDCount, then GetLEDInfo for each LED; the first LED whose `type`
  (byte 1) is 2 (DPI) is remembered — its byte 0 is stored as the DPI LED index.
- `set_dpi_led_state(bool on)` @ 1009b9800: `SetLEDState(dpiIndex, on ? 0x02 (On) : 0x01 (Off), 0, 0, 0, false)`;
  skipped when no DPI LED was found.
- `set_sw_control(bool)` @ 1009b9568 → SetSWControl (function 3).
The UI-side trigger of `set_dpi_led_state` was not traced [?] (string `dpi_lighting_off` exists).
