# 0x0309 LightSpeedPairing

Класс: `devio::Feature0309LightSpeedPairing` (асинхронный, вызовы через слот vtable `+0x38`).

Смещения считаются от первого байта параметров (байт 4 пакета).

## Функция 0 — startPairing

Запрос: пустой.
Ответ: не разбирается (промис `void`), тело ответа отбрасывается.

## Функция 1 — stopPairing

Запрос: пустой.
Ответ: не разбирается (промис `void`).

## Функция 2 — getConnectionStatus

Запрос: пустой.

Ответ (при пустом ответе бросается `DevioExceptionCommandResponseTooShort`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | статус соединения; значение ограничивается диапазоном 0..2 (`if (v>1) v=2`) | — |

## Функция 3 — getLastConnectedDeviceSerialNum

Запрос: пустой.

Ответ (при пустом ответе или если длина ≤ значения байта 0 — `DevioExceptionCommandResponseTooShort`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | длина серийного номера (N) | — |
| 1 | N | серийный номер (строка) | — |

## Уведомления

`onFeatureReport`:

- Событие 1 (`param_1 == 1`) — `Event::onConnectionStatusEvent` (трасса «Connection status event %d»).
 При пустой нагрузке бросается `DevioExceptionCommandResponseTooShort`.

 | Смещение | Размер | Поле | Порядок байт |
 |---|---|---|---|
 | 0 | 1 | статус соединения | — |

- Событие 0 (`param_1 == 0`) — `Event::onHaltEvent` (трасса «Pairing halt event %d»).
 При пустой нагрузке бросается `DevioExceptionCommandResponseTooShort`.

 | Смещение | Размер | Поле | Порядок байт |
 |---|---|---|---|
 | 0 | 1 | причина/код остановки pairing [?] | — |
