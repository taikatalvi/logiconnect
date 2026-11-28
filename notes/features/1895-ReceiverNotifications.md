# 0x1895 ReceiverNotifications

Класс: `devio::Feature1895ReceiverNotifications` (асинхронный).
.

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).
Команды уходят через слот vtable `+0x38` (номер функции — первый числовой аргумент
вызова), разбор ответа — в lambda-телах. Lambda бросают
`DevioExceptionCommandResponseTooShort` при недостаточной длине.

## Функция 0 — getCapabilities

Запрос: параметров нет.

Ответ (lambda @ 10036d880): проверяется только непустота (иначе
`getCapabilities: response too short`); байты не разбираются, поля не извлекаются [?].

## Функция 1 — getConnectionState

Запрос: параметров нет.

Ответ (lambda @ 10036f01c; нужно минимум 2 байта):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | connectionState — значение [?] | сырые байты (как есть) |

## Функция 2 — fakeDeviceArrival

Запрос: параметров нет. Перед отправкой проверяет, что ресивер включён (иначе
исключение `fakeDeviceArrival: receiver not enabled`).

Ответ (lambda @ 10036ff14): `future<void>`, байты не разбираются.

## Функция 3 — getHidppReporting

Запрос: параметров нет.

Ответ (lambda @ 100372498, `ReceiverStatusFlags`; нужен минимум 1 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | flags — сохраняются только биты 0 и 2 (`flags & 5`) | — |

(Вторая lambda @ 1003733ac — вложенный then, лишь пробрасывает значение.)

## Функция 4 — _setHidppReporting

Вызывается через `+0x38`, но результат ожидается синхронно (`future::get`).

Запрос (буфер 1 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | flags — значение `ReceiverStatusFlags` (как есть) | — |

Ответ (нужен минимум 1 байт; строка ошибки `setHidppReporting: response too short`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | возвращённые flags — интерпретируются биты 0 и 1 для обновления внутреннего состояния (поля +0x2f0/+0x2f1) | — |

## Функция 5 — getRSSI

Запрос (буфер 1 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | deviceIndex (аргумент метода) | — |

Ответ (lambda @ 100375f5c; нужно минимум 2 байта):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | deviceIndex — сверяется с запросом (иначе mismatch) | — |
| 1 | 1 | RSSI — значение [?] | — |

## Уведомления

### onFeatureReport(event, data) @ 100365b34

Событие 1 — `deviceConnectionNotification` (нужно минимум 5 байт). Строка трассировки:
`deviceConnectionNotification: idx=%u, proto=0x%02x, info=0x%02x, pid=0x%04x`.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | idx | — |
| 1 | 1 | proto | — |
| 2 | 1 | info (мл. полубайт `& 0xf`, ст. полубайт `>> 4`; бит 6 — признак) | — |
| 3 | 2 | pid | сырые байты (как есть) |

Событие 0 — `deviceDisconnectionNotification` (нужно минимум 2 байта). Строка
трассировки: `deviceDisconnectionNotification: idx=%u, type=0x%02x`.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | idx | — |
| 1 | 1 | type | — |

Иные номера событий → лог `unexpected id`; нехватка длины → `... invalid data size`.

### onUnexpectedResponse(func, swid, data) @ 100368b0c

Логирует `onUnexpectedResponse(func=%d, swid=0x%x)`. Обрабатывает только `func == 4` с
непустыми данными: lambda @ 100376ee4 читает байт по смещению 2 данных (flags) и по его
битам (`& 3`, `& 0xc`) пересобирает `ReceiverStatusFlags`, синхронизируя внутреннее
состояние HID++-репортинга. Отдельного события наружу не эмитит (внутренняя
переустановка состояния) [?].

## Расхождения с notes/02

Нет. Номера функций 0, 1, 2, 3, 4, 5 (getCapabilities, getConnectionState,
fakeDeviceArrival, getHidppReporting, _setHidppReporting, getRSSI) совпадают; методы,
помеченные `?` в notes/02, — служебные (см. ниже).

## Не разобрано

- `enableReceiver`, `disableReceiver`, `isReceiverEnabled`, `enumerate`, `onReenumerate`,
 `ensureWirelessNotificationsEnabled`, `_updateInternalFlags`,
 `updateHidppReportingByFlags` — оркестрация и доступ к регистрам ресивера (HID++ 1.0),
 не фич-функции 0x1895; проводной формат фич-пакетов к ним не относится, не разбирал.
