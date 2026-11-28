# 0x2205 PointerMotionScaling

Класс: `devio::Feature2205PointerMotionScaling` (синхронный).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).
Вызов: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.

## Функция 0 — GetPointerScalingValue

Запрос: пустой.

Ответ (нужно минимум 2 байта):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | currentScalingValue | big-endian |

Имя поля из трассировки: `currentScalingValue`.

## Функция 1 — SetPointerScalingValue

Перед отправкой вызывается `Feature::set_configured`.

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | currentScalingValue | big-endian |

Ответ не разбирается. Имя поля из трассировки: `currentScalingValue`.

## Нотификации

В этом классе не обнаружено.
