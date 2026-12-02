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

**实际差异**（S3 回填）：待实测。

## B. `setApplicationButtonVerticalExpansion()` 在紧凑样式下静默失效

**缺陷**：开关只被宽松样式两条路径读取；紧凑样式下应用按钮仍按单行高度摆放。

**受影响用例**：S0 黄金矩阵不含纵向扩展（默认关闭），本项由 S3 新增的专门用例验证：
紧凑样式 + 纵向扩展时，应用按钮跨标题行 + 标签行（合并后即整行高度），
标题图标隐藏，同排控件从其右侧继续摆放。

**实际差异**（S3 回填）：待实测。

## C. 系统按钮宽度只在紧凑样式且 `isUseRibbonFrame()` 为真时预留

**缺陷**：宽松样式四条路径都没有为系统按钮条预留宽度；同时 `SARibbonSystemButtonBar`
自己贴到主窗口角上并把尺寸回灌给 bar。

**受影响用例**：`SARibbonBarRegionGolden` 的独立 bar 不创建系统按钮条，因此 S0 黄金
不受影响。S4 新增 `SARibbonMainWindow` 级用例（有边框/无边框 × 宽松/紧凑），
记录系统按钮条与标题行的相对位置。目标态：所有样式统一预留宽度，系统按钮条
作为标题行右端区域的最后一个条目由区域表摆放。

**实际差异**（S4 回填）：待实测。

## D. 最小宽度记账不对称（宽松样式低报）

**缺陷**：宽松样式计算 `metrics.minWidth` 时漏记左侧角落控件/快速访问栏/标题图标，
紧凑样式全部记账。重构后 `Output::minimumWidth` 对四个区域的每个条目记账。

**受影响用例**：全部 12 个黄金 case 的 `minimumSizeHint=` 行。S0 当前记录的是
`QMenuBar::minimumSizeHint()` 的 `-2x0`（布局类的 `MinimumSize()` 没有被 QWidget 采用）；
S3 把宽度契约移到 `SARibbonBar` 后，该行会变成真实最小宽度。

**目标值**：`minimumSizeHint().width() == 四区域全部可见条目宽度和 + spacing + 标签栏最小宽度 + 两侧 border`
（`SARibbonBarRegionsTest::testMinimumWidthHint` 在 S3 切换到这个断言）。

**实际差异**（S3 回填）：待实测。

## E. RTL 下应用按钮宽度被 `minimumWidth(40)` 钳制但布局只按缩放后的 `sizeHint` 记账

**缺陷**：`SARibbonApplicationButton` 构造函数里 `setMinimumWidth(40)`；布局把
`sizeHint` 缩放成 18px 宽后 `setGeometry()`，Qt 把宽度钳到 40，x 不修正，
于是 RTL 下按钮越出 bar 右边界（实测 `loose-three-rtl` 应用按钮 `[982,26 40x26]`，
bar 宽 1000），紧凑样式下还会与标题图标重叠（`compact-three-rtl`
标题图标 `[977,1 23x23]`、应用按钮 `[961,1 40x23]`）。

**受影响用例**：所有 `*-rtl` 的 `applicationButton=` 行；`compact-*-rtl` 还影响
`titleIcon=` 行（重叠消除后两者位置都可能变）。

**目标态**：区域引擎使用的条目尺寸 = 调用方给出的尺寸与控件 `minimumSize()` 的较大者，
应用按钮完整落在 bar 内且不与标题图标重叠。

**实际差异**（S3 回填）：待实测。

## F. corner widget 由 `QMenuBar` 私自摆放

**缺陷**：`SARibbonBar` 继承 `QMenuBar`，调用 `setCornerWidget()` 后 `QMenuBar`
会在自己的布局流程里移动 corner widget。实测普通 `QMenuBar` 把 TopRightCorner
放到 `x = width`（越界 1px+），`SARibbonBar` 上实测 `cornerTR=[1000,26 24x24]`
（bar 宽 1000），与 `SARibbonBarLayout` 写入的 `976,26` 互相踩踏。

**受影响用例**：S0 全部用例**不含** corner widget（见上文）。S3 收编后新增
`cornerWidget` 用例：标题行左端第一个条目、标签行右端最后一个条目，且
`QMenuBar` 不再改写其几何。

**实际差异**（S3 回填）：待实测。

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

## S3 实测差异汇总（回填区）

| case | 控件 | S0 值 | S3 值 | 归属缺陷 | 原因 |
|---|---|---|---|---|---|
| （S3 执行后由 `golden_bar_regions.txt` diff 生成） | | | | | |
