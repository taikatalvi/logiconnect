# HID++ 2.0 / Centurion feature classes in devio (from symbols)

## 0x0000 Feature0000Root
GetFeature, GetProtocolVersion, Ping, TargetSw, TestPingWithMerge

## 0x0001 Feature0001FeatureSet
GetCount, GetFeatureID, GetFeatureId

## 0x0002 Feature0002EngTest
sendTestCommand

## 0x0003 Feature0003CentPPBridge
announceDeviceChanges, enableHub, getConnectionInfo, onFeatureReport, onReenumerate, sendFragment

## 0x0003 Feature0003FirmwareInfo
DecodeFwEntityCountResponse, DecodeFwInfo, FindFwInfo, FormatFwVersion, FwInfoString, GetDeviceSerialNumber, GetEntityCount, GetExtendedModelId, GetFullModelId, GetFwFormattedVersion, GetFwInfo, GetFwInfoString, GetFwVersionInfo, GetModelId, StringFromFwInfoResponse, convertToBCDIfNeeded, decodeSerialNumber, toBCDString

## 0x0005 Feature0005DeviceNameType
GetCount, GetDeviceName, GetDeviceType

## 0x0007 Feature0007DeviceFriendlyName
GetDefaultFriendlyName, GetFriendlyName, GetFriendlyNameLen, GetNameHelper, ResetFriendlyName, SetFriendlyName

## 0x0008 Feature0008SwitchAndKeepAlive
getTimeoutRange, keepAlive, onFeatureReport, terminate

## 0x0009 Feature0009Subdevices
disable_hub, discover, discover_async, enable_hub, getInfo, getSubdeviceInfo, onFeatureReport, onReenumerate

## 0x0011 Feature0011PropertyAccess
getPropertyInfo, readProperty, selectProperty

## 0x0020 Feature0020ConfigChange
GetConfigurationCookie, GetCookie, SetComplete, SetConfigurationComplete, onShutdown, onUnexpectedResponse

## 0x0021 Feature0021CryptoIdentifier
GetIdentifier, RegenerateIdentifier, onUnexpectedResponse

## 0x00C0 Feature00c0DFUControl
SetDFUMode, onUnexpectedResponse

## 0x00C1 Feature00c1DFUControl
GetDFUControl, SetDFUControl, onUnexpectedResponse

## 0x00C2 Feature00c2DFUControl
getDFUStatus, onUnexpectedResponse, startDFU

## 0x00C3 Feature00c3DFUControl
getDfuControl, onFeatureReport, onUnexpectedResponse, setDfuControl, setDfuControlHelper

## 0x00D0 Feature00d0DFU
DFUSendPacket, DFUSendPacketAsync, DFUSendPacketAsync_WithResult, DfuCmdData, DfuCmdData0, DfuCmdData1, DfuCmdData2, DfuCmdData3, DfuStart, Restart, RestartAsync, onFeatureReport

## 0x00D1 Feature00d1ResumableDFU
ApplyDfu, CreateDfuStatusData, GetCapabilities, GetDfuStatus, SendStatusCommand, StartDfu, TransferDfuData, onFeatureReport

## 0x0100 Feature0100DeviceInfo
factoryReset, getFirmwareVersion, getHardwareInfo, getSerialNumber, getUpTime

## 0x0101 Feature0101DeviceName
getDefaultName, getMaxLength, getName, onFeatureReport, setName

## 0x0102 Feature0102Root
GetFeature, Ping, ProtocolCapabilities

## 0x0103 Feature0103FeatureSet
GetAllFeatureIds, GetCount, GetFeatureId

## 0x0103 Feature0103Memfault
getMemfaultChunks, getSubmoduleInfo, onFeatureReport

## 0x0104 Feature0104BatterySOC
getBatteryStatus, getVoltageInfo, onFeatureReport

## 0x0305 Feature0305BtHostInfo
getConnectedDeviceAddress, getConnectedDeviceName, getConnectedDeviceNum, onFeatureReport

## 0x0309 Feature0309LightSpeedPairing
getConnectionStatus, getLastConnectedDeviceSerialNum, onFeatureReport, startPairing, stopPairing

## 0x030A Feature030ABTGamingMode
getGamingMode, onFeatureReport, setGamingMode

## 0x0631 Feature0631TifaDoNotDisturb
getDoNotDisturbState, onFeatureReport, setDoNotDisturbState

## 0x0700 Feature0700FitsMolding
GetMoldingPrepMode, SetMoldingPrepMode, StartMolding, onFeatureReport

## 0x0701 Feature0701TWBudsTapControl
getTapSensitivity, getTapState, getTapUserAction, onFeatureReport, setTapSensitivity, setTapState, setTapUserAction

## 0x1000 Feature1000BatteryUnifiedLeveStatus
GetBatteryCapability, GetBatteryLevelStatus, onFeatureReport

## 0x1001 Feature1001BatteryVoltage
getBatteryInfo, onFeatureReport, showBatteryStatus

## 0x1004 Feature1004UnifiedBattery
GetCapabilities, GetStatus, ShowBatteryStatus, onFeatureReport

## 0x1010 Feature1010ChargingControl
GetChargingControlMode, SetChargingControlMode

## 0x1300 Feature1300LEDControl
GetLEDCount, GetLEDInfo, GetLEDState, GetLEDStateAdditionalInfo, GetNvConfig, HasSWControl, LEDCapabilityToString, LEDNvConfigToString, LEDStateToString, LEDTypeToString, SetLEDState, SetLEDState_Async, SetNvConfig, SetSWControl

## 0x1500 Feature1500ForcePairing
getCapabilities, onFeatureReport, setForcePairing

## 0x1701 Feature1701UserActivityMonitoring
GetCapabilities, GetUserActivityStatus, SetUserIdleThreshold, onFeatureReport

## 0x1800 Feature1800GenericTest
onFeatureReport, sendCommand

## 0x1801 Feature1801ManufacturingMode
onFeatureReport, sendCommand

## 0x1802 Feature1802DeviceReset
forceDeviceReset

## 0x1805 Feature1805OOBState
SetOobState

## 0x1806 Feature1806ConfigurableDeviceProperties
getDeviceNameMaxCount, getDeviceProperties, setDeviceName, setDeviceNameCommit, setDeviceProperties, setDevicePropertiesV5

## 0x1807 Feature1807ConfigurableProperties
deleteProperty, getPropertyInfo, readProperty, selectProperty, writeProperty

## 0x1814 Feature1814ChangeHost
GetCapabilities, GetCookies, GetHostInfo, SetCookie, SetCurrentHost, onFeatureReport

## 0x1815 Feature1815HostsInfos
DeleteHost, GetFeatureInfos, GetHostDescriptor, GetHostFriendlyName, GetHostInfos, GetHostOSVersion, MoveHost, SetHostFriendlyName, SetHostOSVersion

## 0x1816 Feature1816BleProPrepairing
GetPrepairingData, PrepairingManagement, SetCSRKLocal, SetCSRKRemote, SetIRKLocal, SetIRKRemote, SetLTK, SetPrepairingData

## 0x1890 Feature1890RfTest
RFReceivePeriodicMsg, RFRxContinuous, RFSendPeriodicFullyDutyMsg, RFSendPeriodicMsg, RFSendPeriodicMsgNoAck, RFTxCW, SetRfRxContinuousSweep, SetRfTxCWSweep

## 0x1894 Feature1894LightspeedDevicePairing
closeLock, getCapabilities, getDeviceExtendedPairingInfo, getDeviceName, getDevicePairingInfo, getReceiverInfo, isLockOpen, onFeatureReport, openLock, unPairDevice

## 0x1895 Feature1895ReceiverNotifications
_setHidppReporting, _updateInternalFlags, disableReceiver, enableReceiver, ensureWirelessNotificationsEnabled, enumerate, fakeDeviceArrival, getCapabilities, getConnectionState, getHidppReporting, getRSSI, isReceiverEnabled, onFeatureReport, onReenumerate, onUnexpectedResponse, updateHidppReportingByFlags

## 0x18A1 Feature18A1LEDState
GetLEDList, GetLEDTestMode, SetLEDTestMode

## 0x1981 Feature1981KeyboardBacklight
GetBacklightDuration, SetBacklightDuration, onFeatureReport

## 0x1982 Feature1982Backlight
GetBacklightConfig, GetBacklightInfo, SetBacklightConfig, SetBacklightEffect, onFeatureReport

## 0x1983 Feature1983KeyboardBacklight
GetBacklightCapabilities, GetBacklightConfig, GetBacklightInfo, SetBacklightConfig, onFeatureReport

## 0x1990 Feature1990IlluminationLight
GetBrightness, GetBrightnessEffectiveMax, GetBrightnessInfo, GetBrightnessLevels, GetColorTemperature, GetColorTemperatureInfo, GetColorTemperatureLevels, GetIllumination, ResetBrightnessLevels, ResetColorTemperatureLevels, SetBrightness, SetBrightnessLevels, SetColorTemperature, SetColorTemperatureLevels, SetIllumination, getControlInfo, getControlLevels, onFeatureReport, onUnexpectedResponse, setControlLevels

## 0x19B0 Feature19B0HapticFeedback
getCapabilities, getHapticConfig, getHapticInfo, getPlayingWaveForm, onFeatureReport, playHapticWaveForm, setHapticConfig, stopHapticWaveForm

## 0x19C0 Feature19C0ForceSensingButton
getButtonCapabilities, getButtonConfig, getCapabilities, getLayerConfig, resetButtonConfig, setButtonconfig, setLayerConfig

## 0x1A00 Feature1A00PresenterControl
GetFeatureInfo, GetPresenterSettings, SetPresenterSettings, Vibrate

## 0x1A01 Feature1A013DSensor
Get3DSensorState, GetNumOfModes, GetParameters, SetMode, SetParameters, onFeatureReport

## 0x1B00 Feature1B00SpecialKeys
GetCount, GetCtrlIdInfo, onFeatureReport

## 0x1B03 Feature1B03SpecialKeys
GetCount, GetCtrlIdInfo, GetCtrlIdReporting, SetCtrlIdReporting, onFeatureReport, onUnexpectedResponse

## 0x1B04 Feature1B04SpecialKeys
GetCapabilities, GetCount, GetCtrlIdInfo, GetCtrlIdReporting, ResetAllCidReportSettings, ResetAllCidReportSettingsAsync, SetCtrlIdReporting, SetCtrlIdReportingAsync, onFeatureReport, onUnexpectedResponse

## 0x1B06 Feature1B06SpecialKeysAndButtons
getCIDReporting, getCapabilities, getRemap, onFeatureReport, setCIDReporting, setRemap

## 0x1B07 Feature1B07SpecialMouse
GetCapabilities, GetMouseReporting, GetSupportedCIDList, SetMouseReporting, onFeatureReport

## 0x1B10 Feature1B10ControlList
getControlList, getCount

## 0x1BC0 Feature1BC0ReportHIDUsages
getInfo, onFeatureReport, reportUsages, resetAllUsages

## 0x1C00 Feature1C00PersistentRemappableAction
getCidInfo, getCount, getFeatureInfo, getPersistentAction, resetPersistentAction, resetToFactorySettings, setPersistentAction

## 0x1D4B Feature1D4BWirelessStatus
onFeatureReport

## 0x1E00 Feature1E00EnableHiddenFeatures
GetEnableHiddenFeatures, SetEnableHiddenFeatures

## 0x1F1F Feature1F1FFirmwareProperties
GetAll, GetCount, GetInfo, GetName, GetPropertyAt, GetPropertyCount, GetValue, SetValue, Subscribe, Unsubscribe, onFeatureReport

## 0x1F1F Feature1F1FFirmwareProperty
canPersist, dataSizeInBytes, getCurrFromBuffer, getCurrMinMaxFromBuffer, index, isFloat, isInt32, isReadOnly, maxValueFloat, maxValueInt32, minValueFloat, minValueInt32, name, sendNotification, setCurrToBuffer, setInfo, setName, setValueFloat, setValueInt32, subscribe, subscribed, unsubscribe, valueFloat, valueInt32

## 0x1F20 Feature1F20ADCMeasurement
GetDeviceState, GetExtendedSettings, GetNvSleepTimeout, SetExtendedSetting, SetNvSleepTimeout, cacheFeatureVersion, hasExtendedSettings, onFeatureReport, version

## 0x2005 Feature2005ButtonSwapCancel
GetSwapMode, SetSwapMode, onUnexpectedResponse

## 0x2006 Feature2006PointerAxesOrientation
GetOrientation, SetOrientation

## 0x2110 Feature2110SmartShift
GetCapabilities, GetRatchetControlMode, SetRatchetControlMode

## 0x2111 Feature2111SmartShiftWithTunableTorque
GetCapabilities, GetRatchetControlMode, SetRatchetControlMode

## 0x2121 Feature2121HiResWheel
GetAnalyticsData, GetRatchetSwitchState, GetWheelCapability, GetWheelMode, Reset, SetWheelMode, onFeatureReport, onUnexpectedResponse

## 0x2130 Feature2130RatchetWheel
GetWheelMode, Reset, SetWheelMode, onFeatureReport, onUnexpectedResponse

## 0x2150 Feature2150Thumbwheel
GetThumbwheelInfo, GetThumbwheelStatus, SetThumbwheelReporting, onFeatureReport, onUnexpectedResponse

## 0x2201 Feature2201AdjustableDPI
GetDefaultDPI, GetSensorCount, GetSensorDPI, GetSensorDPIList, SetSensorDPI, SetSensorDPIwithClamping, cacheFeatureVersion, version

## 0x2202 Feature2202ExtendedAdjustableDPI
GetDpiCalibrationInfo, GetSensorCapabilities, GetSensorCount, GetSensorDpiList, GetSensorDpiParameters, GetSensorDpiRanges, GetSensorLodList, SetDpiCalibration, SetSensorDpiParameters, ShowSensorDpiStatus, StartDpiCalibration, onFeatureReport

## 0x2205 Feature2205PointerMotionScaling
GetPointerScalingValue, SetPointerScalingValue

## 0x2230 Feature2230AngleSnapping
GetAngleSnapping, SetAngleSnapping

## 0x2240 Feature2240SurfaceTuning
CalibrateShutter, CalibrateSqual, ExitCalibrationMode, GetCalibrationData, InitializeCalibration, SetCalibrationData, StopCalibration, onFeatureReport

## 0x2250 Feature2250AnalysisMode
getAnalysisData, getAnalysisMode, onUnexpectedResponse, setAnalysisMode

## 0x2400 Feature2400HybridTracking
EnableHybridEngine, GetHybridReportingMode, IsHybridEngineEnabled, SetHybridReportingMode, onFeatureReport, speedReport

## 0x40A0 Feature40A0FnInversion
GetGlobalFnInversion, SetGlobalFnInversion

## 0x40A2 Feature40A2FnInversion
GetGlobalFnInversion, SetGlobalFnInversion, onUnexpectedResponse

## 0x40A3 Feature40A3FnInversion
GetGlobalFnInversion, SetGlobalFnInversion, onFeatureReport

## 0x4220 Feature4220LockKeyState
GetLockState, onFeatureReport

## 0x4303 Feature4303LuxReport
getCapabilities, onFeatureReport, requestLightMeasurements

## 0x4521 Feature4521DisableKeys
GetCapabilities, GetDisabledKeys, SetDisabledKeys, onUnexpectedResponse

## 0x4522 Feature4522DisableKeysByUsage
DisableKeys, EnableAllKeys, EnableKeys, GetCapabilities

## 0x4530 Feature4530DualPlatform
GetPlatform, SetPlatform, onFeatureReport

## 0x4531 Feature4531MultiPlatform
GetFeatureInfos, GetHostPlatform, GetPlatformDescriptor, onFeatureReport, setHostPlatform

## 0x4540 Feature4540KBLayout
GetKeyboardLayout

## 0x4600 Feature4600Crown
GetInfo, GetMode, SetMode, onFeatureReport, onUnexpectedResponse

## 0x4610 Feature4610MultiRoller
getCapabilities, getMode, getRollerCapabilities, getRollerSettings, onFeatureReport, setMode, setRollerSettings

## 0x6010 Feature6010Gestures
GetTouchpadFWItems, SetTouchpadFWItems, onFeatureReport

## 0x6012 Feature6012Gestures
GetTouchpadWin8FWItems, SetTouchpadWin8FWItems, onFeatureReport

## 0x6100 Feature6100TouchPadRawXY
GetGesturesHandlingOutput, GetRawReportState, GetTouchPadInfo, SetGesturesHandlingOutput, SetRawReportState, SetRawReportStateNow, onFeatureReport, onUnexpectedResponse

## 0x6500 Feature6500Gestures
Enable, GetGestureCount, GetGestureIDInfo, GetGestureParam, IsEnabled, SetGestureParam, handleRotateEvent, handleScrollEvent, handleSwipeEvent, handleTapEvent, handleZoomEvent, onFeatureReport

## 0x6501 Feature6501Gestures
Divert, DivertNow, Enable, EnableNow, GetDivertFieldWidths, GetGestureInfo, GetParam, GetRawDescriptor, GetSpec, GroupClose, GroupGetParam, GroupGetSpec, GroupIsDiverted, GroupIsEnabled, GroupOpen, GroupParamDefault, IsDiverted, IsEnabled, ParamDefault, SendReport, SetParam, SetParamNow, clear_modifiers, copy_modifiers, decode_field, onFeatureReport, onUnexpectedResponse, process_group_field, read_descriptor, save_gesture, validate_group, width_of_field

## 0x8010 Feature8010Gkey
EnableSoftwareControl, GetCount, GetPhysicalLayout, onFeatureReport

## 0x8020 Feature8020Mkeys
GetCount, SetMkeyLED, onFeatureReport

## 0x8030 Feature8030MR
SetLED, onFeatureReport

## 0x8040 Feature8040BrightnessControl
getBrightness, getIllumination, getInfo, onFeatureReport, setBrightness, setIllumination

## 0x8060 Feature8060ReportRate
GetReportRate, GetReportRateList, SetReportRate

## 0x8061 Feature8061ExtendedAdjustableReportRate
GetActualReportRateList, GetDeviceCapabilities, GetReportRate, SetReportRate, onFeatureReport

## 0x8070 Feature8070ColorLEDEffects
ClearEffectSettings, GetCurrentColor, GetEffectSettings, GetInfo, GetLEDBinInfo, GetNvConfig, GetSWControl, GetZoneEffect, GetZoneEffectInfo, GetZoneInfo, SetCyclingSense, SetEffect, SetNvConfig, SetSWControl, SetZoneEffect, SetZoneEffectAsync, SetZoneEffectByIndex, SetZoneEffectByIndexAsync, SynchronizeEffect, cacheFeatureVersion, enumerateZones, isVersion1OrLater, onFeatureReport, version

## 0x8071 Feature8071RGBEffects
GetEffectInfo, GetEffectSpecificInfo, GetInfo, GetLEDBinInfo, GetNvConfig, GetRateRestrictions, GetRgbClusterInfo, GetRgbPowerMode, GetRgbPowerModeConfig, GetSWControl, SetEffectByIndex, SetEffectByIndex_Async, SetMultiLedRgbClusterPattern, SetNvConfig, SetRgbPowerMode, SetRgbPowerModeConfig, SetSWControl, Shutdown, SynchronizeEffect, onFeatureReport

## 0x807A Feature807ARpmIndicator
GetInfo, GetLedColor, GetMode, GetModeInfo, GetRpm, SetLedColor, SetMode, SetRpm, onFeatureReport

## 0x807B Feature807BRpmLedPattern
GetInfo, GetPatternColors, GetPatternName, SetPatternColors, SetPatternName

## 0x8080 Feature8080PerKeyLighting
FlushAsync, FlushLEDS, GetInfo, GetKeyColors, GetKeyTypeInfo, SetAllKeysToColor, SetAllKeysToColorAsync, SetKeyColors, SetKeyColorsAsync, c330Fix

## 0x8081 Feature8081PerKeyLighting
ConsecutiveRgbZonesDeltaCompression_4bit_Command, ConsecutiveRgbZonesDeltaCompression_5bit_Command, ConsecutiveRgbZones_Command, FrameEnd, FrameEnd_Async, FrameEnd_Command, GetInfo, IndividualRgbZones_Command, RangeRgbZones_Command, RgbZonesSingleValue_Command, SetConsecutiveRgbZones, SetConsecutiveRgbZonesDeltaCompression_4bit, SetConsecutiveRgbZonesDeltaCompression_4bit_Async, SetConsecutiveRgbZonesDeltaCompression_5bit, SetConsecutiveRgbZonesDeltaCompression_5bit_Async, SetConsecutiveRgbZones_Async, SetIndividualRgbZones, SetIndividualRgbZones_Async, SetRangeRgbZones, SetRangeRgbZones_Async, SetRgbZonesSingleValue, SetRgbZonesSingleValue_Async

## 0x8088 Feature8088MultiLightbar
GetLightbarCapabilities, SetLightbarParams, getCapabilities

## 0x8090 Feature8090ModeStatus
GetDevConfig, GetModeStatus, SetModeStatus, onFeatureReport

## 0x80A3 Feature80A3LegacyAxisResponseCurve
GetAxisInfo, GetAxisParameters, GetCalculatedValue, GetInfo, SetAxisParameters

## 0x80A4 Feature80A4AxisResponseCurve
getAxisInfo, getAxisPoints, getCalculatedValue, getInfo, onFeatureReport, reloadFromNVS, resetAxis, saveToNVS, setAxisPoints, startUpdate, stopUpdate

## 0x80D0 Feature80D0CombinedPedals
getCombinedPedals, onFeatureReport, setCombinedPedals

## 0x8100 Feature8100OnboardProfiles
BeginWrite, EndWrite, ExecuteMacro, GetActiveProfile, GetActiveProfileResolution, GetCRC, GetOnboardProfilesInfo, IsOnboardMode, ReadData, SetActiveProfile, SetActiveProfileResolution, SetOnboardMode, WriteData, onFeatureReport

## 0x8110 Feature8110MouseButtonSpy
GetButtonCount, GetButtonMap, SetButtonMap, StartSpy, StopSpy, onFeatureReport

## 0x8111 Feature8111LatencyMonitoring
EnableNotifications, GetCapabilities, onFeatureReport

## 0x8120 Feature8120GamingAttachments
currentAttachments, isValidAttachmentId, onFeatureReport, parseForAttachments, subscribe, supportedAttachments

## 0x8123 Feature8123ForceFeedback
destroyEffect, downloadEffect, downloadEffectCondition, downloadEffectConstant, downloadEffectPeriodic, downloadEffectRamp, getAperture, getGlobalGains, getInfo, onFeatureReport, packEffectHeader, resetAll, setAperture, setEffectState, setGlobalGains

## 0x8127 Feature8127DualClutch
GetButtonUsage, GetInfo, GetSettings, SetSettings, onFeatureReport

## 0x812C Feature812cWheelCenterPosition
getCapabilities, getCenterPosition, getWheelPosition, resetFactory, setCenterPosition

## 0x8130 Feature8130DisplayGameData
initialize, layoutASupported, layoutBSupported, layoutCSupported, layoutDSupported, layoutESupported, layoutFSupported, layoutGSupported, layoutHSupported, layoutISupported, layoutJSupported, setIdle, setLayoutA, setLayoutB, setLayoutC, setLayoutD, setLayoutE, setLayoutF, setLayoutG, setLayoutH, setLayoutI, setLayoutJ

## 0x8131 Feature8131CenterSpring
getCenterSpring, onFeatureReport, setCenterSpring

## 0x8132 Feature8132AxisMapping
getAxisInfo, getInfo, getReportAxis, onFeatureReport, setReportAxis

## 0x8133 Feature8133GlobalDamping
getGlobalDamping, onFeatureReport, setGlobalDamping

## 0x8134 Feature8134BrakeForce
GetInfo, GetMaxLoadPoint, SetMaxLoadPoint, onFeatureReport

## 0x8135 Feature8135PedalStatus
getPedalStatus

## 0x8136 Feature8136TorqueLimit
getInfo, getTorqueLimit, onFeatureReport, setTorqueLimit

## 0x8137 Feature8137ConfigurationProfiles
getInfo, getProfileName, getStatus, onFeatureReport, setProfile, setProfileName

## 0x8138 Feature8138OperatingRange
getInfo, getOperatingRange, onFeatureReport, setOperatingRange

## 0x8139 Feature8139TrueForce
getGainKF, getGainTF, onFeatureReport, setGainKF, setGainTF

## 0x8300 Feature8300Sidetone
getSidetoneLevel, getSidetoneMute, onFeatureReport, setSidetoneLevel, setSidetoneMute

## 0x8305 Feature8305BassTone
getBassToneLevel, onFeatureReport, setBassToneLevel

## 0x8310 Feature8310Equalizer
cacheFeatureVersion, getEQInfo, getFrequencies, getFrequencyGains, getMicNoiseReduction, setFrequencyGains, setMicNoiseReduction, version

## 0x8320 Feature8320JackDetection
getJackStatus, onFeatureReport

## 0x8330 Feature8330MicrophonePolarPattern
getInfo, getMicPolarPattern, getPatternIdFromByte, helperGetIntFromPattern, helperGetPatternFromInt, helperGetPatternName, onFeatureReport, setMicPolarPattern

## 0x8350 Feature8350MicrophoneBlendAdjust
getBlendLevel, getMode, getModeChangeBtnCount, getModeCount, getModeFromInt, getNumberOfSignals, onFeatureReport, setBlendLevel, setMode

## 0x8360 Feature8360MicrophoneHeadphoneAdjust
getJackFeatureInfo, getJackInfo, getNumberOfJacks, onFeatureReport, setJackFeatureInfo

## 0x8370 Feature8370MicrophoneGainAdjust
getMicFeatureInfo, getMicFeatureInfoComplex, getMicInfo, getNumberOfMics, onFeatureReport, setMicFeatureInfo, setMicFeatureInfoComplex

## 0x9001 Feature9001TestPMW3816
ContinuousPower, FrameCapture, ReadSensorRegister, ResetSensor, ShutdownSensor, TrackingTest, WriteSensorRegister, onFeatureReport, onUnexpectedResponse

