# 2.x → 3.0 移植台账

> 建立于 2026-12-13（v2.11.0 发布前）。维护线 `dev-2.0`（2.x，本版后冻结）→ 目标线 `dev`（3.0）。
> 本表是 2.x 与 3.0 之间**唯一**的同步依据：两条线不做 git 层 merge/cherry-pick，任何落位都在目标侧语义重写。

## 1. 口径与基线

| 项 | 值 |
|---|---|
| 2.x 最后发布 tag | `v2.10.1` = `60b96ca3`（master） |
| 2.x 收尾分支 | `dev-2.0` = `9e049cba`（即 v2.11.0 的内容） |
| 3.0 线 | `dev` = `91b5de0e`（记录时） |
| `v2.10.1..dev-2.0` | 31 提交（28 非 merge / 3 merge）← v2.11.0 的完整内容 |
| `dev..dev-2.0` | 29 提交（**27 非 merge** / 2 merge）← 本表逐条分类的范围 |
| `dev-2.0..dev` | 228 提交（3.0 独有） |

最初预估是 26 条非 merge，实测 **27 条**：收尾阶段又合入了 `9e049cba`（MenuButtonPopup 外框）与 Home 页重做等改动。数量以本节实测为准。

## 2. 为什么不能 merge / cherry-pick

3.0 把 `src/SARibbonBar/` 拆成 `src/core` + `src/widgets` + `src/qml`，`example/` 改名 `examples/`，并把 `src/SARibbonBar/*.cpp` 的职责按新分层重新切分（布局引擎进 core、控件进 widgets、QML 桥接进 qml）。同一份逻辑在两条线上路径不同、归属不同，git 看到的是一边全删、一边全建——`git merge` 只会产生整文件的删除/新增冲突，`cherry-pick` 的 patch 上下文也全部失配。结论：**只做语义重写**，本表记录每条提交的去向与依据。

## 3. 分类汇总

| 类 | 含义 | 条数 | 处理 |
|---|---|---|---|
| **A** | 3.0 已有同源实现（2.x 只是反向回移） | 13 | 不移植 |
| **B** | 3.0 真缺 | 3 | 必须补 |
| **C** | 机械可拷 / 需按 3.0 路径重写 | 3（+1 附带测试） | 视需要 |
| **D** | 2.x 专属，不迁移 | 8 | 不迁移 |
| | 合计 | 27 | |

## 4. A 类：无需移植（13 条）

3.0 需要的能力已经在 `dev` 上，2.x 这批提交是当时的反向回移或 2.x 兼容层的补充。核对方式是在 `dev` 上 grep 对应实现（`git grep <符号> dev -- src/`）。

| sha | 提交 | 3.0 对应实现（实测） |
|---|---|---|
| `9e049cba` | MenuButtonPopup 悬停时外框只亮一半 | `src/widgets/SARibbonToolButton.cpp:1414` 已有 `ringOuter` 环带重描（3.0 的 `c3877bb6`）；2.x 只是补上迟到的移植。附带测试见 C 类 |
| `ef408873` | 压缩按钮为下拉箭头预留空间 | `src/widgets/SARibbonToolButton.cpp:945` `setShowDropdownIndicator()` 已在 |
| `f1f8ded2` | 压缩测试按 contentsMargins 校准 | `tests/widgets/SARibbonPanelCompressionTest.cpp` 已在 |
| `5e0234bb` | 面板压缩使用文档 | `docs/zh/use-guide/panel-compression.md`、`docs/en/use-guide/panel-compression.md` 已在 |
| `f1f745d0` | 面板压缩演示页 | 3.0 示例已有压缩演示（`75240d11`） |
| `0d3082f0` | 面板压缩主体 | `src/core/SARibbonCategoryLayoutEngine.*` + `src/widgets/SARibbonPanelCompressedButton.*`（3.0 是源头） |
| `1f71e31c` | 移植 30 套主题与描述表 | `src/core/SARibbonThemeData.*` 是 3.0 的源头，2.x 是移植方向 |
| `2af8a948` | 示例主题选择器改用描述表 | 3.0 示例本就按描述表分组 |
| `359bede2` | Gallery 弹窗顶边紧贴 | `origin/dev` 的 `d7546d98` 是同一修复 |
| `03f19032` | Gallery 弹窗等宽 + 白色内容区 | `src/widgets/SARibbonGallery.cpp` 已含 |
| `fe7aedf5` | Gallery 弹窗智能布局 + 记住尺寸 | `userPopupSize()` 已在 `src/widgets/SARibbonGallery.*` 与 `src/qml/qml/RibbonGallery.qml` |
| `a2f86ac4` | minimum mode 图标跟随模式变化（#168 回移） | `src/widgets/SARibbonBar.cpp:822` `updateMinimumModeButtonIcon()`（`dev` 是原始提交） |
| `7891f668` | 可扩展面板不超出内容宽度 | `src/core/SARibbonPanelLayoutEngine.*` 的 `maximumExpandedWidth()` 已在 |

## 5. B 类：3.0 真缺（3 条，必须补）

| sha | 提交 | 3.0 缺什么（实测） | 落法 |
|---|---|---|---|
| `b21250eb` | 应用级样式表下退出时崩溃 | `dev` 的 `src/widgets/SARibbonToolButton.cpp` 析构函数仍是空函数，且同样在私有数据里持 `QProxyStyle` 并 `setStyle()` 交给控件；装有应用级样式表时 `QStyleSheetStyle` 的 base 指向已释放的代理样式，退出时 `0xC0000005` 的结构一模一样 | **直接语义移植**：在析构函数体（私有数据仍有效）里 `setStyle(nullptr)`，另补回归测试 |
| `f4cab821` | 应用级主题联动的全局开关 | `dev` 没有 `SA::setEnableApplicationTheme()` / `applyThemeToApplication()`；3.0 widgets 侧用显式作用域 `SA::applyRibbonTheme(w, bar, theme)` 取代全局开关 | **不搬开关**，见 §8 的决策：写成 QML/宿主主题集成的文档与"对应能力" |
| `5f53f0c6` | 深色主题控制按钮不可见 + 应用级联动 | 其中"应用级联动"同上；"深色箭头字形"是 2.x 的 PNG 字形机制（`Arrow*.png`），3.0 没有这批图片资源、箭头由代码绘制，该 bug 在 3.0 不存在 | 只取主题集成的语义，不搬字形 |

## 6. C 类：机械可拷 / 需重写（3 条 + 1 附带测试）

| sha | 提交 | 说明 |
|---|---|---|
| `9ace8efd` | 自动化生成合并版内嵌资源快照（`tools/gen_qrc.py`） | 机制可参考，但 3.0 的合并产物是 `SARibbonCoreAmalgamTemplate` + `SARibbonWidgetsAmalgamTemplate` 两份模板、资源分散在 `src/core/resource` 与 `src/widgets/resource`，不能直接拷脚本。3.0 目前仍需手工刷新快照 |
| `50606256` | 按主题截取 ribbon 条带的脚本 | `scripts/` 在 3.0 已改名重排，脚本需按 `examples/` 路径与 3.0 的 `--capture-*` 参数重写 |
| `8a65d928` | 截图脚本校验每次捕获并拒绝陈旧二进制 | 同上；`capture-common.ps1` 里的"最新构建树 + 时间戳 + 非空 PNG + 低完整性 staging"逻辑对 3.0 同样有用 |
| `9e049cba`（附带） | `tests/SARibbonToolButtonSplitFrameTest.cpp` | 3.0 缺该回归测试（环带重描已有、测试没有）。可按 3.0 的 `tests/widgets/` 布局机械重写 |

## 7. D 类：2.x 专属，不迁移（8 条）

| sha | 提交 | 不迁移的理由 |
|---|---|---|
| `7ae2c30f` | MainWindowExample 重构演示界面 + 重绘全部图标 | `example/` 在 3.0 是 `examples/`，已按新架构重写；2.x 的演示外壳、`AppTheme`/`AppIcons` 与 2.x 的 QWidget 专用示例结构绑定 |
| `a173e62a` | 重绘 MainWindowExample 全部图标 + 图标规范 | 图标资源属于 2.x 示例（`example/.../icon/`），3.0 示例有独立图标体系 |
| `46a1dc1b` | 图标 v3 实底块面 + 11 色令牌 + Qt5 高 DPI 修复 | 同上；其中 `SA::iconToPixmap()` 的 dpr 修复若 3.0 也调用该函数需单独核对，但不属于本次范围 |
| `cef395e2` | 重做 Home 页布局 | 2.x 示例页结构 |
| `5c08995f` | 修复 Ribbon 底部边线被标签栏/停靠窗口截断 | 2.x `SARibbonMainWindow` 的 QWidget 停靠布局特有 |
| `26b65e7d` | 同步 dev 的 MainWindowExample 改动 | 同步方向是 3.0 → 2.x，不是反向 |
| `edd73b7f` | uiform 改为完全由 `MainWindow.ui` 声明 ribbon | 用 `.ui` 提升控件的方式是 2.x QWidget 示例专属 |
| `6b1f9f05` | WidgetWithRibbon 改为三套 ribbon 演示 | 2.x 示例专属 |

## 8. 决策记录

1. **v2.11.0 是 2.x 最后一个版本**，用次版本号而非补丁号：30 套主题体系、面板压缩、示例重做都是特性级改动。
2. **`dev-2.0` 原样保留**，不加只读保护，由维护者自行控制。
3. **3.0 保留"应用级主题"的能力，不保留 2.x 的全局开关**。QML 没有 QSS 兜底，`enabled=false` 等于没有颜色，语义会塌掉；2.x 那个开关治的病在 QML 不存在（QSS 不进 Quick，`RibbonTheme` 不碰 `qApp`）。3.0 真缺的是：宿主调色板注入成体系、`QQuickWidget` 混合宿主的分工规则、单例 vs 多实例的边界——这些写成文档（零代码）先落地。
4. **停止 master → dev 的合并**：本次之后两条线之间不再做任何 git 层合并，同步只走本表。

## 9. 执行状态

| 项 | 状态 |
|---|---|
| v2.11.0 发布（版本号 / changelog / 发布说明 / amalgamate / tag / 推送） | 已完成 |
| B-1 崩溃修复移植到 `dev` + 回归测试 | 已完成：`b88c675c`（`src/widgets/SARibbonToolButton.cpp` 析构里 `setStyle(nullptr)` + `SARibbonToolButtonStyleLifetimeTest`；修复前以进程崩溃失败、修复后通过，全量 45 个测试通过） |
| B-2 主题集成文档（QML 宿主调色板注入、`QQuickWidget` 分工、单例 vs 多实例） | 已完成：`64c2ef49`（`docs/zh|en/use-guide/qml-theme-integration.md` + mkdocs 导航，零代码落地档 1） |
| C 类（qrc 快照自动化、截图脚本、SplitFrame 测试） | 未做，低优先 |
| D 类 | 按定义不迁移 |
