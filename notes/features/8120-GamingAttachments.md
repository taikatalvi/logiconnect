# 0x8120 GamingAttachments

Class: `devio::Feature8120GamingAttachments` (synchronous, has `onFeatureReport`).

Parameter and response offsets are counted from byte 4 of the packet (immediately after the header).
Call: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
There are no trace strings.

Common format of the attachment list (parsed by `parseForAttachments`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of attachments | — |
| 1.. | 1 each | attachmentId after attachmentId (count of them) | — |

## Function ? — supportedAttachments

The function number is not visible in the code (code analysis discarded the arguments of the `+0x18` call);
by order relative to `currentAttachments`=1 and `subscribe`=2, this is probably function 0 [?].
The request is empty [?]. The result is cached (`this+0x25`). The response is parsed by
`parseForAttachments` into a list of supported attachments (list format above).

## Function 1 — currentAttachments

Request: empty.

Response: parsed by `parseForAttachments` (list format above) — the current attachments.

## Function 2 — subscribe

Request:

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | count — number of attachmentId | — |
| 1.. | 1 each | attachmentId after attachmentId | — |

Before forming the packet, each id is checked against the supported list
(`isValidAttachmentId`, using the `supportedAttachments` cache). The response is not decoded.

## Client helpers (not separate wire functions)

- `isValidAttachmentId(id)` — checks an id against the cached list of supported attachments.
- `parseForAttachments(data)` — parses the body into a list of ids (list format above).

## Notifications — `onFeatureReport(event, data)`

The event number is not checked in the code. The body is re-parsed into a list of attachments
(the same format: byte 0 — count, then ids), a `Report::onAttachmentChanged` is formed.

| Payload | Event |
|---|---|
| byte 0 count, then count × id | `Report::onAttachmentChanged` |
