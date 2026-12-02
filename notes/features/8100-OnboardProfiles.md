# 0x8100 OnboardProfiles

Class: `devio::Feature8100OnboardProfiles` (synchronous, has `onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
Method names and some field names are from the `xTrace2a` strings.

The feature reads/writes the onboard memory page by page in sectors (functions 5–8).

## Function 0 — GetOnboardProfilesInfo

Request: empty.

Response (requires at least 10 bytes; the `OnboardProfilesInfo` structure, field names are not
given in the code — the bytes are listed as is). The only higher-level caller
(`logi::devices::devio_interface::_init_interface` @ 0x1008b9698) just obtains the feature; no code in the agent
reads individual `OnboardProfilesInfo` members by name, so these stay open:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 [?] | — |
| 1 | 1 | byte 1 [?] | — |
| 2 | 1 | byte 2 [?] | — |
| 3 | 1 | byte 3 [?] | — |
| 4 | 1 | byte 4 [?] | — |
| 5 | 1 | byte 5 [?] | — |
| 6 | 1 | byte 6 [?] | — |
| 7 | 2 | field (16-bit) [?] | big-endian |
| 9 | 1 | flags: `(b&3)==2`, `(b&0xC)==8`, bits 4–5 — three separate indicators [?] | — |

## Function 1 — SetOnboardMode

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | mode: `1` if the argument is true, otherwise `2` | — |

The response is not decoded.

## Function 2 — IsOnboardMode

Request: empty.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | mode (`== 1` → onboard) | — |

## Function 3 — SetActiveProfile

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | profileId | big-endian |

The response is not decoded.

## Function 4 — GetActiveProfile

Request: empty.

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | profileId | big-endian |

## Function 5 — ReadData (reading a page)

Two overloads send the same function 5.

Overload A `(sector, sectorAddr)` — request 4 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | sector | big-endian |
| 2 | 2 | sectorAddr (offset within the sector) | big-endian |

Response: requires at least 16 bytes; the whole response body is copied into the output vector
(trace: "read %d bytes from sector %d sectorAddr %d").

Overload B `(sector, sectorAddr, count)` — request 5 bytes:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | sector | big-endian |
| 2 | 2 | sectorAddr | big-endian |
| 4 | 1 | count (expected number of bytes) | — |

Response: requires at least `count` bytes; the body is copied into the output vector.

## Function 6 — BeginWrite (open a page write)

Request (6 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | sector | big-endian |
| 2 | 2 | sectorAddr | big-endian |
| 4 | 2 | write length (count) | big-endian |

The response is not decoded.

## Function 7 — WriteData (writing a block of data)

Request: exactly 16 bytes of data. The input vector is padded with zeros to 16 bytes if it is
shorter (if exactly 16 — no padding); no more than 16 bytes are sent in one call.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | data (padded with zeros to 16) | — |

Response (requires at least 2 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | value (out-parameter; write counter/offset) [?] | big-endian |

## Function 8 — EndWrite (finish the write)

Request: empty. The response is not decoded.

## Function 9 — ExecuteMacro

Request (4 bytes):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | sector [?] | big-endian |
| 2 | 2 | sectorAddr [?] | big-endian |

The response is not decoded. (The parameters in the code are `(int, int)`; names are by analogy with ReadData.)

## Function 10 — GetCRC

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | sector | big-endian |

The request vector is 2 bytes long (begin = buffer, end = buffer + 2) and the sector is stored with
`rev` + `lsr #16`, i.e. big-endian [asm] — the earlier "+1 end pointer" reading was an analysis artifact.
The call uses function `0x0A` and the "cached" flag 0. (On failure the agent logs the string
"ExecuteMacro failed" — a copy-paste slip in the agent, harmless for the wire format.)
The entire response is copied into the output vector (CRC bytes).

## Function 11 — GetActiveProfileResolution

Request: empty.

Response (requires at least 1 byte):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | resolution index | — |

## Function 12 — SetActiveProfileResolution

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | resolution index | — |

The response is not decoded.

## Notifications — `onFeatureReport(event, data)`

| Event number | Payload | Event |
|---|---|---|
| 1 | offset 0, 1 byte | `Report::onActiveProfileResolutionChanged` (resolution index) [code] |
| other (else branch) | offset 0, 2 bytes, big-endian | `Report::onProfileActivated` (profileId) [code] |

String mapping: the report for event 1 is assembled from the string with the suffix
`...nged` (→ `onActiveProfileResolutionChanged`), the else branch — `onProfileActivated`;
the binding is confirmed by the bound callback signatures: `Report::*(int)` bound with a `Byte const&`
(the 1-byte branch) and `Report::*(ProfileId)` (the 2-byte branch) [code].
