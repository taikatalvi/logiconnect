# 0x8123 ForceFeedback

Class: `devio::Feature8123ForceFeedback` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

Floating-point values are encoded as integers with a fixed scale (×65535, ×32767
or ×255) with saturation; the tables give the source argument type and the byte order of the result.

## Function 0 — getInfo

Request: no parameters.

Response (requires at least 1 byte; 2 are read):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | field (argument `unsigned int*` param_1) | — |
| 1 | 1 | field (argument `unsigned int*` param_2) | — |

## Function 1 — resetAll

Request: no parameters. The response is not read (only success is checked).

## Function 2 — downloadEffect

Direct method for sending the effect descriptor. The request is a vector `std::vector<Byte>`, which
is passed as is (it is assembled by the `downloadEffect*` helpers, see below).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | N | effect descriptor (contents of vector param_2) | see helpers |

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | effectId — identifier assigned by the device (argument `unsigned int*`) | — |

## Function 3 — setEffectState

Request (2 bytes; arguments `unsigned int param_2`, `EffectState param_3`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | effectId (param_2) | — |
| 1 | 1 | state (`EffectState` param_3) | — |

The response is not read.

## Function 4 — destroyEffect

Request (1 byte; argument `unsigned int param_1`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | effectId | — |

The response is not read.

## Function 5 — getAperture

Request: no parameters.

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | aperture (argument `unsigned int*`) | big-endian |

## Function 6 — setAperture

Request (2 bytes; argument `unsigned int`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | aperture | big-endian |

The response is not read.

## Function 7 — getGlobalGains

Request: no parameters.

Response (requires at least 4 bytes; each 16-bit value is divided by 65535.0 → float):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | gain1 (argument `float*` param_1) | big-endian |
| 2 | 2 | gain2 (argument `float*` param_2) | big-endian |

## Function 8 — setGlobalGains

Request (4 bytes; arguments `float param_1`, `float param_2`; each value = float×65535,
saturation [0, 0xffff]):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | gain1 | big-endian |
| 2 | 2 | gain2 | big-endian |

The response is not read.

## Common effect header — packEffectHeader @ 10048aefc

Assembles the first 6 bytes of the effect descriptor (arguments: vector, `unsigned int` effectId,
`EffectType`, `ForceAxis`, `bool`, `unsigned int` param_6, `unsigned int` param_7, `unsigned int`
param_8). The same header is embedded in every `downloadEffect*` helper:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | effectId | — |
| 1 | 1 | `EffectType` (bits 0–3) \| `ForceAxis` (bits 4–6) \| bit 7 = 0x80 if param_6 ≠ 0 | — |
| 2 | 2 | first `unsigned int` argument (`w5` in the helpers) — name not in the code [?] | big-endian |
| 4 | 2 | second `unsigned int` argument (`w6` in the helpers) — name not in the code [?] | big-endian |

The names `EffectType`, `ForceAxis` are taken from the code signatures; the meaning of the 16-bit fields (duration /
delay) is not confirmed by the code. Both are written as the low 16 bits of a 32-bit argument (`lsr #8` / `strb`) [asm].

## Function 2, helper — downloadEffectCondition @ 10048b400

Assembles a descriptor of length 0x12 (18 bytes) and calls downloadEffect (function 2). All numeric
fields are `float×32767` with saturation, big-endian. There are no field names in the code (arguments `param_N`). Argument binding [asm]: the six `float` arguments `s0..s5` map in order to offsets 6, 8, 10, 12, 14, 16; offsets 6 and 16 saturate to `[0, 0xffff]` (unsigned), 8–14 to `[-0x8000, 0x7fff]` (signed).

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | effectId | — |
| 1 | 1 | type/axis/flag (as in the header) | — |
| 2 | 2 | param_12 (header) | big-endian |
| 4 | 2 | param_13 (header) | big-endian |
| 6 | 2 | param_1_00 ×32767, saturation [0, 0xffff] (unsigned) | big-endian |
| 8 | 2 | param_2 ×32767, saturation [-0x8000, 0x7fff] (signed) | big-endian |
| 10 | 2 | param_3 ×32767 (signed) | big-endian |
| 12 | 2 | param_4 ×32767 (signed) | big-endian |
| 14 | 2 | param_5 ×32767 (signed) | big-endian |
| 16 | 2 | param_6 ×32767, saturation [0, 0xffff] (unsigned) | big-endian |

## Notification — ForceNotification @ onFeatureReport 10048a1ec

`devio::Feature8123ForceFeedback::onFeatureReport` decodes the incoming report and emits
`IIFeature8123ForceFeedback::ForceNotification` via `Producer<…>::produce(this+0xb0)`.
(`size=1092` in the header is the machine-code length of the function, not the packet size; this was
previously confused.)

The payload layout is simple:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | N — number of entries | — |
| 1 | N | N one-byte values (see below) | — |

The data is handed to the notification consumer as a vector of N 32-bit values: each byte
`payload[1+i]` is zero-extended to `uint32` (`out[i] = (uint32)payload[1+i]`), the order is
preserved.

**Why this previously looked like a "NEON reordering".** The copy-with-extension was unrolled and
vectorized by the compiler: full-block branches (`N & 0xc0` — blocks of 0x40 bytes for `N` up to 0xC0),
then chunks of 8 bytes via `a64_TBL` (`AArch64 TBL`), then a scalar "tail". This produced
dozens of `CONCAT`/`uint6` expressions and the appearance of "shuffling", but there is no semantics there. Evidence:

- The scalar tail `LAB_10048a494` does exactly `*(uint*)(out + i*4) = (uint)payload[i+1]` —
 a direct byte-to-`uint32` extension in order.
- The checks `bVar3 < 8`, `bVar3 < 0x40`, `N & 0xc0`, `N & 0xf8` are the selection of block boundaries
 for the unrolling (how much to process vectorially, how much scalar), not selectors/protocol fields.
 Previously byte 0 was mistakenly described as a "counter/selector with checks" — it is simply the length N.
- The `TBL` index vectors (`__DATA`, read directly from the binary):
 `10299f380 = 00 ff ff ff 01 ff ff ff 02 ff ff ff 03 ff ff ff` and
 `10299f390 = 04 ff ff ff 05 ff ff ff 06 ff ff ff 07 ff ff ff` — a classic
 byte→`uint32` zero-extend (the `0xff` lines write zero), without any reordering.

Conclusion: N in byte 0, then N one-byte values; the packet is neither packed nor shuffled.

**Meaning.** The trace string used when publishing is
`Feature8123ForceFeedback::ForceNotification::onExpiredForces` (@ 102be30e0) [asm], and the handler
signature is `ForceNotification::*(std::vector<unsigned int> const&)` [code]. The notification
therefore reports **expired effects**. Effect IDs are one byte in every request (`effectId` at
offset 0 of the descriptor, `destroyEffect`/`setEffectState` arguments), so the N values are most
likely the IDs of the effects that expired [code name; the ID interpretation is inferred from the
one-byte ID width, not stated in the code]. An earlier version of this note called them "force samples";
that was a guess and is withdrawn.

## NEON packing of "magnitude" in the effect helpers — decoded

The function 2 helpers (`downloadEffect*`) assemble the descriptor and call downloadEffect. Each
has a "magnitude" node, which code analysis renders as `NEON_smin`/`NEON_smax` with "shuffling".
In reality this is **two scalar float→int conversions fused into a single SIMD operation**:

```
v = CONCAT44( (int)(fB * scaleB), (int)(fA * scaleA) ) // 2 int32 lanes
v = NEON_smin(v, upper_bound, 4) // saturate from above, element 4 bytes
v = NEON_smax(v, lower_bound, 4) // saturate from below
```

Constants (read directly from `__DATA`):

| Address | Value | Meaning |
|---|---|---|
| `DAT_10299f3a0` | `[32767.0, 255.0]` (two floats) | scale of lane 0 = ×32767, lane 1 = ×255 |
| `DAT_10299f3a8` | `[0x7fff, 0xff]` (two int32) | upper saturation bounds |
| `DAT_10299f3b0` | `[-0x8000, 0]` (two int32) | lower saturation bounds |

In total the node encodes a **pair**:
- lane 0 = `fA × 32767`, saturation `[-32768, 32767]` (signed 16-bit) → written big-endian:
 byte `N` = high, byte `N+1` = low;
- lane 1 = `fB × 255`, saturation `[0, 255]` (unsigned 8-bit) → written as a single byte `N+2`.

The asymmetry (2 bytes + 1 byte) is real: it is a 16-bit magnitude + an 8-bit value, fused into
one `smin`/`smax` for economy. Below are the full layouts of the three helpers. The argument → offset binding is now recovered
from register use [asm]; argument positions are given in signature order after the common
`(effectId*, EffectType, ForceAxis, bool, uint tA, uint tB)` prefix. Semantic names are still absent from
the code, so they are given only as a pattern note: every helper ends with the same
`(float×255 u8, uint u16, float×255 u8, uint u16)` group, which has the shape of an attack/fade
envelope (level, time, level, time). That reading comes from general force-feedback conventions, not
from the agent's code [?].

### downloadEffectConstant @ 10048b01c — descriptor 0x10 (16 bytes)

| Offset | Size | Field | Encoding / byte order |
|---|---|---|---|
| 0 | 1 | effectId | — |
| 1 | 1 | `EffectType`(bits 0–3) \| `ForceAxis`(4–6) \| bit 7=0x80 if flag≠0 | — |
| 2 | 2 | header tA (`uint`, w5) [asm] | big-endian |
| 4 | 2 | header tB (`uint`, w6) [asm] | big-endian |
| 6 | 2 | float #1 (`s0`) ×32767, sat. [-0x8000,0x7fff] — the magnitude [asm] | big-endian (NEON lane 0) |
| 8 | 1 | float #2 (`s1`) ×255, sat. [0,0xff] [asm] | — (NEON lane 1) |
| 9 | 2 | uint #3 (`w7`) [asm] | big-endian |
| 11 | 1 | float #3 (`s2`) ×255, sat. [0,0xff] (scalar) [asm] | — |
| 12 | 2 | uint #4 (first stack argument) [asm] | big-endian |
| 14 | 2 | 0 (padding) | — |

### downloadEffectRamp @ 10048b60c — descriptor 0x12 (18 bytes)

| Offset | Size | Field | Encoding / byte order |
|---|---|---|---|
| 0 | 1 | effectId | — |
| 1 | 1 | type/axis/flag (as above) | — |
| 2 | 2 | header tA (`uint`, w5) [asm] | big-endian |
| 4 | 2 | header tB (`uint`, w6) [asm] | big-endian |
| 6 | 2 | float #1 (`s0`) ×32767, sat. [-0x8000,0x7fff] (scalar) [asm] | big-endian |
| 8 | 2 | float #2 (`s1`) ×32767, sat. [-0x8000,0x7fff] [asm] | big-endian (NEON lane 0) |
| 10 | 1 | float #3 (`s2`) ×255, sat. [0,0xff] [asm] | — (NEON lane 1) |
| 11 | 2 | uint #3 (`w7`) [asm] | big-endian |
| 13 | 1 | float #4 (`s3`) ×255, sat. [0,0xff] (scalar) [asm] | — |
| 14 | 2 | uint #4 (first stack argument) [asm] | big-endian |

For a ramp, floats #1 and #2 have the shape of start/end levels (pattern only, not named in the code).
| 16 | 2 | 0 (padding) | — |

### downloadEffectPeriodic @ 10048b1c0 — descriptor 0x16 (22 bytes)

| Offset | Size | Field | Encoding / byte order |
|---|---|---|---|
| 0 | 1 | effectId | — |
| 1 | 1 | type/axis/flag | — |
| 2 | 2 | header tA (`uint`, w5) [asm] | big-endian |
| 4 | 2 | header tB (`uint`, w6) [asm] | big-endian |
| 6 | 2 | float #1 (`s0`) ×32767, sat. [-0x8000,0x7fff] (scalar) [asm] | big-endian |
| 8 | 2 | float #2 (`s1`) ×32767, sat. [-0x8000,0x7fff] (scalar) [asm] | big-endian |
| 10 | 2 | uint #3 (`w7`) [asm] | big-endian |
| 12 | 2 | float #3 (`s2`) ×32767, sat. [-0x8000,0x7fff] [asm] | big-endian (NEON lane 0) |
| 14 | 1 | float #4 (`s3`) ×255, sat. [0,0xff] [asm] | — (NEON lane 1) |
| 15 | 2 | uint #4 (first stack argument) [asm] | big-endian |
| 17 | 1 | float #5 (`s4`) ×255, sat. [0,0xff] (scalar) [asm] | — |
| 18 | 2 | uint #5 (second stack argument) [asm] | big-endian |
| 20 | 2 | float #6 (`s5`) ×32767, sat. [0,0xffff] (unsigned, scalar) [asm] | big-endian |

All NEON nodes in 0x8123 (both the notification and the magnitude in requests) are now decoded. The only
undecoded things that remain are the **semantic names** of the numeric fields — they are not in the
binary (the arguments are unnamed `param_N`), which is the limit of the artifacts themselves, not of the code.
