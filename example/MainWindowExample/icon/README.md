# MainWindowExample icon set

One design source per icon, two generated colour variants. The demo ships a single icon language
and switches between a light and a dark copy of it when the ribbon theme changes.

**The design rules live in [DESIGN.md](DESIGN.md)** — grid, colour roles, the shared silhouettes
and the per-icon semantic index. Read it before drawing or changing an icon.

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

1. Read DESIGN.md, copy a shared skeleton from §5 and write `icon/src/<name>.svg`.
2. Check it and look at it:

```powershell
python tools/lint_example_icons.py --names my-icon
python tools/preview_example_icons.py --names my-icon --out .shots/my-icon --mode both --zoom 4
```

3. Regenerate the variants and use it from the ribbon: `createAction(tr("Save"), "file-save")`
   (a name, not a path).

```powershell
python tools/gen_example_icons.py
python tools/gen_example_icons.py --check
```

`tools/lint_example_icons.py` and `tools/preview_example_icons.py` need PySide6 or PyQt6; the preview
renders with Qt's own `QSvgRenderer`, so the sheet shows exactly what the ribbon paints.

## Geometry

| Property | Value |
|----------|-------|
| Canvas | `viewBox="0 0 24 24"`, `fill="none"` on the root `<svg>`, no `width`/`height` |
| Live area | `1.5 … 22.5`; a badge may reach `23.5` |
| Smallest solid block | 2 x 2 units |
| Stroke | `>= 2.0` (text lines, arrows, check marks), round caps and joins |
| Corner radius | bodies `2 … 3`, detail blocks `0.8 … 1.4`, badge circle `6.5` |
| Grid | coordinates on the `0.5` grid, line centre spacing >= 3.5 |
| Detail budget | <= 9 primitives; a detail that disappears at 20 px does not belong on the canvas |
| Gallery tiles | `viewBox="0 0 64 64"`, smallest feature 5 |
| Templates | `viewBox="0 0 48 64"`, smallest feature 4 |

The target size is the ribbon: small buttons draw icons at 20 px, large buttons at 32 px, menus and
the quick access bar at 16 px. Check a new icon at 20 px first.

## Colour tokens

The generator replaces these exact colour strings; that is the whole theming mechanism.

| Token | Meaning | Light | Dark |
|-------|---------|-------|------|
| `#1F2A37` | INK — glyphs, outlines, dark details | `#1F2A37` | `#E7EDF6` |
| `#36414F` | SLATE — large neutral masses | `#36414F` | `#8EA0BA` |
| `#FFFFFF` | PAPER — knockouts on a fill, small labels | `#FFFFFF` | `#E9EEF6` |
| `#B9C6D8` | MIST — neutral secondary fill | `#B9C6D8` | `#8FA3C2` |
| `#D6E4FF` | SKY — page / card tint | `#D6E4FF` | `#3F5B8C` |
| `#2F6FED` | BLUE — primary accent | `#2F6FED` | `#4C8DF6` |
| `#1B4BC4` | NAVY — blue shade | `#1B4BC4` | `#2B58C9` |
| `#F7A928` | AMBER — folders, highlights, stars | `#F7A928` | `#FBBF24` |
| `#DC7F0A` | AMBERD — amber shade | `#DC7F0A` | `#C77D12` |
| `#1FA75A` | GREEN — add / ok | `#1FA75A` | `#1FA75A` |
| `#E5484D` | RED — remove / close | `#E5484D` | `#EF4444` |

## Style reference

Copy the hand from these sources, they define the family:

`file-new.svg`, `file-open.svg`, `file-save.svg`, `file-save-as.svg`, `file-print.svg`,
`folder-checkmark.svg`, `folder-cog.svg`, `folder-star.svg`, `copy.svg`, `paste.svg`, `cut.svg`,
`search.svg`.

Flat, solid, colourful — a desktop toolbar icon set, not clip art. The object is a filled shape in
its own colour, the action is a badge or an arrow in the verb colour. The `file-*` icons share one
page silhouette and one floppy; the `folder-*` icons share one folder silhouette; the `window-*`
icons share one window frame; the six `ribbon-*-*row` icons are layout diagrams made of solid panel
blocks so the row count is readable at a glance.
