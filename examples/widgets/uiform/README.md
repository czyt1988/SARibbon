# uiform

## Description

This example builds a complete ribbon window from a Qt Designer `.ui` file. The ribbon is
part of the form, not something created after `setupUi()`: `MainWindow.ui` declares a
promoted `SARibbonBar`, two promoted `SARibbonCategory` tabs, eight promoted
`SARibbonPanel` groups, 23 actions (icon, shortcut, checkable flag), two small widgets and
the tabbed document area.

The point of the example is the split between design time and run time:

- **Declared in `MainWindow.ui`**
  - `ribbonBar` — promoted `SARibbonBar` (header `SARibbonBar.h`, base class `QWidget`; the
    form contains no `QMenuBar` at all)
  - `categoryHome` ("Home") and `categoryInsert` ("Insert") — promoted `SARibbonCategory`
    children of the ribbon bar; the tab title is the category's `windowTitle`
  - `panelFile`, `panelClipboard`, `panelFont`, `panelParagraph`, `panelGallery`,
    `panelHelp`, `panelTable`, `panelInsertObjects` — promoted `SARibbonPanel` children of
    the categories
  - `comboFontFamily` (QComboBox) and `spinFontSize` (QSpinBox) inside `panelFont`
  - 23 `QAction`s in the action editor: new/open/save/save as/print, cut/copy/paste/format
    painter, bold/italic/underline, the three alignments, bullet list, insert table/merge
    cells/insert row, insert picture/chart/link and about. Eight of them are checkable and
    thirteen carry a shortcut.
  - `centralWidget` with a `QTabWidget`: a document page (`QTextEdit`) and a help page that
    explains the workflow
  - the window title, window icon and initial size

- **Wired in `MainWindow.cpp`**
  - `setRibbonBar(ui->ribbonBar)` installs the designed ribbon in the `SARibbonMainWindow`
  - `ribbonBar()->addCategoryPage(ui->categoryHome)` (and `categoryInsert`) registers the
    designed categories
  - `ui->categoryHome->addPanel(ui->panelFile)` (and the other panels) registers the
    designed panels; a panel is only a plain child widget until this call
  - `setPanelName(...)` gives every panel its visible title (a panel property, not a form
    property)
  - `addLargeAction` / `addMediumAction` / `addSmallAction` place the form actions and choose
    their size, and `addSmallWidget` embeds the two designed widgets
  - one `SARibbonGallery` is created in code in `panelGallery`, filled with two
    `SARibbonGalleryGroup`s (Themes, Styles) and connected to the document page, because
    gallery items are generated rather than designed
  - `QActionGroup` makes the three alignment actions exclusive
  - every action is connected to `onActionTriggered()`, which writes the action text and
    `objectName` to the document page and the status bar; the About action opens a
    `QMessageBox`

## Why the ribbon is the first widget of the central layout

`uic` treats *every* plain child of a `QMainWindow` as the central widget and schedules the
previous central widget for deletion. A promoted `SARibbonBar` placed directly under the
`QMainWindow` would therefore be made "central" and then deleted. The form instead declares
the ribbon as the first item of the central widget's layout (which also makes the Designer
preview look like the running window), and `setRibbonBar()` — the supported SARibbon entry
point — re-parents it into the window's menu slot and performs the ribbon window wiring
(system buttons, frameless hit test, theme).

## Icons

`icon/` contains a hand-written 24×24 SVG set (23 action icons plus 8 gallery items) sharing
one palette (`#3A4A5A` ink, `#2D7DD2` blue, `#F2A33A` amber, `#3FA66A` green, `#7B61C9`
violet) and a 1.7 px round stroke. All files are registered in `resource.qrc` under the
`/uiform` prefix, which is what the `.ui` actions reference (`:/uiform/icon/*.svg`).

## Building

```bash
cmake --build . --target uiform
```
