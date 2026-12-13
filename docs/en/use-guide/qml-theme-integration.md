# QML Host Theme Integration: Keeping the Whole Application in Step with the Ribbon

This page defines the theme boundary of the 3.0 QML front end: where the ribbon's own colors come from, how the host window (everything outside the ribbon) follows them, how a `QQuickWidget` mixed host divides the work, and why 3.0 deliberately has **no** 2.x-style "application theme switch".

**At a glance**

- ✅ The `RibbonTheme` singleton exposes every palette token of the current theme; host controls bind to it and stay in step
- ✅ Built-in themes (8 families, 30 palettes) can be switched, single key colors overridden, or a whole custom palette installed
- ✅ The QML theme never writes the `qApp` palette or stylesheet, so it cannot fight the host's own theming
- ❌ There is no `enabled` switch and no one-call "paint the whole application from the ribbon theme" — see section 1

## 1. Why 3.0 Has No "Application Theme Switch"

2.x ships `SA::setEnableApplicationTheme(false)`: when off, the ribbon theme stops replacing the application palette and stylesheet. It treats a **QWidget-world problem** — QSS cascades into docks, MDI windows and dialogs, so a switch is needed to cut the cascade.

Nothing like that exists in QML:

| The 2.x premise | The 3.0 QML reality |
|---|---|
| The theme cascades through `qApp->setStyleSheet()` | QSS does not enter Qt Quick; QML controls only use colors they declare |
| With linkage off, controls still fall back to the platform/application palette | QML has no fallback palette: "off" means no color at all, and the semantics collapse |
| A switch for "affect / don't affect other windows" | `RibbonTheme` never touches `qApp`, so there is no effect to switch off |

3.0 therefore makes the capability explicit: the ribbon exposes **a readable set of palette tokens**, and the host decides who consumes them. **What is needed is the corresponding capability, not a corresponding switch.**

## 2. Where the Ribbon's Colors Come From

`RibbonTheme` is a QML singleton registered by the `SARibbon` module; behind it is the core `SA::SARibbonThemeData` descriptor table (the same table and the same palette JSON files the widgets front end uses).

```qml
import SARibbon 3.0

Rectangle {
    // Host controls read the tokens directly: bindings refresh on every theme change
    color: RibbonTheme.contentBg
    border.color: RibbonTheme.borderColor

    Text {
        color: RibbonTheme.textColor
        text: qsTr("Content outside the ribbon")
    }
}
```

Common tokens: `contentBg` / `contentHoverBg` / `contentPressedBg` / `textColor` / `subtitle` / `borderColor` / `hoverBorder` / `accent` / `accentHover` / `accentPressed` / `separator` / `tabBg` / `tabText` / `tabAccent` / `selectionBg` / `menuBorder` / `inputBorder` / `inputFocus` / `sysButtonHover` / `sysButtonPressed`, plus `dark` (whether the current theme is dark) and `tabIndicator` (tab indicator shape). Any key color not exposed as a property is available through `RibbonTheme.tokenColor("key-name")`.

Switching a built-in theme:

```qml
ComboBox {
    model: [qsTr("Modern Light"), qsTr("Modern Blue"), qsTr("Modern Dark")]
    property var themeValues: [
        Ribbon.RibbonThemeModernLight,
        Ribbon.RibbonThemeModernBlue,
        Ribbon.RibbonThemeModernDark
    ]
    onActivated: (index) => { RibbonTheme.currentTheme = themeValues[index]; }
}
```

A `currentTheme` change reloads the matching palette and emits `paletteChanged`, so every binding refreshes once.

## 3. Injecting the Host Palette: Three Strategies

### 3.1 Single Source (Recommended)

Treat `RibbonTheme` as the application's only palette source: every self-drawn host control binds to the tokens instead of keeping its own theme.

```qml
Rectangle { color: RibbonTheme.contentBg }
Rectangle { color: RibbonTheme.tabBg }
Text { color: RibbonTheme.textColor }
```

Benefit: the whole application switches at once, with no intermediate state where the ribbon changed but the side bar did not.

### 3.2 Injecting the Brand Color into the Ribbon

If the host owns the brand color and the ribbon should follow it rather than the other way around:

```qml
Component.onCompleted: {
    RibbonTheme.setAccentColor("#0f6cbd");   // a key color only; core recalculates the derived ones
}
```

For a whole custom palette, use the declarative entry point:

```qml
RibbonTheme.customPaletteSource: "qrc:/themes/my-brand.json"
```

or install it at runtime: `RibbonTheme.loadPaletteFromFile(path)` / `loadPaletteFromJson(text)`.

Note that `Ribbon.RibbonThemeUserDefine` deliberately has no built-in palette JSON, so selecting it keeps whatever palette is already loaded. **Use `hasCustomPalette` to tell whether the current colors are really the user's or leftovers of the previous built-in theme** — `RibbonThemeUserDefine` with `hasCustomPalette === false` means nothing has been installed yet.

### 3.3 Following the System Color Scheme

```qml
// whether the construction-time default theme follows the system (enabled by default)
RibbonTheme.followSystemDarkMode = true
// whether the system is currently dark (Qt 6.5+ notifies on change; earlier versions read once at startup)
Text { text: RibbonTheme.systemDarkMode ? "dark" : "light" }
```

`followSystemDarkMode` only decides the **construction-time default theme**; after the user switches a theme explicitly, `currentTheme` wins.

## 4. Mixed Hosts: Division of Work with `QQuickWidget`

When a QWidget application embeds a QML ribbon, each side has its own theme state, and **neither can change the other as a side effect**:

| Area | Theme decided by | Who can change it |
|---|---|---|
| QWidget part (docks, dialogs, other main-window controls) | Application palette + application QSS | `SA::applyRibbonTheme(w, bar, theme)` (explicitly scoped widgets API) |
| The ribbon and QML content inside the `QQuickWidget` | The `RibbonTheme` singleton | `RibbonTheme.currentTheme` / the palette override APIs |

The rule: **dispatch once, let each side consume.**

```cpp
void App::applyTheme(SA::SARibbonTheme theme)
{
    // QWidget side: scoped to this window and its bar
    SA::applyRibbonTheme(m_window, m_window->ribbonBar(), theme);

    // QML side: RibbonTheme is a process-wide singleton, one call changes every QML window
    m_ribbonTheme->setCurrentTheme(static_cast<int>(theme));
}
```

Two boundaries to remember:

- A QWidget stylesheet does not cross the `QQuickWidget` into the Quick scene; QML controls only use colors declared on the QML side;
- `RibbonTheme` never calls `qApp->setPalette()` / `setStyleSheet()`, so it cannot reach the QWidget part.

Also, a ribbon inside a `QQuickWidget` has **no `QQuickWindow` of its own**, so `windowAgent: RibbonWindowAgent{}` has no effect (`framelessActive` stays `false`): the title bar and system buttons remain the host QWidget window's responsibility.

## 5. Singleton vs Instances: The 3.0 Boundary

`RibbonTheme` is a Meyers singleton: **one QML theme per process**. Changing `currentTheme` affects every QML window; there is no "this window dark, that window light".

The widgets side is the opposite — per window: `SA::applyRibbonTheme(w, bar, theme)` only affects the window and bar passed in.

What follows for a mixed application:

- Several QML windows sharing one theme → use `RibbonTheme`; this is the expected case;
- A theme per window → **not supported** in QML in 3.0 (per-instance theming is scheduled after 3.0). Workaround: remember each window's theme in the application and switch the singleton when entering a window (the switch is visible, so it only suits "one window visible at a time" layouts);
- A QML window and a widgets window showing the same theme → the application must dispatch both from one place (section 4); one side's switch never drives the other.

## 6. Common Pitfalls

- **Icon tinting**: colored icons still look too bright or muddy on dark themes. `RibbonTheme.dark` only tells you the current mode; either ship dark/light icon sets or use monochrome icons tinted with `RibbonTheme.textColor`.
- **Self-drawn controls outside the ribbon**: QML controls that `RibbonTheme` does not manage (custom painters, third-party Quick controls) do not change color on their own; bind the tokens yourself.
- **Qt Quick Controls 2 does not read `QPalette`**: `RibbonTheme` has nothing to do with `QGuiApplication::palette`. To make Controls follow, set the style's own theme (for example Material's `theme`) or bind the tokens into your own style layer.
- **One rework per theme switch**: `currentTheme` reloads the palette; if you do heavy work in `onPaletteChanged` (regenerating icons, rebuilding caches), coalesce repeated triggers.
- **Migrating from 2.x**: `SA::setEnableApplicationTheme()` / `applyThemeToApplication()` do **not** exist in 3.0, and no replacement is needed — the ribbon never rewrites the application theme, so there is nothing to turn off.

## 7. Comparison with 2.x

| 2.x (QWidget line) | 3.0 QML | Note |
|---|---|---|
| `SA::applyThemeToApplication(theme)` | no counterpart | The QML theme never writes `qApp`; binding the tokens is enough |
| `SA::setEnableApplicationTheme(bool)` | no counterpart | No cascade, so no switch has a meaning |
| `SA::themePalette(theme)` / `themeApplicationStyleSheet(theme)` | the `RibbonTheme` token properties | Same values (from `SARibbonThemeData`), but only visible to QML |
| `SA::applyRibbonTheme(w, bar, theme)` | `RibbonTheme.currentTheme` | Per-window vs process-wide singleton |
| `SARibbonMainWindow::ribbonThemeChanged` | `RibbonTheme.currentThemeChanged` / `paletteChanged` | Connect and follow |
