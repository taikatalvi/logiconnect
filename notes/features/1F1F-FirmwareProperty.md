# 0x1F1F FirmwareProperty

Class: `devio::Feature1F1FFirmwareProperty` (synchronous, but does **not** send its own HID++ commands).

> Note: feature id `0x1F1F` is shared with `Feature1F1FFirmwareProperties` (see `1F1F-FirmwareProperties.md`).
> This is a helper object that describes **one** firmware property. Commands to the device are
> sent by `FirmwareProperties`; this class only holds state and encodes/decodes
> request and response buffers. Therefore it has no function numbers (in `notes/02` all of its methods are marked `?`).

All function numbers for accessing properties are in `1F1F-FirmwareProperties.md`.

## Called codec methods (called from FirmwareProperties)

### setInfo(bool, bool, bool, Byte) — vtable +0xb0

Fills in the property metadata:
- arg1 → `this+0x90` (boolean flag) [?]
- arg2 → `this+0x91` (boolean flag, readOnly?) [?]
- arg3 → `this+0x98` (boolean flag) [?]
- arg4 (Byte): low nibble (`& 0xf`) → `this+0x94` = dataSizeInBytes; bits 4–6 (`>>4 & 7`): value 0 → int32 (`this+0x9b=1`), value 1 → float (`this+0xa8=1`).

(When called from `GetInfo`, only 3 boolean arguments are visible in the code; the fourth type/size byte is not visible in the call code [?].)

### getCurrMinMaxFromBuffer(vector) — vtable +0xb8

Reads three 4-byte fields from the passed buffer by direct dereference of `int*`
(**little-endian** on arm64):

| Sub-offset in buffer | Size | Field (int32) | Field (float) |
|---|---|---|---|
| 0 | 4 | current → `this+0x9c` | current → `this+0xac` |
| 4 | 4 | min → `this+0xa0` | min → `this+0xb0` |
| 8 | 4 | max → `this+0xa4` | max → `this+0xb4` |

For int32, min/max are initialized as `-0x80000000 / 0x7fffffff` if the flag `this+0x98` is not set.
Debug output: `printf("cmm: %d %d %d\n", current, min, max)`.

### getCurrFromBuffer(vector, offset) — vtable +0xc0

Copies 4 bytes from `buffer[offset.. offset+3]` byte by byte into `this+0x9c` (int32) or
`this+0xac` (float). The byte order is preserved as in the buffer; when read as `int32`/`float`
this is **little-endian**.

### setCurrToBuffer(vector&, offset) — vtable +0xc8

The reverse operation: writes 4 bytes of the current value (`this+0x9c` / `this+0xac`) into
`buffer[offset.. offset+3]` byte by byte (**little-endian**).

### dataSizeInBytes — vtable +0x38

Returns `this+0x94` (the low nibble from `setInfo`). Used in `onFeatureReport`
of `FirmwareProperties` to compute the record step.

## Other accessors (trivial getters/setters for fields)

- `index` `+0x18` → `this+0x8c` (short) [?]
- `name`, `setName` `+0xa8`
- `isReadOnly`, `canPersist`, `subscribed`
- `isInt32` → `this+0x9b`, `isFloat` → `this+0xa8`
- `valueInt32/minValueInt32/maxValueInt32` → `this+0x9c/0xa0/0xa4`
- `valueFloat/minValueFloat/maxValueFloat` → `this+0xac/0xb0/0xb4`
- `setValueInt32/setValueFloat`, `subscribe/unsubscribe`

## Notifications — sendNotification

`sendNotification` does not read bytes off the wire: it publishes `IIFeature1F1FFirmwareProperty::Notification`
through `Producer` (`this+8`) after the property value has been updated (usually from
`FirmwareProperties::onFeatureReport`). The notification itself has no payload from the device.

## Not decoded

- The purpose of the three boolean flags from `setInfo` (arg1/arg2/arg3) [?].
- The exact source of the data type/size byte (the fourth argument of `setInfo`) [?].
