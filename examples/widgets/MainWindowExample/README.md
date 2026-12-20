# MainWindowExample

## Description

The primary example for SARibbon. Demonstrates the complete feature set of the Ribbon UI in a single application. This is the best starting point for developers new to SARibbon.

The example shows a full-featured main window with ribbon bar, application button, quick access toolbar, contextual categories, gallery widgets, an MDI workspace and a text editing area. It covers all six ribbon layout styles, theme switching, ribbon customization via dialog, action persistence, and RTL support.

## Application button and backstage

Since 3.0 a `SARibbonBar` does **not** create an application button by default: an empty button
in the title row only looks like a defect. The example opts in explicitly by creating a
`SARibbonApplicationButton` and installing it with `SARibbonBar::setApplicationButton()`.

The button opens an Office Word style backstage (`ApplicationWidget`, a
`SARibbonApplicationWidget` subclass) that is bound with
`SARibbonMainWindow::setApplicationWidget()`. The backstage skeleton (navigation list, page
stack, footer) is declared in `ApplicationWidget.ui`; the navigation entries, template tiles,
recent files and printers are filled in code, and every command is reported through
`commandTriggered()` into the log view. `Esc`, the close button or a click on the mask closes it.

## MDI workspace

The MDI demo that used to live in the separate `MdiAreaWindowExample` is folded into this
example: the central area is a `QTabWidget` with the "Ribbon demo" log view and an "MDI
workspace" page. The "MDI" category creates sub windows and arranges them (cascade, tile, close
all) and can switch the area to tabbed view. Maximizing a sub window moves Qt's
minimize/restore/close controls into the ribbon bar corner; SARibbon paints them with vector
glyphs (`SARibbonMdiControlsStyle`) so they stay sharp on high-DPI screens.

## Key Tips (Alt keyboard navigation)

The example assigns Key Tips to all ribbon tabs, the application button and a few commands:
tap and release **Alt** alone to show the badges, then press `F` for the application button
(backstage), `H` for Home, `S` for Save, `R` for Hide ribbon and `W` for Word wrap. Quick access
bar buttons are numbered automatically (`1`, `2`, ...); press the number directly after the
badges appear. `Esc` goes back one scope or leaves the mode, `Backspace` edits a prefix, and
`Alt` cancels the mode. Direct combinations such as `Alt+H` and `Alt+S` work while the window is
active. The search field in the quick access bar keeps focus when Key Tips are cancelled.

The wiring is ordinary public API: `category->setKeyTip("H")`,
`bar->setApplicationButtonKeyTip("F")` and `bar->setActionKeyTip(action, "S")` (see
`MainWindow::initUI()`, `createRibbonApplicationButton()` and `createCategoryMain()`). See the
[Key Tips guide](../../../docs/en/use-guide/key-tips.md) for the full behaviour and limits.

## Theme gallery

The example can render every built-in theme into one stacked PNG, which is handy for
reviews, docs and regression checks:

```powershell
# From the repository root (builds the example if needed, writes docs/assets/screenshot/theme-gallery.png)
.\scripts\capture-theme-gallery.ps1
```

Or call the executable directly:

```powershell
MainWindowExample.exe --capture-themes out\themes.png --capture-width 1600
```

Each row uses the same window geometry and differs only by theme, so the output is a
fair visual comparison across all eight theme families. `--capture-themes` exits
without entering the event loop.

## Key Classes

- `MainWindow` — inherits `SARibbonMainWindow`, demonstrates comprehensive ribbon integration
- `ApplicationWidget` — Office Word style backstage shown when clicking the top-left button
- `SARibbonBar` — the ribbon bar itself, managing categories and layout styles
- `SARibbonCategory` — tab pages that host panels and controls
- `SARibbonPanel` — logical groupings of actions within a category
- `SARibbonGalleryGroup` — style gallery with thumbnail items
- `SARibbonQuickAccessBar` — small toolbar above the ribbon tabs
- `SARibbonActionsManager` — action registration for ribbon customization and persistence
- `SARibbonCustomizeDialog` — dialog allowing users to customize ribbon layout at runtime

## Building

```bash
# From the SARibbon build directory
cmake --build . --target MainWindowExample
```

## What to Look For

Run the executable and explore the ribbon tabs. Click the application button in the top-left corner to see the custom menu. Use the "Style" panel to switch between six layout styles (Loose/Compact, 1-3 rows). Try the theme dropdown to switch between the twenty-three built-in themes grouped by family (Modern, Engineering, High Contrast, Windows 7, Office 2013, Office 2016, Classic and Tonal). Contextual categories appear when triggered from the ribbon. The "Customize" action opens a dialog to reorganize panels and actions.
