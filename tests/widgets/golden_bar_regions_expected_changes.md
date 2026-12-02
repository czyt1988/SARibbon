# Ribbon Bar 区域重构：预期几何变化白名单（计划 08 S0）

> 用途：S3 删除 `SARibbonBarLayout` 后，`golden_bar_regions.txt` / `golden_bar_regions_*.png`
> 只允许在**本清单登记的用例**里发生变化，且每条都必须从「缺陷态」变成「目标态」。
> 任何不在本清单里的差异都必须先解释清楚，再改基线。
>
> 本清单在 S0 建立（此时代码未改动），S3 落地后逐条回填「实际差异」列。
> 基线记录环境：Windows 10 + Qt 6.7.3 + MSVC 2019，`QT_QPA_PLATFORM=offscreen`，
> bar 字体固定为 `SimSun 9`，bar 宽度 1000。

## 用例命名

`golden_bar_regions.txt` 的 case 名 = `<loose|compact>-<three|two|single>-<ltr|rtl>`，共 12 个。
截图黄金 4 张：`<loose|compact>-<ltr|rtl>`。结构断言 `SARibbonBarRegionsTest` 覆盖同样的
4 种组合（紧凑/宽松 × 左右方向），只用相对关系表达，因此两车道都跑。

S0 基线刻意**不包含** `cornerWidget`：当前 `QMenuBar` 自己会移动 corner widget 的几何
（实测把 TopRightCorner 放到 `x = width`，TopLeftCorner 在 RTL 下同样越界），
与 `SARibbonBarLayout` 的摆放互相踩踏。S3 把它收编进区域表后再单独补 corner 用例，
见缺陷 F。

## A. 同一种按钮、不同样式用不同高度基准与间距

**缺陷**：`resizeInLooseStyle` 与 `resizeInCompactStyle` 各有一套常量——宽松样式
标题行控件按标题行高缩放、标签行控件按标签行高缩放、角落控件与后续控件之间 5px、
右侧按钮组前 1px；紧凑样式一律按标题行高缩放、间距 0、右侧按钮组无 1px 偏移。
重构后间距与垂直内缩由 `SARibbonBarRegionLayoutEngine::Input` 统一给值。

**受影响用例**：所有 `loose-*` 与 `compact-*` 用例（间距/内缩归一后逐项平移）。

**涉及控件与方向**：

| 控件 | 现状（缺陷态） | 目标态 |
|---|---|---|
| 宽松样式标题行：标题图标、快速访问栏 | 标题图标紧贴 corner 后 5px 空档；快速访问栏紧贴标题图标 | 相邻条目之间统一 `spacing` |
| 宽松样式标签行：应用按钮、标签栏、右侧按钮组、右上角控件 | 右侧按钮组前有 1px 空档，其余无间距 | 相邻条目之间统一 `spacing`；末项贴边框 |
| 紧凑样式全部控件 | 相邻控件 1px 重叠（用 `geometry().right()` 当下一项 x） | 无重叠，相邻条目之间统一 `spacing` |
| 紧凑样式控件高度 | 一律按 `titleBarControlHeight` 缩放标签栏/按钮组 | 由行高与 `verticalInset` 统一决定 |

**实际差异**（S3 实测，Windows Qt6 / SimSun 9 / bar 宽 1000）：

| case 组 | 控件 | S2 值 → S3 值 | 归属 |
|---|---|---|---|
| 全部 loose | `applicationButton` 高 | 26 → 24 | A（统一 `verticalInset=1`） |
| 全部 | `quickAccessBar` x | 23 → 25（LTR）/ 829 → 827、74 → 76（RTL/紧凑） | A（统一 `spacing=2`） |
| 全部 loose | `accessoryBar` 高 | 26 → 24 | A |
| 全部 | `tabBar` x/宽 | LTR 39→42 / 886→882；RTL 75→76 / 907→882 | A（间距 + 全条目记账后带宽变化） |
| compact 全部 | `tabBar` y | 0 → 1 | A（合并行内垂直居中） |
| compact LTR | `applicationButton` x | 22 → 25 | A（标题图标后加统一间距） |
| RTL 全部 | `applicationButton` x | 982 → 960（loose）/ 961 → 935（compact） | E（按真实最小宽度记账，不再越界/重叠） |

## B. `setApplicationButtonVerticalExpansion()` 在紧凑样式下静默失效

**缺陷**：开关只被宽松样式两条路径读取；紧凑样式下应用按钮仍按单行高度摆放。

**受影响用例**：S0 黄金矩阵不含纵向扩展（默认关闭），本项由 S3 新增的专门用例验证：
紧凑样式 + 纵向扩展时，应用按钮跨标题行 + 标签行（合并后即整行高度），
标题图标隐藏，同排控件从其右侧继续摆放。

**实际差异**（S3 实测）：紧凑样式 + 扩展时应用按钮高度 = 23（标题行 25 − 上下内缩 1×2），
标题图标隐藏，`tabBar` 起点 = 应用按钮右边界 + `spacing`。
`SARibbonBarRegionsTest::testCompactVerticalExpansion` 锁定该行为。

## C. 系统按钮宽度只在紧凑样式且 `isUseRibbonFrame()` 为真时预留

**缺陷**：宽松样式四条路径都没有为系统按钮条预留宽度；同时 `SARibbonSystemButtonBar`
自己贴到主窗口角上并把尺寸回灌给 bar。

**受影响用例**：`SARibbonBarRegionGolden` 的独立 bar 不创建系统按钮条，因此 S0 黄金
不受影响。S4 新增 `SARibbonMainWindow` 级用例（有边框/无边框 × 宽松/紧凑），
记录系统按钮条与标题行的相对位置。目标态：所有样式统一预留宽度，系统按钮条
作为标题行右端区域的最后一个条目由区域表摆放。

**实际差异**（S4 实测）：
- `SARibbonSystemButtonBar` 的父窗口从 `SARibbonMainWindow` 改为 `SARibbonBar`；
  `refreshGeometry()` 不再自我定位、不再把尺寸回灌给 bar（`setSystemButtonGroupSize` 删除）。
- 它是标题行右端区域的**最后一个**条目，所有样式都预留宽度（`isUseRibbonFrame()` 决定是否创建）。
  实测几何：LTR 右边界 = `bar.width()-1-border.right()`，y = `border.top()+1`，
  高 = 标题行高 − 2（与其它条目统一 `verticalInset`）；RTL 左边界 = `border.left()`。
- `SARibbonMainWindow` 两份命中清单改为遍历 `SARibbonBar::regionHitTestWidgets()`
  （QWK `setHitTestVisible` 与原生 `WM_NCHITTEST` 排除区共用同一来源）。
- `SARibbonSystemButtonRegionTest` 覆盖宽松/紧凑 × 左右方向：父对象、贴边、
  四区域零重叠、紧凑样式同排顺序、最小宽度包含系统按钮宽度。
- `friend class SARibbonSystemButtonBar` 与 `setSystemButtonGroupSize` 全库零残留。

## D. 最小宽度记账不对称（宽松样式低报）

**缺陷**：宽松样式计算 `metrics.minWidth` 时漏记左侧角落控件/快速访问栏/标题图标，
紧凑样式全部记账。重构后 `Output::minimumWidth` 对四个区域的每个条目记账。

**受影响用例**：全部 12 个黄金 case 的 `minimumSizeHint=` 行。S0 记录的是
`QMenuBar::minimumSizeHint()` 的 `0x0`；S3 之后该行由 `SARibbonBar::minimumSizeHint()`
返回真实最小宽度。

**实际差异**（S3 实测）：全部 case `0x0` → `388xH`（宽松样式：标题行 173、标签行 388，
取 max）与 `563xH`（紧凑样式：单行全条目求和；高度随样式 133/110/79/107/84/53）。
宽松样式不再把两行宽度相加（验收复核发现的高报已修）。
`SARibbonBarRegionsTest::testMinimumWidthHint` 同时断言：
`minimumSizeHint().width() ≥ 可见区域控件宽度和` 且 `≥ 标签栏最小宽度`。

## E. RTL 下应用按钮宽度被 `minimumWidth(40)` 钳制但布局只按缩放后的 `sizeHint` 记账

**缺陷**：`SARibbonApplicationButton` 构造函数里 `setMinimumWidth(40)`；旧布局把
`sizeHint` 缩放成 18px 宽后 `setGeometry()`，Qt 把宽度钳到 40，x 不修正，
于是 RTL 下按钮越出 bar 右边界（`loose-three-rtl` 应用按钮 `[982,26 40x26]`，
bar 宽 1000），紧凑样式下还会与标题图标重叠（`compact-three-rtl`
标题图标 `[977,1 23x23]`、应用按钮 `[961,1 40x23]`）。

**受影响用例**：所有 `*-rtl` 的 `applicationButton=` 行；`compact-*-rtl` 还影响
`titleIcon=` 行（重叠消除后两者位置都可能变）。

**实际差异**（S3 实测）：
- `loose-*-rtl`：应用按钮 x `982 → 960`，右边界 `1021 → 999`（贴右 border）；
- `compact-*-rtl`：应用按钮 x `961 → 935`，右边界 `1000 → 974`，与标题图标
  （`977..999`）不再重叠；
- `SARibbonBarRegionsTest::testNoRegionOverlap` 已取消 RTL 例外，四区域零重叠。

## F. corner widget 由 `QMenuBar` 私自摆放

**缺陷**：`SARibbonBar` 继承 `QMenuBar`，调用 `setCornerWidget()` 后 `QMenuBar`
会在自己的布局流程里移动 corner widget。S2 前实测普通 `QMenuBar` 把 TopRightCorner
放到 `x = width`（越界 1px+），`SARibbonBar` 上实测 `cornerTR=[1000,26 24x24]`
（bar 宽 1000），与旧布局写入的 `976,26` 互相踩踏。

**受影响用例**：S0 黄金用例**不含** corner widget（见上文）。S3 收编后由
`SARibbonBarRegionsTest::testCornerWidgetRegions` 覆盖：

**实际差异**（S3 实测）：`cornerWidget(TopLeft)` 成为标题行左端第一个条目
（LTR 左边界 = border.left，y = border.top + 1；RTL 贴右边界）；
`cornerWidget(TopRight)` 成为标签行右端最后一个条目（LTR 右边界 = width−1−border.right；
RTL 贴左边界）。`SARibbonBar::resizeEvent` 不再调用 `QMenuBar::resizeEvent`，
`QEvent::ChildAdded/ChildRemoved` 触发一次合并后的延迟重排，corner 几何不再被改写。

## G. S2 按钮排替换 `QToolBar`：基线替换（不是缺陷修复）

**变化本身**：`SARibbonQuickAccessBar` / `SARibbonAccessoryBar` 的基类从 `QToolBar` 换成
`SARibbonButtonRow`，内部按钮从 QToolBar 生成的普通 `QToolButton`（sizeHint 80x19）
换成 `SARibbonToolButton(SmallButton)`（sizeHint 74x30）。这是计划 5.4 明确要求的实现替换，
不是几何缺陷，但会改变控件宽度，因此 S2 提交时**重新录制**了绝对坐标与截图基线，
并把本清单作为 S2 → S3 的比较基准。

**实测（Windows Qt6，SimSun 9，bar 宽 1000）**：

| case | 控件 | S0 值 | S2 值 | 说明 |
|---|---|---|---|---|
| 全部 | `quickAccessBar` 宽 | 169 | 148 | 两个文本 action 的按钮和 |
| 全部 | `accessoryBar` 宽 | 88 | 74 | 一个文本 action 的按钮 |
| 全部 | `tabBar` 宽 | 随上两项反向外扩 | | 行内剩余带宽 |
| 截图 | 4 张 | S0 录制 | S2 重录 | 按钮字形/内边距按 SARibbonToolButton 渲染 |

## H. S3 后续：黄金矩阵补齐 `Fill`/`FitContent` 维度（测试增强，无代码几何变化）

验收复核发现 S0 的绝对坐标矩阵只录了默认 `Fill`。S3 之后已具备
`setTabBarScalePolicy()`，因此把矩阵扩为 **6 样式 × 2 方向 × 2 策略 = 24 组**
（case 名后缀 `-fill` / `-fit`），并在每段增加 `tabBarScale=` 行。与扩展前的同名 case 对比：
**仅默认策略相同的组保持一致**（宽松默认为 `Fill`、紧凑默认为 `FitContent`），即
`loose-*-fill` 与 `compact-*-fit` 复现旧值，其余组是新增覆盖；`-fit` 组锁定
`FitContent` 下标签栏宽度 = `Output::tabBarMinimumWidth`。截图黄金仍为 4 张（默认策略），
不受影响。原文“12 组”表述一律按 24 组矩阵理解。

## S3 实测差异汇总（回填区）

| case | 控件 | S0 值 | S3 值 | 归属缺陷 | 原因 |
|---|---|---|---|---|---|
| 全部 12 组 | `applicationButton` 高（loose） | 26 | 24 | A | 统一 `verticalInset` |
| 全部 12 组 | `quickAccessBar` x | 见 A 表 | +2 间距 | A | 统一 `spacing` |
| 全部 12 组 | `tabBar` 宽/位置 | 见 A 表 | 随间距变化 | A | 统一 `spacing` + 完整记账 |
| 全部 loose 组 | `minimumSizeHint` | 0x0 | 388xH | D | 宽度契约回到 bar；宽松样式按行取 max（标题行 23+2+148=173，标签行 40+2+270+2+74=388） |
| 全部 compact 组 | `minimumSizeHint` | 0x0 | 563xH | D | 单行内全条目求和（23+2+40+2+148+2+270+2+74=563） |
| 全部 `*-rtl` | `applicationButton` x | 982/961 | 960/935 | E | 按 `minimumWidth` 记账 |
| corner 用例 | cornerTL/TR | Qt 私自摆放 | 区域表首/末条目 | F | 收编区域表 |
| 全部 24 组 | `tabBarScale=` | 无该行 | `fill`/`fit` | H | 矩阵补维度（S3 之后） |

