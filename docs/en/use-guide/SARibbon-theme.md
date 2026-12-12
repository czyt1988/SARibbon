# SARibbon Theme Switching

- ✅ **30 built-in themes in 8 families**: Modern (5 plus 5 historical variants), Engineering (6), High Contrast (3), Windows 7 (2), Office 2013 (2), Office 2016 (3), Classic (2), Tonal (2) — switch with one call
- ✅ **Theme descriptor table**: family membership, display names, palette/template paths, tab indicator, dark flags, tab margins and context colors all come from `SA::SARibbonThemeData`, so a theme chooser never maintains its own list
- ✅ **Runtime dynamic switching**: change themes instantly via `setRibbonTheme()`, no restart needed
- ✅ **QSS styling**: built-in theme QSS is generated from templates + palettes, see Template + Palette Architecture below
- ✅ **Fully custom themes**: write any style with QSS, see [Design Your Own Theme](./design-your-theme.md)
- ✅ **JSON palette configuration**: customize colors via palette JSON files without editing QSS, see [JSON Theme Configuration Guide](./json-theme-config.md)

## Theme Overview

The image below is generated in one command by `MainWindowExample`: the window is created once and
only the theme is switched, so every row shares the exact same geometry and differs only by theme
(title row + tabs + panel area):

![SARibbon theme overview](../../assets/screenshot/theme-gallery.png)

Regenerate it with:

```powershell
.\scripts\capture-theme-gallery.ps1
# output: docs/assets/screenshot/theme-gallery.png
```

The script locates (or builds) `MainWindowExample` and calls its `--capture-themes` mode, which
stacks all 30 built-in themes into one PNG (grouped by `SARibbonThemeData::families()`). You can also run it directly:

```powershell
build\bin\Release\MainWindowExample.exe --capture-themes out\themes.png --capture-width 1600
```

## Theme Switching Flow

```mermaid
flowchart TD
    A[Call setRibbonTheme] --> B{Has custom QSS?}
    B -->|No| C[Apply built-in theme QSS directly]
    B -->|Yes| D[Call setRibbonTheme to apply built-in theme]
    D --> E[Call setStyleSheet to merge custom QSS]
    C --> G[UI updated]
    E --> G
```

SARibbon ships with several built-in themes.  
They are defined in the `SARibbonTheme` enum. Values 0-9 are the historical 2.x themes and must keep their values for source and binary compatibility; the families added from 3.0 are allocated in blocks of ten above them:

```cpp
enum class SARibbonTheme
{
    // Historical 2.x themes (values are part of the 2.x API contract)
    RibbonThemeWindows7 = 0,
    RibbonThemeOffice2013,
    RibbonThemeOffice2016Blue,
    RibbonThemeOffice2016Green,
    RibbonThemeOffice2016Dark,
    RibbonThemeOffice2021Blue,
    RibbonThemeOffice2021Green,
    RibbonThemeOffice2021Dark,
    RibbonThemeDark,
    RibbonThemeDark2,

    // Modern family
    RibbonThemeModernLight = 100,
    RibbonThemeModernBlue,
    RibbonThemeModernGreen,
    RibbonThemeModernDark,
    RibbonThemeModernMidnight,

    // Engineering family
    RibbonThemeEngineeringLight = 200,
    RibbonThemeEngineeringDark,
    RibbonThemeEngineeringSilver,
    RibbonThemeEngineeringAmber,
    RibbonThemeEngineeringBlueprint,
    RibbonThemeEngineeringDrafting,

    // High Contrast family
    RibbonThemeHighContrastYellow = 300,
    RibbonThemeHighContrastCyan,
    RibbonThemeHighContrastWhite,

    // Classic family
    RibbonThemeClassicBlue = 400,
    RibbonThemeClassicSilver,

    // Tonal family
    RibbonThemeTonalLight = 500,
    RibbonThemeTonalDark,

    // Windows 7 / Office 2013 additions
    RibbonThemeWindows7Aero = 600,
    RibbonThemeOffice2013White = 700,

    RibbonThemeUserDefine = 1000
};
```

`SARibbonTheme::RibbonThemeOffice2021Blue` is the **default** theme. When the operating system is in dark mode, the constructor automatically switches the default from `RibbonThemeOffice2021Blue` to `RibbonThemeDark` before the initial theme is applied. To opt out of this behavior, call `SA::setEnableSystemDarkModeAutoSwitch(false)` before any window is constructed — see [Disabling the System Dark Mode Auto-Switch](#disabling-the-system-dark-mode-auto-switch).

## Theme Families and Descriptor Table

`SARibbonThemeFamily` describes the structural design language of a theme (themes of one family share a QSS template and differ only by palette). `SA::SARibbonThemeData` is the single descriptor table: family membership, display names, palette/template paths, tab indicator, dark flags, tab margins, context category colors and baseline color.

```cpp
// A theme chooser: list every built-in theme grouped by family
for (SARibbonThemeFamily family : SA::SARibbonThemeData::families()) {
    for (SARibbonTheme theme : SA::SARibbonThemeData::themesOfFamily(family)) {
        combo->addItem(SA::SARibbonThemeData::themeDisplayName(theme), static_cast<int>(theme));
    }
    combo->insertSeparator(combo->count());
}

// Decisions QSS cannot express (icon tinting, window glyph color, ...)
const bool dark = SA::SARibbonThemeData::isDarkTheme(theme);
const bool darkHeader = SA::SARibbonThemeData::isDarkHeaderTheme(theme);
```

`SARibbonTabIndicator` is structural theme data rather than a palette color: Modern paints an underline, Tonal a pill, while the remaining families let their QSS fill the selected tab. `applyRibbonTheme()` sets `SARibbonTabBar::setTabIndicatorStyle()` and the indicator color (the `tab-accent` palette token) from the descriptor table.

Office 2021 / Dark / Dark2 belong to the Modern family because 3.0 merged them there; their palette and template stay the 2.x files, so existing applications keep their appearance after upgrading.

Apply a theme through  
`SARibbonMainWindow::setRibbonTheme()` / `SARibbonWidget::setRibbonTheme()`:

```cpp
mainWindow->setRibbonTheme(SARibbonTheme::RibbonThemeDark);
```

!!! warning
    On some Qt versions calling `setRibbonTheme` inside the constructor does **not** fully take effect.  
    Defer it with a zero-timeout timer:

    ```cpp
    MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
    {
        ...
        QTimer::singleShot(0, this, [this] {
            setRibbonTheme(SARibbonTheme::RibbonThemeDark);
        });
    }
    ```

Preview of each theme:

Windows 7  
![SARibbon-theme-win7](../../assets/screenshot/SARibbon-theme-win7.png)

Office 2013  
![SARibbon-theme-office2013](../../assets/screenshot/SARibbon-theme-office2013.png)

Office 2016 Blue  
![SARibbon-theme-office2016](../../assets/screenshot/SARibbon-theme-office2016.png)

Office 2016 Green <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2016-green](../../assets/screenshot/SARibbon-theme-office2016-green.png) -->

Office 2016 Dark <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2016-dark](../../assets/screenshot/SARibbon-theme-office2016-dark.png) -->

Office 2021 Blue  
![SARibbon-theme-office2021](../../assets/screenshot/SARibbon-theme-office2021.png)

Office 2021 Green <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2021-green](../../assets/screenshot/SARibbon-theme-office2021-green.png) -->

Office 2021 Dark <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2021-dark](../../assets/screenshot/SARibbon-theme-office2021-dark.png) -->

Dark  
![SARibbon-theme-dark](../../assets/screenshot/SARibbon-theme-dark.png)

Dark2  
![SARibbon-theme-dark2](../../assets/screenshot/SARibbon-theme-dark2.png)

These strips are rendered offscreen by `MainWindowExample` and cropped to the ribbon bar (title
row + tabs + panel area). Regenerate them with:

```powershell
.\scripts\capture-theme-strips.ps1
# output: docs/assets/screenshot/SARibbon-theme-{win7,office2013,office2016,office2021,dark,dark2}.png
```

All themes are implemented with standard **QSS**.  
If your application already applies its own style sheets, **merge** the Ribbon QSS into yours; otherwise the last sheet loaded will overwrite the previous ones.

## Theme Comparison

| Enum Value | Visual Style | Best Use Case |
|------------|--------------|---------------|
| `RibbonThemeOffice2013` | Office 2013 classic white | Clean, bright interface |
| `RibbonThemeOffice2016Blue` | Office 2016 blue accent | Business / enterprise apps |
| `RibbonThemeOffice2016Green` | Office 2016 green accent | Eco / health apps |
| `RibbonThemeOffice2016Dark` | Office 2016 dark | Low-light environments |
| `RibbonThemeOffice2021Blue` | Office 2021 blue accent | Modern UI design |
| `RibbonThemeOffice2021Green` | Office 2021 green accent | Eco / health apps |
| `RibbonThemeOffice2021Dark` | Office 2021 dark | Low-light environments |
| `RibbonThemeWindows7` | Windows 7 classic | Legacy compatibility |
| `RibbonThemeDark` | Dark theme | Extended use / night mode |
| `RibbonThemeDark2` | Dark theme (variant) | Higher contrast dark UI |
| `RibbonThemeModernLight` / `ModernBlue` / `ModernGreen` / `ModernDark` / `ModernMidnight` | Modern family: Fluent-like flat chrome, blue/green/dark variants, accent underline on the selected tab | Modern apps, Fluent look |
| `RibbonThemeEngineeringLight` / `Dark` / `Silver` / `Amber` / `Blueprint` / `Drafting` | Engineering family: dense square industrial toolstrip in white/graphite/silver/amber/blueprint/drafting paper | Industrial, CAD, instrument control |
| `RibbonThemeHighContrastYellow` / `Cyan` / `White` | High Contrast family: accessibility-first black/yellow, black/cyan or white/black | Accessibility and bright-light use |
| `RibbonThemeClassicBlue` / `ClassicSilver` | Classic family: 2007-era glossy header and gradient tabs | Retro ribbon look |
| `RibbonThemeTonalLight` / `TonalDark` | Tonal family: elevated surfaces with a pill tab indicator | Material-like layered UI |
| `RibbonThemeWindows7Aero` | Windows 7 Aero variant (glossy light) | Classic Aero look |
| `RibbonThemeOffice2013White` | Office 2013 White variant (flat white) | Clean, bright interface |

## Theme API Summary

| Method / Property | Class | Description |
|-------------------|-------|-------------|
| `setRibbonTheme(SARibbonTheme)` | SARibbonMainWindow / SARibbonWidget | Set the Ribbon theme |
| `ribbonTheme()` → `SARibbonTheme` | SARibbonMainWindow / SARibbonWidget | Get the current theme |
| `Q_PROPERTY(ribbonTheme)` | SARibbonMainWindow / SARibbonWidget | Theme property, bindable via QSS or code |
| `families()` / `themesOfFamily()` / `themeFamily()` | `SA::SARibbonThemeData` | Families, themes of a family, family of a theme |
| `themeDisplayName()` / `familyDisplayName()` | `SA::SARibbonThemeData` | English display names |
| `themePalettePath()` / `themeTemplatePath()` | `SA::SARibbonThemeData` | Palette JSON and QSS template resource paths |
| `themeTabIndicator()` | `SA::SARibbonThemeData` | Selected-tab indicator style |
| `isDarkTheme()` / `isDarkHeaderTheme()` | `SA::SARibbonThemeData` | Whole-surface dark / dark or colored title row |
| `themeMargins()` / `themeContextColorList()` / `themeContextHighlight()` / `themeBaselineColor()` | `SA::SARibbonThemeData` | Tab margin, context colors, highlight function, baseline color |
| `setTabIndicatorStyle(SARibbonTabIndicator)` / `setTabUnderlineColor(QColor)` | `SARibbonTabBar` | Selected-tab indicator style and color |
| `themePalette()` / `themeApplicationStyleSheet()` / `applyThemeToApplication()` | SA namespace (`SARibbonThemeManager.h`) | Palette and QSS that make non-ribbon windows follow the theme (see [Theme Integration](./theme-application-integration.md)) |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` | SA namespace (`SARibbonUtil.h`) | Enable/disable the default-theme auto-switch triggered by system dark mode (enabled by default) |
| `SA::isEnableSystemDarkModeAutoSwitch()` | SA namespace (`SARibbonUtil.h`) | Query whether the system dark mode auto-switch is enabled |
| `SA::setEnableApplicationTheme(bool)` / `SA::isEnableApplicationTheme()` | SA namespace (`SARibbonThemeManager.h`) | Application-theme linkage switch, enabled by default; when off the ribbon theme never replaces the application palette or stylesheet (see [Theme Integration](./theme-application-integration.md)) |

!!! note "SARibbonMainWindow vs SARibbonWidget"
    Both classes expose `setRibbonTheme()` and the `ribbonTheme` property, but there is a key behavioral difference. **SARibbonMainWindow** calls `bar->setContextCategoryColorHighLight()` per theme to adjust the context category title text highlight. **SARibbonWidget** does not call this method, which means the highlight function from the previous theme persists when switching themes.

### Theme-change signal

`SARibbonMainWindow` / `SARibbonWidget` emit `ribbonThemeChanged(SARibbonTheme)` after every `setRibbonTheme()`, so reacting to theme changes is a plain signal connection:

```cpp
connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, [](SARibbonTheme theme) {
    qDebug() << "theme changed:" << static_cast< int >(theme);
});
```

Earlier versions had no such signal and required overriding `setRibbonTheme()` or connecting to the ComboBox `currentIndexChanged`; those workarounds still work. All linkage logic in [Theme Integration](./theme-application-integration.md) is built on this signal.

!!! note "Setting theme in the constructor — root cause"
    On some Qt versions, calling `setRibbonTheme()` directly in the constructor may not fully take effect. `setRibbonTheme()` performs two phases:
    
    1. **QSS application** — loads and applies the built-in theme QSS via `setStyleSheet()`
    2. **Post-QSS adjustments** — three programmatic corrections (tab margins, context category colors, baseline color) that compensate for what QSS alone cannot achieve
    
    During construction, these adjustments can fail because:
    
    - The widget tree is not fully realized — child widgets (`SARibbonTabBar`, `SARibbonBar`) may not have completed initialization
    - `setStyleSheet()` schedules an async style recomputation that may not complete until the next event loop iteration
    - Post-QSS adjustments depend on the QSS being fully applied and will not work correctly if the style engine has not processed it yet
    
    `QTimer::singleShot(0)` queues the entire theme application at the end of the current event loop cycle, ensuring all child widgets are constructed and the style engine has settled.

## Dynamic Theme Switching Example

The following code demonstrates switching themes via a ComboBox (see `example/MainWindowExample`):

```cpp
void MainWindow::onThemeChanged(int index)
{
    SARibbonTheme theme = static_cast<SARibbonTheme>(index);
    setRibbonTheme(theme);
    // If the app has custom QSS, append it after setting the theme
    if (!m_customStyleSheet.isEmpty()) {
        // setRibbonTheme automatically applies built-in theme QSS
        // Note: setStyleSheet replaces (does not append) the widget's stylesheet, so custom QSS will override built-in theme styles
        this->setStyleSheet(m_customStyleSheet);
    }
}
```

## Disabling the System Dark Mode Auto-Switch

The constructors of `SARibbonMainWindow` and `SARibbonWidget` detect the operating system color scheme: when the system is in dark mode and the theme is still the default `RibbonThemeOffice2021Blue`, it is automatically switched to `RibbonThemeDark`.

If you do not want the theme to follow the system color scheme (for example, when your application provides its own theme setting), disable this globally by calling `SA::setEnableSystemDarkModeAutoSwitch(false)` before any window is constructed:

```cpp
#include "SARibbonUtil.h"

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    // Disable the system dark mode auto-switch: the default theme stays RibbonThemeOffice2021Blue
    SA::setEnableSystemDarkModeAutoSwitch(false);
    MainWindow w;  // a SARibbonMainWindow subclass
    w.show();
    return a.exec();
}
```

!!! note
    - The switch is enabled by default, preserving the existing behavior
    - It is a process-wide setting that only affects windows constructed after the call, so it must be called before constructing any window
    - Explicit `setRibbonTheme()` calls are unaffected; themes can still be switched manually at any time

## Theming the Whole Application (Docks / MDI / Dialogs)

`setRibbonTheme()` applies its QSS to the window hosting the ribbon and styles `SARibbon*` widgets only. Dock contents, the MDI workspace, dialogs, menus and ordinary inputs take their colors from the **application palette**, so they stay light unless the theme is translated into palette roles and a small application stylesheet.

| Mechanism | Provided by | Covers |
|-----------|-------------|--------|
| `QPalette` | `SA::themePalette(theme)` (built from the theme palette JSON) | Standard widgets that read palette roles: text/background/inputs/selection/disabled state |
| Application QSS | `SA::themeApplicationStyleSheet(theme)` (`theme-application.qss` + palette tokens) | What the platform style does not take from the palette: dock titles, tabs, menus, the MDI workspace surface, standard inputs and their combo/spin indicators |

Minimal setup (see `example/MainWindowExample`):

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>
#include <QMdiArea>

MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
{
    // ... build the UI ...

    connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, [ this ](SARibbonTheme theme) {
        SA::applyThemeToApplication(theme);
        // QMdiArea paints its workspace with its own background brush; palette and QSS cannot repaint it
        for (QMdiArea* mdi : findChildren< QMdiArea* >()) {
            mdi->setBackground(qApp->palette().color(QPalette::Window));
        }
    });
    SA::applyThemeToApplication(ribbonTheme());
}
```

If the application already owns a global stylesheet, do not use `applyThemeToApplication()` (it replaces `qApp->styleSheet()`); merge the two halves yourself:

```cpp
qApp->setPalette(SA::themePalette(theme));
qApp->setStyleSheet(SA::themeApplicationStyleSheet(theme) + "\n" + myApplicationQss);
```

`themePalette()` maps `content-bg → Window/Button`, `text-color → WindowText/Text/ButtonText`, `input-bg → Base`, `selection-bg → Highlight` (with a readable foreground), `menu-border/border-color → frames`; the `Disabled` and `Inactive` groups are generated too, so disabled controls and unfocused windows do not fall back to the platform's light palette.

!!! note "QMdiSubWindow title bars"
    The title bar (and its minimize/restore/close buttons) of a `QMdiSubWindow` is drawn by the platform style and ignores both QSS and `QPalette`. The snippet above themes the workspace surface, the sub-window content and dock windows; if the frame itself must follow the theme, switch to a palette-driven style such as Fusion:

    ```cpp
    if (SA::SARibbonThemeData::isDarkTheme(theme)) {
        QApplication::setStyle(QStyleFactory::create("Fusion"));
    }
    ```

    With Fusion, `QMdiSubWindow` takes the palette at construction time: after a live theme switch, existing sub-window title bars may keep their old colors until the sub-window is recreated. Apply `SA::applyThemeToApplication(initialTheme)` before constructing the main window to avoid that.

| API | Header | Description |
|-----|--------|-------------|
| `SA::themePalette(SARibbonTheme)` | `SARibbonThemeManager.h` | Build the `QPalette` matching a built-in theme |
| `SA::themeApplicationStyleSheet(SARibbonTheme)` | `SARibbonThemeManager.h` | Non-ribbon QSS layer, mergeable with an application sheet |
| `SA::applyThemeToApplication(SARibbonTheme)` | `SARibbonThemeManager.h` | Install the palette + non-ribbon QSS on `QApplication` |
| `SARibbonGallery::setDarkSurface(bool)` | `SARibbonGallery.h` | Switch the gallery paging glyphs manually (the theme engine calls it automatically) |

!!! warning "User-defined themes"
    `RibbonThemeUserDefine` has no built-in palette JSON, so the three functions above are no-ops for it (empty QSS / default palette / nothing). A user-defined theme owns its palette and application stylesheet.

## QSS Merge Guide

SARibbon themes are QSS-based. If your window already has a stylesheet, you must merge both; otherwise the later one overwrites the earlier.

```cpp
// Option 1: Set built-in theme first, then apply custom QSS
// setRibbonTheme automatically applies built-in theme QSS to the window
setRibbonTheme(SARibbonTheme::RibbonThemeOffice2021Blue);
// Then apply custom QSS (Note: setStyleSheet replaces, not appends — custom QSS will override built-in theme QSS)
this->setStyleSheet(loadMyCustomStyleSheet());

// Option 2: Skip built-in themes entirely — use your own QSS
// See example/MatlabUI for reference
QFile file(":/theme/my-theme.qss");
if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    this->setStyleSheet(QString::fromUtf8(file.readAll()));
}
```

!!! tip
    Use `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` (declared in `SARibbonUtil.h`) to obtain the fully resolved QSS stylesheet for any built-in theme. It loads the template + default palette and returns the complete stylesheet string. This is useful for debugging or as a starting point for custom theme overrides:

    ```cpp
    QString qss = SA::getBuiltInRibbonThemeQss(SARibbonTheme::RibbonThemeOffice2021Blue);
    // qss now contains theme-base.qss + the resolved office2021 template with palette colors
    ```

!!! tip
    Built-in theme templates are in `src/SARibbonBar/resource/templates/` and palettes in `src/SARibbonBar/resource/palettes/`. Use them as a reference when writing custom themes. For full customization, see [Design Your Own Theme](./design-your-theme.md). For detailed JSON palette configuration, see [JSON Theme Configuration Guide](./json-theme-config.md).

## Post-QSS Internal Adjustment Mechanism

After `setStyleSheet()` is called, `setRibbonTheme()` performs three programmatic adjustments to compensate for what QSS alone cannot achieve:

1. **Tab margins** — `SARibbonTabBar::setTabMargin(QMargins)` overrides QSS margin directives that Qt's style engine may not correctly propagate
2. **Context category colors** — `SARibbonBar::setContextCategoryColorList()` and `setContextCategoryColorHighLight()` set runtime color palettes that cannot be expressed in QSS
3. **Baseline color** — `SARibbonBar::setTabBarBaseLineColor()` sets the tab bar underline color at runtime

### Per-Theme Adjustment Data

| Theme | Tab Margins | Context Category Colors | Highlight Function | Baseline Color |
|-------|-------------|------------------------|-------------------|----------------|
| `RibbonThemeWindows7` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `makeColorVibrant()` | Cleared |
| `RibbonThemeOffice2013` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `makeColorVibrant()` | `QColor(186, 201, 219)` |
| `RibbonThemeOffice2016Blue` | `QMargins(5, 0, 0, 0)` | `QColor(18, 64, 120)` | `QColor::darker()` | Cleared |
| `RibbonThemeOffice2016Green` | `QMargins(5, 0, 0, 0)` | `QColor(24, 96, 48)` | `QColor::darker()` | Cleared |
| `RibbonThemeOffice2016Dark` | `QMargins(5, 0, 0, 0)` | `QColor(60, 60, 60)` | `QColor::darker()` | Cleared |
| `RibbonThemeOffice2021Blue` | `QMargins(5, 0, 5, 0)` | `QColor(209, 207, 209)` | Always returns `QColor(39, 96, 167)` | Cleared |
| `RibbonThemeOffice2021Green` | `QMargins(5, 0, 5, 0)` | `QColor(180, 200, 180)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeOffice2021Dark` | `QMargins(5, 0, 5, 0)` | `QColor(80, 80, 80)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeDark` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `makeColorVibrant()` | Cleared |
| `RibbonThemeDark2` | `QMargins(5, 0, 0, 0)` | `QColor(42, 141, 181)` | `makeColorVibrant()` | Cleared |

Every built-in theme keeps these values in one row of the `SA::SARibbonThemeData` descriptor table, and the theme manager only applies them. The 3.0 families follow the same table: Modern uses `QMargins(4, 0, 4, 0)` with the `Underline` indicator, Engineering `QMargins(0..2, 0, 0..2, 0)` without an indicator, High Contrast no margin, Classic `QMargins(3, 0, 3, 0)`, Tonal `QMargins(6, 0, 6, 0)` with the `Pill` indicator.

Key observations:
- All three Office2021 variants (Blue, Green, Dark) use `QMargins(5, 0, 5, 0)` (right margin 5px); the other historical themes use `QMargins(5, 0, 0, 0)`.
- Only `RibbonThemeOffice2013` and `RibbonThemeOffice2013White` set a baseline color; all others clear it.
- All three Office2016 variants (Blue, Green, Dark) use `QColor::darker()` as their highlight function.
- Highlight function definitions are centralized in `SARibbonThemeData.cpp`:

```cpp
// Make colors more vibrant (used by Win7, Office2013, Dark, Dark2, Office2021Green/Dark)
static const SARibbonThemeContextHighlight s_csVibrantHighlight = [](const QColor& c) -> QColor {
    return SA::makeColorVibrant(c);
};
// Make colors darker (used by all Office2016 variants)
static const SARibbonThemeContextHighlight s_csDarkerHighlight = [](const QColor& c) -> QColor {
    return c.darker();
};
```

### Internal Mechanism Diagram

```mermaid
flowchart TD
    A[setRibbonTheme] --> B[Phase 1: Apply QSS]
    B --> B1[SA::applyRibbonTheme]
    B1 --> B2[Load palette JSON]
    B2 --> B3[Load template QSS]
    B3 --> B4[Replace {{token}} placeholders]
    B4 --> B5[theme-base.qss + resolved QSS]
    B5 --> B6[w->setStyleSheet]

    A --> C[Phase 2: Post-QSS Adjustments]
    C --> C1[updateTabBarMargins]
    C --> C2[updateContextColors]
    C --> C3[updateTabBarBaseLineColor]

    C1 --> D[UI fully updated]
    C2 --> D
    C3 --> D
```

The diagram above illustrates the two-phase flow of `setRibbonTheme()`. Phase 1 loads the palette JSON, loads the QSS template, replaces `{{token}}` placeholders with palette colors, concatenates `theme-base.qss` with the resolved template, and applies it via `setStyleSheet()`. Phase 2 applies the programmatic corrections (tab margin, tab indicator, context category colors, baseline color) from the `SARibbonThemeData` descriptor table.

## Template + Palette Architecture

SARibbon uses a **template + palette** architecture to generate theme QSS. This system enables multiple color variants (Blue, Green, Dark) to share a single QSS template while producing visually different results through different palette JSON files.

### Templates

Templates are `.qss` files located in `src/SARibbonBar/resource/templates/` that contain CSS-like rules with `{{token}}` placeholders instead of hardcoded color values:

```css
SARibbonBar {
    background-color: {{accent}};
    color: {{text-color}};
}
```

There are 10 template files, each corresponding to a visual layout family:

| Template File | Themes that use it |
|---|---|
| `modern.qss` | ModernLight, ModernBlue, ModernGreen, ModernDark, ModernMidnight |
| `engineering.qss` | EngineeringLight, Dark, Silver, Amber, Blueprint, Drafting and High Contrast Yellow/Cyan/White |
| `classic.qss` | ClassicBlue, ClassicSilver |
| `tonal.qss` | TonalLight, TonalDark |
| `office2016.qss` | Office2016Blue, Office2016Green, Office2016Dark |
| `office2021.qss` | Office2021Blue, Office2021Green, Office2021Dark |
| `dark.qss` | Dark |
| `dark2.qss` | Dark2 |
| `win7.qss` | Windows7, Windows7Aero |
| `office2013.qss` | Office2013, Office2013White |

### Palettes

Palettes are `.json` files located in `src/SARibbonBar/resource/palettes/` that define the color tokens used to fill `{{token}}` placeholders in templates. Each palette has three sections:

- **`keyColors`** (required) — Primary design tokens: `accent`, `title-text`, `brand`, `content-bg`, `text-color`, etc.
- **`derived`** (optional) — Colors computed from key colors via lighten/darken/blend rules, e.g. `accent-hover` derived from `accent` by `lighten(15)`, or `hover-border` blending `brand` into `content-bg`
- **`fixed`** (optional) — Absolute color values that don't depend on key colors

There are 30 palette files: 10 for the historical 2.x themes and 20 for the 3.0 families. The path of every palette is recorded in the `SARibbonThemeData` descriptor table:

| Palette File | Theme |
|---|---|
| `modern-light.json` / `modern-blue.json` / `modern-green.json` / `modern-dark.json` / `modern-midnight.json` | Modern family (5 variants) |
| `engineering-light.json` / `engineering-dark.json` / `engineering-silver.json` / `engineering-amber.json` / `engineering-blueprint.json` / `engineering-drafting.json` | Engineering family (6 variants) |
| `high-contrast-yellow.json` / `high-contrast-cyan.json` / `high-contrast-white.json` | High Contrast family (3 variants) |
| `classic-blue.json` / `classic-silver.json` | Classic family (2 variants) |
| `tonal-light.json` / `tonal-dark.json` | Tonal family (2 variants) |
| `win7-aero.json` / `office2013-white.json` | Windows 7 Aero / Office 2013 White |
| `office2016-blue.json` / `office2016-green.json` / `office2016-dark.json` | Office2016 Blue/Green/Dark |
| `office2021-blue.json` / `office2021-green.json` / `office2021-dark.json` | Office2021 Blue/Green/Dark |
| `dark-default.json` / `dark2-default.json` | Dark / Dark2 |
| `win7-default.json` / `office2013-default.json` | Windows7 / Office2013 |

### Color Lookup

When resolving a `{{token}}` placeholder, the palette searches in this order: **derived** → **keyColors** → **fixed**. If `isDark` is `true` in the palette JSON, `lighten`/`darken` rules automatically reverse direction (darken becomes lighten and vice versa) to maintain correct contrast in dark themes. A `blend` rule mixes the `with` token linearly into the `base` token by the given percentage and is used for hover fills and hover frames.

The built-in indicator asset tokens `arrow-up` / `arrow-down` / `arrow-more` do not need to be repeated in every palette: when omitted they resolve to the black glyph for light surfaces or the white glyph for dark surfaces (`ArrowDownDark.png` and friends) according to `isDark`, and a palette can override them in its `fixed` block. `selection-text` resolves to a foreground that stays readable on `selection-bg`, which the application QSS uses for selected tabs, menu items and item views.

### Public APIs

| API | Header | Description |
|---|---|---|
| `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` | `SARibbonUtil.h` | Returns the fully resolved QSS string (base + template with default palette) |
| `SA::applyRibbonTheme(w, bar, theme)` | `SARibbonThemeManager.h` | Applies a built-in theme using the default palette |
| `SA::applyRibbonTheme(w, bar, theme, palette)` | `SARibbonThemeManager.h` | Applies a built-in theme with a custom palette (enables custom color variants) |
| `SA::SARibbonThemeData::families()` / `themesOfFamily()` / `themeDisplayName()` | `SARibbonThemeData.h` | Family and descriptor-table queries |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` / `SA::isEnableSystemDarkModeAutoSwitch()` | `SARibbonUtil.h` | Enable/disable or query the automatic default-theme switching triggered by system dark mode |

!!! example "Custom palette example"
    ```cpp
    // Load a built-in theme template but with your own palette colors
    SA::SARibbonThemePalette customPalette;
    customPalette.loadFromFile(":/my-custom-palette.json");
    SA::applyRibbonTheme(mainWindow, ribbonBar(),
                         SARibbonTheme::RibbonThemeOffice2021Blue, customPalette);
    ```