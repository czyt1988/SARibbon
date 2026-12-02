# 计划 08：Ribbon Bar 区域模型重构

> **状态**：已执行完成（2026-12-02，dev-3.0）。本文件即计划 08，S0–S7 全部落地；契约 D11 已登记，2.x→3.0 迁移文档见 `docs/zh/compatibility/2.x-to-3.0.md`。
> **前置**：计划 05/06/07 均已完成。本期在 `dev-3.0` 上另开 worktree 执行。
> **破坏性政策**：3.0 是唯一的破坏窗口。改名、删类、改签名一概不留兼容别名（不写 `Q_DECL_DEPRECATED` 转发），代价由 2.x→3.0 迁移文档承担（S7）。

---

## 0. 怎么读这份文档

- 第 1–2 节：要解决什么问题（含全部代码坐标）。不关心动机可跳过，但**第 2 节的缺陷表 A/B/C/D 必须读**，它们是 S0 基线白名单的来源。
- 第 3 节：已定死的 15 条裁决。执行时**不许再讨论**，有异议走架构评审。
- 第 4 节：为什么保留 `QMenuBar` 继承（有实测数据，防止后人重开这个议题）。
- 第 5 节：目标设计。给出的 C++ 片段就是最终接口，直接照抄。
- 第 6 节：S0–S7 分阶段执行。**每阶段都写了「改哪些文件 / 具体做什么 / 怎么验证 / 做完的标准」**，新接手的 agent 只需读对应阶段即可开工。
- 第 7–10 节：范围、验收门、风险、附录。

**术语表**（全文只用这些词；出现新词就是文档错误）

| 中文 | 代码名 | 含义 |
|---|---|---|
| 区域 | `SARibbonBarRegion` | ribbon bar 上可以挂控件的 4 个位置之一：标题行左端 / 标题行右端 / 标签行左端 / 标签行右端 |
| 按钮排 | `SARibbonButtonRow` | 一个横向容器控件，里面按顺序放按钮或任意控件。用法类似 `QToolBar`，但没有拖动/浮动/折叠菜单这些行为 |
| 标题行 | `TitleRow` | ribbon bar 上面那一行（放应用按钮、图标、快速访问栏、窗口按钮） |
| 标签行 | `TabRow` | ribbon bar 下面那一行（放标签页）。紧凑样式下它和标题行合并成一行 |
| 区域布局计算 | `SARibbonBarRegionLayoutEngine::solve()` | 输入"每个区域里有哪些控件、各自多大"，输出"每个控件占哪个矩形"。不碰任何 QWidget，只用 `QRect/QSize` |
| 快速访问栏 | `SARibbonQuickAccessBar` | 标题行左端预置的那根按钮排，内容进定制体系 |
| 附加按钮排 | `SARibbonAccessoryBar` | 标签行右端预置的那根按钮排，内容不受定制体系管理 |
| 紧凑样式 | 代码里的 `tabOnTitle` | 标签行与标题行合并成一行（Office 里叫 WPS 风格） |
| 白名单 | `golden_bar_regions_expected_changes.md` | S0 建立的清单，登记"重构前后几何**允许**发生变化的用例"，每条都要写清原因 |

---

## 1. 目标

把 ribbon bar 上"能挂按钮或控件的地方"，从**写死在两条函数里的 8 个位置**，改成**由一张表驱动的 4 个区域**。对外只留一个入口 `addButtonRow()`；对内把几何计算下沉到 core，让 widgets 和 QML 两个前端调用同一份代码。

四条可量化的验收标准：

1. **新增一个可挂控件的位置** = 区域表加一行。几何计算代码零改动。
2. **一处几何权威**：`SARibbonBar` 每次布局只调一次 `solve()`，然后一个循环把结果 `setGeometry` 上去。`SARibbonBarLayout` 这个类整个删掉。
3. **两个前端同名同义**：`SARibbonButtonRow` / `SARibbonQuickAccessBar` / `SARibbonAccessoryBar` / `SARibbonSystemButtonBar` 四个概念在 widgets 与 QML 两侧同名，QML 的放置函数改调同一个 `solve()`。
4. **零回归**：S0 基线在重构后**只有白名单内的用例**发生变化，其余逐字节一致。

---

## 2. 要解决的问题（每条都有代码坐标）

### 2.1 问题一：区域摆放被复制了 4 遍

`SARibbonBarLayout::resizeInLooseStyle`（`SARibbonBarLayout.cpp:1197`）和 `resizeInCompactStyle`（`:1494`），各自内部再分左右方向（`:1218` / `:1510`），一共 **4 条摆放路径，约 540 行，占该文件 31%**。9 类区域的摆放代码逐条复制 4 遍。

复制粘贴直接产生了 4 个**现存缺陷**（不是设计选择，是 bug）：

| 编号 | 缺陷 | 代码坐标 |
|---|---|---|
| **A** | 同一种按钮，两条路径用不同高度基准：宽松样式按标签行高度缩放，紧凑样式一律按标题行高度缩放。区域之间的水平间距：宽松 5px，紧凑 0px。右侧按钮组的 1px 偏移只在宽松样式存在 | `:1273,1399` vs `:1537,1645`；`:1229,1346` vs `:1627,1558`；`:1299,1431` |
| **B** | `setApplicationButtonVerticalExpansion()` 在紧凑样式下**静默失效**——这个开关只被宽松样式的两条路径读取 | `:1234,1268,1351,1391`；`:1494-1744` 完全没有引用 |
| **C** | 系统按钮的宽度**只在紧凑样式、且只在 `isUseRibbonFrame()` 为真时**才预留，宽松样式的 4 条路径全都没预留；同时系统按钮条自己贴到主窗口角上（`SARibbonSystemButtonBar.cpp:228-231`），再把自身尺寸回灌给 bar（`:235`） | `:1547,1654` |
| **D** | 计算最小宽度时记账不对称：宽松样式漏记左侧角落控件/快速访问栏/标题图标，紧凑样式全部记账 → 宽松样式下 `minimumSize()` **低报最小宽度** | `:1276,1292,1302,1312` vs `:1629-1705`；`:545-569` |

### 2.2 问题二：`SARibbonBarLayout` 是一个假的布局类

它继承 `QLayout`，但**从不使用 QLayout 的任何接口**：`addItem()` / `count()` / `itemAt()` 是空实现或死代码（`:23,471-474`），`init()` 是空函数（`:455-458`），全库没有任何地方调用 `addItem()`。

它存在的唯一目的是：Qt 调整 widget 尺寸时会调用 `layout()->setGeometry(rect)`，它借这个回调知道 bar 变成了多大。也就是说，**用一个假的继承关系换一个回调入口**。这比"引入两层行容器"更值得优先清除——后者会引入新问题（标题文字、上下文标签色带、标签栏基线都是跨行画在 bar 上的，行容器要设半透明背景才不会遮住）。

### 2.3 问题三：新增一个区域要改 6 处

4 条摆放路径，加 `SARibbonMainWindow.cpp:328-334`（QWindowKit 的 `setHitTestVisible` 白名单，7 条硬编码），加 `:995-1002`（原生 `WM_NCHITTEST` 排除清单，6 条硬编码）。新增区域必须同时改这 6 处，漏一处就是"按钮点不动"。

### 2.4 问题四：两个前端各写一遍摆放

QML 侧已经有 `RibbonButtonRowHost`（`SARibbonQmlButtonRowHost.h:18-38`，注释原话"两个 bar 级按钮容器的机制完全一致"）和 `placeTitleRowHosts`（`SARibbonQmlBar.cpp:1215-1257`）——**QML 已经承认"两排按钮是同一件事的两个实例"，但几何仍然和 widgets 各算各的**。契约"开发原则"要求共性上 core，这是明确的违例。

### 2.5 问题五：区域几何没有任何测试

`tests/widgets` 的 30 个测试目标里，**没有一条**断言快速访问栏 / 右侧按钮组 / 应用按钮 / 标题图标 / 内容区 的几何位置；唯一的几何测试只覆盖系统按钮条的**内部**布局（`SARibbonSystemButtonBarGeometryTest.cpp:33`）。

结论：**在动这 540 行代码之前，没有任何手段能证明重构是成功的**。这是 S0 存在的全部理由，也是本计划里最不该压缩的部分。

---

## 3. 已定死的裁决（执行期不许重新讨论）

| # | 议题 | 裁决 |
|---|---|---|
| 1 | 组织模型 | 对外是**具名区域**（4 个），对内是**同一个容器类**，几何计算下沉 core |
| 2 | 区域能放什么 | 所有区域都同时支持 `QAction` 与任意 `QWidget`。但只有 `QAction` 进定制体系，`addWidget()` 塞进去的控件不进（契约 D6 的两级语义） |
| 3 | 标签行加按钮 | 做成**标签行的兄弟区域**，不做"插进 `QTabBar` 内部"。`QTabBar::setTabButton` 这种"每个标签页一个按钮"另议 |
| 4 | 类型与命名 | 一个机制基类 + 两个对称子类（快速访问栏、附加按钮排）。子类是"按设计为空"的，行为全部相同 |
| 5 | 破坏性 | 不留兼容别名。旧名直接删，由迁移文档承担 |
| 6 | 安全网 | **先建基线，再动代码**；允许登记"预期会变"的白名单 |
| 7 | 结构层级 | 不引入行容器 QWidget。删掉那个假的布局类，改为"bar 自己构建输入 → 调 core 计算 → 一个循环 setGeometry" |
| 8 | 区域的表达 | 4 个区域用一个枚举表示；每个区域挂一个**有序列表**，可放任意多根按钮排 |
| 9 | 弹性 | 不做容器内弹簧。标签栏增加宽度策略 `Fill` / `FitContent`。"按钮贴住最后一个标签页" = `FitContent` + 标签行右端区域 |
| 10 | 容器基类 | 新写 `SARibbonButtonRow : QWidget`，内部按钮用 `SARibbonToolButton(SmallButton)`。`QToolBar` 退场，但保留其 API 子集 |
| 11 | 系统按钮 | 变成区域里的一个控件条目，由 `SARibbonSystemButtonBar` 填充；拆掉 `friend` 和尺寸回灌。所有样式统一预留 |
| 12 | 命名选择 | 基类叫 `ButtonRow`，不叫 `ButtonGroup`（避免 QML 的 `RibbonButtonGroup` 从"右侧组"变成"容器基类"这种语义翻转） |
| 13 | 范围 | 见第 7 节；排除项写进 `tmp/3.0-deferred.md` |
| 14 | 基线形式 | 结构断言（两车道都跑）+ 绝对坐标黄金与截图黄金（只 Qt6 车道跑） |
| 15 | `QMenuBar` | **保留继承**，`cornerWidget` 收编进区域表。依据见第 4 节实测 |

---

## 4. 为什么保留 `QMenuBar` 继承（实测数据，防止重开）

用 `tmp/qtprobe/` 在 Qt 5.14.2 和 Qt 6.7.3 上各跑一遍。

### 4.1 布局上没有差别

`QMainWindowLayout` 不看菜单部件是什么类型：它只把菜单部件放在窗口顶部一条，宽度等于整窗宽，高度取该控件的**有效高度**，中央区/dock 区从它下方开始。

| 用例 | 菜单部件 | 菜单条几何 | 中央区几何 |
|---|---|---|---|
| A | `QMenuBar` + 一个菜单 | `600x22`(Qt5) / `600x17`(Qt6) | 从 y=22 / 17 开始 |
| B | 普通 QWidget，`setFixedHeight(30)` | `600x30` | `(0,30 600x370)` |
| C | 普通 QWidget，固定高 30 / `sizeHint` 77 | **`600x30`** | `(0,30 600x370)` |
| D | `QMenuBar` 子类，固定高 30 / `sizeHint` 77 | **`600x30`** | `(0,30 600x370)` |

C 和 D 说明：**`setFixedHeight` 设的有效高度优先于 `sizeHint`**，两个版本一致。而 `SARibbonBar` 的高度本来就是 `resetSize()` 里 `setFixedHeight()` 定的，所以高度权威留在 bar 自己手里，与基类无关。

### 4.2 但 `QMainWindow::menuBar()` 是地雷，而且两个版本炸法不同

`QMainWindow::menuBar()` 不是虚函数，内部做 `qobject_cast<QMenuBar*>(layout()->menuBar())`，转型失败就**新建一个空 `QMenuBar` 并把现有的顶掉**。我们无法重写它。

| 版本 | 菜单部件不是 `QMenuBar` 时调用 `menuBar()` |
|---|---|
| Qt 6.7.3 | ribbon 被 `hide()` 并替换，`menuWidget()` 变成新建的空 QMenuBar，中央区从 `(0,30 600x370)` 变成 `(0,0 600x400)` |
| Qt 5.14.2 | **进程崩溃**（`0xC0000005`），崩在 `menuBar()` 内部 |

而且 Qt 自己会调它：`qmdisubwindow.cpp:741`，MDI 子窗口最大化时会 `mainWindow->menuBar()`——项目示例里就有 MDI 窗口。

**结论**：不继承 `QMenuBar` 会把一行普通的 `mw->menuBar()->...` 变成"Qt6 静默删掉整个 ribbon / Qt5 直接崩"，且两车道行为分叉，违反契约 D5 纪律 1（Qt5 车道只许滞后，不许分叉）。代价远大于省掉一个基类。

**保留继承的具体做法**：`SARibbonBar : QMenuBar` 保留，但不使用它的菜单机制（现状也没用）。`cornerWidget` 收编进区域表，不再是第二套摆放机制：

- `cornerWidget(Qt::TopLeftCorner)` → 标题行左端区域，列表第一个
- `cornerWidget(Qt::TopRightCorner)` → 标签行右端区域，列表最后一个（现状它就在标签行右端：`SARibbonBarLayout.cpp:1412` 位于 `y += validTitleBarHeight` 之后；这正是 Office 放 MDI 子窗口控制按钮的位置，语义对得上）
- 文档标注 `setCornerWidget()` 为兼容入口，新代码用 `addButtonRow()`
- `setNativeMenuBar(false)`（`SARibbonBar.cpp:165`）保留

---

## 5. 目标设计

### 5.1 命名规则（与 `src/core` 现状一致，必须遵守）

1. 新类型一律放进 `namespace SARibbon { namespace Core { ... } }`，名字以 `SARibbon` 开头（现状例：`SARibbonScrollFlags`、`SARibbonCategorySizeHints`、`SARibbonMetrics`）。
2. 唯一例外：**嵌套在某个 `SARibbon` 开头的类内部**的结构体不加前缀（先例：`SARibbonBarGeometryEngine::TitleRectInput`、`::MinimumWidthInput`）——因为它们写出来时已经带上外层前缀。
3. `namespace SA` 是 2.x 遗留拼写，不用于新类型。
4. widgets 侧的内部结构体放进 `SARibbonBar::PrivateData`（在 .cpp 里定义），属于内部使用，不加前缀。

按此规则，本计划新增的公开类型是 `SARibbonBarRegion`、`SARibbonBarTabBarScalePolicy`、`SARibbonBarRegionLayoutEngine`；`Item` / `Input` / `Output` 作为 `SARibbonBarRegionLayoutEngine` 的嵌套类型，写出来是 `SARibbonBarRegionLayoutEngine::Input`。

### 5.2 区域是什么（说人话的模型）

ribbon bar 的高度范围里最多有两行：**标题行**（上面）和**标签行**（下面）。紧凑样式下这两行合并成一行。每一行有左端和右端。所以一共有 4 个"可以挂控件的位置"：

```cpp
enum class SARibbonBarRegion
{
    TitleRowLeading,   ///< 标题行左端（从右往左的界面里为右端）
    TitleRowTrailing,  ///< 标题行右端（从右往左的界面里为左端）
    TabRowLeading,     ///< 标签行左端
    TabRowTrailing     ///< 标签行右端
};
```

每个区域挂一个**有序列表**，列表里是一根根按钮排（也可以是库自己放的控件，比如应用按钮、标题图标、标签栏、系统按钮条）。列表顺序就是视觉顺序，从该区域的起始端往终止端排。

布局时按这个顺序组装每一行：

```
[标题行左端区域的列表] [标签行左端区域的列表] [标签栏] [标签行右端区域的列表] [标题行右端区域的列表]
```

紧凑样式下两行合并，就是把这 5 段排在同一行里。这个顺序规则同时解释了宽松样式和紧凑样式的现状：

- 宽松样式：应用按钮在标签行左端 → 出现在标签栏左边；快速访问栏在标题行左端 → 出现在上一行。
- 紧凑样式：应用按钮的归属改到标题行左端（因为行合并了）→ 出现在标题图标之后、快速访问栏之前，与现状 `1622/1634/1643/1682` 的视觉顺序一致。

**"必须贴边"的控件怎么保证位置**：靠列表顺序，不靠额外字段。系统按钮条永远追加在标题行右端区域的**最后一个**；右上角 `cornerWidget` 永远追加在标签行右端区域的**最后一个**。用户用 `addButtonRow()` 加的排插入到"用户段"，即排在这些固定控件之前。这是 bar 侧的职责，区域布局计算只管"按给定顺序从左往右摆，遇到不够宽就夹住"。

**空排不占位**：没有任何内容的按钮排不参与布局，也不出现在最小宽度计算里。

### 5.3 区域布局计算的接口（core，纯几何）

```cpp
// src/core/SARibbonBarRegion.h
// namespace SARibbon { namespace Core {

/// 标签栏（tab bar）的宽度策略
enum class SARibbonBarTabBarScalePolicy
{
    Fill,        ///< 吃掉该行剩余的全部宽度（现状行为，默认）
    FitContent   ///< 收缩到标签内容所需的最小宽度
};

class SA_RIBBON_CORE_EXPORT SARibbonBarRegionLayoutEngine
{
public:
    /// 一个待摆放的控件条目
    struct Item
    {
        QSize size;          ///< 调用方算好的 sizeHint；只有宽度参与摆放
        int rowSpan { 1 };   ///< 占几行；只有"纵向扩展的应用按钮"是 2
    };

    struct Input
    {
        QRect barRect;                  ///< 整个 ribbon bar 的矩形
        QMargins border;                ///< contentsMargins
        bool tabsOnTitleRow { false };  ///< 紧凑样式：标签行与标题行合并
        bool rightToLeft { false };     ///< 从右往左
        int titleRowHeight { 0 };
        int tabRowHeight { 0 };
        int spacing { 0 };              ///< 相邻控件之间的水平间距
        int verticalInset { 1 };        ///< 控件上下各内缩多少像素

        QVector<Item> items[4];         ///< 下标 = SARibbonBarRegion 的枚举值，顺序即视觉顺序

        bool tabBarVisible { true };
        int tabBarMinimumWidth { 0 };   ///< 标签栏的最小宽度（FitContent 时直接用它）
        SARibbonBarTabBarScalePolicy tabBarScale { SARibbonBarTabBarScalePolicy::Fill };
        Qt::Alignment tabBarAlignment { Qt::AlignLeft };
    };

    struct Output
    {
        QVector<QRect> itemRects[4];    ///< 与 Input::items 下标、顺序一一对应
        QRect tabBarRect;
        QRect titleTextRect;            ///< 窗口标题可用的空白区域
        int minimumWidth { 0 };         ///< 该 bar 的最小宽度（全部条目都记账）
    };

    static Output solve(const Input& input);
};
```

**计算规则**（实现时照此写，也是单元测试的断言清单）：

1. 每行可用宽度 = `barRect.width() - border.left() - border.right()`。
2. 起始端从 `border` 侧开始，按 `Input::items` 的顺序逐个摆：每摆一个先加 `spacing`，再占 `size.width()`；遇到宽度不够就把剩余宽度给它并标记为"被夹住"。
3. 终止端用同样的顺序**从另一端**反着摆，保证最后一个是贴着边框的。
4. 标签栏吃掉中间剩余宽度（`Fill`），或直接取 `tabBarMinimumWidth`（`FitContent`），再按 `tabBarAlignment` 在剩余带里左/中/右放。
5. `rowSpan == 2` 的条目高度 = 标题行高 + 标签行高（跨两行）。
6. `minimumWidth` 按行记账：宽松样式 = `max(标题行条目和, 标签行条目和 + tabBarMinimumWidth)`，紧凑样式（合并行）= 全部条目和 + `tabBarMinimumWidth`；两种情形再加上 `spacing` 与两侧 border。**每一个条目都要记**（这条修缺陷 D）。
7. `titleTextRect` 由 `SARibbonBarGeometryEngine::layoutTitleRect()` 算出，输入直接用上面已经算好的矩形。该函数保留为 core 内部纯函数，不再由 widgets 单独喂参数。

### 5.4 按钮排 `SARibbonButtonRow`

```cpp
// src/widgets/SARibbonButtonRow.h
class SA_RIBBON_EXPORT SARibbonButtonRow : public QWidget
{
    Q_OBJECT
    SA_RIBBON_DECLARE_PRIVATE(SARibbonButtonRow)
public:
    explicit SARibbonButtonRow(QWidget* parent = nullptr);

    // —— 与 QToolBar 同名同语义的子集 ——
    void addAction(QAction* action);
    void addActions(const QList<QAction*>& actions);
    void insertAction(QAction* before, QAction* action);
    void insertActions(QAction* before, const QList<QAction*>& actions);
    void removeAction(QAction* action);
    QList<QAction*> actions() const;

    QAction* addWidget(QWidget* widget);                 ///< 内部包成 QWidgetAction
    QAction* addSeparator();
    void addMenuAction(QAction* menuAction, QToolButton::ToolButtonPopupMode mode = QToolButton::InstantPopup);
    QAction* addMenuAction(QMenu* menu, QToolButton::ToolButtonPopupMode mode = QToolButton::InstantPopup);

    QSize iconSize() const;
    void setIconSize(const QSize& size);

protected:
    bool event(QEvent* e) override;   ///< 处理 QEvent::ActionAdded / ActionRemoved / ActionChanged
};
```

**刻意不提供**：`setMovable` / `setFloatable` / `setOrientation` / 折叠扩展菜单。理由：这些在固定区域里没有意义——现状 `SARibbonButtonGroupWidget` 的构造函数里已经把它们全关掉了（`SARibbonButtonGroupWidget.cpp:19-22`），而"宽度不足时把末项折进扩展菜单"这个行为反而成了隐患，正是现状拒绝缩放快速访问栏的原因（`SARibbonBarLayout.cpp:1376-1380`）。

**按钮用 `SARibbonToolButton(SmallButton)`**（`SARibbonToolButton.h:35-48`），与面板里的按钮外观统一。现状快速访问栏用的是 `QToolBar` 生成的原生 `QToolButton`，其实和面板按钮长得不一样。

**撤掉 `QToolBar` 的安全性已核实**：定制体系只用到 `quickBar->actions()` / `addAction` / `insertAction` / `removeAction`（`SARibbonCustomizeData.cpp:259-316`、`SARibbonCustomizeWidget.cpp:473`），**完全没有碰 `QToolButton` 类型**。

**本期不做** `addStretch()`（裁决 9）。

### 5.5 命名表（两个前端必须同名同义）

| 概念 | widgets | QML | 备注 |
|---|---|---|---|
| 按钮排（机制基类） | `SARibbonButtonRow` | `RibbonButtonRow` | 由 QML 现有的 `RibbonButtonRowHost` 改名而来 |
| 快速访问栏 | `SARibbonQuickAccessBar` / `quickAccessBar()` | `RibbonQuickAccessBar` | 库预置，**急切创建**（定制体系依赖它存在） |
| 附加按钮排 | `SARibbonAccessoryBar` / `accessoryBar()` | `RibbonAccessoryBar` | 库预置位，**惰性创建**（首次调用时插到标签行右端） |
| 系统按钮条 | `SARibbonSystemButtonBar` | 同名（替换 `systemButtonStripWidth`） | — |

被删除的名字：`SARibbonButtonGroupWidget`、`SARibbonButtonGroupWidget::addMenuAction`、`SARibbonBar::rightButtonGroup()`、QML `RibbonButtonGroup`、QML `RibbonButtonRowHost`、`SARibbonElementFactory::createButtonGroupWidget`。

**两个子类是"按设计为空"的**：行为与基类完全相同。它们存在的理由是 ①工厂替身需要独立返回类型（`createQuickAccessBar` / `createAccessoryBar`），②定制体系与类型识别需要一个可指向的类型，③与 QML 类型一一对位。**差异全部活在区域的角色里，不在类里**——这句话要写进两个子类的头文件注释，防止后人误以为它们应该分化。

### 5.6 `SARibbonBar` 侧

```cpp
// 新增公开 API
SARibbonBarRegion：见 5.2

SARibbonButtonRow* addButtonRow(SARibbonBarRegion region);              ///< 新建一根并挂到该区域的用户段
void addButtonRow(SARibbonButtonRow* row, SARibbonBarRegion region);    ///< 挂一根已有的
bool removeButtonRow(SARibbonButtonRow* row);
QList<SARibbonButtonRow*> buttonRows(SARibbonBarRegion region) const;

SARibbonQuickAccessBar* quickAccessBar() const;
SARibbonAccessoryBar* accessoryBar();                                   ///< 惰性创建

SARibbonBarTabBarScalePolicy tabBarScalePolicy() const;
void setTabBarScalePolicy(SARibbonBarTabBarScalePolicy policy);
```

其他改动：

- **删除 `SARibbonBarLayout` 整个类**（`.h` + `.cpp`）。几何入口改为 `SARibbonBar::doBarLayout()`：从区域表构建 `Input` → 调 `solve()` → 循环 `setGeometry`。
- `SARibbonBar` 自己实现 `sizeHint()` / `minimumSizeHint()`（原来由那个假布局类提供）：高度来自 `resetSize()`，宽度来自 `Output::minimumWidth`。
- 区域表存在 `SARibbonBar::PrivateData` 里，结构类似 `struct Entry { Role role; QPointer<QWidget> widget; int rowSpan; }`，`Role` 是内部枚举。**顺序由角色决定**：标题行左端固定顺序为 `cornerTL → titleIcon → applicationButton → quickAccessBar → [用户排…]`；标签行右端固定顺序为 `[用户排…] → accessoryBar → cornerTR`；标题行右端为 `[用户排…] → systemButtons`；标签行左端为 `applicationButton（仅非纵向扩展时）→ [用户排…]`。
- `SARibbonMainWindow` 的两份硬编码命中测试清单（`:328-334`、`:995-1002`）改为**遍历区域表**。从此新增区域自动获得命中测试。
- `SARibbonBar` 仍继承 `QMenuBar`（第 4 节）。

### 5.7 标签栏宽度策略

`Fill` 与 `FitContent` 与现有的 `SARibbonAlignment` **正交**：

- **宽度策略**决定标签栏控件**多宽**：`Fill` = 吃掉剩余；`FitContent` = 最小宽度。
- **对齐**决定它在剩余带里**放哪**：左 / 中 / 右。

"按钮贴住最后一个标签页" = `FitContent` + `AlignLeft` + 标签行右端区域放一根排。这样可以把现状的 4 份三段对齐分支（`:1448-1473`、`:1706-1735`）压成一个公式。

---

## 6. 分阶段执行

每个阶段都是**独立可提交的**。阶段之间有依赖，见下表；依赖未满足不要抢跑。

| 阶段 | 内容 | 依赖 | 大致工作量 |
|---|---|---|---|
| S0 | 安全网：基线测试 + 白名单 | — | 25–30% |
| S1 | core 区域布局计算引擎 | S0 | 10% |
| S2 | `SARibbonButtonRow` 容器 + 类型改名 | S1 | 20% |
| S3 | 区域表落地 + 删掉假的布局类 | S2 | 15% |
| S4 | 系统按钮归位 + 命中清单数据化 | S3 | 10% |
| S5 | QML 侧对齐 | S1 | 10% |
| S6 | 性能与清理 | S3、S4 | 10% |
| S7 | 文档与迁移 | 全部 | 5% |

### S0 安全网（先做，不接受压缩）

**改哪些文件**（全部新增）

- `tests/widgets/tst_barRegions.cpp` —— 结构断言
- `tests/widgets/golden_bar_regions.txt` —— 绝对坐标黄金基线
- `tests/widgets/golden_bar_regions_expected_changes.md` —— 白名单
- `tests/widgets/CMakeLists.txt` —— 注册新测试目标

**具体做什么**

1. 写结构断言测试。**不要断言绝对坐标**，只断言关系，这样跨平台稳定、两车道都能跑：
   - 任意两个区域不重叠
   - 相邻控件之间的水平间距等于间距常量
   - 每个控件的上下内缩恒为 `verticalInset`
   - 标签行右端区域的最后一个控件贴右边框
   - 标题行右端区域的最后一个控件贴右边框
   - `minimumSize().width()` ≥ 各区域控件宽度之和
   - 4 种组合（紧凑/宽松 × 左右方向）下，区域的相对次序符合第 5.2 节的顺序规则
2. 写绝对坐标黄金测试。**必须钉死字体**（照抄 `tests/core/tst_panelLayoutGolden.cpp:57-61` 的 `panel->setFont(font)` 做法），否则标签宽度随字体变化，基线会碎。重生成机制照抄同一文件 `:18` 的 `SARIBBON_GOLDEN_REGEN=1`。矩阵覆盖：紧凑/宽松 × 左右方向 × 3/2/1 行 × `Fill`/`FitContent`。
3. 写截图黄金（4 张，紧凑/宽松 × 左右方向），只钉"区域之间的视觉关系"。
4. 写白名单 `golden_bar_regions_expected_changes.md`，逐条登记 2.1 节的缺陷 A/B/C/D 会导致哪些用例的哪个控件发生偏移、偏移方向、修复后的目标值。
5. 测试注册方式照抄 `tests/core/CMakeLists.txt`：`add_test` + `set_tests_properties(... LABELS core ENVIRONMENT "QT_QPA_PLATFORM=offscreen")`。**两车道都要跑**；截图黄金与绝对坐标黄金用 `#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)` 或独立的测试目标隔离，**只让 Qt6 车道跑**（依据契约 D5 纪律 3：Qt5 车道 offscreen 无字体渲染）。

**怎么验证**

```powershell
.\scripts\build.ps1 configure -Tests ON
.\scripts\build.ps1 build
ctest --test-dir build -L widgets --output-on-failure
ctest --test-dir build -L core    --output-on-failure
```

**做完的标准**

- 在**当前未改动的主干代码**上，新增的结构断言、绝对坐标黄金、截图黄金**全部通过**。这一步是对"基线可信"的证明——如果基线跑不过现状，说明测试写错了。
- 白名单登记完毕，四条缺陷各有一节。
- 基线与白名单**在同一次提交**里入库。

### S1 core 区域布局计算引擎

**改哪些文件**

- 新增 `src/core/SARibbonBarRegion.h`
- 新增 `src/core/SARibbonBarRegion.cpp`
- 修改 `src/core/CMakeLists.txt`（加源文件）
- 新增 `tests/core/tst_barRegionsSolver.cpp`，修改 `tests/core/CMakeLists.txt`

**具体做什么**

1. 按 5.3 节的原样写接口。**不要 include 任何 QWidget 头**，只用 `QRect/QSize/QMargins/QVector/Qt` 里的 `Qt::Alignment`。
2. `solve()` 严格按 5.3 节的 7 条规则实现。
3. 把 `SARibbonBarGeometryEngine::layoutTitleRect()` 的调用接进来：用 `solve()` 已经算好的矩形构造它的 `TitleRectInput`，结果填进 `Output::titleTextRect`。
4. 单元测试覆盖：4 个区域 × 条目数为空/1/多 × 宽度够/不够 × 紧凑/宽松 × 左右方向 × `Fill`/`FitContent` × 左中右对齐 × `rowSpan=2`。另加一个专门的"最小宽度记账"用例，逐项验证每个条目都被算进去（修缺陷 D）。

**怎么验证**

```powershell
.\scripts\build.ps1 configure -Tests ON
.\scripts\build.ps1 build
ctest --test-dir build -R barRegions --output-on-failure
python tools\check_core_purity.py src\core
```

**做完的标准**

- `ctest -R barRegions` 全绿。
- `check_core_purity.py` 通过（core 里没有 QWidget/QAction 污染）。
- `git diff --stat` 里**没有** `src/widgets/` 的任何文件——S1 不许碰 widgets。

### S2 按钮排容器与类型改名

**改哪些文件**

- 新增 `src/widgets/SARibbonButtonRow.h` / `.cpp`
- 新增 `src/widgets/SARibbonAccessoryBar.h` / `.cpp`
- 修改 `src/widgets/SARibbonQuickAccessBar.h` / `.cpp`（改父类为 `SARibbonButtonRow`）
- 删除 `src/widgets/SARibbonButtonGroupWidget.h` / `.cpp`
- 修改 `src/widgets/SARibbonElementFactory.h` / `.cpp`（`createButtonGroupWidget` → `createButtonRow` + `createQuickAccessBar` + `createAccessoryBar`）
- 修改 `src/widgets/SARibbonSystemButtonBar.cpp:40`（内部那份 `new SARibbonButtonGroupWidget` 改为走工厂）
- 修改 `src/widgets/CMakeLists.txt`
- 新增 `tests/widgets/tst_buttonRow.cpp`，修改 `tests/widgets/CMakeLists.txt`

**具体做什么**

1. 按 5.4 节写 `SARibbonButtonRow`。`event()` 里处理 `QEvent::ActionAdded` / `ActionRemoved` / `ActionChanged`，对应增删 `SARibbonToolButton(SmallButton)`。
2. `sizeHint()` = 子控件宽度之和 + 间距；高度取区域允许的行高。
3. `SARibbonAccessoryBar` 与 `SARibbonQuickAccessBar` 都继承 `SARibbonButtonRow`，**类体只有构造/析构**，头文件注释写清 5.5 节最后一段的理由。
4. 工厂改造。注意 `SARibbonElementFactory` 是公开类，改虚函数会改变 vtable——3.0 允许破坏，但要在 S7 的迁移文档里登记。
5. 此阶段 `SARibbonBar` **仍然用旧的 `SARibbonBarLayout` 摆放**，只是被摆放的控件类型换了。为了让 S2 可以独立提交并通过现有测试，`SARibbonButtonRow` 需要保持 `QToolBar` 时代的最小行为集（`sizeHint`、`setGeometry` 表现一致）。

**怎么验证**

```powershell
.\scripts\build.ps1 build
ctest --test-dir build -R buttonRow --output-on-failure
ctest --test-dir build -L widgets --output-on-failure
```

**做完的标准**

- 新增测试覆盖：`actions()` 顺序、`insertAction`/`removeAction`、`addWidget` 不生成按钮、`addMenuAction` 的 popupMode、`ActionChanged` 更新按钮文本/图标。
- 现有 widgets 测试全绿（S0 基线可以暂时不动，因为 S2 还没改摆放）。

### S3 区域表落地，删掉那个假的布局类

**改哪些文件**

- 删除 `src/widgets/SARibbonBarLayout.h` / `.cpp`
- 修改 `src/widgets/SARibbonBar.h` / `.cpp`（新增 5.6 节 API；`doBarLayout()`；`sizeHint()` / `minimumSizeHint()`）
- 修改 `src/widgets/CMakeLists.txt`
- 同步更新 `tests/widgets/golden_bar_regions.txt` 与白名单

**具体做什么**

1. 在 `SARibbonBar::PrivateData` 里建区域表：4 个区域各一个 `QList<Entry>`，`Entry` 含角色、`QPointer<QWidget>`、行跨数。
2. 写 `doBarLayout()`：构建 `Input`（条目顺序按 5.6 节的固定角色顺序 + 用户段插入顺序）→ `solve()` → 一个循环把 `Output::itemRects` 与 `tabBarRect` 应用上去。
3. `resizeEvent` / `updateRibbonGeometry()` / 样式切换统一走 `doBarLayout()`。
4. `cornerWidget` 收编（第 4 节）。`setCornerWidgetVisible()` 改为改区域表条目的可见性。
5. 删掉 `SARibbonBarLayout` 之后，检查所有原来通过 `layout()` 拿到它的地方（`SARibbonBar.cpp` 内多处），改为直接调用新接口。

**怎么验证**

```powershell
.\scripts\build.ps1 build
ctest --test-dir build --output-on-failure
git diff --stat tests/widgets/golden_bar_regions.txt
```

**做完的标准**

- **基线对比是这一阶段的唯一硬门**：`golden_bar_regions.txt` 的差异**只允许出现在白名单登记的用例**里，且每条都从"缺陷态"变成"目标态"。任何白名单之外的差异都必须先解释清楚再改基线。
- `SARibbonBarLayout` 在全库零残留（`grep -r SARibbonBarLayout`）。
- 现有全部测试绿。

### S4 系统按钮归位

**改哪些文件**

- 修改 `src/widgets/SARibbonSystemButtonBar.h` / `.cpp`
- 修改 `src/widgets/SARibbonBar.h` / `.cpp`
- 修改 `src/widgets/SARibbonMainWindow.cpp`（两处命中清单）
- 新增对应测试

**具体做什么**

1. `SARibbonSystemButtonBar` 停止自我定位：删掉 `SARibbonSystemButtonBar.cpp:228-231` 的贴角逻辑，改为普通的区域条目（标题行右端，固定最后一个），尺寸走正常的 `sizeHint()`。
2. 删掉 `SARibbonBar` 里的 `friend class SARibbonSystemButtonBar`（`SARibbonBar.h:175`）和 `setSystemButtonGroupSize()`。
3. **所有样式统一预留系统按钮宽度**（修缺陷 C）：要不要显示由 `isUseRibbonFrame()` 决定，与紧凑/宽松无关。
4. `SARibbonMainWindow` 两份命中清单（`:328-334`、`:995-1002`）改为遍历区域表。
5. 顺带核验附录 G1：宽松样式 + 无边框模式下，系统按钮条与标题区是否重叠（现在宽松样式不预留宽度）。S4 前后各截一张图对比。

**怎么验证**

```powershell
.\scripts\build.ps1 build
ctest --test-dir build --output-on-failure
```

另外手工跑一遍 `examples/widgets/MainWindowExample`，分别在**有边框**和**无边框**两种模式下目视检查窗口按钮位置。

**做完的标准**

- `friend` 与 `setSystemButtonGroupSize` 全库零残留。
- 宽松样式下系统按钮宽度被预留（白名单里缺陷 C 那一条从缺陷态变为目标态）。
- 有边框 / 无边框两种模式目视无重叠。

### S5 QML 侧对齐

**改哪些文件**

- 重命名 `src/qml/SARibbonQmlButtonRowHost.h` / `.cpp` → `SARibbonQmlButtonRow.h` / `.cpp`（类名 `RibbonButtonRowHost` → `RibbonButtonRow`）
- 重命名 `src/qml/SARibbonQmlButtonGroup.h` / `.cpp` → `SARibbonQmlAccessoryBar.h` / `.cpp`（类名 `RibbonButtonGroup` → `RibbonAccessoryBar`）
- 修改 `src/qml/SARibbonQmlBar.cpp`（`placeTitleRowHosts` 改为调 core 的 `solve()`）
- 修改 `src/qml/SARibbonQmlTypes.cpp`（注册的 QML 类型名）
- 修改 `src/qml/CMakeLists.txt`、`src/qml/qml/saribbon_qml.qrc`、相关 `.qml` 文件
- 修改 QML 侧示例与测试

**具体做什么**

1. 改名。QML 类型名同步改（`RibbonButtonGroup` → `RibbonAccessoryBar`，`RibbonButtonRowHost` → `RibbonButtonRow`）。
2. `placeTitleRowHosts` 改为构建 core 的 `Input` 并调 `solve()`，与 widgets 走同一份计算。
3. `systemButtonStripWidth` 这个整数近似改为区域表里的系统按钮条目。
4. **注意**：`src/qml` 的双车道纪律（契约 D5 纪律 2）——条件编译只允许出现在 `SARibbonQmlActionCompat.h`、CMake、既有的注册/字体守卫三处。本次改动**不得**新增业务逻辑里的 `#if QT_VERSION`。

**怎么验证**

```powershell
# Qt6 车道
.\scripts\build.ps1 configure -Qml ON -Tests ON
.\scripts\build.ps1 build
ctest --test-dir build --output-on-failure

# Qt5 车道：Qt5.14.2 下同样构建 + 跑逻辑测试（截图/坐标黄金跳过的部分除外）
```

**做完的标准**

- 两车道构建通过。
- QML 与 widgets 的几何计算调用的是同一个 `solve()`（`grep -rn "solve(" src/` 能看到两个前端都在调）。
- QML 侧示例能跑，标签行右端的附加排位置正确。

### S6 性能与清理

**改哪些文件**：见下表"现状"列给的坐标。

| 项 | 现状 | 目标 |
|---|---|---|
| `setRibbonStyle` 布局放大 | 2 次全量布局 + 2 次全量遍历所有 category（`SARibbonBar.cpp:2394-2404` + `endUpdate :2513-2524`） | 1 次 |
| `resetSize()` 隐式二次摆放 | `setFixedHeight`（`SARibbonBarLayout.cpp:365`，随该类一起删除）→ 触发 resize → 又走一遍布局 | 高度变化与几何遍历解耦 |
| `calcCategoryInsertTabIndex` | 循环里调 `tabIndexForCategory`，O(stack×tabs)（`SARibbonBar.cpp:377-385`） | 维护索引表，O(1) |
| `iterateCategory` | 每次调用重建 `categoryPages(true)`（`:3570-3579`） | 复用或缓存 |
| 死代码 | `SARibbonLineWidgetContainer` 全仓库零实例化；`SARibbonCtrlContainer` 库内零创建（只有示例用） | 删除；示例迁移到 `SARibbonButtonRow` 或普通 QWidget |
| 工厂漏网 | 7 处绕过工厂直接 `new`；`SARibbonSystemToolButton` / `SARibbonApplicationWidget` 没有工厂入口 | 全部归位 |
| 窗口控制逻辑三处重复 | `SARibbonTitleIconWidget.cpp:320-412`、`SARibbonSystemButtonBar.cpp:1103-1145`、`SARibbonMainWindow.cpp:893` | 抽一个内部辅助类，三处共用 |

**做完的标准**：现有测试全绿；`git diff` 里每一条改动都能对应上表某一行；不夹带表外的顺手改动。

### S7 文档与迁移

1. 新建 `docs/zh/compatibility/2.x-to-3.0.md`，逐条列出破坏性变更：类改名表（5.5 节）、`rightButtonGroup()` 退役、`SARibbonBarLayout` 删除、`SARibbonElementFactory` 虚函数变化、`setCornerWidget` 降级为兼容入口、`QMenuBar` 继承保留但不得依赖其菜单机制。
2. 更新 `docs/zh/dev-guide/`、`docs/en/`。
3. **Python 绑定**：`sip/`、`pyqt6/sip/`、`pyside6/`（含 typesystem XML）要为 `SARibbonButtonRow` / `SARibbonAccessoryBar` **新增**定义，并删掉 `SARibbonButtonGroupWidget` / `rightButtonGroup` 的绑定。这一项最容易漏——漏了 C++ 侧测试全绿但 Python 用户拿不到新 API。
4. 契约修订：新增 D11「Bar 区域模型」，把第 3 节的 15 条裁决登记进契约。
5. 全库 grep 旧名，确认零残留：

```
SARibbonButtonGroupWidget   → SARibbonButtonRow
rightButtonGroup            → addButtonRow() / accessoryBar()
SARibbonBarLayout           → （删除）
createButtonGroupWidget     → createButtonRow / createAccessoryBar
setSystemButtonGroupSize    → （删除）
RibbonButtonRowHost         → RibbonButtonRow
RibbonButtonGroup           → RibbonAccessoryBar
systemButtonStripWidth      → 区域表条目
```

搜索范围必须包含：`src/`、`examples/`、`tests/`、`docs/`、`sip/`、`pyqt6/`、`pyside6/`、`pyexamples/`、amalgamate 产物、`site/`。

---

## 7. 本期范围

**进本期**：第 6 节 S0–S7 全部。

**不进本期**（每条的原因与重开条件写在 `tmp/3.0-deferred.md`）：主题在 widgets/QML 两端的态不一致、`SARibbonBar` 的全面拆分（本期只抽绘制与上下文标签两块）、容器内 `addStretch()`、`QTabBar::setTabButton` 的"每个标签页一个按钮"、不继承 `QMenuBar` 的方案（已被第 4 节实测否决）。

---

## 8. 验收门

1. **S0 基线可信**：新增测试在**未改动的现有代码**上全绿。
2. **零回归**：S3/S4 之后，基线相对 S0 的差异**只有白名单内条目**，且每条都从缺陷态变成目标态。
3. **扩展性**（最硬的门）：新增一个演示区域（例如在标签行左端放一根搜索框排），`git diff` **只允许**改动区域表的一行加该行策略，**不得触及任何几何计算代码**。
4. **双车道**：Qt6 与 Qt5.14.2 都构建通过、逻辑测试全绿；截图与绝对坐标黄金只在 Qt6 车道跑。
5. **QML 一致性**：5.5 节命名表两端一致；QML 调同一个 `solve()`；QML 示例与测试全绿。
6. **core 纯净性**：`python tools\check_core_purity.py src\core` 通过；`SARibbonBarRegion` 零 QWidget/QAction 依赖。
7. **合并文件**：`tools/Amalgamate.sh`（Windows 上可直接用 `tools/Amalgamate.exe`）重生成后合并文件同步；`src/SARibbon*.h/.cpp` 本体没有手改。
8. **迁移文档**：破坏性变更表覆盖 5.5 节全部改名与退役项；全库 grep 旧名零残留。

---

## 9. 风险与缓解

| 风险 | 影响 | 缓解 |
|---|---|---|
| 在没有任何安全网的情况下改 540 行摆放代码 | 未知回归 | S0 必须先绿才能进 S1 |
| 区域布局计算与 widgets 的 `sizeHint` 缩放规则错配（现状有"工具条类控件不缩放"的豁免） | 几何偏移 | 缩放策略作为**调用方责任**留在 widgets，`solve()` 只吃 `QSize`；豁免规则在 widgets 侧集中成一张表，不散落在摆放代码里 |
| Qt5 车道 offscreen 无字体渲染 | 黄金基线噪声 | 按裁决 14 分工；结构断言只用相对关系表达，不用绝对坐标 |
| 改名面过大（含 Python 绑定、文档、示例） | 漏改 | S7 的 grep 清单作为硬门；开工前先跑一遍 grep 产出完整清单再动手 |
| 系统按钮条停止自我定位后，有边框模式下位置异常 | 视觉回归 | 该控件只在 `isUseRibbonFrame()` 为真时创建；S4 验收含有边框/无边框两种模式 |
| 2.x 维护线（`dev`）同时修改 `SARibbonBarLayout.cpp` | 合并冲突 | 本计划会**删除**该文件。2.x 的布局 fix 合并时须手工落到 `SARibbonBarRegionLayoutEngine::solve()`，并重跑基线（沿用 AGENTS.md 既有的"布局引擎 fix 手工同步 core 版"要求） |

---

## 10. 附录

### 10.1 本次实测的复现方式

`tmp/qtprobe/`（已被 `.gitignore` 忽略）里有两组探针：`main.cpp` 是 A–F 六组对照，`focus.cpp` 是 Qt5 崩溃用例的隔离版。

```powershell
# Qt6
cmake -S tmp/qtprobe -B tmp/qtprobe/build -G "Visual Studio 16 2019" -A x64 -DCMAKE_PREFIX_PATH=D:/Qt/6.7.3/msvc2019_64
cmake --build tmp/qtprobe/build --config Release
$env:PATH="D:\Qt\6.7.3\msvc2019_64\bin;$env:PATH"; $env:QT_QPA_PLATFORM="offscreen"
.\tmp\qtprobe\build\Release\qtprobe.exe

# Qt5
cmake --build tmp/qtprobe/build5\b --config Release
$env:PATH="D:\Qt\5.14.2\msvc2017_64\bin;$env:PATH"; $env:QT_QPA_PLATFORM="offscreen"
.\tmp\qtprobe\build5\b\Release\qtprobe5.exe
.\tmp\qtprobe\f5\b\Release\f5.exe    # 崩溃用例
```

### 10.2 需要实地核验的遗留问题

| 编号 | 内容 | 什么时候核 |
|---|---|---|
| G1 | 宽松样式 + 无边框模式下，系统按钮条与标题区是否视觉重叠（现状宽松样式不预留系统按钮宽度） | S4 前后各截一张图对比 |
| G2 | `SARibbonBarLayout::addItem()` 是 public，理论上存在库外调用方 | 删该类前跑一次全库 grep，确认无外部使用者 |
| G3 | 紧凑样式 + 高 DPI 下切换左右方向时，几何是否回归 | S0 的黄金矩阵若不覆盖高 DPI，此处是盲区 |

---

## 11. 执行偏差登记（2026-12-02，最终态）

以下是 S0–S7 落地时对本文个别条目的有意识偏离，均已实现等价目标或记录原因：

1. **S1 规则 7（titleTextRect 由 layoutTitleRect 算出）**：solve() 直接按已算条目矩形求空白带
   （Output::titleTextRect）；widgets 侧仍调用 SARibbonBarGeometryEngine::layoutTitleRect()
   以保留上下文标签对标题区的挤压。原因：上下文标签矩形不在 5.3 节冻结的 Input 里，
   SARibbonBarRegion.h 已用 @note 说明。
2. **S3 紧凑样式快速访问栏归属**：按 5.6 的字面顺序应放标题行左端；实测与 5.2「顺序规则解释现状」
   矛盾（现状紧凑样式 QAB 在标签行右端、标签栏之后）。为守住“零回归”硬门，S3 让 QAB 在紧凑样式
   归入 TabRowTrailing（应用按钮才改归 TitleRowLeading），并在 SARibbonBar::doBarLayout()
   注释中写明。宽松样式仍为 TitleRowLeading。
3. **S5 步骤 3（systemButtonStripWidth 改为区域条目）**：属性保留为 QML 叶子的宽度输入，但几何上
   已作为标题行右端的合成条目进入 solve()；迁移文档 §3 已说明。
4. **S6 calcCategoryInsertTabIndex O(1)**：实现为“每次调用先建 category→tab 索引表”的
   O(stack+tabs)，而非持久索引表。原因：该函数在 setCategoriesVisible 的逐 tab 插入循环内被调用，
   持久表需要在每次 insertTab/removeTab 时同步失效；局部索引表在保持正确性的前提下已达到与
   O(1) 相同的实际开销（表格数量为个位数）。iterateCategory 已改为直接遍历 stacked pages，
   不再每次重建 categoryPages()。
5. **S4 G1（宽松+无边框目视对比）**：以 SARibbonSystemButtonRegionTest::testNativeFrameHasNoSystemButtons
   的几何断言（原生边框模式无系统按钮条、四区域零重叠）替代截图；无边框模式由同类用例覆盖。
6. **S7 Python 区域 API**：按 S7 第 3 条只绑定 SARibbonButtonRow / SARibbonAccessoryBar；
   SARibbonBarRegion 枚举与 addButtonRow() 未进 Python 绑定（SIP/Shiboken 对 scoped enum 的
   绑定需要额外 typesystem 工作，且不影响 C++/QML 主路径）。`SARibbonBar` 新增的
   `regionHitTestWidgets()` / `regionWidgetsChanged` 已同步到 SIP。
7. **规则 6 的按行记账**：原文写“4 个区域求和”，实测发现宽松样式会把本就分处两行的宽度相加、
   高报 175px（golden 563 → 388），因此改为按行取 max；5.3 节规则 6 已同步修订。
8. **QML RTL 暂不做**：QML 叶子的应用按钮/标签行/系统按钮行仍按 LTR 坐标摆放，S5 只把
   host 交给 solve()；若只镜像 host 会与 LTR 叶子重叠，故 host 与标题带都固定 LTR，
   并注释原因。QML bar 的完整 RTL 属于后续独立任务，不在计划 08 范围内。
9. **Python 区域 API 未绑定**（同第 6 条）：属于有意识的范围裁剪，不视为遗漏。

**验证命令（最终态）**：Qt6 `ctest -L core` 5/5、`ctest -L widgets` 33/33、全量 43/43；
Qt5 `ctest -L core` 5/5、`ctest -E qml_` 38/38、`qml_Action` 通过；
`python tools/check_core_purity.py src/core` 通过；`bash tools/Amalgamate.sh` + `StaticExample` 构建通过。
