# Дизайн приложения — свод

визуальный слой (CSS, шрифты, иконки, иллюстрации) лежит **открыто** и восстанавливается целиком.

## Точки входа (окна)

| Файл | Заголовок окна | Назначение |
|---|---|---|
| `index.html` | Logi Options+ | главное окно |
| `cc.html` | Logi Options+ Configuration | окно настройки устройства (Configuration) |
| `marketplace.html` | Plugin Marketplace | магазин плагинов |

Бандлы (webpack, минифицированы): `app.min.js`, `cc.min.js`, `marketplace.min.js`,
`vendors.min.js`, `runtime.min.js` + номерные чанки. CSS: `app.min.css` (~1.1 МБ — основная
дизайн-система), `vendors.min.css` (234 КБ), `426.min.css`, `cc.min.css`, `marketplace.min.css`.

## Темы

Две темы, переключаются классом на `<body>`:

- **светлая** — `body.light` (259 определений токенов)
- **тёмная** — `body.dark` (257 определений)

Всего **262** дизайн-токена (CSS custom properties). Полная таблица `токен | светлая | тёмная` —
в [`_design_tokens.tsv`](_design_tokens.tsv) и [`_design_tokens.json`](_design_tokens.json).

### Крупнейшие группы токенов

`primary` (35) · `overlay` (13) · `profiles` (13) · `slot` (13) · `color` (9) · `icon` (9) ·
`tile` (9) · `shadow` (8) · `battery` (7) · `host` (7) · `notification` (7) · `rating` (7) ·
`text` (7) · `label` (6) · `error` (4) · `input` (4) · `modal` (4) · `toggle` (4) · `splashscreen` (4).

## Палитра (ядро)

Фирменный акцент: в светлой теме — **фиолетовый**, в тёмной — **бирюзовый**.

| Токен | Светлая | Тёмная | Роль |
|---|---|---|---|
| `--primary-500` | `#814efa` | `#00ead0` | основной акцент (бренд) |
| `--primary-400` | `#9a71fb` | `#33efda` | акцент −1 |
| `--primary-300` | `#b395fc` | `#66f2e3` | акцент −2 |
| `--primary-200` | `#cdb8fd` | `#99f7ec` | акцент −3 |
| `--primary-hover` | `#673ec8` | `#03dbc3` | наведение на акцент |
| `--primary-active-hover` | `#6039b2` | `#03baa5` | нажатие |
| `--primary-light` | `#d3c3fe` | `#99f7ec` | светлый акцент |
| `--primary-dark` | `#170e2e` | `#112c36` | тёмный акцент |
| `--primary-transparent` | `rgba(129,78,250,.1)` | `rgba(0,234,208,.1)` | подложка акцента |
| `--primary-gradient-background` | `linear-gradient(180deg,#a04efa,#814efa)` | `linear-gradient(180deg,#00dcea,#00ead0)` | градиент-кнопка |
| `--body-background` | `#fff` | `#000` | фон окна |
| `--text` | `#222425` | `#fbfbfb` | основной текст |
| `--secondary-100` | `#fbfbfb` | `#191919` | поверхность 1 |
| `--secondary-200` | `#f0f0f0` | `#333` | поверхность 2 |
| `--secondary-400` | `#d9d9d9` | `#666` | границы/разделители |
| `--overlay-light` | `rgba(0,0,0,.1)` | `rgba(0,0,0,.2)` | тень/оверлей |
| `--error` | `#ff2947` | `#ff2947` | ошибка (одинаково в обеих) |

Остальные ~245 токенов (батарея, слоты профилей, тосты-уведомления, рейтинг, тумблеры,
сплэш-скрин и т.д.) — в таблице `_design_tokens.tsv`.

## Типографика

Бренд-гарнитура — **BrownPro** (фирменный шрифт Logitech), резервная — **MyriadPro**,
плюс иконочный шрифт **iconfont**.

| Семейство | Начертания | Файлы |
|---|---|---|
| BrownPro | Light / Regular / Bold | `c941ba…woff2`, `8c6a18…woff2`, `669ffb…woff2` |
| MyriadPro | Light / Regular / Bold | `4c83e5…woff2`, `f71a6e…woff2`, `865a4a…woff2` |
| iconfont | 400 | `294c54…eot`, `d631d6…woff2`, `7b54bb…woff`, `120228…ttf`, `ce9ce7…svg` |

**Шкала кеглей** (как в CSS): 8–120 px (основные 11–16 px для текста, 18–40 px заголовки) +
rem-значения `.75 /.825 /.85 /.875 / 1.2 / 1.5 / 2 / 2.5`.

**Шкала скруглений** (`border-radius`): 1–50 px + `100px`/`999px` («таблетка»); ходовые — 4, 8,
12, 16 px.

## Иконки

Иконочный шрифт `iconfont`, классы `icon-<имя>` (`[class^=icon-]:before{font-family:iconfont}`).
SVG-версия шрифта (`assets/ce9ce7ffb54f2159c2cb.svg`) содержит **полную карту**:
**247 именованных глифов** с кодпоинтами (`U+E9xx`) и векторными контурами. Авторитетный список
`имя → кодпоинт` — в [`_design_icons.txt`](_design_icons.txt); сами контуры отрисованы в
галерее (`design-gallery.html`). Примеры имён:

- навигация: `icon-close`, `icon-add`, `icon-search`, `icon-settings`, `icon-edit`, `icon-delete`,
 `icon-trash`, `icon-copy`, `icon-checkmark`, `icon-dots-menu-animated`;
- стрелки/шевроны: `icon-arrow-big-{up,down,left,next}`, `icon-chevron-{big,small}-{up,down,left,right}`,
 `icon-arrow-controls`, `icon-arrow-upandown`;
- батарея: `icon-battery-{empty,almostempty,mid,almostfull,full,charging,receiver}`;
- Bluetooth: `icon-bluetooth`, `icon-bluetoothsignal{low,med,full}`;
- подсветка: `icon-backlighting-{breathing,charge,contrast,random,reaction,wave}`;
- состояния: `icon-warning-filled`, `icon-checkboxempty`, `icon-drag-and-drop`, `icon-dot-{top,bottom}`.

В `app.min.css` карты «класс → глиф `\e…`» нет, но она есть в самом SVG-шрифте (атрибуты
`glyph-name` + `unicode`), откуда имя, код и контур восстановлены полностью.

> Визуальные галереи (самодостаточные HTML в корне проекта, открываются в браузере без
> зависимостей, встроены реальные ресурсы):
> - [`design-gallery.html`](../design-gallery.html) — палитра обеими темами, образцы BrownPro,
> сетка всех 247 иконок с поиском;
> - [`webp-gallery.html`](../webp-gallery.html) — все 263 webp-иллюстрации с фильтром по
> имени/форме и сортировкой (имена — хеши, см. ниже).

## Растр, вектор, анимации (папка `assets/`)

| Тип | Кол-во | Что это |
|---|---|---|
| `.svg` | 189 | векторные иконки/иллюстрации |
| `.webp` | 263 | растровые иллюстрации, превью фич, онбординг |
| `.webm` | 73 | видео-анимации (онбординг/демо фич) |
| `.gif` | 2 | анимации |
| `.wav` | 1 | звук |
| шрифты | 24 | woff2/woff/ttf/otf/eot/svg (бренд + icon + emoji-fallback) |

**Важно:** имена файлов — content-hash от webpack (`<hex>.webp`), оригинальные/семантические
имена при сборке потеряны, а ссылки на них собираются в JS по карте модулей. Поэтому сами файлы
полностью доступны и открываются, но «что есть что» надёжно не маппится из артефактов — только
просмотром. Это тот же предел, что и с именами полей `[?]` в протоколе.

## Чего в asar нет

- Фото/рендеры конкретных устройств — приложение тянет их по сети из депо в рантайме.
- Семантические имена для хешированных `assets/*.webp/.webm/.svg` (кроме iconfont) — утеряны при
 сборке (webpack content-hash); сами файлы доступны, но «что есть что» — только просмотром.

(Карта глифов iconfont ранее считалась утраченной — на деле она есть в SVG-шрифте и восстановлена.)
