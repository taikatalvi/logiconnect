# 0x0007 DeviceFriendlyName

Class: `devio::Feature0007DeviceFriendlyName` (synchronous).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

In `notes/02-feature-functions.md`, `GetFriendlyName`, `GetDefaultFriendlyName`,
`SetFriendlyName` are marked `?`. In the code the numbers are visible: 1, 2 and 3 respectively (see below).

## Function 0 — GetFriendlyNameLen

Request: no parameters.

Response (at least 3 bytes required):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | nameLen |
| 1 | 1 | nameMaxLen |
| 2 | 1 | defaultNameLen |

Trace string: `GetFriendlyNameLen(*nameLen, *nameMaxLen, *defaultNameLen)`.

## Function 1 — GetFriendlyName, function 2 — GetDefaultFriendlyName

Both go through `GetNameHelper(charIndex, vector*, int func, string name)`: the function number
is passed as an argument — `GetFriendlyName` passes 1, `GetDefaultFriendlyName` passes 2.
The format is the same.

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | charIndex — offset of the first character of the chunk (low byte of `unsigned short`) |

Response (at least 16 bytes required, otherwise `response too short`):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | charIndex — echo of the request; a mismatch is only written to the log, not treated as an error |
| 1 | to the end of the response | a chunk of the name |

The overloads with `std::string*` assemble the whole name: they take the length with function 0
(`GetFriendlyName` — nameLen, `GetDefaultFriendlyName` — defaultNameLen: visible from
which of the three output pointers is passed), then in a loop request chunks, increasing charIndex by the length
of the received chunk, while charIndex is less than the length. If a chunk begins with byte 0, the loop
ends successfully.

## Function 3 — SetFriendlyName

Request:

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | charIndex — the offset from which the chunk is written |
| 1 | chunk length | a chunk of the name |

Response (at least 1 byte required):

| Offset | Size | Field |
|---|---|---|
| 0 | 1 | charIndex — echo; a mismatch is only written to the log |

The overload `SetFriendlyName(const std::string&)`: reads nameMaxLen with function 0, truncates
the string to that length (with an additional loop over trailing bytes ≥ 0x80 and a mask table —
looks like protection against breaking a multibyte UTF-8 character [?], not analyzed in detail), then
sends chunks of 15 bytes with charIndex = 0, 15, 30, …; the last chunk is padded with zeros
to 15 bytes.

## Function 4 — ResetFriendlyName

Request: no parameters. The response is not parsed (only command success is checked).

## Notifications

There is no `onFeatureReport` in the class.

## Not decoded

- The logic of truncating the string at a character boundary in `SetFriendlyName(const std::string&)`.
