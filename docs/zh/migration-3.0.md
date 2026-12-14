# SARibbon 3.0 迁移指南

> 适用于从 SARibbon 2.x（≤2.9.5）升级到 3.0 的用户。

## 摘要

3.0 是一次**破坏性**大版本重构：控件类名、大部分公共 API、信号与行为保持不变（布局算法
经黄金几何测试证明与 2.9.5 逐字节一致），但**构建系统入口全部改名，且不保留任何 2.x 兼容层**。
迁移分两步：先按本文改 CMake 与 include 路径，再按
[兼容性清单](compatibility/2.x-to-3.0.md) 处理被删除的类与 API。

## 构建要求

| 项 | 2.x | 3.0 |
|----|-----|-----|
| CMake | 3.15+ | **3.21+** |
| Qt | 5.12+ | **5.15+** |
| C++ | C++14（frameless 时 C++17） | **C++17**（全模块统一） |
| qmake | 构建已移除（v2.6.3 起），仍有 `.pri` 引入 | **完全不支持**：`.pro` / `.pri` 全部删除，qmake 工程请用合并文件 |

## include 路径（必须改）

3.0 安装树只有 `include/SARibbonCore/`、`include/SARibbonWidgets/`（构建 QML 时再加
`include/SARibbonQml/`）。`include/SARibbonBar/` 目录不再存在，旧的扁平包含与路径式包含
都会直接编译失败，没有转发头、没有兼容别名。

| 2.x 写法 | 3.0 写法 |
|----------|----------|
| `#include "SARibbonBar.h"`（扁平，2.x 的导出 include 根） | `#include <SARibbonWidgets/SARibbonBar.h>` |
| `#include <SARibbonBar/SARibbonBar.h>` | `#include <SARibbonWidgets/SARibbonBar.h>` |
| `#include <SARibbonBar/colorWidgets/SAColorToolButton.h>` | `#include <SARibbonWidgets/colorWidgets/SAColorToolButton.h>` |
| `#include <SARibbonBar/SARibbonBarVersionInfo.h>` | `#include <SARibbonWidgets/SARibbonBarVersionInfo.h>` |
| —（core 头 2.x 与 widgets 混放） | `#include <SARibbonCore/...>`：枚举、palette、metrics、布局引擎等 |

迁移时的机械做法：把旧工程里所有 `#include "SARibbonXxx.h"` / `#include <SARibbonBar/SARibbonXxx.h>`
统一替换为 `#include <SARibbonWidgets/SARibbonXxx.h>`；若头文件在 3.0 里属于 core
（`SARibbonEnums.h`、`SARibbonThemePalette.h`、`SARibbonMetrics.h`、`SARibbonQt5Compat.hpp` 等），
改成 `<SARibbonCore/...>` 亦可（`SARibbonWidgets` 的 target 会传递 `include/`，两种路径都能解析）。

## CMake 消费（必须改）

```cmake
# 2.x
find_package(SARibbonBar REQUIRED)
target_link_libraries(app PRIVATE SARibbonBar::SARibbonBar)

# 3.0
find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)   # 或 Core / Qml
target_link_libraries(app PRIVATE SARibbon::Widgets)
```

- 包名只有 `SARibbon`；`lib/cmake/SARibbonBar/` 不再安装，`find_package(SARibbonBar)` 直接失败。
- 目标只有 `SARibbon::Core` / `SARibbon::Widgets` / `SARibbon::Qml`；
  `SARibbonBar` 与 `SARibbonBar::SARibbonBar` 不再存在（包括树内 `add_subdirectory` 场景）。
- 多模块：`SARibbon::Widgets` 会传递依赖 `SARibbon::Core`，一般只需链 `SARibbon::Widgets`；
  只用枚举/palette/metrics 的纯计算模块可以只链 `SARibbon::Core`。

## 构建选项改名

| 2.x | 3.0 |
|-----|-----|
| `BUILD_TESTS` | `SARIBBON_BUILD_TESTS`（旧名兼容一版） |
| — | `SARIBBON_BUILD_WIDGETS`（core-only 组合构建） |
| — | `SARIBBON_BUILD_QML`（默认 OFF） |
| — | `SARIBBON_INSTALL`（add_subdirectory 嵌入场景可 OFF） |

## API 破坏性变更（3.0 API 冻结前重构）

### 放置属性通道废除（计划 07）

2.x 把放置参数（行占比/弹出模式/按钮样式）经 `_sa_RowProportion` 等 QAction 动态属性走私，
`SARibbonPanel` 的六个静态属性读写函数族已**删除**：

- `SARibbonPanel::setActionRowProportionProperty` / `getActionRowProportionProperty`
- `SARibbonPanel::setActionToolButtonPopupModeProperty` / `getActionToolButtonPopupModeProperty`
- `SARibbonPanel::setActionToolButtonStyleProperty` / `getActionToolButtonStyleProperty`

迁移：**改用带参重载**。`addAction(act, rp)` / `addAction(act, popMode, rp)` /
`addLargeAction` / `addMediumAction` / `addSmallAction`（含 popMode 重载）的签名与语义不变，
"先 `setActionRowProportionProperty` 再 `addAction`"的用法直接删除属性设置行即可。
放置参数现在是面板私有的放置记录，同一 action 进两个面板给不同比例互不覆盖。

### 命令级 isCanCustomize 标记归置（计划 07）

QAction 上的 `_sa_isCanCustomize` 动态属性通道对**命令级**标记不再使用：改由
`SARibbonActionsManager::setCanCustomize(act)` / `isCanCustomize(act)` 持有（未注册进
管理器的 action 恒不可定制）。category/panel 的 `isCanCustomize` 仍为 Q_PROPERTY，不变。

## 单文件发行

2.x 的 `src/SARibbon.h/.cpp` 不再存在。3.0 的合并产物是两对文件（均不随仓库提交）：

- `SARibbonWidgets.h/.cpp`：core + widgets，绝大多数应用只需要这一对；
- `SARibbonCore.h/.cpp`：仅 core，供不使用 widgets 的工程使用。

获取方式：

```bash
# 在仓库根目录生成到 src/（4 个产物，已被 .gitignore 忽略）
bash tools/Amalgamate.sh
# Windows PowerShell 等价写法
pwsh -File tools/Amalgamate.ps1
```

或从 GitHub Release 附件下载发布时提供的 4 个文件/打包 zip。StaticExample 已改为守卫式构建：
产物缺失时警告并跳过，不影响其余示例构建。

## qmake 已移除

3.0 **不提供 qmake 支持**：`cmake/*.pri`、`importSARibbonBarLib.pri` 等 qmake 引入文件已删除，
仓库也不再有 SARibbon 自身的 `SARibbon.pro`。qmake 工程若必须使用 SARibbon，只能自行把 `SARibbonWidgets.h` /
`SARibbonWidgets.cpp` 加入 `HEADERS` 与 `SOURCES`（需 C++17 和 moc），不再有官方 qmake 构建/引入路径。
这也是对 v2.6.3“移除 qmake 构建”的收尾：2.x 遗留的 `.pri` 引入在 3.0 一并删除。

## Python 绑定

三轨发行名与导入名全部不变（`PyQtSARibbon` / `PyQt6SARibbon` / `PySideSARibbon`），
版本号 3.0.0。绑定内部改为编译三模块源码树（含 core 头镜像机制），用户侧无感知。

## 术语说明

- `SARibbonPannel` 拼写问题**已于 2.9.x 修正**（`SARibbonPanel`），3.0 无需任何别名。
- 度量对照（tabBarHeight/categoryHeight 等 7 项）与 2.9.5 逐项相等，见
  [docs/3.0/metrics-comparison.md](../3.0/metrics-comparison.md)。

## QML（新增能力）

3.0 新增 `SARibbonQml` 模块（`import SARibbon 3.0`）：C++ 结构宿主驱动与 widgets
完全相同的 core 布局引擎，QML 只做视觉。应用侧在 `engine.load()` 前调用一次：

```cpp
saRibbonRegisterQmlTypes(&engine);
```

注意：单例注册使用回调式 API，多引擎场景安全；详见 QML 开发文档。

## QAction 命令层（widgets ↔ QML 迁移故事）

3.0 的两个前端共享**同一命令模型**：QAction 是唯一命令抽象（架构契约 D1）。
widgets 应用转 QML：**后端 QAction 创建/连接/快捷键/状态管理代码零改动**，QML 只写
视图声明：

```cpp
// C++ 后端（widgets 版与 QML 版完全一致）
mActionSave = new QAction(QIcon(":/save.svg"), tr("Save"), this);
mActionSave->setShortcut(QKeySequence("Ctrl+S"));
mActionSave->setCheckable(true);
```

```qml
// QML 视图——命令以 action 属性绑定，放置参数在按钮实例上
RibbonPanel {
    panelTitle: qsTr("Main")
    RibbonToolButton { action: backend.actionSave; proportion: Ribbon.Large }
}
```

反向（QML → widgets）同理：`RibbonAction`（QAction 派生）持有的命令可经
`QAction::icon/text/triggered` 直接喂给 widgets 面板。同一 QAction 可出现在面板、
快速访问栏、菜单与画廊的任意多个位置，每处一个独立视图，状态天然同步；
`QAction::shortcut` 经 bar 级匹配器真实触发（与 QML `Shortcut` 类型不双触发）。
定制体系按 action 的 `objectName` 寻址，两前端的 customize XML 互认。

纯声明按钮（无 action）保持一等公民语义（对应 widgets `addWidget`），
菜单为 QAction 列表（`menuActions`），2.x 的 `RibbonMenuItem` 类型已移除。
