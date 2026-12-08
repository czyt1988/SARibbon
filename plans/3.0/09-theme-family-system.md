# SARibbon 3.0 主题体系：系列模型（设计记录）

> **状态**：已执行（2026-12-07）。本文是主题体系的设计记录，不改动
> [00-architecture-contract.md](00-architecture-contract.md) 已登记的裁决；
> 与契约冲突时以契约为准。
> **修订记录**：R1（2026-12-08）新增 `blend` 派生函数与 `hover-border` 标记，
> 深色系列重设悬停填充，分割按钮整框悬停，Classic/Tonal/Office 2016 页签修正（见 §9）；
> R2（2026-12-08）Modern/Engineering/High Contrast 页签 hover 可读性、Office 2013
> 基线恢复、Office 2016 Dark 选中态、Tonal Dark 标题色与标题行托管尺寸（见 §10）。

## 1. 缘起

3.0 之前内置主题是 20 个平铺枚举值：Modern Light/Dark/Blue、Office 2021 Blue/Green/Dark、
Dark、Dark2、CAD Dark/Light、Engineering Light、HMI Amber、Blueprint、High Contrast、
Drafting Paper、Office 2016 Blue/Green/Dark、Office 2013、Windows 7。实际体验暴露七个问题：

1. “Modern”与“Office 2021”是同一套外观，Office 命名有侵权风险；
2. CAD 系列标签行与内容区之间有一条分割线，页签像被“铆”在面板上；
3. CAD 与 Engineering 实际相同，却占两个“系列”；
4. HMI Amber、Blueprint、Drafting Paper 只是同一结构的换色，却各自成系列；
5. High Contrast 独立性强，但只有一套配色，缺少可扩展的命名；
6. Windows 7、Office 2013、Office 2016 外观不同，应各自成系列；
7. Dark/Dark2 是 Modern 的衍生（页签底部有颜色条），应并入 Modern。

结论：问题不在“主题不够多”，而在**没有系列（family）概念**——结构、模板、配色、
命名混在一个平铺枚举里。

## 2. 裁决

### D1 两级模型：系列 = 结构，主题 = 配色变体

- `SARibbonThemeFamily` 表示一种结构设计语言（页签形状、圆角、描边纪律、选中页签处理、
  对应 QSS 模板）；同一系列的主题共用模板，只换调色板。
- `SARibbonTheme` 仍是唯一的主题枚举（Q_PROPERTY、QML、Python 绑定、持久化都用它），
  但值按系列分块，系列归属由 core 描述表解析，**禁止从数值反推系列**。
- `SARibbonThemeData` 是唯一描述表：模板路径、调色板路径、显示名、系列、页签指示器、
  边距、上下文颜色、高亮函数、基线颜色都在一行里。

### D2 删除视觉重复项，而不是把重复项换名保留

- Office 2021 Blue/Dark 与 Modern Light/Dark 视觉重复 → 删除；
- Office 2021 Green → Modern Green；Dark2 → Modern Midnight；
- Dark → Modern Dark（深色语义并入 Modern）；
- 结果：Modern 系列 5 套，而不是 8 套换色。

### D3 工业族统一为 Engineering

- CAD Dark/Light → Engineering Dark/Silver；
- HMI Amber → Engineering Amber；
- Blueprint → Engineering Blueprint；
- Drafting Paper → Engineering Drafting；
- 原 `industrial.qss` → `engineering.qss`，与 High Contrast 共用几何。

### D4 消除页签/内容分割线

`engineering.qss` 删除 `SARibbonStackedWidget` 的 `border-top`；选中页签改用内容区背景
填充并去掉左右/下边框，只保留顶部品牌色短规则。页签与面板在视觉上连通，不再有横线。

### D5 High Contrast 用颜色后缀，独立成系列

`High Contrast Yellow`、`High Contrast Cyan`、`High Contrast White`。结构沿用
Engineering 的高密度直角工具条（`engineering.qss`），但作为独立系列治理无障碍配色；
后续新增配色只需新增调色板。

### D6 经典时代各自成系列

Windows 7（Aero）、Office 2013（Metro 白）、Office 2016（彩色标题栏）保留各自模板，
各自成为单变体/多变体系列。

### D7 页签指示器是结构数据

新增 `SARibbonTabIndicator { None, Underline, Pill }`：

- Modern → `Underline`，Tonal → `Pill`，其余系列 → `None`（QSS 填充选中页签）。
- 由 `SARibbonThemeData::themeTabIndicator()` 提供，`SARibbonTabBar` 统一绘制；
  不再用“模板路径是否以 modern.qss 结尾”猜测。
- QML 侧新增 `RibbonTheme.tabIndicator` / `tabBg` / `tabText`，`RibbonTab.qml`
  按同一份结构数据渲染，不再硬编码下划线。

### D8 默认主题

默认主题 = `RibbonThemeModernLight`（`SARibbonThemeData::defaultTheme()`）；系统暗色模式
自动切换目标 = `RibbonThemeModernDark`。这是 3.0 的破坏性变更，迁移表见主题文档。

## 3. 目录（8 系列 23 套）

| 系列 | 主题 | 模板 | 指示器 |
|---|---|---|---|
| Modern | Light / Blue / Green / Dark / Midnight | `modern.qss` | Underline |
| Engineering | Light / Dark / Silver / Amber / Blueprint / Drafting | `engineering.qss` | None |
| High Contrast | Yellow / Cyan / White | `engineering.qss` | None |
| Windows 7 | Aero | `win7.qss` | None |
| Office 2013 | White | `office2013.qss` | None |
| Office 2016 | Blue / Green / Dark | `office2016.qss` | None |
| Classic | Blue / Silver | `classic.qss` | None |
| Tonal | Light / Dark | `tonal.qss` | Pill |

新增的结构系列（不是换色）：

- **Classic**：2007 风玻璃渐变标题栏、圆角页签、圆形应用按钮（orb）、渐变填充 hover。
- **Tonal**：色调分层表面、无描边控件、8–12px 大圆角、填充式输入框、C++ 胶囊指示器。

## 4. 枚举编号

每个系列预留 10 个连续值；单变体系列也独占一个十位块，保证“新增变体不重排”。

```
Modern        0  – 4
Engineering   10 – 15
HighContrast  20 – 22
Windows7      30
Office2013    40
Office2016    50 – 52
Classic       60 – 61
Tonal         70 – 71
UserDefine    1000
```

主题选择器必须把枚举存进 `itemData`（`QVariant`），禁止 `static_cast<SARibbonTheme>(index)`。

## 5. 公共 API

`SARibbonThemeData`（`SARibbon::Core`，`SARibbonCore/SARibbonThemeData.h`）：

`defaultTheme()`、`families()`、`themeFamily()`、`familyDisplayName()`、
`themeDisplayName()`、`themesOfFamily()`、`defaultThemeOfFamily()`、
`isBuiltInTheme()`、`themeTabIndicator()`。

widgets 的 `SA::applyRibbonTheme()` 与 QML 的 `RibbonTheme` 单例都只消费这张表，
不再各自维护主题名单。

## 6. 新增主题/系列的配方

- **同系列换色**：在 `src/core/resource/palettes/` 加 JSON → 描述表加一行 →
  `SARibbonResource.qrc` 与 `src/qml/qml/saribbon_qml.qrc` 登记 →
  `ThemeCoverageTest` / `tst_themepalette` 自动覆盖（无需改测试清单）。
- **新结构系列**：加模板 QSS → 加调色板 → 描述表加行（系列、指示器、边距）→
  qrc 登记 → 文档补一节。若需要新的 C++ 指示器，再扩 `SARibbonTabIndicator`。

## 7. 未做与路线图

当前未实现，不要在项目里依赖：

- 密度轴（紧凑/舒适）与系列解耦；
- 内建“系列 + accent”二维主题模型（当前只能运行时改调色板）；
- 更多 High Contrast 配色与系统高对比模式联动；
- 把圆角、描边宽度、指示器尺寸全部纳入描述表；
- widgets/QML 共享的主题选择器组件。

## 8. 验收

- 23 套主题的调色板/模板全部可加载，模板占位符全部可解析；
- 新系列在 Modern 家族之外不误用 Modern 模板；
- Engineering 模板无页签/内容分割线；
- `ThemeCoverageTest`、`tst_themepalette`、`qml_Conformance`、`SARibbonThemeAutoSwitchTest` 通过；
- 主题画廊（`--capture-themes`）按系列顺序输出 23 行。

## 9. R1 补充：悬停与页签修正（2026-12-08）

实际使用暴露的五个问题与裁决（不改 §2 的系列模型，只补状态色与页签几何）：

1. **深色系列没有可见悬停。** 旧规则用 `darken` 派生 `content-hover-bg`，深色
   调色板把 `darken` 反转成 `lighter(108)`，在 `#252526` 上只移动 1 个 RGB 级。
   裁决：新增派生函数 **`blend`**（`result = base*(1-t) + with*t`，不受 `isDark`
   反转影响），深色系列用「content-bg 混入品牌色 18–28%」得到带强调色的悬停填充，
   并用 `blend(content-bg, brand, 55–62%)` 派生 **`hover-border`** 作为悬停边框，
   形成「光晕」观感。浅色系列保留中性灰悬停，只补 20–24% 的品牌色边框。
   High Contrast 用 30%/100%，保证 2px 边框整圈可见。
2. **`hover-border` 成为模板标记**：`modern.qss` / `engineering.qss` /
   `tonal.qss` / `office2016.qss` 的 `:hover` 边框改用它；`win7.qss` 与
   `classic.qss` 的 `:hover` 补上各自的 `hover-border`（Win7 金色、Classic
   蓝/银灰），分割按钮因此每个系列都有整圈可高亮的外框；`transparent` 表示
   不画边框（Tonal Light 保持无描边）。QML 侧由 `RibbonTheme.hoverBorder` 提供同一标记。
3. **分割按钮只有一半边框高亮。** `SARibbonToolButton::paintButton` 在
   MenuButtonPopup 悬停时，两个命中区仍只填充自己的背景，但整颗按钮最外 2px
   的环带用 hover 状态重描一次，因此外框整圈高亮、背景仍按鼠标所在区高亮。
   QML `RibbonToolButton.qml` 用同一条规则（悬停时整框 1px）。
4. **页签几何。** Classic：去掉 `margin-top: 4px`（与 Application Button 顶部对齐、
   文字垂直居中），并把页签行底部渐变到 `content-bg`，消除页签行与 category 的
   硬分界；Office 2013：取消 `SARibbonThemeData` 里的 tab-bar 基线颜色，页签行
   直接与内容面相连（R2 又恢复该基线，见 §10-3）；Tonal：胶囊指示器下移贴底（原来 6px 的底部偏移会把胶囊
   压到文字上，读成删除线），QML 同步；Office 2016 Dark：选中页签文字改用
   `tab-text`（原来用 `accent`，深色变体上等于黑字压深底）。
5. **回归护栏**：`ThemeCoverageTest` 新增 `testEveryThemeHasHoverBorder` 与
   `testDarkThemeHoverIsVisible`（深色主题悬停/RGB 级差 ≥12、按下必须比悬停更强），
   `tst_themepalette` 新增 `testBlendDerivation`。

## 10. R2：页签状态与标题行校正（2026-12-08）

R1 解决了按钮悬停，但页签与标题行仍有六类问题。R2 只改状态色、页签状态与标题行
尺寸，不动 §2 的系列模型：

1. **Modern 页签 hover 蓝字压蓝底。** `modern.qss` 的 hover 文字/下划线原先用
   `tab-accent-hover`（由 `brand` 派生）。Modern Blue 的标题栏本身就是 `brand`，
   hover 文字与底色几乎同色。裁决：hover 文字用 `title-text`（调色板契约中
   「标题栏上的文字」），hover 底色用 `title-text|opacity(0.10)`，下划线用
   `tab-accent`（与选中态同色但选中还有文字色区分）。QML `RibbonTab.qml`
   的 hover 下划线同步改用 `RibbonTheme.tabAccent`。
2. **Engineering / High Contrast 深色 hover 不可见。** R1 之后页签仍是
   `title-text|opacity(0.08)`，在 #1c1c1c–#2f3236 上只移动 1 个 RGB 级。
   裁决：提高到 16%，并叠加 `hover-border` 整圈边框（宽度取 `border-width`，
   High Contrast 因此是 2px），页签底边仍不画线以保持与内容区连通。
3. **Office 2013 页签行缺横线。** R1 把 tab-bar 基线当作「分界」删掉，实际
   Office 2013 的 Metro 外观正是「选中页签白底盖线、其余页签坐在 1px 灰蓝线上」。
   裁决：恢复 `themeBaselineColor(Office2013)` = `#bac9db`，其余主题保持无效；
   `paintTabbarBaseLine()` 仍由 `SARibbonBar` 在页签栏底部绘制，选中页签的白色
   下边框自然盖住该行。
4. **Office 2016 Dark 选中/hover 页签不明显。** 选中页签原来用 `content-bg`
   （#2d2d2d）压在 #1e1e1e 标题栏上，只差 15 级；hover 反而更亮。裁决：选中页签
   用每套调色板的 `tab-bg`，Dark 取 `#3f3f3f` + 白色文字 + 2px
   `tab-selected-top-border`（`#269bf4`）；hover 用新增 `tab-hover-bg`
   （Dark `#303030`）并保留 `hover-border` 描边。蓝/绿变体补同名 token
   （顶线与选中填充同色，不留缝），共用模板不再让三种变体共用同一种选中态。
5. **Tonal Dark 配色异常。** 标题栏原用亮紫 `#4f378b`（Material
   primary-container），压在近黑内容区上割裂。裁决：`accent` 改为深紫表面
   `#2b2138`，`brand` 仍为浅紫 `#d0bcff` 负责选中胶囊/焦点，系统按钮
   hover/pressed 一并压暗；Tonal Light 不变。
6. **标题行托管控件被裁切（High Contrast 搜索框）。** 两层原因：
   `SARibbonButtonRow::sizeHint()` 只看 `sizeHint()`，而 `QWidget::setGeometry()`
   会夹到 `minimumWidth/Height`；示例的搜索框 `minimumWidth=150`、`sizeHint`
   只有 124，按钮排按 124 预留宽度，`setGeometry` 却给 150，最后 26px 溢出
   按钮排并被标题栏裁掉右边缘。裁决：按钮排统一用 `effectiveWidgetSize()`
   （min/max 夹取后的尺寸）计算 `sizeHint`、`minimumSizeHint()` 与子控件几何。
   第二层是标题行高度只由字体推导：新增
   `SARibbonButtonRow::hostedWidgetMinimumHeight()`（只统计 QWidgetAction 托管
   控件，生成的工具按钮仍可压缩），`SARibbonBar::resetSize()` 在无用户指定
   高度时按 `托管最小高度 + 2×inset + 4` 增高标题行，给控件留 2px 垂直呼吸。
   页签指示器、基线、圆角与内边距全部使用逻辑像素，由 Qt 按 DPI 缩放；
   100%/150%/200% 下已实测搜索框四边框完整、标题行不裁切。

**回归护栏**：`ThemeCoverageTest` 新增 `testDarkAndHighContrastTabHoverIsVisible`
（页签 hover 填充与标题栏级差 ≥12、hover 文字对比度 ≥4.5:1）、
`testOffice2016TabStateTokens`（三变体必须有 `tab-hover-bg` /
`tab-selected-top-border`；Dark 选中页签与标题栏级差 ≥20）、
`testOffice2013TabBaseline`（仅 Office 2013 有基线）；`tst_buttonRow` 新增
`testMinimumWidthWidgetIsNotClipped` 与 `testTitleRowGrowsForTallWidget`。
Bar 区域黄金测试不需要更新：基线高度只在托管控件有最小高度时才变化，
黄金场景的快速访问栏只有普通 QAction。

