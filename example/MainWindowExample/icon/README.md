# MainWindowExample icon set

One design source per icon, two generated colour variants. The demo ships a single icon language
and switches between a light and a dark copy of it when the ribbon theme changes.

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
| Live area | `2.5 … 21.5` |
| Outline stroke | `1.75` |
| Glyph stroke (letters, arrows) | `1.9 … 2.2` |
| Caps / joins | `stroke-linecap="round"`, `stroke-linejoin="round"` |
| Grid | coordinates on the `0.5` grid, ≥ 3 px between parallel strokes |
| Filled areas | encouraged for the accent detail, strokes carry the silhouette |
| Gallery tiles | `viewBox="0 0 64 64"`, stroke `3.2 … 3.6` |
| Templates | `viewBox="0 0 48 64"` |

An icon has to read at 16 px. If a detail disappears at 16 px it does not belong on the 24 px
canvas (the only exception is `app-logo`, which is a logo mark, not a command).

## Colour tokens

The generator replaces these exact colour strings; that is the whole theming mechanism.

| Token | Meaning | Light | Dark |
|-------|---------|-------|------|
| `#26313D` | INK — primary glyph | `#26313D` | `#E4EAF2` |
| `#2F6FEB` | ACC — accent detail, about one per icon | `#2F6FEB` | `#6AA6FF` |
| `#F59E0B` | ACC2 — secondary accent (star / warning) | `#D97706` | `#FBBF24` |
| `#FFFFFF` | ONACC — ink sitting on top of an ACC fill | `#FFFFFF` | `#10161F` |

`#FFFFFF` is reserved for ONACC. For a knockout use a transparent hole (`fill-rule="evenodd"`),
never a white shape, so the icon works on any surface.

## Style reference

Copy the hand from these sources, they define the family:

`align-left.svg`, `bold.svg`, `italic.svg`, `file-save.svg`, `theme-light.svg`, `theme-dark.svg`,
`undo.svg`, `redo.svg`, `window-cascade.svg`, `app-logo.svg`.

Flat, geometric, slightly rounded — Office 365 / AutoCAD toolbar icons, not clip art. One accent
detail per icon. The `file-*` icons share one page silhouette; the `window-*` icons share one
window frame; the six `ribbon-*-*row` icons are layout diagrams made of filled panel blocks so they
stay distinguishable at 16 px.
