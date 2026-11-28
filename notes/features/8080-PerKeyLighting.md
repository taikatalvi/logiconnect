# 0x8080 PerKeyLighting

Класс: `devio::Feature8080PerKeyLighting`. Содержит синхронные методы (через vtable `+0x18`)
и асинхронные (`…Async`, через vtable `+0x38`, ответ разбирается в лямбдах).

Это НЕ то же, что `0x8081 PerKeyLighting` — отдельный класс с другим протоколом.

Смещения считаются от байта 4 пакета. Все асинхронные лямбды (SetKeyColorsAsync,
SetAllKeysToColorAsync, FlushAsync) отбрасывают ответ (`promise<void>`) — это подтверждения.
Цвета — сырые байты r, g, b (без байтсвопа). KeyType передаётся как 16-битное big-endian.

## Функция 0 — GetInfo

Сигнатура: `GetInfo(LightingInfo&)`. Запрос пустой.

Ответ (ненулевой; читаются байты до смещения 6):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | fieldA [?] (у устройства с product id 0xc32b сбрасывается бит 1) | big-endian |
| 3 | 2 | fieldB [?] | big-endian |
| 5 | 2 | fieldC [?] | big-endian |

Байт 2 не читается. Имена полей LightingInfo из кода не раскрыты [?].

## Функция 1 — GetKeyTypeInfo

Сигнатура: `GetKeyTypeInfo(KeyType, KeyTypeInfo&)`.

Запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |

Ответ (нужно минимум 4 байта, иначе errcode=2):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | fieldA [?] | big-endian |
| 2 | 1 | fieldB [?] | — |
| 3 | 1 | fieldC [?] | — |
| 4 | 1 | fieldD [?] | — |

## Функция 2 — GetKeyColors

Сигнатура: `GetKeyColors(KeyType, PersistenceOptions, std::vector<KeyColorCombination>&)`.

Многопакетное чтение: число ключей для keyType берётся через vtable `+0xb8`, затем в цикле
по 14 ключей за пакет шлётся запрос:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |
| 2 | 2 | startIndex | big-endian |
| 4 | 1 | persistenceOptions | — |

Ответ: байты 0..3 — заголовок (эхо keyType и индекса), далее записи по 4 байта на ключ,
начиная со смещения 4. Записи с keyID==0 пропускаются:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 4 | эхо: keyType (2, BE) + index (2, BE) | big-endian |
| 4 | 4×N | записи KeyColorCombination: [keyID, r, g, b] (N≤14) | — |

## Функция 3 — SetKeyColors / SetKeyColorsAsync

Сигнатура: `SetKeyColors(KeyType, std::vector<KeyColorCombination> const&)` (+ Async).

Список `KeyColorCombination` предварительно пропускается через `c330Fix` (см. ниже). Затем
по 14 записей за пакет формируется запрос; если записей больше — остаток досылается рекурсивно
(sync: vtable `+0xd0`):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |
| 2 | 2 | count — число записей в этом пакете | big-endian |
| 4 | 4×count | записи [keyID, r, g, b] (count≤14, буфер до 60 байт) | — |

Ответ — подтверждение.

## Функция 4 — SetAllKeysToColor / SetAllKeysToColorAsync

Сигнатура: `SetAllKeysToColor(KeyType, Byte r, Byte g, Byte b)` (+ Async). Запрос, 5 байт:

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 2 | keyType | big-endian |
| 2 | 1 | r | — |
| 3 | 1 | g | — |
| 4 | 1 | b | — |

Ответ — подтверждение.

## Функция 5 — FlushLEDS / FlushAsync

Сигнатура: `FlushLEDS` (+ `FlushAsync`). Запрос пустой, ответ — подтверждение.
(`FlushAsync` имеет две лямбды — повтор/продолжение, обе отбрасывают ответ.)

## c330Fix (вспомогательный, не отдельная команда)

Сигнатура: `c330Fix(KeyType, std::vector<KeyColorCombination> const&)`. Квирк конкретного
устройства: если product id устройства (vtable `+0x48` → `+0xa8`) == `0xc330` и keyType == `0x40`,
список фильтруется — остаются только записи с keyID ∈ {1, 2} (`firstByte - 1 < 2`); иначе
возвращается копия списка как есть. Результат используется в SetKeyColors.

## Уведомления

`onFeatureReport` в классе нет.
