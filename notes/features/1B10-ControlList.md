# 0x1B10 ControlList

Класс: `devio::Feature1B10ControlList` (синхронный, команды через слот vtable `+0x18`).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).

## Функция 0 — getCount

Запрос: без параметров.

Ответ (нужен минимум 1 байт, иначе код ошибки 2):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | count — число control ID | — |

## Функция 1 — getControlList

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | index — стартовый индекс в списке | — |

Ответ (нужен минимум 16 байт, иначе код ошибки 2) — массив из восьми control ID:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | controlId[0] | big-endian |
| 2 | 2 | controlId[1] | big-endian |
| 4 | 2 | controlId[2] | big-endian |
| 6 | 2 | controlId[3] | big-endian |
| 8 | 2 | controlId[4] | big-endian |
| 10 | 2 | controlId[5] | big-endian |
| 12 | 2 | controlId[6] | big-endian |
| 14 | 2 | controlId[7] | big-endian |

Результат отдаётся как `std::array<unsigned short, 8>`.

## Уведомления

`onFeatureReport` в классе нет.
