# 0x8320 JackDetection

Класс: `devio::Feature8320JackDetection` (синхронный).

Смещения считаются от байта 4 пакета. Вызов транспорта:
`(**(code**)(*(long*)this+0x18))(this,<func>,&params,&resp,0)`.

## Функция 0 — getJackStatus

Запрос: параметров нет.

Ответ (нужно минимум 2 байта), читаются два отдельных байта:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | jackStatuses | — |
| 1 | 1 | jackAvailable | — |

Трасса: `getJackStatus(jackStatuses = %d, jackAvailable = %d)`.

## Уведомления (onFeatureReport)

Событие 0 (`param_1 != 0` отбрасывает прочие). Полезная нагрузка — минимум 2 байта; читаются как единое 16-битное значение сырым копированием (`*(undefined2*)param_2`, без перестановки → little-endian) и кладутся в объект `Report` (строка `Feature8320JackDetection::Report...`). По аналогии с `getJackStatus` это те же два байта (байт 0 — jackStatuses, байт 1 — jackAvailable).

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | jackStatuses+jackAvailable (сырые 2 байта) [?] | little-endian |
