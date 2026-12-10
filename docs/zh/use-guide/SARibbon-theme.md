# SARibbon主题切换

- ✅ **8 个系列、30 套内置主题**：Modern（5+5 历史变体）、Engineering（6）、High Contrast（3）、Windows 7（2）、Office 2013（2）、Office 2016（3）、Classic（2）、Tonal（2），一键切换
- ✅ **系列描述表**：家族归属、显示名、调色板/QSS 模板路径、页签指示器、深色标记、标签边距、上下文颜色统一由 `SA::SARibbonThemeData` 提供，主题选择器无需自己维护列表
- ✅ **运行时动态切换**：通过 `setRibbonTheme()` 即时更换主题，无需重启
- ✅ **QSS样式设置**：内置主题 QSS 由模板+调色板生成，详见下方「模板+调色板架构」
- ✅ **完全自定义主题**：基于QSS编写任意风格，参见 [自定义Ribbon主题](./design-your-theme.md)
- ✅ **JSON调色板配置**：通过调色板JSON文件自定义颜色，无需编辑QSS，参见 [JSON主题配置指南](./json-theme-config.md)

## 主题切换流程

```mermaid
flowchart TD
    A[调用 setRibbonTheme] --> B{是否有自定义 QSS?}
    B -->|否| C[直接应用内置主题 QSS]
    B -->|是| D[先调用 setRibbonTheme 设置内置主题]
    D --> E[再调用 setStyleSheet 合并自定义QSS]
    C --> G[界面更新完成]
    E --> G
```

SARibbon 提供了多种内置主题，主题定义在`SARibbonTheme`枚举类中。数值 0-9 是 2.x 的历史主题，必须保持数值不变以保证源码与二进制兼容；3.0 新增系列从它们之上以十个为一组分配：

```cpp
enum class SARibbonTheme
{
    // 2.x 历史主题（数值属于 2.x API 约定，不得变更）
    RibbonThemeWindows7 = 0,
    RibbonThemeOffice2013,
    RibbonThemeOffice2016Blue,
    RibbonThemeOffice2016Green,
    RibbonThemeOffice2016Dark,
    RibbonThemeOffice2021Blue,
    RibbonThemeOffice2021Green,
    RibbonThemeOffice2021Dark,
    RibbonThemeDark,
    RibbonThemeDark2,

    // Modern 系列
    RibbonThemeModernLight = 100,
    RibbonThemeModernBlue,
    RibbonThemeModernGreen,
    RibbonThemeModernDark,
    RibbonThemeModernMidnight,

    // Engineering 系列
    RibbonThemeEngineeringLight = 200,
    RibbonThemeEngineeringDark,
    RibbonThemeEngineeringSilver,
    RibbonThemeEngineeringAmber,
    RibbonThemeEngineeringBlueprint,
    RibbonThemeEngineeringDrafting,

    // High Contrast 系列
    RibbonThemeHighContrastYellow = 300,
    RibbonThemeHighContrastCyan,
    RibbonThemeHighContrastWhite,

    // Classic 系列
    RibbonThemeClassicBlue = 400,
    RibbonThemeClassicSilver,

    // Tonal 系列
    RibbonThemeTonalLight = 500,
    RibbonThemeTonalDark,

    // Windows 7 / Office 2013 的 3.0 变体
    RibbonThemeWindows7Aero = 600,
    RibbonThemeOffice2013White = 700,

    RibbonThemeUserDefine = 1000
};
```

!!! info "默认主题"
    `SARibbonTheme::RibbonThemeOffice2021Blue` 是 SARibbon 的默认主题，在 `SARibbonMainWindow` 和 `SARibbonWidget` 的 PrivateData 初始化器中显式设置。

## 主题系列与描述表

`SARibbonThemeFamily` 描述主题的结构设计语言（同系列共用一份 QSS 模板，仅调色板不同），`SA::SARibbonThemeData` 是唯一的描述表，提供系列归属、显示名、调色板/模板路径、页签指示器、深色标记、标签边距、上下文标签颜色与基线色：

```cpp
// 主题选择器：按系列分组列出全部内置主题
for (SARibbonThemeFamily family : SA::SARibbonThemeData::families()) {
    for (SARibbonTheme theme : SA::SARibbonThemeData::themesOfFamily(family)) {
        combo->addItem(SA::SARibbonThemeData::themeDisplayName(theme), static_cast<int>(theme));
    }
    combo->insertSeparator(combo->count());
}

// 深色判断（图标染色、窗口按钮图元颜色等 QSS 表达不了的判断）
const bool dark = SA::SARibbonThemeData::isDarkTheme(theme);
const bool darkHeader = SA::SARibbonThemeData::isDarkHeaderTheme(theme);
```

`SARibbonTabIndicator` 是系列的结构特征而非调色板颜色：Modern 使用下划线、Tonal 使用胶囊，其余系列由 QSS 填充选中页签。`applyRibbonTheme()` 会依据描述表设置 `SARibbonTabBar::setTabIndicatorStyle()` 与指示器颜色（取自调色板的 `tab-accent` 标记）。

Office 2021 / Dark / Dark2 归入 Modern 系列（3.0 把它们并入了该系列），调色板与模板仍沿用 2.x 的既有文件，因此升级后既有应用的观感不变。

## 主题总览

下图由 `MainWindowExample` 一键生成：窗口只创建一次，仅切换主题，因此每行的几何完全一致，差异只来自主题本身（标题栏 + 标签栏 + 面板区）：

![SARibbon主题总览](../../assets/screenshot/theme-gallery.png)

重新生成：

```powershell
.\scripts\capture-theme-gallery.ps1
# 输出：docs/assets/screenshot/theme-gallery.png
```

脚本会自动定位（或构建）`MainWindowExample`，调用其 `--capture-themes` 模式把全部 30 套内置主题纵向排布成一张 PNG（按 `SARibbonThemeData::families()` 的家族顺序分组）。也可直接运行：

```powershell
build\bin\Release\MainWindowExample.exe --capture-themes out\themes.png --capture-width 1600
```

    当操作系统处于暗色模式（Dark Mode）且当前主题为 `RibbonThemeOffice2021Blue` 时，SARibbon 会自动切换至 `RibbonThemeDark`。检测在构造函数中完成，主题的兜底重应用通过 `QTimer::singleShot(0)` 延迟到事件循环启动后执行，确保 `QApplication` 上下文完整可用。

    若不希望主题跟随系统颜色模式自动切换，可在构造窗口之前调用 `SA::setEnableSystemDarkModeAutoSwitch(false)` 关闭，详见 [关闭系统暗色模式自动切换](#关闭系统暗色模式自动切换)。

通过`SARibbonMainWindow::setRibbonTheme`/`SARibbonWidget::setRibbonTheme`函数，可以设置Ribbon的主题，此函数的参数为`SARibbonTheme`对象

!!! warning "注意"
    某些Qt版本，在构造函数设置主题会不完全生效，可以使用QTimer投放到队列最后执行：
    ```cpp
    MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
    {
        ...
        QTimer::singleShot(0, this, [ this ]() {
            this->setRibbonTheme(SARibbonTheme::RibbonThemeDark);
        });
    }
    ```

!!! tip "根本原因"
    `setRibbonTheme()` 包含两个阶段：QSS 加载（`setStyleSheet()`）和后续程序调整（Tab 边距、上下文颜色、基线颜色）。`setStyleSheet()` 会调度异步样式重计算，后续调整依赖子控件树完全实例化且 QSS 已生效。在构造函数阶段，Qt 样式引擎尚未完成异步操作，导致调整无法正确应用。`QTimer::singleShot(0)` 将设置推迟到事件循环开始后，确保所有子控件已构建、样式引擎已处理完毕。这也是暗色模式自动检测需要延迟执行的原因。

各个主题效果如下图所示：

win7主题：

![SARibbon-theme-win7](../../assets/screenshot/SARibbon-theme-win7.png)

office2013主题：

![SARibbon-theme-office2013](../../assets/screenshot/SARibbon-theme-office2013.png)

office2016蓝色主题：

![SARibbon-theme-office2016](../../assets/screenshot/SARibbon-theme-office2016.png)

office2016绿色主题 <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2016-green](../../assets/screenshot/SARibbon-theme-office2016-green.png) -->

office2016深色主题 <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2016-dark](../../assets/screenshot/SARibbon-theme-office2016-dark.png) -->

office2021蓝色主题：

![SARibbon-theme-office2021](../../assets/screenshot/SARibbon-theme-office2021.png)

office2021绿色主题 <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2021-green](../../assets/screenshot/SARibbon-theme-office2021-green.png) -->

office2021深色主题 <!-- TODO: add screenshot -->  
<!-- ![SARibbon-theme-office2021-dark](../../assets/screenshot/SARibbon-theme-office2021-dark.png) -->

dark主题：

![SARibbon-theme-dark](../../assets/screenshot/SARibbon-theme-dark.png)

dark2主题：

![SARibbon-theme-dark2](../../assets/screenshot/SARibbon-theme-dark2.png)

## 主题对照表

| 枚举值 | 风格说明 | 适用场景 |
|--------|---------|---------|
| `RibbonThemeOffice2013` | Office 2013 经典白色 | 追求简洁明亮风格 |
| `RibbonThemeOffice2016Blue` | Office 2016 蓝色调 | 商务/企业应用 |
| `RibbonThemeOffice2016Green` | Office 2016 绿色调 | 环保/健康类应用 |
| `RibbonThemeOffice2016Dark` | Office 2016 深色 | 低光环境使用 |
| `RibbonThemeOffice2021Blue` | Office 2021 蓝色调 | 现代化界面设计 |
| `RibbonThemeOffice2021Green` | Office 2021 绿色调 | 环保/健康类应用 |
| `RibbonThemeOffice2021Dark` | Office 2021 深色 | 低光环境使用 |
| `RibbonThemeWindows7` | Windows 7 经典 | 兼容传统风格 |
| `RibbonThemeDark` | 暗色主题 | 长时间使用/夜间模式 |
| `RibbonThemeDark2` | 暗色主题（变体） | 对比度更高的暗色需求 |
| `RibbonThemeModernLight` / `ModernBlue` / `ModernGreen` / `ModernDark` / `ModernMidnight` | Modern 系列：Fluent 风格扁平界面，蓝/绿/深色变体，选中页签带下划线指示器 | 现代化应用、追求 Fluent 观感 |
| `RibbonThemeEngineeringLight` / `Dark` / `Silver` / `Amber` / `Blueprint` / `Drafting` | Engineering 系列：紧凑方正的工业 toolstrip，白/石墨/银/琥珀/蓝图/绘图纸变体 | 工业、CAD、仪器控制界面 |
| `RibbonThemeHighContrastYellow` / `Cyan` / `White` | High Contrast 系列：无障碍高对比（黑底黄/青、白底黑） | 无障碍与强光环境 |
| `RibbonThemeClassicBlue` / `ClassicSilver` | Classic 系列：2007 时代光泽标题栏与渐变页签 | 复古 Ribbon 风格 |
| `RibbonThemeTonalLight` / `TonalDark` | Tonal 系列：层叠表面 + 胶囊页签指示器 | Material 风格分层界面 |
| `RibbonThemeWindows7Aero` | Windows 7 Aero 变体（光泽浅色） | 经典 Aero 观感 |
| `RibbonThemeOffice2013White` | Office 2013 White 变体（纯白扁平） | 简洁明亮风格 |

## 主题API摘要

| 方法 / 属性 | 所属类 | 说明 |
|-------------|--------|------|
| `setRibbonTheme(SARibbonTheme)` | SARibbonMainWindow / SARibbonWidget | 设置Ribbon主题 |
| `ribbonTheme()` → `SARibbonTheme` | SARibbonMainWindow / SARibbonWidget | 获取当前主题 |
| `Q_PROPERTY(ribbonTheme)` | SARibbonMainWindow / SARibbonWidget | 主题属性，可通过QSS或代码绑定 |
| `families()` / `themesOfFamily()` / `themeFamily()` | SA::SARibbonThemeData | 系列列表、系列内主题、主题所属系列 |
| `themeDisplayName()` / `familyDisplayName()` | SA::SARibbonThemeData | 主题与系列的英文显示名 |
| `themePalettePath()` / `themeTemplatePath()` | SA::SARibbonThemeData | 主题的调色板 JSON 与 QSS 模板资源路径 |
| `themeTabIndicator()` | SA::SARibbonThemeData | 主题的选中页签指示器样式 |
| `isDarkTheme()` / `isDarkHeaderTheme()` | SA::SARibbonThemeData | 整体深色 / 深色或彩色标题栏 |
| `themeMargins()` / `themeContextColorList()` / `themeContextHighlight()` / `themeBaselineColor()` | SA::SARibbonThemeData | 标签边距、上下文颜色、高亮函数、基线色 |
| `setTabIndicatorStyle(SARibbonTabIndicator)` / `setTabUnderlineColor(QColor)` | SARibbonTabBar | 选中页签指示器样式与颜色 |
| `themePalette()` / `themeApplicationStyleSheet()` / `applyThemeToApplication()` | SA 命名空间（SARibbonThemeManager.h） | 生成/应用让非 ribbon 窗口跟随主题的调色板与 QSS，详见「让整个应用跟随 Ribbon 主题」 |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` | SA 命名空间（SARibbonUtil.h） | 开闭系统暗色模式触发的默认主题自动切换，默认开启 |
| `SA::isEnableSystemDarkModeAutoSwitch()` | SA 命名空间（SARibbonUtil.h） | 查询系统暗色模式自动切换是否开启 |

### SARibbonWidget 说明

`SARibbonWidget` 同样提供 `setRibbonTheme()` 方法和 `Q_PROPERTY(ribbonTheme)`，使用方式与 `SARibbonMainWindow` 一致。

**重要差异**：`SARibbonWidget::setRibbonTheme()` 不会调用 `setContextCategoryColorHighLight()`，上下文类别高亮函数会保留上一次主题设置的值，而非随主题更新。而 `SARibbonMainWindow` 会根据主题切换相应的高亮函数（`cs_vibrantHighlight`、`cs_darkerHighlight`、或 Office2021Blue 专属 lambda）。

### 无 themeChanged 信号

SARibbon 当前没有 `themeChanged` 信号。如需监听主题变化，有两种变通方式：

1. 在子类中重写 `setRibbonTheme()` 方法，在调用基类方法后处理自定义逻辑。
2. 如果通过 ComboBox 切换主题（参见上方「动态切换主题示例」），直接连接 ComboBox 的 `currentIndexChanged` 信号即可。

!!! note "构造函数中设置主题的时机"
    某些Qt版本在构造函数中直接调用 `setRibbonTheme()` 可能不完全生效，原因是QSS在构造阶段尚未完全加载。推荐使用 `QTimer::singleShot(0)` 将主题设置延迟到事件循环开始后执行。

## 动态切换主题示例

以下代码演示如何通过一个 ComboBox 动态切换主题（参考 `example/MainWindowExample`）：

```cpp
void MainWindow::onThemeChanged(int index)
{
    SARibbonTheme theme = static_cast<SARibbonTheme>(index);
    setRibbonTheme(theme);
    // 如果程序有自定义的QSS，需要在设置主题后再叠加
    if (!m_customStyleSheet.isEmpty()) {
        // setRibbonTheme会自动应用内置主题QSS
        // 注意：setStyleSheet会替换（而非追加）窗口的样式表，因此自定义QSS会覆盖内置主题样式
        this->setStyleSheet(m_customStyleSheet);
    }
}
```

## 关闭系统暗色模式自动切换

`SARibbonMainWindow` 和 `SARibbonWidget` 构造时会检测操作系统的颜色模式：若系统处于暗色模式且当前主题为默认的 `RibbonThemeOffice2021Blue`，将自动切换为 `RibbonThemeDark`。

若不希望主题跟随系统颜色模式自动切换（例如程序自身提供主题配置），可在构造任何窗口之前调用 `SA::setEnableSystemDarkModeAutoSwitch(false)` 全局关闭：

```cpp
#include "SARibbonUtil.h"

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    // 关闭系统暗色模式自动切换，默认主题不再被替换为 RibbonThemeDark
    SA::setEnableSystemDarkModeAutoSwitch(false);
    MainWindow w;  // SARibbonMainWindow 子类
    w.show();
    return a.exec();
}
```

!!! note "说明"
    - 该开关默认开启，保持既有行为不变
    - 开关为进程级全局设置，只影响之后构造的 `SARibbonMainWindow` / `SARibbonWidget`，因此必须在构造窗口之前调用
    - 显式的 `setRibbonTheme()` 调用不受此开关影响，仍可随时手动切换任意主题

## 让整个应用跟随 Ribbon 主题（停靠窗口 / MDI / 对话框）

`setRibbonTheme()` 只把 QSS 设置到 ribbon 所在窗口，覆盖的是 `SARibbon*` 控件。停靠窗口内容、MDI 工作区、对话框、菜单和普通输入控件使用的是**应用调色板**，所以默认不会跟着 ribbon 主题变化。让它们联动需要补齐两半：

| 机制 | 来源 | 覆盖对象 |
|------|------|----------|
| `QPalette` | `SA::themePalette(theme)`（由主题调色板 JSON 生成） | 所有用调色板取色的标准控件：文本/背景/输入框/按钮文字/选中色/禁用态 |
| 应用级 QSS | `SA::themeApplicationStyleSheet(theme)`（`theme-application.qss` + 调色板标记） | 平台样式不响应调色板的部分：停靠窗口标题、页签、菜单、MDI 工作区底色、标准输入控件及其下拉/微调箭头 |

最简用法（参见 `example/MainWindowExample`）：把当前主题同时应用给 QApplication，并订阅 `ribbonThemeChanged`：

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>
#include <QMdiArea>

MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
{
    // ... 构建界面 ...

    connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, [ this ](SARibbonTheme theme) {
        SA::applyThemeToApplication(theme);
        // QMdiArea 用自己的 background 画刷绘制工作区，调色板与 QSS 都改不了它
        for (QMdiArea* mdi : findChildren< QMdiArea* >()) {
            mdi->setBackground(qApp->palette().color(QPalette::Window));
        }
    });
    // 启动时也应用一次（内置主题默认是 Office 2021 Blue）
    SA::applyThemeToApplication(ribbonTheme());
}
```

如果应用自己已有全局样式表，不要用 `applyThemeToApplication()`（它会替换 `qApp->styleSheet()`），而是取出两部分自行合并：

```cpp
qApp->setPalette(SA::themePalette(theme));
qApp->setStyleSheet(SA::themeApplicationStyleSheet(theme) + "\n" + myApplicationQss);
```

`themePalette()` 的映射关系：`content-bg → Window/Button`、`text-color → WindowText/Text/ButtonText`、`input-bg → Base`、`selection-bg → Highlight`（前景自动取可读色）、`menu-border/border-color → 边框`；`Disabled`/`Inactive` 颜色组也按主题生成，因此禁用控件和失焦窗口不会退回系统浅色。

!!! note "QMdiSubWindow 的标题栏"
    MDI 子窗口的标题栏（以及最小化/还原/关闭按钮）由平台样式绘制，**既不响应 QSS 也不响应 QPalette**。上例只保证工作区底色、子窗口内容和停靠窗口联动；如果连子窗口标题栏也要跟随主题，需要换用由调色板驱动的样式（如 Fusion）：

    ```cpp
    if (SA::SARibbonThemeData::isDarkTheme(theme)) {
        QApplication::setStyle(QStyleFactory::create("Fusion"));
    }
    ```

    使用 Fusion 时，`QMdiSubWindow` 会在构造时取当时的调色板状态：运行时切换主题后，已存在的子窗口标题栏可能保留旧色，重新创建子窗口（或重启）后一致。建议在构造主窗口之前先调用 `SA::applyThemeToApplication(initialTheme)`。

| API | 头文件 | 说明 |
|-----|--------|------|
| `SA::themePalette(SARibbonTheme)` | `SARibbonThemeManager.h` | 生成与内置主题匹配的 `QPalette` |
| `SA::themeApplicationStyleSheet(SARibbonTheme)` | `SARibbonThemeManager.h` | 生成非 ribbon 控件的 QSS 层（可自行合并） |
| `SA::applyThemeToApplication(SARibbonTheme)` | `SARibbonThemeManager.h` | 一次性设置应用调色板 + 非 ribbon QSS 层 |
| `SARibbonGallery::setDarkSurface(bool)` | `SARibbonGallery.h` | 手动切换 Gallery 分页按钮的深/浅字形（主题引擎会自动调用） |

!!! warning "自定义主题"
    `RibbonThemeUserDefine` 没有内置调色板 JSON，以上三个函数对它不做任何事（返回空 QSS / 默认调色板 / 空操作）。自定义主题的调色板与应用级样式表需要应用自行管理。

## QSS合并说明

SARibbon的主题是通过QSS实现的。如果你的窗口已经存在QSS样式，需要将你的QSS样式和Ribbon的QSS样式进行合并，否则后设置的样式会覆盖之前的样式。

合并方法：

```cpp
// 方法一：先调用 setRibbonTheme 设置内置主题
// setRibbonTheme会自动应用内置主题的QSS到窗口
setRibbonTheme(SARibbonTheme::RibbonThemeOffice2021Blue);
// 之后设置自定义QSS（注意：setStyleSheet会替换窗口样式表，自定义QSS将覆盖内置主题样式）
this->setStyleSheet(loadMyCustomStyleSheet());

// 方法二：如果你不需要内置主题，完全使用自定义QSS
// 参考 example/MatlabUI 的实现方式
QFile file(":/theme/my-theme.qss");
if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    this->setStyleSheet(QString::fromUtf8(file.readAll()));
}
```

!!! tip "提示"
    使用 `SA::getBuiltInRibbonThemeQss(SARibbonTheme)`（声明于 `SARibbonUtil.h`）可获取任意内置主题的完整 QSS 字符串。该函数加载模板 + 默认调色板并返回所有标记已替换的完整样式表。适用于调试或作为自定义主题覆盖的起点：

    ```cpp
    QString qss = SA::getBuiltInRibbonThemeQss(SARibbonTheme::RibbonThemeOffice2021Blue);
    // qss 包含 theme-base.qss + 已解析的 office2021 模板（调色板颜色已替换）
    ```

!!! tip "提示"
    内置主题模板位于 `src/SARibbonBar/resource/templates/`，调色板位于 `src/SARibbonBar/resource/palettes/`，可直接参考这些文件编写自定义主题。如需完全自定义主题，请参阅 [自定义Ribbon主题](./design-your-theme.md)。如需详细的JSON调色板配置，请参阅 [JSON主题配置指南](./json-theme-config.md)。

## Post-QSS 内部调整机制

`setRibbonTheme()` 在加载 QSS 之后，还会执行三项程序化调整，以弥补 QSS 无法表达或无法正确生效的样式细节。调整数据集中在 `SARibbonThemeManager.cpp` 的静态映射中（而非 `SARibbonMainWindow.cpp`）。

### 调整函数说明

| 函数 | 作用 |
|------|------|
| `updateTabBarMargins()` | 根据主题设置 Tab 边距 |
| `updateContextColors()` | 设置上下文类别颜色列表及高亮函数 |
| `updateTabBarBaseLineColor()` | 设置 Tab 栏基线颜色 |

### 各主题调整数据

每套内置主题的 Tab 边距、上下文类别颜色、高亮函数、基线颜色与页签指示器都集中在 `SA::SARibbonThemeData` 的同一张描述表里（一行一套主题），`saribbon/theme` 主题管理器只负责按表应用。历史 2.x 主题的取值保持原样：

| 主题 | Tab 边距（QMargins） | 上下文类别颜色列表 | 高亮函数 | 基线颜色 |
|------|-------------------|-------------------|---------|---------|
| `RibbonThemeWindows7` | `QMargins(5, 0, 0, 0)` | 空列表（恢复默认） | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeOffice2013` | `QMargins(5, 0, 0, 0)` | 空列表（恢复默认） | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | `QColor(186, 201, 219)` |
| `RibbonThemeOffice2016Blue` | `QMargins(5, 0, 0, 0)` | `QColor(18, 64, 120)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeOffice2016Green` | `QMargins(5, 0, 0, 0)` | `QColor(24, 96, 48)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeOffice2016Dark` | `QMargins(5, 0, 0, 0)` | `QColor(60, 60, 60)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeOffice2021Blue` | `QMargins(5, 0, 5, 0)` | `QColor(209, 207, 209)` | Lambda → 始终返回 `QColor(39, 96, 167)` | 清除 |
| `RibbonThemeOffice2021Green` | `QMargins(5, 0, 5, 0)` | `QColor(180, 200, 180)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeOffice2021Dark` | `QMargins(5, 0, 5, 0)` | `QColor(80, 80, 80)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeDark` | `QMargins(5, 0, 0, 0)` | 空列表（恢复默认） | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeDark2` | `QMargins(5, 0, 0, 0)` | `QColor(42, 141, 181)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |

3.0 新增系列按同样的表提供数据：Modern 系列边距 `QMargins(4, 0, 4, 0)` 且使用 `Underline` 页签指示器；Engineering 系列 `QMargins(0..2, 0, 0..2, 0)`、无指示器；High Contrast 系列无边距、无指示器；Classic 系列 `QMargins(3, 0, 3, 0)`；Tonal 系列 `QMargins(6, 0, 6, 0)` 且使用 `Pill` 指示器。

关键观察：

- 所有三个 Office2021 变体（Blue、Green、Dark）右边距为 5px（`QMargins(5, 0, 5, 0)`），其余历史主题右边距为 0。
- 仅 `RibbonThemeOffice2013` 与 `RibbonThemeOffice2013White` 设置基线颜色 `QColor(186, 201, 219)`，其余主题清除基线颜色。
- 所有三个 Office2016 变体（Blue、Green、Dark）使用 `QColor::darker()` 作为高亮函数。
- 高亮函数定义集中在 `SARibbonThemeData.cpp` 中：

```cpp
// 使颜色更鲜艳（Win7、Office2013、Dark、Dark2、Office2021Green/Dark 使用）
static const SARibbonThemeContextHighlight s_csVibrantHighlight = [](const QColor& c) -> QColor {
    return SA::makeColorVibrant(c);
};
// 使颜色变暗（所有 Office2016 变体、Modern/Engineering/High Contrast 的部分主题使用）
static const SARibbonThemeContextHighlight s_csDarkerHighlight = [](const QColor& c) -> QColor {
    return c.darker();
};
```

### 内部机制流程图

```mermaid
flowchart TD
    A[用户调用 setRibbonTheme] --> B[第一阶段：应用 QSS]
    B --> B1[SA::applyRibbonTheme]
    B1 --> B2[加载调色板 JSON]
    B2 --> B3[加载模板 QSS]
    B3 --> B4[替换 {{token}} 占位符]
    B4 --> B5[theme-base.qss + 已解析 QSS]
    B5 --> B6[w->setStyleSheet]
    A --> C[第二阶段：Post-QSS 调整]
    C --> C1[updateTabBarMargins]
    C --> C2[updateContextColors]
    C --> C3[updateTabBarBaseLineColor]
    C1 --> D[界面更新完成]
    C2 --> D
    C3 --> D
```

此流程图展示了 `setRibbonTheme()` 的两个阶段。第一阶段加载调色板 JSON，加载 QSS 模板，将 `{{token}}` 占位符替换为调色板颜色，拼接 `theme-base.qss` 与已解析模板，通过 `setStyleSheet()` 应用。第二阶段按 `SARibbonThemeData` 的描述表应用各主题的程序化修正（Tab 边距、页签指示器、上下文颜色、基线颜色）。

## 模板+调色板架构

SARibbon 采用**模板+调色板**架构生成主题 QSS。该系统使多个颜色变体（Blue、Green、Dark）共享同一个 QSS 模板，通过不同的调色板 JSON 文件产生不同的视觉效果。

### 模板

模板是位于 `src/SARibbonBar/resource/templates/` 的 `.qss` 文件，包含使用 `{{token}}` 占位符代替硬编码颜色值的 CSS 规则：

```css
SARibbonBar {
    background-color: {{accent}};
    color: {{text-color}};
}
```

共有 10 个模板文件，每个对应一个视觉布局系列：

| 模板文件 | 使用该模板的主题 |
|---|---|
| `modern.qss` | ModernLight、ModernBlue、ModernGreen、ModernDark、ModernMidnight |
| `engineering.qss` | EngineeringLight、Dark、Silver、Amber、Blueprint、Drafting，以及 High Contrast Yellow/Cyan/White |
| `classic.qss` | ClassicBlue、ClassicSilver |
| `tonal.qss` | TonalLight、TonalDark |
| `office2016.qss` | Office2016Blue、Office2016Green、Office2016Dark |
| `office2021.qss` | Office2021Blue、Office2021Green、Office2021Dark |
| `dark.qss` | Dark |
| `dark2.qss` | Dark2 |
| `win7.qss` | Windows7、Windows7Aero |
| `office2013.qss` | Office2013、Office2013White |

### 调色板

调色板是位于 `src/SARibbonBar/resource/palettes/` 的 `.json` 文件，定义用于填充模板中 `{{token}}` 占位符的颜色标记。每个调色板包含三个部分：

- **`keyColors`**（必填）— 主要设计标记：`accent`、`title-text`、`brand`、`content-bg`、`text-color` 等
- **`derived`**（可选）— 从键色通过变亮/变暗/混合规则计算的颜色，例如 `accent-hover` 由 `accent` 经 `lighten(15)` 派生，`hover-border` 由 `content-bg` 与 `brand` 经 `blend(24)` 混合
- **`fixed`**（可选）— 不依赖键色的绝对颜色值

共有 30 个调色板文件（历史 2.x 主题 10 个 + 3.0 新系列 20 个），每个主题一个；每个调色板的文件路径记录在 `SARibbonThemeData` 描述表中：

| 调色板文件 | 主题 |
|---|---|
| `modern-light.json` / `modern-blue.json` / `modern-green.json` / `modern-dark.json` / `modern-midnight.json` | Modern 系列 5 个变体 |
| `engineering-light.json` / `engineering-dark.json` / `engineering-silver.json` / `engineering-amber.json` / `engineering-blueprint.json` / `engineering-drafting.json` | Engineering 系列 6 个变体 |
| `high-contrast-yellow.json` / `high-contrast-cyan.json` / `high-contrast-white.json` | High Contrast 系列 3 个变体 |
| `classic-blue.json` / `classic-silver.json` | Classic 系列 2 个变体 |
| `tonal-light.json` / `tonal-dark.json` | Tonal 系列 2 个变体 |
| `win7-aero.json` / `office2013-white.json` | Windows 7 Aero / Office 2013 White |
| `office2016-blue.json` / `office2016-green.json` / `office2016-dark.json` | Office2016Blue/Green/Dark |
| `office2021-blue.json` / `office2021-green.json` / `office2021-dark.json` | Office2021Blue/Green/Dark |
| `dark-default.json` / `dark2-default.json` | Dark / Dark2 |
| `win7-default.json` / `office2013-default.json` | Windows7 / Office2013 |

### 颜色查找

解析 `{{token}}` 占位符时，调色板按以下优先级查找：**derived** → **keyColors** → **fixed**。如果调色板 JSON 中 `isDark` 为 `true`，`lighten`/`darken` 派生规则会自动反转方向（变暗变为变亮，反之亦然），以保持深色主题中的正确对比度；`blend` 规则按比例把 `with` 标记色线性混合进 `base`，用于悬停填充与悬停边框。

内置指示器资源标记 `arrow-up` / `arrow-down` / `arrow-more` 不需要每个调色板重复声明：调色板未定义时按 `isDark` 自动解析为浅色表面用的黑色字形或深色表面用的白色字形（`ArrowDownDark.png` 等），需要特殊资源时可在 `fixed` 里覆盖。`selection-text` 标记则根据 `selection-bg` 自动给出可读的前景色，供应用级 QSS 在选中页签、菜单项和列表项上使用。

### 公共 API

| API | 头文件 | 说明 |
|---|---|---|
| `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` | `SARibbonUtil.h` | 返回完全解析的 QSS 字符串（基础 + 模板 + 默认调色板） |
| `SA::applyRibbonTheme(w, bar, theme)` | `SARibbonThemeManager.h` | 使用默认调色板应用内置主题 |
| `SA::applyRibbonTheme(w, bar, theme, palette)` | `SARibbonThemeManager.h` | 使用自定义调色板应用内置主题（支持自定义颜色变体） |
| `SA::SARibbonThemeData::families()` / `themesOfFamily()` / `themeDisplayName()` | `SARibbonThemeData.h` | 主题系列与描述表查询 |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` / `SA::isEnableSystemDarkModeAutoSwitch()` | `SARibbonUtil.h` | 开闭/查询系统暗色模式触发的默认主题自动切换 |

!!! example "自定义调色板示例"
    ```cpp
    // 加载内置主题模板但使用自定义调色板颜色
    SA::SARibbonThemePalette customPalette;
    customPalette.loadFromFile(":/my-custom-palette.json");
    SA::applyRibbonTheme(mainWindow, ribbonBar(),
                         SARibbonTheme::RibbonThemeOffice2021Blue, customPalette);
    ```
