# 0x807B RpmLedPattern

Класс: `devio::Feature807BRpmLedPattern` (синхронный — вызовы через vtable слот `+0x18`,
лямбда-файла нет). Источник:.

Смещения считаются от байта 4 пакета (после заголовка).

Цвета упаковываются `LedHelper::{Pack,Unpack}{Rgb888,Mono8,Mono1}` по типу LED из Info.ledType.

`this` кэширует структуру Info; её отдаёт хелпер vtable `+0xb0` (обёртка над GetInfo),
который заполняет 5-байтовый буфер (в коде виден как `undefined4 local_48` + `uchar local_44`).

## Функция 0 — GetInfo

Сигнатура: `GetInfo(Info*)`.

Запрос: пустой (последний аргумент транспорта `1`).

Ответ (нужно минимум 5 байт): копируется 4 байта + ещё 1 байт.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | count A [?] | — |
| 1 | 1 | count B [?] | — |
| 2 | 1 | maxNameLength — макс. длина имени паттерна | — |
| 3 | 1 | ledType: 1=Rgb888, 2=Mono8, 3=Mono1 | — |
| 4 | 1 | ledCount — число LED в паттерне (count для Pack/Unpack) | — |

Проверка допустимого индекса паттерна в других функциях: `index <= byte0 + byte1`
(сумма count A и count B) [?].

## Функция 1 — GetPatternColors

Сигнатура: `GetPatternColors(unsigned char, PatternType*, std::vector<unsigned int>*)`.

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | patternIndex | — |

Ответ (нужно минимум 3 байта): байт 0 пропускается (эхо индекса? [?]), байт 1 = PatternType,
байты 2+ = упакованные цвета (count = Info.ledCount, формат по Info.ledType) → вектор `uint`.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | эхо/служебный байт [?] | — |
| 1 | 1 | patternType | — |
| 2 | ledCount×(1..3) | упакованные цвета | — |

## Функция 2 — SetPatternColors

Сигнатура: `SetPatternColors(unsigned char patternIndex, PatternType, std::vector<unsigned int> const&)`.

Проверка: `patternIndex <= Info.byte0 + Info.byte1`, иначе отказ. Буфер собирается так:
цвета пакуются (PackRgb888/Mono8/Mono1 по ledType), затем в начало вставляется patternType,
затем в начало — индекс. Итог:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | patternIndex | — |
| 1 | 1 | patternType | — |
| 2 | ledCount×(1..3) | упакованные цвета | — |

Ответ не разбирается.

## Функция 3 — GetPatternName

Сигнатура: `GetPatternName(unsigned char, std::string*)`.

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | patternIndex | — |

Ответ (нужно минимум 2 байта): байт 0 пропускается [?], байт 1 = длина имени (nameLen),
байты 2..2+nameLen = символы имени → std::string.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | эхо/служебный байт [?] | — |
| 1 | 1 | nameLen | — |
| 2 | nameLen | символы имени (ASCII) | — |

## Функция 4 — SetPatternName

Сигнатура: `SetPatternName(unsigned char patternIndex, std::string const&)`.

Проверка: `patternIndex <= Info.byte0 + Info.byte1`. Длина имени усекается до Info.maxNameLength.
Буфер: нули, затем:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | patternIndex | — |
| 1 | 1 | nameLen (усечённая длина) | — |
| 2 | nameLen | символы имени (ASCII) | — |

Ответ не разбирается.

## Уведомления

`onFeatureReport` в классе нет.
