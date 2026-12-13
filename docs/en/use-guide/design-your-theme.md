# Customize Your Theme

- ✅ **Full QSS customization**: Deeply customize all visual elements — colors, borders, fonts — via Qt StyleSheet
- ✅ **Native frame mode**: UseNativeFrame flag enables system border, suited for no-custom-titlebar scenarios
- ✅ **QSS scoping**: QSS is applied via `setStyleSheet()` on SARibbonMainWindow — calling `setRibbonTheme()` after a custom `setStyleSheet()` replaces your custom QSS (see scoping section below)
- ✅ **83 QSS selectors**: Covers every SARibbon component with per-theme availability across all 10 built-in themes (6 templates + 10 palettes)
- ✅ **Built-in theme reference**: `src/SARibbonBar/resource/templates/` provides 6 QSS templates and `src/SARibbonBar/resource/palettes/` provides 10 palette JSON files as modification base
- ✅ **JSON palette customization**: change colors without editing QSS — see [JSON Theme Configuration Guide](./json-theme-config.md) for the full palette schema and examples

## QSS Selector-Component Mapping

When writing custom QSS, you need to understand the selector-to-component hierarchy:

```mermaid
flowchart TD
    A[SARibbonBar] --> B[SARibbonTabBar]
    A --> C[SARibbonCategory]
    A --> D[SARibbonQuickAccessBar]
    A --> E[SARibbonButtonGroupWidget]
    A --> F[SARibbonApplicationButton]
    B --> G["SARibbonTabBar::tab"]
    C --> H[SARibbonPanel]
    C --> I[SARibbonPanelOptionButton]
    H --> J[SARibbonToolButton]
    H --> K[SARibbonGallery]
    J --> L["SARibbonToolButton:hover"]
    J --> M["SARibbonToolButton:pressed"]
    J --> N["SARibbonToolButton:checked"]
```

---

`SARibbon` supports custom styling through QSS (Qt StyleSheet), allowing you to create different Ribbon interface styles. This tutorial uses the **Matlab 2024** Ribbon style as an example to demonstrate how to achieve a similar interface through QSS customization.

!!! example "Tutorial Source Code"
    The source code for this tutorial is located in `example/MatlabUI`

## Matlab 2024 Ribbon Interface Characteristics

The `Matlab 2024` Ribbon interface has these design features:

- Uses native system window frame;
- No custom title bar;
- No Office-style `Application Button`.

We will implement a consistent interface using `SARibbon` based on these characteristics.

![matlab-ribbon-ui](../../assets/screenshot/matlab-ribbon-ui.png)

## Implementation Steps

### 1. Enable Native Window Frame

`SARibbonMainWindow` provides the `SARibbonMainWindowStyleFlag::UseNativeFrame` flag to enable native system frames. Once enabled, `SARibbon` will not draw its own title bar.

!!! warning "Note"
    This flag must be set in the constructor and cannot be changed at runtime.

```c++ hl_lines="3 4"
MainWindow::MainWindow(QWidget* par)
    : SARibbonMainWindow(par,
                         SARibbonMainWindowStyleFlag::UseNativeFrame
                             | SARibbonMainWindowStyleFlag::UseRibbonMenuBar)
{

}
```

### 2. Set Compact Layout

The default `SARibbon` layout includes a title bar, suitable for frameless windows. In native frame mode, the title bar is redundant and a compact layout should be used.

Set `SARibbonBar::RibbonStyleCompactThreeRow` to remove the title bar and use a three-row layout:

```c++ hl_lines="8"
MainWindow::MainWindow(QWidget* par)
    : SARibbonMainWindow(par,
                         SARibbonMainWindowStyleFlag::UseNativeFrame
                             | SARibbonMainWindowStyleFlag::UseRibbonMenuBar)
{
    SARibbonBar* ribbon = ribbonBar();
    // Use compact mode to avoid blank space at the top
    ribbon->setRibbonStyle(SARibbonBar::RibbonStyleCompactThreeRow);
}
```

### 3. Remove Application Button

Matlab 2024 has no `Application Button`. SARibbon creates one by default; pass a `nullptr` to `SARibbonBar::setApplicationButton` to remove it:

```c++ hl_lines="10"
MainWindow::MainWindow(QWidget* par)
    : SARibbonMainWindow(par,
                         SARibbonMainWindowStyleFlag::UseNativeFrame
                             | SARibbonMainWindowStyleFlag::UseRibbonMenuBar)
{
    SARibbonBar* ribbon = ribbonBar();
    ribbon->setRibbonStyle(SARibbonBar::RibbonStyleCompactThreeRow);
    // Remove Application button
    ribbon->setApplicationButton(nullptr);
}
```

After these settings, you get a window like this (some buttons added for visual effect):

![matlab-ui-layout](../../assets/pic/matlab-ui-00.png)

### 4. Adjust Left/Right Margins

`SARibbonBar` has a default 2px left/right padding, but Matlab has none. Set margins to zero:

```c++ hl_lines="8"
MainWindow::MainWindow(QWidget* par)
    : SARibbonMainWindow(par,
                         SARibbonMainWindowStyleFlag::UseNativeFrame
                             | SARibbonMainWindowStyleFlag::UseRibbonMenuBar)
{
    SARibbonBar* ribbon = ribbonBar();
    ...
    ribbon->setContentsMargins(0, 0, 0, 0);
    ...
}
```

### 5. Load Custom QSS Stylesheet

Add a `theme-matlab.qss` file to your project resources, then load and apply it in the `MainWindow` constructor:

```c++ hl_lines="13"
MainWindow::MainWindow(QWidget* par)
    : SARibbonMainWindow(par,
                         SARibbonMainWindowStyleFlag::UseNativeFrame
                             | SARibbonMainWindowStyleFlag::UseRibbonMenuBar)
{
    SARibbonBar* ribbon = ribbonBar();
    ...
    // Load theme from resource file
    QFile file(":/ribbon-theme/theme-matlab.qss");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString qss = QString::fromUtf8(file.readAll());
        // Apply stylesheet after construction completes
        QTimer::singleShot(0, [ this, qss ]() { this->setStyleSheet(qss); });
    }
}
```

!!! warning "Note"
    Line 13 uses `QTimer::singleShot` to defer `setStyleSheet` until after the constructor finishes, ensuring the UI is fully initialized before applying styles.

## SARibbon QSS Styling

For custom `SARibbon` themes, refer to the built-in theme templates located in `src/SARibbonBar/resource/templates/` and palettes in `src/SARibbonBar/resource/palettes/`.

### 1. Define Base Colors

Before writing QSS, determine the primary colors based on the Matlab 2024 interface:

![matlab-ui-color](../../assets/screenshot/matlab-ui-color.png)

| Element | Color |
|---------|-------|
| Tab bar background | `#004076` |
| Category background | `#f5f5f5` |
| Text color | `black` |
| Button default background | `#f5f5f5` |
| Button hover/selected | `#d9d9d9` |

### 2. QSS for SARibbonBar Background

```css
SARibbonBar {
  background-color: #004076;
  border: none;
  color: black;
}
```

### 3. QSS for Category Background

```css
SARibbonCategory {
  background-color: #f5f5f5;
}
```

![matlab-ui-01](../../assets/pic/matlab-ui-01.png)

### 4. QSS for SARibbonToolButton

In `QToolButton::MenuButtonPopup` mode a large button has two hit zones (icon main area + text/arrow menu area), but it is still **painted as one button**: only the hovered zone is highlighted while the other keeps its base state, and the outer border is painted exactly once. A theme therefore only needs the regular `normal/hover/pressed/checked` pseudo states; there is no need (and no way) to style the two parts separately:

- The normal background may match the Category background (e.g. `#f5f5f5`) or be `transparent` — both work, the split seam issue is gone;
- A border set on `:hover`/`:checked` belongs to the whole button and is not drawn twice, one per part;
- The zone highlight automatically reuses the `:hover` background color;
- While hovering, the whole outer frame is repainted with the `:hover` border color on all four sides, so the non-hovered half shows the frame too. A split button therefore looks complete when `:hover` has a visible border color that differs from the hover fill (the built-in themes use the `hover-border` / `border-color` tokens).

```css
SARibbonToolButton {
  border: none;
  color: black;
  background-color: #f5f5f5;
}

SARibbonToolButton:pressed {
  background-color: #d9d9d9;
}

SARibbonToolButton:checked {
  background-color: #d9d9d9;
}

SARibbonToolButton:hover {
  background-color: #d9d9d9;
}
```

![matlab-ui-02](../../assets/pic/matlab-ui-02.png)

### 5. QSS for Tab Bar

```css
SARibbonTabBar {
  background-color: transparent;
}

SARibbonTabBar::tab {
  color: white;
  border: 1px solid transparent;
  background: transparent;
  margin-top: 0px;
  margin-right: 0px;
  margin-left: 5px;
  margin-bottom: 0px;
  min-width: 100px;
}

SARibbonTabBar::tab:selected {
  color: black;
  background: #f5f5f5;
}

SARibbonTabBar::tab:hover:!selected {
    color: white;
    background: transparent;
    border-top:1px solid #f5f5f5;
    border-right:1px solid #f5f5f5;
    border-left:1px solid #f5f5f5;
    border-bottom:1px solid transparent;
}
```

## Final Result

After completing the above settings, you will get a Ribbon interface similar to Matlab 2024, with native frame, compact layout, no Application Button, and unified color style.

![matlab-ui-ribbon-tab.gif](../../assets/pic/matlab-ui-ribbon-tab.gif)

---

Tutorial source code is located in `example/MatlabUI`
