# SARibbon 3.0 主题体系：系列模型（设计记录）

> **状态**：已执行（2026-12-07）。本文是主题体系的设计记录，不改动
> [00-architecture-contract.md](00-architecture-contract.md) 已登记的裁决；
> 与契约冲突时以契约为准。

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
