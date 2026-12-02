# 0x18A1 LEDState

Class: `devio::Feature18A1LEDState` (synchronous). Source:.

Synchronous calls go through vtable slot `+0x18`. Offsets — from byte 4 of the packet.

`LEDList` is a set of individual flags, one LED per bit (30 LEDs in total, indices 0–29).

## Function 0 — GetLEDList

Request: no parameters.

Response (at least 5 bytes needed). Each bit is a separate LED:

| Offset | Bits | LED (index in LEDList) | Order |
|---|---|---|---|
| 0 | 0–5 | 0–5 | — |
| 1 | — | not read | — |
| 2 | 0–7 | 6–13 | — |
| 3 | 0–7 | 14–21 | — |
| 4 | 0–7 | 22–29 | — |

Byte 1 of the response is skipped; bits 6–7 of byte 0 are unused.

## Function 1 — GetLEDTestMode

Request and response parsing are identical to function 0 (the same bit-to-LED layout).

## Function 2 — SetLEDTestMode

Request (5-byte buffer). The LED bits in bytes 2–4 are set in a loop over 24 LEDs
(`param_1[6 + i]`, i = 0..23):

| Offset | Bits | LED (index in LEDList) | Order |
|---|---|---|---|
| 0 | — | see below [?] | — |
| 1 | — | always 0 | — |
| 2 | 0–7 | 6–13 | — |
| 3 | 0–7 | 14–21 | — |
| 4 | 0–7 | 22–29 | — |

Bit i (i = 0..23) goes into byte `2 + (i >> 3)`, position `i & 7`.
Response: not decoded.

## Notifications

This class has no `onFeatureReport`.

## Not decoded

- Packing of byte 0 of the `SetLEDTestMode` request: formed by bitwise operations with
 the constant `DAT_102973c28` from the fields `param_1[0]`, `param_1[1..4]` and `param_1[5]`
 (`param_1[5] << 5`); the exact bit-to-LED-name correspondence cannot be derived from the code.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature18A1LEDState` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature18A1LEDState>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
