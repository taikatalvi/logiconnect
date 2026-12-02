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
`IIFeature0103Memfault::SubmoduleInfo` structure. Breakdown: see "Resolved additionally" below.

## Function 1 — getMemfaultChunks

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | the `unsigned char` argument; no caller exists in the agent, so its name is not visible (probably a submodule index, by analogy with `SubmoduleInfo`) [?] | — |

Response: the raw byte vector is passed to `chunkDataFromBytes(...)`, the result is `ChunkData`
(ultimately a `vector<unsigned char>` — the raw chunk bytes). Breakdown: see "Resolved additionally" below.

## Notifications

`onFeatureReport`, event 0 (`param_1 == 0`).
The payload is passed to `submoduleInfoFromBytes(param_2)`, then the event
`Feature0103Memfault::Event::onMemfaultDebugChunksAvailable` is produced (full name from the string table) with
the `SubmoduleInfo` (whose per-submodule flags are the `vector<bool>`). The payload has the same layout as the
`getSubmoduleInfo` response (below).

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
| 0 | 2 | length L of the chunk data; if 0 — there is no data. At least 3 response bytes are required; reading stops with an error if L runs past the end [asm, `chunkDataFromBytes` @ 0x1004e8e5c] | big-endian (`rev16`) |
| 2 | L | raw chunk bytes (copied as is) | — |
