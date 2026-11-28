# 0x1F1F FirmwareProperty

Класс: `devio::Feature1F1FFirmwareProperty` (синхронный, но **не** шлёт собственных HID++-команд).

> Внимание: feature id `0x1F1F` общий с `Feature1F1FFirmwareProperties` (см. `1F1F-FirmwareProperties.md`).
> Это вспомогательный объект, описывающий **одно** свойство прошивки. Команды на устройство
> отправляет `FirmwareProperties`; данный класс только хранит состояние и кодирует/декодирует
> буферы запросов и ответов. Поэтому номеров функций у него нет (в `notes/02` все методы помечены `?`).

Все номера функций для доступа к свойствам — в `1F1F-FirmwareProperties.md`.

## Вызываемые методы-кодеки (вызываются из FirmwareProperties)

### setInfo(bool, bool, bool, Byte) — vtable +0xb0

Заполняет метаданные свойства:
- arg1 → `this+0x90` (булев флаг) [?]
- arg2 → `this+0x91` (булев флаг, readOnly?) [?]
- arg3 → `this+0x98` (булев флаг) [?]
- arg4 (Byte): младший nibble (`& 0xf`) → `this+0x94` = dataSizeInBytes; биты 4–6 (`>>4 & 7`): значение 0 → int32 (`this+0x9b=1`), значение 1 → float (`this+0xa8=1`).

(При вызове из `GetInfo` в коде видно только 3 булевых аргумента; четвёртый байт типа/размера в коде вызова не виден [?].)

### getCurrMinMaxFromBuffer(vector) — vtable +0xb8

Читает из переданного буфера три 4-байтовых поля прямым разыменованием `int*`
(**little-endian** на arm64):

| Под-смещение в буфере | Размер | Поле (int32) | Поле (float) |
|---|---|---|---|
| 0 | 4 | current → `this+0x9c` | current → `this+0xac` |
| 4 | 4 | min → `this+0xa0` | min → `this+0xb0` |
| 8 | 4 | max → `this+0xa4` | max → `this+0xb4` |

Для int32 min/max инициализируются как `-0x80000000 / 0x7fffffff`, если флаг `this+0x98` не выставлен.
Отладочный вывод: `printf("cmm: %d %d %d\n", current, min, max)`.

### getCurrFromBuffer(vector, offset) — vtable +0xc0

Копирует 4 байта из `buffer[offset.. offset+3]` побайтно в `this+0x9c` (int32) или
`this+0xac` (float). Порядок байт сохраняется как в буфере; при чтении как `int32`/`float`
это **little-endian**.

### setCurrToBuffer(vector&, offset) — vtable +0xc8

Обратная операция: пишет 4 байта текущего значения (`this+0x9c` / `this+0xac`) в
`buffer[offset.. offset+3]` побайтно (**little-endian**).

### dataSizeInBytes — vtable +0x38

Возвращает `this+0x94` (младший nibble из `setInfo`). Используется в `onFeatureReport`
у `FirmwareProperties` для вычисления шага записи.

## Прочие аксессоры (тривиальные геттеры/сеттеры полей)

- `index` `+0x18` → `this+0x8c` (short) [?]
- `name`, `setName` `+0xa8`
- `isReadOnly`, `canPersist`, `subscribed`
- `isInt32` → `this+0x9b`, `isFloat` → `this+0xa8`
- `valueInt32/minValueInt32/maxValueInt32` → `this+0x9c/0xa0/0xa4`
- `valueFloat/minValueFloat/maxValueFloat` → `this+0xac/0xb0/0xb4`
- `setValueInt32/setValueFloat`, `subscribe/unsubscribe`

## Уведомления — sendNotification

`sendNotification` не читает байты с провода: публикует `IIFeature1F1FFirmwareProperty::Notification`
через `Producer` (`this+8`) после того, как значение свойства обновлено (обычно из
`FirmwareProperties::onFeatureReport`). Полезной нагрузки с устройства у самого уведомления нет.

## Не разобрано

- Назначение трёх булевых флагов из `setInfo` (arg1/arg2/arg3) [?].
- Точный источник байта типа/размера данных (четвёртый аргумент `setInfo`) [?].
