# Panel Compression

When the ribbon is too narrow to show every panel, SARibbon (by default) uses **panel compression**: a panel that
does not fit is replaced by one large button showing the panel icon and name. Clicking that button opens the original
panel in a popup below the button. This matches Microsoft Office, MFC Ribbon and WPF Ribbon; horizontal scrolling is
only used as a fallback when even fully compressed panels do not fit.

## 1. Enabling and disabling

Compression is enabled by default. It can be turned off globally, or opted out per panel:

```cpp
SARibbonBar* ribbon = ribbonBar();

// Global switch, enabled by default
ribbon->setPanelCompressionEnabled(true);
bool enabled = ribbon->isPanelCompressionEnabled();

SARibbonPanel* panel = category->addPanel(tr("Editing"));
// Exclude this panel from compression; it stays fully visible and participates in scrolling
panel->setCanCompress(false);
```

`SARibbonBar` and `SARibbonCategory` forward the setting to `SARibbonCategoryLayout`, which performs the actual
layout decision. When a `SARibbonCategory` is used on its own (without a `SARibbonBar`), call
`category->setPanelCompressionEnabled(bool)` directly.

## 2. Panel icon

The compressed button shows the panel icon. The icon is set with `SARibbonPanel::setPanelIcon()` and is hidden while
the panel is expanded:

```cpp
panel->setPanelIcon(QIcon(":/icons/clipboard.svg"));
```

When no icon is set, `SARibbonPanel::effectivePanelIcon()` falls back to the icon of the first large button and then
to the first action that has an icon, so existing panels never collapse into an empty button.

## 3. Compression order

The default order is **right to left**: the last panel is compressed first and expanded last, matching Office/WPF.

Panels that should be compressed first can be listed explicitly:

```cpp
category->setPanelCollapseOrder({ category->panelByName(tr("Clipboard")),
                                  category->panelByName(tr("Font")) });
```

Listed panels are compressed in the given order; the remaining panels follow from right to left. Panels that are not
part of the category are ignored.

## 4. Interaction

- The compressed representation is a **Large Button**: icon on top, panel name below, with a small drop-down
  indicator in the lower corner.
- Clicking it opens the panel in a popup below the button. The popup hosts the original panel, so combo boxes,
  galleries and other custom widgets keep working exactly as in the ribbon.
- The popup closes when an action inside the panel is triggered, when `Esc` is pressed or when the user clicks
  outside it. Switching category tabs or entering ribbon minimum mode also closes it.
- When the ribbon becomes wide enough again, the button disappears and the panel expands back.

## 5. Compression versus scrolling

Compression is always preferred over scrolling: scroll buttons appear only after every compressible panel has been
compressed and the content still does not fit. A panel whose compressed button is not narrower than the panel itself
is treated as non-compressible, so compression never makes the ribbon wider.

## 6. Theme and style

Built-in themes style the popup through QSS. Every theme template contains:

```css
SARibbonPanelPopup {
    background-color: {{content-bg}};
    border: 1px solid {{border-color}};
}
```

Custom themes that replace the style sheet of `SARibbonWidget` should add the same `SARibbonPanelPopup` rule;
otherwise the popup falls back to painting with `QPalette::Window`.

## 7. Complete example

```cpp
SARibbonCategory* category = ribbonBar()->addCategoryPage(tr("Home"));

SARibbonPanel* panel = category->addPanel(tr("Clipboard"));
panel->setPanelIcon(QIcon(":/icons/clipboard.svg"));
panel->addLargeAction(actionPaste);
panel->addLargeAction(actionCopy);
panel->addLargeAction(actionCut);

// Compression is on by default: shrink the window to see the panel collapse into a button
```

The **Compress** tab of `examples/widgets/MainWindowExample` is a runnable demo: shrink the window to watch panels compress,
click a compressed button to open the popup, and use the checkable `Panel compression` action in the first panel to
toggle the feature at runtime.
