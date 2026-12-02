# 0x8070 ColorLEDEffects

Class: `devio::Feature8070ColorLEDEffects`. Mostly synchronous (vtable `+0x18`); there are
asynchronous variants `SetZoneEffectByIndexAsync`/`SetZoneEffectAsync` (vtable `+0x38`, the lambda
discards the response). Sources:,
.

Offsets are counted from byte 4 of the packet. Multi-byte numeric fields are big-endian (a byteswap is visible).
Colors are raw bytes r, g, b (without byteswap).

Many methods, before the request, call vtable `+0xf8` (a version/condition check, probably
`isVersion1OrLater`/presence of SW-control) and `enumerateZones` (a zone cache in `this+0x110..0x118`,
element 0x20 bytes). `enumerateZones` is not itself a separate command: it calls the cached
GetInfo (vtable `+0xb0`) and, in a loop, GetZoneInfo (function 1) for each zone.

## Function 0 — GetInfo

Signature: `GetInfo(int& zoneCount, NvCapability&, ExtCapability&)`. Request empty.

Response (non-zero, otherwise errcode=2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneCount (loop bound of enumerateZones) [code] | — |
| 1 | 2 | nvCapability | big-endian |
| 3 | 2 | extCapability | big-endian |

## Function 1 — GetZoneInfo

Signature: `GetZoneInfo(int zoneIndex, ZoneInfo&)`. Requires enumerateZones. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Response (requires at least 5 bytes; resp[0] must match zoneIndex, otherwise errcode=0x38):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex (echo) | — |
| 1 | 2 | zone location (`ZoneItem.location`, matched against `ZoneLocation` by SetZoneEffect) [code] | big-endian |
| 3 | 1 | effect count of the zone (loop bound for GetZoneEffectInfo in enumerateZones) [code] | — |
| 4 | 1 | fieldC [?] | — |

## Function 2 — GetZoneEffectInfo

Signature: `GetZoneEffectInfo(int zoneIndex, int effectIndex, EffectInfo&)`. Request, 4 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | effectIndex | — |
| 2 | 2 | 0 | — |

Response (requires at least 4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 2 | 2 | effectId (matched against `EffectId` by SetZoneEffect/SetEffect) [code] | big-endian |
| 4 | 2 | fieldB [?] | big-endian |
| 6 | 2 | fieldC [?] | big-endian |

## Function 3 — SetZoneEffectByIndex (+Async), SetZoneEffect, SetEffect

Signature: `SetZoneEffectByIndex(int zoneIndex, int effectIndex, std::vector<Byte> const&, bool async)`.
When `async==true` — sent via vtable `+0x38` (the lambda discards the response), otherwise `+0x18`.

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | effectIndex | — |
| 2 | N | effect parameter blob (copied as is) [?] | — |

The response is not decoded.

`SetZoneEffect(ZoneLocation, EffectId, vector, bool)` and `SetEffect(EffectId, vector, bool)` —
helpers: they locate zoneIndex/effectIndex in the enumerateZones cache and call
SetZoneEffectByIndex (vtable `+0xd0`). They do not add a separate command on the wire.

## Function 4 — GetNvConfig

Signature: `GetNvConfig(NvCapability, 5×unsigned char*)`. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | nvCapability | big-endian |

Response (requires at least 5 bytes); the order of out-parameters in the code is jumbled, the response bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | → param_6 [?] | — |
| 1 | 1 | → param_7 [?] | — |
| 2 | 1 | → param_3 [?] | — |
| 3 | 1 | → param_4 [?] | — |
| 4 | 1 | → param_5 [?] | — |

## Function 5 — SetNvConfig

Signature: `SetNvConfig(NvCapability, unsigned char, unsigned char, unsigned char)`. Request, 5 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | nvCapability | big-endian |
| 2 | 1 | param_3 [?] | — |
| 3 | 1 | param_4 [?] | — |
| 4 | 1 | param_5 [?] | — |

## Function 6 — GetLEDBinInfo

Signature: `GetLEDBinInfo(int, LedBinIndex const&, LedBinInfo&)`. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | param_1 (ledIndex?) [?] | — |
| 1 | 1 | ledBinIndex | — |

Response: four 16-bit big-endian values at offsets 2, 4, 6, 8 [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 2 | 2 | fieldA [?] | big-endian |
| 4 | 2 | fieldB [?] | big-endian |
| 6 | 2 | fieldC [?] | big-endian |
| 8 | 2 | fieldD [?] | big-endian |

## Function 7 — GetSWControl

Signature: `GetSWControl(bool&, bool&)`. Request empty. Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag1 (bool: byte != 0) | — |
| 1 | 1 | flag2 (bool: byte != 0) | — |

## Function 8 — SetSWControl

Signature: `SetSWControl(bool, bool)`. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | flag1 | — |
| 1 | 1 | flag2 | — |

## Function 9 — GetEffectSettings

Signature: `GetEffectSettings(int zoneIndex, int& effectIndex, std::vector<Byte>&)`. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Response: byte 0 → effectIndex, bytes 1+ → effect settings vector (blob) [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | effectIndex [?] | — |
| 1 | N | effect settings blob | — |

## Function 10 — ClearEffectSettings

Signature: `ClearEffectSettings(int zoneIndex)`. Requires enumerateZones. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

The response is not decoded.

## Function 11 — SetCyclingSense

Signature: `SetCyclingSense(int)`. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | cyclingSense | — |
| 1 | 1 | 0 | — |

The response is not decoded.

## Function 12 — GetCurrentColor

Signature: `GetCurrentColor(int zoneIndex, int& r, int& g, int& b)`. Requires enumerateZones.
Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Response:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 1 | r | — |
| 2 | 1 | g | — |
| 3 | 1 | b | — |

## Function 13 — SynchronizeEffect

Signature: `SynchronizeEffect(int zoneIndex, int)`. Requires enumerateZones. Request, 3 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 2 | param_2 [?] | big-endian |

The response is not decoded.

## Function 14 — GetZoneEffect

Signature: `GetZoneEffect(int zoneIndex, int& effectIndex, std::vector<Byte>&, bool persist)`.
Requires enumerateZones. Request, 2 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | persist (bool) | — |

Response: byte 1 → effectIndex, bytes 2+ (up to 10) → effect parameter vector (blob) [?].

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 1 | 1 | effectIndex [?] | — |
| 2 | ≤10 | effect parameter blob | — |

## Notifications — onFeatureReport

`onFeatureReport(int event, vector<Byte> const& payload)` @ `10044e414`.

Fully decoded. **Only event `event == 0`** is handled (the line
`if (param_1 != 0) goto <exit>`); any other event number is silently ignored. Length condition:
`payload >= 4` bytes (otherwise exit without processing).

The entire payload is copied whole (`operator_new(size)` + `memcpy`, without decoding into fields) and
packed into a `Report`, which is handed out via
`Producer<IIFeature8070ColorLEDEffects::Report>::produce` (`this+0xb0`). The Report's trace string
is, in full: **`IFeature8070ColorLEDEffects::Report::onSyncReport`** (that is, event 0 is a
"sync report"). There is no breakdown of the payload into named fields in the code — raw report
bytes go out, with decoding left to the upper layer.

| Event | Payload | Field |
|---|---|---|
| 0 (`onSyncReport`) | entire payload (≥4 bytes) | raw report bytes, undecoded |
| ≠0 | — | ignored |

About NEON: in the Report prologue, 128-bit `ldr q0 / str q0` are visible — this is copying a 48-byte
constant (the very `IFeature8070ColorLEDEffects::Report::onSyncReport…` string) into the Report's name
field, not a "NEON reordering" of payload bytes (cf. the 0x8123 precedent). The payload itself is copied
with an ordinary `memcpy`.

## Effect descriptor (from the builder methods)

The builder methods `SetZoneEffectByIndex` (`10044c014`, +Async `10044c678`), `SetZoneEffect`,
`SetEffect` **do not interpret the effect descriptor**. The request buffer is assembled as follows:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | zoneIndex (`param_1`) | — |
| 1 | 1 | effectIndex (`param_2`) | — |
| 2 | N | effect descriptor — vector `param_3`, copied byte-for-byte (`__append` + scalar loop) | — |

The internal layout of the descriptor (effect type, RGB colors, zone/index, period/speed, brightness)
**is not extracted from these classes**: `param_3` arrives as a ready `std::vector<Byte>` from the
upper (business/JS) layer and is copied as an opaque blob. There are no fixed offsets, no field names,
and no writing of RGB/speed/brightness in the feature's code. The copy loop is scalar — not NEON.

Indirect data about the descriptor (the only thing parsed in the feature's code):
- `GetZoneEffect` (function 14): response → `effectIndex` (resp[1]) + effect parameter blob
 resp[2..], **no more than 10 bytes** (`if (9 < len) len = 10`). That is, the descriptor is ≤10 bytes.
- `GetCurrentColor` (function 12): the zone color is handed out as raw `r,g,b` (resp[1..3], without byteswap).
 This confirms: colors are raw r/g/b bytes, but their position inside the descriptor is not named in the code.

## Agent usage (2026-12)

The agent's higher layer never looks this feature up: the only machine-code reference to the
`typeinfo` of `devio::IFeature8070ColorLEDEffects` is in the static initializer of the class itself, and there is
no `IIDevice::feature<devio::IFeature8070ColorLEDEffects>` instantiation (that template exists only for
1300, 1981, 1982, 1983 and 1990 among the lighting features) [asm]. The effect IDs are device-reported u16 values; the agent has no table that names them. So in this macOS build no
setting/JSON/protobuf value is translated into this feature's calls, and the remaining `[?]`
cannot be resolved from the agent's usage. See `../10-lighting-mapping.md`.
