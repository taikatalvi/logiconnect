# UI Logi Options+ → HID++: сопоставление настроек и feature id

Бандлы минифицированы и обфусцированы (obfuscator.io-подобно: массив строк с
самодекодированием + «string splitting»), поэтому строковые литералы разрезаны на
куски и частью спрятаны в декодер-массиве. JS **не исполнялся**: все токены ниже
получены только чтением файла как текста (куски `'...'+'...'`, склеенные подряд).

Статус пометок: **[код]** — токен прочитан дословно в бандле; **[скл.]** —
восстановлен из соседних литеральных кусков (приведена исходная форма кусков);
**[?]** — догадка/не подтверждено.

> Важное ограничение, определяющее весь документ: **в UI нигде нет hex-идентификаторов
> HID++-фич в читаемом виде** (ни `"1b04"`, ни `0x1b04`, ни `logi.protocol.*`, ни
> `protobuf` — все совпадения `grep` на «1b04/2201/8071» оказались частями
> обфусцированных имён переменных `_0x1b04e4` и индексов декодера). UI оперирует
> **высокоуровневыми ключами настроек**, а трансляцию ключ→feature id делает нативный
> агент. Поэтому колонка «feature id» ниже взята из нативного кода
> (`notes/features/*`) и привязана к UI-токену **по совпадению смысла имени**
> (в терминах задачи — «очевидно названный обработчик»), а не по ссылке на id в JS.
> Где смысловая привязка не однозначна — стоит **[?]**.

## 1. Архитектура UI (кратко)

Три процесса:

1. **Renderer** — React-приложение (`index.html` → `runtime.min.js`, `vendors.min.js`,
 `app.min.js`; ленивые чанки `46.min.js`, `520.min.js`, `166.min.js`, `426.min.js`).
 Отдельное окно «Control Center» — `cc.html` → `cc.min.js`; магазин профилей —
 `marketplace.html` → `marketplace.min.js`. Логика настроек устройств живёт
 преимущественно в `app.min.js` (+ ленивые `46`/`520`); `cc.min.js` — это оверлей
 Control Center (отдельная webpack-сборка, та же обфускация).
2. **Main (Electron)** — `main.js`: держит сокеты к агенту, стор настроек,
 окна/диалоги.
3. **Нативный агент** — `logioptionsplus_agent` (см. `notes/01-transport.md`): HID++.

### Renderer ↔ Main: Electron IPC

`preload.bundle.js` через `contextBridge.exposeInMainWorld` публикует семь объектов:
`electronOn`, `electronSend`, `electronInvoke`, `electronStore`, `electronNet`,
`electronVoice`, `electronCC`, `electronProcess`. Всё поверх `ipcRenderer.send/on/invoke`.
Имена каналов — в enum-модулях preload **[код]**:

- `electronStore` → `ChannelsForStore`: `GET_SETTINGS`, `SET_SETTINGS` (стор настроек).
- `electronNet` → `SocketEvent`: `CREATE_CONNECTION`, `CONNECT_AGENT`, `SOCKET_SEND`,
 `SOCKET_ON_MESSAGE`, `SOCKET_OPEN/CLOSE/ERROR`, `SOCKET_GET_STATE`. Это и есть канал к
 агенту устройств. Параллельно — три независимых сокета: агент (`SocketEvent.*`),
 голос (`SOCKET_VOICE_*`, `CONNECT_VOICE_AGENT`), Control Center (`SOCKET_CC_*`).

То есть renderer сам сокет не открывает: он шлёт `SOCKET_SEND` в main, main пишет в
сокет агента и возвращает ответы событием `SOCKET_ON_MESSAGE`.

### Main ↔ Агент: локальный доменный сокет + длиннопрефиксный кадр, полезная нагрузка — JSON

`main.js`, обработчик `CREATE_CONNECTION` строит путь
`connectionPath = N("logitech_kiros_agent")`, где **[код]**:

```
r = MD5(os.userInfo.username)
путь = "\\\\.\\pipe\\" + name + "-" + r // Windows (named pipe)
 "/tmp/" + name + "-" + r // macOS/Linux (unix-сокет)
```

(голосовой сокет — тем же способом: `N("logitech_kiros_logivoice")`.)

Транспорт — Node `require("net")` (не WebSocket: `grep WebSocket main.js` = 0). Кадр
собирается в `send` **[код]**:

```
route = Buffer.from("json") // тег канала
frame:
 [uint32 LE len(route)+len(msg)+8] // общий размер
 [uint32 BE len(route)] [ route="json" ]
 [uint32 BE len(msg)] [ msg ] // msg — JSON-строка в байтах
```

Приём — конечный автомат `onData` (состояния читают длины через `readUInt32BE`).
Тег маршрута — литерал `"json"` **[код]**, то есть **полезная нагрузка между renderer
и агентом — JSON, protobuf нигде нет** (`logi.protocol` и `protobuf` в бандлах не
встречаются). Уровень сообщений виден по UI-токенам: `REQUEST`, `NOTIFICATION`,
`SUBSCRIBE`, поле `"type"`, `payload`, `"Settings response"` **[код]** — это
request/notification/subscribe-протокол поверх JSON, а не сырые HID++-пакеты.

Вывод по архитектуре: **IPC renderer↔main — Electron `ipcRenderer`; main↔агент —
JSON поверх локального unix-сокета/именованного канала `logitech_kiros_agent-<md5(user)>`
с простым бинарным кадром `[LE total][BE len "json"]["json"][BE len msg][msg]`.**

## 2. Feature id → UI-настройка

id — из `notes/features/*`; привязка по смыслу UI-токена (JS id не называет).
Файл-источник токена — `app.min.js`, если не указано иное.

| HID++ id | Фича (нативно) | UI-настройка / capability | JS-токен (цитата) | Статус |
|---|---|---|---|---|
| 2201 | AdjustableDPI | уровни/диапазон DPI, шаг | `dpiLevel`, `dpiRange`, `pointerSpeedDpi` [код]; `'DPISpeedSt'`+… (→ `DPISpeedStepSize`) [скл.] | привязка надёжна |
| 2110 / 2111 | SmartShift / с регулируемым торком | порог/вкл. SmartShift колеса | `smartshift`, `'smartshift'`, `SMARTSHIFT` [код]; `scrollwheel-smartshift`, `readDeviceSmartshift` [скл.] | привязка надёжна |
| 2130 | RatchetWheel | режим храповика/свободного хода | `RATCHET`, `FREESPIN`, `freeSpin`/`freespin` [код] | привязка надёжна |
| 2150 | Thumbwheel | настройки бокового ролика | `thumbwheel`, `ThumbWheel` [код]; `'mouseThumbWheelSetti'`+… [скл.] | привязка надёжна |
| 2121 | HiResWheel | скорость/инерция прокрутки | `scroll-speed-value`, `DefaultScrollSpeedPercent`, `scrollWheelCapabilit`(y) [скл.] | [?] может делить с 2130/2150 |
| 1982 | Backlight (мышь/клавиатура) | подсветка: вкл./таймаут/эффект | `'BACKLIGHTI'+'NG_SETTING'+'S'` (→ `BACKLIGHTING_SETTINGS`), `BACK_LIGHTING_TIMEOUT`, `'BACKLIGHT_'+'EFFECT_WAV'+'E'` [скл.] | привязка надёжна |
| 1981 / 1983 | KeyboardBacklight | то же для клавиатур | те же `BACKLIGHT*`-токены [скл.] | [?] какой именно из 1981/1982/1983 |
| 8071 / 8070 | RGBEffects / ColorLEDEffects | выбор эффекта подсветки | `EFFECT_LIST`, `'EFFECT_NON'+'E'` (→ `EFFECT_NONE`), `BREATHING_`, `RAINBOW` [код/скл.] | привязка надёжна; номер эффекта — нет (см. §3) |
| 1B04 | SpecialKeys (reprog CID) | переназначение кнопок, divert | `activeAssignment(s)`, `actionType`, `KEYSTROKE`, `divert` [код] | привязка надёжна; CID↔имя — нет |
| 1C00 | PersistentRemappableAction | сохранённые назначения кнопок | `activeAssignment`, `assignmentSlots`, `/macro_assignments/update` [код/скл.] | [?] делит токены с 1B04 |
| 6501 | Gestures | жесты (зоны/действия) | `gestureActions`, `gestureZone`, `UI_GESTURE_3_FINGER_`, `ZOOM_GESTURE` [код/скл.] | привязка надёжна; номер жеста — нет |
| 8100 | OnboardProfiles | режим onboard/host память | `onboardMode` [код] | привязка надёжна |
| 1814 / 1815 | ChangeHost / HostsInfos | переключение хостов, Flow | `FLOW_CONFIG`(`'FLOW_CONFI'`+…), `FLOW_DISABLED_HOST`, `onSetDeviceFlowConf`(ig) [скл.] | [?] Flow — поверх сети, не только HID++ |
| 1000 / 1004 | Battery(Unified) | заряд/режим экономии | `BATTERY_PERCENTAGE`, `BATTERY_SAVING_MODE` [код] | [?] «saving mode» может быть 1010 |
| 19B0 | HapticFeedback | отклик/воспроизведение waveform | `HAPTIC_PLAY_WAVEFORM`, `hasHapticCapabilities` [скл.] | привязка надёжна |
| 1A00 | PresenterControl | лазер/спотлайт презентера | `ASSIGNMENT_NAME_LASER_POINTER` [скл.] | [?] presenter-режим |
| — (CID/divert) | «crown» MX Master | режим колеса-короны | `hasCrownCapability`, `CROWN_MODE`, `DialControl`, `DIAL_SPEED` [код] | [?] у короны нет отдельного id; идёт через 1B04 divert |

Итого со ссылающимся UI-токеном: **≈14 feature id** (без учёта помеченных [?] дублей
1981/1983 и «crown»; с ними — 17 строк таблицы).

## 3. Восстановленные имена для нативных `[?]`

**Прямого восстановления почти нет.** Нативные `[?]`-поля — это **байтовые поля по
смещениям** (`fieldA/B/C`, `pos/group/gmask`, `byte0..6`, числовые `effectId`,
`gesture_index`, `controlId`). UI обфусцирован и работает на уровень выше: он не несёт
ни числовых значений enum, ни имён байтовых полей. Поэтому связать конкретный номер с
именем по JS **нельзя**, и честный ответ — большинство `[?]` из
`notes/features/{8071,8070,8100,1B04,6501}.md` по UI не раскрываются.

Что всё же извлекается — это **наборы человекочитаемых имён концепций**, которые
нативный enum нумерует (имя есть, привязки имя↔номер нет). Привожу как кандидатов:

| Нативное `[?]` (где) | Что раскрывает UI | JS-токен (цитата) | Статус |
|---|---|---|---|
| `effectId` эффекта подсветки (8071 `GetEffectInfo` / 8070 `GetZoneEffectInfo`) | набор имён эффектов: «нет», «дыхание», «радуга/спектр», «волна» | `'EFFECT_NON'+'E'`(→`EFFECT_NONE`), `BREATHING_`, `RAINBOW`, `'BACKLIGHT_'+'EFFECT_WAV'+'E'`(→`…WAVE`) [скл.] | [?] имена есть, **номер эффекта не привязан** |
| `controlId (cid)` список/назначение (1B04) | тип назначаемого действия, а не имя CID | `actionType`, `KEYSTROKE`, `divert`, `ASSIGNMENT_NAME_NONE`, `ASSIGNMENT_NAME_TIMER`, `ASSIGNMENT_NAME_CROP`, `ASSIGNMENT_NAME_LASER_POINTER` [скл.] | [?] это имена **действий**, не поля `pos/group/gmask` |
| `gesture_index` (6501) | зоны/модификаторы жестов | `gestureZone`, `UI_GESTURE_3_FINGER_`, `ZOOM_GESTURE`, `SLOT_NAME_ZOOM_GESTURE` [скл.] | [?] имя зоны/жеста, **номер не привязан** |
| флаги/байты onboard (8100 `byte0..6`) | только понятие режима | `onboardMode` [код] | не раскрывает байтовые поля |
| полярная диаграмма микрофона | — | найдено лишь родовое `STEREO`; `cardioid/omni/bidirectional` отсутствуют | **не восстановлено** |
| `pos/group/gmask/additionalFlags` (1B04 смещения 5–8); `fieldA/B/C` (8070/8071); sector/sectorAddr (8100) | — | в UI нет соответствующих токенов | **не восстановлено** |

Итого реально восстановленных **числовых** имён полей/enum с привязкой к значению: **0**.
Восстановлены лишь **наборы имён концепций** (эффекты подсветки, действия кнопок, зоны
жестов) без привязки к номеру — перечислены выше как `[?]`-кандидаты.

## Оговорки

- Токены со статусом **[скл.]** собраны из соседних литеральных кусков; части, уходящие
 в декодер-массив (`_0x…(0xNNNN)`), прочитать статически нельзя, поэтому отдельные
 имена усечены (в тексте приведена подтверждённая `grep -F` форма кусков).
- Привязка «feature id ↔ настройка» сделана по смыслу имени UI-токена и сверена с
 `notes/features/*`; это не ссылка на id в JS (их там нет). Спорные привязки помечены `[?]`.
- Числовые значения enum/байтовых полей из нативных `[?]` средствами UI
 восстановить не удалось — агент транслирует высокоуровневый JSON в HID++ сам.
