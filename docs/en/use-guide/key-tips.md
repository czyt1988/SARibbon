# Key Tips (Alt Keyboard Navigation)

Key Tips are the small badges shown over the Ribbon after you tap and release **Alt**. Typing a badge moves through the Ribbon without a mouse. The widgets and QML frontends share the same core rules: normalization, prefix matching, automatic Quick Access Toolbar numbering, and badge layout.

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
    }
}
```

The QML module also exposes the read-only `keyTipsActive` property and the parameterless `keyTipsEnabledChanged` / `keyTipsActiveChanged` notification signals (read the property in the handler). `setActionKeyTip(QAction*, const QString&)` returns whether the text was accepted.

### Label Rules

- Leading and trailing spaces are trimmed and ASCII letters are converted to upper case.
- A label is 1–3 ASCII letters or digits. Multi-character labels work as prefix sequences.
- An empty string clears a previously assigned tip.
- Invalid text is rejected: widgets log a warning and keep the old value; QML returns `false` and keeps the old value.
- Tips are stored by the bar for `QAction`, not on `QAction` itself. The same action may therefore have a numeric Quick Access Badge and a letter command badge in a category.

## Using the Keyboard

| Key | While the badges are visible | Result |
|-----|------------------------------|--------|
| **Alt** (press and release alone) | Root layer | Shows the root badges on release |
| **F** at the root | Application button | Opens the application menu or backstage once and exits Key Tips |
| **H** at the root | Home tab | Opens the Home category and shows command badges (asynchronously in QML) |
| **S** in a category | Save command | Runs the command once and exits Key Tips |
| **1** at the root | First QAT button | Runs the QAT action once and exits Key Tips |
| **A**, then **B** | Multi-character label `AB` | Narrows the visible badges while a prefix is being built; a complete label activates |
| **Backspace** | Any command prefix | Removes the last typed character; badges refresh |
| **Esc** | Prefix, category or root | First clears the prefix, then returns to the parent layer; at the root it exits |
| **Alt** | Active badges | Cancels the mode immediately; the Alt release is swallowed |
| Any other non-tip key | Active badges | Exits Key Tips and lets the key continue to the focused control |

You can also use direct entry without waiting for the release: **Alt+H**, **Alt+1**, **Alt+S** and other defined tips work immediately. A pure Alt press is still required first, so an Alt combination matching no tip is passed through to the normal shortcut/menu path.

## Scopes and Order

The root layer collects, in this order:

1. the application button, if `applicationButtonKeyTip` is set;
2. visible ribbon tabs, including active contextual tabs, using `SARibbonCategory::keyTip`;
3. non-QAT button rows (user rows and the accessory bar);
4. Quick Access Toolbar buttons, numbered automatically.

Opening a tab collects the controls of its panels in layout order. Only commands with a tip assigned by `setActionKeyTip` appear. Collapsed panels and hidden controls are skipped.

### Automatic QAT Numbers

QAT buttons need no `setActionKeyTip` call. Visible QAT entries receive `1` through `9`, in toolbar order, choosing the smallest unused digits. An explicit root label that already uses a digit (for example `1`) makes automatic numbering yield to it (`2`, `3`, ...). Disabled but visible QAT buttons still reserve their number and are drawn dimmed; pressing that number produces feedback without triggering the action. Entries beyond the first nine are not numbered. A mapping assigned to an action only applies to non-QAT placements.

### Disabled, Hidden and Conflicting Entries

- Disabled visible controls show a grey badge (opacity 0.42). Pressing their badge gives an audible/visual feedback signal and **does not** run the action or leave the current scope.
- Hidden controls and hidden tabs are not collected. If a target disappears while badges are visible, the next activation attempt exits cleanly. A target that becomes enabled again can be used after refreshing/re-entering.
- Two tips in the same scope that are equal or prefix-ambiguous are resolved first-come, first-served. Only the first entry is kept; a warning naming the ignored tip is printed once. Automatic QAT numbers yield to explicit labels without warning.
- When the same action appears at several non-QAT locations with a tip, the first collected location owns the badge and later duplicates are ignored with a warning.

## Opening Menus and Application Surfaces

A command button with a menu opens its menu; it does not also trigger the button's main action. Activating the application button calls the same single entry point as a mouse click: it opens either the declared application window (backstage) or the application menu and emits `applicationButtonClicked` exactly once in QML.

If a modal window, popup, open menu/backstage or a QML `Popup` is already visible, Alt does not enter Key Tips and the popup keeps its own keys (including Esc). Opening a menu through a Key Tip exits Key Tips first.

## Focus, Cancellation and Shortcuts

- The overlay is transparent to the mouse and never takes active focus. Widgets Key Tips install an application-level event filter limited to the ribbon's top-level window. QML places the badge item on the window's content layer at a high z-order and disables mouse and focus handling.
- Mouse press, wheel, window resize, hiding the bar or window, window deactivation, entering minimum mode and a visible input method all cancel the active layer.
- With focus in a `QLineEdit`, short direct sequences such as Alt+H keep the keyboard focus on the line edit instead of handing it to the menu bar. Cancelling with Alt or Esc does not insert the badge letters into the editor.
- A matching tip has priority over native `QAction` shortcuts, `QMenuBar` mnemonics, QML `Shortcut` and the QML shortcut matcher, so Alt+H runs one path only. Unmatched Alt combinations still reach those mechanisms. `Ctrl+S` and other non-Alt shortcuts continue to work outside the mode, and pressing Ctrl while badges are visible exits the mode and lets the shortcut fire once.
- `Alt+Space` opens the Windows system menu without leaving a pending Key Tips layer; `Alt+F4` closes the window normally. Native system-key messages for Space/Tab/Esc/F4 also clear stale pending state before Qt sees the combo. `AltGr` (Ctrl+Alt) is not treated as Alt.
- Windows owns `Alt+Tab` and `Alt+Esc`. Key Tips does not intercept them; stale state is guarded by active/focus checks and cleared on the next key or window activation.

## Known Limitations of the First Release

- **Windows only.** Other platforms are not supported by this release.
- **No automatic letters** are invented for tabs or commands; only QAT numbers are automatic. There is no general automatic label generator.
- Popup menu items, gallery items, collapsed panels and the minimum-mode ribbon are not Key Tip scopes. `F10` menu activation is not integrated.
- IME input is best-effort. If the input method is already visible, Key Tips do not enter. On Windows an active Chinese/Japanese IME can consume a letter before Qt delivers `KeyPress`/`ShortcutOverride`. This is especially visible when a **QML `TextInput` or `RibbonTextField` has focus**: the first letter may become IME pre-edit text instead of a Key Tip hit; the controller exits when the input-method event arrives, but the composition character may already be present. `QInputMethod::isVisible()` may only become true after that first letter. Widgets `QLineEdit` can accept short combinations while the IME is active, but switching to input-method composition also exits the mode. Commit or disable the IME for editors where leaked composition is unacceptable, or disable Key Tips for that window.
- Key Tips do not replace accessibility names, shortcuts or the application's own keyboard navigation. They are an additional Alt layer.

For implementation-facing details on the QML side, see the [QML Development Guide](../dev-guide/qml-guide.md).
