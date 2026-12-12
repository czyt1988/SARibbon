# MainWindowExample

## Description

The primary example for SARibbon, and the reference for how the pieces of the library fit together
in a real application shell. It is a complete, themed demo window: ribbon bar, application button
with a Word style backstage, quick access bar, contextual categories, galleries, a parameter grid,
an MDI workspace and a start page — all following the same design language, in light **and** dark.

Start here when you want to see what SARibbon can do, and read `mainwindow.cpp` when you want to see
how a feature is wired.

![MainWindowExample start page, light](../../docs/assets/screenshot/mainwindow-home-light.png)

![MainWindowExample start page, dark](../../docs/assets/screenshot/mainwindow-home-dark.png)

More screenshots: [Design tab](../../docs/assets/screenshot/mainwindow-design-light.png) ·
[Insert tab](../../docs/assets/screenshot/mainwindow-insert-light.png) ·
[contextual tabs](../../docs/assets/screenshot/mainwindow-context-light.png) ·
[backstage](../../docs/assets/screenshot/mainwindow-backstage-dark.png) ·
[theme gallery across all 30 themes](../../docs/assets/screenshot/theme-gallery.png)

## What is on screen

The window is organised like an Office/CAD application rather than like a list of test pages:

| Ribbon tab | Demonstrates |
|------------|--------------|
| **Home** | the commands a document application offers: file, clipboard, font (with `QFontComboBox` in a panel), paragraph, editing; large/medium/small button proportions |
| **Design** | the ribbon itself: the six layout styles as exclusive large buttons, the 30 built-in themes (family-grouped combo + light/dark switch), behaviour switches (word wrap, minimum mode, title icon, application button expansion, centred tabs, RTL), the colour widgets, and the layout inspector toggle |
| **Insert** | button groups, the gallery (themed file-type tiles, add-item option action, widgets inside the gallery popup), arbitrary widgets in a panel, `SARibbonParamGrid`, and the four `QToolButton` popup modes with checkable and disabled states |
| **Contextual** | context category triggers, action enable/disable, checked/hidden actions, icon-only vs text-only vs wrapped-text buttons, panel visibility |
| **Typography** | font widgets and the runtime font size API |
| **MDI** | document sub windows, cascade/tile/close-all, tabbed view, and the maximise controls that move into the ribbon corner |
| **Compress** | panel compression: shrink the window and panels collapse into a single button that re-opens them in a popup |
| **More** | dynamic structure (remove panel, remove/insert category page), application button removal, QSS and customization XML loading, frame border/shadow, runtime language switch |

Two further surfaces complete the shell:

- **Start page** (`HomePage`) — hero card, quick actions, a feature grid that navigates the ribbon,
  and the demo log console. Every demo command reports itself there.
- **Layout inspector** (dock) — edits the ribbon metrics live (title/tab/category/panel heights,
  spacing, icon sizes, button aspect ratio) with a reset button. It is the fastest way to feel how
  the sizing properties interact.

## Light and dark mode

The demo derives everything from the active ribbon theme instead of hardcoding a second palette:

- `AppTheme` (`AppTheme.h`) builds a token table (surfaces, borders, text, accent, status colours)
  from the theme palette plus the application palette, and owns the QSS layer for the chrome around
  the ribbon (start page, workspace tabs, dock, status bar, backstage).
- `AppIcons` (`AppIcons.h`) resolves an icon *name* into the light or the dark icon variant, so a
  theme switch replaces the icon set instead of tinting it.
- `MainWindow::applyThemeChrome()` is the single handler for `ribbonThemeChanged`: it switches the
  icon mode, rebuilds the tokens, installs the palette/stylesheet and refreshes the status bar.

The quick access bar has a one-click light/dark switch; the full 30-theme list is on the **Design**
tab.

## Icon set

Every icon is one hand written SVG design source in `icon/src`, resolved into a light and a dark
colour variant by `tools/gen_example_icons.py` (which also regenerates `resouce.qrc`). The icons are
drawn for this example — no downloaded clip art — on a 24 px grid with a 2.2 px stroke, a shared
silhouette per family, and exactly one solid accent that states what the command does. See
[icon/DESIGN.md](icon/DESIGN.md) for the design language and the per-icon semantic index, and
[icon/README.md](icon/README.md) for the geometry rules, the colour tokens and how to add an icon.

Call sites ask for a name, never a path:

```cpp
QAction* save = createAction(tr("Save"), "file-save");
```

## Application button and backstage

A `SARibbonBar` creates its application button automatically, and the example keeps the default
button. Clicking it opens an Office Word style backstage (`ApplicationWidget`, a
`SARibbonApplicationWidget` subclass) bound with `SARibbonMainWindow::setApplicationWidget()`. The
backstage skeleton (navigation list, page stack, footer) is declared in `ApplicationWidget.ui`; the
navigation entries, template tiles, recent files and printers are filled in code, and every command
is reported through `commandTriggered()` into the log view. The backstage follows the active theme
through `AppTheme::styleSheet()`. `Esc`, the close button or a click on the mask closes it.

## MDI workspace

The centre of the window is a `QTabWidget`: the start page (with the demo log console) and the MDI
workspace. The **MDI** tab creates sub windows and arranges them (cascade, tile, close all) and can
switch the area to tabbed view. Maximizing a sub window moves Qt's minimize/restore/close controls
into the ribbon bar corner; SARibbon paints them with vector glyphs (`SARibbonMdiControlsStyle`) so
they stay sharp on high-DPI screens.

## Capturing screenshots

The example can render itself offscreen, which is what the documentation images are made with. No
window is shown and no desktop is required (`WA_DontShowOnScreen` + `QWidget::grab()`):

```powershell
# All tabs in light and dark, into docs/assets/screenshot
.\scripts\capture-screens.ps1

# The six per-theme ribbon strips linked by the READMEs and the theme guide
.\scripts\capture-theme-strips.ps1

# One window on a specific theme, tab and size
.\build\bin\Release\MainWindowExample.exe --capture-shot out.png --capture-shot-theme 103 --capture-shot-tab 1 --capture-shot-size 1720x940
```

`--capture-shot-theme` takes a `SARibbonTheme` value, `--capture-shot-tab` a ribbon category index,
`--capture-shot-context` also shows the contextual tabs, `--capture-shot-backstage` opens the
application button backstage (the slide-in animation is awaited before the grab), and
`--capture-shot-ribbon` grabs only the ribbon strip (title row, tabs and panels).

The capture scripts verify every shot (exit code plus a fresh, non-empty PNG) and refuse to run
when the executable predates the example/icon sources, so a failed capture can no longer leave the
previous screenshots in place. If the build tree carries a Windows low-integrity label, the
executables may only write inside that tree; the scripts then capture from a copy staged in
`%TEMP%` and warn that the label should be cleared.

The theme contact sheet (one strip per built-in theme) is a separate mode:

```powershell
.\scripts\capture-theme-gallery.ps1     # writes docs/assets/screenshot/theme-gallery.png
```

## Key classes

- `MainWindow` — inherits `SARibbonMainWindow`, builds the whole demo shell
- `HomePage` — the start page and its command routing
- `AppTheme` — design tokens and chrome stylesheet derived from the active theme
- `AppIcons` — theme-aware icon lookup
- `ApplicationWidget` — the Word style backstage
- `SARibbonBar` — the ribbon bar itself, managing categories and layout styles
- `SARibbonCategory` — tab pages that host panels and controls
- `SARibbonPanel` — logical groupings of actions within a category
- `SARibbonGalleryGroup` — gallery with themed thumbnail tiles
- `SARibbonQuickAccessBar` — small toolbar above the ribbon tabs
- `SARibbonActionsManager` — action registration for ribbon customization and persistence
- `SARibbonCustomizeDialog` — dialog allowing users to customize the ribbon layout at runtime

## Building

```bash
# From the SARibbon build directory
cmake --build . --target MainWindowExample
```

## What to look for

Run the executable and explore the ribbon tabs. Click the **File** application button in the top-left
corner to see the Word style backstage. Use the **Design** tab to switch the six layout styles, walk
the 30 themes, or flip the whole window between light and dark. Open the **Contextual** tab and
trigger a context category, which adds temporary tabs to the ribbon. The **Compress** tab shows what
happens to crowded panels when the window gets narrow. The **Customize** action (quick access bar or
**More** tab) opens the dialog that reorganises panels and actions at runtime.
