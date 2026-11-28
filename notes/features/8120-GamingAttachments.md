# 0x8120 GamingAttachments

Класс: `devio::Feature8120GamingAttachments` (синхронный, есть `onFeatureReport`).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).
Вызов: `(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,<cached>)`.
Строк трассировки нет.

Общий формат списка насадок (разбирает `parseForAttachments`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | count — число насадок | — |
| 1.. | 1 на штуку | attachmentId за attachmentId (count штук) | — |

## Функция ? — supportedAttachments

Номер функции в коде не виден (анализ кода отбросил аргументы вызова `+0x18`);
по порядку относительно `currentAttachments`=1 и `subscribe`=2 это, вероятно, функция 0 [?].
Запрос пустой [?]. Результат кэшируется (`this+0x25`). Ответ разбирается
`parseForAttachments` в список поддерживаемых насадок (формат списка выше).

## Функция 1 — currentAttachments

Запрос: пустой.

Ответ: разбирается `parseForAttachments` (формат списка выше) — текущие насадки.

## Функция 2 — subscribe

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | count — число attachmentId | — |
| 1.. | 1 на штуку | attachmentId за attachmentId | — |

Перед формированием пакета каждый id сверяется со списком поддерживаемых
(`isValidAttachmentId`, по кэшу `supportedAttachments`). Ответ не разбирается.

## Клиентские помощники (не отдельные функции провода)

- `isValidAttachmentId(id)` — проверка id по кэшированному списку поддерживаемых насадок.
- `parseForAttachments(data)` — разбор тела в список id (формат списка выше).

## Нотификации — `onFeatureReport(event, data)`

Номер события в коде не проверяется. Тело перечитывается в список насадок
(тот же формат: байт 0 — count, далее id), формируется `Report::onAttachmentChanged`.

| Payload | Событие |
|---|---|
| байт 0 count, далее count × id | `Report::onAttachmentChanged` |
