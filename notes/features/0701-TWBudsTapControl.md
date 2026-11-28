# 0x0701 TWBudsTapControl

Class: `devio::Feature0701TWBudsTapControl` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
Argument types are taken from the signatures: `TapType`, `TapState`, `Bud`, `Action`, `SensitivityLevel`
(single-byte enumerations; the numeric values are not visible in the code `[?]`).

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
Before sending there is a check `(Action < 8) || (feature version > 1)`; otherwise it goes down another branch
(does not send this request) `[?]`.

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
`TapDetected::onTap`. 2 bytes of payload are read:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field [?] (likely Bud) | — |
| 1 | 1 | field [?] (likely TapType/Action) | — |

The split of the 2 bytes into fields is not unambiguously visible from the code `[?]`.
