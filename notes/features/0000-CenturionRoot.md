# 0x0000 CenturionRoot

Class: `devio::Feature0000CenturionRoot`.

The class has no own methods besides destructors. It is registered in the feature factory for
feature id 0x0000 with FeatureProtocol 4 (Centurion++): the static initializer @ 1004bfadc
calls `Feature::FeatureFactory::register_feature(typeinfo, 0, creator @ 1004bf3dc, 4)` [asm].

The class is a subclass of `devio::Feature0000Root` (the binary contains the construction
vtable "Feature0000Root-in-Feature0000CenturionRoot") [asm]. Its vtable
(`vtable for devio::Feature0000CenturionRoot` @ 102eae658) overrides only the destructors;
every protocol slot points to the HID++ 2.0 Root implementation [asm]:

| Slot | Target |
|---|---|
| GetFeature(unsigned, Cached) | `Feature0000Root::GetFeature` @ 1002ba3ec |
| TargetSw() | `Feature0000Root::TargetSw` @ 1002bb15c |
| Ping(unsigned) | `Feature0000Root::Ping` @ 1002bbde8 |
| TestPingWithMerge(int) | `Feature0000Root::TestPingWithMerge` @ 1002bd494 |
| GetFeature(…, out params) | `Feature0000Root::GetFeature` @ 1002bae94 |
| GetProtocolVersion | `Feature0000Root::GetProtocolVersion` @ 1002bd2f0 |
| Ping(Byte) | `Feature0000Root::Ping` @ 1002bd130 |
| TargetSw(Byte*, TargetSwBitValue*) | `Feature0000Root::TargetSw` @ 1002bbcd8 |

So the request/response formats are exactly those of `0000-Root.md`; the only difference is
that the feature object carries feature_protocol 4, and the frames travel through the
Centurion transport (see [../09-transport-tail.md](../09-transport-tail.md) §2: on receive
every frame is presented as report 0x12, device index 0xFF).

From the destructor: the object is a `devio::Feature` plus a task queue/executor at offsets
`+0xb0`/`+0xb8` (asynchronous class) [code].

## Not decoded

- Nothing class-specific remains. Whether any Centurion device answers Root differently
  from HID++ 2.0 cannot be seen in the agent [?].
