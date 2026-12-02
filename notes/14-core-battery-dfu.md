# 14 — Core, battery and DFU: what a client needs

Summary of the 2026-12 pass over the core/info, battery and DFU feature notes. Details and evidence
are in `features/`. Markers: [code] / [asm] confirmed in the agent's code, [?] not verified.
Names marked "descriptive" are not strings from the binary.

## Feature enumeration

- **0x0000 Root GetFeature** (function 0): response byte 0 = index, byte 1 = flags, byte 2 = version.
- **0x0001 FeatureSet**: GetCount = function 0, no parameters, response byte 0 = count [asm].
  GetFeatureId = function 1, param byte 0 = index; response bytes 0–1 = feature ID (BE),
  byte 2 = flags, byte 3 = version.
- Flags byte, the same in both [asm] (from the trace varargs):

| Bit | Name |
|---|---|
| 7 | obsolete |
| 6 | swHidden |
| 5 | engineeringHidden |
| 4 | profile (read only on the Centurion++ protocol) |

- On Centurion++ (FeatureProtocol 4) one GetFeatureId response carries N records of 4 bytes
  (after a count byte), and the agent caches records 1..N-1 for the following indices.

## Battery

### 0x1004 UnifiedBattery [asm]

- GetStatus (function 1) response: byte 0 = percent; byte 1 = level bits; byte 2 = charging status;
  byte 3 = external power; byte 4 = fast charging (version ≥ 4); byte 5 = removable battery
  (version ≥ 5). Minimum length: 4 bytes (v0–3), 5 (v4), 6 (v≥5).
- Level bits (byte 1): bit 0 → 0, bit 1 → 1, bit 2 → 2, bit 3 → 3 (lowest set bit wins). The agent
  maps level 0/1/2/3 to 15/30/50/100 % and treats level 0 as "critical" (descriptive names:
  critical/low/good/full).
- Charging status: 1 = charging; 4 = error (the agent drops the reading). The agent does not
  distinguish other values [?].
- Event 0 notification: same bytes 0–5, but masked: byte 2 & 7, byte 3 & 7, byte 4 & 1, byte 5 & 1;
  no version or length check. In the notification, level falls back to 3 when bits 0–2 are clear.
- Low-battery notification in the agent: percent ≤ 30.

### 0x1001 BatteryVoltage [asm]

- Response/event: bytes 0–1 = voltage in **mV** (BE); byte 2 flags: bit 7 = charging
  (descriptive), bits 0–2 == 1 = charge complete (agent forces 100 %), bit 4 = name unknown
  (while charging it selects the normal curve), bit 3 unused.
- The agent converts the voltage to a percentage with a per-device table.

## Device info

- **0x0003 FirmwareInfo**: GetEntityCount byte 14 = capabilities. GetFwInfo byte 8: bit 0 = active,
  bit 1 = invalid, bit 2 = slot_id. Non-printable prefix/serial characters become spaces; an
  all-non-printable serial gives an empty string.
- **0x0100 DeviceInfo / 0x0101 DeviceName / 0x0104 BatterySOC**: layouts are known by offset, but
  the agent has no consumer of these features, so most field names stay [?].
- **0x0008 SwitchAndKeepAlive**: timeouts are in ms; event 0 = keep-alive timeout.

## DFU

See `features/00D0-DFU.md` and `features/00D1-ResumableDFU.md` for the full sequences. In short:

- **Enter the bootloader**, using the first DFU-control feature the device has:
  1. 0x00C1 `SetDFUControl(1,0,0,0)`;
  2. else 0x00C2 `startDFU(1,0)`;
  3. else 0x00C3 `setDfuControl(1,0)`.

  The request ends with the ASCII bytes `"DFU"`.
- **0x00D0**:
  - Send 16-byte packets.
  - Packet 0 goes with function 4 (DfuStart). Each next packet N+1 goes with function `(N+1) & 3`,
    where N is the packet number echoed in the last response or notification.
  - The status byte decides what comes next:
    - 1: send the next packet;
    - 3: wait;
    - 2, 5, 6: the entity is done → function 5 (Restart);
    - anything else: error.
- **0x00D1** (device-driven):
  - Status 1: function 1 = entity + magic string.
  - Status 2: stream the requested block with function 4, 16 raw bytes per request.
  - Status 6: send the next 16 bytes.
  - Status 4: function 3 = apply.
  - Status 0x86: re-read the status with function 2.
- **0x1701 UserActivityMonitoring** (used by the DFU driver to update while the user is idle):
  - GetCapabilities: bit 0 = customizable timeout; bytes 1–2 = default timeout.
  - SetUserIdleThreshold: [1, threshold BE], where threshold is 0 unless customizable.
  - Event 0: a nonzero value means the user is idle.
  - The units of these values are [?].
