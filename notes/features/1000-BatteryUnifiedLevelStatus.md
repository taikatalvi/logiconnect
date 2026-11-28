# 0x1000 BatteryUnifiedLevelStatus

Класс: `devio::Feature1000BatteryUnifiedLeveStatus` (синхронный; имя класса в бинаре
написано с опечаткой — «Leve» без «l»).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).

## Функция 0 — GetBatteryLevelStatus

Запрос: параметров нет (вызов с пустым вектором, флаг кэша 0).

Ответ (нужно минимум 3 байта):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | batteryDischargeLevel | — |
| 1 | 1 | batteryDischargeNextLevel | — |
| 2 | 1 | batteryStatus | — |

Строка трассировки: `GetBatteryLevelStatus(*BatteryDischargeLevel = %d, *BatteryDischargeNextLevel = %d, *BatteryStatus = %d)`.

## Функция 1 — GetBatteryCapability

Запрос: параметров нет (вызов с пустым вектором, флаг кэша 1).

Ответ (нужно минимум 5 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | numberOfLevels | — |
| 1 | 1 | flags | — |
| 2 | 2 | nominalBatteryLife | big-endian |
| 4 | 1 | batteryCriticalLevel | — |

Строка трассировки: `GetBatteryCapability(*NumberOfLevels = %d, *Flags = %d, *NominalBatteryLife = %d, *BatteryCriticalLevel = %d)`.

## Уведомления — onFeatureReport

Метод получает номер события готовым аргументом (`onFeatureReport(int, const vector<Byte>&)`);
в коде номер события не проверяется (разбирается при любом номере).

| Данные | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | batteryDischargeLevel | — |
| 1 | 1 | batteryDischargeNextLevel | — |
| 2 | 1 | batteryStatus | — |

Нужно минимум 3 байта полезной нагрузки. Структура совпадает с ответом функции 0.
Собранный `Report` рассылается через `Producer<IIFeature1000BatteryUnifiedLevelStatus::Report>`.
