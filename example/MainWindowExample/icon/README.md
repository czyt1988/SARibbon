# MainWindowExample icon set

One design source per icon, two generated colour variants. The demo ships a single icon language
and switches between a light and a dark copy of it when the ribbon theme changes.

**The design rules live in [DESIGN.md](DESIGN.md)** — grid, stroke weights, colour roles, the shared
silhouettes and the per-icon semantic index. Read it before drawing or changing an icon.

```
icon/
  src/<name>.svg            design sources (24x24, the template thumbnails are 48x64)
  light/<name>.svg          generated: light colour variant
  dark/<name>.svg           generated: dark colour variant
  gallery/src/<name>.svg    gallery tiles (64x64) design sources
  gallery/light|dark/       generated gallery variants
```

`example/MainWindowExample/resouce.qrc` is generated as well: it maps
`:/icons/light/<name>.svg`, `:/icons/dark/<name>.svg`, `:/gallery-icons/light/<name>.svg` and
`:/gallery-icons/dark/<name>.svg`. Never edit the generated folders or the qrc by hand.

The demo loads icons through `AppIcons::icon("<name>")` (see `AppIcons.h`), which picks the variant
for the active mode and caches the result, so call sites never contain a resource path.

## Authoring a new icon

1. Copy the geometry conventions below and write `icon/src/<name>.svg`.
2. Regenerate and look at the result:

```powershell
python tools/gen_example_icons.py
build\icon-preview\Release\iconpreview.exe --dir example\MainWindowExample\icon\light --out .shots\preview\icons-light.png --sizes 16,24,32,48
build\icon-preview\Release\iconpreview.exe --dir example\MainWindowExample\icon\dark  --out .shots\preview\icons-dark.png  --dark --sizes 16,24,32,48
```

3. Use it from the ribbon: `createAction(tr("Save"), "file-save")` (a name, not a path).

`build/icon-preview` is a tiny Qt Svg contact-sheet renderer; it is created by
`tools/gen_example_icons.py`'s repository siblings only for development, so build it once with
CMake if it is missing (see the comment at the top of `build/icon-preview/main.cpp`).

## Geometry

| Property | Value |
|----------|-------|
| Canvas | `viewBox="0 0 24 24"`, `fill="none"` on the root `<svg>` |
| Live area | `3 … 21` |
| Outline stroke | `2.2` |
| Glyph stroke (letters, arrows, check marks) | `2.4` |
| Caps / joins | `stroke-linecap="round"`, `stroke-linejoin="round"` |
| Grid | coordinates on the `0.5` grid, ≥ 3 px between parallel strokes |
| Corner radius | containers `2.0 … 2.6`, small blocks `0.8 … 1.2`, pills `3.4 … 3.6` |
| Filled areas | structural mass is encouraged (window title bar, panel blocks, toggle track); the accent fill is solid |
| Detail budget | ≤ 6 elements; a detail that disappears at 20 px does not belong on the canvas |
| Gallery tiles | `viewBox="0 0 64 64"`, stroke `2.6 … 3.2` |
| Templates | `viewBox="0 0 48 64"`, stroke `2.4` |

The target size is the ribbon: small buttons draw icons at 20 px, large buttons at 32 px. Check a new
icon at 20 px first — it has to be recognisable there, and it has to survive 16 px for menus.

## Colour tokens

The generator replaces these exact colour strings; that is the whole theming mechanism.

| Token | Meaning | Light | Dark |
|-------|---------|-------|------|
| `#26313D` | INK — primary glyph | `#26313D` | `#E4EAF2` |
| `#2F6FEB` | ACC — accent detail, about one per icon | `#2F6FEB` | `#6AA6FF` |
| `#F59E0B` | ACC2 — secondary accent (star / warning) | `#D97706` | `#FBBF24` |
| `#FFFFFF` | ONACC — ink sitting on top of an ACC fill | `#FFFFFF` | `#10161F` |

`#FFFFFF` is reserved for ONACC. In this set it is not used at all: a knockout is a transparent hole
(`fill-rule="evenodd"`), never a white shape, so the icon works on any surface. "Off" states
(`close`, `state-enabled`, `state-disabled`) carry no accent colour on purpose — no action, no blue.

## Style reference

Copy the hand from these sources, they define the family:

`align-left.svg`, `file-save.svg`, `file-open.svg`, `folder-star.svg`, `window-tabbed.svg`,
`settings.svg`, `state-checked.svg`, `theme-dark.svg`, `show-hide-button.svg`, `ribbon-loose-3row.svg`,
`widget-slider.svg`, `app-logo.svg`.

Flat, geometric, slightly rounded — a desktop toolbar icon set, not clip art. The object is drawn in
ink, the single accent states what the command does. The `file-*` icons share one page silhouette and
one floppy; the `folder-*` icons share one folder silhouette; the `window-*` icons share one window
frame; the six `ribbon-*-*row` icons are layout diagrams made of solid panel blocks so the row count
is readable at a glance.
