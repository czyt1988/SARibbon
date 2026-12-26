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

Every visible ribbon tab has a complete command layer: **all 102 real Ribbon command buttons on
the 11 pages carry a non-empty Key Tip mapping, and 101 badges are shown** (101 distinct actions;
`set text` is one shared action placed on two buttons, so only its first position keeps the `ST`
badge and the resolver logs the duplicate; see [Coverage audit](#coverage-audit)). This includes
the 13 buttons inside panel-hosted `SARibbonButtonRow`s and the commands of the two context
categories. The only page without command candidates is Color, which only has
`SARibbonColorToolButton`s (see [Not covered by Key Tips](#not-covered-by-key-tips)). The example
is meant to be the manual test bed for the whole feature; `--audit-keytips` checks the table,
the dynamic pages and the actual overlay badges (see [Coverage audit](#coverage-audit)).

### Try it in 30 seconds

1. Launch the example and make the window wide (see [Narrow windows and panel compression](#narrow-windows-and-panel-compression); the audit starts at 4200×1600 and widens itself when the platform needs more room).
2. Tap and release **Alt** alone. Root badges appear: `F` on the application button, the tab
   letters, `A`/`V` on the accessory bar and `G`/`W` on the two title-bar buttons; the quick
   access buttons are numbered `1`–`8`.
3. Press **H** for Main, then press **S** to run Save. The log shows `[key tips] closed`,
   `[command] objectName="Save" text="Save"` and `save action clicked`.
4. Try a two-letter command: `Alt` → **H** → **T** → **I** (show title icon), or `Alt` → **O** →
   **A** → **R** (Align Right in the Other page's button row). The first key only narrows the
   badges (`T` leaves `TI`, `T1`, `T2`); the second key completes the label and runs the command.
5. Try a menu button: `Alt` → **H** → **M** → **P** (Menu Button Popup). The menu opens without
   triggering the button's main action; the log gains a `[menu] ... opened` line and no
   `[command]` line for "Menu Button Popup".
6. Show a context category first: `Alt` → **H** → **C** (show Context; `C1`/`C2` on Other work
   too). The `L`/`T`/`K`/`Q` tabs now exist. Try a disabled command: `Alt` → **L** → **D**
   (Disable). The badge is drawn muted, the command beeps, does nothing, and Key Tips stays in
   the same scope.
7. Press **Esc** to clear a prefix, then to go back to the root, then to leave; **Backspace**
   removes the last typed character; **Alt** cancels immediately; any unmatched key exits and is
   forwarded to the focused control. Direct combinations such as `Alt+H` (open Main) and
   `Alt+1` (first QAT command) work too; `S` only exists in the Main command scope, so Save is
   `Alt` → **H** → **S** rather than `Alt+S` at the root.

See the [Key Tips guide](../../../docs/en/use-guide/key-tips.md) for the complete input rules
(prefix narrowing, Backspace/Esc/Alt, direct entry, menus, focus and IME behaviour).

### Root layer

Tabs and the application button carry their labels from creation (`setKeyTip` /
`setApplicationButtonKeyTip`); the accessory bar and the custom title-bar buttons are assigned by
`MainWindow::configureRootKeyTips()` through `setActionKeyTip`. The root scope is prefix-free and
uses letters only, so the quick access bar keeps its automatic numbers.

| Badge | Target | Notes |
|-------|--------|-------|
| `F` | Application button | Opens the backstage once (same entry point as a mouse click) |
| `H` | Main | |
| `O` | Other | |
| `D` | Delete | |
| `Z` | Size (example long category) | |
| `C` | Color | Switches to Color; that page has no Key Tip candidates, so the badge layer closes |
| `M` | MDI | |
| `P` | Compress | |
| `L` | context1 Page1 | Visible only while context category 1 is shown |
| `T` | context1 Page2 | Visible only while context category 1 is shown |
| `K` | context2 Page1 | Visible only while context category 2 is shown |
| `Q` | context2 Page2 | Visible only while context category 2 is shown |
| `A` | Accessory bar: help | Opens the About message box |
| `V` | Accessory bar: Visible | Checkable; hides/shows the actions registered in the actions manager (QAT buttons can disappear and renumber until toggled back) |
| `G` | Title bar: Login | Logs `Login triggered` |
| `W` | Title bar: help | Opens the About message box |
| `1`–`8` | Quick access bar, automatic numbers | See below |

Quick access numbers are assigned in toolbar order; the default entries are:

| Number | Quick access entry |
|--------|--------------------|
| `1` | save (`save-quickbar`, no dedicated slot; only the `[command]` log line) |
| `2` | undo |
| `3` | redo |
| `4` | Presentation File 1 (opens its menu) |
| `5` | Presentation File 2 (opens its menu) |
| `6` | customize (opens the customization dialog) |
| `7` | customize and save |
| `8` | customize and save with apply |

The numbers are recomputed by the bar whenever the quick access bar changes, so customizing the
QAT or hiding its actions (`V`) can change this mapping. Explicit root labels never use digits, so
automatic numbering always starts at `1`. Removing the application button with `RB` (`Other`)
also removes the root `F` badge; pressing `RB` again restores both the button and `F`.
Context category 1 is shown/recreated with `C` (Main) or `C1` (Other) and destroyed with `X`;
after `X` the checkable show actions are unchecked, so one press of `C`/`C1` recreates and shows
the category again. Context category 2
is toggled with `C1`/`C2` (Other). The `L`/`T` and `K`/`Q` tabs only exist while their context is
shown. Note that `C1` is the Other-page command "Context Category 1", while `C1` in the `K` tab
is context2's command "Context 2 command 1": labels are scoped to their layer.

### Page command maps

Labels are 1–3 ASCII letters or digits, case-insensitive, and prefix-free inside one page
scope: once a page is open, typing the first character of a multi-letter label hides every badge
that does not start with that character (badges always keep showing the full label). A single
letter runs immediately, so no other label in the same page may start with it. The tables below
are the human-readable map; `--audit-keytips` prints the same map with the exact `QAction`
objectNames and panel positions.

#### Main — tab `H` (21 buttons)

| Badge | Command | Panel / notes |
|-------|---------|---------------|
| `S` | Save | ribbon style; also `Ctrl+S` |
| `HR` | hide ribbon | ribbon style; toggles minimum mode |
| `HB` | show/hide button | ribbon style; checkable, toggles the built-in minimum-mode button |
| `W` | word wrap | ribbon style; checkable |
| `TI` | show title icon | ribbon style; checkable |
| `AE` | App Btn Expand | ribbon style; checkable |
| `RT` | Switch to RTL | ribbon style |
| `T1` | test 1 | sa ribbon toolbutton style; menu button (shared demo menu) |
| `T2` | test 2 | sa ribbon toolbutton style; menu button |
| `DP` | Delayed Popup | sa ribbon toolbutton style; menu button |
| `MP` | Menu Button Popup | sa ribbon toolbutton style; menu button |
| `IP` | Instant Popup | sa ribbon toolbutton style; menu button |
| `DC` | Delayed Popup checkable | sa ribbon toolbutton style; menu button, checkable |
| `MC` | Menu Button Popup checkable | sa ribbon toolbutton style; menu button, checkable |
| `DA` | disable action | sa ribbon toolbutton style; disabled by default and has a menu: muted badge, beeps and stays |
| `C` | show Context | panel 2; checkable, shows context category 1 |
| `X` | delete Context | panel 2; destroys context category 1 (press `C` to recreate it) |
| `DW` | Word Wrap (plain demo) | panel 2; logs the manual-wrap demo text |
| `MW` | Word Wrap (with menu) | panel 2; menu button |
| `OI` | ToolButtonIconOnly | panel 2; icon-only button |
| `OT` | ToolButtonTextOnly | panel 2; text-only button |

#### Other — tab `O` (17 buttons, 7 of them in panel button rows)

| Badge | Command | Panel / notes |
|-------|---------|---------------|
| `DM` | Decrease Margin | panel one; `SARibbonButtonRow` button |
| `DI` | Decrease Indent | panel one; row button |
| `WL` | Wrap Image Left | panel one; row button |
| `WR` | Wrap Image Right | panel one; row button |
| `AR` | Align Right | panel one; row button |
| `AL` | Align Left | panel one; row button |
| `AC` | Align Center | panel one; row button |
| `RB` | remove application button | panel two; checkable, removes/restores `F` |
| `LT` | show very long text in a button,balabalabala etc | panel two |
| `U` | use qss | style; opens the QSS file chooser |
| `LX` | load customize from xml file | style; opens the customize XML file chooser |
| `FB` | window frame border | style; checkable |
| `FS` | window frame shadow | style; checkable |
| `NB` | window normal button | style; checkable |
| `CT` | change text (显示为英文 / show in chinese) | UTF-8 panel; checkable caption demo |
| `C1` | Context Category 1 | Context Category panel; checkable, shows/hides context category 1 |
| `C2` | Context Category 2 | Context Category panel; checkable, shows/hides context category 2 |

#### Delete — tab `D` (5 static buttons + dynamic inserted panels)

| Badge | Command | Panel / notes |
|-------|---------|---------------|
| `RP` | remove panel | panel 1; removes panel 2 and disables itself |
| `RC` | remove this category | panel 2; removes the whole Delete page |
| `A0` | insert at 0 | insert panel test |
| `AE` | insert at end | insert panel test |
| `AN` | insert at -1 | insert panel test |

Each of the three insert actions adds a new panel whose single command button gets the next
free dynamic label: `I1`, `I2`, … `I9`, `IA` … `IZ`, `I0`, `J1`, … (two characters, first character
`I`–`Z` skipping the static `A`/`R`, second character `1`–`9`, `A`–`Z`, `0`; the space holds 612
inserted panels). The sequence is global, so the first insert action you trigger gets `I1`
regardless of which of `A0`/`AE`/`AN` it was. The dynamic action also gets a unique objectName
(`insertedAtStartActionN` / `insertedAtEndActionN` / `insertedAtNegativeOneActionN`) and is
covered by the audit (four inserts → `I1`–`I4`, Delete page 5 → 9 buttons, no conflicts).

#### Size — tab `Z` (9 buttons, 6 of them in a panel button row)

| Badge | Command | Panel / notes |
|-------|---------|---------------|
| `LG` | Larger | Font; grows the font |
| `SM` | Smaller | Font; shrinks the font |
| `B` | Bold | Font; `SARibbonButtonRow` button |
| `I` | Italic | Font; row button |
| `AL` | left alignment | Font; row button |
| `AC` | center alignment | Font; row button |
| `AR` | right alignment | Font; row button |
| `AJ` | line up on both sides | Font; row button |
| `FT` | Larger Font Text | Font Size panel |

#### Color — tab `C` (0 Key Tip commands)

The page contains six `SARibbonColorToolButton` widgets (color pickers/palettes). The Key Tips
collector deliberately excludes `SARibbonColorToolButton` and custom widgets, so this page has no
candidates: pressing `C` switches to the Color page and immediately leaves Key Tips. This is a
known collector limitation, not a missing mapping.

#### MDI — tab `M` (4 buttons)

| Badge | Command | Panel |
|-------|---------|-------|
| `NW` | New Window | Windows |
| `CA` | Close All | Windows |
| `CS` | Cascade | Layout |
| `TL` | Tile | Layout |

The "Workspace" panel is a `QCheckBox` ("Tabbed view"), not a command button.

#### Compress — tab `P` (11 buttons)

| Badge | Command | Panel |
|-------|---------|-------|
| `CA` | Clipboard A | Clipboard |
| `CB` | Clipboard B | Clipboard |
| `PC` | Panel compression | Clipboard; checkable, toggles the panel-compression feature |
| `FA` | Font A | Font |
| `FB` | Font B | Font |
| `PA` | Paragraph A | Paragraph |
| `PB` | Paragraph B | Paragraph |
| `EA` | Editing A | Editing |
| `EB` | Editing B | Editing |
| `VA` | View A | View |
| `VB` | View B | View |

#### Context category 1, Page1 — tab `L` (12 buttons, 11 labels)

| Badge | Command | Panel / notes |
|-------|---------|---------------|
| `HA` | hide action | show and hide test; checkable, hides a group of actions (`W`, `D`, `U`, `ST`, `SP`, `H2`, `H4`, `A2`–`A4`) until unchecked |
| `D` | Disable | show and hide test; disabled by default; press beeps and stays in the scope |
| `U` | unlock | show and hide test; enables Disable (also `Ctrl+E`) |
| `S1` | 1 | show and hide test; short-text demo |
| `ST` | set text | show and hide test / show/hide; one shared action on two buttons — only the first button gets the badge, pressing `ST` toggles both views |
| `SP` | show beside panel | show and hide test; checkable, hides/shows the "show/hide" panel |
| `H2` | hide action 2 | show/hide action test; checkable, hides/shows `A2` |
| `H4` | hide action 4 | show/hide action test; checkable, hides/shows `A4` |
| `A2` | action2 | show/hide action test |
| `A3` | action3 | show/hide action test |
| `A4` | action4 | show/hide action test |

`ST` is the documented same-action duplicate case: the core collector resolves the first
collected button and prints `SARibbonBar: ignored Key Tip ST for cmd:… - duplicate label` once
when the page is first opened. The second `set text` button intentionally shares the command
(and its checked state) with the first.

#### Context category 1, Page2 — tab `T` (21 buttons)

This is the layout showcase. Its captions repeat (`Large` / `Medium` / `Small`), so the badge
number corresponds to the action's objectName suffix and to its creation order, not to its
on-screen order:

| Badge | Command |
|-------|---------|
| `DC` | delete this category (deletes this context page) |
| `L1`–`L5` | `@Large1`–`@Large5` (caption "Large") |
| `M1`–`M7` | `@Medium1`–`@Medium7` (caption "Medium") |
| `S1`–`S8` | `@Small1`–`@Small8` (caption "Small") |

Example: `Alt` → `T` → `L` → `1` runs `@Large1`; `Alt` → `T` → `M` → `3` runs `@Medium3`;
`Alt` → `T` → `S` → `8` runs `@Small8`. The audit output lists each badge next to its objectName
and visual panel position.

#### Context category 2 — tabs `K` and `Q` (1 button each)

These pages used to be empty placeholders; each now has one ordinary demo command so that every
visible tab has a second-level response. It is logged through the same unified `[command]` hook:

| Tab | Badge | Command |
|-----|-------|---------|
| `K` (context2 Page1) | `C1` | Context 2 command 1 |
| `Q` (context2 Page2) | `C2` | Context 2 command 2 |

### Multi-letter key sequences

All of these follow the same two-step rule: the first character narrows the visible badges, the
last character completes the label and triggers exactly once. Labels below are the real ones
from the tables above. Context-page sequences assume that the context is shown (`C` in Main for
context 1; `C1`/`C2` in Other for context 1/2); the root `L`/`T`/`K`/`Q` badges only exist while
their context is visible.

| Sequence | Result |
|----------|--------|
| `Alt` → `H` → `O` → `T` | Main → `O` narrows to `OI`/`OT` → `OT` triggers "ToolButtonTextOnly" (no dedicated slot: only the `[command]` log line) |
| `Alt` → `H` → `T` → `I` | Main → `T` narrows to `TI`/`T1`/`T2` → `TI` toggles "show title icon" |
| `Alt` → `H` → `R` → `T` | Main → `R` narrows to `RT` → `RT` switches the layout to RTL |
| `Alt` → `H` → `D` → `W` | Main → `D` narrows to `DA`/`DC`/`DP`/`DW` → `DW` logs the manual-wrap demo |
| `Alt` → `H` → `M` → `P` | Main → `M` narrows to `MP`/`MC`/`MW` → `MP` opens the demo menu (main action not triggered) |
| `Alt` → `O` → `A` → `R` | Other → `A` narrows to `AL`/`AC`/`AR` → `AR` aligns right (a panel-button-row command) |
| `Alt` → `O` → `W` → `R` | Other → `W` narrows to `WL`/`WR` → `WR` wraps the image right |
| `Alt` → `Z` → `L` → `G` | Size → `L` narrows to `LG` → `LG` grows the font |
| `Alt` → `L` → `S` → `T` | context1 Page1 → `S` narrows to `S1`/`ST`/`SP` → `ST` toggles "set text" (shared action) |
| `Alt` → `T` → `L` → `1` | context1 Page2 → `L` narrows to `L1`–`L5` → `L1` runs `@Large1` |
| `Alt` → `P` → `P` → `C` | Compress → `P` narrows to `PA`/`PB`/`PC` → `PC` toggles panel compression |
| `Alt` → `P` → `F` → `A` | Compress → `F` narrows to `FA`/`FB` → `FA` runs "Font A" |
| `Alt` → `M` → `N` → `W` | MDI → `N` narrows to `NW` → `NW` opens a new MDI window |
| `Alt` → `K` → `C` → `1` | context2 Page1 → `C` narrows to `C1` → runs "Context 2 command 1" |
| `Alt` → `F` | Opens the application backstage (root, no page needed) |
| `Alt` → `A` / `G` / `W` | Accessory help (About dialog) / Login (`Login triggered`) / title-bar help (About dialog) |
| `Alt` → `1` | Runs the first quick access entry (`save-quickbar`) through the auto number |

A note on direct entry: `Alt+H` opens Main directly, `Alt+1` runs the first QAT entry; after a
prefix you can also hold Alt for the first character and continue with the rest (see the guide).

### What the log view shows

Select the **Ribbon demo** tab in the central area to watch the responses. Key Tip activation
calls `QAction::trigger()` directly (it does not go through `QToolButton::triggered`), so the log
view has three complementary lines:

- `[key tips] badges visible - press a badge, Esc backs out, Alt cancels` when the badges appear,
  and `[key tips] closed` when the layer closes (a command or menu was chosen, or Esc/Alt/mouse
  cancelled).
- `[command] objectName="…" text="…"` for every `QAction::triggered`, including Key Tip
  activation, menu items, shortcuts and the actions that have no dedicated slot. Checkable
  actions append `checked=true` / `checked=false`.
- `[ribbon button] objectName="…" text="…"` from `SARibbonBar::actionTriggered` for direct
  panel tool-button mouse clicks (the original log line; it now prints the text as well, so
  actions without an objectName stay distinguishable). Key Tip activation does not emit this
  line, which is why `[command]` exists; clicks on quick-access or button-row entries may also
  produce only `[command]` because those rows own their own `triggered` signal.
- `[menu] objectName="…" title="…" opened - menu buttons do not trigger their main action` when a
  menu opens (Key Tip or mouse). A menu button's Key Tip response is therefore visible even
  though no `[command]` line is emitted for the button's main action.
- `[application button] clicked - backstage toggled` when `F` (or a mouse click) activates the
  application button.
- The pre-existing per-command lines remain unchanged (`save action clicked`, `undo`, `redo`,
  `Login triggered`, `[backstage] …`, the color/gallery messages, etc.).

For example, `Alt` → `H` → `S` produces:

```text
[key tips] badges visible - press a badge, Esc backs out, Alt cancels
[key tips] closed
[command] objectName="Save" text="Save"
save action clicked
```

A menu button such as `Alt` → `H` → `M` → `P` produces `[key tips] closed` followed by a `[menu]`
line for `menuToolButtonDemo` and **no** `[command] objectName="Menu Button Popup"` line. Pressing
`D` on the disabled `Disable` badge only produces a beep; the log stays empty and Key Tips remains
active. The shared `ST` action prints the core's duplicate-label warning each time the `L`
command scope is entered (the scope candidates are resolved on every entry); that is expected
and documented above.

### Minimum mode

Minimum mode is fully navigable with Key Tips. The audit exercises this path as well.

1. Enter minimum mode: `Alt` → `H` → **H** → `R` (`HR` = hide ribbon; the first `H` opens Main,
   the second narrows to `HB`/`HR`, `R` toggles the ribbon to minimum mode and closes Key Tips).
   You can also use the ribbon's minimum-mode button or the `HR` button with the mouse.
2. Tap and release **Alt**. The root badges are drawn over the collapsed ribbon: `F`, the tabs
   (`H`, `O`, `D`, `Z`, `C`, `M`, `P`, plus `L`/`T`/`K`/`Q` while their contexts are shown),
   `A`/`V` on the accessory bar, `G`/`W` on the title bar, and QAT `1`–`8`.
3. Press a tab badge, e.g. **H**. A non-modal preview of the Main page expands; it shows the same
   21 command badges as the normal page (`S`, `HR`, … `OT`). Press **S** to run Save: the preview
   collapses and the ribbon stays in minimum mode. Open a menu with `M` → `P` to verify the menu
   path in the preview as well.
4. Press **Esc** once: the preview collapses and the root badges return over the collapsed ribbon.
   Press **Esc** again (or **Alt**) to leave Key Tips. The ribbon stays in minimum mode; exiting
   Key Tips never changes `isMinimumMode()`.
5. Restore normal mode with `Alt` → `H` → **H** → `R` again (or the minimum-mode button). A
   preview already opened by a mouse tab click or a programmatic tab switch is first closed by
   Alt, then the root badges appear on the main window.

The preview is a normal page layout: if the window is narrow, panels inside the preview compress
exactly like in normal mode, and compressed panels do not contribute badges (see below). Use a
wide window for the full 21-badge Main preview.

### Not covered by Key Tips

The collector only turns real `SARibbonToolButton` commands with a `QAction` and a mapping into
candidates. The following controls in this example are deliberately not Key Tip targets; the
audit prints their live counts as well:

| Control | Where | Why / what happens |
|---------|-------|--------------------|
| `SARibbonColorToolButton` (6) | Color page | Excluded by the collector; Color has zero command candidates |
| `SARibbonGallery` (1 gallery, 17 items: Files 11 + Apps 6) and the gallery popup widgets (checkbox/combobox) | Other → gallery widgets | Gallery items only exist in a popup view; the gallery "more" button and the option button are not collected |
| Panel option buttons (3: `SARibbonPanelOptionButton` on the "sa ribbon toolbutton style", "widget test" and "gallery widgets" panels) | Main, Other | Small title chevrons are plain `QToolButton`s, not `SARibbonToolButton` commands |
| Custom widgets wrapped in `QWidgetAction` (21: `QCalendarWidget` ×1, `QCheckBox` ×3, `QComboBox` ×5, `QLineEdit` ×1, `QPushButton` ×1, `QRadioButton` ×6, `QWidget` containers ×2, `SAColorPaletteGridWidget` ×1, `SARibbonParamGrid` ×1) | Main, Other, Size, Page1, Compress | Not command buttons; they keep normal mouse/keyboard focus behaviour |
| Popup menu items (demo menu 5 items, each Presentation File menu 10 items, application menu/backstage entries) | menus / backstage | Menu items are not a Key Tip scope; only the button that opens a menu is a candidate, and opening it is logged with `[menu]` |
| Application button backstage items | backstage | Not collected; `F` opens the backstage itself |
| System caption buttons: minimize / maximize / close | title bar | Plain `SARibbonSystemToolButton`s without actions or tips; only the explicitly mapped caption commands Login (`G`) and help (`W`) are collected |
| Buttons inside a compressed panel | any page when the window is too narrow | Compressed panels are skipped by design; use `PC` to turn compression off or widen the window |
| `mOtherAction1`–`mOtherAction5`, `mOtherActionIcon1` | actions manager only | Registered for the customization dialog, not placed on the ribbon |

### Narrow windows and panel compression

The example has a lot of commands. In the default three-row layout **the Main page needs more
than 2880 px** (Qt6 offscreen measurement): at 2880×1500 its "ribbon style" panel already compresses and its 7 buttons leave
the Key Tip scope. On a normal 1920 px screen several panels compress, so a tab may show only
the badges of the panels that still fit. This is the intended behaviour of the library (compressed
panels are replaced by one large button and their commands are not candidates until the panel is
shown again), not a missing mapping.

To test the complete map manually:

- Use a wide window (the audit starts at **4200×1600** and widens automatically until every page
  fits without compression; Qt6 offscreen stays at 4200×1600, Qt5 offscreen needed 5480×1600), or
- on the Compress page press `PC` (or click "Panel compression") to turn panel compression off
  before testing, and still keep the window wide enough that no button is clipped. Enabling it
  again with `PC` demonstrates the compressed-panel limitation.

The Color page (`C`) has no candidates at all; the Delete page's inserted panels are mapped
dynamically; the context tabs `L`/`T`/`K`/`Q` only exist while their contexts are shown. The
`--audit-keytips` report confirms `compressed=0` and `hidden=0` at whatever window size it
reports in its `window:` line.

### Coverage audit

`MainWindowExample --audit-keytips` runs a complete, self-terminating audit (a few seconds, no
modal dialogs, exit code 0 on PASS and 1 on FAIL) and prints the full map, the dynamic checks and
the response probe. The response probe sends real key events and requires the platform to
activate the window; if it cannot, the audit reports **FAIL** instead of passing silently.
Qt6/Qt5 offscreen runs work on this machine (check for the `Response probe result: PASS` line):

```powershell
# From the repository root; from build/bin on Windows add Qt to PATH first.
$env:QT_QPA_PLATFORM = 'offscreen'
$env:PATH = "C:\Qt\6.7.3\msvc2019_64\bin;$PWD\build\bin;$env:PATH"
.\build\bin\MainWindowExample.exe --audit-keytips
```

What it checks (current numbers in parentheses):

The audit starts at 4200×1600 and, before checking the pages, widens the window by 640 px at a
time until no page compresses a panel. Font/panel metrics differ between Qt versions: Qt6
offscreen stays at 4200×1600, Qt5 offscreen settled at 5480×1600. The printed `window:` line is
the authoritative size for the run.

1. **Every page**: collects all buttons in non-compressed panels — direct
   `panel->ribbonToolButtons()` **and** the buttons of panel-hosted `SARibbonButtonRow`s —
   excludes `SARibbonColorToolButton`/`QWidgetAction`/separators, and verifies each has a
   non-empty registered label, is visible, has a prefix-free layer, has the log hook, and is not
   hidden/compressed. Baseline: **11 pages, 102 buttons, 101 distinct actions, 13 row buttons,
   0 missing, 0 conflicts, 0 hidden, 0 unobserved, 0 compressed**.
2. **Root scope**: application button `F`, 11 visible tabs, 2 accessory commands, 2 title-bar
   commands, QAT `1`–`8`: 16 explicit labels + 8 automatic numbers, all prefix-free and present
   (24 root badges in the response probe).
3. **Dynamic Delete-page insert**: triggers `A0`, `AE`, `AN`, `AE` in-process, then re-audits the
   Delete page: 4 new panels with labels `I1`–`I4` (Delete page 5 → 9 buttons), no missing /
   conflict / unobserved.
4. **Context category recreation**: destroys context category 1 (`X`), recreates it (`C`), then
   re-audits all 11 pages and the root: **106 buttons** (102 + 4 inserted), everything green.
5. **Response probe** (real key events, compares the overlay's `keyTipModel` badges with the
   audited table and reads the log view): root 24 badges; `O` → 17 badges including the 7
   panel-row buttons; `H` → 21 Main badges; prefix `O` narrows to `OI`/`OT` and `OT` runs
   "ToolButtonTextOnly" via `[command]` only; `M`→`P` opens `menuToolButtonDemo` with only a
   `[menu]` line and no `[command]` for the main action; `L`→`D` shows `D` as an
   `enabled=false` badge and pressing it keeps Key Tips active and triggers nothing; Esc
   returns and exits; root `1` runs `save-quickbar` through `QAction::trigger()`; minimum
   mode: root 24 badges, `H` opens a 21-badge Main preview, `S` runs Save while staying in
   minimum mode, then normal mode is restored. Finally an **all-page overlay sweep** opens all
   11 pages through their real root badges and checks badge counts and exact labels against the
   audit table: Main 21, Other 17, Delete 9, Size 9, MDI 4, Compress 11, Page1 11 (the shared
   `ST` action collapses two buttons into one badge), Page2 21, context2 pages 1 each; Color
   exits cleanly with 0 badges.
6. Prints the unsupported controls above with live counts.

Expected lines in a PASS run: `Baseline: pages=11 buttons=102 ... -> PASS`,
`Delete page now: buttons=9 ... -> PASS`, `After context recreate: pages=11 buttons=106 ... -> PASS`,
`Response probe result: PASS`, `Key Tips audit result: PASS`. The expected warnings are
`SARibbonBar: ignored Key Tip ST for cmd:… - duplicate label` lines for the shared `set text`
action (one each time the `L` scope is resolved; the probe enters `L` in its disabled-command
step and again in the all-page sweep).

### Implementation notes

The wiring uses only the public API:

- `category->setKeyTip("H")` for the tabs and `bar->setApplicationButtonKeyTip("F")` for the
  application button (in `MainWindow::initUI()` / `createRibbonApplicationButton()`).
- A central table in `mainwindow.cpp` (`kKeyTipAssignments`) maps `(page objectName, action
  objectName)` to a label. `MainWindow::configureKeyTips()` applies it after the UI is built, and
  `createContextCategory1()` / `createContextCategory2()` apply it to newly created pages.
  Every assignment goes through `MainWindow::assignKeyTip()`, which calls
  `bar->setActionKeyTip(action, keyTip)` and records the accepted mapping for the audit.
- `configureRootKeyTips()` maps the accessory and title-bar commands (`A`, `V`, `G`, `W`).
- Dynamic Delete-page inserts get a unique objectName and the next `I*` label in
  `onInsertPanelAtStart/End/NegativeOneActionTriggered()`; no static Delete label starts with
  `I`–`Z`, so the two sets never collide.
- `createAction()` and `observeAllActionsAndMenus()` hook every `QAction::triggered` into the
  unified log, and hook every `QMenu::aboutToShow` into the `[menu]` log. Note that this is
  independent from the Key Tips feature; it is what makes every command response observable in
  the example.
- The menu labels and action objectNames used by the table are explicit where the visible text
  is not a safe key (newlines, empty captions, shared actions, menu actions).

The audit lives in `keytipaudit.h/.cpp` next to the example; it is not part of the library.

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
- `KeyTipAudit` (`keytipaudit.h/.cpp`) — runtime Key Tips coverage audit behind `--audit-keytips`

## Building

```bash
# From the SARibbon build directory
cmake --build . --target MainWindowExample
```

## What to Look For

Run the executable and explore the ribbon tabs. Click the application button in the top-left corner to see the custom menu. Use the "Style" panel to switch between six layout styles (Loose/Compact, 1-3 rows). Try the theme dropdown to switch between the twenty-three built-in themes grouped by family (Modern, Engineering, High Contrast, Windows 7, Office 2013, Office 2016, Classic and Tonal). Contextual categories appear when triggered from the ribbon. The "Customize" action opens a dialog to reorganize panels and actions. For Key Tips, tap **Alt** and try the sequences in [Multi-letter key sequences](#multi-letter-key-sequences); watch the Ribbon demo log view and run `--audit-keytips` for the full coverage report.
