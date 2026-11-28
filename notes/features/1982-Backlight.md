# 0x1982 Backlight

Класс: `devio::Feature1982Backlight` (синхронный). Источник:.

Синхронные вызовы идут через слот vtable `+0x18`. Смещения — от байта 4 пакета.
Многобайтовые значения конфигурации копируются как `*(undefined2/4 *)` без перестановки
байт — то есть little-endian (так, как они лежат в структурах).

## Функция 0 — GetBacklightConfig

Запрос: без параметров.

Ответ (нужно минимум 14 байт). Три выходные структуры: `Configuration`, `SupportedOptions`,
`BacklightEffectList`.

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | бит 0 | Configuration: config[0] | — |
| 1 | бит 0 | Configuration: config[1] | — |
| 1 | бит 1 | Configuration: config[2] | — |
| 1 | бит 2 | Configuration: config[3] | — |
| 1 | биты 3–5 | Configuration: config[4] (3 бита) | — |
| 2 | биты 0–7 | SupportedOptions (8 отдельных бит) | — |
| 3 | биты 0–6 | BacklightEffectList (7 отдельных бит) | — |
| 5 | 1 | Configuration: config[5] | — |
| 6 | 2 | Configuration: value | little-endian |
| 8 | 2 | Configuration: value | little-endian |
| 10 | 2 | Configuration: value | little-endian |
| 12 | 2 | Configuration: value | little-endian |

Байт 4 не читается. Имена отдельных полей `Configuration` из кода не выводятся [?].

## Функция 1 — SetBacklightConfig

Запрос (буфер 12 байт), собирается из `Configuration` (param_1) и `BacklightEffect` (param_3):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 1 | config[0] | — |
| 1 | 1 | упаковка: `(config[4]&7)<<3 \| config[1] \| config[2]<<1 \| config[3]<<2` | — |
| 2 | 1 | BacklightEffect | — |
| 3 | 1 | config[5] | — |
| 4 | 4 | значение конфигурации | little-endian |
| 8 | 2 | значение конфигурации | little-endian |
| 10 | 2 | значение конфигурации | little-endian |

Ответ: не разбирается.

## Функция 2 — GetBacklightInfo

Запрос: без параметров.

Ответ (нужно минимум 12 байт):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 1 | Byte (param_1) [?] | — |
| 1 | 1 | Byte (param_2) [?] | — |
| 2 | 1 | BacklightStatus | — |
| 3 | 1 | BacklightEffect | — |
| 4 | 2 | BacklightDuration[0] | little-endian |
| 6 | 2 | BacklightDuration[1] | little-endian |
| 8 | 2 | BacklightDuration[2] | little-endian |
| 10 | 2 | BacklightDuration[3] | little-endian |

Имена двух первых байт из кода не видны [?].

## Функция 3 — SetBacklightEffect

Запрос (буфер 1 байт):

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 1 | BacklightEffect | — |

Ответ: не разбирается.

## Уведомления

`onFeatureReport @ 10037adb8` (size=400). Событие `Report::onBacklightInfoEvent`
(строка `102bdbcc4`: `"Feature1982Backlight::Report::onBacklightInfoEvent"`).

Приём:
- Полезная нагрузка должна быть **минимум 3 байта** (проверка `end - begin < 3` → `errcode=2`,
 выход).
- Принимается только `event_id == 0` (`param_1`). Иначе при включённом логировании
 трассировка `Received unsupported event_id = %d` и выход.

Разбор payload — чисто скалярный, без NEON/перестановок (прецедент 0x8123 не про этот код):

```c
uVar1 = **(undefined4 **)param_2; // один 32-битный load с offset 0
*(undefined4 *)(report + 0x18) = uVar1; // кладётся как есть в Report
```

| Смещение | Размер | Поле | Порядок |
|---|---|---|---|
| 0 | 4 | значение события [?] → `Report+0x18` | little-endian |

Примечания:
- Читается **одним 32-битным словом** (native load на arm64 ⇒ little-endian), байты не
 переставляются и не разбиваются на поля в коде — отдельных имён нет, поэтому `[?]`.
- Квирк: проверяется наличие ≥3 байт, но читаются 4 — четвёртый байт может быть за границей
 гарантированных данных (over-read / расширение в коде).
- Гипотеза (в коде НЕ подтверждена): эти 4 байта, вероятно, соответствуют первым 4 байтам
 ответа `GetBacklightInfo` (`Byte`, `Byte`, `BacklightStatus`, `BacklightEffect`), но событие
 их не декомпозирует — поэтому оставлено как единое значение `[?]`.
- Report создаётся как объект 0x20 байт; value кладётся по смещению `0x18` внутри него
 (не относится к раскладке HID++-пакета, дано для полноты).
