# 0x8081 PerKeyLighting

Класс: `devio::Feature8081PerKeyLighting` (есть и синхронные, и асинхронные варианты).

Это НЕ то же, что `0x8080 PerKeyLighting` — отдельный класс с другим протоколом.

Каждый Set-метод имеет синхронную форму (`Set…`, через vtable `+0x18`), асинхронную
(`Set…_Async`, через vtable `+0x38`) и общий сборщик пакета `…_Command`, который формирует
буфер и вызывает `(**(code**)(*builder + 0x30))(builder, <func>, &buf, out)`. Номера функций
совпадают с `02-feature-functions.md`. Смещения считаются от байта 4 пакета.

Во всех асинхронных Set/FrameEnd лямбдах ответ отбрасывается (`promise<void>`), то есть это
просто подтверждения без полезных данных.

Цвета — сырые RGB-байты (r, g, b), без байтсвопа.

## Функция 0 — GetInfo

Сигнатура: `GetInfo(LightingInfo&)`.

Запрос, 2 байта — берутся из первых 2 байт входной структуры `LightingInfo` (назначение
неясно, вероятно селектор/тип) [?]:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | LightingInfo[0..1] на входе [?] | — |

Ответ (нужно минимум 15 байт, иначе errcode=2): копируется 16 байт в структуру `LightingInfo`.
Разбивка полей из кода не раскрыта — это сырой блок:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 16 | LightingInfo (сырой блок, поля не именованы) [?] | — |

## Функция 1 — SetIndividualRgbZones

Сигнатура: `SetIndividualRgbZones(std::vector<RgbIndividualZones>)` (+ `_Async`).
Собирается в `IndividualRgbZones_Command`. Буфер 16 байт. Каждый элемент `RgbIndividualZones` —
4 байта, укладываются подряд с offset 0 (до 4 зон):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 4×N | для каждой зоны: [zoneID, r, g, b] (N≤4) | — |

Ответ — подтверждение (без данных).

## Функция 2 — SetConsecutiveRgbZones

Сигнатура: `SetConsecutiveRgbZones(ConsecutiveRgbZones)` (+ `_Async`).
Собирается в `ConsecutiveRgbZones_Command`. Буфер 16 байт: байт 0 — стартовая зона, далее
RGB-тройки из вектора (до 5 зон):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | startZoneID | — |
| 1 | 3×N | RGB подряд (r, g, b на зону), N≤5 | — |

Ответ — подтверждение.

## Функция 3 — SetConsecutiveRgbZonesDeltaCompression_5bit

Сигнатура: `SetConsecutiveRgbZonesDeltaCompression_5bit(ConsecutiveRgbZonesDeltaCompression_5bit)` (+ `_Async`).
Собирается в `ConsecutiveRgbZonesDeltaCompression_5bit_Command`. Буфер 16 байт:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | startZoneID (struct+8) [?] | — |
| 1 | 15 | 5-битный delta-сжатый RGB-блок (struct+9 и struct+0x10) [?] | — |

Ответ — подтверждение.

## Функция 4 — SetConsecutiveRgbZonesDeltaCompression_4bit

Сигнатура: `SetConsecutiveRgbZonesDeltaCompression_4bit(ConsecutiveRgbZonesDeltaCompression_4bit)` (+ `_Async`).
Собирается в `ConsecutiveRgbZonesDeltaCompression_4bit_Command`. Раскладка та же, что у 5-битной
версии, но функция 4:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | startZoneID [?] | — |
| 1 | 15 | 4-битный delta-сжатый RGB-блок [?] | — |

Ответ — подтверждение.

## Функция 5 — SetRangeRgbZones

Сигнатура: `SetRangeRgbZones(RangeRgbZones)` (+ `_Async`).
Собирается в `RangeRgbZones_Command`. Буфер 16 байт. Каждый элемент — 5 байт, подряд с offset 0
(до 3 диапазонов):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 5×N | для каждого диапазона: [firstZoneID, lastZoneID, r, g, b] (N≤3) | — |

Ответ — подтверждение.

## Функция 6 — SetRgbZonesSingleValue

Сигнатура: `SetRgbZonesSingleValue(RgbZonesSingleValue)` (+ `_Async`).
Собирается в `RgbZonesSingleValue_Command`. Буфер 16 байт: байты 0..2 — один RGB-цвет, далее
список ID зон (байты):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 3 | единый цвет: r, g, b | — |
| 3 | N | список zoneID (N≤13) | — |

Ответ — подтверждение.

## Функция 7 — FrameEnd

Сигнатура: `FrameEnd(PersistenceOptions, unsigned int, unsigned int)` (+ `_Async`).
Собирается в `FrameEnd_Command`. Буфер 5 байт:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | persistenceOptions | — |
| 1 | 2 | param_4 [?] | big-endian |
| 3 | 2 | param_5 [?] | big-endian |

Назначение двух 16-битных значений (например число кадров/задержка) из кода не видно [?].
Ответ — подтверждение.

## Уведомления

`onFeatureReport` в классе нет.
