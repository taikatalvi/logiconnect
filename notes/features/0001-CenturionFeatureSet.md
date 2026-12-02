# 0x0001 CenturionFeatureSet

Class: `devio::Feature0001CenturionFeatureSet`.

The class has only a constructor (@ 1004bfcfc) and destructors. It is registered for feature
id 0x0001 with FeatureProtocol 4 (Centurion++): the static initializer @ 1004c03d0 calls
`Feature::FeatureFactory::register_feature(typeinfo, 1, creator @ 1004bfb14, 4)` [asm].

What is visible from the constructor:

- first the vtables of `Feature0001FeatureSet` are set, then replaced with
  `Feature0001CenturionFeatureSet`'s; the fields are initialized the same way as in the
  constructor of `Feature0001FeatureSet` (cache tree at `+0xf0..+0x100`, same executor) [code].
  The construction vtable "Feature0001FeatureSet-in-Feature0001CenturionFeatureSet" confirms
  the base class [asm].
- The vtable (`vtable for devio::Feature0001CenturionFeatureSet` @ 102eaec50) overrides only the
  destructors [asm]. All protocol slots point to `Feature0001FeatureSet`:
  `GetCount()` @ 1002c25dc, `GetFeatureId(unsigned)` @ 1002c32a8, `GetCount(unsigned*)` @ 1002c3040,
  `GetFeatureID(…)` @ 1002c3fec.

The protocol part is therefore entirely `Feature0001FeatureSet`, run with feature_protocol 4.
The separate branch for protocol value 4 inside `Feature0001FeatureSet` (the `GetFeatureId`
response with multiple records, the counter adjustment in `GetCount`, see `0001-FeatureSet.md`)
is the Centurion variant: protocol 4 is exactly the protocol this class is registered under
[asm].

## Not decoded

- Nothing class-specific remains.
