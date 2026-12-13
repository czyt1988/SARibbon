# QML 宿主主题集成：让整个应用与 ribbon 同色

本页说明 3.0 QML 侧的主题能力边界：ribbon 自己的颜色从哪来、宿主窗口（ribbon 以外的内容）怎么跟上、`QQuickWidget` 混合宿主怎么分工、以及为什么 3.0 **没有** 2.x 那个"应用级主题开关"。

**要点**

- ✅ `RibbonTheme` 单例暴露当前主题的全部调色板 token，宿主控件直接绑定即可与 ribbon 同色
- ✅ 支持切换内置主题（8 系列 30 套）、覆盖单个键色、整体装入自定义调色板
- ✅ 主题不写 `qApp` 的调色板与样式表，因此不会与宿主自己的主题系统打架
- ❌ 没有 `enabled` 开关，也没有"让 ribbon 主题改写整个应用"的一步调用——原因见第 1 节

## 1. 为什么 3.0 不提供"应用级主题开关"

2.x 提供 `SA::setEnableApplicationTheme(false)`：关掉后 ribbon 主题不再改写应用的调色板与 QSS。它治的是 **QWidget 世界的病**——QSS 能级联到 dock、MDI、对话框，所以需要一个开关把级联掐断。

QML 侧没有这件事：

| 2.x 的前提 | 3.0 QML 的现实 |
|---|---|
| 主题通过 `qApp->setStyleSheet()` 级联到所有窗口 | QSS 不进 Qt Quick，QML 控件只认自己声明的颜色 |
| 关闭联动后控件仍有平台/应用调色板兜底 | QML 没有"兜底调色板"：关掉颜色就等于没有颜色，语义直接塌掉 |
| 需要"影响 / 不影响其它窗口"的开关 | `RibbonTheme` 从不碰 `qApp`，没有"影响"这件事需要关 |

因此 3.0 的做法是把能力做显式：ribbon 提供**一套可读的调色板 token**，宿主按自己的架构决定谁去消费它。**要的是对应的能力，不是对应的开关。**

## 2. ribbon 的颜色从哪来

`RibbonTheme` 是 `SARibbon` 模块注册的 QML 单例，背后是 core 的 `SA::SARibbonThemeData` 描述表（与 widgets 前端同一张表、同一批调色板 JSON）。

```qml
import SARibbon 3.0

Rectangle {
    // 宿主控件直接读 token：切主题时绑定自动刷新
    color: RibbonTheme.contentBg
    border.color: RibbonTheme.borderColor

    Text {
        color: RibbonTheme.textColor
        text: qsTr("Ribbon 之外的内容")
    }
}
```

常用 token：`contentBg` / `contentHoverBg` / `contentPressedBg` / `textColor` / `subtitle` / `borderColor` / `hoverBorder` / `accent` / `accentHover` / `accentPressed` / `separator` / `tabBg` / `tabText` / `tabAccent` / `selectionBg` / `menuBorder` / `inputBorder` / `inputFocus` / `sysButtonHover` / `sysButtonPressed`，以及 `dark`（当前主题是否深色）与 `tabIndicator`（页签指示器形态）。不在属性列表里的键色用 `RibbonTheme.tokenColor("key-name")` 取。

切换内置主题：

```qml
ComboBox {
    model: [qsTr("Modern Light"), qsTr("Modern Blue"), qsTr("Modern Dark")]
    property var themeValues: [
        Ribbon.RibbonThemeModernLight,
        Ribbon.RibbonThemeModernBlue,
        Ribbon.RibbonThemeModernDark
    ]
    onActivated: (index) => { RibbonTheme.currentTheme = themeValues[index]; }
}
```

`currentTheme` 变化会重新装入对应调色板并发射 `paletteChanged`，所有绑定一次性刷新。

## 3. 宿主调色板注入：三种做法

### 3.1 单一来源（推荐）

把 `RibbonTheme` 当作应用唯一的调色板来源：宿主所有自绘控件都绑定 token，不再各自维护一套主题。

```qml
Rectangle { color: RibbonTheme.contentBg }
Rectangle { color: RibbonTheme.tabBg }
Text { color: RibbonTheme.textColor }
```

优点：切换主题时全应用同步，没有"ribbon 换了、侧栏没换"的中间态。

### 3.2 品牌色注入 ribbon

宿主已有品牌色，希望 ribbon 跟随，而不是反过来：

```qml
Component.onCompleted: {
    RibbonTheme.setAccentColor("#0f6cbd");   // 只改键色，派生色由 core 重算
}
```

需要整份自定义调色板时用声明式入口：

```qml
RibbonTheme.customPaletteSource: "qrc:/themes/my-brand.json"
```

或运行时装入：`RibbonTheme.loadPaletteFromFile(path)` / `loadPaletteFromJson(text)`。

注意：`Ribbon.RibbonThemeUserDefine` 刻意没有内置调色板 JSON，选它会保留当前已加载的调色板。**用 `hasCustomPalette` 判断当前颜色究竟是用户自定义的，还是上一个内置主题的遗留**——`RibbonThemeUserDefine` + `hasCustomPalette === false` 说明你还没装入任何调色板。

### 3.3 跟随系统深色模式

```qml
// 构造期默认主题是否跟随系统（默认开启）
RibbonTheme.followSystemDarkMode = true
// 系统当前是否深色（Qt 6.5+ 有变化通知，更早版本只在启动时读一次）
Text { text: RibbonTheme.systemDarkMode ? "dark" : "light" }
```

`followSystemDarkMode` 只决定**构造期的默认主题**；用户手动切过主题之后，以 `currentTheme` 为准。

## 4. `QQuickWidget` 混合宿主的分工规则

QWidget 应用里嵌入一块 QML ribbon 时，两边各有一套主题状态，**没有一方能"顺带"改到对方**：

| 区域 | 主题由谁决定 | 谁改得动它 |
|---|---|---|
| QWidget 部分（dock、对话框、主窗口其它控件） | 应用调色板 + 应用 QSS | `SA::applyRibbonTheme(w, bar, theme)`（widgets 侧显式作用域 API） |
| QQuickWidget 里的 ribbon 与 QML 内容 | `RibbonTheme` 单例 | `RibbonTheme.currentTheme` / 调色板覆盖 API |

规则：**在一处统一派发，两侧各自消费。**

```cpp
void App::applyTheme(SA::SARibbonTheme theme)
{
    // QWidget 侧：作用域是这一组 widget（window + 它的 bar）
    SA::applyRibbonTheme(m_window, m_window->ribbonBar(), theme);

    // QML 侧：RibbonTheme 是进程内单例，一改全改
    m_ribbonTheme->setCurrentTheme(static_cast<int>(theme));
}
```

两条边界要记住：

- QWidget 的 QSS 不会穿过 `QQuickWidget` 进入 Quick 场景，QML 控件的颜色只认 QML 侧声明的值；
- `RibbonTheme` 不会调用 `qApp->setPalette()` / `setStyleSheet()`，所以它改不到 QWidget 部分。

另外，`QQuickWidget` 里的 ribbon **没有自己的 `QQuickWindow`**，`windowAgent: RibbonWindowAgent{}` 不生效（`framelessActive` 为 `false`）：窗口标题栏与系统按钮仍由宿主 QWidget 窗口负责。

## 5. 单例 vs 多实例：3.0 的边界

`RibbonTheme` 是 Meyer 单例：**一个进程一套 QML 主题**。切换 `currentTheme` 影响所有 QML 窗口，不存在"这个窗口深色、那个窗口浅色"。

widgets 侧相反，是 per-window 的：`SA::applyRibbonTheme(w, bar, theme)` 只作用于传入的窗口与 bar。

推论（混合应用要自己记住的东西）：

- 多个 QML 窗口共享同一主题 → 直接用 `RibbonTheme`，符合预期；
- 需要"每个窗口不同主题" → QML 侧 3.0 **不支持**（per-instance 主题登记为 3.0 之后的工作）。可行替代：应用自己记住每个窗口的主题，进入窗口时把单例切到该窗口的主题（切换有可见的过渡，只适用于"一次只显示一个"的场景）；
- QML 窗口与 widgets 窗口显示同一主题 → 必须由应用在一处同时下发（见第 4 节），不能用一方的切换去带动另一方。

## 6. 常见坑

- **图标染色**：深色主题下彩色图标仍然偏亮/偏脏。`RibbonTheme.dark` 只能告诉你当前是否深色，图标要么准备深/浅两套，要么用单色图标 + `RibbonTheme.textColor` 染色。
- **Ribbon 之外的自绘控件**：QML 里不受 `RibbonTheme` 管理的控件（自定义 painter、第三方 Quick 控件）不会自动变色，必须自己绑定 token。
- **Quick Controls 2 不读 `QPalette`**：`RibbonTheme` 与 `QGuiApplication::palette` 无关；要 Controls 跟随，设置对应 style 的主题（例如 Material 的 `theme`）或把 token 绑定进你自己的样式层。
- **切主题时的一次性重算**：`currentTheme` 会重装调色板；如果你在 `onPaletteChanged` 里做重活（重生成图标、重建缓存），注意合并多次触发。
- **2.x 迁移**：2.x 的 `SA::setEnableApplicationTheme()` / `applyThemeToApplication()` 在 3.0 **不存在**，两者都不需要替代品——ribbon 从不改写应用主题，也就不需要关掉它。

## 7. 与 2.x 的对照

| 2.x（QWidget 线） | 3.0 QML | 说明 |
|---|---|---|
| `SA::applyThemeToApplication(theme)` | 无对应 API | QML 主题不写 `qApp`；宿主绑 token 即可 |
| `SA::setEnableApplicationTheme(bool)` | 无对应开关 | 没有级联，就没有开关的意义 |
| `SA::themePalette(theme)` / `themeApplicationStyleSheet(theme)` | `RibbonTheme` 的 token 属性 | 值同样来自 `SARibbonThemeData`，但只对 QML 可见 |
| `SA::applyRibbonTheme(w, bar, theme)` | `RibbonTheme.currentTheme` | 前者 per-window，后者进程内单例 |
| `SARibbonMainWindow::ribbonThemeChanged` | `RibbonTheme.currentThemeChanged` / `paletteChanged` | 挂信号即可跟随主题 |
