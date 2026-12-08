# SARibbon Theme Switching

- ✅ **23 built-in themes in 8 families**: Modern (5), Engineering (6), High Contrast (3), Windows 7 (1), Office 2013 (1), Office 2016 (3), Classic (2), Tonal (2) — switch with one call
- ✅ **Family model**: a family is one structural design language (one QSS template); its themes are palette variants, resolved by `SARibbonThemeData::themeFamily()` instead of the numeric enum value
- ✅ **Structural identity**: Modern paints an accent underline under the selected tab, Tonal paints a centered pill, while Engineering, High Contrast, the legacy families and Classic let the QSS-filled selected tab carry the state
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

The script locates (or builds) `MainWindowExample` and calls its `--capture-themes` mode, which walks `SARibbonThemeData::families()` and stacks every theme into one PNG (rows are grouped by family). You can also run it directly:

```powershell
build\bin\Release\MainWindowExample.exe --capture-themes out\themes.png --capture-width 1600
```

## Theme Model: Families, Themes and Structure

SARibbon 3.0 reorganizes the built-in themes into **families**. The distinction matters when you pick, group or extend a theme:

- A **family** (`SARibbonThemeFamily`) is one structural design language: tab shape, corner radii, border discipline, selected-tab treatment and the QSS template that implements them. All themes in a family share that template.
- A **theme** (`SARibbonTheme`) is a palette variant inside a family. It supplies colors to the family template and, where documented, a different header treatment. Adding a palette variant does not change structure.

The enum values are spaced so a new variant can join a family without renumbering the others. **Do not derive the family from the numeric value** — the value is opaque for grouping purposes. Use `SARibbon::Core::SARibbonThemeData::themeFamily()` (see [Theme Data API](#theme-data-api-core)).

| Family | Enum | QSS template | Themes |
|---|---|---|---|
| Modern | `SARibbonThemeFamily::Modern` | `modern.qss` | Modern Light, Modern Blue, Modern Green, Modern Dark, Modern Midnight |
| Engineering | `SARibbonThemeFamily::Engineering` | `engineering.qss` | Engineering Light, Engineering Dark, Engineering Silver, Engineering Amber, Engineering Blueprint, Engineering Drafting |
| High Contrast | `SARibbonThemeFamily::HighContrast` | `engineering.qss` | High Contrast Yellow, High Contrast Cyan, High Contrast White |
| Windows 7 | `SARibbonThemeFamily::Windows7` | `win7.qss` | Windows 7 Aero |
| Office 2013 | `SARibbonThemeFamily::Office2013` | `office2013.qss` | Office 2013 White |
| Office 2016 | `SARibbonThemeFamily::Office2016` | `office2016.qss` | Office 2016 Blue, Office 2016 Green, Office 2016 Dark |
| Classic | `SARibbonThemeFamily::Classic` | `classic.qss` | Classic Blue, Classic Silver |
| Tonal | `SARibbonThemeFamily::Tonal` | `tonal.qss` | Tonal Light, Tonal Dark |

### Enums

The three public enums live in `SARibbonEnums.h` (exported through the core module):

```cpp
enum class SARibbonThemeFamily
{
    Modern = 0,     ///< Fluent-like flat chrome with an accent tab underline
    Engineering,    ///< Dense square industrial toolstrip
    HighContrast,   ///< Accessibility-first black/yellow or black/cyan palettes
    Windows7,       ///< Aero-era glossy ribbon
    Office2013,     ///< Metro-era flat Office ribbon
    Office2016,     ///< Colored-header Office ribbon
    Classic,        ///< Glossy classic ribbon (2007-era orb and gradient tabs)
    Tonal           ///< Tonal elevated surfaces with a pill tab indicator
};

enum class SARibbonTabIndicator
{
    None = 0,   ///< No indicator; the theme QSS draws the selected tab
    Underline,  ///< Short rounded rule at the tab bottom
    Pill        ///< Centered rounded pill at the tab bottom
};

enum class SARibbonTheme
{
    // ---- Modern family: flat chrome + accent tab underline ----------------
    RibbonThemeModernLight = 0,     ///< Modern Light: neutral light header, blue accent
    RibbonThemeModernBlue,          ///< Modern Blue: brand-blue header, light content
    RibbonThemeModernGreen,         ///< Modern Green: green-tinted header, green accent
    RibbonThemeModernDark,          ///< Modern Dark: near-black header, cyan accent
    RibbonThemeModernMidnight,      ///< Modern Midnight: blue-grey dark chrome

    // ---- Engineering family: dense square industrial toolstrip -----------
    RibbonThemeEngineeringLight = 10,    ///< Engineering Light: white MATLAB-like toolstrip
    RibbonThemeEngineeringDark,          ///< Engineering Dark: graphite header, steel-blue accent
    RibbonThemeEngineeringSilver,        ///< Engineering Silver: silver-blue header, light workbench
    RibbonThemeEngineeringAmber,         ///< Engineering Amber: control-room dark with amber accent
    RibbonThemeEngineeringBlueprint,     ///< Engineering Blueprint: deep navy with cyan accent
    RibbonThemeEngineeringDrafting,      ///< Engineering Drafting: warm drafting-paper light

    // ---- High Contrast family: accessibility -----------------------------
    RibbonThemeHighContrastYellow = 20,  ///< High Contrast Yellow: black surface, yellow accent
    RibbonThemeHighContrastCyan,         ///< High Contrast Cyan: black surface, cyan accent
    RibbonThemeHighContrastWhite,        ///< High Contrast White: white surface, black ink

    // ---- Windows 7 family -------------------------------------------------
    RibbonThemeWindows7Aero = 30,        ///< Windows 7 Aero: glossy light chrome

    // ---- Office 2013 family ----------------------------------------------
    RibbonThemeOffice2013White = 40,     ///< Office 2013 White: flat white chrome

    // ---- Office 2016 family ----------------------------------------------
    RibbonThemeOffice2016Blue = 50,      ///< Office 2016 Blue: deep-blue header
    RibbonThemeOffice2016Green,          ///< Office 2016 Green: deep-green header
    RibbonThemeOffice2016Dark,           ///< Office 2016 Dark: dark chrome

    // ---- Classic family: glossy 2007-era ribbon ---------------------------
    RibbonThemeClassicBlue = 60,         ///< Classic Blue: glossy blue header and orb
    RibbonThemeClassicSilver,            ///< Classic Silver: glossy silver header

    // ---- Tonal family: elevated flat surfaces + pill indicator ------------
    RibbonThemeTonalLight = 70,          ///< Tonal Light: purple-tinted primary header
    RibbonThemeTonalDark,                ///< Tonal Dark: dark tonal surfaces

    RibbonThemeUserDefine = 1000
};
```

### Default Theme and System Dark Mode

`SARibbonTheme::RibbonThemeModernLight` is the **default** theme. It preserves the historical default appearance (neutral light header with a blue accent) after the Office 2021 naming was retired in 3.0.

The constructors of `SARibbonMainWindow` and `SARibbonWidget` check the operating system color scheme: when the system is in dark mode **and** the current construction-time theme is still `RibbonThemeModernLight`, it is switched to `RibbonThemeModernDark` before the initial theme is applied. Explicit `setRibbonTheme()` calls are unaffected.

To opt out of this behavior, call `SA::setEnableSystemDarkModeAutoSwitch(false)` before any window is constructed — see [Disabling the System Dark Mode Auto-Switch](#disabling-the-system-dark-mode-auto-switch).

Apply a theme through `SARibbonMainWindow::setRibbonTheme()` / `SARibbonWidget::setRibbonTheme()`:

```cpp
mainWindow->setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
mainWindow->setRibbonTheme(SARibbonTheme::RibbonThemeModernDark);
```

!!! warning
    On some Qt versions calling `setRibbonTheme` inside the constructor does **not** fully take effect.
    Defer it with a zero-timeout timer:

    ```cpp
    MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
    {
        ...
        QTimer::singleShot(0, this, [this] {
            setRibbonTheme(SARibbonTheme::RibbonThemeModernDark);
        });
    }
    ```

## What Changed in 3.0

The reorganisation is a **source-breaking** change to the `SARibbonTheme` enum: the Office 2021 and dark placeholder values were merged into Modern, the CAD / HMI / Blueprint / Drafting Paper values were renamed into Engineering, and the single High Contrast value became High Contrast Yellow.

| 2.x value | 3.0 replacement |
|---|---|
| `RibbonThemeOffice2021Blue` | `RibbonThemeModernLight` (duplicate of Modern Light, removed) |
| `RibbonThemeOffice2021Dark` | `RibbonThemeModernDark` (duplicate of Modern Dark, removed) |
| `RibbonThemeOffice2021Green` | `RibbonThemeModernGreen` |
| `RibbonThemeDark` | `RibbonThemeModernDark` |
| `RibbonThemeDark2` | `RibbonThemeModernMidnight` |
| `RibbonThemeCadDark` | `RibbonThemeEngineeringDark` |
| `RibbonThemeCadLight` | `RibbonThemeEngineeringSilver` |
| `RibbonThemeHmiAmber` | `RibbonThemeEngineeringAmber` |
| `RibbonThemeBlueprint` | `RibbonThemeEngineeringBlueprint` |
| `RibbonThemeDraftingPaper` | `RibbonThemeEngineeringDrafting` |
| `RibbonThemeHighContrast` | `RibbonThemeHighContrastYellow` |
| `RibbonThemeWindows7` | `RibbonThemeWindows7Aero` |
| `RibbonThemeOffice2013` | `RibbonThemeOffice2013White` |

`RibbonThemeEngineeringLight`, `RibbonThemeModernBlue`, `RibbonThemeOffice2016*` and `RibbonThemeUserDefine` keep their names. Themes with no 2.x counterpart are High Contrast Cyan/White, Classic Blue/Silver and Tonal Light/Dark; Modern Midnight is the renamed Dark2.

If your application persisted the numeric theme value, re-map it on load: the old Office 2021 / Dark / Dark2 / CAD / HMI / Blueprint / Drafting / High Contrast numbers no longer mean the same thing.

## Design Rationale

The families exist because a palette can only recolor a structure, not change it. Each family answers a different design brief:

- **Modern** — Fluent-like flat chrome: neutral or colored header, hairline separators, 4px radii, and an accent **underline** painted under the selected tab. Recommended default for new applications.
- **Engineering** — dense, square industrial toolstrip: 0–2px tab margins, the selected tab filled with the content background so it joins the panel area, and **no divider** between the tab row and the content. This is the MATLAB/CAE workbench idiom.
- **High Contrast** — the same engineering structure with accessibility palettes: black/yellow, black/cyan, or white/black, and a heavier border width so the border itself becomes the affordance. All three share `engineering.qss`.
- **Windows 7 / Office 2013 / Office 2016** — period-specific legacy chrome kept intact for applications that intentionally reproduce those eras. `win7.qss` keeps the Aero gradients and glossy application button; `office2013.qss` keeps the Metro flat white ribbon; `office2016.qss` keeps the colored title row.
- **Classic** — the 2007-era ribbon: glossy gradient header, rounded tabs and a round application orb, all drawn by `classic.qss` from gradient palette tokens.
- **Tonal** — elevated tonal surfaces with no hard outlines between controls, larger radii, filled inputs, and a centered **pill** indicator painted by the tab bar.

Every family draws tab indicators, baselines, radii and padding in **logical pixels**, so Qt scales them with the screen DPI. The title row also grows to fit the minimum height of `QWidgetAction`-hosted widgets (such as the search editor) and keeps a 2px vertical breathing margin, so at 100%/150%/200% scaling an input's border is never clipped by the title row. High Contrast's 2px borders, the tab hover frame and the Office 2013 baseline are logical-pixel drawings too and therefore do not thin out or disappear when scaled.

The structural difference is visible in the tab bar itself: Modern paints an `Underline`, Tonal paints a `Pill`, and Engineering, High Contrast, the legacy families and Classic report `None` because their QSS fills the selected tab. This is theme data, not a palette color — see `SARibbonThemeData::themeTabIndicator()`.

## Theme Catalogue

| Family | Enum Value | Look | Best Use Case |
|---|---|---|---|
| Modern | `RibbonThemeModernLight` | Neutral light header (`#F7F8FA`), white content, blue accent | New projects, light office apps (default) |
| Modern | `RibbonThemeModernBlue` | Brand-blue header (`#0F6CBD`), white content | Office 365-like branded look |
| Modern | `RibbonThemeModernGreen` | Green-tinted light header, green accent | Eco / health / calm light UI |
| Modern | `RibbonThemeModernDark` | Near-black header, cyan accent (`#4CC2FF`) | Night / low-light use |
| Modern | `RibbonThemeModernMidnight` | Blue-grey dark chrome, teal accent | Higher-contrast dark UI |
| Engineering | `RibbonThemeEngineeringLight` | White MATLAB-like toolstrip, blue accent | Computation, simulation, data analysis |
| Engineering | `RibbonThemeEngineeringDark` | Graphite header, steel-blue accent | CAD/CAE main window, night drafting |
| Engineering | `RibbonThemeEngineeringSilver` | Silver-blue header, light workbench | Surveying, modeling, light CAD workflows |
| Engineering | `RibbonThemeEngineeringAmber` | Control-room dark, amber accent | Long shifts, low-blue-light environments |
| Engineering | `RibbonThemeEngineeringBlueprint` | Deep navy, cyan accent | CAE, night engineering analysis |
| Engineering | `RibbonThemeEngineeringDrafting` | Warm drafting-paper surfaces, oxide-red accent | Drawing- and document-centric engineering tools |
| High Contrast | `RibbonThemeHighContrastYellow` | Black surface, yellow accent | Bright shop floors, low vision / accessibility |
| High Contrast | `RibbonThemeHighContrastCyan` | Black surface, cyan accent | Accessibility with a cooler accent |
| High Contrast | `RibbonThemeHighContrastWhite` | White surface, black ink, blue accent | High-contrast light environments |
| Windows 7 | `RibbonThemeWindows7Aero` | Glossy light Aero chrome, gradient application button | Legacy compatibility, period-accurate Win7 UI |
| Office 2013 | `RibbonThemeOffice2013White` | Flat white Metro chrome, Office blue accents | Clean, bright Office-2013-style UI |
| Office 2016 | `RibbonThemeOffice2016Blue` | Deep-blue colored title row | Business / enterprise apps |
| Office 2016 | `RibbonThemeOffice2016Green` | Deep-green colored title row | Eco / health apps |
| Office 2016 | `RibbonThemeOffice2016Dark` | Dark chrome | Low-light environments |
| Classic | `RibbonThemeClassicBlue` | Glossy gradient blue header, rounded tabs, round orb | 2007-era ribbon reproduction |
| Classic | `RibbonThemeClassicSilver` | Glossy gradient silver header, rounded tabs, round orb | Neutral metallic classic ribbon |
| Tonal | `RibbonThemeTonalLight` | Purple-tinted primary header, tonal surfaces, pill indicator | Modern Material-like light UI |
| Tonal | `RibbonThemeTonalDark` | Dark tonal surfaces, lavender accent, pill indicator | Modern Material-like dark UI |

All themes are implemented with standard **QSS**.
If your application already applies its own style sheets, **merge** the Ribbon QSS into yours; otherwise the last sheet loaded will overwrite the previous ones.

## Theme API Summary

| Method / Property | Class | Description |
|-------------------|-------|-------------|
| `setRibbonTheme(SARibbonTheme)` | SARibbonMainWindow / SARibbonWidget | Set the Ribbon theme |
| `ribbonTheme()` → `SARibbonTheme` | SARibbonMainWindow / SARibbonWidget | Get the current theme |
| `Q_PROPERTY(ribbonTheme … NOTIFY ribbonThemeChanged)` | SARibbonMainWindow / SARibbonWidget | Theme property, bindable via QSS or code |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` | SA namespace (`SARibbonUtil.h`) | Enable/disable the default-theme auto-switch triggered by system dark mode (enabled by default) |
| `SA::isEnableSystemDarkModeAutoSwitch()` | SA namespace (`SARibbonUtil.h`) | Query whether the system dark mode auto-switch is enabled |

!!! note "SARibbonMainWindow vs SARibbonWidget"
    Both classes expose `setRibbonTheme()`, the `ribbonTheme` property and the `ribbonThemeChanged(SARibbonTheme)` signal, and both delegate the style application to `SA::applyRibbonTheme()`. `SARibbonMainWindow` additionally refreshes its native frame border color after a theme change when the frame border follows the theme.

### Theme Change Notifications

`SARibbonMainWindow` and `SARibbonWidget` emit `ribbonThemeChanged(SARibbonTheme theme)` from `setRibbonTheme()` (the property is declared with `NOTIFY ribbonThemeChanged`). Connect to it instead of guessing when the QSS has been re-applied:

```cpp
connect(mainWindow, &SARibbonMainWindow::ribbonThemeChanged, this, [](SARibbonTheme theme) {
    // theme has been applied; update icons or app-side palettes here
});
```

The shared core holder `SARibbon::Core::SARibbonThemeData` also exposes `themeChanged(SARibbonTheme)` and `paletteChanged()`; those fire when the core singleton's theme/palette is changed through `SARibbonThemeData::setTheme()` / `setPalette()` (the QML front end uses that path).

!!! note "Setting theme in the constructor — root cause"
    On some Qt versions, calling `setRibbonTheme()` directly in the constructor may not fully take effect. `setRibbonTheme()` performs two phases:

    1. **QSS application** — loads and applies the built-in theme QSS via `setStyleSheet()`
    2. **Post-QSS adjustments** — four programmatic corrections (tab margins, tab indicator, context category colors/highlight, baseline color) that compensate for what QSS alone cannot achieve

    During construction, these adjustments can fail because:

    - The widget tree is not fully realized — child widgets (`SARibbonTabBar`, `SARibbonBar`) may not have completed initialization
    - `setStyleSheet()` schedules an async style recomputation that may not complete until the next event loop iteration
    - Post-QSS adjustments depend on the QSS being fully applied and will not work correctly if the style engine has not processed it yet

    `QTimer::singleShot(0)` queues the entire theme application at the end of the current event loop cycle, ensuring all child widgets are constructed and the style engine has settled.

## Dynamic Theme Switching Example

The following code demonstrates switching themes via a ComboBox (see `examples/widgets/MainWindowExample`). Because `SARibbonTheme` values are spaced per family, **never cast the combo index to `SARibbonTheme`** — store the enum in the item data:

```cpp
// Populate the combo from the family catalogue (order is presentation order)
#include <SARibbonCore/SARibbonThemeData.h>

using SARibbon::Core::SARibbonThemeData;

for (SARibbonThemeFamily family : SARibbonThemeData::families()) {
    const QString familyName = SARibbonThemeData::familyDisplayName(family);
    for (SARibbonTheme theme : SARibbonThemeData::themesOfFamily(family)) {
        const QString label = familyName + QStringLiteral(" / ")
                              + SARibbonThemeData::themeDisplayName(theme);
        m_themeCombo->addItem(label, QVariant::fromValue(theme));
    }
}

void MainWindow::onThemeChanged(int index)
{
    const SARibbonTheme theme = m_themeCombo->itemData(index).value<SARibbonTheme>();
    setRibbonTheme(theme);
    // If the app has custom QSS, append it after setting the theme
    if (!m_customStyleSheet.isEmpty()) {
        // setRibbonTheme automatically applies built-in theme QSS
        // Note: setStyleSheet replaces (does not append) the widget's stylesheet,
        // so custom QSS will override built-in theme styles
        this->setStyleSheet(m_customStyleSheet);
    }
}
```

!!! tip
    Group a theme chooser by family with `SARibbonThemeData::families()` + `themesOfFamily()`; use `defaultThemeOfFamily()` when a shortcut such as "reset to this family's default" is offered.

## Disabling the System Dark Mode Auto-Switch

The constructors of `SARibbonMainWindow` and `SARibbonWidget` detect the operating system color scheme: when the system is in dark mode and the theme is still the default `RibbonThemeModernLight`, it is automatically switched to `RibbonThemeModernDark`.

If you do not want the theme to follow the system color scheme (for example, when your application provides its own theme setting), disable this globally by calling `SA::setEnableSystemDarkModeAutoSwitch(false)` before any window is constructed:

```cpp
#include "SARibbonUtil.h"

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    // Disable the system dark mode auto-switch: the default theme stays RibbonThemeModernLight
    SA::setEnableSystemDarkModeAutoSwitch(false);
    MainWindow w;  // a SARibbonMainWindow subclass
    w.show();
    return a.exec();
}
```

!!! note
    - The switch is enabled by default
    - It is a process-wide setting that only affects windows constructed after the call, so it must be called before constructing any window
    - Explicit `setRibbonTheme()` calls are unaffected; themes can still be switched manually at any time

## QSS Merge Guide

SARibbon themes are QSS-based. If your window already has a stylesheet, you must merge both; otherwise the later one overwrites the earlier.

```cpp
// Option 1: Set built-in theme first, then apply custom QSS
// setRibbonTheme automatically applies built-in theme QSS to the window
setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
// Then apply custom QSS (Note: setStyleSheet replaces, not appends — custom QSS will override built-in theme QSS)
this->setStyleSheet(loadMyCustomStyleSheet());

// Option 2: Skip built-in themes entirely — use your own QSS
// See examples/widgets/MatlabUI for reference
QFile file(":/theme/my-theme.qss");
if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    this->setStyleSheet(QString::fromUtf8(file.readAll()));
}
```

!!! tip
    Use `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` (declared in `SARibbonUtil.h`) to obtain the fully resolved QSS stylesheet for any built-in theme. It loads the template + default palette and returns the complete stylesheet string. This is useful for debugging or as a starting point for custom theme overrides:

    ```cpp
    QString qss = SA::getBuiltInRibbonThemeQss(SARibbonTheme::RibbonThemeTonalLight);
    // qss now contains theme-base.qss + the resolved tonal template with palette colors
    ```

!!! tip
    Built-in theme templates are in `src/widgets/resource/templates/` and palettes in `src/core/resource/palettes/`. Use them as a reference when writing custom themes. For full customization, see [Design Your Own Theme](./design-your-theme.md). For detailed JSON palette configuration, see [JSON Theme Configuration Guide](./json-theme-config.md).

## Post-QSS Internal Adjustment Mechanism

After `setStyleSheet()` is called, `setRibbonTheme()` performs four programmatic adjustments to compensate for what QSS alone cannot achieve:

1. **Tab margins** — `SARibbonTabBar::setTabMargin(QMargins)` overrides QSS margin directives that Qt's style engine may not correctly propagate
2. **Selected-tab indicator** — `SARibbonTabBar::setTabIndicatorStyle(SARibbonTabIndicator)` plus `setTabUnderlineColor()`: Modern requests an underline, Tonal a pill, the other families `None`; the color comes from the palette's `tab-accent` token (`None` ignores it)
3. **Context category colors** — `SARibbonBar::setContextCategoryColorList()` and `setContextCategoryColorHighLight()` set runtime color palettes that cannot be expressed in QSS
4. **Baseline color** — `SARibbonBar::setTabBarBaseLineColor()` sets the tab bar underline color at runtime

### Per-Theme Adjustment Table

Values come from the descriptor table in `src/core/SARibbonThemeData.cpp`:

| Family | Theme | Tab Indicator | Tab Margins | Context Category Colors | Highlight Function | Baseline Color |
|---|---|---|---|---|---|---|
| Modern | `RibbonThemeModernLight` | `Underline` | `QMargins(4, 0, 4, 0)` | `QColor(215, 231, 247)` | Fixed `QColor(15, 108, 189)` | Cleared |
| Modern | `RibbonThemeModernBlue` | `Underline` | `QMargins(4, 0, 4, 0)` | `QColor(215, 231, 247)` | Fixed `QColor(15, 108, 189)` | Cleared |
| Modern | `RibbonThemeModernGreen` | `Underline` | `QMargins(4, 0, 4, 0)` | `QColor(180, 200, 180)` | `SA::makeColorVibrant()` | Cleared |
| Modern | `RibbonThemeModernDark` | `Underline` | `QMargins(4, 0, 4, 0)` | `QColor(47, 74, 95)` | Fixed `QColor(76, 194, 255)` | Cleared |
| Modern | `RibbonThemeModernMidnight` | `Underline` | `QMargins(4, 0, 4, 0)` | `QColor(42, 141, 181)` | `SA::makeColorVibrant()` | Cleared |
| Engineering | `RibbonThemeEngineeringLight` | `None` | `QMargins(0, 0, 0, 0)` | `QColor(220, 230, 240)` | `QColor::darker()` | Cleared |
| Engineering | `RibbonThemeEngineeringDark` | `None` | `QMargins(2, 0, 2, 0)` | `QColor(63, 91, 112)` | `SA::makeColorVibrant()` | Cleared |
| Engineering | `RibbonThemeEngineeringSilver` | `None` | `QMargins(2, 0, 2, 0)` | `QColor(201, 216, 228)` | `QColor::darker()` | Cleared |
| Engineering | `RibbonThemeEngineeringAmber` | `None` | `QMargins(2, 0, 2, 0)` | `QColor(90, 62, 20)` | `SA::makeColorVibrant()` | Cleared |
| Engineering | `RibbonThemeEngineeringBlueprint` | `None` | `QMargins(2, 0, 2, 0)` | `QColor(30, 74, 94)` | `SA::makeColorVibrant()` | Cleared |
| Engineering | `RibbonThemeEngineeringDrafting` | `None` | `QMargins(1, 0, 1, 0)` | `QColor(227, 213, 192)` | `QColor::darker()` | Cleared |
| High Contrast | `RibbonThemeHighContrastYellow` | `None` | `QMargins(0, 0, 0, 0)` | `QColor(255, 212, 0)` | `QColor::darker()` | Cleared |
| High Contrast | `RibbonThemeHighContrastCyan` | `None` | `QMargins(0, 0, 0, 0)` | `QColor(0, 212, 255)` | `QColor::darker()` | Cleared |
| High Contrast | `RibbonThemeHighContrastWhite` | `None` | `QMargins(0, 0, 0, 0)` | `QColor(0, 90, 200)` | `QColor::darker()` | Cleared |
| Windows 7 | `RibbonThemeWindows7Aero` | `None` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `SA::makeColorVibrant()` | Cleared |
| Office 2013 | `RibbonThemeOffice2013White` | `None` | `QMargins(5, 0, 0, 0)` | Reset to default (empty list) | `SA::makeColorVibrant()` | `QColor(186, 201, 219)` |
| Office 2016 | `RibbonThemeOffice2016Blue` | `None` | `QMargins(5, 0, 0, 0)` | `QColor(18, 64, 120)` | `QColor::darker()` | Cleared |
| Office 2016 | `RibbonThemeOffice2016Green` | `None` | `QMargins(5, 0, 0, 0)` | `QColor(24, 96, 48)` | `QColor::darker()` | Cleared |
| Office 2016 | `RibbonThemeOffice2016Dark` | `None` | `QMargins(5, 0, 0, 0)` | `QColor(60, 60, 60)` | `QColor::darker()` | Cleared |
| Classic | `RibbonThemeClassicBlue` | `None` | `QMargins(3, 0, 3, 0)` | `QColor(170, 200, 235)` | `SA::makeColorVibrant()` | Cleared |
| Classic | `RibbonThemeClassicSilver` | `None` | `QMargins(3, 0, 3, 0)` | `QColor(200, 205, 210)` | `QColor::darker()` | Cleared |
| Tonal | `RibbonThemeTonalLight` | `Pill` | `QMargins(6, 0, 6, 0)` | `QColor(231, 222, 248)` | `QColor::darker()` | Cleared |
| Tonal | `RibbonThemeTonalDark` | `Pill` | `QMargins(6, 0, 6, 0)` | `QColor(74, 55, 110)` | `SA::makeColorVibrant()` | Cleared |

Key observations:

- Every Modern theme uses `QMargins(4, 0, 4, 0)` and `Underline`; the underline color is the palette's fixed `tab-accent` token.
- Engineering uses `0/1/2px` margins and `None` — the selected tab is filled by `engineering.qss` so it joins the panel area, and the template draws **no divider** between the tab row and the content.
- High Contrast shares `engineering.qss` and uses `0px` margins, with the palette's border width carrying the state cue.
- The legacy families keep their period metrics (`5px` left margin); only Office 2013 White sets a tab-bar baseline color.
- Classic uses `3px` margins: its QSS paints rounded gradient tabs, so no bar-painted indicator is needed.
- Tonal uses the widest `6px` margins and the only `Pill` indicator; `SARibbonThemeData::themeTabIndicator()` is the authoritative source.
- Modern Light, Modern Blue and Modern Dark use fixed highlight colors (the input color is ignored); every other theme uses either the darker or the vibrant function.

The descriptor table is centralized in core `SARibbonThemeData` (`src/core/SARibbonThemeData.cpp`) and shared by widgets and QML:

```cpp
// Make colors more vibrant (used by Engineering Dark/Amber/Blueprint,
// Classic Blue, Tonal Dark, Win7 Aero, Office 2013, Modern Green/Midnight)
static const SARibbon::Core::SARibbonFpContextCategoryHighlight s_csVibrantHighlight =
    [](const QColor& c) -> QColor { return SA::makeColorVibrant(c); };

// Make colors darker (used by Engineering Light/Silver/Drafting,
// High Contrast, Office 2016, Classic Silver, Tonal Light)
static const SARibbon::Core::SARibbonFpContextCategoryHighlight s_csDarkerHighlight =
    [](const QColor& c) -> QColor { return c.darker(); };
```

### Internal Mechanism Diagram

```mermaid
flowchart TD
    A[setRibbonTheme] --> B[Phase 1: Apply QSS]
    B --> B1[SA::applyRibbonTheme]
    B1 --> B2[Load palette JSON]
    B2 --> B3[Load template QSS]
    B3 --> B4["Replace {{token}} placeholders"]
    B4 --> B5[theme-base.qss + resolved QSS]
    B5 --> B6[w->setStyleSheet]

    A --> C[Phase 2: Post-QSS Adjustments]
    C --> C1[setTabMargin]
    C --> C2[setTabIndicatorStyle / setTabUnderlineColor]
    C --> C3[setContextCategoryColorList / HighLight]
    C --> C4[setTabBarBaseLineColor]

    C1 --> D[UI fully updated]
    C2 --> D
    C3 --> D
    C4 --> D
```

The diagram above illustrates the two-phase flow of `setRibbonTheme()`. Phase 1 loads the palette JSON, loads the QSS template, replaces `{{token}}` placeholders with palette colors, concatenates `theme-base.qss` with the resolved template, and applies it via `setStyleSheet()`. Phase 2 applies the programmatic corrections that are specific to each theme and defined in the core descriptor table.

## Template + Palette Architecture

SARibbon uses a **template + palette** architecture to generate theme QSS. This system enables multiple themes in one family to share a single QSS template while producing visually different results through different palette JSON files.

### Templates

Templates are `.qss` files located in `src/widgets/resource/templates/` that contain CSS-like rules with `{{token}}` placeholders instead of hardcoded color values:

```css
SARibbonBar {
    background-color: {{accent}};
    color: {{title-text}};
}
```

There are **7 template files**. A family owns one template, so structural polish lands once; High Contrast deliberately shares the Engineering template; the legacy families keep their period-specific look:

| Template File | Themes that use it |
|---|---|
| `modern.qss` | Modern Light, Modern Blue, Modern Green, Modern Dark, Modern Midnight |
| `engineering.qss` | Engineering Light, Engineering Dark, Engineering Silver, Engineering Amber, Engineering Blueprint, Engineering Drafting, High Contrast Yellow, High Contrast Cyan, High Contrast White |
| `win7.qss` | Windows 7 Aero |
| `office2013.qss` | Office 2013 White |
| `office2016.qss` | Office 2016 Blue, Office 2016 Green, Office 2016 Dark |
| `classic.qss` | Classic Blue, Classic Silver |
| `tonal.qss` | Tonal Light, Tonal Dark |

!!! note "engineering.qss replaces industrial.qss"
    The 2.x `industrial.qss` was renamed to `engineering.qss` when the Industrial family became Engineering. The template keeps square tabs and the filled selected tab, but **no longer draws a divider between the tab row and the content area** — the selected tab shares the content background, so the seam disappears instead of being ruled off.

### Palettes

Palettes are `.json` files located in `src/core/resource/palettes/` that define the color tokens used to fill `{{token}}` placeholders in templates. Each palette has three sections:

- **`keyColors`** (required) — Primary design tokens: `accent`, `content-bg`, `text-color`, etc.
- **`derived`** (optional) — Colors computed from key colors via lighten/darken rules, e.g. `accent-hover` derived from `accent` by `lighten(15)`
- **`fixed`** (optional) — Absolute color values that don't depend on key colors

There are **23 palette files**, one per theme:

| Palette File | Theme |
|---|---|
| `modern-light.json` | Modern Light |
| `modern-blue.json` | Modern Blue |
| `modern-green.json` | Modern Green |
| `modern-dark.json` | Modern Dark |
| `modern-midnight.json` | Modern Midnight |
| `engineering-light.json` | Engineering Light |
| `engineering-dark.json` | Engineering Dark |
| `engineering-silver.json` | Engineering Silver |
| `engineering-amber.json` | Engineering Amber |
| `engineering-blueprint.json` | Engineering Blueprint |
| `engineering-drafting.json` | Engineering Drafting |
| `high-contrast-yellow.json` | High Contrast Yellow |
| `high-contrast-cyan.json` | High Contrast Cyan |
| `high-contrast-white.json` | High Contrast White |
| `win7-aero.json` | Windows 7 Aero |
| `office2013-white.json` | Office 2013 White |
| `office2016-blue.json` | Office 2016 Blue |
| `office2016-green.json` | Office 2016 Green |
| `office2016-dark.json` | Office 2016 Dark |
| `classic-blue.json` | Classic Blue |
| `classic-silver.json` | Classic Silver |
| `tonal-light.json` | Tonal Light |
| `tonal-dark.json` | Tonal Dark |

### Color Lookup

When resolving a `{{token}}` placeholder, the palette searches in this order: **derived** → **keyColors** → **fixed**. If `isDark` is `true` in the palette JSON, derived rules automatically reverse direction (darken becomes lighten and vice versa) to maintain correct contrast in dark themes.

### Public APIs

| API | Header | Description |
|---|---|---|
| `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` | `SARibbonUtil.h` | Returns the fully resolved QSS string (base + template with default palette) |
| `SA::applyRibbonTheme(w, bar, theme)` | `SARibbonThemeManager.h` | Applies a built-in theme using the default palette |
| `SA::applyRibbonTheme(w, bar, theme, palette)` | `SARibbonThemeManager.h` | Applies a built-in theme with a custom palette (enables custom color variants) |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` / `SA::isEnableSystemDarkModeAutoSwitch()` | `SARibbonUtil.h` | Enable/disable or query the automatic default-theme switching triggered by system dark mode |

### Theme Data API (core)

`SARibbonThemeData` (`#include <SARibbonCore/SARibbonThemeData.h>`, namespace `SARibbon::Core`) is the single source of truth for family membership, display names, palette/template paths and structural data. The family/theme navigation methods are static:

| API | Description |
|---|---|
| `static SARibbonTheme defaultTheme()` | The library default (`RibbonThemeModernLight`) |
| `static QList<SARibbonThemeFamily> families()` | All built-in families in presentation order |
| `static SARibbonThemeFamily themeFamily(SARibbonTheme)` | Family of a built-in theme; user-defined themes report `Modern` |
| `static QString familyDisplayName(SARibbonThemeFamily)` | English family name (stable fallback for examples/diagnostics) |
| `static QString themeDisplayName(SARibbonTheme)` | English theme name; user-defined themes report `"User Defined"` |
| `static QList<SARibbonTheme> themesOfFamily(SARibbonThemeFamily)` | Themes of a family in presentation order |
| `static SARibbonTheme defaultThemeOfFamily(SARibbonThemeFamily)` | First theme of a family (falls back to `defaultTheme()`) |
| `static bool isBuiltInTheme(SARibbonTheme)` | Whether the value is one of the 23 built-in themes |
| `static SARibbonTabIndicator themeTabIndicator(SARibbonTheme)` | `None` / `Underline` / `Pill` for the selected-tab marker |

Existing helpers on the same class cover the rest of the descriptor data: `themePalettePath()`, `themeTemplatePath()`, `isDarkTheme()`, `isDarkHeaderTheme()`, `themeMargins()`, `themeContextColorList()`, `themeContextHighlight()` and `themeBaselineColor()`.

!!! note "User-defined themes"
    `themePalettePath()` and `themeTemplatePath()` return an empty string for `RibbonThemeUserDefine`: a user-defined theme has no built-in palette or template, and the caller must keep whatever the user loaded instead of silently falling back to the previous theme's colors. `isBuiltInTheme()` is the guard to use before treating a value as catalogue data.

## Series Roadmap

### Why Classic and Tonal are structural, not recolors

A palette variant can only change colors. Classic and Tonal each needed geometry, assets and tab-state behavior that `modern.qss` cannot express, so they were added as **new structural families** with their own template:

- **Classic** reintroduces 2007-era chrome: a `qlineargradient` header, rounded tabs with a gradient selected fill, and a round application orb driven by an `orb-radius` token. Recoloring `modern.qss` would still produce flat square tabs and a rectangular application button, so no palette could have produced it.
- **Tonal** changes the surface discipline: tonal elevation steps instead of outlines, outline-free controls, larger radii (8–12px), filled inputs, and a centered pill indicator painted by `SARibbonTabBar`. The indicator is structural data (`SARibbonTabIndicator::Pill`) rather than a QSS border, so a palette alone could not switch it on.

That is also why `SARibbonThemeFamily` and `SARibbonTabIndicator` exist as enums: a theme chooser can group by structure, and the tab bar can ask for the marker style instead of guessing it from a template path.

### Future axes

The family model leaves room for axes that are orthogonal to the current catalogue. These are **not implemented in 3.0** and are listed so the direction is explicit:

1. **Density** — a compact/comfortable scale applied across families, rather than baking tab metrics and margins into each template.
2. **Accent override** — a theme-system-level accent on top of any family. Today only the palette-level route exists: load a palette and call `SARibbonThemePalette::setAccentColor()` before applying it.
3. **More high-contrast palettes** — additional accessible hue pairs beyond yellow, cyan and white, still on the `engineering.qss` structure.
