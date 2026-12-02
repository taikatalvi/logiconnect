# HID++ feature index — Logi Options+ 2.9.1013853

A total of 147 feature classes are documented (147 classes, 142 unique ids — five ids are shared by two classes each).
Format of each file: functions with request/response and notification layouts; `[?]` — not read directly in the code.
**→ [PROTOCOL.md](PROTOCOL.md) — a single consolidated reference for the whole protocol (transport + HID++ 1.0/2.0 + catalog + boundaries).**

Reference documents:
- [01-transport.md](01-transport.md) — HID++ 2.0 packet format
- [03-transport-deep.md](03-transport-deep.md) — protocol/interface enums, probe_protocol, Centurion and BLE
- [08-transport-enums.md](08-transport-enums.md) — BusType/ProtocolType/DeviceType tables, VLP probe, HID usage page → report ID → interface
- [09-transport-tail.md](09-transport-tail.md) — VLP send/reassembly, Centurion framing, BLEpp, BLE unpair detection
- [10-lighting-mapping.md](10-lighting-mapping.md) — backlight/LED settings → HID++ bytes, effect values
- [11-buttons-mapping.md](11-buttons-mapping.md) — button assignment/divert flow, button → CID, gestures, crown
- [12-pointer-mapping.md](12-pointer-mapping.md) — pointer speed → DPI, haptics waveforms
- [13-receiver-pairing.md](13-receiver-pairing.md) — receiver enumeration, Unifying and Bolt pairing
- [14-core-battery-dfu.md](14-core-battery-dfu.md) — battery status, feature flags, DFU sequence
- [15-device-backend.md](15-device-backend.md) — hidagent: direct HID++ (hidraw / hidapi), button actions via uinput / CGEvent / SendInput, settings re-applied on reconnect
- [02-feature-functions.md](02-feature-functions.md) — table of function numbers for all features
- [hidpp10.md](hidpp10.md) — HID++ 1.0 (receiver registers, pairing, DFU) with the allowed headers
- [04-ui-mapping.md](04-ui-mapping.md) — mapping of Electron UI settings to features, IPC
- [05-protobuf.md](05-protobuf.md) — the application data model (protobuf, not the wire)
- [06-windows-installer.md](06-windows-installer.md) — analysis of the Windows installer
- [07-design.md](07-design.md) — design summary: themes/palette, typography, 471 icons, assets

"Functions" — the number of distinct function numbers in the file. "Undecoded" — whether the file has a "Not decoded" section.

Bit-packed report/notification handlers (decoded by hand from machine code) that have been analyzed:
0x6100 (touchpad — 13/14-bit sign extension, NEON=shift), 0x6501 (gestures — GestureInfo 0x90,
7 branches of GestureReport, decode_field), 0x8070 (the whole payload→Report), 0x8071 (jump table
reconstructed by hand from machine code: 4 events, all → Report without field parsing), 0x1982/0x1983 (backlight),
0x1A01 (3D sensor — routing by event), 0x2202 (DPI — events 0/1, sentinel 0x8000).
The remaining `[?]` in these files are only the **names** of fields that are not in the binary (not a gap in the analysis).

## 0x00xx — root, feature set, DFU, identification, BT/pairing, accessories

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 0000 | [CenturionRoot](features/0000-CenturionRoot.md) | 0 | yes |
| 0000 | [Root](features/0000-Root.md) | 3 | yes |
| 0001 | [CenturionFeatureSet](features/0001-CenturionFeatureSet.md) | 0 | yes |
| 0001 | [FeatureSet](features/0001-FeatureSet.md) | 3 | yes |
| 0002 | [EngTest](features/0002-EngTest.md) | 3 | yes |
| 0003 | [CentPPBridge](features/0003-CentPPBridge.md) | 4 | yes |
| 0003 | [FirmwareInfo](features/0003-FirmwareInfo.md) | 11 | yes |
| 0005 | [DeviceNameType](features/0005-DeviceNameType.md) | 1 | yes |
| 0007 | [DeviceFriendlyName](features/0007-DeviceFriendlyName.md) | 3 | yes |
| 0008 | [SwitchAndKeepAlive](features/0008-SwitchAndKeepAlive.md) | 2 | yes |
| 0009 | [Subdevices](features/0009-Subdevices.md) | 3 | yes |
| 0011 | [PropertyAccess](features/0011-PropertyAccess.md) | 3 | yes |
| 0020 | [ConfigChange](features/0020-ConfigChange.md) | 1 | yes |
| 0021 | [CryptoIdentifier](features/0021-CryptoIdentifier.md) | 1 | yes |
| 00C0 | [DFUControl](features/00C0-DFUControl.md) | 1 | yes |
| 00C1 | [DFUControl](features/00C1-DFUControl.md) | 5 | yes |
| 00C2 | [DFUControl](features/00C2-DFUControl.md) | 4 | yes |
| 00C3 | [DFUControl](features/00C3-DFUControl.md) | 6 | yes |
| 00D0 | [DFU](features/00D0-DFU.md) | 2 | yes |
| 00D1 | [ResumableDFU](features/00D1-ResumableDFU.md) | 6 | yes |

## 0x01xx — Centurion (audio devices)

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 0100 | [DeviceInfo](features/0100-DeviceInfo.md) | 7 | |
| 0101 | [DeviceName](features/0101-DeviceName.md) | 3 | |
| 0102 | [Root](features/0102-Root.md) | 6 | |
| 0103 | [FeatureSet](features/0103-FeatureSet.md) | 5 | |
| 0103 | [Memfault](features/0103-Memfault.md) | 1 | yes |
| 0104 | [BatterySOC](features/0104-BatterySOC.md) | 7 | |

## 0x1xxx — battery, backlight, keys, hosts, firmware, sensors

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 0305 | [BtHostInfo](features/0305-BtHostInfo.md) | 3 | yes |
| 0309 | [LightSpeedPairing](features/0309-LightSpeedPairing.md) | 2 | |
| 030A | [BTGamingMode](features/030A-BTGamingMode.md) | 1 | |
| 0631 | [TifaDoNotDisturb](features/0631-TifaDoNotDisturb.md) | 1 | |
| 0700 | [FitsMolding](features/0700-FitsMolding.md) | 1 | |
| 0701 | [TWBudsTapControl](features/0701-TWBudsTapControl.md) | 3 | |
| 1000 | [BatteryUnifiedLevelStatus](features/1000-BatteryUnifiedLevelStatus.md) | 4 | |
| 1001 | [BatteryVoltage](features/1001-BatteryVoltage.md) | 2 | yes |
| 1004 | [UnifiedBattery](features/1004-UnifiedBattery.md) | 6 | yes |
| 1010 | [ChargingControl](features/1010-ChargingControl.md) | 1 | |
| 1300 | [LEDControl](features/1300-LEDControl.md) | 7 | |
| 1500 | [ForcePairing](features/1500-ForcePairing.md) | 2 | yes |
| 1701 | [UserActivityMonitoring](features/1701-UserActivityMonitoring.md) | 3 | |
| 1800 | [GenericTest](features/1800-GenericTest.md) | 2 | yes |
| 1801 | [ManufacturingMode](features/1801-ManufacturingMode.md) | 1 | yes |
| 1802 | [DeviceReset](features/1802-DeviceReset.md) | 0 | yes |
| 1805 | [OOBState](features/1805-OOBState.md) | 0 | yes |
| 1806 | [ConfigurableDeviceProperties](features/1806-ConfigurableDeviceProperties.md) | 3 | yes |
| 1807 | [ConfigurableProperties](features/1807-ConfigurableProperties.md) | 3 | yes |
| 1814 | [ChangeHost](features/1814-ChangeHost.md) | 3 | |
| 1815 | [HostsInfos](features/1815-HostsInfos.md) | 6 | |
| 1816 | [BleProPrepairing](features/1816-BleProPrepairing.md) | 2 | yes |
| 1890 | [RfTest](features/1890-RfTest.md) | 13 | yes |
| 1894 | [LightspeedDevicePairing](features/1894-LightspeedDevicePairing.md) | 8 | |
| 1895 | [ReceiverNotifications](features/1895-ReceiverNotifications.md) | 4 | yes |
| 18A1 | [LEDState](features/18A1-LEDState.md) | 5 | yes |
| 1981 | [KeyboardBacklight](features/1981-KeyboardBacklight.md) | 3 | |
| 1982 | [Backlight](features/1982-Backlight.md) | 10 | |
| 1983 | [KeyboardBacklight](features/1983-KeyboardBacklight.md) | 3 | |
| 1990 | [IlluminationLight](features/1990-IlluminationLight.md) | 5 | yes |
| 19B0 | [HapticFeedback](features/19B0-HapticFeedback.md) | 8 | |
| 19C0 | [ForceSensingButton](features/19C0-ForceSensingButton.md) | 8 | |
| 1A00 | [PresenterControl](features/1A00-PresenterControl.md) | 11 | |
| 1A01 | [3DSensor](features/1A01-3DSensor.md) | 11 | |
| 1B00 | [SpecialKeys](features/1B00-SpecialKeys.md) | 4 | |
| 1B03 | [SpecialKeys](features/1B03-SpecialKeys.md) | 4 | |
| 1B04 | [SpecialKeys](features/1B04-SpecialKeys.md) | 8 | yes |
| 1B06 | [SpecialKeysAndButtons](features/1B06-SpecialKeysAndButtons.md) | 8 | |
| 1B07 | [SpecialMouse](features/1B07-SpecialMouse.md) | 3 | |
| 1B10 | [ControlList](features/1B10-ControlList.md) | 8 | |
| 1BC0 | [ReportHIDUsages](features/1BC0-ReportHIDUsages.md) | 4 | yes |
| 1C00 | [PersistentRemappableAction](features/1C00-PersistentRemappableAction.md) | 7 | |
| 1D4B | [WirelessStatus](features/1D4B-WirelessStatus.md) | 3 | yes |
| 1E00 | [EnableHiddenFeatures](features/1E00-EnableHiddenFeatures.md) | 1 | yes |
| 1F1F | [FirmwareProperties](features/1F1F-FirmwareProperties.md) | 6 | yes |
| 1F1F | [FirmwareProperty](features/1F1F-FirmwareProperty.md) | 3 | yes |
| 1F20 | [ADCMeasurement](features/1F20-ADCMeasurement.md) | 3 | yes |

## 0x2xxx — mouse: wheels, DPI, tracking

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 2005 | [ButtonSwapCancel](features/2005-ButtonSwapCancel.md) | 1 | |
| 2006 | [PointerAxesOrientation](features/2006-PointerAxesOrientation.md) | 1 | |
| 2110 | [SmartShift](features/2110-SmartShift.md) | 2 | yes |
| 2111 | [SmartShiftWithTunableTorque](features/2111-SmartShiftWithTunableTorque.md) | 5 | |
| 2121 | [HiResWheel](features/2121-HiResWheel.md) | 4 | |
| 2130 | [RatchetWheel](features/2130-RatchetWheel.md) | 2 | |
| 2150 | [Thumbwheel](features/2150-Thumbwheel.md) | 7 | yes |
| 2201 | [AdjustableDPI](features/2201-AdjustableDPI.md) | 3 | |
| 2202 | [ExtendedAdjustableDPI](features/2202-ExtendedAdjustableDPI.md) | 11 | yes |
| 2205 | [PointerMotionScaling](features/2205-PointerMotionScaling.md) | 1 | |
| 2230 | [AngleSnapping](features/2230-AngleSnapping.md) | 1 | |
| 2240 | [SurfaceTuning](features/2240-SurfaceTuning.md) | 4 | yes |
| 2250 | [AnalysisMode](features/2250-AnalysisMode.md) | 5 | yes |
| 2400 | [HybridTracking](features/2400-HybridTracking.md) | 9 | yes |

## 0x4xxx — keyboard: FN, layouts, platforms, Crown

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 40A0 | [FnInversion](features/40A0-FnInversion.md) | 1 | |
| 40A2 | [FnInversion](features/40A2-FnInversion.md) | 2 | |
| 40A3 | [FnInversion](features/40A3-FnInversion.md) | 4 | |
| 4220 | [LockKeyState](features/4220-LockKeyState.md) | 1 | |
| 4303 | [LuxReport](features/4303-LuxReport.md) | 4 | |
| 4521 | [DisableKeys](features/4521-DisableKeys.md) | 1 | |
| 4522 | [DisableKeysByUsage](features/4522-DisableKeysByUsage.md) | 2 | |
| 4530 | [DualPlatform](features/4530-DualPlatform.md) | 1 | |
| 4531 | [MultiPlatform](features/4531-MultiPlatform.md) | 7 | |
| 4540 | [KBLayout](features/4540-KBLayout.md) | 1 | |
| 4600 | [Crown](features/4600-Crown.md) | 6 | yes |
| 4610 | [MultiRoller](features/4610-MultiRoller.md) | 5 | yes |

## 0x6xxx — gestures and touchpad

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 6010 | [Gestures](features/6010-Gestures.md) | 4 | |
| 6012 | [Gestures](features/6012-Gestures.md) | 4 | |
| 6100 | [TouchPadRawXY](features/6100-TouchPadRawXY.md) | 11 | yes |
| 6500 | [Gestures](features/6500-Gestures.md) | 5 | yes |
| 6501 | [Gestures](features/6501-Gestures.md) | 9 | yes |

## 0x8xxx — gaming, RGB, wheel/pedals, audio/headsets

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 8010 | [Gkey](features/8010-Gkey.md) | 1 | |
| 8020 | [Mkeys](features/8020-Mkeys.md) | 1 | |
| 8030 | [MR](features/8030-MR.md) | 1 | |
| 8040 | [BrightnessControl](features/8040-BrightnessControl.md) | 3 | yes |
| 8060 | [ReportRate](features/8060-ReportRate.md) | 1 | |
| 8061 | [ExtendedAdjustableReportRate](features/8061-ExtendedAdjustableReportRate.md) | 2 | |
| 8070 | [ColorLEDEffects](features/8070-ColorLEDEffects.md) | 7 | |
| 8071 | [RGBEffects](features/8071-RGBEffects.md) | 10 | |
| 807A | [RpmIndicator](features/807A-RpmIndicator.md) | 4 | |
| 807B | [RpmLedPattern](features/807B-RpmLedPattern.md) | 5 | |
| 8080 | [PerKeyLighting](features/8080-PerKeyLighting.md) | 5 | |
| 8081 | [PerKeyLighting](features/8081-PerKeyLighting.md) | 3 | |
| 8088 | [MultiLightbar](features/8088-MultiLightbar.md) | 2 | |
| 8090 | [ModeStatus](features/8090-ModeStatus.md) | 1 | |
| 80A3 | [LegacyAxisResponseCurve](features/80A3-LegacyAxisResponseCurve.md) | 6 | |
| 80A4 | [AxisResponseCurve](features/80A4-AxisResponseCurve.md) | 8 | |
| 80D0 | [CombinedPedals](features/80D0-CombinedPedals.md) | 1 | |
| 8100 | [OnboardProfiles](features/8100-OnboardProfiles.md) | 9 | |
| 8110 | [MouseButtonSpy](features/8110-MouseButtonSpy.md) | 1 | |
| 8111 | [LatencyMonitoring](features/8111-LatencyMonitoring.md) | 3 | |
| 8120 | [GamingAttachments](features/8120-GamingAttachments.md) | 1 | |
| 8123 | [ForceFeedback](features/8123-ForceFeedback.md) | 10 | yes |
| 8127 | [DualClutch](features/8127-DualClutch.md) | 6 | |
| 812C | [WheelCenterPosition](features/812C-WheelCenterPosition.md) | 1 | |
| 8130 | [DisplayGameData](features/8130-DisplayGameData.md) | 3 | yes |
| 8131 | [CenterSpring](features/8131-CenterSpring.md) | 1 | |
| 8132 | [AxisMapping](features/8132-AxisMapping.md) | 5 | |
| 8133 | [GlobalDamping](features/8133-GlobalDamping.md) | 1 | |
| 8134 | [BrakeForce](features/8134-BrakeForce.md) | 1 | |
| 8135 | [PedalStatus](features/8135-PedalStatus.md) | 1 | |
| 8136 | [TorqueLimit](features/8136-TorqueLimit.md) | 1 | |
| 8137 | [ConfigurationProfiles](features/8137-ConfigurationProfiles.md) | 3 | |
| 8138 | [OperatingRange](features/8138-OperatingRange.md) | 3 | |
| 8139 | [TrueForce](features/8139-TrueForce.md) | 2 | |
| 8300 | [Sidetone](features/8300-Sidetone.md) | 3 | |
| 8305 | [BassTone](features/8305-BassTone.md) | 1 | |
| 8310 | [Equalizer](features/8310-Equalizer.md) | 5 | |
| 8320 | [JackDetection](features/8320-JackDetection.md) | 2 | |
| 8330 | [MicrophonePolarPattern](features/8330-MicrophonePolarPattern.md) | 5 | |
| 8350 | [MicrophoneBlendAdjust](features/8350-MicrophoneBlendAdjust.md) | 4 | |
| 8360 | [MicrophoneHeadphoneAdjust](features/8360-MicrophoneHeadphoneAdjust.md) | 4 | |
| 8370 | [MicrophoneGainAdjust](features/8370-MicrophoneGainAdjust.md) | 4 | yes |

## 0x9xxx — sensor tests

| ID | Feature | Functions | Undecoded |
|---|---|---|---|
| 9001 | [TestPMW3816](features/9001-TestPMW3816.md) | 2 | yes |
