# Транспорт devio — углублённо (Logi Options+ 2.9.1013853, агент, arm64)

Продолжение `01-transport.md`. Источник — код агента плюс точечное
чтение машинного кода агента для восстановления
констант, которые в коде не сохранились. Адреса — виртуальные адреса arm64-среза.

Статус пометок: **[код]** — прочитано в коде, **[маш.код]** — восстановлено из
машинного кода, **[строки]** — из строк логов, **[?]** — выведено/не доказано.

---

## 1. Перечисления `FeatureProtocol`, `TransportProtocol`, `DeviceInterface` [маш.код]

Три отдельных enum'а имеют функции-имена, каждая из которых индексирует таблицу
указателей на C-строки. Значения восстановлены из этих таблиц.

### `FeatureProtocol` — `devio::feature_protocol_name` @ 1001db0e0

Код: `w = *val; if ((w-1) u<= 4) return table[w-1]; else return "Unknown Feature Protocol"`.
То есть допустимые значения 1..5.

| Значение | Имя строки | Пояснение |
|---|---|---|
| 1 | `Combined` | комбинированный/смешанный режим [?] |
| 2 | `HID++ 1.0` | регистровый протокол ресивера (`HPP10Command`) |
| 3 | `HID++ 2.0` | фич-протокол, report id 0x10/0x11 |
| 4 | `Centurion++` | протокол Centurion |
| 5 | `VLP` | Very Long Packet, report id 0x13 |
| 0 или >5 | `Unknown Feature Protocol` | |

Хранится в `Feature+0xa4` (конструктор `Feature::Feature` @ 1001db27c: `str w5,[x19,#0xa4]`).
Согласуется с `01-transport.md`: `build_ping_request`/`createFeatureCommand` для протокола 5
дают report id 0x13 (VLP), для 3 — 0x10 (HID++ 2.0). Проверено в `build_ping_request`
@ 1001cea60: `bVar5 = param_4 != 5` → длина 0xc и report 0x13 при VLP, иначе 7 и 0x10;
отдельная ветка `if (local_68 == 3)` кладёт контрольный байт в смещение 6.

### `TransportProtocol` — `devio::transport_protocol_name` @ 1001db16c

Код: `w = *val; if (w u<= 2) return table[w]; else return "Unknown Transport Protocol"`.
Индексация прямая (без вычитания 1).

| Значение | Имя строки | Доказательство |
|---|---|---|
| 0 | `Unknown` | |
| 1 | `HID++` | `BleppDevice::transport_protocol` @ 1002354b0 возвращает 1 |
| 2 | `Centurion` | `Centurion0003SubdevicePlain::transport_protocol` @ 100096e3c возвращает 2 |
| >2 | `Unknown Transport Protocol` | |

Это транспортный протокол устройства (HID++ против Centurion), не путать с
`FeatureProtocol` конкретной фичи.

### `DeviceInterface` — `devio::device_interface_name` @ 1001db1f0

Код: `w = *val; if ((w-1) u<= 2) return table[w-1]; else return "Unknown"`.
Допустимые значения 1..3.

| Значение | Имя строки | Пояснение |
|---|---|---|
| 1 | `NotVLP` | интерфейс без поддержки VLP |
| 2 | `NormalVLP` | обычный VLP |
| 3 | `ExtendedVLP` | расширенный VLP |
| 0 или >3 | `Unknown` | |

То есть `DeviceInterface` классифицирует не «вид шины» (USB/BT), а способность интерфейса
к VLP. Используется как ключ `std::map` в `Device::feature_payload_per_packet` и
`BleppDevice::output_payload_sizes` @ 100235380 (`map<DeviceInterface, unsigned int>`),
а также в `MacOSDevice::set_report_id_type_payload` (xTrace «report id 0x%02x has
interface %s payload size %d»).

**Поправка к `01-transport.md`:** имена `FeatureProtocol` теперь известны (там стояло [?]):
протокол 3 в таблице ping = HID++ 2.0, протокол 5 = VLP.

---

## 2. `Device::probe_protocol` @ 1000db2fc [код + дизасм]

Сигнатура: `future<void> probe_protocol(FeatureProtocol)` (аргумент — `local_204`).
Логирует «enter, protocol %s». Весь выбор ветви — по значению аргумента.

### Общая структура

```
if (protocol != 5) { // не-VLP
 if (device+0x550 == 0) создать корневую фичу Feature0000 на этом протоколе
 cast → IFeature0000Root (иначе исключение "cannot cast root feature")
 if (protocol != 3) { // Combined(1), HID++1.0(2), Centurion++(4)
 set root feature protocol to %s
 FeatureMap::set_feature_at_index(0, 0, root, protocol)
 FeatureMap::add_probed_protocol(protocol)
 "exit, probe complete" // готово сразу, без обмена с устройством
 } else { // protocol == 3 (HID++ 2.0)
 "performing TargetSw probe"
 root->vtable+0x18 // Feature0000Root::TargetSw, функция 1
.then(process_TargetSw_results)
 }
} else { // protocol == 5 (VLP)
 Feature::create_feature(0x102, 0, …, 5) // Feature0102Root — корень VLP
 cast → IFeature0102Root (иначе исключение)
 "performing ProtocolCapabilities probe"
 root->vtable+0x18 // IFeature0102Root::ProtocolCapabilities
.then(process_VLP_ProtocolCapabilities)
}
```

Ключевые наблюдения:

- **Корневая фича зависит от протокола.** Для HID++ (1/2/3) создаётся фича id `0x0000`
 (`Feature0000Root`); для VLP (5) — фича id `0x0102` (`Feature0102Root`,
 строки `create_feature(0x102,…)` @ Device.c:26143). Для Centurion (4) ветка та же,
 что и для 1/2, то есть root 0x0000 на протоколе 4 регистрируется без запроса [?].
- **Обмен с устройством идёт только для протоколов 3 и 5.** Для 1, 2, 4 функция
 регистрирует корневую фичу на заданном протоколе и сразу завершает future
 (promise::set_value). Round-trip не выполняется.

### Шаг «TargetSw probe» (protocol == 3) [маш.код]

Продолжение `process_TargetSw_results` — лямбда
`probe_protocol::$_1`, настоящее тело @ 10015edb8
(`…TargetSwResponse…probe_protocol…$_1…clEv`). Разобрано по дизасму:

1. Дождаться `future<IFeature0000Root::TargetSwResponse>`, взять результат
 (`future_shared_state::get`). Ответ TargetSw несёт два байта: `protocol` и `targetsw`
 (строки `Feature0000Root::TargetSw -> protocol = %d, targetsw = %d`).
2. Залогировать `feature_protocol_name` (строка `process_TargetSw_results, HPP1…` — это имя
 шага для трассировки, не логика выбора).
3. `w4 = *(x20+0x18)` — **протокол из capture лямбды**, а не из ответа. Capture заполнялся
 значением `local_204` (= 3) при создании продолжения. То есть зарегистрированный
 `FeatureProtocol` равен входному (HID++ 2.0), ответ TargetSw при этом **не переопределяет**
 протокол в этой сборке [маш.код].
4. `FeatureMap::set_feature_at_index(index=0, featureId=0, root, protocol=3)` @ 1001e411c.
5. `FeatureMap::add_probed_protocol(3)` @ 1001e22a8.
6. `promise<void>::set_value` — probe завершён.

Итог: TargetSw служит проверкой того, что устройство действительно отвечает по HID++ 2.0
(функция 1 корневой фичи), и считывает поле `targetsw` (идентификатор целевого ПО/режима);
сам выбор `FeatureProtocol` остаётся равным запрошенному. Значения `protocol`/`targetsw`
из ответа логируются и сохраняются обработчиком ответа; как именно `targetsw` влияет на
дальнейшую работу — **не разобрано [?]**.

### Шаг «ProtocolCapabilities probe» (protocol == 5)

Для VLP вместо TargetSw вызывается `IFeature0102Root::ProtocolCapabilities`
(vtable+0x18 у Feature0102Root), результат — `ProtocolCapabilitiesResponse`, продолжение
`process_VLP_ProtocolCapabilities`. Детали разбора ответа не читались [?], но по симметрии
с ветвью HID++ ожидается регистрация root 0x0102 на протоколе 5 и `add_probed_protocol(5)`.

Также в функции есть защита `if (device+0x550 == 0)` — корневая фича создаётся только если
её ещё нет.

---

## 3. Centurion: кадрирование пакета [код + дизасм]

Centurion — отдельный транспорт (TransportProtocol = 2). Над аппаратным устройством
стоят два слоя: `CenturionTransport` (переписывает «хидпп-подобный» буфер в формат
провода) и `CenturionPacketLayer` (нарезка на пакеты с последовательностью). Ниже —
`write` сверху вниз.

### `CenturionTransport::write(vector<Byte>, bool, DeviceInterface)` @ 1000a2774

Конструктор `CenturionTransport(shared_ptr<IHardwareDevice>, vector<Byte> prefix, bool flag)`
@ 1000a11d4 сохраняет: нижележащее устройство в `this+0x318`; вектор-префикс в
`this+0x350..0x360`; `flag` в `this+0x368`.

Преобразование входного буфера `buf` (команда в HID++-подобной раскладке):

1. Залогировать «original [W] was: %s».
2. **Удалить `buf[1]`** (индекс устройства): `memmove(buf+1, buf+2, size-2)` → `[b0, b2, b3, …]`.
3. `if (bus_type == 5)` **удалить `buf[0]`** (report id): `memmove(buf, buf+1, size-1)`.
 `bus_type` — виртуальный `AdapterDevice::bus_type` @ 100092020 (vtable+0x70),
 проксирует на нижнее устройство `this+0x318`. Это и есть «skip_report_id»: report id
 выбрасывается, когда шина имеет тип 5 [маш.код]. (У BLE `bus_type==3`, см. §4;
 что такое шина 5 — **[?]**.)
4. `if (this+0x368 != 0)` вставить один вычисленный байт в позицию `buf+1` — похоже на
 контрольную сумму/длину (`local_68 = ~buf[0] + (byte)size` по коду, точная
 формула **[?]**).
5. Вставить сохранённый **префикс** (`this+0x350..0x358`) в позицию `buf+1`.
6. Залогировать «converted [W] to: %s» и передать результат в `write` нижнего устройства
 (`this+0x318`, vtable+0x30).

Итого Centurion-транспорт выкидывает хидпп-шапку (индекс устройства, при шине 5 и report id)
и ставит device-specific префикс (+опц. контрольный байт).

### `CenturionPacketLayer::write` @ 10009c60c и `onRead` @ 10009e48c

Конструктор `CenturionPacketLayer(shared_ptr<IHardwareDevice>, uint a, uint b)` @ 10009b8e8:
`this+0x3b0 = a`, `this+0x3b4 = b`. `b` (0x3b4) — **размер полезной порции в пакете**,
`a` (0x3b0) — число служебных байт на пакет (в коде `a-1`), назначение [?].

**write** (нарезка на пакеты):
- Если `size(buf) < this+0x3b4` → исключение «data too short».
- Полезная нагрузка режется на порции по `0x3b4` байт. Каждая порция получает один
 **управляющий байт** `ctrl = (seq << 1) | 1`, где `seq` — номер порции (с 0). Порции с
 управляющими байтами конкатенируются в выходной вектор и отправляются вниз.
- Младший бит `ctrl` («more») на записи всегда 1 [маш.код]; точная семантика на записи [?].

**onRead** (сборка ответа) — здесь раскладка пакета видна точно:

```
смещение размер поле
0 0x3b4 порция данных (payload chunk)
0x3b4 1 управляющий байт ctrl
```

- Пакет короче `0x3b4 + 1` → сброс накопителя, выход.
- `ctrl = buf[0x3b4]`; `seq = ctrl >> 1`, `more = ctrl & 1`
 (строка «sequence is %d, more is %d»).
- `if (ctrl < 2)` (seq==0, первый пакет): сбросить ожидаемый номер (`this+0x368=0`),
 скопировать первую порцию `[0.. 0x3b4)` в накопитель `this+0x350`.
- `if (this+0x368 != seq)` → «ignoring packet with wrong sequence number, expecting %d»,
 пакет отбрасывается.
- Иначе дописать в накопитель хвост пакета `[0x3b4+1.. end)`
 (строка «response size now %zu»); `this+0x368 = (seq+1) & 0x7f`.
- Когда сборка завершена — «final response size %zu», накопленный буфер
 (`this+0x350..0x358`) доставляется наверх, «converted [R] to: %s».

### Отличие от HID++

HID++ 2.0 кадрирует команду 4-байтовым заголовком с report id 0x10/0x11/0x13, индексом
устройства, индексом фичи и `(функция<<4)|swid` (см. `01-transport.md`). Centurion не
использует этот заголовок: `CenturionTransport` срезает индекс устройства (и report id на
шине типа 5) и ставит device-specific префикс, а `CenturionPacketLayer` нарезает payload на
порции фиксированного размера `0x3b4`, снабжая каждую управляющим байтом
`(seq<<1)|more` (на чтении — в хвосте порции). Многопакетность в HID++ VLP выражается битами
в report id 0x13 (`next_command_packet`), в Centurion — отдельным байтом последовательности.

---

## 4. BLE напрямую: `BleppBus` / `BleppDevice` [код + дизасм]

BLE-устройство работает поверх CoreBluetooth (`CBPeripheral`, `CBCharacteristic`, `NSData`).
`BleppDevice::transport_protocol` @ 1002354b0 возвращает **1** (= HID++), `bus_type`
@ 100235370 возвращает **3** (= BLE; имя enum шины [?]). То есть по BLE идёт тот же HID++,
но report id в самом GATT-пакете не передаётся — он подразумевается характеристикой.

### Запись — `BleppDevice::write(vector<Byte>, bool, DeviceInterface)` @ 10023433c

- Если `this+0x2d0 == 0` (не подключено) → ошибка `NotConnected` (код 5).
- `if (size < 3)` → «skipping short report», тихий успех (ничего не пишется).
- Иначе **срезать первые 2 байта**: `memmove(buf, buf+2, size-2)` — убираются report id
 (байт 0) и индекс устройства (байт 1). Лог «writing last %zu bytes of report».
- Остаток через `dispatch_async` записывается в GATT-характеристику пира
 (блок `BleppDevice::write_block_invoke`).

### Чтение — `BleppBus::on_report` @ 10021335c → `BleppDevice::on_blepp_report` @ 100233a24

- `on_report(shared_ptr<CBPeripheral>, shared_ptr<NSData>)`: из `NSData` берутся `bytes`/
 `length`, по пиру (ключ-указатель) в дереве находится нужный `BleppDevice`, вызывается
 `on_blepp_report(bytes, length)`.
- `on_blepp_report(uchar*, int len)`:
 - `len < 1` → «invalid length», выход; `len > 0x12` (18) → «blepp report too long», выход.
 То есть полезная нагрузка BLE-отчёта ≤ 18 байт.
 - **Восстанавливает HID++-кадр**: формируется буфер `len+2` байт, в начало кладётся
 `0x11 0xFF` (`local_60 = 0xff11`, little-endian → байт0=0x11, байт1=0xFF), затем
 исходные `len` байт. Тем самым ответ получает report id **0x11** (длинный HID++) и
 индекс устройства **0xFF**. Короткий report id 0x10 на BLE не используется [маш.код].
 - Готовый вектор отдаётся наверх (`Producer<IIHardwareDevice::Read>`), параллельно
 эхом фиксируется как Write-трафик.

Симметрия: `write` срезает 2 головных байта, `on_blepp_report` их же (`11 FF`)
восстанавливает. Подписка на уведомления характеристики — `BleppDevice::set_notify`
@ 100233f70 (`dispatch_async` с блоком `set_notify_block_invoke`), благодаря чему приходят
отчёты.

### Определение спаренности

- `BleppBus::is_paired_device_with_name(NSString*)` @ 100218db4: перечисляет
 `[IOBluetoothDevice pairedDevices]` и сравнивает `name` каждого спаренного устройства с
 искомым. Возврат true, если найдено (лог «bluetooth device: %s is paired»), иначе false
 («no paired device named %s»). То есть устройство считается своим по совпадению имени в
 системном списке спаренных BT-устройств.
- Есть кэш спаренных BLE-устройств на диске: «loaded %zu paired BLE devices from persistent
 storage», «wrote paired cache to file %s».
- `BleppBus::detect_unpairings` / `detect_unpairings_after_delay` @ 10021b4b8 / 10021ab84:
 периодическая проверка отпадений; CoreBluetooth-пир без имени трактуется как
 неспаренный — «uuid %s has no named peripheral devices, must be unpaired». Полная логика
 (тайминги, сверка кэша) детально не разбиралась [?].

---

## Не разобрано

- Значение байта `targetsw` из ответа TargetSw и его влияние на дальнейшую работу устройства.
- Ветвь `process_VLP_ProtocolCapabilities` (разбор `ProtocolCapabilitiesResponse`).
- Точная формула контрольного байта в `CenturionTransport::write` (шаг 4) и назначение
 поля `this+0x3b0` (= `a-1` на пакет) в `CenturionPacketLayer`.
- Семантика бита «more» на записи Centurion (на записи всегда 1).
- Enum типов шины `bus_type`: известно 3 = BLE; тип 5 (при котором Centurion срезает
 report id) не идентифицирован.
- `detect_unpairings`: тайминги и сверка с персистентным кэшем.
