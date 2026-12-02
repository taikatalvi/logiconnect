# 0x8071 RGBEffects

Class: `devio::Feature8071RGBEffects`. Mostly synchronous (vtable `+0x18`); there are
`SetEffectByIndex_Async` (vtable `+0x38`, the lambda discards the response) and `Shutdown` (vtable `+0x28`).

Offsets are counted from byte 4 of the packet. Multi-byte numeric fields are big-endian (a byteswap
`>>8 | <<8` is visible). Colors do not appear as separate fields — they are passed within the effect parameter blob.

## Function 0 — GetInfo / GetRgbClusterInfo / GetEffectInfo / GetEffectSpecificInfo

All four methods send function 0 and differ in the form of the request (sub-selectors) and in the decoding.

### GetInfo(DeviceInfo&)

Request, 3 bytes: `FF FF 00`.

Response (non-zero, otherwise errcode=2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 2 | 1 | fieldA [?] | — |
| 3 | 2 | fieldB [?] | big-endian |
| 5 | 2 | fieldC [?] | big-endian |
| 7 | 1 | fieldD [?] | — |

Bytes 0–1 of the response are not read (an echo of the selector). The DeviceInfo names are not revealed in the code [?].

### GetRgbClusterInfo(int clusterIndex, ClusterInfo&)

Request, 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | clusterIndex | — |
| 1 | 2 | `FF 00` (selector) | — |

Response (requires at least 6 bytes; byte 0 must match clusterIndex, otherwise errcode=0x38):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | clusterIndex (echo) | — |
| 2 | 2 | fieldA [?] | big-endian |
| 4 | 1 | fieldB [?] | — |
| 5 | 1 | fieldC [?] | — |

### GetEffectInfo(int clusterIndex, int effectIndex, EffectInfo&)

Request, 4 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | clusterIndex | — |
| 1 | 1 | effectIndex | — |
| 2 | 2 | 0 | — |

Response (requires at least 4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 2 | 2 | effectId [?] | big-endian |
| 4 | 2 | fieldB [?] | big-endian |
| 6 | 2 | fieldC [?] | big-endian |

### GetEffectSpecificInfo(SpecificEffectInfo&)

A multi-page read. Request, 5 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `FF` (selector) | — |
| 1 | 1 | SpecificEffectInfo[0] [?] | — |
| 2 | 1 | `01` (selector) | — |
| 3 | 1 | SpecificEffectInfo[1] [?] | — |
| 4 | 1 | pageIndex (0,1,2,…) | — |

Page loop: byte 4 is incremented (0,1,2,…), each response (≥4 bytes) is stored whole
as a raw vector in a vector-of-vectors. Decoding of fields inside the pages is not distinguished in the code — these are
raw blob pages [?].

## Function 1 — SetEffectByIndex / SetEffectByIndex_Async

Signature: `SetEffectByIndex(int clusterIndex, int effectIndex, std::vector<Byte> const&)` (+ Async).

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | clusterIndex | — |
| 1 | 1 | effectIndex | — |
| 2 | N | effect parameter blob (copied as is) [?] | — |

Response — confirmation (the Async lambda discards the response).

### Effect descriptor (layout not extracted)

`SetEffectByIndex` (`100452f48`) and `SetEffectByIndex_Async` (`100453094`) assemble the request buffer
as follows (see the table above) and **do not interpret** the parameter blob:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | clusterIndex (`param_1`) | — |
| 1 | 1 | effectIndex (`param_2`) | — |
| 2 | N | effect descriptor — vector `param_3`, copied byte-for-byte (`__append` + scalar loop) | — |

The internal layout of the descriptor (effect type, RGB colors, zone/index, period/speed, brightness)
**is not extracted from this class**: `param_3` arrives as a ready `std::vector<Byte>` from the
upper (business/JS) layer and is copied as an opaque blob. There are no fixed offsets, field names, or writing of
RGB/speed/brightness in the feature's code. The copy loop is scalar (not NEON). (In 8071 there is no separate
GetCurrentColor — colors do not figure as named fields at all, only inside this blob.)

## Function 2 — SetMultiLedRgbClusterPattern

Signature: `SetMultiLedRgbClusterPattern(int, int)`. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 (clusterIndex?) [?] | — |
| 1 | 1 | param_2 (patternId?) [?] | — |

The response is not decoded.

## Function 3 — GetNvConfig / SetNvConfig

Byte 0 = 0 for Get, 1 for Set. NvCapability is 16-bit big-endian.

GetNvConfig(NvCapability, 7×unsigned char*) — request, 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `00` (get) | — |
| 1 | 2 | nvCapability | big-endian |

Response (requires at least 6 bytes; the last 4 fields — only if length ≥10):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 3 | 1 | param_3 [?] | — |
| 4 | 1 | param_4 [?] | — |
| 5 | 1 | param_5 [?] | — |
| 6 | 1 | param_6 [?] (when len≥10) | — |
| 7 | 1 | param_7 [?] (when len≥10) | — |
| 8 | 1 | param_8 [?] (when len≥10) | — |
| 9 | 1 | param_9 [?] (when len≥10) | — |

SetNvConfig(NvCapability, 7×unsigned char) — request, 10 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `01` (set) | — |
| 1 | 2 | nvCapability | big-endian |
| 3 | 7 | param_3..param_9 (7 bytes) [?] | — |

## Function 4 — GetLEDBinInfo

Signature: `GetLEDBinInfo(int, LedBinIndex const&, LedBinInfo&)`. Request, 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `00` | — |
| 1 | 1 | param_1 (ledIndex?) [?] | — |
| 2 | 1 | ledBinIndex | — |

Response: four 16-bit big-endian values:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 3 | 2 | fieldA [?] | big-endian |
| 5 | 2 | fieldB [?] | big-endian |
| 7 | 2 | fieldC [?] | big-endian |
| 9 | 2 | fieldD [?] | big-endian |

## Function 5 — GetSWControl / SetSWControl

Byte 0 = 0 for Get, 1 for Set.

GetSWControl(int&, int&) — request, 3 bytes: `00 00 00`. Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 1 | param_1 (swControl flag?) [?] | — |
| 2 | 1 | param_2 [?] | — |

SetSWControl(int, int) — request, 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `01` (set) | — |
| 1 | 1 | param_1 | — |
| 2 | 1 | param_2 | — |

## Function 6 — SynchronizeEffect

Signature: `SynchronizeEffect(int, int)`. Request, 4 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 [?] | — |
| 1 | 1 | 0 | — |
| 2 | 2 | param_2 [?] | big-endian |

The response is not decoded.

## Function 7 — GetRgbPowerModeConfig / SetRgbPowerModeConfig

Byte 0 = 0 for Get, 1 for Set.

GetRgbPowerModeConfig(RgbPowerModeFlags&, RgbPowerModeParameters&) — request, 6 bytes (`00` + zeros).
Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 2 | rgbPowerModeFlags | big-endian |
| 3 | 2 | parameters[0] [?] | big-endian |
| 5 | 2 | parameters[1] [?] | big-endian |

SetRgbPowerModeConfig(RgbPowerModeFlags, RgbPowerModeParameters) — request, 7 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `01` (set) | — |
| 1 | 2 | rgbPowerModeFlags | big-endian |
| 3 | 2 | parameters[0] [?] | big-endian |
| 5 | 2 | parameters[1] [?] | big-endian |

## Function 8 — GetRgbPowerMode / SetRgbPowerMode

Byte 0 = 0 for Get, 1 for Set.

GetRgbPowerMode(RgbPowerMode&) — request, 1 byte `00`. Response: byte 1 = rgbPowerMode.

SetRgbPowerMode(RgbPowerMode) — request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | `01` (set) | — |
| 1 | 1 | rgbPowerMode | — |

## Function 9 — Shutdown

Signature: `Shutdown`. Asynchronous send (vtable `+0x28`), request empty. The response is awaited
(`get_and_catch`) but not decoded.

## Function 10 — GetRateRestrictions

Signature: `GetRateRestrictions(RateRestrictions&)`. Request empty.

Response (requires at least 16 bytes): the `RateRestrictions` structure is copied mostly as is,
with one 16-bit big-endian field around offset 7–8; the remaining bytes are raw. The field breakdown
is not revealed in the code [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | ~16 | RateRestrictions (raw block; there is a u16 field ~offset 7, big-endian) [?] | mixed |

## Notifications — onFeatureReport

`onFeatureReport(int event, vector<Byte> const& payload)` @ `100454960` (size=156).

Entry condition: `payload > 3` bytes (≥4) **and** `event < 4`, i.e. events **0, 1, 2, 3**. Otherwise exit.

The dispatcher is a computed branch (`br x11`) through a byte table of indices. The table has been read:

```
DAT_1029967de = 00 33 11 22 (indices for event 0,1,2,3)
target = base + table[event]*4
```

this jump table was not recovered ("Could not recover jumptable at 0x1004549c0"), so
the code did not yield the bodies. **Decoded manually from raw machine code** (the `machine code` of the arm64 slice) —
the handler bodies lie not "past the end of the function", but **inside** it, simply reached by a computed
branch:

```
base (adr x11) = 0x1004549c4 ; target = base + table[event]*4
event 0 → +0x00 = 0x1004549c4
event 2 → +0x44 = 0x100454a08 (table[2]=0x11 → 0x11*4=0x44)
event 3 → +0x88 = 0x100454a4c (table[3]=0x22)
event 1 → +0xCC = 0x100454a90 (table[1]=0x33)
```

All four handlers converge into a **single** call
`Producer<IIFeature8071RGBEffects::Report>::produce` @ `0x100454fd0`. Each loads its own
16-byte constant (`ldr q0`: the `std::function` control block of the specific callback — addresses
`0x102908ec0` / `0x1029119b0` / `0x1029128f0` / `0x10290fa80` for event 0/2/3/1), then copies the
payload and emits a `Report`.

**Verified:** across the whole range of the four handlers (`0x1004549c4…0x100454c60`) there are **zero**
`ldrb/ldrh/ubfx/sbfx/bfi/bfxil` instructions, i.e. no branch **splits the payload into fields**.
The `q0` operations are copying a constant (type tag/callback), not a "NEON reordering" of payload bytes
(cf. the 0x8123 precedent).

Conclusion: as with 0x8070, each of the four events (0/1/2/3) hands out an `IIFeature8071RGBEffects::Report`
with the **whole payload as is**; the difference between events is only the attached callback/subtype, not the format.

| Event | Handler | Payload | Field decoding |
|---|---|---|---|
| 0 | 0x1004549c4 | ≥4 bytes, all → Report | none (raw bytes) |
| 1 | 0x100454a90 | ≥4 bytes, all → Report | none (raw bytes) |
| 2 | 0x100454a08 | ≥4 bytes, all → Report | none (raw bytes) |
| 3 | 0x100454a4c | ≥4 bytes, all → Report | none (raw bytes) |

The meaning of the payload bytes by field is not determined in the feature's code (interpreted higher up the stack) — this is the limit
of the artifact, not an undecoded jump table: the table itself and all bodies are decoded.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature8071RGBEffects` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature8071RGBEffects>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
