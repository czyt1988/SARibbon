# JSON Theme Configuration Guide

- ✅ **Template + Palette architecture**: `.qss` templates contain `{{token}}` placeholders, `.json` palettes supply the actual colors
- ✅ **One template → many variants**: change colors without copying QSS — just provide a different palette JSON
- ✅ **Three color layers**: `keyColors` (primary tokens), `derived` (computed from rules), `fixed` (absolute values)
- ✅ **Gradient support**: `qlineargradient(...)` values in palettes produce gradient backgrounds in QSS
- ✅ **Dark mode reversal**: `isDark` flag auto-reverses derivation rules for correct contrast
- ✅ **Programmatic overrides**: C++ setters (`setAccentColor`, etc.) recalculate derived colors dynamically

For the theme switching API and built-in theme overview, see [SARibbon Theme Switching](./SARibbon-theme.md). For full QSS customization beyond palettes, see [Customize Your Theme](./design-your-theme.md).

## 1. Introduction

SARibbon uses a **template + palette** architecture to generate theme QSS. The core idea:

- **Templates** (`.qss` files) define the visual structure — which selectors exist, what properties they set — but use `{{token}}` placeholders instead of hardcoded colors
- **Palettes** (`.json` files) define the color values that fill those placeholders

This separation means **one template can produce many visually different themes** simply by swapping the palette. For example, `office2016.qss` + `office2016-blue.json` produces the blue Office 2016 theme, while the same template + `office2016-green.json` produces the green variant — no QSS duplication needed.

```mermaid
flowchart LR
    T["Template (.qss)<br>{{accent}}, {{content-bg}}, ..."] --> R["replaceQssTokens()"]
    P1["Palette: blue.json"] --> R
    P2["Palette: green.json"] --> R
    R --> Q1["QSS: blue theme"]
    R --> Q2["QSS: green theme"]
```

This guide covers the complete JSON palette schema, all value formats (including gradients), color layer semantics, dark mode behavior, and practical workflows for creating custom palettes.

## 2. JSON Palette Schema Reference

### 2.1 Top-level Fields

A palette JSON file has the following structure:

```json
{
  "name": "My Theme",
  "version": "1.0",
  "isDark": false,
  "keyColors": { ... },
  "derived": { ... },
  "fixed": { ... },
  "comments": { ... }
}
```

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| `name` | string | No | `""` | Human-readable label, not used by the engine |
| `version` | string | No | — | Schema version for tracking |
| `isDark` | bool | No | `false` | Dark mode flag: reverses derivation rules when `true` |
| `keyColors` | object | **Yes** | — | Primary design tokens (name → hex color string or `qlineargradient(...)`) |
| `derived` | object | No | — | Colors computed from keyColors via lighten/darken rules |
| `fixed` | object | No | — | Absolute colors not derived from key colors |
| `comments` | object | No | — | Human documentation only (not parsed by the engine) |

!!! note
    The `comments` field is present in some built-in palettes (e.g., `modern-light.json`) but absent in others (`win7-aero.json`, `office2013-white.json`). It maps token names to UI descriptions and is purely informational.

### 2.2 Color Value Formats

#### Hex Color (standard)

```json
"accent": "#225497"
```

Six-digit hex with `#` prefix is the most common format. The engine uses `QColor(string)` for parsing, so all formats Qt supports are valid: `#RRGGBB`, `#RGB` (shorthand), `#AARRGGBB` (with alpha). The `#` prefix is optional — `QColor` handles both.

#### Named Colors

```json
"text-color": "transparent"
```

Qt named colors (`transparent`, `white`, `black`, `red`, etc.) are valid as long as `QColor(string)` can parse them. Use these sparingly — hex values are preferred for precision. Alpha survives token expansion: `#AARRGGBB` and `transparent` reach the generated QSS with their alpha (`#00RRGGBB`), which is how e.g. `tonal-light.json` opts its hover frame out with `"hover-border": "transparent"`.

#### qlineargradient (Win7-style gradients)

```json
"app-btn-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 #467FBD, stop:0.5 #2A5FAC, stop:0.51 #1A4088, stop:1 #419ACF)"
```

**Gradient format reference:**

```
qlineargradient(spread:<method>, x1:<float>, y1:<float>, x2:<float>, y2:<float>, stop:<float> <color> [, stop:<float> <color> ...])
```

| Parameter | Values | Description |
|-----------|--------|-------------|
| `spread` | `pad`, `repeat`, `reflect` | How gradient extends beyond bounds |
| `x1, y1` | float (usually 0-1) | Start point (relative coordinates) |
| `x2, y2` | float (usually 0-1) | End point (relative coordinates) |
| `stop` | `<position> <color>` | Color stop. Position 0 = start, 1 = end. Color in hex. |

**Common gradient patterns illustrated with Win7 examples:**

*Vertical gradient (top to bottom):*

```
x1:0, y1:0, x2:0, y2:1   →   top → bottom
```

Used in: `app-btn-bg`, `app-btn-hover-bg`, `app-btn-pressed-bg`, `gallery-selected-bg`

*Win7 Application Button gradient breakdown (as a tutorial example):*

```json
"app-btn-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1,
    stop:0    #467FBD,
    stop:0.5  #2A5FAC,
    stop:0.51 #1A4088,
    stop:1    #419ACF)"
```

Explanation of each stop:

- `stop:0`: Top of button = lighter blue `#467FBD`
- `stop:0.5`: 50% down = medium blue `#2A5FAC`
- `stop:0.51`: 51% down = darker blue `#1A4088` (creates a sharp color break for 3D effect)
- `stop:1`: Bottom = bright cyan blue `#419ACF`

*How to create your own gradient variant:*

```json
"app-btn-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1,
    stop:0    #BF4646,
    stop:0.5  #AC2A2A,
    stop:0.51 #881A1A,
    stop:1    #CF4141)"
```

This replaces the blue gradient with a red one while keeping the same stop structure.

!!! note "Hard color breaks"
    The `stop:0.5` and `stop:0.51` technique (stops 1% apart) creates a visible horizontal line in the gradient, simulating the Windows 7 "split button" 3D effect.

**How gradients are handled internally:**

When `loadFromJson()` encounters a value in `fixed` that `QColor()` cannot parse (e.g., `qlineargradient(...)`), it stores the value as a raw string in the internal `m_rawStrings` map. The `rawValue()` method returns it directly, and `replaceQssTokens()` writes it verbatim into the QSS output — no color conversion is applied.

!!! note "Opacity modifier"
    `replaceQssTokens()` supports an `{{token|opacity(value)}}` syntax that converts a hex color to `#AARRGGBB` format with the specified alpha channel. For example, `{{accent|opacity(0.5)}}` produces `#80225497` (50% transparent accent). `modern.qss` uses it for hover/pressed/checked overlays (e.g. `{{title-text|opacity(0.08)}}`), so those states adapt to both light and dark headers automatically.

### 2.3 Dark Theme: `isDark` Field

| `isDark` | `"fn": "lighten"` | `"fn": "darken"` |
|----------|-------------------|------------------|
| `false` (default) | `QColor::lighter(100 + amount)` | `QColor::darker(100 + amount)` |
| `true` | `QColor::darker(100 + amount)` | `QColor::lighter(100 + amount)` |

This reversal ensures contrast correctness: in a dark theme, you want hover states to be *lighter* than the background, not darker.

**Example:**

```json
{
  "isDark": true,
  "keyColors": {
    "content-bg": "#2d2d2d"
  },
  "derived": {
    "content-hover-bg": { "fn": "darken", "base": "content-bg", "amount": 15 }
  }
}
```

With `isDark: true`, `"fn": "darken"` is reversed to `lighter(115)`, so `content-hover-bg` becomes `#3a3a3a` — lighter than `#2d2d2d`, which is the correct behavior for a dark theme hover state.

## 3. The Three Color Layers: keyColors / derived / fixed

### 3.1 keyColors (Primary Design Tokens)

The most impactful colors. Changing these propagates to derived colors automatically.

**Convention across all built-in themes:**

| Token | Role | Changed for color variants? |
|-------|------|---------------------------|
| `accent` | Title/tab row background (theme identity color) | **Yes** — defines the theme's identity |
| `title-text` | Text and glyph color on the title/tab row | **Yes** — light text on dark headers |
| `brand` | Selected tab, underline, checked buttons, focus accent | **Yes** — Modern/Engineering family accent |
| `brand-text` | Text on top of the brand accent | Optional |
| `content-bg` | Category/Panel/ToolButton/Menu/Gallery background | **Yes** — the "canvas" color |
| `text-color` | All primary text (buttons, menus, gallery) | **Yes** — must contrast with `content-bg` |
| `subtitle` | Panel titles, secondary text | Optional |
| `input-bg` | Panel QLineEdit/QComboBox background | Optional |
| `*` | (token set varies per template) | Depends on template |
| `tab-accent` | Selected tab text + underline (Modern and Tonal families) | Fixed value, not inherited by color variants |
| `tab-bg` | Selected tab fill (Engineering, Classic and Office 2013 templates) | **Yes** — usually equals `content-bg` so the tab joins the panel |
| `tab-text` | Selected tab text (Engineering, Classic and Office 2013 templates) | **Yes** — must contrast with `tab-bg` |
| `radius` | Corner-radius token (Engineering family; High Contrast sets it to 0px) | Optional |
| `border-width` | Border-width token (Engineering family) | Optional |
| `arrow-down` | Combo-box arrow asset path (Engineering family) | Dark themes use the white arrow |

!!! note "Template-Specific Tokens"
    Some tokens exist only in specific templates to address visual differentiation needs. For example, `modern.qss` uses `tab-accent` (fixed) for the selected tab text and the C++ underline; hover uses a 10% `title-text` wash with `title-text` for the caption and `tab-accent` for the underline, so a brand-colored header (Modern Blue) never gets a same-color hover caption. `tab-accent-hover` is kept for custom templates but is no longer used by the built-in modern template. The engineering template `engineering.qss` (shared with High Contrast) uses `tab-bg` / `tab-text` for the selected tab fill and text, plus `radius` / `border-width` / `arrow-down` for square corners, border weight and the combo arrow asset. The `tonal.qss` template uses `tab-accent` for the pill indicator, plus filled surfaces (`input-bg`) rather than outlined inputs. Classic templates (e.g., office2016, win7, classic) use generic tokens like `accent`, `white` or `orb-radius` directly.

**Built-in palette comparison (shows how variants differ):**

| Token | modern-light | modern-blue | modern-green | modern-dark | modern-midnight |
|-------|--------------|-------------|--------------|-------------|-----------------|
| `accent` | `#f7f8fa` | `#0f6cbd` | `#eef4ea` | `#1b1b1b` | `#192430` |
| `content-bg` | `#ffffff` | `#ffffff` | `#ffffff` | `#252526` | `#29374a` |
| `text-color` | `#1f1f1f` | `#1f1f1f` | `#242424` | `#f2f2f2` | `#dadada` |
| `tab-accent` | `#0f6cbd` | `#ffffff` | `#2f7a33` | `#4cc2ff` | `#2a8db5` |

This table demonstrates: same template (`modern.qss`), five different palettes → five visually distinct themes. This is the core concept of the palette system.

!!! note "Two palette design patterns"
    Built-in themes use two approaches for hover/pressed colors:

    1. **Derived rules** (e.g., `modern-light.json`): `accent-hover` is derived from `accent` via `"fn": "darken", "base": "accent", "amount": 4`. This propagates automatically when key colors change.
    2. **Direct keyColors** (e.g., `office2016-dark.json`): `accent-hover` and `content-hover-bg` are listed directly in `keyColors` as fixed hex values. This gives precise control but requires manual updates when key colors change.

    Both patterns are valid. Derived rules are recommended for maintainability; direct keyColors are useful when the exact computed value doesn't match your design intent.

    Additionally, template-specific tokens (e.g., `tab-accent`) may use a **combined derived+fixed pattern**: `tab-accent` is defined in fixed as a theme-variant-specific highlight color (Modern Light: `#0f6cbd`, Modern Green: `#2f7a33`, Modern Dark: `#4cc2ff`), while `tab-accent-hover` is derived from `brand` for custom templates; the built-in `modern.qss` now uses `title-text` / `tab-accent` instead so a hover caption can never match a brand-colored header.

### 3.2 derived (Computed Colors)

Each derived entry has the fields of its rule:

```json
"token-name": {
    "fn": "lighten" | "darken" | "blend",
    "base": "<keyColor token name>",
    "with": "<color token name>",   // blend only
    "amount": <integer>
}
```

**`amount` semantics:**

- `lighten` / `darken`: source color intensity = 100 (unchanged)
  - `lighten(15)` → `lighter(100 + 15 = 115)` → 15% lighter
  - `darken(10)` → `darker(100 + 10 = 110)` → 10% darker
- `blend`: `amount` is the percentage of `with` mixed into `base`
  (`result = base*(1-t) + with*t`), so `blend` is **not** direction-reversed by
  `isDark`. Use it when a state color should follow the theme accent rather than
  another shade of the surface.

**Hover tokens used by the built-in templates:**

| Token | Role |
|-------|------|
| `content-hover-bg` | Hover fill of tool buttons, menu rows, gallery cells, scroll buttons |
| `content-pressed-bg` | Pressed / checked fill |
| `hover-border` | 1px hover frame (transparent = no frame, e.g. Tonal Light) |

The Modern, Engineering, High Contrast and Tonal palettes derive the hover fill
and frame from the accent, e.g.
`"content-hover-bg": { "fn": "blend", "base": "content-bg", "with": "brand", "amount": 20 }`.
Blending instead of lightening/darkening is what keeps a dark theme's hover
visible: on a near-black `content-bg`, `darken` (reversed to `lighter(108)`)
produced a 1% step nobody could see, while a 20% accent blend lifts the surface
by ~20 RGB levels and tints it with the theme accent (the "glow" rim).

!!! tip "Choosing a hover for a custom palette"
    `content-hover-bg` / `hover-border` blend amounts in the built-in palettes
    are 10-24% for light surfaces and 18-62% for dark surfaces; High Contrast
    uses 30%/100%. Keep `content-pressed-bg` one step stronger than
    `content-hover-bg` so pressed stays distinguishable.

**Recalculation on setter calls:**

When `setAccentColor()`, `setContentBgColor()`, or `setTextColor()` is called, all derived colors are automatically recalculated from the stored rules and current key colors. This means you can use the C++ setters instead of editing JSON:

```cpp
palette.loadFromFile(":/SARibbonTheme/resource/palettes/modern-blue.json");
palette.setAccentColor(QColor("#d93025"));  // Any derived from "accent" auto-updates
```

!!! note "Three hardcoded setter token names"
    `setAccentColor()` writes to `"accent"`, `setContentBgColor()` writes to `"content-bg"`, and `setTextColor()` writes to `"text-color"`. Each of these triggers `recalculateDerived()`. For other token updates, modify `keyColors` directly in the JSON or access the internal map.

### 3.3 fixed (Absolute Colors)

For colors that should NOT change when key colors change. Examples:

- `"white": "#ffffff"` — pure white is always pure white
- `"black": "#000000"` — pure black is always pure black
- `"close-bg": "#e81123"` — close button red (branded, not derived)
- `"qlineargradient(...)"` — gradients (only meaningful as fixed values)

!!! important
    `qlineargradient(...)` values can **only** appear in `fixed`. They are not valid `QColor` strings, so `loadFromJson()` detects them and stores them in the internal `m_rawStrings` map rather than `m_fixedColors`. The `rawValue()` method checks `m_rawStrings` first, ensuring gradients are returned verbatim instead of being converted to a hex color.

### 3.4 Color Lookup Priority

When `color("tokenName")` or `rawValue("tokenName")` is called:

**`color()` lookup order:**

| Priority | Layer | Description |
|----------|-------|-------------|
| 1 (highest) | `derived` | Computed colors from rules. Override keyColors/fixed with the same name. |
| 2 | `keyColors` | Primary design tokens |
| 3 (lowest) | `fixed` | Absolute values |

**`rawValue()` lookup order:**

| Priority | Layer | Description |
|----------|-------|-------------|
| 1 (highest) | `m_rawStrings` | Non-color strings (gradients, etc.) — checked before all color layers |
| 2 | `derived` | Computed colors → returned as hex name (e.g., `#225497`) |
| 3 | `keyColors` | Primary design tokens → returned as hex name |
| 4 (lowest) | `fixed` | Absolute values → returned as hex name |

!!! note "rawValue() vs variables() difference"
    `rawValue()` checks `m_rawStrings` first (gradients win over colors). `variables()` inserts `m_rawStrings` last (colors win over gradients). This is intentional — gradients aren't colors and shouldn't appear under "color" lookups, but when producing the final QSS output, gradients need to take priority over any color with the same token name.

## 4. Win7 Gradient Configuration (Deep Dive)

This section walks through the Win7 palette's gradient usage as a tutorial for creating gradient-based themes.

### 4.1 Why Win7 uses gradients

Windows 7's native ribbon uses gradient backgrounds for the application button and gallery selection to create a 3D "glass" effect. This cannot be expressed as a single flat color, so `qlineargradient` is used.

### 4.2 All four gradient tokens in Win7

| Token | UI element | Gradient description |
|-------|-----------|---------------------|
| `app-btn-bg` | Application button (default) | Smooth bright blue to cyan vertical gradient |
| `app-btn-hover-bg` | Application button (hover) | Lighter variant with brighter endpoints |
| `app-btn-pressed-bg` | Application button (pressed) | Darker, more subdued variant |
| `gallery-selected-bg` | Gallery selected item | Golden-yellow gradient for selection highlight |

These are the **only 4 tokens** in the entire palette system that use `qlineargradient`. All other tokens use flat hex colors.

### 4.3 How gradients appear in QSS

In `win7.qss`, these tokens are used just like color tokens:

```css
SARibbonApplicationButton {
    background-color: {{app-btn-bg}};  /* Resolves to qlineargradient(...) */
}
SARibbonApplicationButton:hover {
    background-color: {{app-btn-hover-bg}};
}
```

Qt's QSS engine handles `qlineargradient(...)` natively as a `background-color` value — the gradient is rendered directly by Qt's style system.

### 4.4 Creating a custom Win7 color variant with gradients

Complete example: change Win7's blue gradients to green:

```json
{
  "name": "Windows 7 Green",
  "version": "1.0",
  "isDark": false,
  "keyColors": {
    "accent":     "#e3e8e4",
    "content-bg": "#ffffff",
    "text-color": "#444444",
    "subtitle":   "#666666"
  },
  "derived": {},
  "fixed": {
    "white": "#ffffff",
    "black": "#000000",
    "hover-bg": "#e4fde3",
    "hover-border": "#70d760",
    "tab-hover-border": "#3dc050",
    "border-color": "#c2c4c0",
    "separator": "#c0c2be",
    "focus-border": "#50e050",
    "focus-bg": "#64f36a",
    "tab-selected-border": "#bac9c0",
    "selection-bg": "#9bf7a0",
    "menu-bg": "#fcfcfc",
    "menu-border": "#84a692",
    "menu-btn-hover": "#80ff8a",
    "scroll-border": "#c5d2c8",
    "sys-button-hover": "#f5f6f5",
    "sys-button-pressed": "#cacbca",
    "close-bg": "#e81123",
    "close-bg-pressed": "#f1707a",
    "app-btn-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 #46BF76, stop:0.5 #2AAC52, stop:0.51 #1A8832, stop:1 #41CF80)",
    "app-btn-hover-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 #7BEB8A, stop:0.5 #47CD66, stop:0.51 #11CF3E, stop:1 #80FF8A)",
    "app-btn-pressed-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 #46BB72, stop:0.5 #2FAE50, stop:0.51 #1C8A36, stop:1 #35C976)",
    "gallery-selected-bg": "qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 #FDEEB3, stop:0.1282 #FDE38A, stop:0.8333 #FCE58C, stop:1 #FDFDEB)"
  }
}
```

Usage:

```cpp
SA::SARibbonThemePalette palette;
palette.loadFromFile(":/my-palettes/win7-green.json");
SA::applyRibbonTheme(this, ribbonBar(), SARibbonTheme::RibbonThemeWindows7Aero, palette);
```

### 4.5 Gradient design tips

1. **Keep the stop structure identical** when changing colors — the `stop:x` positions define the gradient shape; only change the `#colors`
2. **Match contrast across stops** — if the original gradient goes `#light → #medium → #dark`, keep the same luminance progression in your variant
3. **Use the `0.5`/`0.51` trick for 3D breaks** — a 1% gap creates a visible line that simulates the Windows 7 "split button" look
4. **Test with `SA::getBuiltInRibbonThemeQss()`** — print the generated QSS to verify gradient syntax before loading

## 5. Practical Cookbook

### 5.1 Create a custom accent variant of a Modern theme

```bash
# Copy a palette from the Modern family as a starting point
cp modern-blue.json modern-red.json
# Edit the identity colors:
#   "accent": "#0f6cbd" -> "#8b1e1e"        (header background)
#   "brand": "#0f6cbd" -> "#8b1e1e"         (selected tab / checked accents)
#   "tab-accent": "#ffffff" -> "#ffd7d7"    (underline color, fixed layer)
#   "input-focus": "#0f6cbd" -> "#8b1e1e"
#   "selection-bg": "#cfe4fa" -> "#f3d6d6"
```

### 5.2 Create a dark variant of a light theme

```json
{
  "isDark": true,
  "keyColors": {
    "accent": "#1a1a1a",
    "content-bg": "#2d2d2d",
    "text-color": "#e0e0e0",
    "subtitle": "#999999"
  }
  // derived rules auto-reverse when isDark is true
  // ... add more tokens as needed
}
```

### 5.3 Debug a palette: verify all tokens are resolved

```cpp
SA::SARibbonThemePalette palette;
palette.loadFromFile(":/my-palettes/custom.json");

// Load the template and resolve tokens
QFile templateFile(":/SARibbonTheme/resource/templates/office2016.qss");
templateFile.open(QIODevice::ReadOnly | QIODevice::Text);
QString result = SA::replaceQssTokens(
    QString::fromUtf8(templateFile.readAll()), palette);

if (result.contains("{{")) {
    qWarning() << "UNREPLACED TOKENS in generated QSS!";
    qDebug() << result;
}
```

Unreplaced tokens indicate missing entries in your palette. `replaceQssTokens()` also logs a `qWarning` for each unreplaced token at runtime.

### 5.4 Use programmatic setters for dynamic adjustments

```cpp
palette.loadFromFile(":/SARibbonTheme/resource/palettes/modern-blue.json");
palette.setAccentColor(userSelectedColor);          // Propagates to derived colors
SA::applyRibbonTheme(this, ribbonBar(), SARibbonTheme::RibbonThemeModernBlue, palette);
```

The three setters (`setAccentColor`, `setContentBgColor`, `setTextColor`) each trigger `recalculateDerived()`, so any derived color that references the changed base token will update automatically.

## 6. Complete Win7 Token → UI Mapping Table

Map every token used by `win7.qss` in `win7-aero.json` to the QSS selector(s) it influences:

**keyColors:**

| Token | Value | QSS selector(s) | Controls |
|-------|-------|-----------------|----------|
| `accent` | `#e3e6e8` | `SARibbonBar`, `SARibbonApplicationWidget` | Ribbon bar background, application menu background |
| `content-bg` | `#ffffff` | `SARibbonCategory` | Category background |
| `text-color` | `#444444` | `SARibbonToolButton`, `SARibbonButtonRow > QToolButton`, `SARibbonMenu`, etc. | All body text |
| `subtitle` | `#666666` | `SARibbonPanelLabel` | Panel title labels |

**fixed (flat colors):**

| Token | Value | QSS selector(s) | Controls |
|-------|-------|-----------------|----------|
| `white` | `#ffffff` | `SARibbonTabBar::tab:selected` (background), `SARibbonGalleryViewport`, `SARibbonToolButton` | White backgrounds |
| `black` | `#000000` | `SARibbonTabBar::tab:selected` (color), `SARibbonToolButton:hover` (color) | Black text on selected/hover |
| `hover-bg` | `#fdeeb3` | Most `:hover` pseudo-states for buttons, tool buttons, button groups | Hover background (golden-yellow) |
| `hover-border` | `#ffd700` | `SARibbonButtonRow > QToolButton:pressed/checked` border | Hover/pressed border |
| `tab-hover-border` | `#ecbc3d` | `SARibbonTabBar::tab:hover:!selected` border | Tab hover border |
| `border-color` | `#c0c2c4` | `SARibbonPanel > SARibbonButtonRow`, `SARibbonPanel > QLineEdit`, `SARibbonPanel > QComboBox` | Border color for panels and inputs |
| `separator` | `#bec0c2` | `SARibbonSeparatorWidget` | Separator line color |
| `focus-border` | `#fcbf21` | `SARibbonToolButton:focus` | Focus ring border |
| `focus-bg` | `#fcd364` | `SARibbonToolButton:focus` (background) | Focus background |
| `tab-selected-border` | `#bac9db` | `SARibbonTabBar::tab:selected` | Selected tab border |
| `selection-bg` | `#9bbbf7` | `SARibbonPanel > QLineEdit`, `SARibbonPanel > QComboBox:editable` | Text selection highlight |
| `menu-bg` | `#fcfcfc` | `SARibbonMenu` | Menu background |
| `menu-border` | `#8492a6` | `SARibbonMenu` | Menu border |
| `menu-btn-hover` | `#ffe580` | `SARibbonButtonRow > QToolButton[popupMode="1"]::menu-button:hover` | Menu button popup hover |
| `scroll-border` | `#c5d2e0` | `SARibbonCategoryScrollButton` | Category scroll button border |
| `sys-button-hover` | `#f5f6f6` | `#SAMinimizeWindowButton:hover`, `#SAMaximizeWindowButton:hover`, `SARibbonCategoryScrollButton:hover` | System button hover |
| `sys-button-pressed` | `#cacacb` | `#SAMinimizeWindowButton:pressed` | System button pressed |
| `close-bg` | `#e81123` | `#SACloseWindowButton:hover` | Close button hover (red) |
| `close-bg-pressed` | `#f1707a` | `#SACloseWindowButton:pressed` | Close button pressed (light red) |
| `titlebar-icon` | `#000000` | `qproperty-glyphColor` (window buttons) | Window glyph color on the Aero chrome |

**fixed (gradients / raw strings):**

| Token | Value type | QSS selector | Controls |
|-------|-----------|--------------|----------|
| `app-btn-bg` | `qlineargradient(...)` | `SARibbonApplicationButton` | Application button background (blue gradient) |
| `app-btn-hover-bg` | `qlineargradient(...)` | `SARibbonApplicationButton:hover` | Application button hover (brighter gradient) |
| `app-btn-pressed-bg` | `qlineargradient(...)` | `SARibbonApplicationButton:pressed` | Application button pressed (darker gradient) |
| `gallery-selected-bg` | `qlineargradient(...)` | `SARibbonGalleryGroup::item:selected` | Gallery selected item highlight (gold gradient) |

## 7. Appendix: All Built-in Palette Files

| Resource Path | Theme | `isDark` |
|---|---|---|
| `:/SARibbonTheme/resource/palettes/modern-light.json` | Modern Light | `false` |
| `:/SARibbonTheme/resource/palettes/modern-blue.json` | Modern Blue | `false` |
| `:/SARibbonTheme/resource/palettes/modern-green.json` | Modern Green | `false` |
| `:/SARibbonTheme/resource/palettes/modern-dark.json` | Modern Dark | `true` |
| `:/SARibbonTheme/resource/palettes/modern-midnight.json` | Modern Midnight | `true` |
| `:/SARibbonTheme/resource/palettes/engineering-light.json` | Engineering Light | `false` |
| `:/SARibbonTheme/resource/palettes/engineering-dark.json` | Engineering Dark | `true` |
| `:/SARibbonTheme/resource/palettes/engineering-silver.json` | Engineering Silver | `false` |
| `:/SARibbonTheme/resource/palettes/engineering-amber.json` | Engineering Amber | `true` |
| `:/SARibbonTheme/resource/palettes/engineering-blueprint.json` | Engineering Blueprint | `true` |
| `:/SARibbonTheme/resource/palettes/engineering-drafting.json` | Engineering Drafting | `false` |
| `:/SARibbonTheme/resource/palettes/high-contrast-yellow.json` | High Contrast Yellow | `true` |
| `:/SARibbonTheme/resource/palettes/high-contrast-cyan.json` | High Contrast Cyan | `true` |
| `:/SARibbonTheme/resource/palettes/high-contrast-white.json` | High Contrast White | `false` |
| `:/SARibbonTheme/resource/palettes/win7-aero.json` | Windows 7 Aero | `false` |
| `:/SARibbonTheme/resource/palettes/office2013-white.json` | Office 2013 White | `false` |
| `:/SARibbonTheme/resource/palettes/office2016-blue.json` | Office 2016 Blue | `false` |
| `:/SARibbonTheme/resource/palettes/office2016-green.json` | Office 2016 Green | `false` |
| `:/SARibbonTheme/resource/palettes/office2016-dark.json` | Office 2016 Dark | `true` |
| `:/SARibbonTheme/resource/palettes/classic-blue.json` | Classic Blue | `false` |
| `:/SARibbonTheme/resource/palettes/classic-silver.json` | Classic Silver | `false` |
| `:/SARibbonTheme/resource/palettes/tonal-light.json` | Tonal Light | `false` |
| `:/SARibbonTheme/resource/palettes/tonal-dark.json` | Tonal Dark | `true` |

Source files on disk are in `src/core/resource/palettes/`.

## 8. Appendix: All Built-in Template Files

| Resource Path | Themes that use it |
|---|---|
| `:/SARibbonTheme/resource/templates/modern.qss` | Modern Light, Modern Blue, Modern Green, Modern Dark, Modern Midnight |
| `:/SARibbonTheme/resource/templates/engineering.qss` | Engineering Light, Engineering Dark, Engineering Silver, Engineering Amber, Engineering Blueprint, Engineering Drafting, High Contrast Yellow, High Contrast Cyan, High Contrast White |
| `:/SARibbonTheme/resource/templates/win7.qss` | Windows 7 Aero |
| `:/SARibbonTheme/resource/templates/office2013.qss` | Office 2013 White |
| `:/SARibbonTheme/resource/templates/office2016.qss` | Office 2016 Blue, Office 2016 Green, Office 2016 Dark |
| `:/SARibbonTheme/resource/templates/classic.qss` | Classic Blue, Classic Silver |
| `:/SARibbonTheme/resource/templates/tonal.qss` | Tonal Light, Tonal Dark |

Additionally, `:/SARibbonTheme/resource/theme-base.qss` is always prepended to every template output. It contains shared selectors (transparent backgrounds, none borders, generic sizes) that don't have token placeholders.

Source files on disk are in `src/widgets/resource/templates/`.