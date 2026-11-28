# logiconnect

Нативный клиент на C++ Qt/QML, воспроизводящий интерфейс Logi Options+ поверх
локального протокола **LogiConn** (связь приложения с системным агентом), плюс
документация самого протокола.

> Неофициальный проект. Не связан с Logitech и не поддерживается ею.

## Состав

- **`qt-native/`** — клиент (Qt 6, QML) и мок-агент на чистом C++.
  - `src/` — `main.cpp`, `AgentClient` (клиент LogiConn поверх `QLocalSocket`),
    `mock_agent.cpp` (мок-агент: те же кадры/REST-JSON, два устройства, live-батарея).
  - `qml/` — экраны: список устройств, карточка устройства (Point & Scroll / Lighting /
    Buttons), модалка назначения кнопок, светлая/тёмная тема.
  - `fonts/` — шрифты интерфейса и иконок.
- **`notes/`** — документация протокола: `PROTOCOL.md` (единый свод), транспорт devio,
  HID++ 1.0/2.0, каталог фич (`notes/features/*.md`), дизайн-токены.
- **`proto_decoded/`** — восстановленные protobuf-дефиниции прикладной модели.
- **`tools/`** — вспомогательные скрипты анализа.

## Протокол LogiConn (кратко)

Приложение общается с агентом по UNIX-сокету кадрами:

```
[4B total length LE][4B protoLen BE]["json"][4B payloadLen BE][payload]
```

Полезная нагрузка — REST-over-socket JSON: запрос `{msg_id, verb, path, payload}`,
успех — `response.result.code === "SUCCESS"`, данные в `payload`. Полное описание —
в [`notes/PROTOCOL.md`](notes/PROTOCOL.md).

## Сборка клиента

Требуется Qt 6 (qtbase + qtdeclarative), CMake, Ninja.

```bash
cd qt-native
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Запуск (клиент + мок-агент):

```bash
cd qt-native
./build/mockagent & ./build/logiqt
```
