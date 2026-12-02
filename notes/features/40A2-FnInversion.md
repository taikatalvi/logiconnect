# 0x40A2 FnInversion

Class: `devio::Feature40A2FnInversion` (synchronous, with an `onUnexpectedResponse` handler).

Offsets are counted from byte 4 of the packet. Transport call — `(**(code**)(*this+0x18))(this,<func>,&params,&resp,0)`.

## Function 0 — GetGlobalFnInversion

Method output parameters: `bool&, bool&` (two flags).

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | byte, initialized to zero; its purpose is not visible in the code [?] | — |

Response (at least 2 bytes required):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | current state (Fn inversion on/off) | — |
| 1 | 1 | default state | — |

Names [asm]: `feature_x40a2_fn_inversion::_get_state` @ 0x100b112d4 logs the two output bools
as `Hardware reports state=%d, default=%d` (also `Initial hardware state: current=%d, default=%d`).

## Function 1 — SetGlobalFnInversion

Before sending, `Feature::set_configured` is called; on failure the command is not sent.

Request (`operator_new(1)`):

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bool: new Fn inversion state (0/1) | — |

Response: the data is not read, only the length is checked (> 1 byte, i.e. at least 2).

## Notifications — `onUnexpectedResponse(func, swid, data)`

Handled only when `func == 1` and the data is non-empty.

| Offset | Size | Field | Byte order |
|---|---|---|---|
| 0 | 1 | bool: new Fn inversion state (`!= 0`) | — |

`swid` is stored in the event as is. The event `IIFeature40A2FnInversion::SettingChange` is generated.
