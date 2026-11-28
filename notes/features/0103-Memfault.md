# 0x0103 Memfault

Class: `devio::Feature0103Memfault` (asynchronous, calls through vtable slot `+0x38`).

Offsets are counted from the first parameter byte (byte 4 of the packet).
There are no `xTrace` strings in this class.

Important: parsing of the responses of both functions is delegated to the helper functions
`submoduleInfoFromBytes` and `chunkDataFromBytes`. Their bodies are absent from the
exported files (only the calls are present), so the exact breakdown of the response fields
by offset cannot be reconstructed from the code — see the "Not decoded" section.

## Function 0 — getSubmoduleInfo

Request: empty.

Response: the raw byte vector is passed to `submoduleInfoFromBytes(...)`, the result is a
`IIFeature0103Memfault::SubmoduleInfo` structure. The field breakdown is not visible [?].

## Function 1 — getMemfaultChunks

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | chunk index/number (argument `unsigned char`) [?] | — |

Response: the raw byte vector is passed to `chunkDataFromBytes(...)`, the result is `ChunkData`
(ultimately a `vector<unsigned char>` — the raw chunk bytes). The field breakdown is not visible [?].

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`).
The payload is passed to `submoduleInfoFromBytes(param_2)`, then the event
`Feature0103Memfault::Event::onMe…` is produced (the name is truncated in the code) with the
submodule-info data and an additional `vector<bool>`. The payload field breakdown is not visible [?].

## Not decoded

- The offset breakdown of the `getSubmoduleInfo` response — hidden in `submoduleInfoFromBytes`,
 the function body is not exported.
- The offset breakdown of the `getMemfaultChunks` response — hidden in `chunkDataFromBytes`,
 the function body is not exported.
- The notification payload breakdown (event 0) — the same `submoduleInfoFromBytes`.

## Resolved additionally (external parsers)

The bodies of `submoduleInfoFromBytes` and `chunkDataFromBytes` were obtained separately (addresses 0x1004e8d24 / 0x1004e8e5c).

**getSubmoduleInfo (function 0), response parsing:**

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | N — number of submodules | — |
| 1 | N | one byte per submodule: 0 → flag cleared, otherwise set (packed into a bit vector) | — |

**getMemfaultChunks (function 1), response parsing:**

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | counter/length; if both bytes are zero — there is no data | [?] |
| 2 | to end | raw chunk bytes (copied as is) | — |
