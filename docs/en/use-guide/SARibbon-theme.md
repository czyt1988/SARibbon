# SARibbon Theme Switching

- ✅ **20 built-in themes**: Modern (Light/Dark/Blue), Industrial (CAD Dark/Light, Engineering Light, HMI Amber, Blueprint, High Contrast, Drafting Paper), Office2021 (Blue/Green/Dark), Office2016 (Blue/Green/Dark), Office2013, Windows7, Dark, Dark2 — switch with one call
- ✅ **Modern theme family**: Modern/Office2021/Dark/Dark2 share one token-driven `modern.qss` with a flat header, no white icon boxes, hairline separators and rounded state styling
- ✅ **Industrial theme family**: CAD/Engineering/HMI/Blueprint/High Contrast/Drafting Paper share one token-driven `industrial.qss` with square corners, dense tabs and a filled selected tab
- ✅ **Runtime dynamic switching**: change themes instantly via `setRibbonTheme()`, no restart needed
- ✅ **QSS styling**: built-in theme QSS is generated from templates + palettes, see Template + Palette Architecture below
- ✅ **Fully custom themes**: write any style with QSS, see [Design Your Own Theme](./design-your-theme.md)
- ✅ **JSON palette configuration**: customize colors via palette JSON files without editing QSS, see [JSON Theme Configuration Guide](./json-theme-config.md)

## Theme Overview

The image below is generated in one command by `MainWindowExample`: one row per theme (title row + tabs + panel area) with identical geometry, so only the theme differs:

![SARibbon theme overview](../../assets/screenshot/theme-gallery.png)

Regenerate it with:

```powershell
.\scripts\capture-theme-gallery.ps1
# output: docs/assets/screenshot/theme-gallery.png
```

The script locates (or builds) `MainWindowExample` and calls its `--capture-themes` mode, which stacks every theme into one PNG. You can also run it directly:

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

SARibbon ships with several built-in themes: Windows 7, Office 2013, Office 2016, dark variants, etc.  
They are defined in the `SARibbonTheme` enum:

```cpp
enum class SARibbonTheme
{
    RibbonThemeWindows7,        ///< Windows 7 theme
    RibbonThemeOffice2013,      ///< Office 2013 theme
    RibbonThemeOffice2016Blue,  ///< Office 2016 - Blue theme
    RibbonThemeOffice2016Green, ///< Office 2016 - Green theme
    RibbonThemeOffice2016Dark,  ///< Office 2016 - Dark theme
    RibbonThemeOffice2021Blue,  ///< Office 2021 - Blue theme
    RibbonThemeOffice2021Green, ///< Office 2021 - Green theme
    RibbonThemeOffice2021Dark,  ///< Office 2021 - Dark theme
    RibbonThemeDark,            ///< Dark theme
    RibbonThemeDark2,           ///< Dark theme 2
    RibbonThemeModernLight,     ///< Modern light theme (new in 3.0)
    RibbonThemeModernDark,      ///< Modern dark theme (new in 3.0)
    RibbonThemeModernBlue,      ///< Modern blue-header theme (new in 3.0)
    RibbonThemeCadDark,         ///< CAD graphite dark theme (industrial template)
    RibbonThemeCadLight,        ///< CAD silver-blue light theme (industrial template)
    RibbonThemeEngineeringLight,///< Engineering toolstrip light theme (industrial template)
    RibbonThemeHmiAmber,        ///< HMI/control-room dark theme with amber accent (industrial template)
    RibbonThemeBlueprint,       ///< Deep-navy blueprint dark theme (industrial template)
    RibbonThemeHighContrast,    ///< Black/yellow high-contrast theme (industrial template)
    RibbonThemeDraftingPaper,   ///< Warm drafting-paper light theme (industrial template)
    RibbonThemeUserDefine = 1000
};
```

`SARibbonTheme::RibbonThemeOffice2021Blue` is the **default** theme. When the operating system is in dark mode, the constructor automatically switches the default from `RibbonThemeOffice2021Blue` to `RibbonThemeDark` before the initial theme is applied. To opt out of this behavior, call `SA::setEnableSystemDarkModeAutoSwitch(false)` before any window is constructed — see [Disabling the System Dark Mode Auto-Switch](#disabling-the-system-dark-mode-auto-switch).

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

Theme previews are in [Theme Overview](#theme-overview) above. The modern and industrial families are designed around:

- **Modern Light**: neutral light-grey header, pure-white content, Fluent-like hairlines, 4px radii and an accent underline — a good default look for new projects.
- **Modern Dark**: near-black header, dark-grey content, light-blue accent for low-light environments.
- **Modern Blue**: brand-blue header with white content, close to the Office 365 colored-title-bar look.
- **Office 2021 Blue/Green/Dark**: keep the Office 2021 grey/green header identity but adopt the modern structure and state styling.
- **Dark / Dark2**: neutral dark and blue-grey dark, both on the modern template.
- **Industrial family (CAD/Engineering/HMI/Blueprint/High Contrast/Drafting Paper)**: all share `industrial.qss` — square corners, dense tabs and a selected tab that joins the panel area. CAD Dark/Light target CAD workbenches, Engineering Light mirrors a MATLAB-style toolstrip, HMI Amber/High Contrast target control rooms and bright shop floors, and Blueprint/Drafting Paper add navy and warm-paper alternatives.

All themes are implemented with standard **QSS**.  
If your application already applies its own style sheets, **merge** the Ribbon QSS into yours; otherwise the last sheet loaded will overwrite the previous ones.

## Theme Comparison

| Enum Value | Visual Style | Best Use Case |
|------------|--------------|---------------|
| `RibbonThemeModernLight` | Modern light (Fluent-style neutral surfaces) | New projects, light office apps |
| `RibbonThemeModernDark` | Modern dark (near-black header + light-blue accent) | Night / low-light use |
| `RibbonThemeModernBlue` | Modern blue header + white content | Office 365-like branded look |
| `RibbonThemeCadDark` | CAD graphite dark + steel-blue accent (industrial template) | CAD/CAE main window, night drafting |
| `RibbonThemeCadLight` | CAD silver-blue light + light-grey workbench (industrial template) | Surveying, modeling, light CAD workflows |
| `RibbonThemeEngineeringLight` | Engineering toolstrip light (MATLAB-like, industrial template) | Computation, simulation, data analysis |
| `RibbonThemeHmiAmber` | HMI control-room dark + amber accent (industrial template) | Long shifts, low-blue-light environments |
| `RibbonThemeBlueprint` | Deep navy + cyan accent (industrial template) | CAE, night engineering analysis |
| `RibbonThemeHighContrast` | Black/white/yellow high contrast (industrial template) | Bright shop floors, low vision / accessibility |
| `RibbonThemeDraftingPaper` | Warm paper + oxide-red accent (industrial template) | Drawing- and document-centric engineering tools |
| `RibbonThemeOffice2013` | Office 2013 classic white | Clean, bright interface |
| `RibbonThemeOffice2016Blue` | Office 2016 blue accent | Business / enterprise apps |
| `RibbonThemeOffice2016Green` | Office 2016 green accent | Eco / health apps |
| `RibbonThemeOffice2016Dark` | Office 2016 dark | Low-light environments |
| `RibbonThemeOffice2021Blue` | Office 2021 blue accent (default, modern template) | Modern UI design |
| `RibbonThemeOffice2021Green` | Office 2021 green accent (modern template) | Eco / health apps |
| `RibbonThemeOffice2021Dark` | Office 2021 dark (modern template) | Low-light environments |
| `RibbonThemeWindows7` | Windows 7 classic | Legacy compatibility |
| `RibbonThemeDark` | Dark theme (modern template) | Extended use / night mode |
| `RibbonThemeDark2` | Dark theme, blue-grey variant (modern template) | Higher contrast dark UI |

## Theme API Summary

| Method / Property | Class | Description |
|-------------------|-------|-------------|
| `setRibbonTheme(SARibbonTheme)` | SARibbonMainWindow / SARibbonWidget | Set the Ribbon theme |
| `ribbonTheme()` → `SARibbonTheme` | SARibbonMainWindow / SARibbonWidget | Get the current theme |
| `Q_PROPERTY(ribbonTheme)` | SARibbonMainWindow / SARibbonWidget | Theme property, bindable via QSS or code |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` | SA namespace (`SARibbonUtil.h`) | Enable/disable the default-theme auto-switch triggered by system dark mode (enabled by default) |
| `SA::isEnableSystemDarkModeAutoSwitch()` | SA namespace (`SARibbonUtil.h`) | Query whether the system dark mode auto-switch is enabled |

!!! note "SARibbonMainWindow vs SARibbonWidget"
    Both classes expose `setRibbonTheme()` and the `ribbonTheme` property, but there is a key behavioral difference. **SARibbonMainWindow** calls `bar->setContextCategoryColorHighLight()` per theme to adjust the context category title text highlight. **SARibbonWidget** does not call this method, which means the highlight function from the previous theme persists when switching themes.

### No themeChanged Signal

`SARibbonMainWindow` and `SARibbonWidget` do **not** emit a `themeChanged` signal. To react to theme changes in your application:

- **Override `setRibbonTheme()`** in a subclass and emit your own signal
- **Connect to the ComboBox or UI control** that triggers the theme switch (see the Dynamic Theme Switching Example below)
- **Use an event filter** on the main window to detect style changes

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
    // qss now contains theme-base.qss + the resolved modern template with palette colors
    ```

!!! tip
    Built-in theme templates are in `src/widgets/resource/templates/` and palettes in `src/core/resource/palettes/`. Use them as a reference when writing custom themes. For full customization, see [Design Your Own Theme](./design-your-theme.md). For detailed JSON palette configuration, see [JSON Theme Configuration Guide](./json-theme-config.md).

## Post-QSS Internal Adjustment Mechanism

After `setStyleSheet()` is called, `setRibbonTheme()` performs three programmatic adjustments to compensate for what QSS alone cannot achieve:

1. **Tab margins** — `SARibbonTabBar::setTabMargin(QMargins)` overrides QSS margin directives that Qt's style engine may not correctly propagate
2. **Context category colors** — `SARibbonBar::setContextCategoryColorList()` and `setContextCategoryColorHighLight()` set runtime color palettes that cannot be expressed in QSS
3. **Baseline color** — `SARibbonBar::setTabBarBaseLineColor()` sets the tab bar underline color at runtime

### Per-Theme Adjustment Table

| Theme | Tab Margins | Context Category Colors | Highlight Function | Baseline Color |
|-------|-------------|------------------------|-------------------|----------------|
| `RibbonThemeModernLight` | `QMargins(4, 0, 4, 0)` | `QColor(215, 231, 247)` | `QColor(15, 108, 189)` | Cleared |
| `RibbonThemeModernDark` | `QMargins(4, 0, 4, 0)` | `QColor(47, 74, 95)` | `QColor(76, 194, 255)` | Cleared |
| `RibbonThemeModernBlue` | `QMargins(4, 0, 4, 0)` | `QColor(215, 231, 247)` | `QColor(15, 108, 189)` | Cleared |
| `RibbonThemeCadDark` | `QMargins(2, 0, 2, 0)` | `QColor(63, 91, 112)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeCadLight` | `QMargins(2, 0, 2, 0)` | `QColor(201, 216, 228)` | `QColor::darker()` | Cleared |
| `RibbonThemeEngineeringLight` | `QMargins(0, 0, 0, 0)` | `QColor(220, 230, 240)` | `QColor::darker()` | Cleared |
| `RibbonThemeHmiAmber` | `QMargins(2, 0, 2, 0)` | `QColor(90, 62, 20)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeBlueprint` | `QMargins(2, 0, 2, 0)` | `QColor(30, 74, 94)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeHighContrast` | `QMargins(0, 0, 0, 0)` | `QColor(255, 212, 0)` | `QColor::darker()` | Cleared |
| `RibbonThemeDraftingPaper` | `QMargins(1, 0, 1, 0)` | `QColor(227, 213, 192)` | `QColor::darker()` | Cleared |
| `RibbonThemeWindows7` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `makeColorVibrant()` | Cleared |
| `RibbonThemeOffice2013` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `makeColorVibrant()` | `QColor(186, 201, 219)` |
| `RibbonThemeOffice2016Blue` | `QMargins(5, 0, 0, 0)` | `QColor(18, 64, 120)` | `QColor::darker()` | Cleared |
| `RibbonThemeOffice2016Green` | `QMargins(5, 0, 0, 0)` | `QColor(24, 96, 48)` | `QColor::darker()` | Cleared |
| `RibbonThemeOffice2016Dark` | `QMargins(5, 0, 0, 0)` | `QColor(60, 60, 60)` | `QColor::darker()` | Cleared |
| `RibbonThemeOffice2021Blue` | `QMargins(4, 0, 4, 0)` | `QColor(209, 207, 209)` | Always returns `QColor(39, 96, 167)` | Cleared |
| `RibbonThemeOffice2021Green` | `QMargins(4, 0, 4, 0)` | `QColor(180, 200, 180)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeOffice2021Dark` | `QMargins(4, 0, 4, 0)` | `QColor(80, 80, 80)` | `makeColorVibrant()` | Cleared |
| `RibbonThemeDark` | `QMargins(4, 0, 4, 0)` | Reset to default (empty list) | `makeColorVibrant()` | Cleared |
| `RibbonThemeDark2` | `QMargins(4, 0, 4, 0)` | `QColor(42, 141, 181)` | `makeColorVibrant()` | Cleared |

Key observations:
- The modern family (Modern, Office2021, Dark, Dark2) uniformly uses `QMargins(4, 0, 4, 0)`, matching the 4px tab margin of `modern.qss`.
- The industrial family uses `0/1/2px` tab margins, matching the square and dense tabs of `industrial.qss`.
- Only `RibbonThemeOffice2013` sets a baseline color; all others clear it.
- All three Office2016 variants (Blue, Green, Dark) use `QColor::darker()` as their highlight function.
- The descriptor table is centralized in core `SARibbonThemeData` (`src/core/SARibbonThemeData.cpp`) and shared by widgets and QML:

```cpp
// Make colors more vibrant (used by Win7, Office2013, Dark, Dark2, Office2021Green/Dark)
static const SARibbonBar::FpContextCategoryHighlight s_csVibrantHighlight = [](const QColor& c) -> QColor {
    return SA::makeColorVibrant(c);
};
// Make colors darker (used by all Office2016 variants)
static const SARibbonBar::FpContextCategoryHighlight s_csDarkerHighlight = [](const QColor& c) -> QColor {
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

The diagram above illustrates the two-phase flow of `setRibbonTheme()`. Phase 1 loads the palette JSON, loads the QSS template, replaces `{{token}}` placeholders with palette colors, concatenates `theme-base.qss` with the resolved template, and applies it via `setStyleSheet()`. Phase 2 applies the programmatic corrections (tab margins, context category colors, baseline color) that are specific to each theme and defined in static maps inside core `SARibbonThemeData`.

## Template + Palette Architecture

SARibbon uses a **template + palette** architecture to generate theme QSS. This system enables multiple color variants (Blue, Green, Dark) to share a single QSS template while producing visually different results through different palette JSON files.

### Templates

Templates are `.qss` files located in `src/widgets/resource/templates/` that contain CSS-like rules with `{{token}}` placeholders instead of hardcoded color values:

```css
SARibbonBar {
    background-color: {{accent}};
    color: {{text-color}};
}
```

There are 5 template files. The modern family shares a single `modern.qss`, the industrial family shares a single `industrial.qss`, so structural polish lands once; the classic themes keep their period-specific look:

| Template File | Themes that use it |
|---|---|
| `modern.qss` | ModernLight, ModernDark, ModernBlue, Office2021Blue, Office2021Green, Office2021Dark, Dark, Dark2 |
| `industrial.qss` | CadDark, CadLight, EngineeringLight, HmiAmber, Blueprint, HighContrast, DraftingPaper |
| `office2016.qss` | Office2016Blue, Office2016Green, Office2016Dark |
| `office2013.qss` | Office2013 |
| `win7.qss` | Windows7 |

### Palettes

Palettes are `.json` files located in `src/core/resource/palettes/` that define the color tokens used to fill `{{token}}` placeholders in templates. Each palette has three sections:

- **`keyColors`** (required) — Primary design tokens: `accent`, `content-bg`, `text-color`, etc.
- **`derived`** (optional) — Colors computed from key colors via lighten/darken rules, e.g. `accent-hover` derived from `accent` by `lighten(15)`
- **`fixed`** (optional) — Absolute color values that don't depend on key colors

There are 20 palette files, one per theme:

| Palette File | Theme |
|---|---|
| `modern-light.json` | ModernLight |
| `modern-dark.json` | ModernDark |
| `modern-blue.json` | ModernBlue |
| `cad-dark.json` | CadDark |
| `cad-light.json` | CadLight |
| `engineering-light.json` | EngineeringLight |
| `hmi-amber.json` | HmiAmber |
| `blueprint.json` | Blueprint |
| `high-contrast.json` | HighContrast |
| `drafting-paper.json` | DraftingPaper |
| `office2016-blue.json` | Office2016Blue |
| `office2016-green.json` | Office2016Green |
| `office2016-dark.json` | Office2016Dark |
| `office2021-blue.json` | Office2021Blue |
| `office2021-green.json` | Office2021Green |
| `office2021-dark.json` | Office2021Dark |
| `dark-default.json` | Dark |
| `dark2-default.json` | Dark2 |
| `win7-default.json` | Windows7 |
| `office2013-default.json` | Office2013 |

### Color Lookup

When resolving a `{{token}}` placeholder, the palette searches in this order: **derived** → **keyColors** → **fixed**. If `isDark` is `true` in the palette JSON, derived rules automatically reverse direction (darken becomes lighten and vice versa) to maintain correct contrast in dark themes.

### Public APIs

| API | Header | Description |
|---|---|---|
| `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` | `SARibbonUtil.h` | Returns the fully resolved QSS string (base + template with default palette) |
| `SA::applyRibbonTheme(w, bar, theme)` | `SARibbonThemeManager.h` | Applies a built-in theme using the default palette |
| `SA::applyRibbonTheme(w, bar, theme, palette)` | `SARibbonThemeManager.h` | Applies a built-in theme with a custom palette (enables custom color variants) |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` / `SA::isEnableSystemDarkModeAutoSwitch()` | `SARibbonUtil.h` | Enable/disable or query the automatic default-theme switching triggered by system dark mode |

!!! example "Custom palette example"
    ```cpp
    // Load a built-in theme template but with your own palette colors
    SA::SARibbonThemePalette customPalette;
    customPalette.loadFromFile(":/my-custom-palette.json");
    SA::applyRibbonTheme(mainWindow, ribbonBar(),
                         SARibbonTheme::RibbonThemeOffice2021Blue, customPalette);
    ```