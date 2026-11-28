# Протокол устройств Logi Options+ — единый свод

Реверс-инжиниринг транспортного и прикладного протокола агента **logioptionsplus_agent**
(Logi Options+ 2.9.1013853, macOS, arm64-срез). Источник — код агента
плюс точечное чтение машинного кода и секции `__DATA` (`tools/readvm.py`)
там, где в коде не сохранялись константы.

Это сводный документ: он самодостаточен для общей картины и ссылается на детальные заметки
(`notes/01-transport.md`, `03-transport-deep.md`, `hidpp10.md`, `02-feature-functions.md`,
`00-index.md`, `features/*.md`) для побайтовых разборов.

Пометки: без пометки — прочитано в коде; **[маш.код]** — восстановлено из машинного кода;
**[строки]** — выведено из строк логов; **[?]** — не доказано кодом / нет в бинарнике.

---

## 1. Обзор: три протокола, один стек

Агент говорит с устройствами через библиотеку `devio`. Поверх ОС-транспорта (IOKit HID /
CoreBluetooth) работают **три разных провода**, выбираемых по полю `FeatureProtocol`:

| FeatureProtocol | Имя (из бинарника) | Провод | Report ID |
|---|---|---|---|
| 1 | `Combined` | комбинированный режим [?] | — |
| 2 | `HID++ 1.0` | регистровый протокол ресивера | `0x10`/`0x11` |
| 3 | `HID++ 2.0` | фич-протокол | `0x10`/`0x11` |
| 4 | `Centurion++` | протокол Centurion (аудио) | своё кадрирование |
| 5 | `VLP` | Very Long Packet | `0x13` |

- **HID++ 2.0** — основной протокол (мыши, клавиатуры, гейминг). Фичи адресуются по индексу,
 функции — по номеру. Раздел 3.
- **HID++ 1.0** — регистровый, для ресиверов Unifying/BLE Pro (пэйринг, DFU, сессии). Раздел 4.
- **Centurion++ / VLP** — для аудиоустройств и длинных пакетов. Разделы 2.4, 2.5.
- **Приложение↔агент** — отдельный внешний слой над проводом устройства: Electron-UI ↔ демон
 по локальному сокету (кадрирование LogiConn, REST-JSON), аутентификация клиента по подписи кода. Раздел 2.7.

Слои (из `01-transport.md`):

| Слой | Классы | Назначение |
|---|---|---|
| ОС | `MacOSBus`, `MacOSDevice` | IOKit HID: перечисление, отчёты, BT |
| Шина | `UnifyingBus`, `BleppBus`, `AccessoryBus`, `BtSerialBus`, `CombinerBus` | ресиверы, BLE, аксессуары |
| Запрос | `DeviceRequest` | один запрос-ответ, сверка, многопакетность |
| Устройство | `Device`, `FeatureMap` | выбор протокола, таблица фич, SWID |
| Фича | `Feature`, `FeatureXXXXName` | сборка команды, разбор ответа |
| HID++ 1.0 | `HPP10Command` | регистры ресивера |
| Centurion | `CenturionPacketLayer`, `CenturionTransport` | отдельный провод |

---

## 2. Транспорт

### 2.1 Заголовок команды HID++ 2.0 — `Feature::createFeatureCommand` @ 1001dc9c0

```
байт 0 report ID 0x10 (короткий, 7 байт) | 0x11 (длинный, 20) | 0x13 (VLP)
байт 1 индекс устр. 0xFF по умолчанию
байт 2 индекс фичи поле Feature+0x8c (НЕ сам feature-id — индекс из таблицы фич)
байт 3 (функция << 4) | SWID
байт 4+ параметры ← все смещения в features/*.md считаются отсюда
```

- Report ID выбирается по `FeatureProtocol` фичи (`Feature+0xa4`): 5 → `0x13` (VLP), иначе `0x10`;
 если при `0x10` длина > 7 байт → повышается до `0x11`.
- Индекс устройства `0xFF` в заголовке; `UnifyingDevice::write` @ 1002af02c перезаписывает его
 на `(слот ресивера)+1`.
- **SWID** (software id) — младшие 4 бита байта 3 (`DeviceRequest::set_swid` @ 1001c9a74). Берётся
 у устройства (vtable+0xc0). При неожиданном ответе со своим SWID библиотека меняет SWID и шлёт
 ping; ответы с чужим SWID считаются чужого ПО и игнорируются.

### 2.2 Индекс фичи и функции (HID++ 2.0)

- Feature-id (напр. `0x1b04`) → **индекс** в таблице фич устройства через корневую фичу
 `0x0000 Root` (`GetFeature`). Индекс кладётся в байт 2, сам id по проводу не ходит.
- Номер функции кодируется в старшем ниббле байта 3: `(функция<<4)|SWID`.
- **Sync vs async** (`02-feature-functions.md`): синхронный вызов идёт через `vtable+0x18`
 (`(**(this+0x18))(this,<func>,&params,&resp,<cached>)`), асинхронный — через `vtable+0x38`.
 Номер функции для async-методов извлекается из `mov w1,#<n>` перед вызовом.

### 2.3 Сверка ответа, ping, многопакетность

- **Сверка** — `DeviceRequest::matches_response` @ 1001c9a94: совпадение байтов 1/2/3.
 Байт 2 ответа `0xFF` → ошибка HID++ 2.0 (байты 3,4 = байты 2,3 запроса); `0x8F` → ошибка
 HID++ 1.0.
- **Ping** — `build_ping_request` @ 1001cea60: протокол 3 → `0x10`, 7 байт, байт3 `0x10|swid`;
 протокол 5 → `0x13`, 12 байт, байт3 `0x20|swid`, контроль в байтах 4–11; байты 1–2 всегда
 `FF 00` (индекс по умолчанию + корневая фича).
- **VLP (report 0x13)** — `next_command_packet` @ 1001ced28: после 4-байтового заголовка идёт
 байт последовательности: бит7=первый, бит6=последний, бит5=всегда 1 [?], биты0–3=номер пакета.

### 2.4 Centurion (аудио, TransportProtocol=2)

Два слоя над устройством (`03-transport-deep.md` §3):
- `CenturionTransport::write` @ 1000a2774 — срезает индекс устройства (`buf[1]`), а при шине
 типа 5 и report id (`buf[0]`), вставляет device-specific **префикс** и опц. контрольный байт.
- `CenturionPacketLayer` @ 10009c60c — режет payload на порции по `0x3b4` байт, каждой даёт
 управляющий байт `ctrl=(seq<<1)|more`. На чтении (`onRead`): порция данных `[0..0x3b4)`, затем
 `ctrl` в хвосте; `seq=ctrl>>1`, `more=ctrl&1`; сборка с проверкой номера.

### 2.5 BLE напрямую (`BleppBus`/`BleppDevice`, TransportProtocol=1=HID++, bus_type=3)

По BLE идёт тот же HID++ 2.0, но report id в GATT-пакете не передаётся (`03-transport-deep.md` §4):
- `write` @ 10023433c — срезает первые 2 байта (report id + индекс), остаток пишет в
 GATT-характеристику; payload ≤ 18 байт.
- `on_blepp_report` @ 100233a24 — восстанавливает HID++-кадр, добавляя `0x11 0xFF` в начало
 (длинный report + индекс `0xFF`). Короткий `0x10` по BLE не используется.
- Спаренность — по совпадению имени в системном списке BT (`is_paired_device_with_name`).

### 2.6 Перечисления и зондирование протокола [маш.код]

Имена enum'ов восстановлены из таблиц строк (`03-transport-deep.md` §1):

| enum | значения |
|---|---|
| `FeatureProtocol` (Feature+0xa4) | 1 Combined, 2 HID++ 1.0, 3 HID++ 2.0, 4 Centurion++, 5 VLP |
| `TransportProtocol` | 0 Unknown, 1 HID++, 2 Centurion |
| `DeviceInterface` (ключ payload-size map) | 1 NotVLP, 2 NormalVLP, 3 ExtendedVLP |

**`Device::probe_protocol` @ 1000db2fc:** для протоколов 1/2/4 корневая фича `0x0000` регистрируется
сразу, без обмена с устройством. Для 3 — делается «TargetSw probe» (функция 1 корневой фичи,
читает `protocol`/`targetsw`); зарегистрированный протокол при этом остаётся равным запрошенному.
Для 5 (VLP) корень — фича `0x0102`, зондирование через `ProtocolCapabilities`.

### 2.7 Локальный транспорт приложение↔агент — LogiConn [дизасм main.js + agent, эмпирически 2026-11-27]

Это **внешний** слой, стоящий над проводом устройства: Electron-UI ↔ нативный демон
`logioptionsplus_agent`. Демон сам говорит с железом по §2.1–2.6; UI общается только с демоном.
Разобрано прогоном извлечённого рендерера против живого агента через самодельный прокси.

**Адрес сокета.** `main.js:N(name)` строит путь `/tmp/<name>-<MD5(username)>` (macOS/unix domain
socket) либо `\\.\pipe\<name>-<md5>` (Windows named pipe). Отдельные сокеты на сервис:
`logitech_kiros_agent` (основной), `logitech_kiros_logivoice` (голос), плюс CC-сокет окна
конфигурации. Клиент — **сырой `net.createConnection`**, никакого WebSocket/HTTP на этом сокете нет.

**Кадрирование (LogiConn).** Длина-префиксные кадры, конечный автомат
`START → PROTO_HEADER → PROTO_PAYLOAD → MESSAGE_HEADER → PAYLOAD`:

```
[4B total length, LE] = protoLen + payloadLen + 8 (на RX поле читается и игнорируется)
[4B protoLen, BE]
[protoLen байт] протокол-тег, на практике "json"
[4B payloadLen, BE]
[payloadLen байт] payload
```

Обрабатывается только тег `json`; прочие → лог `network - processPayload - Unsupported Protocol`.
(Магия `4C6F6769436F6E6E` = ASCII «LogiConn» встречается в соседнем варианте фреймера.)

**Слой сообщений — REST поверх сокета (JSON).** Первый реальный запрос рендерера:
`{"msg_id":"1","verb":"GET","path":"/permissions"}`. Поля: `msg_id` (строка-счётчик), `verb`
(GET/…), `path` (маршрут: `/permissions`, `/flow/<id>/device_peer_status[_changed]`, …). Ответ —
JSON, который `main.js` парсит и отдаёт рендереру через IPC.

**Мост в рендерере.** `preload` экспонирует `electronNet`/`electronCC`/`electronVoice` как
`{connect, createConnection, getState, onOpen, onClose, onError, onMessage, send}` — тонкие обёртки
над `ipcRenderer`; весь сокет и фреймер живут в main-процессе (события `SOCKET_OPEN/CLOSE/ERROR/
ON_MESSAGE`, `SOCKET_SEND`, `SOCKET_GET_STATE`).

**Аутентификация клиента — по подписи кода, не по токену.** Агент принимает соединение, читает
первый запрос и проверяет **подпись подключившегося процесса**, после чего рвёт чужих. Строки
агента: `-- unauthorized remote connection: %s`, `Connection rejected`, `BUNDLE_ID`,
`(bundleId) detected application path (%s): %s`, `Options app is whitelisted? %d`, флаги
`:VRFY-PEER` / `:NO-VRFY-PEER` / `:VRFY-STATUS`, и Designated Requirement
`anchor apple generic and certificate leaf[subject.O] = "<организация Logitech>"`. Поток: accept →
прочитать кадр → по audit-token получить PID пира → путь/bundle-id → `SecCode` против DR →
`reject`, если процесс не подписан Logitech. Неподписанный клиент (например, релей) отбрасывается
сразу после первого кадра. **Эмпирически:** кадр и `GET /permissions` агент принял на проводе, но
соединение закрыл на codesign-проверке.

> Отдельная строка `' does not match temporary token='` + `Sec-WebSocket-Protocol` относится к
> **другому** эндпоинту — TCP-WebSocket-серверу агента (слушает `*:59869`, вероятно для
> веб/плагин-интеграций). Локальный UI им не пользуется: его сокет закрыт codesign-гейтом, а не токеном.

---

## 3. HID++ 2.0 — модель фич

- Устройство публикует набор фич; каждая — класс `devio::FeatureXXXXName`. Всего в сборке
 **147 классов фич** (142 уникальных id — пять id делят по два класса: 0000, 0001, 0003, 0103,
 1F1F — обычный HID++ и Centurion-вариант).
- **Запрос:** заголовок (2.1) + параметры с байта 4. Числа по умолчанию **big-endian**; float
 кодируются как целые с фиксированным масштабом и насыщением (см. 5).
- **Ответ:** сверка по заголовку, поля читаются с байта 4.
- **Уведомления** (device→host) приходят в `onFeatureReport(int event, vector<Byte> payload)`:
 `event` — селектор подтипа, дальше раскладка payload (см. 6).

Полная карта функций по каждой фиче — в `02-feature-functions.md`; побайтовые запросы/ответы —
в `features/<id>-<Name>.md`. Каталог — раздел 7.

---

## 4. HID++ 1.0 — регистровый протокол (`HPP10Command`)

Сырой регистровый отчёт, смещения **от байта 0** (`hidpp10.md`):

```
байт 0 report ID 0x10 короткий (7 байт) | 0x11 длинный (20 = 0x14)
байт 1 индекс устр. 0xFF (затирается шиной на слот+1)
байт 2 sub-id 0x80 SetReg · 0x81 GetReg · 0x82 SetLongReg · 0x83 GetLongReg
байт 3 адрес регистра
байт 4+ значение
```

Заголовки большинства методов лежат константой в `__DATA` — разрешены чтением секции
(`tools/readvm.py`), каждый = `[report_id, 0xFF, sub_id, register]`. Ключевые:

| Регистр | sub-id | Методы |
|---|---|---|
| 0x02 | Set/Get | receiver_connection_state |
| 0xB5 | GetLong | paired_device_name, pairing_info, ble_pro pairing_info |
| 0xB2 | SetReg | open_lock / close_lock / unpair |
| 0xC0 | Get/Set | ble_pro discovery |
| 0xC1 | SetLong | ble_pro pair / unpair / cancel |
| 0xF5 | Get/SetLong | read/set_dfu_control |
| 0xF7 | SetLong | start_session |
| 0xF8 | SetLong | set_passwd0 |
| 0xF9/0xFA | Set/Get | mdf features |
| 0xF4/0xFB/0xFC | GetLong | receiver firmware / unique id / software extra info |
| 0xF0 | SetReg | enter_dfu |

- `ble_pro_pair`: BLE-адрес (6 байт) кладётся **реверсом** в смещения 6–11.
- `start_session`/`set_passwd0`: payload (≤16 байт) в смещения 4–19, ответ `out←resp[4]`.
- Разбор большинства **ответов** идёт в async-лямбдах и прослежен частично [?].

---

## 5. Соглашения кодирования полей

Выжимка из `features/*.md` — как значения ложатся в байты:

- **Порядок байт:** по умолчанию **big-endian** (старший байт первым). Исключения помечаются
 в конкретной фиче (напр. HID++ 1.0 activity-данные — little-endian [?]; событие 1982 подсветки
 — LE-копия без свопа).
- **float → целое:** фиксированный масштаб с насыщением. Типовые: `×65535` (0..1 в u16),
 `×32767` (знаковое s16, напр. magnitude ForceFeedback), `×255` (u8, яркость/уровень).
 Насыщение клампом в границы диапазона.
- **Флаги в одном байте:** упаковка вида `type&0xf | (axis&7)<<4 | бит7`.
- **«NEON-перестановки» — миф.** машинный код часто выглядит как SIMD-перестановка обычных операций.
 Проверено на **6 фичах** (8123, 6100, 6501, 1A01, 2202, 8071): во всех случаях это оказалось
 либо расширение байта до u32 (`TBL` zero-extend), либо скалярный BE-своп (`x>>8|x<<8`), либо
 знаковый сдвиг (`USHL` с отрицательной константой), либо inline-рост `std::vector`. Настоящей
 упакованной/перемешанной раскладки в протоколе **нет** — см. раздел 6.

---

## 6. Разобранные нетривиальные узлы

Узлы, где распаковка была спрятана за SIMD/jump-таблицами и восстановлена явно:

- **0x8123 ForceFeedback** ([детали](features/8123-ForceFeedback.md)):
 - уведомление `onFeatureReport` — массив отсчётов силы: байт 0 = N, далее N байт, каждый
 расширяется до u32 (`TBL` zero-extend, не перестановка);
 - magnitude в `downloadEffect*` — пара `float×32767` s16 BE (2 байта) + `float×255` u8 (1 байт),
 слитая в один `smin`/`smax`; границы прочитаны из `__DATA`.
- **0x6100 TouchPadRawXY** ([детали](features/6100-TouchPadRawXY.md)): две касательные точки,
 X/Y со знаковым расширением **13 или 14 бит** по `rawReportState==0x41`; «NEON» =
 `NEON_ushl` с константой `−4/−6` = два скалярных сдвига.
- **0x6501 Gestures** ([детали](features/6501-Gestures.md)): структура `GestureInfo` (0x90 байт),
 типы полей 1/2/3, 7 веток `GestureReport`, `decode_field` (N бит MSB-first / переменная длина
 с zig-zag). divert report index — BE-своп в `GestureInfo+0x8c`.
- **0x8070 / 0x8071 RGB** ([8070](features/8070-ColorLEDEffects.md) ·
 [8071](features/8071-RGBEffects.md)): оба отдают весь payload в `Report` без разбора полей.
 У 8071 jump-таблицу (4 события) не удалось восстановить автоматически — восстановлена вручную из машинного кода: все
 четыре обработчика копируют payload целиком, **ноль** извлечений полей. Дескриптор эффекта —
 непрозрачный `std::vector<Byte>` из верхнего слоя.
- **0x1A01 3DSensor** ([детали](features/1A01-3DSensor.md)): маршрутизация по `event` 0/1/2,
 поля u16 BE (скаляр, не NEON); отмечен потенциальный OOB.
- **0x2202 ExtendedAdjustableDPI** ([детали](features/2202-ExtendedAdjustableDPI.md)): события 0/1,
 DPU16 BE, сентинел `0x8000` (обнуление + внутренний флаг).
- **0x1982 / 0x1983 подсветка**: событие `id==0`, скаляр; событие копирует без свопа, тогда как
 `GetBacklightConfig` читает те же байты со свопом в BE.

### Внешние парсеры (не фич-команды)

- **0x0103 Memfault** ([детали](features/0103-Memfault.md)): `submoduleInfoFromBytes`
 (байт0=N, далее N флагов), `chunkDataFromBytes` (u16 gate на 0, данные с offset 2).
- **0x8370 MicrophoneGainAdjust** ([детали](features/8370-MicrophoneGainAdjust.md)):
 `parse_feature_info` — switch по FeatureID (0=bool, 1–4=байт, 5/6/7=флаги+два u16 BE).

---

## 7. Каталог фич (по диапазонам)

142 уникальных id. «Ф» — число функций. Полная таблица со ссылками — `00-index.md`.

**0x00xx — корень, фич-сет, DFU, идентификация, пэйринг:** 0000 Root(3), 0001 FeatureSet(3),
0002 EngTest(3), 0003 FirmwareInfo(11), 0005 DeviceNameType(1), 0007 DeviceFriendlyName(3),
0008 SwitchAndKeepAlive(2), 0009 Subdevices(3), 0011 PropertyAccess(3), 0020 ConfigChange(1),
0021 CryptoIdentifier(1), 00C0–00C3 DFUControl, 00D0 DFU(2), 00D1 ResumableDFU(6).
Centurion-варианты: 0000 CenturionRoot, 0001 CenturionFeatureSet, 0003 CentPPBridge(4).

**0x01xx — Centurion (аудио):** 0100 DeviceInfo(7), 0101 DeviceName(3), 0102 Root(6),
0103 FeatureSet(5)/Memfault(1), 0104 BatterySOC(7).

**0x03xx–0x07xx:** 0305 BtHostInfo(3), 0309 LightSpeedPairing(2), 030A BTGamingMode(1),
0631 TifaDoNotDisturb(1), 0700 FitsMolding(1), 0701 TWBudsTapControl(3).

**0x1xxx — батарея, подсветка, клавиши, хосты, прошивка, датчики:** 1000 BatteryUnifiedLevelStatus(4),
1001 BatteryVoltage(2), 1004 UnifiedBattery(6), 1010 ChargingControl(1), 1300 LEDControl(7),
1500 ForcePairing(2), 1701 UserActivityMonitoring(3), 1800 GenericTest(2), 1801 ManufacturingMode(1),
1802 DeviceReset, 1805 OOBState, 1806/1807 Configurable(Device)Properties(3), 1814 ChangeHost(3),
1815 HostsInfos(6), 1816 BleProPrepairing(2), 1890 RfTest(13), 1894 LightspeedDevicePairing(8),
1895 ReceiverNotifications(4), 18A1 LEDState(5), 1981/1983 KeyboardBacklight(3), 1982 Backlight(10),
1990 IlluminationLight(5), 19B0 HapticFeedback(8), 19C0 ForceSensingButton(8), 1A00 PresenterControl(11),
1A01 3DSensor(11), 1B00/1B03/1B04 SpecialKeys, 1B06 SpecialKeysAndButtons(8), 1B07 SpecialMouse(3),
1B10 ControlList(8), 1BC0 ReportHIDUsages(4), 1C00 PersistentRemappableAction(7), 1D4B WirelessStatus(3),
1E00 EnableHiddenFeatures(1), 1F1F FirmwareProperties(6), 1F20 ADCMeasurement(3).

**0x2xxx — мышь (колёса, DPI, трекинг):** 2005 ButtonSwapCancel(1), 2006 PointerAxesOrientation(1),
2110 SmartShift(2), 2111 SmartShiftWithTunableTorque(5), 2121 HiResWheel(4), 2130 RatchetWheel(2),
2150 Thumbwheel(7), 2201 AdjustableDPI(3), 2202 ExtendedAdjustableDPI(11), 2205 PointerMotionScaling(1),
2230 AngleSnapping(1), 2240 SurfaceTuning(4), 2250 AnalysisMode(5), 2400 HybridTracking(9).

**0x4xxx — клавиатура:** 40A0/40A2/40A3 FnInversion, 4220 LockKeyState(1), 4303 LuxReport(4),
4521 DisableKeys(1), 4522 DisableKeysByUsage(2), 4530 DualPlatform(1), 4531 MultiPlatform(7),
4540 KBLayout(1), 4600 Crown(6), 4610 MultiRoller(5).

**0x6xxx — жесты и тачпад:** 6010/6012 Gestures(4), 6100 TouchPadRawXY(11), 6500 Gestures(5),
6501 Gestures(9).

**0x8xxx — гейминг, RGB, руль/педали, аудио:** 8010 Gkey, 8020 Mkeys, 8030 MR, 8040 BrightnessControl(3),
8060 ReportRate, 8061 ExtendedAdjustableReportRate(2), 8070 ColorLEDEffects(7), 8071 RGBEffects(10),
807A RpmIndicator(4), 807B RpmLedPattern(5), 8080/8081 PerKeyLighting, 8088 MultiLightbar(2),
8090 ModeStatus, 80A3 LegacyAxisResponseCurve(6), 80A4 AxisResponseCurve(8), 80D0 CombinedPedals,
8100 OnboardProfiles(9), 8110 MouseButtonSpy, 8111 LatencyMonitoring(3), 8120 GamingAttachments,
8123 ForceFeedback(10), 8127 DualClutch(6), 812C WheelCenterPosition, 8130 DisplayGameData(3),
8131 CenterSpring, 8132 AxisMapping(5), 8133 GlobalDamping, 8134 BrakeForce, 8135 PedalStatus,
8136 TorqueLimit, 8137 ConfigurationProfiles(3), 8138 OperatingRange(3), 8139 TrueForce(2),
8300 Sidetone(3), 8305 BassTone, 8310 Equalizer(5), 8320 JackDetection(2), 8330 MicrophonePolarPattern(5),
8350 MicrophoneBlendAdjust(4), 8360 MicrophoneHeadphoneAdjust(4), 8370 MicrophoneGainAdjust(4).

**0x9xxx — тесты сенсора:** 9001 TestPMW3816(2).

---

## 8. Границы разбора

Что **не восстановимо из этих артефактов** (и почему это не пробел анализа):

- **Семантические имена части полей `[?]`** — в бинарнике их нет: аргументы безымянные
 (`param_N`), строки трассировки именуют методы/колбэки, а не поля; описания устройств агент
 тянет по сети из депо в рантайме. Битовые позиции / размеры / знаковость / порядок байт при
 этом разобраны везде.
- **Разбор ряда async-ответов HID++ 1.0** — в лямбдах-продолжениях, прослежен частично.
- **Windows-сборка** — в скачанном файле только онлайн-загрузчик WiX Burn, самого продукта нет.
- **Отдельные транспортные детали** — `targetsw` из TargetSw, `process_VLP_ProtocolCapabilities`,
 формула контрольного байта Centurion, enum `bus_type` (тип 5).

Весь бит-паковый код обработчиков отчётов разобран; «загадочной» NEON-упаковки в протоколе не
осталось (раздел 5).

---

## Приложение: инструменты и источники

- `tools/readvm.py` — чтение байт по VM-адресу из Mach-O (`__DATA`-константы); `tools/carve_protos.py` — извлечение protobuf-дескрипторов из бинарника.
- Детальные заметки: [00-index.md](00-index.md) (каталог + ссылки), [01-transport.md](01-transport.md),
 [03-transport-deep.md](03-transport-deep.md), [02-feature-functions.md](02-feature-functions.md),
 [hidpp10.md](hidpp10.md), [features/](features/).
- Прикладной слой (не провод): [04-ui-mapping.md](04-ui-mapping.md) (Electron IPC),
 [05-protobuf.md](05-protobuf.md), [07-design.md](07-design.md).
