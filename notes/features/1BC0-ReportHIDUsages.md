# 0x1BC0 ReportHIDUsages

Class: `devio::Feature1BC0ReportHIDUsages` (synchronous, commands through vtable slot `+0x18`).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).

`getInfo` (function number marked `?` in 02) — the body is empty (size=8, a stub), it sends no commands.

## Function 1 — reportUsages

Signature: `reportUsages(Byte, IIFeature1BC0ReportHIDUsages::UsagePackage)`.
`UsagePackage` is a structure: a 16-bit field at offset 0 and a `std::vector<unsigned int>` holding the
list of usages (at offsets +4/+8 — begin/end).

The first packet (function 1) is assembled like this:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | reportId [?] — the Byte argument (param_2) | — |
| 1 | 2 | package.field0 [?] — the 16-bit field of UsagePackage | big-endian |
| 3 | 2×N | usage[0..N-1] — each usage is written as 16 bits (from the 32-bit vector element) | big-endian |

No more than 6 usages fit in the first packet (N = min(6, number of usages)); buffer size = 3 + 2·N.
The response is not parsed.

The remainder of the usage list (starting from the 7th) is sent recursively through a virtual call of
slot `+0xb8` with the same reportId and a new `UsagePackage` (the tail of the vector). The exact assembly
of the continuation was not decoded (see "Not decoded").

## Function 2 — resetAllUsages

Request: no parameters. The response is not parsed.

## Notifications

`onFeatureReport(int, data)` — produces the event `IIFeature1BC0ReportHIDUsages::Report`
(`OnUsageEvent`), carrying a `UsagePackage`:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | package.field0 [?] | big-endian |
| 2 | 2×K | usage[k] — 16-bit values in sequence; zero values are skipped, collected until the end of the payload | big-endian |

If the payload length is less than 3 bytes, the usage list is empty (only the field at offset 0 is read).
The field names (reportId, field0) are given by inference — they are not named in the trace [?].

## Not decoded

- The exact assembly of the continuation packets in `reportUsages` (the call through slot `+0xb8`, carrying
 the tail of the usage vector) — a large body with manual vector copying, not decoded in detail.
- The meaning of the 16-bit `field0` field of the `UsagePackage` structure and of the `Byte` argument (reportId).

## Agent usage (2026-12 review)

No class of the agent's higher layer (`logi::devices::*`) wraps this feature: there is no
`feature_1bc0*` / `devio_feature_1bc0*` symbol, no log string and no caller outside the devio class
itself [code]. The agent therefore never sends these commands in practice, and the remaining
field names cannot be bound from the agent's code; they stay [?]. For the closely related
0x1B04 layout as actually used see `1B04-SpecialKeys.md` and `../11-buttons-mapping.md`.
