# Key Tips（Alt 键盘导航）

Key Tips 是在 Ribbon 上轻按并松开 **Alt** 后出现的快捷键徽标。按徽标上的字符即可不用鼠标浏览和执行功能。Widgets 与 QML 两个前端共用同一套 core 规则：标签规范化、前缀匹配、快速访问工具栏自动编号以及徽标布局。

首版面向 **Windows 桌面**。它不安装全局键盘钩子，也不改动既有控件布局或主题 token。

## 快速开始

Key Tips 默认启用。为需要暴露的页签和命令设置提示即可：

### Widgets

```cpp
SARibbonBar* bar = window.ribbonBar();
bar->setKeyTipsEnabled(true);                 // 默认即为 true

categoryHome->setKeyTip("H");                 // SARibbonCategory
bar->setApplicationButtonKeyTip("F");         // 应用按钮 / 后台视图
bar->setActionKeyTip(saveAction, "S");        // 当前页签里的命令按钮

// 可选：监听状态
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
    keyTipsEnabled: true                       // 可选，默认 true
    applicationButtonKeyTip: "F"              // 应用按钮 / 后台视图

    Component.onCompleted: {
        ribbonBar.setActionKeyTip(backend.actionSave, "S")
    }
}
```

QML 模块还提供只读属性 `keyTipsActive`，以及无参数的通知信号 `keyTipsEnabledChanged` / `keyTipsActiveChanged`（在处理器里读取属性）。`setActionKeyTip(QAction*, const QString&)` 返回文本是否被接受。

### 标签规则

- 去掉首尾空白，并把 ASCII 字母转为大写。
- 标签为 1–3 个 ASCII 字母或数字；多字符标签按前缀序列逐键匹配。
- 空字符串清除之前设置的提示。
- 非法文本会被拒绝：widgets 打印警告并保留旧值；QML 返回 `false` 并保留旧值。
- 提示保存在 bar 的映射表中，不写入 `QAction` 自身。因此同一个 action 可以在快速访问栏显示自动数字，同时在页签命令层显示字母徽标。

## 按键说明

| 按键 | 徽标可见时的作用 | 结果 |
|------|------------------|------|
| **Alt**（单独按下并松开） | 根层 | 松开时显示根层徽标 |
| 根层 **F** | 应用按钮 | 打开应用菜单或后台视图一次，并退出 Key Tips |
| 根层 **H** | Home 页签 | 切换并展开 Home 命令层（QML 等布局完成后显示） |
| 命令层 **S** | 保存命令 | 执行一次命令并退出 Key Tips |
| 根层 **1** | 快速访问栏第一个按钮 | 执行一次动作并退出 Key Tips |
| 先 **A** 再 **B** | 多字符标签 `AB` | 逐步缩小可见徽标；完整匹配后激活 |
| **Backspace** | 任意命令前缀 | 删除最后一个字符并刷新可见徽标 |
| **Esc** | 前缀 / 页签 / 根层 | 先清空前缀，再退回上层；在根层退出 |
| **Alt** | 任意活动层 | 立即取消；随后的 Alt 松开事件被吞掉，不会立刻再次打开 |
| 其他未匹配键 | 任意活动层 | 退出 Key Tips，并把该键放行给原焦点控件 |

也可以不等待松开直接按 **Alt+H**、**Alt+1**、**Alt+S**。这类组合仍以单独的 Alt 按下开始；不匹配任何提示的 Alt 组合会被放行给原本的快捷键或菜单路径。

## 作用域与采集顺序

根层按以下顺序采集：

1. 应用按钮（设置了 `applicationButtonKeyTip` 时）；
2. 可见的 Ribbon 页签（含当前显示的上下文页签），取 `SARibbonCategory::keyTip`；
3. 非快速访问栏的按钮排（用户按钮排与右侧 accessory 栏）；
4. 快速访问栏按钮，自动编号。

展开页签后，按布局顺序采集该页签各面板里的按钮；只有通过 `setActionKeyTip` 设置了提示的命令才显示。折叠的面板与隐藏的控件会被跳过。

### 快速访问栏自动编号

快速访问栏按钮无需调用 `setActionKeyTip`。可见条目按工具栏顺序分配最小的 `1`–`9` 数字。如果根层已有显式数字标签（例如 `1`），自动编号会让开并使用 `2`、`3` 等。禁用但仍可见的条目照样占用编号，徽标灰显，按下只给反馈而不执行动作。超过九个的条目不显示数字。给 action 设置的映射只用于非快速访问栏的位置。

### 禁用、隐藏与冲突

- 禁用但可见的控件显示灰显徽标（不透明度 0.42）。按它的徽标会发出反馈且**不执行**动作，并留在当前层。
- 隐藏的控件与页签不会被采集。显示期间目标消失时，下一次激活尝试会干净地退出；目标恢复启用后，重新进入即可使用。
- 同一层内完全重复或互为前缀冲突的标签按先来先得处理：只保留先出现的项，并打印一次带被忽略标签名的警告。快速访问栏自动数字向显式标签让位，不告警。
- 同一个 action 在多个非快速访问栏位置设置了提示时，按采集顺序第一个位置生效，后面的重复项被忽略并告警。

## 菜单与应用层

带菜单的命令按钮只打开菜单，不会同时触发按钮主 action 或重复触发 action。应用按钮的提示与鼠标点击走同一个入口：优先打开声明的应用窗口，其次打开应用菜单，并只发射一次 `applicationButtonClicked`。

已有模态窗口、弹出窗口、打开的菜单/后台视图或 QML `Popup` 时，Alt 不会进入 Key Tips，Esc 等按键仍归该弹层处理。用 Key Tip 打开菜单前会先退出 Key Tips。

## 焦点、取消与快捷键

- 覆盖层对鼠标透明且从不抢占活动焦点。Widgets 在 `QApplication` 级事件过滤器上仅处理该 Ribbon 所属顶层窗口；QML 把纯 QML 徽标层放在窗口内容层的高 z 位置，禁用鼠标和焦点。
- 鼠标按下、滚轮、改变窗口大小、隐藏 bar 或窗口、窗口失活、进入最小化模式、输入法可见都会取消当前层。
- 焦点位于 `QLineEdit` 时，快速 Alt+H 等序列仍由 Key Tips 认领，焦点保留在输入框而不会被菜单栏抢走；用 Alt 或 Esc 取消时，徽标字符不会进入编辑框。
- 匹配的提示优先于原生 `QAction` 快捷键、`QMenuBar` 助记符、QML `Shortcut` 与 QML 快捷键匹配器，因此 Alt+H 只触发一条路径；不匹配的 Alt 组合照常到达原有机制。`Ctrl+S` 等非 Alt 快捷键在模式外正常生效；徽标显示时按 Ctrl 会退出模式并让该快捷键触发一次。
- `Alt+Space` 打开 Windows 系统菜单且不会留下待处理的 Key Tips 层；`Alt+F4` 正常关闭窗口。Space/Tab/Esc/F4 的原生系统键消息会在 Qt 看到组合键之前清除待处理状态。`AltGr`（Ctrl+Alt）不会被当作 Alt。
- `Alt+Tab` / `Alt+Esc` 归 Windows 管理，Key Tips 不拦截，并通过活动窗口/焦点校验及窗口重新激活清理残留状态。

## 首版已知限制

- **仅支持 Windows**，其他平台不在本版本支持范围。
- 页签和命令不会自动生成字母，只有快速访问栏自动编号，没有通用的自动字母生成器。
- 弹出菜单内的菜单项、Gallery 项、折叠面板以及最小化模式下的 Ribbon 不支持 Key Tips；不接管 `F10` 菜单激活。
- 输入法（IME）只能是尽力而为：进入前若输入法已经可见则不会进入；但在 Windows 上，活动的中文/日文输入法可能在 Qt 收到 `KeyPress`/`ShortcutOverride` 之前直接吃掉字母。**QML `TextInput` 或 `RibbonTextField` 有焦点时**尤其明显：首个字母可能进入输入法 preedit 而不是命中 Key Tip；收到 InputMethod 事件后控制器会退出，但组合字符可能已经出现，而 `QInputMethod::isVisible()` 可能在首个字母之后才变为 true。Widgets 的 `QLineEdit` 在 IME 开着时可接受短组合，但一旦转为输入法组合也会退出。若不能接受编辑器出现组合字符，请在编辑前提交/关闭输入法，或为窗口关闭 Key Tips。
- Key Tips 不替代无障碍名称、普通快捷键或应用自身的键盘导航，而是在其上增加的一层 Alt 操作方式。

QML 实现侧说明见 [QML 开发指南](../dev-guide/qml-guide.md)。
