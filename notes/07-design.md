# Application design — summary

The visual layer (CSS, fonts, icons, illustrations) is stored **openly** and can be reconstructed in full.

## Entry points (windows)

| File | Window title | Purpose |
|---|---|---|
| `index.html` | Logi Options+ | main window |
| `cc.html` | Logi Options+ Configuration | device configuration window (Configuration) |
| `marketplace.html` | Plugin Marketplace | plugin marketplace |

Bundles (webpack, minified): `app.min.js`, `cc.min.js`, `marketplace.min.js`,
`vendors.min.js`, `runtime.min.js` + numbered chunks. CSS: `app.min.css` (~1.1 MB — the main
design system), `vendors.min.css` (234 KB), `426.min.css`, `cc.min.css`, `marketplace.min.css`.

## Themes

Two themes, switched by a class on `<body>`:

- **light** — `body.light` (259 token definitions)
- **dark** — `body.dark` (257 definitions)

A total of **262** design tokens (CSS custom properties). The full `token | light | dark` table is
in [`_design_tokens.tsv`](_design_tokens.tsv) and [`_design_tokens.json`](_design_tokens.json).

### Largest token groups

`primary` (35) · `overlay` (13) · `profiles` (13) · `slot` (13) · `color` (9) · `icon` (9) ·
`tile` (9) · `shadow` (8) · `battery` (7) · `host` (7) · `notification` (7) · `rating` (7) ·
`text` (7) · `label` (6) · `error` (4) · `input` (4) · `modal` (4) · `toggle` (4) · `splashscreen` (4).

## Palette (core)

Brand accent: in the light theme — **purple**, in the dark theme — **turquoise**.

| Token | Light | Dark | Role |
|---|---|---|---|
| `--primary-500` | `#814efa` | `#00ead0` | main accent (brand) |
| `--primary-400` | `#9a71fb` | `#33efda` | accent −1 |
| `--primary-300` | `#b395fc` | `#66f2e3` | accent −2 |
| `--primary-200` | `#cdb8fd` | `#99f7ec` | accent −3 |
| `--primary-hover` | `#673ec8` | `#03dbc3` | accent hover |
| `--primary-active-hover` | `#6039b2` | `#03baa5` | press |
| `--primary-light` | `#d3c3fe` | `#99f7ec` | light accent |
| `--primary-dark` | `#170e2e` | `#112c36` | dark accent |
| `--primary-transparent` | `rgba(129,78,250,.1)` | `rgba(0,234,208,.1)` | accent backing |
| `--primary-gradient-background` | `linear-gradient(180deg,#a04efa,#814efa)` | `linear-gradient(180deg,#00dcea,#00ead0)` | gradient button |
| `--body-background` | `#fff` | `#000` | window background |
| `--text` | `#222425` | `#fbfbfb` | main text |
| `--secondary-100` | `#fbfbfb` | `#191919` | surface 1 |
| `--secondary-200` | `#f0f0f0` | `#333` | surface 2 |
| `--secondary-400` | `#d9d9d9` | `#666` | borders/dividers |
| `--overlay-light` | `rgba(0,0,0,.1)` | `rgba(0,0,0,.2)` | shadow/overlay |
| `--error` | `#ff2947` | `#ff2947` | error (identical in both) |

The remaining ~245 tokens (battery, profile slots, toast notifications, rating, toggles,
splash screen, etc.) are in the `_design_tokens.tsv` table.

## Typography

The brand typeface is **BrownPro** (Logitech's corporate font), the fallback is **MyriadPro**,
plus the icon font **iconfont**.

| Family | Weights | Files |
|---|---|---|
| BrownPro | Light / Regular / Bold | `c941ba…woff2`, `8c6a18…woff2`, `669ffb…woff2` |
| MyriadPro | Light / Regular / Bold | `4c83e5…woff2`, `f71a6e…woff2`, `865a4a…woff2` |
| iconfont | 400 | `294c54…eot`, `d631d6…woff2`, `7b54bb…woff`, `120228…ttf`, `ce9ce7…svg` |

**Font-size scale** (as in CSS): 8–120 px (main range 11–16 px for text, 18–40 px for headings) +
rem values `.75 /.825 /.85 /.875 / 1.2 / 1.5 / 2 / 2.5`.

**Corner-radius scale** (`border-radius`): 1–50 px + `100px`/`999px` ("pill"); common ones are 4, 8,
12, 16 px.

## Icons

The `iconfont` icon font, classes `icon-<name>` (`[class^=icon-]:before{font-family:iconfont}`).
The SVG version of the font (`assets/ce9ce7ffb54f2159c2cb.svg`) contains the **full map**:
**247 named glyphs** with codepoints (`U+E9xx`) and vector outlines. The authoritative
`name → codepoint` list is in [`_design_icons.txt`](_design_icons.txt); the outlines themselves are rendered in the
gallery (`design-gallery.html`). Example names:

- navigation: `icon-close`, `icon-add`, `icon-search`, `icon-settings`, `icon-edit`, `icon-delete`,
 `icon-trash`, `icon-copy`, `icon-checkmark`, `icon-dots-menu-animated`;
- arrows/chevrons: `icon-arrow-big-{up,down,left,next}`, `icon-chevron-{big,small}-{up,down,left,right}`,
 `icon-arrow-controls`, `icon-arrow-upandown`;
- battery: `icon-battery-{empty,almostempty,mid,almostfull,full,charging,receiver}`;
- Bluetooth: `icon-bluetooth`, `icon-bluetoothsignal{low,med,full}`;
- backlight: `icon-backlighting-{breathing,charge,contrast,random,reaction,wave}`;
- states: `icon-warning-filled`, `icon-checkboxempty`, `icon-drag-and-drop`, `icon-dot-{top,bottom}`.

In `app.min.css` there is no "class → glyph `\e…`" map, but it is present in the SVG font itself (the
`glyph-name` + `unicode` attributes), from which the name, code and outline were reconstructed in full.

> Visual galleries (self-contained HTML in the project root, open in a browser with no
> dependencies, real assets embedded):
> - [`design-gallery.html`](../design-gallery.html) — the palette in both themes, BrownPro samples,
> a grid of all 247 icons with search;
> - [`webp-gallery.html`](../webp-gallery.html) — all 263 webp illustrations with a filter by
> name/shape and sorting (names are hashes, see below).

## Raster, vector, animations (the `assets/` folder)

| Type | Count | What it is |
|---|---|---|
| `.svg` | 189 | vector icons/illustrations |
| `.webp` | 263 | raster illustrations, feature previews, onboarding |
| `.webm` | 73 | video animations (onboarding/feature demos) |
| `.gif` | 2 | animations |
| `.wav` | 1 | sound |
| fonts | 24 | woff2/woff/ttf/otf/eot/svg (brand + icon + emoji fallback) |

**Important:** the file names are webpack content-hashes (`<hex>.webp`), the original/semantic
names were lost during the build, and references to them are assembled in JS via the module map. So the files
themselves are fully accessible and open, but "what is what" cannot be reliably mapped from the artifacts — only
by viewing. This is the same limit as with the `[?]` field names in the protocol.

## What is not in the asar

- Photos/renders of specific devices — the application pulls them over the network from the depot at runtime.
- Semantic names for the hashed `assets/*.webp/.webm/.svg` (except iconfont) — lost during the
 build (webpack content-hash); the files themselves are accessible, but "what is what" — only by viewing.

(The iconfont glyph map was previously thought to be lost — in fact it is present in the SVG font and has been reconstructed.)
