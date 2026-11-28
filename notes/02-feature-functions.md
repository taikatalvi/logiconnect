# HID++ function numbers by feature

Extracted automatically from the code of the Options+ 2.9.1013853 agent.
The number is the value that goes into the high 4 bits of byte 3 of the command.
`?` — the number was not found automatically.
Event handlers (`on…`) are not included in the table.

Based on the per-feature analysis (`features/*.md`), the `| ? |` rows are **not gaps in the protocol**,
but client-side entities that do not send a HID++ function of their own: wrappers over another method
(e.g. `SetKeyColors`→func 3, `ResetAllCidReportSettings`→func 5), response parsers and
formatters (`Decode*`, `*FromBytes`, `Format*`), aggregators (`GetAll`, `GetIdentifier`
sends two functions in a row) and local cache getters (`isLockOpen`). Specifics for each are in
the file of the corresponding feature. The only correction to the table itself after cross-checking: `0x6501`
function 2 is `EnableNow`, and `IsEnabled` is function 1 (an auto-extraction error, fixed).

## 0x0000 Root

| Function | Method |
|---|---|
| 0 | `GetFeature` |
| 1 | `GetProtocolVersion`, `Ping`, `TargetSw`, `TestPingWithMerge` |

## 0x0001 FeatureSet

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetFeatureId` |
| ? | `GetFeatureID` |

## 0x0002 EngTest

| Function | Method |
|---|---|
| 0 | `sendTestCommand` |

## 0x0003 CentPPBridge

| Function | Method |
|---|---|
| 0 | `getConnectionInfo` |
| 1 | `sendFragment` |
| ? | `announceDeviceChanges`, `enableHub` |

## 0x0003 FirmwareInfo

| Function | Method |
|---|---|
| 0 | `GetEntityCount` |
| 1 | `GetFwInfo` |
| 2 | `GetDeviceSerialNumber` |
| ? | `DecodeFwEntityCountResponse`, `DecodeFwInfo`, `FindFwInfo`, `FormatFwVersion`, `FwInfoString`, `GetExtendedModelId`, `GetFullModelId`, `GetFwFormattedVersion`, `GetFwInfoString`, `GetFwVersionInfo`, `GetModelId`, `StringFromFwInfoResponse`, `convertToBCDIfNeeded`, `decodeSerialNumber`, `toBCDString` |

## 0x0005 DeviceNameType

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetDeviceName` |
| 2 | `GetDeviceType` |

## 0x0007 DeviceFriendlyName

| Function | Method |
|---|---|
| 0 | `GetFriendlyNameLen` |
| 4 | `ResetFriendlyName` |
| ? | `GetDefaultFriendlyName`, `GetFriendlyName`, `GetNameHelper`, `SetFriendlyName` |

## 0x0008 SwitchAndKeepAlive

| Function | Method |
|---|---|
| 0 | `getTimeoutRange` |
| 1 | `keepAlive` |
| 2 | `terminate` |

## 0x0009 Subdevices

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getSubdeviceInfo` |
| 2 | `discover`, `discover_async` |
| ? | `disable_hub`, `enable_hub` |

## 0x0011 PropertyAccess

| Function | Method |
|---|---|
| 0 | `getPropertyInfo` |
| 1 | `selectProperty` |
| 2 | `readProperty` |

## 0x0020 ConfigChange

| Function | Method |
|---|---|
| 0 | `GetConfigurationCookie`, `GetCookie` |
| 1 | `SetComplete`, `SetConfigurationComplete` |

## 0x0021 CryptoIdentifier

| Function | Method |
|---|---|
| 0 | `GetIdentifier` |
| 1 | `GetIdentifier` |
| 2 | `RegenerateIdentifier` |

## 0x00C0 DFUControl

| Function | Method |
|---|---|
| 0 | `SetDFUMode` |

## 0x00C1 DFUControl

| Function | Method |
|---|---|
| 0 | `GetDFUControl` |
| 1 | `SetDFUControl` |

## 0x00C2 DFUControl

| Function | Method |
|---|---|
| 0 | `getDFUStatus` |
| 1 | `startDFU` |

## 0x00C3 DFUControl

| Function | Method |
|---|---|
| 0 | `getDfuControl` |
| 1 | `setDfuControl` |
| ? | `setDfuControlHelper` |

## 0x00D0 DFU

| Function | Method |
|---|---|
| 4 | `DfuStart` |
| ? | `DFUSendPacket`, `DFUSendPacketAsync`, `DFUSendPacketAsync_WithResult`, `DfuCmdData`, `DfuCmdData0`, `DfuCmdData1`, `DfuCmdData2`, `DfuCmdData3`, `Restart`, `RestartAsync` |

## 0x00D1 ResumableDFU

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| ? | `ApplyDfu`, `CreateDfuStatusData`, `GetDfuStatus`, `SendStatusCommand`, `StartDfu`, `TransferDfuData` |

## 0x0100 DeviceInfo

| Function | Method |
|---|---|
| 0 | `getHardwareInfo` |
| 1 | `getFirmwareVersion` |
| 2 | `getSerialNumber` |
| 3 | `getUpTime` |
| 4 | `factoryReset` |

## 0x0101 DeviceName

| Function | Method |
|---|---|
| 0 | `getName` |
| 1 | `setName` |
| 2 | `getDefaultName` |
| 3 | `getMaxLength` |

## 0x0102 Root

| Function | Method |
|---|---|
| 0 | `GetFeature` |
| 1 | `ProtocolCapabilities` |
| 2 | `Ping` |

## 0x0103 FeatureSet

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetFeatureId` |
| 2 | `GetAllFeatureIds` |

## 0x0103 Memfault

| Function | Method |
|---|---|
| 0 | `getSubmoduleInfo` |
| 1 | `getMemfaultChunks` |

## 0x0104 BatterySOC

| Function | Method |
|---|---|
| 0 | `getBatteryStatus` |
| 1 | `getVoltageInfo` |

## 0x0305 BtHostInfo

| Function | Method |
|---|---|
| 0 | `getConnectedDeviceNum` |
| 1 | `getConnectedDeviceAddress` |
| 2 | `getConnectedDeviceName` |

## 0x0309 LightSpeedPairing

| Function | Method |
|---|---|
| 0 | `startPairing` |
| 1 | `stopPairing` |
| 2 | `getConnectionStatus` |
| 3 | `getLastConnectedDeviceSerialNum` |

## 0x030A BTGamingMode

| Function | Method |
|---|---|
| 0 | `getGamingMode` |
| 1 | `setGamingMode` |

## 0x0631 TifaDoNotDisturb

| Function | Method |
|---|---|
| 0 | `getDoNotDisturbState` |
| 1 | `setDoNotDisturbState` |

## 0x0700 FitsMolding

| Function | Method |
|---|---|
| 0 | `SetMoldingPrepMode`, `StartMolding` |
| 1 | `GetMoldingPrepMode` |

## 0x0701 TWBudsTapControl

| Function | Method |
|---|---|
| 0 | `setTapState` |
| 1 | `getTapState` |
| 2 | `setTapUserAction` |
| 3 | `getTapUserAction` |
| 4 | `setTapSensitivity` |
| 5 | `getTapSensitivity` |

## 0x1000 BatteryUnifiedLeveStatus

| Function | Method |
|---|---|
| 0 | `GetBatteryLevelStatus` |
| 1 | `GetBatteryCapability` |

## 0x1001 BatteryVoltage

| Function | Method |
|---|---|
| 0 | `getBatteryInfo` |
| 1 | `showBatteryStatus` |

## 0x1004 UnifiedBattery

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `GetStatus` |
| 2 | `ShowBatteryStatus` |

## 0x1010 ChargingControl

| Function | Method |
|---|---|
| 0 | `GetChargingControlMode` |
| 1 | `SetChargingControlMode` |

## 0x1300 LEDControl

| Function | Method |
|---|---|
| 0 | `GetLEDCount` |
| 1 | `GetLEDInfo` |
| 2 | `HasSWControl` |
| 3 | `SetSWControl` |
| 4 | `GetLEDState`, `GetLEDStateAdditionalInfo` |
| 5 | `SetLEDState`, `SetLEDState_Async` |
| 6 | `GetNvConfig` |
| 7 | `SetNvConfig` |

## 0x1500 ForcePairing

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `setForcePairing` |

## 0x1701 UserActivityMonitoring

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `SetUserIdleThreshold` |
| 2 | `GetUserActivityStatus` |

## 0x1800 GenericTest

| Function | Method |
|---|---|
| 0 | `sendCommand` |

## 0x1801 ManufacturingMode

| Function | Method |
|---|---|
| ? | `sendCommand` |

## 0x1802 DeviceReset

| Function | Method |
|---|---|
| 0 | `forceDeviceReset` |

## 0x1805 OOBState

| Function | Method |
|---|---|
| 0 | `SetOobState` |

## 0x1806 ConfigurableDeviceProperties

| Function | Method |
|---|---|
| 0 | `getDeviceNameMaxCount` |
| 1 | `setDeviceName` |
| 2 | `setDeviceNameCommit` |
| 3 | `setDeviceProperties` |
| 4 | `setDevicePropertiesV5` |
| 5 | `getDeviceProperties` |

## 0x1807 ConfigurableProperties

| Function | Method |
|---|---|
| 0 | `getPropertyInfo` |
| 1 | `selectProperty` |
| 2 | `readProperty` |
| 3 | `writeProperty` |
| 4 | `deleteProperty` |

## 0x1814 ChangeHost

| Function | Method |
|---|---|
| 0 | `GetHostInfo` |
| 1 | `SetCurrentHost` |
| 2 | `GetCookies` |
| 3 | `SetCookie` |
| 4 | `GetCapabilities` |

## 0x1815 HostsInfos

| Function | Method |
|---|---|
| 0 | `GetFeatureInfos` |
| 1 | `GetHostInfos` |
| 2 | `GetHostDescriptor` |
| 3 | `GetHostFriendlyName` |
| 4 | `SetHostFriendlyName` |
| 5 | `MoveHost` |
| 6 | `DeleteHost` |
| 7 | `GetHostOSVersion` |
| 8 | `SetHostOSVersion` |

## 0x1816 BleProPrepairing

| Function | Method |
|---|---|
| 0 | `PrepairingManagement` |
| 1 | `SetLTK` |
| 2 | `SetIRKRemote` |
| 3 | `SetIRKLocal` |
| 4 | `SetCSRKRemote` |
| 5 | `SetCSRKLocal` |
| 6 | `SetPrepairingData` |
| 7 | `GetPrepairingData` |

## 0x1890 RfTest

| Function | Method |
|---|---|
| 0 | `RFSendPeriodicMsg` |
| 1 | `RFTxCW` |
| 2 | `RFRxContinuous` |
| 3 | `SetRfTxCWSweep` |
| 4 | `SetRfRxContinuousSweep` |
| 5 | `RFSendPeriodicMsgNoAck` |
| 6 | `RFReceivePeriodicMsg` |
| 7 | `RFSendPeriodicFullyDutyMsg` |

## 0x1894 LightspeedDevicePairing

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getReceiverInfo` |
| 2 | `openLock` |
| 3 | `closeLock` |
| 4 | `unPairDevice` |
| 5 | `getDeviceName` |
| 6 | `getDevicePairingInfo` |
| 7 | `getDeviceExtendedPairingInfo` |
| ? | `isLockOpen` |

## 0x1895 ReceiverNotifications

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getConnectionState` |
| 2 | `fakeDeviceArrival` |
| 3 | `getHidppReporting` |
| 4 | `_setHidppReporting` |
| 5 | `getRSSI` |
| ? | `_updateInternalFlags`, `disableReceiver`, `enableReceiver`, `ensureWirelessNotificationsEnabled`, `enumerate`, `isReceiverEnabled`, `updateHidppReportingByFlags` |

## 0x18A1 LEDState

| Function | Method |
|---|---|
| 0 | `GetLEDList` |
| 1 | `GetLEDTestMode` |
| 2 | `SetLEDTestMode` |

## 0x1981 KeyboardBacklight

| Function | Method |
|---|---|
| 0 | `GetBacklightDuration` |
| 1 | `SetBacklightDuration` |

## 0x1982 Backlight

| Function | Method |
|---|---|
| 0 | `GetBacklightConfig` |
| 1 | `SetBacklightConfig` |
| 2 | `GetBacklightInfo` |
| 3 | `SetBacklightEffect` |

## 0x1983 KeyboardBacklight

| Function | Method |
|---|---|
| 0 | `GetBacklightCapabilities` |
| 1 | `GetBacklightConfig` |
| 2 | `SetBacklightConfig` |
| 3 | `GetBacklightInfo` |

## 0x1990 IlluminationLight

| Function | Method |
|---|---|
| 0 | `GetIllumination` |
| 1 | `SetIllumination` |
| 3 | `GetBrightness` |
| 4 | `SetBrightness` |
| 6 | `ResetBrightnessLevels` |
| 8 | `GetColorTemperature` |
| 9 | `SetColorTemperature` |
| 11 | `ResetColorTemperatureLevels` |
| 12 | `GetBrightnessEffectiveMax` |
| ? | `GetBrightnessInfo`, `GetBrightnessLevels`, `GetColorTemperatureInfo`, `GetColorTemperatureLevels`, `SetBrightnessLevels`, `SetColorTemperatureLevels`, `getControlInfo`, `getControlLevels`, `setControlLevels` |

## 0x19B0 HapticFeedback

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getHapticConfig` |
| 2 | `setHapticConfig` |
| 3 | `getHapticInfo` |
| 4 | `playHapticWaveForm` |
| 5 | `stopHapticWaveForm` |
| 6 | `getPlayingWaveForm` |

## 0x19C0 ForceSensingButton

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getButtonCapabilities` |
| 2 | `getButtonConfig` |
| 3 | `setButtonconfig` |
| 4 | `resetButtonConfig` |
| 5 | `getLayerConfig` |
| 6 | `setLayerConfig` |

## 0x1A00 PresenterControl

| Function | Method |
|---|---|
| 0 | `GetFeatureInfo` |
| 1 | `Vibrate` |
| 2 | `SetPresenterSettings` |
| 3 | `GetPresenterSettings` |

## 0x1A01 3DSensor

| Function | Method |
|---|---|
| 0 | `SetParameters` |
| 1 | `GetParameters` |
| 2 | `GetNumOfModes` |
| 3 | `SetMode` |
| 4 | `Get3DSensorState` |

## 0x1B00 SpecialKeys

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetCtrlIdInfo` |

## 0x1B03 SpecialKeys

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetCtrlIdInfo` |
| 4 | `GetCtrlIdReporting` |
| 5 | `SetCtrlIdReporting` |

## 0x1B04 SpecialKeys

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetCtrlIdInfo` |
| 2 | `GetCtrlIdReporting` |
| 3 | `SetCtrlIdReportingAsync` |
| 4 | `GetCapabilities` |
| 5 | `ResetAllCidReportSettingsAsync` |
| ? | `ResetAllCidReportSettings`, `SetCtrlIdReporting` |

## 0x1B06 SpecialKeysAndButtons

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getCIDReporting` |
| 2 | `setCIDReporting` |
| 3 | `getRemap` |
| 4 | `setRemap` |

## 0x1B07 SpecialMouse

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `GetSupportedCIDList` |
| 2 | `SetMouseReporting` |
| 3 | `GetMouseReporting` |

## 0x1B10 ControlList

| Function | Method |
|---|---|
| 0 | `getCount` |
| 1 | `getControlList` |

## 0x1BC0 ReportHIDUsages

| Function | Method |
|---|---|
| 1 | `reportUsages` |
| 2 | `resetAllUsages` |
| ? | `getInfo` |

## 0x1C00 PersistentRemappableAction

| Function | Method |
|---|---|
| 0 | `getFeatureInfo` |
| 1 | `getCount` |
| 2 | `getCidInfo` |
| 3 | `getPersistentAction` |
| 4 | `setPersistentAction` |
| 5 | `resetPersistentAction` |
| 6 | `resetToFactorySettings` |

## 0x1E00 EnableHiddenFeatures

| Function | Method |
|---|---|
| 0 | `GetEnableHiddenFeatures` |
| 1 | `SetEnableHiddenFeatures` |

## 0x1F1F FirmwareProperties

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetInfo` |
| 2 | `GetName` |
| 3 | `GetValue` |
| 4 | `SetValue` |
| 5 | `Subscribe` |
| 6 | `Unsubscribe` |
| ? | `GetAll`, `GetPropertyAt`, `GetPropertyCount` |

## 0x1F1F FirmwareProperty

| Function | Method |
|---|---|
| ? | `canPersist`, `dataSizeInBytes`, `getCurrFromBuffer`, `getCurrMinMaxFromBuffer`, `index`, `isFloat`, `isInt32`, `isReadOnly`, `maxValueFloat`, `maxValueInt32`, `minValueFloat`, `minValueInt32`, `name`, `sendNotification`, `setCurrToBuffer`, `setInfo`, `setName`, `setValueFloat`, `setValueInt32`, `subscribe`, `subscribed`, `unsubscribe`, `valueFloat`, `valueInt32` |

## 0x1F20 ADCMeasurement

| Function | Method |
|---|---|
| 0 | `GetDeviceState` |
| 1 | `GetNvSleepTimeout` |
| 2 | `SetNvSleepTimeout` |
| 3 | `GetExtendedSettings` |
| 4 | `SetExtendedSetting` |
| ? | `hasExtendedSettings` |

## 0x2005 ButtonSwapCancel

| Function | Method |
|---|---|
| 0 | `GetSwapMode` |
| 1 | `SetSwapMode` |

## 0x2006 PointerAxesOrientation

| Function | Method |
|---|---|
| 0 | `GetOrientation` |
| 1 | `SetOrientation` |

## 0x2110 SmartShift

| Function | Method |
|---|---|
| 0 | `GetRatchetControlMode` |
| ? | `GetCapabilities`, `SetRatchetControlMode` |

## 0x2111 SmartShiftWithTunableTorque

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `GetRatchetControlMode` |
| 2 | `SetRatchetControlMode` |

## 0x2121 HiResWheel

| Function | Method |
|---|---|
| 0 | `GetWheelCapability` |
| 1 | `GetWheelMode` |
| 2 | `Reset`, `SetWheelMode` |
| 3 | `GetRatchetSwitchState` |
| 4 | `GetAnalyticsData` |

## 0x2130 RatchetWheel

| Function | Method |
|---|---|
| 0 | `GetWheelMode` |
| 1 | `Reset`, `SetWheelMode` |

## 0x2150 Thumbwheel

| Function | Method |
|---|---|
| 0 | `GetThumbwheelInfo` |
| 1 | `GetThumbwheelStatus` |
| 2 | `SetThumbwheelReporting` |

## 0x2201 AdjustableDPI

| Function | Method |
|---|---|
| 0 | `GetSensorCount` |
| 1 | `GetSensorDPIList` |
| 2 | `GetDefaultDPI`, `GetSensorDPI` |
| 3 | `SetSensorDPI` |
| ? | `SetSensorDPIwithClamping` |

## 0x2202 ExtendedAdjustableDPI

| Function | Method |
|---|---|
| 0 | `GetSensorCount` |
| 1 | `GetSensorCapabilities` |
| 2 | `GetSensorDpiRanges` |
| 3 | `GetSensorDpiList` |
| 4 | `GetSensorLodList` |
| 5 | `GetSensorDpiParameters` |
| 6 | `SetSensorDpiParameters` |
| 7 | `ShowSensorDpiStatus` |
| 8 | `GetDpiCalibrationInfo` |
| 9 | `StartDpiCalibration` |
| 10 | `SetDpiCalibration` |

## 0x2205 PointerMotionScaling

| Function | Method |
|---|---|
| 0 | `GetPointerScalingValue` |
| 1 | `SetPointerScalingValue` |

## 0x2230 AngleSnapping

| Function | Method |
|---|---|
| 0 | `GetAngleSnapping` |
| 1 | `SetAngleSnapping` |

## 0x2240 SurfaceTuning

| Function | Method |
|---|---|
| 0 | `GetCalibrationData` |
| 1 | `SetCalibrationData` |
| 2 | `InitializeCalibration` |
| 3 | `CalibrateShutter` |
| 4 | `CalibrateSqual` |
| 5 | `StopCalibration` |
| 6 | `ExitCalibrationMode` |

## 0x2250 AnalysisMode

| Function | Method |
|---|---|
| 0 | `getAnalysisMode` |
| 1 | `setAnalysisMode` |
| 2 | `getAnalysisData` |

## 0x2400 HybridTracking

| Function | Method |
|---|---|
| 0 | `IsHybridEngineEnabled` |
| 1 | `EnableHybridEngine` |
| 2 | `GetHybridReportingMode` |
| 3 | `SetHybridReportingMode` |
| ? | `speedReport` |

## 0x40A0 FnInversion

| Function | Method |
|---|---|
| 0 | `GetGlobalFnInversion` |
| 1 | `SetGlobalFnInversion` |

## 0x40A2 FnInversion

| Function | Method |
|---|---|
| 0 | `GetGlobalFnInversion` |
| 1 | `SetGlobalFnInversion` |

## 0x40A3 FnInversion

| Function | Method |
|---|---|
| 0 | `GetGlobalFnInversion` |
| 1 | `SetGlobalFnInversion` |

## 0x4220 LockKeyState

| Function | Method |
|---|---|
| 0 | `GetLockState` |

## 0x4303 LuxReport

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `requestLightMeasurements` |

## 0x4521 DisableKeys

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `GetDisabledKeys` |
| 2 | `SetDisabledKeys` |

## 0x4522 DisableKeysByUsage

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `DisableKeys` |
| 2 | `EnableKeys` |
| 3 | `EnableAllKeys` |

## 0x4530 DualPlatform

| Function | Method |
|---|---|
| 0 | `GetPlatform` |
| 1 | `SetPlatform` |

## 0x4531 MultiPlatform

| Function | Method |
|---|---|
| 0 | `GetFeatureInfos` |
| 1 | `GetPlatformDescriptor` |
| 2 | `GetHostPlatform` |
| 3 | `setHostPlatform` |

## 0x4540 KBLayout

| Function | Method |
|---|---|
| 0 | `GetKeyboardLayout` |

## 0x4600 Crown

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetMode` |
| 2 | `SetMode` |

## 0x4610 MultiRoller

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getRollerCapabilities` |
| 2 | `getMode` |
| 3 | `setMode` |
| 4 | `getRollerSettings` |
| 5 | `setRollerSettings` |

## 0x6010 Gestures

| Function | Method |
|---|---|
| 0 | `GetTouchpadFWItems` |
| 1 | `SetTouchpadFWItems` |

## 0x6012 Gestures

| Function | Method |
|---|---|
| 0 | `GetTouchpadWin8FWItems` |
| 1 | `SetTouchpadWin8FWItems` |

## 0x6100 TouchPadRawXY

| Function | Method |
|---|---|
| 0 | `GetTouchPadInfo` |
| 1 | `GetRawReportState` |
| 2 | `SetRawReportStateNow` |
| 3 | `GetGesturesHandlingOutput` |
| 4 | `SetGesturesHandlingOutput` |
| ? | `SetRawReportState` |

## 0x6500 Gestures

| Function | Method |
|---|---|
| 0 | `GetGestureCount` |
| 1 | `GetGestureIDInfo` |
| 2 | `IsEnabled` |
| 3 | `Enable` |
| 4 | `GetGestureParam` |
| ? | `SetGestureParam`, `handleRotateEvent`, `handleScrollEvent`, `handleSwipeEvent`, `handleTapEvent`, `handleZoomEvent` |

## 0x6501 Gestures

| Function | Method |
|---|---|
| 0 | `read_descriptor` |
| 1 | `IsEnabled` |
| 2 | `EnableNow` |
| 3 | `IsDiverted` |
| 4 | `DivertNow` |
| 5 | `GetSpec` |
| 6 | `ParamDefault` |
| 7 | `GetParam` |
| 8 | `SetParamNow` |
| ? | `Divert`, `Enable`, `GetDivertFieldWidths`, `GetGestureInfo`, `GetRawDescriptor`, `GroupClose`, `GroupGetParam`, `GroupGetSpec`, `GroupIsDiverted`, `GroupIsEnabled`, `GroupOpen`, `GroupParamDefault`, `SendReport`, `SetParam`, `clear_modifiers`, `copy_modifiers`, `decode_field`, `save_gesture`, `validate_group`, `width_of_field` |

## 0x8010 Gkey

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `GetPhysicalLayout` |
| 2 | `EnableSoftwareControl` |

## 0x8020 Mkeys

| Function | Method |
|---|---|
| 0 | `GetCount` |
| 1 | `SetMkeyLED` |

## 0x8030 MR

| Function | Method |
|---|---|
| 0 | `SetLED` |

## 0x8040 BrightnessControl

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getBrightness` |
| 2 | `setBrightness` |
| 3 | `getIllumination` |
| 4 | `setIllumination` |

## 0x8060 ReportRate

| Function | Method |
|---|---|
| 0 | `GetReportRateList` |
| 1 | `GetReportRate` |
| 2 | `SetReportRate` |

## 0x8061 ExtendedAdjustableReportRate

| Function | Method |
|---|---|
| 0 | `GetDeviceCapabilities` |
| 1 | `GetActualReportRateList` |
| 2 | `GetReportRate` |
| 3 | `SetReportRate` |

## 0x8070 ColorLEDEffects

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetZoneInfo` |
| 2 | `GetZoneEffectInfo` |
| 3 | `SetZoneEffectByIndex`, `SetZoneEffectByIndexAsync` |
| 4 | `GetNvConfig` |
| 5 | `SetNvConfig` |
| 6 | `GetLEDBinInfo` |
| 7 | `GetSWControl` |
| 8 | `SetSWControl` |
| 9 | `GetEffectSettings` |
| 10 | `ClearEffectSettings` |
| 11 | `SetCyclingSense` |
| 12 | `GetCurrentColor` |
| 13 | `SynchronizeEffect` |
| 14 | `GetZoneEffect` |
| ? | `SetEffect`, `SetZoneEffect`, `SetZoneEffectAsync`, `enumerateZones`, `isVersion1OrLater` |

## 0x8071 RGBEffects

| Function | Method |
|---|---|
| 0 | `GetEffectInfo`, `GetEffectSpecificInfo`, `GetInfo`, `GetRgbClusterInfo` |
| 1 | `SetEffectByIndex`, `SetEffectByIndex_Async` |
| 2 | `SetMultiLedRgbClusterPattern` |
| 3 | `GetNvConfig`, `SetNvConfig` |
| 4 | `GetLEDBinInfo` |
| 5 | `GetSWControl`, `SetSWControl` |
| 6 | `SynchronizeEffect` |
| 7 | `GetRgbPowerModeConfig`, `SetRgbPowerModeConfig` |
| 8 | `GetRgbPowerMode`, `SetRgbPowerMode` |
| 9 | `Shutdown` |
| 10 | `GetRateRestrictions` |

## 0x807A RpmIndicator

| Function | Method |
|---|---|
| 0 | `GetInfo`, `GetModeInfo` |
| 1 | `GetModeInfo` |
| 2 | `GetMode` |
| 3 | `SetMode` |
| 4 | `GetLedColor` |
| 5 | `SetLedColor` |
| 6 | `SetRpm` |
| 7 | `GetRpm` |

## 0x807B RpmLedPattern

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetPatternColors` |
| 2 | `SetPatternColors` |
| 3 | `GetPatternName` |
| 4 | `SetPatternName` |

## 0x8080 PerKeyLighting

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetKeyTypeInfo` |
| 2 | `GetKeyColors` |
| 3 | `SetKeyColorsAsync` |
| 4 | `SetAllKeysToColor`, `SetAllKeysToColorAsync` |
| 5 | `FlushAsync`, `FlushLEDS` |
| ? | `SetKeyColors`, `c330Fix` |

## 0x8081 PerKeyLighting

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `SetIndividualRgbZones`, `SetIndividualRgbZones_Async` |
| 2 | `SetConsecutiveRgbZones`, `SetConsecutiveRgbZones_Async` |
| 3 | `SetConsecutiveRgbZonesDeltaCompression_5bit`, `SetConsecutiveRgbZonesDeltaCompression_5bit_Async` |
| 4 | `SetConsecutiveRgbZonesDeltaCompression_4bit`, `SetConsecutiveRgbZonesDeltaCompression_4bit_Async` |
| 5 | `SetRangeRgbZones`, `SetRangeRgbZones_Async` |
| 6 | `SetRgbZonesSingleValue`, `SetRgbZonesSingleValue_Async` |
| 7 | `FrameEnd`, `FrameEnd_Async` |
| ? | `ConsecutiveRgbZonesDeltaCompression_4bit_Command`, `ConsecutiveRgbZonesDeltaCompression_5bit_Command`, `ConsecutiveRgbZones_Command`, `FrameEnd_Command`, `IndividualRgbZones_Command`, `RangeRgbZones_Command`, `RgbZonesSingleValue_Command` |

## 0x8088 MultiLightbar

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `GetLightbarCapabilities` |
| 2 | `SetLightbarParams` |

## 0x8090 ModeStatus

| Function | Method |
|---|---|
| 0 | `GetModeStatus` |
| 1 | `SetModeStatus` |
| 2 | `GetDevConfig` |

## 0x80A3 LegacyAxisResponseCurve

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetAxisInfo` |
| 2 | `GetAxisParameters` |
| 3 | `SetAxisParameters` |
| 4 | `GetCalculatedValue` |

## 0x80A4 AxisResponseCurve

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getAxisInfo` |
| 2 | `getAxisPoints` |
| 3 | `startUpdate` |
| 4 | `setAxisPoints` |
| 5 | `stopUpdate` |
| 6 | `resetAxis` |
| 7 | `getCalculatedValue` |
| 8 | `saveToNVS` |
| 9 | `reloadFromNVS` |

## 0x80D0 CombinedPedals

| Function | Method |
|---|---|
| 0 | `getCombinedPedals` |
| 1 | `setCombinedPedals` |

## 0x8100 OnboardProfiles

| Function | Method |
|---|---|
| 0 | `GetOnboardProfilesInfo` |
| 1 | `SetOnboardMode` |
| 2 | `IsOnboardMode` |
| 3 | `SetActiveProfile` |
| 4 | `GetActiveProfile` |
| 5 | `ReadData` |
| 6 | `BeginWrite` |
| 7 | `WriteData` |
| 8 | `EndWrite` |
| 9 | `ExecuteMacro` |
| 10 | `GetCRC` |
| 11 | `GetActiveProfileResolution` |
| 12 | `SetActiveProfileResolution` |

## 0x8110 MouseButtonSpy

| Function | Method |
|---|---|
| 0 | `GetButtonCount` |
| 1 | `StartSpy` |
| 2 | `StopSpy` |
| 3 | `GetButtonMap` |
| 4 | `SetButtonMap` |

## 0x8111 LatencyMonitoring

| Function | Method |
|---|---|
| 0 | `GetCapabilities` |
| 1 | `EnableNotifications` |

## 0x8120 GamingAttachments

| Function | Method |
|---|---|
| 2 | `subscribe` |
| ? | `currentAttachments`, `isValidAttachmentId`, `parseForAttachments`, `supportedAttachments` |

## 0x8123 ForceFeedback

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `resetAll` |
| 2 | `downloadEffect` |
| 3 | `setEffectState` |
| 4 | `destroyEffect` |
| 5 | `getAperture` |
| 6 | `setAperture` |
| 7 | `getGlobalGains` |
| 8 | `setGlobalGains` |
| ? | `downloadEffectCondition`, `downloadEffectConstant`, `downloadEffectPeriodic`, `downloadEffectRamp`, `packEffectHeader` |

## 0x8127 DualClutch

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetButtonUsage` |
| 2 | `GetSettings` |
| 3 | `SetSettings` |

## 0x812C WheelCenterPosition

| Function | Method |
|---|---|
| 0 | `getCapabilities` |
| 1 | `getWheelPosition` |
| 2 | `getCenterPosition` |
| 3 | `setCenterPosition` |
| 4 | `resetFactory` |

## 0x8130 DisplayGameData

| Function | Method |
|---|---|
| 0 | `initialize` |
| 1 | `initialize` |
| 2 | `setIdle` |
| 3 | `setLayoutA`, `setLayoutB`, `setLayoutC`, `setLayoutD`, `setLayoutE`, `setLayoutF`, `setLayoutG`, `setLayoutH`, `setLayoutI`, `setLayoutJ` |
| ? | `layoutASupported`, `layoutBSupported`, `layoutCSupported`, `layoutDSupported`, `layoutESupported`, `layoutFSupported`, `layoutGSupported`, `layoutHSupported`, `layoutISupported`, `layoutJSupported` |

## 0x8131 CenterSpring

| Function | Method |
|---|---|
| 0 | `getCenterSpring` |
| 1 | `setCenterSpring` |

## 0x8132 AxisMapping

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getAxisInfo` |
| 2 | `getReportAxis` |
| 3 | `setReportAxis` |

## 0x8133 GlobalDamping

| Function | Method |
|---|---|
| 0 | `getGlobalDamping` |
| 1 | `setGlobalDamping` |

## 0x8134 BrakeForce

| Function | Method |
|---|---|
| 0 | `GetInfo` |
| 1 | `GetMaxLoadPoint` |
| 2 | `SetMaxLoadPoint` |

## 0x8135 PedalStatus

| Function | Method |
|---|---|
| 0 | `getPedalStatus` |

## 0x8136 TorqueLimit

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getTorqueLimit` |
| 2 | `setTorqueLimit` |

## 0x8137 ConfigurationProfiles

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getStatus` |
| 2 | `setProfile` |
| 3 | `getProfileName` |
| 4 | `setProfileName` |

## 0x8138 OperatingRange

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getOperatingRange` |
| 2 | `setOperatingRange` |

## 0x8139 TrueForce

| Function | Method |
|---|---|
| 0 | `getGainKF` |
| 1 | `setGainKF` |
| 2 | `getGainTF` |
| 3 | `setGainTF` |

## 0x8300 Sidetone

| Function | Method |
|---|---|
| 0 | `getSidetoneLevel` |
| 1 | `setSidetoneLevel` |
| 2 | `getSidetoneMute` |
| 3 | `setSidetoneMute` |

## 0x8305 BassTone

| Function | Method |
|---|---|
| 0 | `getBassToneLevel` |
| 1 | `setBassToneLevel` |

## 0x8310 Equalizer

| Function | Method |
|---|---|
| 0 | `getEQInfo` |
| 1 | `getFrequencies` |
| 2 | `getFrequencyGains` |
| 3 | `setFrequencyGains` |
| 4 | `getMicNoiseReduction` |
| 5 | `setMicNoiseReduction` |

## 0x8320 JackDetection

| Function | Method |
|---|---|
| 0 | `getJackStatus` |

## 0x8330 MicrophonePolarPattern

| Function | Method |
|---|---|
| 0 | `getInfo` |
| 1 | `getMicPolarPattern` |
| 2 | `setMicPolarPattern` |
| ? | `getPatternIdFromByte`, `helperGetIntFromPattern`, `helperGetPatternFromInt`, `helperGetPatternName` |

## 0x8350 MicrophoneBlendAdjust

| Function | Method |
|---|---|
| 0 | `getNumberOfSignals` |
| 1 | `getBlendLevel` |
| 2 | `setBlendLevel` |
| 3 | `getModeChangeBtnCount` |
| 4 | `getModeCount` |
| 5 | `getMode` |
| 6 | `setMode` |
| ? | `getModeFromInt` |

## 0x8360 MicrophoneHeadphoneAdjust

| Function | Method |
|---|---|
| 0 | `getNumberOfJacks` |
| 1 | `getJackInfo` |
| 2 | `getJackFeatureInfo` |
| 3 | `setJackFeatureInfo` |

## 0x8370 MicrophoneGainAdjust

| Function | Method |
|---|---|
| 0 | `getNumberOfMics` |
| 1 | `getMicInfo` |
| 2 | `getMicFeatureInfo`, `getMicFeatureInfoComplex` |
| 3 | `setMicFeatureInfo`, `setMicFeatureInfoComplex` |

## 0x9001 TestPMW3816

| Function | Method |
|---|---|
| 0 | `ReadSensorRegister` |
| 1 | `WriteSensorRegister` |
| 2 | `ResetSensor` |
| 3 | `ShutdownSensor` |
| 4 | `TrackingTest` |
| 5 | `FrameCapture` |
| 6 | `ContinuousPower` |
