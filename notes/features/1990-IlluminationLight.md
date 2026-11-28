# 0x1990 IlluminationLight

Класс: `devio::Feature1990IlluminationLight` (синхронный). Источник:.

Синхронные вызовы идут через слот vtable `+0x18`. Смещения — от байта 4 пакета.
Все 16-битные значения яркости/цветовой температуры передаются big-endian (видны перестановки
`v>>8 | v<<8`).

Номера функций (совпадают с notes/02): многие публичные методы — обёртки над общими
помощниками `getControlInfo` / `getControlLevels` / `setControlLevels`, которым номер функции
передаётся параметром.

## Функция 0 — GetIllumination

Запрос: без параметров. Ответ (минимум 1 байт):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 1 | illumination (bool, байт != 0) | — |

## Функция 1 — SetIllumination

Запрос (1 байт):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 1 | illumination (bool) | — |

Ответ: не разбирается.

## Функции 2 и 7 — getControlInfo (GetBrightnessInfo = 2, GetColorTemperatureInfo = 7)

`getControlInfo` принимает только функции 2 и 7. Запрос: без параметров.

Ответ (минимум 8 байт), структура `ControlInfo`:

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | бит 0 | flag0 (ControlInfo+4) [?] | — |
| 0 | бит 1 | flag1 (ControlInfo+9) [?] | — |
| 0 | бит 2 | flag2 (ControlInfo+5) [?] | — |
| 0 | бит 3 | flag3 (ControlInfo+0xb) [?] | — |
| 1 | 2 | value0 | big-endian |
| 3 | 2 | value1 | big-endian |
| 5 | 2 | value2 | big-endian |
| 7 | 4 бита (0–3) | value3 | — |

## Функция 3 — GetBrightness

Запрос: без параметров. Ответ (минимум 2 байта):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 2 | brightness (uint16) | big-endian |

## Функция 4 — SetBrightness

Запрос (2 байта):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 2 | brightness (uint16) | big-endian |

Ответ: не разбирается.

## Функции 5 и 10 — getControlLevels (GetBrightnessLevels = 5, GetColorTemperatureLevels = 10)

## Функции 6 и 11 — setControlLevels (SetBrightnessLevels = 6, SetColorTemperatureLevels = 11)

Многопакетный обмен списком уровней (`ControlLevels`) — см. «Не разобрано».

## Функция 6 — ResetBrightnessLevels / Функция 11 — ResetColorTemperatureLevels

Запрос (буфер 16 байт, остальное нули):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 1 | levelType = 2 (сброс к значениям по умолчанию) [?] | — |

Ответ: не разбирается. (`ResetBrightnessLevels` шлёт функцию 6, `ResetColorTemperatureLevels` — функцию 11.)

## Функция 8 — GetColorTemperature

Запрос: без параметров. Ответ (минимум 2 байта):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 2 | colorTemperature (uint16) | big-endian |

## Функция 9 — SetColorTemperature

Запрос (2 байта):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 2 | colorTemperature (uint16) | big-endian |

Ответ: не разбирается.

## Функция 12 (0xc) — GetBrightnessEffectiveMax

Запрос: без параметров. Ответ (минимум 2 байта):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 2 | effectiveMax (uint16) | big-endian |

## Уведомления

`onFeatureReport(event, data)` — таблица переходов по номеру события (`event < 5`, нужно
минимум 2 байта payload). Конкретные обработчики событий не разобраны (см. ниже).

`onUnexpectedResponse(func, swid, data)` — трассировка `onUnexpectedResponse(func=%d, swid=0x%x)`;
в структуру `Report` кладутся только `func` (param_2) и `swid` (param_3). Байты payload при этом
не разбираются.

## Не разобрано

- `getControlLevels` (функции 5/10) и `setControlLevels` (функции 6/11): многопакетный обмен
 списком уровней `ControlLevels`. Пакет — буфер 16 байт; в запросе `setControlLevels`
 байт 0 = `count << 5`, байт 1 = `(total >> 1 & 0xf) | (index << 4)`, затем до 7 значений
 uint16 big-endian в байтах 2,4,6,8,10,12,14; для `levelType == 1` отдельная короткая форма
 (байт 0 = 1, три uint16 big-endian). Ответ `getControlLevels` (минимум 16 байт) разбирается
 похожим постраничным циклом. Точная семантика страниц/полей из кода надёжно не выводится.
- `onFeatureReport`: таблица переходов `DAT_102974e7f` → `UNK_100381430` по событиям 0–4;
 тела обработчиков не читал.
