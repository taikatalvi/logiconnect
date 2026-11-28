# 0x8330 MicrophonePolarPattern

Класс: `devio::Feature8330MicrophonePolarPattern` (синхронный).

Смещения считаются от байта 4 пакета. Вызов транспорта:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

### Значения PolarPattern (`helperGetPatternName`, switch по id 1..4)

| id | Имя |
|---|---|
| 1 | Cardioid Stereo |
| 2 | Cardioid Mono |
| 3 | Bidirectional |
| 4 | Omnidirectional |

Декодирование байта в id (`getPatternIdFromByte`, тот же приём в get/set): если `(b-1) & 0xfc == 0` (т.е. `b ∈ {1,2,3,4}`), id = `b`, иначе `0` (недопустимо).

## Функция 0 — getInfo

Запрос: параметров нет.

Ответ: байт 0 — битовая маска поддерживаемых паттернов. За каждый установленный бит в выходной `vector<PolarPattern>` добавляется соответствующий id:

| Бит байта 0 | Добавляемый id | Паттерн |
|---|---|---|
| 0 (0x01) | 1 | Cardioid Stereo |
| 1 (0x02) | 2 | Cardioid Mono |
| 2 (0x04) | 3 | Bidirectional |
| 3 (0x08) | 4 | Omnidirectional |

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | битовая маска поддерживаемых паттернов | — |

## Функция 1 — getMicPolarPattern

Запрос: параметров нет.

Ответ (байт 0 декодируется в id паттерна, см. выше):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | текущий PolarPattern (1..4, иначе 0) | — |

## Функция 2 — setMicPolarPattern

Сигнатура `setMicPolarPattern(PolarPattern, PolarPattern*)`. Запрос (`operator_new(1)`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | PolarPattern (значение id) | — |

Ответ (эхо/подтверждение, байт 0 декодируется в id):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | установленный PolarPattern | — |

## Уведомления (onFeatureReport)

Событие 0 (`param_1 == 0`). Байт 0 декодируется тем же приёмом (`(b-1) & 0xfc == 0` → id = b, иначе 0) и кладётся в `Report` как текущий PolarPattern.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | PolarPattern (1..4) | — |

## Прочее

Вспомогательные методы `helperGetIntFromPattern`, `helperGetPatternFromInt` — тривиальные преобразования enum↔int (тела по 8–20 байт), в протоколе не участвуют.
