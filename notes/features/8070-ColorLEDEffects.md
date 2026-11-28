# 0x8070 ColorLEDEffects

Класс: `devio::Feature8070ColorLEDEffects`. В основном синхронный (vtable `+0x18`); есть
асинхронные варианты `SetZoneEffectByIndexAsync`/`SetZoneEffectAsync` (vtable `+0x38`, лямбда
отбрасывает ответ). Источники:,
.

Смещения считаются от байта 4 пакета. Многобайтовые числовые поля — big-endian (виден байтсвоп).
Цвета — сырые байты r, g, b (без байтсвопа).

Многие методы перед запросом вызывают vtable `+0xf8` (проверка версии/условия, вероятно
`isVersion1OrLater`/наличие SW-control) и `enumerateZones` (кэш зон в `this+0x110..0x118`,
элемент 0x20 байт). `enumerateZones` сам по себе не отдельная команда: он вызывает кэшированный
GetInfo (vtable `+0xb0`) и в цикле GetZoneInfo (функция 1) по каждой зоне.

## Функция 0 — GetInfo

Сигнатура: `GetInfo(int& zoneCount, NvCapability&, ExtCapability&)`. Запрос пустой.

Ответ (ненулевой, иначе errcode=2):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneCount [?] | — |
| 1 | 2 | nvCapability | big-endian |
| 3 | 2 | extCapability | big-endian |

## Функция 1 — GetZoneInfo

Сигнатура: `GetZoneInfo(int zoneIndex, ZoneInfo&)`. Требует enumerateZones. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Ответ (нужно минимум 5 байт; resp[0] должен совпасть с zoneIndex, иначе errcode=0x38):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex (эхо) | — |
| 1 | 2 | fieldA [?] | big-endian |
| 3 | 1 | fieldB [?] | — |
| 4 | 1 | fieldC [?] | — |

## Функция 2 — GetZoneEffectInfo

Сигнатура: `GetZoneEffectInfo(int zoneIndex, int effectIndex, EffectInfo&)`. Запрос, 4 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | effectIndex | — |
| 2 | 2 | 0 | — |

Ответ (нужно минимум 4 байта):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 2 | 2 | effectId [?] | big-endian |
| 4 | 2 | fieldB [?] | big-endian |
| 6 | 2 | fieldC [?] | big-endian |

## Функция 3 — SetZoneEffectByIndex (+Async), SetZoneEffect, SetEffect

Сигнатура: `SetZoneEffectByIndex(int zoneIndex, int effectIndex, std::vector<Byte> const&, bool async)`.
При `async==true` — отправка через vtable `+0x38` (лямбда отбрасывает ответ), иначе `+0x18`.

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | effectIndex | — |
| 2 | N | blob параметров эффекта (копируется как есть) [?] | — |

Ответ не разбирается.

`SetZoneEffect(ZoneLocation, EffectId, vector, bool)` и `SetEffect(EffectId, vector, bool)` —
вспомогательные: находят zoneIndex/effectIndex в кэше enumerateZones и вызывают
SetZoneEffectByIndex (vtable `+0xd0`). Отдельной команды на проводе не добавляют.

## Функция 4 — GetNvConfig

Сигнатура: `GetNvConfig(NvCapability, 5×unsigned char*)`. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | nvCapability | big-endian |

Ответ (нужно минимум 5 байт); порядок out-параметров в коде перепутан, байты ответа:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | → param_6 [?] | — |
| 1 | 1 | → param_7 [?] | — |
| 2 | 1 | → param_3 [?] | — |
| 3 | 1 | → param_4 [?] | — |
| 4 | 1 | → param_5 [?] | — |

## Функция 5 — SetNvConfig

Сигнатура: `SetNvConfig(NvCapability, unsigned char, unsigned char, unsigned char)`. Запрос, 5 байт:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | nvCapability | big-endian |
| 2 | 1 | param_3 [?] | — |
| 3 | 1 | param_4 [?] | — |
| 4 | 1 | param_5 [?] | — |

## Функция 6 — GetLEDBinInfo

Сигнатура: `GetLEDBinInfo(int, LedBinIndex const&, LedBinInfo&)`. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | param_1 (ledIndex?) [?] | — |
| 1 | 1 | ledBinIndex | — |

Ответ: четыре 16-битных значения big-endian на смещениях 2, 4, 6, 8 [?].

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 2 | 2 | fieldA [?] | big-endian |
| 4 | 2 | fieldB [?] | big-endian |
| 6 | 2 | fieldC [?] | big-endian |
| 8 | 2 | fieldD [?] | big-endian |

## Функция 7 — GetSWControl

Сигнатура: `GetSWControl(bool&, bool&)`. Запрос пустой. Ответ:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | flag1 (bool: байт != 0) | — |
| 1 | 1 | flag2 (bool: байт != 0) | — |

## Функция 8 — SetSWControl

Сигнатура: `SetSWControl(bool, bool)`. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | flag1 | — |
| 1 | 1 | flag2 | — |

## Функция 9 — GetEffectSettings

Сигнатура: `GetEffectSettings(int zoneIndex, int& effectIndex, std::vector<Byte>&)`. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Ответ: байт 0 → effectIndex, байты 1+ → вектор настроек эффекта (blob) [?].

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | effectIndex [?] | — |
| 1 | N | blob настроек эффекта | — |

## Функция 10 — ClearEffectSettings

Сигнатура: `ClearEffectSettings(int zoneIndex)`. Требует enumerateZones. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Ответ не разбирается.

## Функция 11 — SetCyclingSense

Сигнатура: `SetCyclingSense(int)`. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | cyclingSense | — |
| 1 | 1 | 0 | — |

Ответ не разбирается.

## Функция 12 — GetCurrentColor

Сигнатура: `GetCurrentColor(int zoneIndex, int& r, int& g, int& b)`. Требует enumerateZones.
Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | 0 | — |

Ответ:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 1 | 1 | r | — |
| 2 | 1 | g | — |
| 3 | 1 | b | — |

## Функция 13 — SynchronizeEffect

Сигнатура: `SynchronizeEffect(int zoneIndex, int)`. Требует enumerateZones. Запрос, 3 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 2 | param_2 [?] | big-endian |

Ответ не разбирается.

## Функция 14 — GetZoneEffect

Сигнатура: `GetZoneEffect(int zoneIndex, int& effectIndex, std::vector<Byte>&, bool persist)`.
Требует enumerateZones. Запрос, 2 байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex | — |
| 1 | 1 | persist (bool) | — |

Ответ: байт 1 → effectIndex, байты 2+ (до 10) → вектор параметров эффекта (blob) [?].

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 1 | 1 | effectIndex [?] | — |
| 2 | ≤10 | blob параметров эффекта | — |

## Уведомления — onFeatureReport

`onFeatureReport(int event, vector<Byte> const& payload)` @ `10044e414`.

Разобрано полностью. Обрабатывается **только событие `event == 0`** (строка
`if (param_1 != 0) goto <выход>`); любой другой номер события молча игнорируется. Условие по
длине: `payload >= 4` байт (иначе выход без обработки).

Весь payload копируется целиком (`operator_new(size)` + `memcpy`, без разбора на поля) и
упаковывается в `Report`, который отдаётся через
`Producer<IIFeature8070ColorLEDEffects::Report>::produce` (`this+0xb0`). Трассировочная строка
Report'а — полностью: **`IFeature8070ColorLEDEffects::Report::onSyncReport`** (т.е. событие 0 —
«sync report»). Разбивки payload на именованные поля в коде нет — наружу уходят сырые байты
отчёта, разбор оставлен верхнему слою.

| Событие | Payload | Поле |
|---|---|---|
| 0 (`onSyncReport`) | весь payload (≥4 байт) | сырые байты отчёта, без разбора |
| ≠0 | — | игнорируется |

Про NEON: в прологе Report'а видны 128-битные `ldr q0 / str q0` — это копирование 48-байтовой
константы (той самой строки `IFeature8070ColorLEDEffects::Report::onSyncReport…`) в поле имени
Report'а, а не «NEON-перестановка» байтов payload (ср. прецедент 0x8123). Сам payload копируется
обычным `memcpy`.

## Дескриптор эффекта (по методам-строителям)

Методы-строители `SetZoneEffectByIndex` (`10044c014`, +Async `10044c678`), `SetZoneEffect`,
`SetEffect` **не интерпретируют дескриптор эффекта**. Буфер запроса собирается так:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | zoneIndex (`param_1`) | — |
| 1 | 1 | effectIndex (`param_2`) | — |
| 2 | N | дескриптор эффекта — вектор `param_3`, копируется байт-в-байт (`__append` + скалярный цикл) | — |

Внутренняя раскладка дескриптора (тип эффекта, RGB-цвета, зона/index, период/скорость, яркость)
**из этих классов не извлекается**: `param_3` приходит готовым `std::vector<Byte>` из верхнего
(бизнес-/JS) слоя и копируется как непрозрачный blob. Ни фиксированных смещений, ни имён полей, ни
записи RGB/скорости/яркости в коде фичи нет. Скалярный цикл копирования — не NEON.

Косвенные данные о дескрипторе (единственное, что парсится в коде фичи):
- `GetZoneEffect` (функция 14): ответ → `effectIndex` (resp[1]) + blob параметров эффекта
 resp[2..], **не более 10 байт** (`if (9 < len) len = 10`). То есть дескриптор ≤10 байт.
- `GetCurrentColor` (функция 12): цвет зоны отдаётся как сырые `r,g,b` (resp[1..3], без байтсвопа).
 Это подтверждает: цвета — сырые байты r/g/b, но их позиция внутри дескриптора в коде не названа.
