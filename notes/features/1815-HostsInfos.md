# 0x1815 HostsInfos

Class: `devio::Feature1815HostsInfos` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (right after the header).
All commands are called through slot `+0x18` (last argument 0).

## Function 0 — GetFeatureInfos

Request: no parameters.

Response (at least 4 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 2 | capabilityMask | big-endian |
| 2 | 1 | nbHost | — |
| 3 | 1 | currHost | — |

Trace string: `GetFeatureInfos( *capabilityMask = %d, *nbHost = %d, *currHost = %d )`.

## Function 1 — GetHostInfos

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | currHost (hostIndex from the method argument) | — |

Response (at least 6 bytes needed, bytes 0–5 are read as six single-byte values):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte 0 [?] | — |
| 1 | 1 | byte 1 [?] | — |
| 2 | 1 | byte 2 [?] | — |
| 3 | 1 | byte 3 [?] | — |
| 4 | 1 | byte 4 [?] | — |
| 5 | 1 | byte 5 [?] | — |

The trace string names only `currHost = %d status = %d`; which of the six bytes
corresponds to `status` is not visible in the code [?].

## Function 2 — GetHostDescriptor

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (hostIndex?) [?] | — |
| 1 | 1 | argument 2 (descriptor index?) [?] | — |

Response (at least 16 bytes needed): the entire response is copied into the caller's vector
(without byte reordering).

## Function 3 — GetHostFriendlyName

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (hostIndex?) [?] | — |
| 1 | 1 | argument 2 (offset in the name?) [?] | — |

Response (at least 2 bytes needed): the first 2 bytes of the response are skipped (header —
probably an echo of hostIndex + offset [?]), the remainder (bytes 2+) is given to the caller as
a chunk of the name.

The second overload `GetHostFriendlyName` @ 100340914 (≈ std::string) assembles the name
in full, calling function 3 in a loop with a growing offset; it adds nothing new
to the packet format.

## Function 4 — SetHostFriendlyName

Request (16-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex (argument 1) | — |
| 1 | 1 | offset in the name (argument 2) | — |
| 2 | up to 14 | chunk of the name from the passed vector (truncated to 14 bytes) | — |

The response is not decoded. An empty name vector → error (errcode 0x2e).

## Function 5 — MoveHost

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | argument 1 (hostIndex?) [?] | — |
| 1 | 1 | argument 2 (new position?) [?] | — |

The response is not decoded.

## Function 6 — DeleteHost

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex (method argument) | — |

The response is not decoded.

## Function 7 — GetHostOSVersion

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex (method argument) | — |

Response (at least 7 bytes needed):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndexOut | — |
| 1 | 1 | OSType | — |
| 2 | 1 | OSMajorVersion | — |
| 3 | 2 | OSMinorVersion | big-endian |
| 5 | 2 | OSPatchVersion | big-endian |

Trace string:
`GetHostOSVersion( *hostIndexOut = %d, *OSType = %d, *OSMajorVersion = %d, *OSMinorVersion = %d, *OSPatchVersion = %d )`.

## Function 8 — SetHostOSVersion

Request (7-byte buffer):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | hostIndex | — |
| 1 | 1 | OSType | — |
| 2 | 1 | OSMajorVersion (low byte of the argument) | — |
| 3 | 2 | OSMinorVersion | big-endian |
| 5 | 2 | OSPatchVersion | big-endian |

The fields are mapped by symmetry with function 7. The response is not decoded.

## Notifications

The class has no `onFeatureReport`.

## Discrepancies with notes/02

None. Function numbers 0–8 match the table.
