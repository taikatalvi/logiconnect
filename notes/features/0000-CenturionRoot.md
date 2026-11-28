# 0x0000 CenturionRoot

Class: `devio::Feature0000CenturionRoot`.

The class code contains only destructors (8 of them, including thunk variants). There are
no methods in the file that build a request or parse a response, so not a single protocol
function can be extracted from here. In `notes/02-feature-functions.md` there is no section
for this class either.

What is visible from the destructor: the object is a `devio::Feature` plus a task queue/executor
at offsets `+0xb0`/`+0xb8` (that is, the class is structured as asynchronous) [?].

## Not decoded

- All feature functions: there are no method bodies in the available code. It is possible that
 the requests are inherited from another class or built outside the class (for example, in
 `DeviceRequest::build_ping_request`, see `01-transport.md`) [?].
