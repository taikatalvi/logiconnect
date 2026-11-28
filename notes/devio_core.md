# devio core classes (transport, buses, devices)

## Device (126)
CreateDevice, abandon, activity, activity_async, as_receiver, attach_monitor, ble_pro_pairing_info, bus_port, bus_type, cache_file_path, cache_file_path_generic, configured, confirm_configuration, connected, connected_async, denied, device_config_get, device_config_set, disable_accessory_bus, do_hardware_reset, enable_accessory_bus, feature_by_id, feature_by_id_async, feature_by_index, feature_by_index_async, feature_by_type, feature_by_type_async, feature_count, feature_count_async, feature_payload_per_packet, feature_protocol, feature_protocol_on_interface, features, features_async, features_found, forget, forget_async, getBusType, get_accessory_bus, handle, handle_async, has_receiver, initDevice, invalidate_configuration, isRemoved, is_ble_pro_device, is_ble_pro_receiver, is_receiver, is_soft_error, is_unifying_device, is_unifying_ready_device, is_unifying_ready_receiver, is_unifying_receiver, load_feature, load_feature_at_index, load_feature_root, load_fwinfo, load_fwinfo_then_1D4B, manager, name, name_async, onAccessDenied, onAccessRestored, onActiveChanged, onCommandFailed, onCommandSent, onConnect, onDisconnect, onFastDisconnect, onPowerChange, onRead, onReadHandler, onTimerEvent, onTrafficRead, onWirelessStatusEvent, onWrite, on_subscribe, on_unsubscribe, pairing_info, path, paths, paths_async, perform_cache_read, perform_cache_write, perform_deactivate, persistent_data_directory, pid, probe_protocol, quarantined, random, receiver, receiver_async, request_stop, reset_2121, reset_2130, reset_to_oob, send, sendCommandNoReply, sendSynchronousCommand, set_command_timeout, set_configured, set_configured_async, set_retries, settings_retained, shutdown, shutdown_async, shutdown_features, start_connecting, start_reading, swid, swid_with_update, uninitDevice, unsequenced_write, unsequenced_write_internal, wait_for_idle, write_thread_proc, wt_complete_request, wt_do_fwcheck, wt_interruptible_get_and_catch, wt_process_request_once, wt_process_request_with_retry, wt_read_fwinfo, wt_read_fwinfo_from_entity, wt_read_fwinfo_from_index, wt_reap_writes, wt_send_command

## MacOSDevice (76)
activity, avnera_check_connected, avnera_enable_notifications, avnera_handle_mac_event, avnera_reset_dongle, avnera_send_command, bus, bus_port, bus_type, checkConnection, checkDriverSupportedBTDevice, checkHidPermission, close, closeBTNotifications, closePollTimer, commandTimeoutInMs, connected, connected_hw, create, denied, deviceReportCallback, deviceThread, dump, getArrayProperty, getBTAddress, getHidProperties, getLongProperty, getStringProperty, get_report_info_from_element_data, handle, hardware_reset, hasDevioInterface, init, invalidateHandle, isBluetoothDevice, isDriverSupportedBTDevice, isPaired, isPairedBluetoothDevice, isRef, lastResponseTimeMs, name, name_async, onBTConnected, onBTDisconnected, onDeviceThread, onInputReport, onPolltimer, onPowerChange, onTimerEvent, on_subscribe, on_unsubscribe, open, output_payload_sizes, owned_by_bus, path, pid, refreshBTState, request_stop, setActualResponseTimeMs, setBluetoothDeviceObject, setHandle, set_report_id_type_payload, setupBTNotifications, setupPollTimer, startBTExclusiveAccessRecoveryMode, staticBluetoothDeviceFromHidRef, staticGetDeviceAddressProperty, staticGetLongProperty, staticGetStringProperty, stopBTExclusiveAccessRecoveryMode, storeCommandTime, storeServicePath, transport_protocol, verify_connection_following_timeout, wait_for_idle, write

## UnifyingBus (57)
CreateUnifyingBus, ble_pro_cancel_pairing, ble_pro_pair, ble_pro_perform_discovery, ble_pro_read_discovery_status, ble_pro_unpair, close_lock, device, devices, enable_receiver_notifications, enable_register_zero_monitoring, enter_dfu, enumerate_devices, enumerate_devices_attempt, enumerating, get_activity, get_ble_pro_pairing_info, get_devname, get_max_pairable_device_count, get_pairing_info, get_serial_number, internal_devices, internal_paired_devices, is_lock_open, mdf_disable_features, mdf_enable_features, mdf_get_info, onActiveChanged, onRead, onRegisterZeroOverwritten, onTrafficRead, onWrite, on_subscribe, on_unsubscribe, open_lock, open_lock_LS2, paired_devices, pairing_method, perform_arrival, perform_connect, perform_disconnect, perform_removal, read_dfu_control, read_fw_info, read_software_extra_information, read_unique_identifier, read_unique_identifier_async, reports_pieces, setConnectedState, set_dfu_control, set_enumerating, set_passwd0, set_software_present, shutdown_async, start_session, unpair, want_writes

## DeviceManager (47)
add_bus_async, add_bus_with_retry, applyDeviceAdapters, capture_devices_from_blescan, config_add_centurion_device, config_default, config_get, config_get_centurion_devices, config_set, config_set_async, connectToHardwareBusses, connectToHardwareBussesSerialized, connectToHardwareBussesWithRepeat, device_is_bus, device_should_be_detected, devices, devices_async, devices_on_bus, devices_on_bus_async, dumpDevices, is_active, lazyInitializeHardwareBusses, link_monitor, makeDevice, onActiveChanged, onBecomeAccessoryBus, onPlug, onPlugHandler, onPowerChange, onRemoveAccessoryBus, onTimerEvent, onUnplug, on_subscribe, persistent_data_directory, reenumerate_busses, removeBus, report_unreported_error, request_stop, sentry_event, set_active, set_active_async, set_persistent_data_directory_async, set_swid, set_whitelist, shutdown_async, swid, wait_for_idle

## MacOSBus (43)
ble_monitor_report, bluetoothSupport, cachePid, centurion_devices, createMatchingDict, createMatchingDictArray, createMatchingDictEntry, deviceEnumeratedCallback, deviceMatchingCallback, deviceReEnumeratedCallback, deviceRemovalCallback, deviceWasRemoved, devices, getLongProperty, getStringProperty, isDevice, knownDevice, lazyStart, lookupPid, loopback, manager, onDeviceAdded, onDeviceEnumerated, onDeviceReEnumerated, onDeviceRemoved, onMySleepCallBack, on_bt_unpair, on_subscribe, persistent_data_directory, refresh, refreshBTDevices, registerForSystemPower, report_ble_arrival, report_ble_removal, reports_pieces, request_stop, savePidCache, secondary_busses, startBluetoothMonitor, stopBluetoothMonitor, thread_proc, unRegisterForSystemPower, wait_for_idle

## PairingDevice (42)
activity, add_monitor, add_name, bus, bus_port, bus_type, close, connected, create, data_connect, data_disconnect, detect_device_unpaired, hardware_reset, init, is_bluetooth, name, name_async, onBtConnect, onBtDisconnect, onBtFastConnect, onBtFastDisconnect, onBtPairingResolve, onBtUnpair, onConnect, onDisconnect, onFastDisconnect, onRead, onTrafficRead, onWrite, on_subscribe, open, output_payload_sizes, pairing, path, paths, pid, remove_monitor, transport_protocol, update_pairing, verify_connection_following_timeout, visible, write

## DeviceRequest (41)
build_ping_request, cached, cancel, cancelled, capture_error, clear_error, command, command_payload, complete, completed, device_interface, get_future, is_original_cmd, matchCmdHeader, matchCmdPayload, matches_response, more_to_send, next_command_packet, options, priority, ready_to_send_more, response, response_complete, response_payload, result, set_as_original_cmd, set_cached, set_device_interface, set_error, set_response, set_response_packet, set_swid, set_vlp_response, sft, start, start_continuation, status, update, wait, what, window_count

## MacOSAbstractionLayer (38)
CFGetRetainCount, CFGetTypeID, CFRelease, CFRetain, CFRunLoopAddSource, CFRunLoopGetCurrent, CFRunLoopRemoveSource, CFRunLoopRun, CFRunLoopStop, CFSetApplyFunction, IOHIDDeviceClose, IOHIDDeviceCopyMatchingElements, IOHIDDeviceGetProperty, IOHIDDeviceGetService, IOHIDDeviceOpen, IOHIDDeviceRegisterInputReportCallback, IOHIDDeviceScheduleWithRunLoop, IOHIDDeviceSetReport, IOHIDDeviceSetReportWithCallback, IOHIDDeviceUnscheduleFromRunLoop, IOHIDElementGetParent, IOHIDElementGetReportCount, IOHIDElementGetReportID, IOHIDElementGetReportSize, IOHIDElementGetType, IOHIDElementGetUsage, IOHIDElementGetUsagePage, IOHIDManagerClose, IOHIDManagerCopyDevices, IOHIDManagerCreate, IOHIDManagerRegisterDeviceMatchingCallback, IOHIDManagerRegisterDeviceRemovalCallback, IOHIDManagerScheduleWithRunLoop, IOHIDManagerSetDeviceMatching, IOHIDManagerSetDeviceMatchingMultiple, IOHIDManagerUnscheduleFromRunLoop, IORegistryEntryGetPath, SetAbstractionLayerImpl

## BtSerialDevice (35)
activity, bus, bus_port, bus_type, checkConnection, close, commandTimeoutInMs, connected, deviceThread, handle, lastResponseTimeMs, name, name_async, onBTConnected, onBTDisconnected, onDeviceThread, onPayload, on_subscribe, on_unsubscribe, open, output_payload_sizes, path, pid, processRead, rfcommChannelClosed, rfcommChannelData, rfcommChannelWriteComplete, setActualResponseTimeMs, setupNotifications, start_rfcomm, start_thread, storeCommandTime, transport_protocol, verify_connection_following_timeout, write

## AdapterDevice (33)
activity, bus, bus_port, bus_type, close, commandTimeoutInMs, common_ancestor, connected, expected_piece_mask, handle, hardware_reset, lastResponseTimeMs, name, name_async, onConnect, onDisconnect, onFastDisconnect, onRead, onTrafficRead, onWrite, on_subscribe, open, output_payload_sizes, path, paths, pid, piece_max_write_size, setActualResponseTimeMs, storeCommandTime, this_piece, transport_protocol, verify_connection_following_timeout, write

## CDevio (31)
capture_devices_from_blescan, config_add_centurion_device, config_default, config_get, config_get_centurion_devices, config_set, config_set_async, devices, devices_async, devices_on_bus, devices_on_bus_async, get_existing_impl, getimpl, internal_job_queue, is_active, manual_subscribe, manual_unsubscribe, persistent_data_directory, report_unreported_error, request_stop, reset, sentry_event, set_active, set_active_async, set_persistent_data_directory_async, set_whitelist, shutdown, shutdown_async, swid, unsubscribe_all_arrival_removal, wait_for_idle

## AccessoryBus (30)
Create, close_lock, device, devices, enable_bus_notifications, enumerate_devices, get_device_at_index, get_devname, get_indexed_device_count, get_pairing_info, init, is_accessory_connected, is_active, is_lock_open, lockChangeNotificationEvent, onActiveChanged, onReadReport, onReport, onWriteReport, on_subscribe, on_unsubscribe, open_lock, open_lock_LS2, paired_devices, pairing_method, perform_removal, set_device_at_index, set_index_state, unpair, want_writes

## HPP10Command (29)
ble_pro_cancel_pairing, ble_pro_pair, ble_pro_perform_discovery, ble_pro_read_discovery_status, ble_pro_read_pairing_info, ble_pro_unpair, close_lock, enter_dfu, get_activity, mdf_disable_features, mdf_enable_features, mdf_get_info, open_lock, open_lock_LS2, read_dfu_control, read_pairing_info, read_receiver_connection_state, read_receiver_firmware_info_async, read_receiver_paired_device_name, read_software_extra_information, read_unique_identifier_async, set_config_pending, set_dfu_control, set_passwd0, set_receiver_connection_state, short_register_bit_operation, short_register_bit_operation_async, start_session, unpair

## BleppBus (29)
ble_arrival, ble_monitor_report, ble_removal, ble_start_scan, ble_stop_scan, complete_peripheral, detect_unpairings, detect_unpairings_after_delay, devices, enumerate_devices, find_devices, is_paired_device_with_name, lazy_start, observed, onConfigChanged, on_device_blepp, on_device_connect, on_device_did_write, on_device_disconnect, on_device_discover, on_device_fail_to_connect, on_device_pnp_id, on_device_serial, on_report, on_state, on_subscribe, persistent_data_directory, reports_pieces, save_persistent_data

## CombinerDevice (28)
activity, add_piece, bus, bus_port, bus_type, close, connected, hardware_reset, name, name_async, onConnect, onDisconnect, onFastDisconnect, onRead, onTrafficRead, onWrite, on_subscribe, on_unsubscribe, open, output_payload_sizes, path, paths, pid, remove_piece, transport_protocol, verify_connection_following_timeout, whole, write

## Feature (28)
as_ifeature, clear_configured, configured, createFeatureCommand, create_feature, device, eng_hidden, feature_index, feature_protocol, id, id_from_type, max_command_payload, obsolete, onFeatureReport, onShutdown, onUnexpectedResponse, processFeatureReport, processShutdown, processUnexpectedResponse, profile, send, sendFeatureCommand, sendFeatureCommandNoReply, sendFeatureCommandWithMatch, set_configured, set_feature_protocol, sw_hidden, version

## BleppDevice (27)
activity, ble_monitor_ping, ble_monitor_report, bus, bus_port, bus_type, close, connect, connected, denied, disconnect, handle, hardware_reset, name, name_async, on_blepp_report, on_did_write, on_subscribe, on_unsubscribe, open, output_payload_sizes, path, pid, set_notify, transport_protocol, verify_connection_following_timeout, write

## ReceiverStub (27)
ble_pro_cancel_pairing, ble_pro_pair, ble_pro_perform_discovery, ble_pro_read_discovery_status, ble_pro_unpair, close_lock, enter_dfu, get_activity, get_max_pairable_device_count, get_serial_number, is_lock_open, mdf_disable_features, mdf_enable_features, mdf_get_info, open_lock, open_lock_LS2, paired_devices, pairing_method, read_dfu_control, read_fw_info, read_software_extra_information, read_unique_identifier, read_unique_identifier_async, set_dfu_control, set_passwd0, start_session, unpair

## UnifyingDevice (26)
activity, ble_pro_pairing_info, bus, bus_port, bus_type, close, connected, handle, name, name_async, on_subscribe, open, output_payload_sizes, pairing_info, path, pid, processConnect, processDisconnect, processRead, processTrafficRead, processWrite, set_activity, set_configured_async, shutdown_async, verify_connection_following_timeout, write

## AccessoryDevice (22)
bus, bus_port, bus_type, close, connected, handle, matches_identity, name, name_async, on_subscribe, open, output_payload_sizes, pairing_info, path, pid, processConnect, processDisconnect, processRead, processTrafficRead, processWrite, verify_connection_following_timeout, write

## PairingBus (20)
attach_loose_monitor, bluetooth_device_paired_on_path, destroy_monitor, detach_monitor, detect_and_attach_monitor, devices, expose_device_if_visible, is_devsim_bluetooth, manager, onPlug, onPowerChange, onRadioArrival, onRadioRemoval, onUnplug, on_subscribe, pairing_changed, persistent_data_directory, process_unpair, refresh, write_data

## FeatureMap (19)
add_probed_protocol, all_features_loaded, clear, combine_feature_by_id, detect_all_features_loaded, existing_feature_at_index, existing_feature_with_id, existing_features, feature_count, feature_protocols, has_feature_protocol, loaded_features, primary_feature_protocol, probed_feature_protocols, protocol_feature_index_range, set_feature_at_index, set_feature_count, set_feature_id_not_present, set_probe_complete

## HardwareDevice (18)
activity, commandTimeoutInMs, common_ancestor, denied, expected_piece_mask, handle, hardware_reset, lastResponseTimeMs, owned_by_bus, paths, piece_max_write_size, request_stop, setActualResponseTimeMs, storeCommandTime, this_piece, transport_protocol, verify_connection_following_timeout, wait_for_idle

## future_shared_state_void (17)
add_blocked_executor, add_callback, add_required_executor, deadlock_check, detect_memory_overwrite, future_added, future_log, future_removed, get, get_required, ignore, make_ready, set_exception, set_parent, set_value, showgraph, wait

## LogBuffer (17)
discard, dump, dump_messages, enlarge_buffer_if_necessary, g, get_fpLog_mutex, insert, insert_debug, insert_nonstatic, logthreadproc, output, output_from_oldest_buffer, report_overruns, set_continuous_output, shutdown, shutting_down, static_init

## XLogPlatformSpecific (12)
getLogPath, getLogSettings, getProcessId, getProcessName, getProcessStartTime, getThreadId, initTags, nice, outputToConsole, purgeOldLogFiles, username, vsnprintf_logerr

## HardwareBus (11)
enumerate_devices, enumerating, handle, hides_pairing, persistent_data_directory, refresh, reports_pieces, request_stop, secondary_busses, set_enumerating, wait_for_idle

## BtSerialBus (10)
devices, devices_from_btdev, lazyStart, onBTConnected, on_bt_unpair, on_subscribe, paired_devices, reports_pieces, setupNotifications, thread_proc

## DelayConnect (9)
drop_requests, enable, enabled, on_connect_should_hide, on_connected_should_hide, on_disconnect, on_response, set_executor, start

## ErrorStatus (8)
capture, code, de_except, extract, params, str, sys, what

## job_queue_impl (8)
destroy_detached_thread, destroy_joinable_thread, destroy_joined_thread, destroy_non_joinable_thread, run_job, set_current_thread_name, stop, thread_proc

## Timer (8)
_set_canceled, _start, _stop, create, start, start_if_inactive, stop, timer_thread_proc

## CombinerBus (7)
devices, hides_pairing, onPlug, onPowerChange, onUnplug, on_subscribe, secondary_busses

## runloop_executor (7)
call_from_runloop, reuse, start, stop, use_refcount, use_weakref, weakref

## runloop_executor_impl (7)
call_from_runloop, reuse, run_job, start, stop, use_refcount, use_weakref

## BtUnpairDetector (5)
on_subscribe, on_unsubscribe, set_runloop, start, stop

## Configuration (4)
add_centurion_device, get, get_centurion_devices, set

## HardwareSecondaryBus (4)
ble_arrival, ble_monitor_report, ble_removal, process_wm_devicechange

## job (4)
execute, fail, get_invoker, name

## MacOSUtil (4)
bluetooth_api_mutex, instance, iohid_api_mutex, stringFromCFString

## uc_observer (3)
enable, is_keyboard_diverted, is_mouse_diverted

## CenturionPacketLayer (3)
onFastDisconnect, onRead, write

## Centurion0003SubdevicePlain (3)
onMessageEvent, transport_protocol, write

## executor (3)
get_executor_impl, run_job, weakref

## job_queue (3)
set_current_thread_name, stop, swap

