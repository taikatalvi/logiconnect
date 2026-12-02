# 0x0701 TWBudsTapControl

Class: `devio::Feature0701TWBudsTapControl` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
Argument types are taken from the signatures: `TapType`, `TapState`, `Bud`, `Action`, `SensitivityLevel`
(single-byte enumerations). The agent has no consumer of this feature and no name tables for these enums,
so their numeric values are not visible in the code `[?]`; the only constraint found is on `Action` (see function 2).

## Function 0 — setTapState

Signature: `setTapState(TapType, TapState)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | TapType | — |
| 1 | 1 | TapState | — |

Response: not parsed (`void` promise).

## Function 1 — getTapState

Signature: `getTapState(TapType)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | TapType | — |

Response (byte 0 is read without a length check):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | TapState | — |

## Function 2 — setTapUserAction

Signature: `setTapUserAction(Bud, TapType, Action)`.
Before sending there is a check `(Action < 8) || (feature version > 1)` (the version is `Feature+0x7c`, the
field returned by `Feature::version()`) [asm]. Otherwise nothing is sent and the call returns an exceptional
future with `DevioExceptionCentppInvalidParam` (code 99, message "Action not supported by this feature
version") [code] (@ 0x10051adc0). So Action values ≥ 8 require feature version ≥ 2.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Bud | — |
| 1 | 1 | TapType | — |
| 2 | 1 | Action | — |

Response: not parsed (`void` promise).

## Function 3 — getTapUserAction

Signature: `getTapUserAction(Bud, TapType)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Bud | — |
| 1 | 1 | TapType | — |

Response (byte 0 is read without a length check):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | Action | — |

## Function 4 — setTapSensitivity

Signature: `setTapSensitivity(SensitivityLevel)`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | SensitivityLevel | — |

Response: not parsed (`void` promise).

## Function 5 — getTapSensitivity

Request: empty.

Response (byte 0 is read without a length check):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | SensitivityLevel | — |

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`, ≥2 bytes required) —
`TapDetected::onTap` (onFeatureReport @ 0x10051d87c). The first 2 bytes are loaded as one 16-bit word (raw
`ldrh`) and the listener callback (@ 0x1005267a8) passes it as the **single** argument of `onTap` [asm]; the
agent never splits it.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | low byte of the `onTap` argument — meaning not established [?] | — |
| 1 | 1 | high byte of the `onTap` argument — meaning not established [?] | — |

Why still open: the split is done only by the listener, and the agent contains no listener for this feature.
