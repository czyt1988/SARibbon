# WidgetWithRibbon

## Description

Shows how to embed SARibbon into a plain `QWidget` hierarchy without using `SARibbonMainWindow`. This is useful when you need to integrate a ribbon bar into an existing widget-based application or when you want to embed the ribbon in a specific sub-area rather than as the main window chrome.

The top-level `QTabWidget` hosts three `RibbonWidget` instances. Each `RibbonWidget` is still a `SARibbonWidget` with its own `SARibbonBar`, so switching the tab also switches the complete ribbon — different categories, panels, actions, widgets, galleries and icons. That is the point of the example: the ribbon belongs to the tab, not to the window.

## The Three Presets

`RibbonWidget::RibbonPreset` selects the ribbon content. `MainWidget` creates one instance per preset.

| Preset | Tab label | Categories | Panels | Demo highlights |
|--------|-----------|------------|--------|-----------------|
| `TextEditor` | Text | Home, Insert | Clipboard, Font, Paragraph, Tables, Illustrations, Quick Parts (6) | Large cut/copy/paste, `QFontComboBox` + font-size spin box, small bold/italic/underline, alignment actions, bullet list gallery |
| `ImageEditor` | Image | Adjust, Filters | Transform, Light and Color, Presets, Effects (4) | Crop/rotate/flip, brightness/contrast actions with two `QSlider` small widgets, filter-preset gallery with apply/reset |
| `DataAnalysis` | Data | Data, Chart, Report | Source, Transform, Charts, Labels, Export (5) | Data-source combo, import/refresh/filter/sort, chart-type gallery, axis/title toggles, PDF/Excel export and print |

The three layouts have different category counts (2 / 2 / 3), panel counts (6 / 4 / 5) and iconography. `TextEditor` uses the blue icon family, `ImageEditor` the amber family and `DataAnalysis` the teal family; all three share one hand-drawn 32x32 stroke style.

## Key Classes

- `RibbonWidget` — inherits `SARibbonWidget`; one instance per tab, builds a preset-specific ribbon with its own `SARibbonBar`
- `MainWidget` — top-level `QWidget` that owns the tab widget, the three ribbon widgets and the shared theme selector
- `InnerWidget` — text area below each ribbon, receives a feedback line whenever a ribbon action is triggered
- `SARibbonWidget` — the core widget that provides ribbon functionality outside of `SARibbonMainWindow`
- `SARibbonBar` — the actual ribbon bar managed by `SARibbonWidget`

## Action Feedback

Every action is created through `RibbonWidget::createAction()`. Triggering it appends a line to that tab's `InnerWidget`:

```text
[TextEditor] action "Bold" triggered (checked)
[ImageEditor] action "Crop" triggered
[DataAnalysis] action "Import" triggered
```

Checkable actions (bold/italic/underline, alignment, legend and so on) additionally report their new checked state. Slider release and data-source selection also log a line, so the content area demonstrates the relay without spamming on every intermediate value.

Actions, categories, panels and galleries all carry object names prefixed with the preset name (`TextEditor.actionBold`, `ImageEditor.panelTransform`, ...) because the SARibbon customize system identifies entries by object name. The preset prefix keeps the three ribbons from colliding.

## Theme Selector

A single `QComboBox` above the tabs changes the theme of all three ribbons at once (`RibbonWidget::setRibbonTheme()`). It is deliberately **not** duplicated inside each ribbon panel: one selector, one visible state, three independent ribbon bars. The combo starts from the theme the first ribbon resolved, so an OS dark-mode start is reflected correctly.

## Icons

The demo icon set lives under `icon/text/`, `icon/image/` and `icon/data/` and is registered in `icon.qrc` with aliases, so the resource paths are `:/icon/text/cut.svg`, `:/icon/image/crop.svg`, `:/icon/data/chart-bar.svg` and so on. Every icon is a hand-written 32x32 SVG using the same stroke weight and a small palette (ink `#2B3A42`, blue `#2F6FEB`, amber `#E08A2E`, teal `#1F9E8F` plus light fills). The original `action.svg` / `undo.svg` / `redo.svg` icons remain for shared chrome commands.

## Building

```bash
# From the SARibbon build directory
cmake --build . --target WidgetWithRibbon
```

## What to Look For

- Switch between the **Text**, **Image** and **Data** tabs: the ribbon bar is rebuilt from a different preset each time (2 / 2 / 3 tabs, 6 / 4 / 5 panels).
- Click actions in each ribbon: the text area below logs `[PresetName] action "..." triggered`.
- Open the galleries in the Paragraph, Presets and Charts panels: they are real `SARibbonGallery` popups, not just buttons.
- Change the theme combo above the tabs: all three ribbons switch together while each tab keeps its own ribbon content.
- Use this example when you need a ribbon in a dialog, a dock widget, or any non-main-window context.
