# 0x0001 CenturionFeatureSet

Class: `devio::Feature0001CenturionFeatureSet`.

The file contains only a constructor (@ 1004bfcfc) and destructors. There are no
own methods with requests/responses.

What is visible from the constructor:

- first the virtual function tables of `Feature0001FeatureSet`
 (`PTR__Feature0001FeatureSet_…`) are set, then they are replaced with
 `PTR__Feature0001CenturionFeatureSet_…`; the fields are initialized the same way as in the
 constructor of `Feature0001FeatureSet` (the same cache tree at `+0xf0..+0x100`, the same executor).
 That is, the class is a subclass of `Feature0001FeatureSet`;
- which virtual methods exactly are overridden is not visible in the code (the vtable
 tables did not make it into the dump) [?].

The protocol part is probably taken entirely from `Feature0001FeatureSet` — there is a
separate branch there for protocol value 4 (the `GetFeatureId` response with multiple records,
a counter adjustment in `GetCount`), see `0001-FeatureSet.md`. That value 4 is specifically
Centurion is not directly confirmed in the code of these classes [?].

## Not decoded

- All functions: there are no own method bodies in the code.
