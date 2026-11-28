# 0x1807 ConfigurableProperties

Класс: `devio::Feature1807ConfigurableProperties` (синхронный; команды через слот vtable +0x18).

Смещения параметров и ответа считаются от байта 4 пакета (сразу после заголовка).
Устройство близко к 0x0011 PropertyAccess: отдельные команды + составные методы-обёртки,
которые их последовательно вызывают через vtable (+0xb0 getPropertyInfo, +0xb8 selectProperty,
+0xc0 readProperty, +0xc8 writeProperty).

## Функция 0 — getPropertyInfo

Сигнатура: `getPropertyInfo(Byte id, bool& b1, bool& b2, bool& b3, unsigned short& size)`.

Запрос (1 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | идентификатор свойства (`id`) | — |

Ответ (нужно минимум 3 байта, иначе код ошибки 2):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | флаги: бит 2 → `b1`, бит 1 → `b2`, бит 0 → `b3` | — |
| 1 | 2 | `size` — размер свойства в байтах | big-endian |

Смысл флагов подтверждён текстами ошибок в составном `readProperty(Byte, vector&)`:
- бит 0 = 0 → «The property is not supported»;
- бит 1 = 0 → «The property is not present»;
- бит 2 ≠ 0 → «The property is corrupted».

## Функция 1 — selectProperty

Сигнатура: `selectProperty(Byte id, unsigned short arg2, unsigned short arg3)`.

Запрос (5 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | идентификатор свойства (`id`) | — |
| 1 | 2 | `arg2` — по смыслу смещение чтения [?] (составные методы передают 0) | big-endian |
| 3 | 2 | `arg3` [?] (составные методы передают 0) | big-endian |

Ответ: не разбирается.

## Функция 2 — readProperty

Сигнатура: `readProperty(std::vector<Byte>& out)`.

Запрос: без параметров.

Ответ: весь блок параметров ответа копируется в `out` как есть, без проверки длины.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | до конца ответа | очередная порция данных выбранного свойства | — |

## Функция 3 — writeProperty

Сигнатура: `writeProperty(std::vector<Byte> const& data)`.

Запрос: байты `data` копируются как есть.

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | длина data | записываемые байты | — |

Ответ: не разбирается.

## Функция 4 — deleteProperty

Сигнатура: `deleteProperty(Byte id)`.

Запрос (1 байт):

| Смещение | Размер | Поле | Порядок байт |
|---|---|---|---|
| 0 | 1 | идентификатор свойства (`id`) | — |

Ответ: не разбирается.

## Составной метод readProperty(Byte id, vector& out)

Собственных команд не шлёт:
1. `getPropertyInfo(id)` → флаги и `size`; при bit0=0/bit1=0/bit2≠0 — ошибка (тексты выше).
2. `selectProperty(id, 0, 0)`.
3. Цикл, пока остаток `size` не 0: `readProperty(chunk)`; берётся `min(остаток, 16)` байт,
 дописывается в `out`, остаток уменьшается.

## Составной метод writeProperty(Byte id, vector const& data)

1. `getPropertyInfo(id)` → при bit0=0 ошибка «The property is not supported».
2. `selectProperty(id, 0, 0)`.
3. Цикл: отправка `data` кусками по 16 байт через `writeProperty(chunk)`.

## Уведомления

Обработчика `onFeatureReport` в классе нет.

## Не разобрано

- Точный смысл `arg2`/`arg3` в `selectProperty` (в коде встречается только значение 0).
