# 0x8310 Equalizer

Class: `devio::Feature8310Equalizer` (synchronous).

Offsets are counted from byte 4 of the packet. Transport call:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
`getEQInfo`/`getFrequencies` use `cached=1`, the rest use 0.

`getFrequencies` and `getFrequencyGains` first call `getEQInfo` through vtable
slot `+0xb0` to get the number of bands `count`, and use it to bound the parsing.

## Function 0 — getEQInfo

Request: no parameters.

Response (at least 5 bytes are required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of equalizer bands | — |
| 1 | 1 | dbRange | — |
| 2 | 1 | capabilities | — |
| 3 | 1 | dbMin | — |
| 4 | 1 | dbMax | — |

Bytes 3–4 are copied as a single `undefined2` into the field `EQInfo+0xc`, but the trace lists five values: `count, dbRange, capabilities, dbMin, dbMax` — that is, byte 3 = dbMin, byte 4 = dbMax.

## Function 1 — getFrequencies

Request (`operator_new(1)`), `param_1` — index of the first band (checked `0 <= param_1 < count`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bandIndex (start band) | — |

Response: byte 0 is skipped — the agent never reads or checks it (@ 0x1004abf30) [code]; then an array of frequencies starting at offset 1, 2 bytes big-endian per frequency (explicit 16-bit byte swap `(x>>8)|(x<<8)`). The number of frequencies = `(len-1)/2`, bounded by `count - bandIndex`. Each frequency is added as an `int` to the output vector.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | not read by the agent; plausibly an echo of bandIndex, but nothing in the code confirms it [?] | — |
| 1 | 2 | frequency[0] | big-endian |
| 3 | 2 | frequency[1] | big-endian |
| … | 2 | frequency[n] | big-endian |

At least 2 bytes of response are required.

## Function 2 — getFrequencyGains

Request: no parameters (empty vector).

Response: an array of per-band gains, one **signed** byte per band, starting at offset 0 (`(int)*(char*)` — sign extension). The number = `min(len, count)`. Each value is added as an `int` to the output vector.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | gain[0] — gain of band 0, signed | — |
| 1 | 1 | gain[1] — signed | — |
| … | 1 | gain[n] — signed | — |

## Function 3 — setFrequencyGains

Request: `param_1` — start band, `param_2` — a vector of `int` gains (N of them). Buffer of size `N+1` bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bandIndex (start band) | — |
| 1 | 1 | gain[0] — gain, truncation `int`→`char` (signed) | — |
| 2 | 1 | gain[1] — signed | — |
| … | 1 | gain[n] — signed | — |

Each `int` from the vector is truncated to a single signed byte (SIMD table `a64_TBL` — just a 4→1 byte truncation). Response is not decoded.

## Function 4 — getMicNoiseReduction

Request: no parameters.

Response (at least 1 byte is required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | value | — |

## Function 5 — setMicNoiseReduction

Request (`operator_new(1)`), the value must be `< 2` (0 or 1):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | value (0/1) | — |

Response is not decoded.

## Notifications

There is no `onFeatureReport` in the class.
