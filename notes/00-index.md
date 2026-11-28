# Индекс фич HID++ — Logi Options+ 2.9.1013853

Всего задокументировано 147 классов фич (147 классов, 142 уникальных id — пять id делят по два класса).
Формат каждого файла: функции с раскладкой запроса/ответа и уведомлений; `[?]` — не прочитано в коде напрямую.
**→ [PROTOCOL.md](PROTOCOL.md) — единый свод всего протокола (транспорт + HID++ 1.0/2.0 + каталог + границы).**

Справочные документы:
- [01-transport.md](01-transport.md) — формат пакета HID++ 2.0
- [03-transport-deep.md](03-transport-deep.md) — enum'ы протокола/интерфейса, probe_protocol, Centurion и BLE
- [02-feature-functions.md](02-feature-functions.md) — таблица номеров функций всех фич
- [hidpp10.md](hidpp10.md) — HID++ 1.0 (регистры ресивера, pairing, DFU) с разрешёнными заголовками
- [04-ui-mapping.md](04-ui-mapping.md) — привязка настроек Electron-интерфейса к фичам, IPC
- [05-protobuf.md](05-protobuf.md) — модель данных приложения (protobuf, не провод)
- [06-windows-installer.md](06-windows-installer.md) — разбор Windows-установщика
- [07-design.md](07-design.md) — свод дизайна: темы/палитра, типографика, 471 иконка, ресурсы

«Функций» — число различающихся номеров функций в файле. «Неразобр.» — есть ли в файле раздел «Не разобрано».

Бит-паковые обработчики отчётов/уведомлений (разбор вручную по машинному коду) разобраны:
0x6100 (тачпад — знаковое расширение 13/14 бит, NEON=сдвиг), 0x6501 (жесты — GestureInfo 0x90,
7 веток GestureReport, decode_field), 0x8070 (весь payload→Report), 0x8071 (jump-таблица
восстановлена вручную из машинного кода: 4 события, все → Report без разбора полей), 0x1982/0x1983 (подсветка),
0x1A01 (3D-сенсор — маршрутизация по event), 0x2202 (DPI — события 0/1, сентинел 0x8000).
Остаток `[?]` в этих файлах — только **имена** полей, которых нет в бинарнике (не пробел анализа).

## 0x00xx — корень, набор фич, DFU, идентификация, BT/пэйринг, аксессуары

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 0000 | [CenturionRoot](features/0000-CenturionRoot.md) | 0 | да |
| 0000 | [Root](features/0000-Root.md) | 3 | да |
| 0001 | [CenturionFeatureSet](features/0001-CenturionFeatureSet.md) | 0 | да |
| 0001 | [FeatureSet](features/0001-FeatureSet.md) | 3 | да |
| 0002 | [EngTest](features/0002-EngTest.md) | 3 | да |
| 0003 | [CentPPBridge](features/0003-CentPPBridge.md) | 4 | да |
| 0003 | [FirmwareInfo](features/0003-FirmwareInfo.md) | 11 | да |
| 0005 | [DeviceNameType](features/0005-DeviceNameType.md) | 1 | да |
| 0007 | [DeviceFriendlyName](features/0007-DeviceFriendlyName.md) | 3 | да |
| 0008 | [SwitchAndKeepAlive](features/0008-SwitchAndKeepAlive.md) | 2 | да |
| 0009 | [Subdevices](features/0009-Subdevices.md) | 3 | да |
| 0011 | [PropertyAccess](features/0011-PropertyAccess.md) | 3 | да |
| 0020 | [ConfigChange](features/0020-ConfigChange.md) | 1 | да |
| 0021 | [CryptoIdentifier](features/0021-CryptoIdentifier.md) | 1 | да |
| 00C0 | [DFUControl](features/00C0-DFUControl.md) | 1 | да |
| 00C1 | [DFUControl](features/00C1-DFUControl.md) | 5 | да |
| 00C2 | [DFUControl](features/00C2-DFUControl.md) | 4 | да |
| 00C3 | [DFUControl](features/00C3-DFUControl.md) | 6 | да |
| 00D0 | [DFU](features/00D0-DFU.md) | 2 | да |
| 00D1 | [ResumableDFU](features/00D1-ResumableDFU.md) | 6 | да |

## 0x01xx — Centurion (аудиоустройства)

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 0100 | [DeviceInfo](features/0100-DeviceInfo.md) | 7 | |
| 0101 | [DeviceName](features/0101-DeviceName.md) | 3 | |
| 0102 | [Root](features/0102-Root.md) | 6 | |
| 0103 | [FeatureSet](features/0103-FeatureSet.md) | 5 | |
| 0103 | [Memfault](features/0103-Memfault.md) | 1 | да |
| 0104 | [BatterySOC](features/0104-BatterySOC.md) | 7 | |

## 0x1xxx — батарея, подсветка, клавиши, хосты, прошивка, датчики

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 0305 | [BtHostInfo](features/0305-BtHostInfo.md) | 3 | да |
| 0309 | [LightSpeedPairing](features/0309-LightSpeedPairing.md) | 2 | |
| 030A | [BTGamingMode](features/030A-BTGamingMode.md) | 1 | |
| 0631 | [TifaDoNotDisturb](features/0631-TifaDoNotDisturb.md) | 1 | |
| 0700 | [FitsMolding](features/0700-FitsMolding.md) | 1 | |
| 0701 | [TWBudsTapControl](features/0701-TWBudsTapControl.md) | 3 | |
| 1000 | [BatteryUnifiedLevelStatus](features/1000-BatteryUnifiedLevelStatus.md) | 4 | |
| 1001 | [BatteryVoltage](features/1001-BatteryVoltage.md) | 2 | да |
| 1004 | [UnifiedBattery](features/1004-UnifiedBattery.md) | 6 | да |
| 1010 | [ChargingControl](features/1010-ChargingControl.md) | 1 | |
| 1300 | [LEDControl](features/1300-LEDControl.md) | 7 | |
| 1500 | [ForcePairing](features/1500-ForcePairing.md) | 2 | да |
| 1701 | [UserActivityMonitoring](features/1701-UserActivityMonitoring.md) | 3 | |
| 1800 | [GenericTest](features/1800-GenericTest.md) | 2 | да |
| 1801 | [ManufacturingMode](features/1801-ManufacturingMode.md) | 1 | да |
| 1802 | [DeviceReset](features/1802-DeviceReset.md) | 0 | да |
| 1805 | [OOBState](features/1805-OOBState.md) | 0 | да |
| 1806 | [ConfigurableDeviceProperties](features/1806-ConfigurableDeviceProperties.md) | 3 | да |
| 1807 | [ConfigurableProperties](features/1807-ConfigurableProperties.md) | 3 | да |
| 1814 | [ChangeHost](features/1814-ChangeHost.md) | 3 | |
| 1815 | [HostsInfos](features/1815-HostsInfos.md) | 6 | |
| 1816 | [BleProPrepairing](features/1816-BleProPrepairing.md) | 2 | да |
| 1890 | [RfTest](features/1890-RfTest.md) | 13 | да |
| 1894 | [LightspeedDevicePairing](features/1894-LightspeedDevicePairing.md) | 8 | |
| 1895 | [ReceiverNotifications](features/1895-ReceiverNotifications.md) | 4 | да |
| 18A1 | [LEDState](features/18A1-LEDState.md) | 5 | да |
| 1981 | [KeyboardBacklight](features/1981-KeyboardBacklight.md) | 3 | |
| 1982 | [Backlight](features/1982-Backlight.md) | 10 | |
| 1983 | [KeyboardBacklight](features/1983-KeyboardBacklight.md) | 3 | |
| 1990 | [IlluminationLight](features/1990-IlluminationLight.md) | 5 | да |
| 19B0 | [HapticFeedback](features/19B0-HapticFeedback.md) | 8 | |
| 19C0 | [ForceSensingButton](features/19C0-ForceSensingButton.md) | 8 | |
| 1A00 | [PresenterControl](features/1A00-PresenterControl.md) | 11 | |
| 1A01 | [3DSensor](features/1A01-3DSensor.md) | 11 | |
| 1B00 | [SpecialKeys](features/1B00-SpecialKeys.md) | 4 | |
| 1B03 | [SpecialKeys](features/1B03-SpecialKeys.md) | 4 | |
| 1B04 | [SpecialKeys](features/1B04-SpecialKeys.md) | 8 | да |
| 1B06 | [SpecialKeysAndButtons](features/1B06-SpecialKeysAndButtons.md) | 8 | |
| 1B07 | [SpecialMouse](features/1B07-SpecialMouse.md) | 3 | |
| 1B10 | [ControlList](features/1B10-ControlList.md) | 8 | |
| 1BC0 | [ReportHIDUsages](features/1BC0-ReportHIDUsages.md) | 4 | да |
| 1C00 | [PersistentRemappableAction](features/1C00-PersistentRemappableAction.md) | 7 | |
| 1D4B | [WirelessStatus](features/1D4B-WirelessStatus.md) | 3 | да |
| 1E00 | [EnableHiddenFeatures](features/1E00-EnableHiddenFeatures.md) | 1 | да |
| 1F1F | [FirmwareProperties](features/1F1F-FirmwareProperties.md) | 6 | да |
| 1F1F | [FirmwareProperty](features/1F1F-FirmwareProperty.md) | 3 | да |
| 1F20 | [ADCMeasurement](features/1F20-ADCMeasurement.md) | 3 | да |

## 0x2xxx — мышь: колёса, DPI, трекинг

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 2005 | [ButtonSwapCancel](features/2005-ButtonSwapCancel.md) | 1 | |
| 2006 | [PointerAxesOrientation](features/2006-PointerAxesOrientation.md) | 1 | |
| 2110 | [SmartShift](features/2110-SmartShift.md) | 2 | да |
| 2111 | [SmartShiftWithTunableTorque](features/2111-SmartShiftWithTunableTorque.md) | 5 | |
| 2121 | [HiResWheel](features/2121-HiResWheel.md) | 4 | |
| 2130 | [RatchetWheel](features/2130-RatchetWheel.md) | 2 | |
| 2150 | [Thumbwheel](features/2150-Thumbwheel.md) | 7 | да |
| 2201 | [AdjustableDPI](features/2201-AdjustableDPI.md) | 3 | |
| 2202 | [ExtendedAdjustableDPI](features/2202-ExtendedAdjustableDPI.md) | 11 | да |
| 2205 | [PointerMotionScaling](features/2205-PointerMotionScaling.md) | 1 | |
| 2230 | [AngleSnapping](features/2230-AngleSnapping.md) | 1 | |
| 2240 | [SurfaceTuning](features/2240-SurfaceTuning.md) | 4 | да |
| 2250 | [AnalysisMode](features/2250-AnalysisMode.md) | 5 | да |
| 2400 | [HybridTracking](features/2400-HybridTracking.md) | 9 | да |

## 0x4xxx — клавиатура: FN, раскладки, платформы, Crown

| ID | Фича | Функций | Неразобр. |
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
| 4600 | [Crown](features/4600-Crown.md) | 6 | да |
| 4610 | [MultiRoller](features/4610-MultiRoller.md) | 5 | да |

## 0x6xxx — жесты и тачпад

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 6010 | [Gestures](features/6010-Gestures.md) | 4 | |
| 6012 | [Gestures](features/6012-Gestures.md) | 4 | |
| 6100 | [TouchPadRawXY](features/6100-TouchPadRawXY.md) | 11 | да |
| 6500 | [Gestures](features/6500-Gestures.md) | 5 | да |
| 6501 | [Gestures](features/6501-Gestures.md) | 9 | да |

## 0x8xxx — гейминг, RGB, руль/педали, аудио/гарнитуры

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 8010 | [Gkey](features/8010-Gkey.md) | 1 | |
| 8020 | [Mkeys](features/8020-Mkeys.md) | 1 | |
| 8030 | [MR](features/8030-MR.md) | 1 | |
| 8040 | [BrightnessControl](features/8040-BrightnessControl.md) | 3 | да |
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
| 8123 | [ForceFeedback](features/8123-ForceFeedback.md) | 10 | да |
| 8127 | [DualClutch](features/8127-DualClutch.md) | 6 | |
| 812C | [WheelCenterPosition](features/812C-WheelCenterPosition.md) | 1 | |
| 8130 | [DisplayGameData](features/8130-DisplayGameData.md) | 3 | да |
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
| 8370 | [MicrophoneGainAdjust](features/8370-MicrophoneGainAdjust.md) | 4 | да |

## 0x9xxx — тесты сенсора

| ID | Фича | Функций | Неразобр. |
|---|---|---|---|
| 9001 | [TestPMW3816](features/9001-TestPMW3816.md) | 2 | да |
