# 0x0021 CryptoIdentifier

Class: `devio::Feature0021CryptoIdentifier` (synchronous, all calls via vtable slot +0x18).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).

## Functions 0 and 1 — GetIdentifier

A single method `GetIdentifier(vector<unsigned char>&)` sends two commands in sequence: first function 0,
then function 1. The result is the concatenation of the first 16 bytes of both responses (32 bytes in total).
This agrees with `notes/02-feature-functions.md`, where `GetIdentifier` is listed under both 0 and 1.

Request (both functions): no parameters.

Function 0 response (at least 16 bytes required, otherwise "fail, too short", error code 2):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | bytes 0..15 of the identifier | as is |

Function 1 response (at least 16 bytes required, otherwise the same "fail, too short"):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 16 | bytes 16..31 of the identifier | as is |

Trace string on success: `GetIdentifier success, starts with %02x%02x`.

## Function 2 — RegenerateIdentifier

Request: no parameters.

Response: not parsed (only success/failure, trace `RegenerateIdentifier success` / `fail`).

## Notifications

There is no `onFeatureReport` in the class. There is `onUnexpectedResponse(func, swid, data)`
(trace: `onUnexpectedResponse(func=%d, swid=0x%x)`) — a handler for a response that this
instance did not expect (for example, a response to a command from other software — this is an interpretation by the method name and
the swid field, the reason for the call is not visible in the code [?]):

- reacts only to `func == 2` (the response to RegenerateIdentifier);
- does not read the packet contents; generates the event `IIFeature0021CryptoIdentifier::RegenDetect`,
 into which it puts one 32-bit value — the third argument. In the code it is typed
 as a pointer to a vector, but by the signature `(unsigned int, unsigned int, const vector&)` this is,
 apparently, `swid` [?] (the arguments are shifted because of `this`).

## Not decoded

- What exactly is saved in the `RegenDetect` event (swid or something else) — see `[?]` above.
