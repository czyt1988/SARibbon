# Theme Integration: Letting the Whole Application Follow (or Ignore) the Ribbon Theme

`setRibbonTheme()` only paints the ribbon itself; dock windows, the MDI workspace, dialogs, menus and ordinary inputs keep using the **application palette**. This page shows how to set a ribbon theme, how to make the rest of the application follow it, how to **disable** that linkage with one global switch, and what to do when the application already owns a stylesheet or palette.

**Features**

- ✅ **One-call linkage**: `SA::applyThemeToApplication(theme)` installs both the theme palette and the non-ribbon QSS layer
- ✅ **Global switch**: `SA::setEnableApplicationTheme(false)` keeps the ribbon theme from touching the application palette and stylesheet (enabled by default, so existing behavior is unchanged)
- ✅ **Separable parts**: `themePalette()` / `themeApplicationStyleSheet()` are pure generators you can merge with your own sheet
- ✅ **Live switching**: connect `ribbonThemeChanged` and docks, MDI documents and dialogs follow every theme change
- ✅ **No side effects beyond styling**: none of these APIs modify application data outside the `SARibbon*` widgets

## 1. Why a Ribbon Theme Does Not Reach Other Windows

`setRibbonTheme()` effectively calls `setStyleSheet()` on the **window hosting the ribbon**. That sheet only applies to the window and its children (`SARibbon*`), so:

| Object | Colors decided by | Follows the ribbon theme |
|--------|-------------------|--------------------------|
| Ribbon title bar, tabs, panels, buttons | The ribbon's own QSS | ✅ Yes |
| Dock contents, MDI sub-windows, dialogs, menus, ordinary inputs | The `QApplication` palette and application QSS | ❌ No (by default) |
| The title bar / system buttons of a `QMdiSubWindow` | The platform QStyle | ❌ Neither palette nor QSS |

Making the second row follow the theme takes two halves, already wrapped by SARibbon:

| Mechanism | Function | Covers |
|-----------|----------|--------|
| `QPalette` | `SA::themePalette(theme)` | Every standard widget that reads palette roles: text, backgrounds, inputs, button text, selection, disabled and inactive states |
| Application QSS | `SA::themeApplicationStyleSheet(theme)` | What the platform style does not take from the palette: `QDockWidget::title`, `QTabBar::tab`, `QMenu`, `QMdiArea`, `QHeaderView`, `QLineEdit`/`QComboBox`/`QSpinBox` and their arrows, dialog `QPushButton`s, and more |
| One-step install | `SA::applyThemeToApplication(theme)` | Sets both of the above on `qApp` |

## 2. Setting the Ribbon Theme First

A ribbon theme is set with `SARibbonMainWindow::setRibbonTheme()` or `SARibbonWidget::setRibbonTheme()`, taking a `SARibbonTheme` value:

```cpp
#include "SARibbonMainWindow.h"

MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
{
    // 8 families, 30 built-in themes; the default is RibbonThemeOffice2021Blue
    setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
}
```

`SARibbonMainWindow` / `SARibbonWidget` emit `ribbonThemeChanged(SARibbonTheme)` on every change — hang all linkage logic on that signal instead of tracking the theme yourself. The full theme list and the system dark-mode auto switch are documented in [Ribbon Themes](./SARibbon-theme.md).

!!! note "Setting a theme in the constructor"
    Some Qt versions do not apply `setRibbonTheme()` fully from a constructor. Use `QTimer::singleShot(0, this, [this]{ setRibbonTheme(...); });` to defer it until the event loop starts; see [Ribbon Themes](./SARibbon-theme.md#dynamic-theme-switching-example).

## 3. The Three Integration Strategies

Decide who owns the application theme first:

```mermaid
flowchart TD
    A[main: create QApplication] --> B{Does the application own a global theme}
    B -->|No, let the whole app follow the ribbon| C[Keep the switch enabled]
    B -->|Yes| D{Should the theme still reach other windows}
    D -->|No, ribbon only| E[Call setEnableApplicationTheme false]
    D -->|Yes, but keep my own styling| F[Merge themePalette and themeApplicationStyleSheet yourself]
    C --> G[On ribbonThemeChanged call applyThemeToApplication]
    E --> H[Windows only call setRibbonTheme]
    F --> I[Rebuild the merged sheet on every theme change]
```

| Scenario | Global switch | Recommended approach |
|----------|---------------|----------------------|
| No application-wide theme; docks and dialogs should follow the ribbon | Enabled by default, no call needed | `applyThemeToApplication(theme)` |
| The application owns a global stylesheet or palette and must not be overwritten | `SA::setEnableApplicationTheme(false)` | Only call `setRibbonTheme()` |
| The application owns a global stylesheet but both should coexist | Leave the default (this strategy does not call `applyThemeToApplication`, so the switch is irrelevant) | Merge yourself: `setStyleSheet(themeApplicationStyleSheet(theme) + ownQss)` |
| The application owns a `QStyle` (a custom theme engine) | Disable the switch | Only call `setRibbonTheme()` |

## 4. Strategy 1: The Whole Application Follows the Theme (Default)

### 4.1 Nothing to do in `main`

The switch is enabled by default. Set it before creating windows (here: keep the default), so `main.cpp` stays trivial:

```cpp
#include "mainwindow.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    MainWindow w;  // a SARibbonMainWindow subclass
    w.show();
    return a.exec();
}
```

### 4.2 Link the application from the main window

Connect `ribbonThemeChanged` in the constructor and apply the current theme once at startup (the default is `RibbonThemeOffice2021Blue`):

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>
#include <QMdiArea>

MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
{
    // ... build the UI ...

    connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, &MainWindow::applyApplicationTheme);
    applyApplicationTheme(ribbonTheme());  // sync once at startup
}

void MainWindow::applyApplicationTheme(SARibbonTheme theme)
{
    // Ribbon-only mode (strategy 2): do nothing
    if (!SA::isEnableApplicationTheme()) {
        return;
    }
    SA::applyThemeToApplication(theme);
    // QMdiArea paints its workspace with its own background brush; neither palette nor QSS repaints it
    if (mMdiArea) {
        mMdiArea->setBackground(QBrush(qApp->palette().color(QPalette::Window)));
    }
}
```

`example/MainWindowExample` uses exactly this pattern; see [Ribbon Themes](./SARibbon-theme.md#theme-overview) for screenshots.

### 4.3 What the extra sheet covers

`themeApplicationStyleSheet()` only contains rules for non-ribbon widgets (window surfaces, status bar, menu bar, dock titles, tabs, the MDI area, menus and tooltips, item views and headers, standard inputs, check boxes, group boxes, dialog buttons). It contains **no `SARibbon*` selectors**, so it never competes with the ribbon's own QSS. Arrow assets follow the theme lightness (`ArrowDown.png` or `ArrowDownDark.png`).

## 5. Strategy 2: Disabling the Linkage (Global Switch)

If the application already has a complete theme of its own (its own palette, its own stylesheet, or a third-party UI framework), and you do not want SARibbon to rewrite them, turn the global switch off **before any window is created in `main`**:

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);

    // Disable "ribbon theme also themes the application" (enabled by default).
    // applyThemeToApplication() becomes a no-op: the qApp palette and stylesheet stay untouched.
    SA::setEnableApplicationTheme(false);

    MainWindow w;  // the window only calls setRibbonTheme(); the ribbon still re-themes normally
    w.show();
    return a.exec();
}
```

Behavior with the switch off:

| Behavior | Switch on (default) | Switch off |
|----------|---------------------|------------|
| `setRibbonTheme()` re-themes the ribbon | ✅ | ✅ |
| `applyThemeToApplication(theme)` | Sets the `qApp` palette + application QSS | Returns immediately, does nothing |
| `SA::themePalette(theme)` | Returns the theme palette | Returns it as well (pure generator, the switch does not apply) |
| `SA::themeApplicationStyleSheet(theme)` | Returns the theme QSS layer | Returns it as well (pure generator) |
| An existing `qApp->palette()` / `qApp->styleSheet()` | Replaced | Left untouched |

Points that are easy to misread:

!!! note "Boundaries of the switch"
    - It is a **process-wide** setting, enabled by default. Calling it before or after creating `QApplication` is fine, but it must happen before the first `applyThemeToApplication()` call
    - It only affects **later** `applyThemeToApplication()` calls; it does **not roll back** a palette or stylesheet that is already installed
    - It does not affect `themePalette()` / `themeApplicationStyleSheet()`: the application can still fetch and merge them (strategy 3)
    - It does not affect explicit `setRibbonTheme()` / `setPalette()` / `setStyleSheet()` calls

`example/MainWindowExample` ships a command-line switch that demonstrates both looks:

```powershell
build\bin\Release\MainWindowExample.exe --ribbon-only
```

## 6. Strategy 3: Coexisting with the Application's Own Styles

The key fact: `applyThemeToApplication()` **replaces** `qApp->styleSheet()` entirely. If the application has a global sheet of its own, do not use it; fetch the two halves and merge them. Put the **theme layer first and your own layer last**, so your rules win when specificity ties.

### 6.1 Keep your global stylesheet

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>

class ThemeBridge : public QObject
{
public:
    ThemeBridge(const QString& applicationQss, QObject* parent = nullptr)
        : QObject(parent), mApplicationQss(applicationQss)
    {
    }

    void apply(SARibbonTheme theme)
    {
        // 1) Palette: widgets not covered by your own sheet still follow the theme
        qApp->setPalette(SA::themePalette(theme));
        // 2) Sheet: theme layer + application layer, application last so it wins on conflicts
        qApp->setStyleSheet(SA::themeApplicationStyleSheet(theme) + QLatin1Char('\n') + mApplicationQss);
    }

private:
    QString mApplicationQss;  ///< the application's own global QSS, reused on every rebuild
};
```

Connect `ThemeBridge::apply` to `ribbonThemeChanged` (and call it once at startup, as in strategy 1). Every switch rebuilds the whole sheet, so `mApplicationQss` must be one complete, self-consistent string — not leftovers from a previous `qApp->styleSheet()`.

### 6.2 Keep your own palette, borrow only the QSS layer

If the application maintains its own `QPalette` (for example its own light/dark handling) and only wants docks, tabs and menus to follow the ribbon:

```cpp
void MainWindow::applyApplicationTheme(SARibbonTheme theme)
{
    // Do not call qApp->setPalette(): the application keeps its own palette
    qApp->setStyleSheet(SA::themeApplicationStyleSheet(theme) + QLatin1Char('\n') + mApplicationQss);
}
```

!!! warning "Preconditions"
    `themeApplicationStyleSheet()` contains hard-coded theme colors, so the widgets it covers (dock titles, tabs, menus, the MDI area, standard inputs) will show theme colors while uncovered widgets (`QLabel`, plain `QPushButton`, custom widgets) keep your palette. Two palettes side by side can look inconsistent; prefer 6.1, or disable the linkage entirely (strategy 2).

### 6.3 Keep the ribbon out of application styling entirely

When a third-party framework (Fusion skins, a custom QStyle, a QML shell) owns the application theme, use strategy 2:

```cpp
SA::setEnableApplicationTheme(false);
```

Keep only `setRibbonTheme()` (plus your own QSS overlay logic) in the window — no application-wide side effects at all.

### 6.4 Quick selection table

| What the application already has | Recommendation |
|----------------------------------|----------------|
| Only per-window `setStyleSheet()` (window-level QSS) | Strategy 1: application QSS and window QSS coexist, window-level wins |
| `qApp->setStyleSheet()` global sheet | Strategy 3.1: merge instead of replace |
| `qApp->setPalette()` custom palette | Strategy 3.1 (switch both) or 3.2 (QSS layer only); use strategy 2 when they clash visibly |
| A custom `QStyle` / third-party skin framework | Strategy 2: disable the linkage |
| A user-defined theme `RibbonThemeUserDefine` | All three functions are no-ops; the application owns its palette and sheet |

## 7. Live Switching and "Restoring"

`ribbonThemeChanged` is emitted after every `setRibbonTheme()`, so all strategies support live switching. To restore the application's original look later (for example a "follow the system" mode), capture the state at startup:

```cpp
// At startup
const QPalette originalPalette = qApp->palette();
const QString originalStyleSheet = qApp->styleSheet();

// To restore
SA::setEnableApplicationTheme(false);     // stop SARibbon from rewriting again
qApp->setPalette(originalPalette);
qApp->setStyleSheet(originalStyleSheet);
```

`qApp->setPalette()` only affects widgets that never had a palette of their own; windows that called `setPalette()` individually keep theirs and must be handled separately.

## 8. Palette Mapping

`themePalette()` translates the theme palette JSON into `QPalette` roles:

| Palette token | QPalette role |
|---------------|---------------|
| `content-bg` | `Window`, `Button` |
| `text-color` | `WindowText`, `Text`, `ButtonText` |
| `input-bg` | `Base` |
| `selection-bg` | `Highlight` (with a readable `selection-text` foreground) |
| `menu-border` / `border-color` | Frame roles |
| Theme lightness | `Disabled` / `Inactive` groups are generated too, so disabled controls and unfocused windows do not fall back to the platform's light palette |

## 9. Common Pitfalls

!!! warning "QMdiSubWindow title bars"
    The title bar and the minimize/restore/close buttons of a `QMdiSubWindow` are drawn by the platform QStyle and ignore **both QSS and QPalette**. The linkage covers the workspace surface, sub-window contents and dock windows; if the frame itself must follow the theme, switch to a palette-driven QStyle such as Fusion:

    ```cpp
    #include <QStyleFactory>
    QApplication::setStyle(QStyleFactory::create("Fusion"));  // before creating windows
    ```

    With Fusion, `QMdiSubWindow` takes the palette at construction time: after a live theme switch, existing sub-window title bars may keep their old colors until the sub-window is recreated or the application restarts. Call `SA::applyThemeToApplication(initialTheme)` before constructing the main window if that matters.

!!! warning "An application stylesheet affects every widget"
    `qApp->setStyleSheet()` wins over the platform style but loses to a widget's own `setStyleSheet()`. Once set, every window recomputes its style — an expensive operation. Theme switches are rare, so this is acceptable, but never call it from paint/scroll hot paths.

!!! note "User-defined themes"
    `RibbonThemeUserDefine` has no built-in palette JSON: `themePalette()` returns the platform default palette, `themeApplicationStyleSheet()` returns an empty string and `applyThemeToApplication()` does nothing. The application-level style of a custom theme is the application's responsibility (see [Customize Your Theme](./design-your-theme.md) and [JSON Theme Configuration](./json-theme-config.md)).

## 10. API Summary

| API | Header | Description |
|-----|--------|-------------|
| `SA::applyThemeToApplication(theme)` | `SARibbonThemeManager.h` | Installs the `qApp` palette + non-ribbon QSS layer in one call; gated by the global switch |
| `SA::setEnableApplicationTheme(bool)` | `SARibbonThemeManager.h` | Global switch, `true` by default; `false` makes the theme affect the ribbon only |
| `SA::isEnableApplicationTheme()` | `SARibbonThemeManager.h` | Queries the switch; useful to early-return from application-specific linkage code |
| `SA::themePalette(theme)` | `SARibbonThemeManager.h` | Builds the matching `QPalette` (pure function) |
| `SA::themeApplicationStyleSheet(theme)` | `SARibbonThemeManager.h` | Builds the non-ribbon QSS layer (pure function, mergeable) |
| `ribbonThemeChanged(SARibbonTheme)` | `SARibbonMainWindow` / `SARibbonWidget` | Theme-change signal; connect all linkage logic here |
| `SARibbonGallery::setDarkSurface(bool)` | `SARibbonGallery.h` | Manually switch the gallery paging glyphs (the theme engine calls it automatically) |

## 11. See Also

- [Ribbon Themes](./SARibbon-theme.md): all built-in themes, family table, live switching
- [Customize Your Theme](./design-your-theme.md): write a fully custom QSS theme
- [JSON Theme Configuration](./json-theme-config.md): palette JSON fields and derivation rules
- Example: `example/MainWindowExample` (linkage on by default, `--ribbon-only` shows the switch off)
