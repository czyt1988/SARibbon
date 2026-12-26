# Key Tips (Alt Keyboard Navigation)

Key Tips are the small badges shown over the Ribbon after you tap and release **Alt**. Typing a badge moves through the Ribbon without a mouse. The widgets and QML frontends share the same core rules: normalization, step-by-step prefix matching for 1–3 character labels, automatic Quick Access Toolbar numbering, and badge layout.

The first release targets **Windows desktop**. It does not install a global keyboard hook and does not change the widget layout or theme tokens.

## Quick Start

Key Tips are enabled by default. Assign tips to the tabs and commands you want to expose:

### Widgets

```cpp
SARibbonBar* bar = window.ribbonBar();
bar->setKeyTipsEnabled(true);                 // default: true

categoryHome->setKeyTip("H");                 // SARibbonCategory
bar->setApplicationButtonKeyTip("F");         // application button / backstage
bar->setActionKeyTip(saveAction, "S");        // command button in the current category
bar->setActionKeyTip(formatPainter, "FP");    // multi-letter label: F, then P
bar->setActionKeyTip(fontFill, "FF");         // same-scope labels must not prefix each other

// Optional state notifications
connect(bar, &SARibbonBar::keyTipsEnabledChanged, this, [](bool enabled) { /* ... */ });
connect(bar, &SARibbonBar::keyTipsActiveChanged, this, [](bool active) { /* ... */ });
```

### QML

```qml
RibbonCategory {
    title: "Home"
    keyTip: "H"
    // RibbonPanel / RibbonToolButton { action: backend.actionSave }
}

RibbonBar {
    id: ribbonBar
    keyTipsEnabled: true                       // optional; true by default
    applicationButtonKeyTip: "F"              // application button / backstage

    Component.onCompleted: {
        ribbonBar.setActionKeyTip(backend.actionSave, "S")
        ribbonBar.setActionKeyTip(backend.actionFormatPainter, "FP")
    }
}
```

The QML module also exposes the read-only `keyTipsActive` property and the parameterless `keyTipsEnabledChanged` / `keyTipsActiveChanged` notification signals (read the property in the handler). `setActionKeyTip(QAction*, const QString&)` returns whether the text was accepted.

### Label Rules

- Leading and trailing spaces are trimmed and ASCII letters are converted to upper case (`fp` is the same as `FP`).
- A label is 1–3 ASCII letters or digits. One-, two- and three-character labels can share a layer as long as the prefix-free rule below holds; multi-character labels work as prefix sequences.
- Labels in one scope must be prefix-free: no duplicates, and no label may be a prefix of another (`T` vs `TI`, `FP` vs `FPX`). On conflict the first-collected label stays and the rest are ignored with a warning; see "Multi-Letter Labels (1–3 Characters)" and "Disabled, Hidden and Conflicting Entries".
- An empty string clears a previously assigned tip.
- Invalid text is rejected: widgets log a warning and keep the old value; QML returns `false` and keeps the old value.
- Tips are stored by the bar for `QAction`, not on `QAction` itself. The same action may therefore have a numeric Quick Access Badge and a letter command badge in a category.

## Using the Keyboard

| Key | While the badges are visible | Result |
|-----|------------------------------|--------|
| **Alt** (press and release alone) | Root layer | Shows the root badges on release |
| **F** at the root | Application button | Opens the application menu or backstage once and exits Key Tips |
| **H** at the root | Home tab | Opens the Home category and shows command badges (in minimum mode it opens a preview; asynchronously in QML) |
| **S** in a category | Save command | Runs the command once and exits Key Tips |
| **1** at the root | First QAT button | Runs the QAT action once and exits Key Tips |
| **F**, then **P** | Two-letter label `FP` | `F` keeps only badges starting with `F` (badges still show the full label); `P` completes the match, runs once and exits |
| **P**, **D**, then **F** | Three-letter label `PDF` | Each key narrows further; the complete label runs once and exits |
| **Backspace** | Any command prefix (including 2–3 characters) | Removes the last typed character; an empty prefix restores every badge in the current layer |
| **Esc** | Prefix, category or root | First clears the prefix, then returns to the parent layer; at the root it exits |
| **Alt** | Active badges | Cancels the mode immediately; the Alt release is swallowed |
| A non-alphanumeric key (Tab, arrows, F5, ...) or a modified combo with Ctrl/Shift | Active badges | Exits Key Tips and lets the key continue to the focused control or original shortcut |
| An unmatched letter or digit | Active badges | Runs nothing; gives feedback and keeps the current prefix and badges unchanged |

You can also use direct entry without waiting for the release: **Alt+H**, **Alt+1** and other root-layer tips work immediately (command tips need their tab scope first, e.g. `Alt` → **H** → **S** for Save on Main). Multi-letter labels support direct entry the same way: hold Alt and press the first key to enter with it applied as the prefix, release Alt, then continue with the remaining keys (see "Multi-Letter Labels"). A pure Alt press is still required first, so an Alt combination matching no tip is passed through to the normal shortcut/menu path.

## Multi-Letter Labels (1–3 Characters)

Labels may be 1–3 ASCII letters or digits; labels and unmodified letter keys are case-insensitive (`fp` equals `FP`; typing lower-case `f`, `p` works; `Ctrl`/`Shift` combinations are not Key Tip input). Single-letter, two-letter and three-letter labels can be mixed in one layer, provided the scope is prefix-free. Badges always show and measure the complete label: `FP` is drawn as `FP` and `PDF` as `PDF`; they never shrink to the typed prefix or show only the last character.

### Step-by-step Entry

Two-letter labels (`FP`, `SF`, `TI`) and three-letter labels (`PDF`) are typed as prefix sequences:

1. The first key (`F`) keeps only badges whose label starts with that key; matching badges still show their complete labels (`FF`, `FP`, `FS`), the rest hide. If the same layer also had a single-letter `F`, `F` would run immediately—the prefix-free rule does not allow `F` and `FP` in one layer.
2. The second key (`P`) extends the prefix to `FP`; an exact match runs the command once and exits Key Tips. Three-letter labels keep narrowing: `P` leaves `PDF`/`PNG`, `D` leaves `PDF`, and `F` finally runs it.
3. If an appended letter matches no label (for example `P` after a `T` prefix), the controller gives feedback and keeps the current prefix and badges unchanged; nothing runs and the mode stays active.
4. Single-letter commands in a mixed layer (`X`, `E`, `M`) run on the first key; multi-letter labels run once their last character arrives.

### Backtracking and Direct Entry

- **Backspace** removes the last prefix character and refreshes the badges; when the prefix becomes empty, every badge in the current layer returns.
- **Esc** clears the current prefix first (staying in the current layer); with an empty prefix it returns to the parent layer; at the root it exits Key Tips.
- **Alt** cancels the whole mode immediately; its release is swallowed and does not re-enter.
- **Direct entry**: hold Alt and press the first key (without waiting for the Alt release) to enter with that key already applied, then continue typing. For example, with root Home=`HM`, hold Alt and press `H` to enter the root prefix `H` (leaving only `HM`/`HI`), release Alt, press `M` to open Home, then `F`, `P` to hit `FP`. With Home=`H`, Alt+H opens Home directly; release Alt and press `F`, `P`.

### Example Key Sequences

The examples below assume a root layer with application button `F`, Home tab `H` (the two-letter tab variant is `HM`, with `HI` and `VW` alongside it), and QAT auto numbers `1`–`3`; the Home command layer has Format Painter `FP`, Font Fill `FF`, Font Size `FS`, Text Effect `TX`, Cut `X`, Edit Shape `E`, Merge Shapes `M`, and Export `PDF`/`PNG` (prefix-free inside the layer).

| Scenario | Key sequence | Result |
|----------|--------------|--------|
| Two-letter command (Home=`H`) | Alt (tap and release) → **H** → **F** → **P** | H opens Home; F leaves `FF`/`FP`/`FS` (full labels); P runs Format Painter once and exits |
| Three-letter command | Alt → **H** → **P** → **D** → **F** | P leaves `PDF`/`PNG`; D leaves `PDF`; F runs Export PDF once and exits |
| Two-letter root tab (Home=`HM`) | Alt → **H** → **M** → **F** → **P** | H narrows the root to `HM`/`HI`; M opens Home; F, P run Format Painter |
| Direct Alt entry, then continue (Home=`HM`) | Hold **Alt** → **H** → release Alt → **M** → **F** → **P** | Alt+H enters the root prefix `H`; M opens Home; F, P run Format Painter |
| Backtracking and cancel | Alt → **H** → **F** → **Backspace** → **Esc** → **Esc** | Backspace restores all Home badges; the first Esc returns to the root, the second exits |

`H` and `HM`/`HI` are two mutually exclusive example label sets and cannot share a scope; automatic QAT numbering yields to explicit digit labels in the root.

The table above describes normal (non-minimized) mode. In minimum mode a tab key first expands a preview (QML waits for the preview layout); the remaining key semantics are the same. See the "Minimum Mode" subsection under "Minimum Mode and Known Limitations".

### Root Layer and Scopes

Root tabs use 1–3 character labels too: Home `HM`, Insert `HI` and View `VW` belong to the root; `H` leaves only `HM`/`HI`, then `M` or `I` opens that tab and enters its command layer. The application button, tabs, button rows and Quick Access Toolbar share the root scope and are matched together; once a tab opens, its command layer is a separate scope whose prefix starts empty.

### Differences from WPS / Office

In WPS's Ribbon demo, the root-layer contextual tabs first show the two-letter badges `JD`/`JE`; after pressing `J`, only `D`/`E` remain at the same positions, and the user then selects the tab. In the command layer, one visible "Drawing Tools" layer shows the single-letter `T` (Shapes) together with two-letter `TI` (Text Fill), `TX` (Text Effects) and `FO` (Text Outline); the "Text Tools" layer likewise shows `TI`/`FO`/`TX`; the root layer also shows number badges. In other words, WPS strips the already typed prefix from the remaining badges and allows one label in a layer to be a prefix of another (which requires delayed matching or a priority rule to disambiguate). We verified the root-layer `JD`/`JE` → press `J` → `D`/`E` frames; whether the command layer shortens badges the same way was not confirmed key by key and is not asserted here.

This library deliberately differs in two ways:

1. **Badges always show the full label; there is no shortening.** After a prefix is typed, remaining badges still show `FP`, `JD`, and so on—never `P` or `D`, and never only the last character; badge width is measured from the full label. This is an intentional readability and stability choice, and the tests assert the full label text.
2. **No delayed disambiguation; labels in one scope must be prefix-free (K6):**
   - Labels that only share a first key without prefixing one another—`FP`/`FF`/`FS`, `SF`/`SO`/`SE`, `AG`/`AY`/`AF`/`AA`/`AE`/`AB`, `TI`/`FO`/`TX`—are unaffected and fully supported.
   - A same-layer prefix relation such as `T` with `TI`/`TX` rejects whichever is collected later: if `T` is collected first, `TI`/`TX` get no badge and cannot be typed; if `TI`/`TX` are collected first, `T` is rejected. Both widgets and QML log a warning naming the ignored label and the reason.
   - Different layers are unaffected: a root tab `T` and a command layer's `TI`/`TX` can coexist because the layers resolve separately. To get the WPS look in one command layer, drop its single-letter `T` (use a non-conflicting single such as `X`/`E`/`M`) or rename the longer labels so they do not start with `T` (for example `TF`/`TE`).

The same holds for the difference from Microsoft Office: this library provides progressive multi-letter entry; how individual Office versions/platforms shorten badges or disambiguate is not verified in this repository. What this library guarantees is its documented rule—full-label badges, prefix-free layers, first-collected wins, deterministic and predictable input.

## Scopes and Order

The root layer collects, in this order:

1. the application button, if `applicationButtonKeyTip` is set;
2. visible ribbon tabs, including active contextual tabs, using `SARibbonCategory::keyTip`;
3. non-QAT button rows (user rows and the accessory bar);
4. widgets: custom actions in `SARibbonSystemButtonBar` (for example Login/help; only entries explicitly given a tip through `setActionKeyTip` appear, and the built-in minimize/maximize/close buttons are not collected);
5. Quick Access Toolbar buttons, numbered automatically.

Opening a tab collects the controls of its panels in layout order, including buttons of a `SARibbonButtonRow` embedded in a `SARibbonPanel` (widgets). Only commands with a tip assigned by `setActionKeyTip` appear. Collapsed panels and hidden controls are skipped. The root layer and each tab's command layer resolve their labels independently, so the prefix-free rule applies per layer.

### Automatic QAT Numbers

QAT buttons need no `setActionKeyTip` call. Visible QAT entries receive `1` through `9`, in toolbar order, choosing the smallest unused digits. An explicit root label that already uses a digit (for example `1`) makes automatic numbering yield to it (`2`, `3`, ...). Disabled but visible QAT buttons still reserve their number and are drawn dimmed; pressing that number produces feedback without triggering the action. Entries beyond the first nine are not numbered. A mapping assigned to an action only applies to non-QAT placements.

### Disabled, Hidden and Conflicting Entries

- Disabled visible controls show a grey badge (opacity 0.42). Disabled multi-letter entries still take part in prefix narrowing (for example, an `FP` entry stays dimmed after `F`); completing its label gives feedback, **does not** run the action, and keeps the current prefix and scope unchanged.
- Hidden controls and hidden tabs are not collected. If a target disappears while badges are visible, the next activation attempt exits cleanly. A target that becomes enabled again can be used after refreshing/re-entering.
- Two tips in the same scope that are equal or prefix-ambiguous are resolved first-come, first-served. Only the first collected entry is kept; later conflicts are ignored with a warning naming the label and reason (duplicate / prefix conflict). For example, with `T` and `TI`/`TX` in one layer, `T` wins when collected first; when `TI`/`TX` are collected first they stay and `T` is rejected. A rejected candidate never blocks later non-conflicting labels. Automatic QAT numbers yield to explicit labels without warning.
- When the same action appears at several non-QAT locations with a tip, the first collected location owns the badge and later duplicates are ignored with a warning.

## Opening Menus and Application Surfaces

A command button with a menu opens its menu; it does not also trigger the button's main action. Activating the application button calls the same single entry point as a mouse click: it opens either the declared application window (backstage) or the application menu and emits `applicationButtonClicked` exactly once in QML.

If a modal window, popup, open menu/backstage or a QML `Popup` is already visible, Alt does not enter Key Tips and the popup keeps its own keys (including Esc). Opening a menu through a Key Tip exits Key Tips first.

## Focus, Cancellation and Shortcuts

- The overlay is transparent to the mouse and never takes active focus. Widgets Key Tips install an application-level event filter limited to the ribbon's top-level window. QML places the badge item on the window's content layer at a high z-order and disables mouse and focus handling.
- Mouse press, wheel, window resize, hiding the bar or window, window deactivation, switching minimum mode while Key Tips are showing, and a visible input method all cancel the active layer.
- With focus in a `QLineEdit`, short direct sequences such as Alt+H keep the keyboard focus on the line edit instead of handing it to the menu bar. Cancelling with Alt or Esc does not insert the badge letters into the editor.
- A matching tip has priority over native `QAction` shortcuts, `QMenuBar` mnemonics, QML `Shortcut` and the QML shortcut matcher, so Alt+H runs one path only. Unmatched Alt combinations still reach those mechanisms. `Ctrl+S` and other non-Alt shortcuts continue to work outside the mode, and pressing Ctrl while badges are visible exits the mode and lets the shortcut fire once.
- `Alt+Space` opens the Windows system menu without leaving a pending Key Tips layer; `Alt+F4` closes the window normally. Native system-key messages for Space/Tab/Esc/F4 also clear stale pending state before Qt sees the combo. `AltGr` (Ctrl+Alt) is not treated as Alt.
- Windows owns `Alt+Tab` and `Alt+Esc`. Key Tips does not intercept them; stale state is guarded by active/focus checks and cleared on the next key or window activation.

## Minimum Mode and Known Limitations

### Minimum Mode

Minimum mode supports Key Tips: Alt still shows the root badges while minimized (application button, tabs, button rows and Quick Access Toolbar; in widgets also custom actions in the window button bar). Pressing a tab tip temporarily expands that tab's command layer with 1–3 character command badges; QML shows the command badges after the preview layout completes. Widgets hosts the command layer in a non-modal popup preview; QML expands its inline `minimumModeExpanded` preview. On exit (Esc/Alt/action trigger/click/focus loss/close, etc.) the preview collapses again and `isMinimumMode()` stays unchanged.

The two frontends differ in how they treat a minimum-mode preview the user has already opened:

- **Widgets**: if the minimum-mode content popup has already been opened by the mouse or programmatically (not the Key Tips preview), pressing Alt closes that popup first, returns focus to the ribbon tab bar, and then shows the root badges on the main window; exiting Key Tips leaves the bar collapsed.
- **QML**: the user's already-expanded preview is preserved; only a preview that the controller expanded itself is collapsed again—if the user expanded the preview before entering Key Tips, it stays expanded on exit.

### Other Known Limitations

- **Windows only.** Other platforms are not supported by this release.
- **No automatic letters** are invented for tabs or commands; only QAT numbers are automatic. There is no general automatic label generator.
- Popup menu items, gallery items and collapsed panels are not Key Tip scopes. `F10` menu activation is not integrated.
- Labels in one scope must be prefix-free: a WPS-style coexistence of `T` with `TI`/`TX` is not supported, and there is no delayed disambiguation; on conflict only the first collected label stays and a warning is logged (see "Differences from WPS / Office").
- IME input is best-effort. If the input method is already visible, Key Tips do not enter. On Windows an active Chinese/Japanese IME can consume a letter before Qt delivers `KeyPress`/`ShortcutOverride`. This is especially visible when a **QML `TextInput` or `RibbonTextField` has focus**: the first letter may become IME pre-edit text instead of a Key Tip hit; the controller exits when the input-method event arrives, but the composition character may already be present. `QInputMethod::isVisible()` may only become true after that first letter. Widgets `QLineEdit` can accept short combinations while the IME is active, but switching to input-method composition also exits the mode. Commit or disable the IME for editors where leaked composition is unacceptable, or disable Key Tips for that window.
- Key Tips do not replace accessibility names, shortcuts or the application's own keyboard navigation. They are an additional Alt layer.

For implementation-facing details on the QML side, see the [QML Development Guide](../dev-guide/qml-guide.md).
