# 0x1B04 SpecialKeys (reprogrammable keys/buttons v4)

Класс: `devio::Feature1B04SpecialKeys` (асинхронный, команды через слот vtable `+0x38`,
разбор ответа — в лямбдах; плюс тонкие синхронные обёртки).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).
Номера функций 0–5 подтверждены в notes/02.

Синхронные обёртки:
- `GetCount`, `GetCtrlIdInfo`, `GetCtrlIdReporting`, `GetCapabilities` (вторые перегрузки,
 376/520/424/376 байт) — ждут соответствующий асинхронный future и копируют поля результата.
- `SetCtrlIdReporting`, `ResetAllCidReportSettings` — вызывают `*Async`-варианты.

Имена отдельных битов флагов в трассировке не встречаются; где ниже приведён смысл бита,
он взят из стандарта HID++ 0x1B04 и помечен [?].

## Функция 0 — GetCount

Запрос: без параметров.

Ответ (лямбда; если пусто — дополняется 1 нулевым байтом):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | count — число control ID | — |

## Функция 1 — GetCtrlIdInfo

Запрос (cached-флаг команды = 1):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | index — порядковый номер control ID | — |

Ответ (лямбда; дополняется нулями до 10 байт) — структура `GetCtrlIdInfoResponse`:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 2 | taskId (tid) | big-endian |
| 4 | 1 | flags | — |
| 5 | 1 | pos [?] | — |
| 6 | 1 | group [?] | — |
| 7 | 1 | gmask [?] | — |
| 8 | 1 | additionalFlags [?] | — |

Имена полей по смещениям 5–8 даны по стандарту 0x1B04 (в коде поля безымянные) [?].

## Функция 2 — GetCtrlIdReporting

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |

Ответ (лямбда; дополняется нулями до 6 байт) — структура `GetCtrlIdReportingResponse`:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | controlId (cid, эхо) — присутствует, но в результат не копируется | big-endian |
| 2 | 1 | reportingFlags — байт флагов переотправки | — |
| 3 | 2 | remap — переназначенный cid | big-endian |
| 5 | 1 | reportingFlags2 — второй байт флагов | — |

Биты `reportingFlags`/`reportingFlags2` в коде не раскладываются (байты хранятся целиком).
По стандарту 0x1B04 байт 2 содержит divert/dvalid, persist/pvalid, rawXY/rawXYvalid, а
байт 5 — analytics-флаги [?].

## Функция 3 — SetCtrlIdReportingAsync

Сигнатура: `SetCtrlIdReportingAsync(unsigned int cid, Byte, unsigned int, Byte)`.

Запрос (6 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | 1 | reportingFlags | — |
| 3 | 2 | remap — переназначенный cid | big-endian |
| 5 | 1 | reportingFlags2 | — |

Ответ (лямбда): не разбирается (future<void>, только успех).
Синхронный `SetCtrlIdReporting` — обёртка над этим методом.

## Функция 4 — GetCapabilities

Запрос: без параметров.

Ответ (лямбда; если пусто — дополняется 1 нулевым байтом):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | capabilities — байт флагов (целиком, биты не раскладываются [?]) | — |

## Функция 5 — ResetAllCidReportSettingsAsync

Запрос: без параметров. Ответ: не разбирается (future<void>).
Синхронный `ResetAllCidReportSettings` — обёртка над этим методом.

## Уведомления

### onUnexpectedResponse(func, swid, data)

Порождает событие `IIFeature1B04SpecialKeys::KeyReport` (`OnKeyDiverted`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | controlId (cid) | big-endian |
| 2 | бит 0 | flagA [?] | — |
| 2 | бит 1 | flagB [?] | — |
| 3 | 2 | value [?] (переназначенный cid / второй cid) | big-endian |

Байт 2 читается как ushort вместе с байтом 3; 16-битное значение по смещению 3 перекрывает
старший байт этого ushort. Длина данных перед чтением не проверяется.

### onFeatureReport(int event, data)

Требует минимум 8 байт нагрузки и диспетчеризует по номеру события (0..4) через
jump-таблицу (`&UNK_1003b5f18` / `&DAT_10297dcae`). В коде таблица не восстановлена, поэтому
точный разбор нагрузки по каждому событию не виден. Известные события класса (по строкам):
`KeyReport::onKeyChange`, `KeyReport::OnKeyDiverted` и `RawXYReport::onRawXY`.
Сигнатуры колбэков (из mangled-имён):
`KeyReport` — `void(uint, uint, bool, bool, uint)` и `void(vector<uint>)`;
`RawXYReport` — отдельное событие raw X/Y.

## Не разобрано

- Точный разбор нагрузки `onFeatureReport` по номерам событий 0..4 — jump-таблица не
 восстановлена из кода.
- Раскладка битов `flags`/`additionalFlags` (функция 1) и `reportingFlags`/`reportingFlags2`
 (функции 2/3) — в коде байты не разбираются на биты.
