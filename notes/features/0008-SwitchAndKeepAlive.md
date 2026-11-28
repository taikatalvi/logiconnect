# 0x0008 SwitchAndKeepAlive

Класс: `devio::Feature0008SwitchAndKeepAlive` (синхронный).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).

## Функция 0 — getTimeoutRange

Запрос: параметров нет.

Ответ (нужно минимум 4 байта):

| Смещение | Размер | Поле |
|---|---|---|
| 0 | 2 | timeoutMin, big-endian |
| 2 | 2 | timeoutMax, big-endian |

Строка трассировки: `getTimeoutRange(*timeoutMin = %d, *timeoutMax = %d)`.
Единицы измерения из кода не видны [?].

## Функция 1 — keepAlive

Запрос:

| Смещение | Размер | Поле |
|---|---|---|
| 0 | 2 | requestedTimeout, big-endian |

Ответ (нужно минимум 2 байта):

| Смещение | Размер | Поле |
|---|---|---|
| 0 | 2 | finalTimeout, big-endian |

Строка трассировки: `keepAlive(*requestedTimeout = %d, *finalTimeout = %d)`.

## Функция 2 — terminate

Запрос: параметров нет. Ответ не разбирается.

## Уведомления — onFeatureReport

Метод получает номер события готовым аргументом (`onFeatureReport(int event_id, const
vector<Byte>&)`, трассировка `onFeatureReport(event_id=%d)`).

| Событие | Данные | Действие |
|---|---|---|
| 0 | не читаются | подписчикам `Producer<IIFeature0008SwitchAndKeepAlive::Event>` рассылается событие без параметров |
| остальные | — | игнорируются |

Имя вызываемого у подписчика метода — в строке `IFeature0008SwitchAndKeepAlive::…`
(57 символов), которую код показал только ссылкой на символ, полный текст не
виден [?].

## Не разобрано

- Смысл события 0 (имя колбэка не видно) и единицы таймаута.
