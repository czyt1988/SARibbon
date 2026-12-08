# SARibbon主题切换

- ✅ **8 个系列、23 套内置主题**：Modern（5）、Engineering（6）、High Contrast（3）、Windows 7（1）、Office 2013（1）、Office 2016（3）、Classic（2）、Tonal（2），一键切换
- ✅ **结构系列独立**：Modern 用 C++ 下划线指示选中页签，Tonal 用 C++ 胶囊指示器，其余系列由 QSS 填充选中页签；切换系列不只是换颜色
- ✅ **模板+调色板**：由 7 份 QSS 模板与 23 份调色板 JSON 驱动，主题数据集中在 core 的 `SARibbonThemeData` 描述表中
- ✅ **运行时动态切换**：通过 `setRibbonTheme()` 即时更换主题，无需重启
- ✅ **系列与主题查询 API**：`SARibbonThemeData::families()` / `themesOfFamily()` / `themeTabIndicator()` 等静态方法可供主题选择器、示例和 QML 前端共用
- ✅ **完全自定义主题**：基于 QSS 编写任意风格，参见 [自定义Ribbon主题](./design-your-theme.md)
- ✅ **JSON 调色板配置**：通过调色板 JSON 自定义颜色，无需编辑 QSS，参见 [JSON主题配置指南](./json-theme-config.md)

## 主题总览

下图由 `MainWindowExample` 一键生成，每个系列按展示顺序排布，每行一个主题（标题栏 + 标签栏 + 面板区），几何完全一致，仅主题不同：

![SARibbon主题总览](../../assets/screenshot/theme-gallery.png)

重新生成：

```powershell
.\scripts\capture-theme-gallery.ps1
# 输出：docs/assets/screenshot/theme-gallery.png
```

脚本会自动定位（或构建）`MainWindowExample`，调用其 `--capture-themes` 模式按 `SARibbonThemeData::families()` 与 `themesOfFamily()` 枚举全部主题并纵向排布成一张 PNG，新增或移动主题后无需改示例。也可直接运行：

```powershell
build\bin\Release\MainWindowExample.exe --capture-themes out\themes.png --capture-width 1600
```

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

## SARibbonTheme 枚举

3.0 起，主题枚举按系列分块编号：每个系列预留 10 个连续值，新增变体不需要打乱其他系列。主题定义在 `SARibbonTheme` 枚举类中（`src/core/SARibbonEnums.h`）：

```cpp
enum class SARibbonTheme
{
    // ---- Modern：扁平标题栏 + C++ 绘制的选中页签下划线 ----------------
    RibbonThemeModernLight = 0,     ///< 中性浅灰标题栏 + 蓝色强调（默认主题）
    RibbonThemeModernBlue,          ///< 品牌蓝标题栏 + 白色内容区
    RibbonThemeModernGreen,         ///< 浅绿标题栏 + 绿色强调
    RibbonThemeModernDark,          ///< 近黑标题栏 + 青色强调
    RibbonThemeModernMidnight,      ///< 蓝灰深色 chrome

    // ---- Engineering：紧凑直角工业工具条 --------------------------------
    RibbonThemeEngineeringLight = 10,    ///< MATLAB 风浅色工具条
    RibbonThemeEngineeringDark,          ///< 石墨标题栏 + 钢蓝强调
    RibbonThemeEngineeringSilver,        ///< 银蓝标题栏 + 浅色工作台
    RibbonThemeEngineeringAmber,         ///< 控制室深色 + 琥珀强调
    RibbonThemeEngineeringBlueprint,     ///< 深海军蓝 + 青色强调
    RibbonThemeEngineeringDrafting,      ///< 暖色绘图纸浅色

    // ---- High Contrast：无障碍高对比 ------------------------------------
    RibbonThemeHighContrastYellow = 20,  ///< 黑色表面 + 黄色强调
    RibbonThemeHighContrastCyan,         ///< 黑色表面 + 青色强调
    RibbonThemeHighContrastWhite,        ///< 白色表面 + 黑色文字

    // ---- Windows 7 -------------------------------------------------------
    RibbonThemeWindows7Aero = 30,        ///< Aero 玻璃质感浅色

    // ---- Office 2013 -----------------------------------------------------
    RibbonThemeOffice2013White = 31,     ///< Metro 风扁平白色

    // ---- Office 2016 -----------------------------------------------------
    RibbonThemeOffice2016Blue = 40,      ///< 深蓝标题栏
    RibbonThemeOffice2016Green,          ///< 深绿标题栏
    RibbonThemeOffice2016Dark,           ///< 深色 chrome

    // ---- Classic：2007 风玻璃渐变标题栏 + 圆形应用按钮 -------------------
    RibbonThemeClassicBlue = 50,         ///< 玻璃蓝标题栏 + 圆形 orb
    RibbonThemeClassicSilver,            ///< 玻璃银标题栏

    // ---- Tonal：色调表面 + 胶囊页签指示器 --------------------------------
    RibbonThemeTonalLight = 60,          ///< 紫色调主标题栏
    RibbonThemeTonalDark,                ///< 深色色调表面

    RibbonThemeUserDefine = 1000
};
Q_DECLARE_METATYPE(SARibbonTheme)
```

!!! warning "不要用数值反推系列或索引"
    主题值按系列分块（Modern `0–4`、Engineering `10–15`、High Contrast `20–22`、Windows 7 `30`、Office 2013 `40`、Office 2016 `50–52`、Classic `60–61`、Tonal `70–71`），**不能**再用 `static_cast<SARibbonTheme>(comboIndex)` 把下拉框行号当主题值。系列归属、显示名和系列内顺序一律通过 `SARibbonThemeData` 查询。

系列本身由 `SARibbonThemeFamily` 表示，系列与主题的对应关系由 core 的描述表维护，不得从主题数值推导：

```cpp
enum class SARibbonThemeFamily
{
    Modern = 0,     ///< Fluent 风扁平表面 + accent 页签下划线
    Engineering,    ///< 紧凑直角工业工具条
    HighContrast,   ///< 无障碍优先的黑/黄或黑/青配色
    Windows7,       ///< Aero 时代玻璃质感
    Office2013,     ///< Metro 时代扁平 Office
    Office2016,     ///< 彩色标题栏 Office
    Classic,        ///< 2007 风玻璃渐变标题栏与圆角页签
    Tonal           ///< 色调表面 + 胶囊页签指示器
};
Q_DECLARE_METATYPE(SARibbonThemeFamily)
```

选中页签的指示器样式是**结构主题数据**，不是调色板颜色：

```cpp
enum class SARibbonTabIndicator
{
    None = 0,   ///< 不绘制 C++ 指示器，由主题 QSS 填充选中页签
    Underline,  ///< 页签底部短圆角下划线（Modern）
    Pill        ///< 页签底部居中的圆角胶囊（Tonal）
};
Q_DECLARE_METATYPE(SARibbonTabIndicator)
```

实际绘制由 `SARibbonTabBar::paintEvent()` 完成：`Underline` 为页签宽度左右各缩进 8px、高 3px 的圆角线；`Pill` 为页签宽度约 34%（限制在 18–48px）、高 4px、距底 6px 的胶囊。颜色取自调色板的 `tab-accent`；`None` 时不绘制并忽略该颜色。

## 默认主题与暗色模式

!!! info "默认主题"
    `SARibbonTheme::RibbonThemeModernLight` 是 3.0 的默认主题，在 `SARibbonMainWindow` 和 `SARibbonWidget` 的 PrivateData 初始化器中显式设置，等价于 `SARibbonThemeData::defaultTheme()`。

    当操作系统处于暗色模式（Dark Mode）且构造时主题仍为 `RibbonThemeModernLight`，SARibbon 会自动切换至 `RibbonThemeModernDark`。检测在构造函数中完成；为确保 `QApplication` 上下文完整，主题的兜底重应用通过 `QTimer::singleShot(0)` 延迟到事件循环启动后执行。

    若不希望主题跟随系统颜色模式自动切换，可在构造窗口之前调用 `SA::setEnableSystemDarkModeAutoSwitch(false)` 关闭，详见 [关闭系统暗色模式自动切换](#关闭系统暗色模式自动切换)。

通过 `SARibbonMainWindow::setRibbonTheme` / `SARibbonWidget::setRibbonTheme` 函数可以设置 Ribbon 主题，参数为 `SARibbonTheme` 对象：

```cpp
#include <SARibbonMainWindow.h>

setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
```

!!! warning "注意"
    某些 Qt 版本在构造函数中设置主题会不完全生效，可以使用 `QTimer` 投放到队列最后执行：
    ```cpp
    MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
    {
        // ...
        QTimer::singleShot(0, this, [ this ]() {
            this->setRibbonTheme(SARibbonTheme::RibbonThemeModernDark);
        });
    }
    ```

!!! tip "根本原因"
    `setRibbonTheme()` 包含两个阶段：QSS 加载（`setStyleSheet()`）和后续程序调整（Tab 边距、选中页签指示器、上下文颜色、基线颜色）。`setStyleSheet()` 会调度异步样式重计算，后续调整依赖子控件树完全实例化且 QSS 已生效。在构造函数阶段，Qt 样式引擎尚未完成异步操作，导致调整无法正确应用。`QTimer::singleShot(0)` 将设置推迟到事件循环开始后，确保所有子控件已构建、样式引擎已处理完毕。这也是暗色模式自动检测采用延迟兜底的原因。

## 设计取向

八个系列各有明确的结构语言，颜色只是其中一层：

| 系列 | 主题数 | 模板 | 选中页签 | 结构关键词 |
|------|--------|------|----------|------------|
| Modern | 5 | `modern.qss` | C++ 下划线 | 扁平标题栏、发丝分隔线、4px 圆角、无白框 |
| Engineering | 6 | `engineering.qss` | QSS 填充 | 直角、紧凑页签、密集工具条、无页签/内容区分割线 |
| High Contrast | 3 | `engineering.qss` | QSS 填充 | 高对比墨色与强调色、无障碍优先 |
| Windows 7 | 1 | `win7.qss` | QSS 填充 | Aero 玻璃渐变、3D 高光 |
| Office 2013 | 1 | `office2013.qss` | QSS 填充（带基线） | Metro 扁平、白色、细基线 |
| Office 2016 | 3 | `office2016.qss` | QSS 填充 | 彩色标题栏、浅灰或深色内容区 |
| Classic | 2 | `classic.qss` | QSS 填充 | 玻璃渐变标题栏、圆形应用按钮、圆角页签、斜面 hover |
| Tonal | 2 | `tonal.qss` | C++ 胶囊 | 色调表面、无描边控件、8–12px 大圆角、填充式输入框 |

- **Modern**：Fluent 风。中性浅灰标题栏 + 纯白内容区，轻边框、4px 圆角与 accent 下划线；`Modern Blue` 用品牌蓝标题栏，`Modern Green` 偏绿色强调，`Modern Dark` 为近黑标题栏 + 青色强调，`Modern Midnight` 为蓝灰深色。适合新项目和需要现代办公观感的界面。
- **Engineering**：MATLAB 风工程工具条。直角、紧凑页签、选中页签用内容区背景填充并与内容区连成一体；`Engineering Light` 为白色工具条，`Engineering Dark` 石墨标题栏 + 钢蓝强调，`Engineering Silver` 银蓝标题栏 + 浅色工作台，`Engineering Amber` 控制室深色 + 琥珀强调，`Engineering Blueprint` 深海军蓝 + 青色强调，`Engineering Drafting` 暖米色纸面 + 氧化红强调。
- **High Contrast**：面向强光、低视力与无障碍场景。`High Contrast Yellow` 与 `High Contrast Cyan` 为黑色表面配高亮强调，`High Contrast White` 为白色表面配黑色文字；结构沿用 Engineering 的高密度直角工具条。
- **Windows 7**：Aero 时代玻璃质感，浅灰表面、渐变应用按钮与立体高光，适合兼容传统风格。
- **Office 2013**：Metro 风扁平白色，是唯一带可见 Tab 栏基线的系列。
- **Office 2016**：彩色标题栏办公风，深蓝、深绿、深色三种变体共用 `office2016.qss`。
- **Classic**：3.0 新增结构系列。玻璃渐变标题栏、圆角页签、圆形应用按钮（orb）和斜面 hover，是 2007 风 Ribbon 的完整结构，不是 Modern 的换色。
- **Tonal**：3.0 新增结构系列。色调表面、层级靠色面而非描边表达、无描边控件、胶囊页签指示器和更大的圆角，是 Material 风的结构表达。

所有系列的页签指示器、基线、圆角与内边距都使用**逻辑像素**，由 Qt 按屏幕 DPI 缩放；标题行会按 `QWidgetAction` 托管控件（如搜索框）的最小高度自动增高并保留 2px 垂直呼吸，因此 100%/150%/200% 缩放下输入框的边框不会被标题栏裁掉。High Contrast 系列的 2px 描边、页签 hover 边框和 Office 2013 基线同样按逻辑像素绘制，不随缩放变细或消失。

## 3.0 迁移对照

3.0 的主题重组是**破坏性改动**：下列 2.x 枚举值已删除或改名，旧代码需要按表迁移。未列出的 `RibbonThemeModernLight` / `RibbonThemeModernBlue` / `RibbonThemeModernDark` / `RibbonThemeOffice2016*` 仍然存在，但枚举数值已按系列重排。

| 2.x 枚举值 | 3.0 对应 |
|------------|----------|
| `RibbonThemeOffice2021Blue` | `RibbonThemeModernLight`（旧值删除，视觉重复） |
| `RibbonThemeOffice2021Dark` | `RibbonThemeModernDark`（旧值删除，视觉重复） |
| `RibbonThemeOffice2021Green` | `RibbonThemeModernGreen` |
| `RibbonThemeDark` | `RibbonThemeModernDark`（深色语义并入 Modern） |
| `RibbonThemeDark2` | `RibbonThemeModernMidnight` |
| `RibbonThemeCadDark` | `RibbonThemeEngineeringDark` |
| `RibbonThemeCadLight` | `RibbonThemeEngineeringSilver` |
| `RibbonThemeHmiAmber` | `RibbonThemeEngineeringAmber` |
| `RibbonThemeBlueprint` | `RibbonThemeEngineeringBlueprint` |
| `RibbonThemeDraftingPaper` | `RibbonThemeEngineeringDrafting` |
| `RibbonThemeHighContrast` | `RibbonThemeHighContrastYellow` |
| `RibbonThemeWindows7` | `RibbonThemeWindows7Aero` |
| `RibbonThemeOffice2013` | `RibbonThemeOffice2013White` |
| `RibbonThemeEngineeringLight` | `RibbonThemeEngineeringLight`（名称保留，数值改为 `10`） |

## 主题对照表

| 系列 | 枚举值 | 设计取向 | 选中页签 | 适用场景 |
|------|--------|----------|----------|----------|
| Modern | `RibbonThemeModernLight` | 中性浅灰标题栏 + 纯白内容区，蓝色 accent | 下划线 | 新项目默认外观、浅色办公应用 |
| Modern | `RibbonThemeModernBlue` | 品牌蓝标题栏 + 白色内容区 | 下划线 | 接近 Office 365 的品牌化外观 |
| Modern | `RibbonThemeModernGreen` | 浅绿灰标题栏 + 绿色强调 | 下划线 | 环保、健康、浅色主题换色 |
| Modern | `RibbonThemeModernDark` | 近黑标题栏 + 深灰内容区 + 青色强调 | 下划线 | 夜间/低光环境 |
| Modern | `RibbonThemeModernMidnight` | 蓝灰深色 chrome + 钢蓝强调 | 下划线 | 蓝灰调深色工作台 |
| Engineering | `RibbonThemeEngineeringLight` | 白色 MATLAB 风工具条，直角紧凑 | QSS 填充 | 计算、仿真、数据分析 |
| Engineering | `RibbonThemeEngineeringDark` | 石墨标题栏 + 钢蓝强调 | QSS 填充 | CAD/CAE 主界面、夜间绘图 |
| Engineering | `RibbonThemeEngineeringSilver` | 银蓝标题栏 + 浅灰工作台 | QSS 填充 | 测绘、建模、浅色 CAD 工作流 |
| Engineering | `RibbonThemeEngineeringAmber` | 控制室深色 + 琥珀强调 | QSS 填充 | 长时间值守、低蓝光环境 |
| Engineering | `RibbonThemeEngineeringBlueprint` | 深海军蓝 + 青色强调 | QSS 填充 | CAE、夜间工程分析 |
| Engineering | `RibbonThemeEngineeringDrafting` | 暖米色纸面 + 氧化红强调 | QSS 填充 | 图纸、文档型工程工具 |
| High Contrast | `RibbonThemeHighContrastYellow` | 黑色表面 + 黄色强调 | QSS 填充 | 强光车间、低视力/无障碍 |
| High Contrast | `RibbonThemeHighContrastCyan` | 黑色表面 + 青色强调 | QSS 填充 | 强光车间、低视力/无障碍 |
| High Contrast | `RibbonThemeHighContrastWhite` | 白色表面 + 黑色文字 | QSS 填充 | 亮环境高对比、打印校样 |
| Windows 7 | `RibbonThemeWindows7Aero` | 浅灰 Aero 表面、渐变应用按钮与立体高光 | QSS 填充 | 兼容传统风格 |
| Office 2013 | `RibbonThemeOffice2013White` | Metro 扁平白色 + 蓝色 accent | QSS 填充 + 基线 | 追求简洁明亮风格 |
| Office 2016 | `RibbonThemeOffice2016Blue` | 深蓝标题栏 + 浅灰内容区 | QSS 填充 | 商务/企业应用 |
| Office 2016 | `RibbonThemeOffice2016Green` | 深绿标题栏 + 浅灰内容区 | QSS 填充 | 环保/健康类应用 |
| Office 2016 | `RibbonThemeOffice2016Dark` | 深色 chrome + 深灰内容区 | QSS 填充 | 低光环境使用 |
| Classic | `RibbonThemeClassicBlue` | 玻璃蓝渐变标题栏 + 圆形 orb + 圆角页签 | QSS 填充 | 2007 风经典蓝色 Ribbon |
| Classic | `RibbonThemeClassicSilver` | 玻璃银渐变标题栏 + 圆形 orb + 圆角页签 | QSS 填充 | 2007 风经典银灰 Ribbon |
| Tonal | `RibbonThemeTonalLight` | 紫色调主标题栏 + 浅色调表面、无描边控件 | 胶囊 | Material 风浅色界面 |
| Tonal | `RibbonThemeTonalDark` | 深色色调表面 + 浅紫强调 | 胶囊 | Material 风深色界面 |

## 主题API摘要

| 方法 / 属性 | 所属类 | 说明 |
|-------------|--------|------|
| `setRibbonTheme(SARibbonTheme)` | SARibbonMainWindow / SARibbonWidget | 设置 Ribbon 主题 |
| `ribbonTheme()` → `SARibbonTheme` | SARibbonMainWindow / SARibbonWidget | 获取当前主题 |
| `Q_PROPERTY(ribbonTheme)` | SARibbonMainWindow / SARibbonWidget | 主题属性，带 `NOTIFY ribbonThemeChanged` |
| `ribbonThemeChanged(SARibbonTheme)` | SARibbonMainWindow / SARibbonWidget | 主题切换后发出，可连接此信号做自定义联动 |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` | SA 命名空间（`SARibbonCore/SARibbonCoreUtil.h`，`SARibbonUtil.h` 转发包含） | 开闭系统暗色模式触发的默认主题自动切换，默认开启 |
| `SA::isEnableSystemDarkModeAutoSwitch()` | 同上 | 查询系统暗色模式自动切换是否开启 |

### 系列与主题信息 API

`SARibbonThemeData` 位于 `SARibbon::Core` 命名空间（`#include <SARibbonCore/SARibbonThemeData.h>`），widgets 与 QML 两个前端共用同一张描述表。以下静态方法用于构建主题选择器或查询主题结构：

| 方法 | 返回 | 说明 |
|------|------|------|
| `defaultTheme()` | `SARibbonTheme` | 库的默认主题，即 `RibbonThemeModernLight` |
| `families()` | `QList<SARibbonThemeFamily>` | 全部内置系列，按展示顺序：Modern、Engineering、High Contrast、Windows 7、Office 2013、Office 2016、Classic、Tonal |
| `themeFamily(SARibbonTheme)` | `SARibbonThemeFamily` | 主题所属系列；用户自定义主题按 Modern 返回 |
| `familyDisplayName(SARibbonThemeFamily)` | `QString` | 系列的英文显示名，可作为无翻译时的回退 |
| `themeDisplayName(SARibbonTheme)` | `QString` | 主题的英文显示名；`RibbonThemeUserDefine` 返回 `"User Defined"` |
| `themesOfFamily(SARibbonThemeFamily)` | `QList<SARibbonTheme>` | 系列内主题，按展示顺序 |
| `defaultThemeOfFamily(SARibbonThemeFamily)` | `SARibbonTheme` | 系列默认变体，即该系列展示顺序中的第一个主题 |
| `isBuiltInTheme(SARibbonTheme)` | `bool` | 是否为内置主题；`RibbonThemeUserDefine` 返回 `false` |
| `themeTabIndicator(SARibbonTheme)` | `SARibbonTabIndicator` | 选中页签指示器结构：Modern 为 `Underline`，Tonal 为 `Pill`，其余系列为 `None` |

示例：按系列枚举全部主题及其结构信息。

```cpp
#include <SARibbonCore/SARibbonThemeData.h>
#include <QDebug>

using SARibbon::Core::SARibbonThemeData;

for (SARibbonThemeFamily family : SARibbonThemeData::families()) {
    qDebug() << SARibbonThemeData::familyDisplayName(family);
    for (SARibbonTheme theme : SARibbonThemeData::themesOfFamily(family)) {
        qDebug() << "  " << SARibbonThemeData::themeDisplayName(theme)
                 << "theme =" << static_cast<int>(theme)
                 << "indicator =" << static_cast<int>(SARibbonThemeData::themeTabIndicator(theme));
    }
}
```

### SARibbonWidget 说明

`SARibbonWidget` 同样提供 `setRibbonTheme()`、`ribbonTheme()`、`Q_PROPERTY(ribbonTheme)` 和 `ribbonThemeChanged(SARibbonTheme)`。它和 `SARibbonMainWindow` 都通过 `SA::applyRibbonTheme()` 应用主题，并执行同一套 Post-QSS 调整（页签边距、指示器、上下文颜色、高亮函数、基线颜色），因此两者在主题行为上一致。

### 主题变化信号

`SARibbonMainWindow` 和 `SARibbonWidget` 都会在主题真正变化后发出 `ribbonThemeChanged(SARibbonTheme theme)` 信号（相同主题重复设置不会发出）。监听主题变化直接连接该信号即可：

```cpp
connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, [](SARibbonTheme theme) {
    qDebug() << "theme changed:" << static_cast<int>(theme);
});
```

!!! note "构造函数中设置主题的时机"
    某些 Qt 版本在构造函数中直接调用 `setRibbonTheme()` 可能不完全生效，原因是 QSS 在构造阶段尚未完全加载。推荐使用 `QTimer::singleShot(0)` 将主题设置延迟到事件循环开始后执行。

## 动态切换主题示例

以下代码演示如何按系列填充 ComboBox 并动态切换主题（参考 `examples/widgets/MainWindowExample`）。**关键点：把枚举值存入 `itemData`，不要用行号强转主题值**。

```cpp
void MainWindow::initThemeComboBox()
{
    using SARibbon::Core::SARibbonThemeData;

    for (SARibbonThemeFamily family : SARibbonThemeData::families()) {
        if (m_themeComboBox->count() > 0) {
            m_themeComboBox->insertSeparator(m_themeComboBox->count());
        }
        for (SARibbonTheme theme : SARibbonThemeData::themesOfFamily(family)) {
            m_themeComboBox->addItem(SARibbonThemeData::themeDisplayName(theme),
                                     static_cast<int>(theme));
        }
    }
    m_themeComboBox->setCurrentIndex(
        m_themeComboBox->findData(static_cast<int>(ribbonTheme())));
}

void MainWindow::onThemeChanged(int index)
{
    if (index < 0) {
        return;
    }
    const auto theme = static_cast<SARibbonTheme>(m_themeComboBox->itemData(index).toInt());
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

`SARibbonMainWindow` 和 `SARibbonWidget` 构造时会检测操作系统的颜色模式：若系统处于暗色模式且当前主题为默认的 `RibbonThemeModernLight`，将自动切换为 `RibbonThemeModernDark`。

若不希望主题跟随系统颜色模式自动切换（例如程序自身提供主题配置），可在构造任何窗口之前调用 `SA::setEnableSystemDarkModeAutoSwitch(false)` 全局关闭：

```cpp
#include "SARibbonUtil.h"

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    // 关闭系统暗色模式自动切换，默认主题不再被替换为 RibbonThemeModernDark
    SA::setEnableSystemDarkModeAutoSwitch(false);
    MainWindow w;  // SARibbonMainWindow 子类
    w.show();
    return a.exec();
}
```

!!! note "说明"
    - 该开关默认开启
    - 开关为进程级全局设置，只影响之后构造的 `SARibbonMainWindow` / `SARibbonWidget`，因此必须在构造窗口之前调用
    - 显式的 `setRibbonTheme()` 调用不受此开关影响，仍可随时手动切换任意主题

## QSS合并说明

SARibbon 的主题是通过 QSS 实现的。如果你的窗口已经存在 QSS 样式，需要将你的 QSS 样式和 Ribbon 的 QSS 样式进行合并，否则后设置的样式会覆盖之前的样式。

合并方法：

```cpp
// 方法一：先调用 setRibbonTheme 设置内置主题
// setRibbonTheme会自动应用内置主题的QSS到窗口
setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
// 之后设置自定义QSS（注意：setStyleSheet会替换窗口样式表，自定义QSS将覆盖内置主题样式）
this->setStyleSheet(loadMyCustomStyleSheet());

// 方法二：如果你不需要内置主题，完全使用自定义QSS
QFile file(":/theme/my-theme.qss");
if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    this->setStyleSheet(QString::fromUtf8(file.readAll()));
}
```

!!! tip "提示"
    使用 `SA::getBuiltInRibbonThemeQss(SARibbonTheme)`（声明于 `SARibbonUtil.h`）可获取任意内置主题的完整 QSS 字符串。该函数加载基础 QSS + 模板 + 默认调色板并返回所有标记已替换的完整样式表。适用于调试或作为自定义主题覆盖的起点：

    ```cpp
    QString qss = SA::getBuiltInRibbonThemeQss(SARibbonTheme::RibbonThemeModernLight);
    // qss 包含 theme-base.qss + 已解析的 modern.qss（调色板颜色已替换）
    ```

!!! tip "提示"
    内置主题模板位于 `src/widgets/resource/templates/`，调色板位于 `src/core/resource/palettes/`，可直接参考这些文件编写自定义主题。如需完全自定义主题，请参阅 [自定义Ribbon主题](./design-your-theme.md)。如需详细的 JSON 调色板配置，请参阅 [JSON主题配置指南](./json-theme-config.md)。

## Post-QSS 内部调整机制

`setRibbonTheme()` 在加载 QSS 之后，还会执行五类程序化调整，以弥补 QSS 无法表达或无法正确生效的样式细节。调整数据集中在内核模块的 `SARibbonThemeData`（`src/core/SARibbonThemeData.cpp`）描述表中，widgets 与 QML 两个前端共用同一张表；widgets 侧由 `SA::applyRibbonTheme()` 落到具体控件。

| 调整项 | 落点 | 作用 |
|--------|------|------|
| Tab 边距 | `SARibbonTabBar::setTabMargin()` | 按主题设置 Tab 外边距 |
| 选中页签指示器 | `SARibbonTabBar::setTabIndicatorStyle()` / `setTabUnderlineColor()` | Modern 绘制下划线，Tonal 绘制胶囊，其余系列不绘制 |
| 上下文类别颜色列表 | `SARibbonBar::setContextCategoryColorList()` | 设置上下文标签的候选颜色 |
| 上下文类别高亮 | `SARibbonBar::setContextCategoryColorHighLight()` | 设置上下文标签颜色的高亮函数 |
| Tab 栏基线颜色 | `SARibbonBar::setTabBarBaseLineColor()` | 仅 Office 2013 White 使用，其余清除 |

### 各主题调整对照表

| 主题 | 系列 | Tab 边距（QMargins） | 指示器 | 上下文类别颜色 | 高亮函数 | 基线颜色 |
|------|------|-------------------|--------|----------------|----------|----------|
| `RibbonThemeModernLight` | Modern | `QMargins(4, 0, 4, 0)` | Underline | `QColor(215, 231, 247)` | Lambda → `QColor(15, 108, 189)` | 清除 |
| `RibbonThemeModernBlue` | Modern | `QMargins(4, 0, 4, 0)` | Underline | `QColor(215, 231, 247)` | Lambda → `QColor(15, 108, 189)` | 清除 |
| `RibbonThemeModernGreen` | Modern | `QMargins(4, 0, 4, 0)` | Underline | `QColor(180, 200, 180)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeModernDark` | Modern | `QMargins(4, 0, 4, 0)` | Underline | `QColor(47, 74, 95)` | Lambda → `QColor(76, 194, 255)` | 清除 |
| `RibbonThemeModernMidnight` | Modern | `QMargins(4, 0, 4, 0)` | Underline | `QColor(42, 141, 181)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeEngineeringLight` | Engineering | `QMargins(0, 0, 0, 0)` | None | `QColor(220, 230, 240)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeEngineeringDark` | Engineering | `QMargins(2, 0, 2, 0)` | None | `QColor(63, 91, 112)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeEngineeringSilver` | Engineering | `QMargins(2, 0, 2, 0)` | None | `QColor(201, 216, 228)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeEngineeringAmber` | Engineering | `QMargins(2, 0, 2, 0)` | None | `QColor(90, 62, 20)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeEngineeringBlueprint` | Engineering | `QMargins(2, 0, 2, 0)` | None | `QColor(30, 74, 94)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeEngineeringDrafting` | Engineering | `QMargins(1, 0, 1, 0)` | None | `QColor(227, 213, 192)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeHighContrastYellow` | High Contrast | `QMargins(0, 0, 0, 0)` | None | `QColor(255, 212, 0)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeHighContrastCyan` | High Contrast | `QMargins(0, 0, 0, 0)` | None | `QColor(0, 212, 255)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeHighContrastWhite` | High Contrast | `QMargins(0, 0, 0, 0)` | None | `QColor(0, 90, 200)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeWindows7Aero` | Windows 7 | `QMargins(5, 0, 0, 0)` | None | 空列表（恢复默认） | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeOffice2013White` | Office 2013 | `QMargins(5, 0, 0, 0)` | None | 空列表（恢复默认） | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | `QColor(186, 201, 219)` |
| `RibbonThemeOffice2016Blue` | Office 2016 | `QMargins(5, 0, 0, 0)` | None | `QColor(18, 64, 120)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeOffice2016Green` | Office 2016 | `QMargins(5, 0, 0, 0)` | None | `QColor(24, 96, 48)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeOffice2016Dark` | Office 2016 | `QMargins(5, 0, 0, 0)` | None | `QColor(60, 60, 60)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeClassicBlue` | Classic | `QMargins(3, 0, 3, 0)` | None | `QColor(170, 200, 235)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |
| `RibbonThemeClassicSilver` | Classic | `QMargins(3, 0, 3, 0)` | None | `QColor(200, 205, 210)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeTonalLight` | Tonal | `QMargins(6, 0, 6, 0)` | Pill | `QColor(231, 222, 248)` | `s_csDarkerHighlight` → `QColor::darker()` | 清除 |
| `RibbonThemeTonalDark` | Tonal | `QMargins(6, 0, 6, 0)` | Pill | `QColor(74, 55, 110)` | `s_csVibrantHighlight` → `SA::makeColorVibrant(c)` | 清除 |

关键观察：

- Modern 系列统一 `QMargins(4, 0, 4, 0)`，由 C++ 绘制 accent 下划线；Modern Blue 的下划线颜色来自其 `tab-accent`（白色），因此蓝标题栏上仍可见。
- Tonal 系列统一 `QMargins(6, 0, 6, 0)`，由 C++ 绘制短胶囊；QSS 只负责页签文字与 hover 底色，不填充选中页签。
- Engineering / High Contrast 的 Tab 边距按主题取 `0/1/2px`，与 `engineering.qss` 的直角、紧凑页签对齐；选中页签由 QSS 用内容区背景填充，视觉上与内容区连成一体。
- Classic 使用 `QMargins(3, 0, 3, 0)`，页签由 `classic.qss` 以渐变/圆角填充。
- 仅 `RibbonThemeOffice2013White` 设置基线颜色 `QColor(186, 201, 219)`，其余主题清除基线颜色。
- 用户自定义主题（`RibbonThemeUserDefine`）不属于任何内置系列，上述查询接口对其返回 Modern / `"User Defined"` / `None` 的回退值。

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
    C --> C1[设置 Tab 边距]
    C --> C2[设置页签指示器样式与颜色]
    C --> C3[设置上下文类别颜色]
    C --> C4[设置上下文高亮函数]
    C --> C5[设置 Tab 栏基线颜色]
    C1 --> D[界面更新完成]
    C2 --> D
    C3 --> D
    C4 --> D
    C5 --> D
```

此流程图展示了 `setRibbonTheme()` 的两个阶段。第一阶段加载调色板 JSON，加载 QSS 模板，将 `{{token}}` 占位符替换为调色板颜色，拼接 `theme-base.qss` 与已解析模板，通过 `setStyleSheet()` 应用。第二阶段从 core 的 `ThemeDescriptor` 表读取并应用各主题的程序化修正（Tab 边距、指示器、上下文颜色与高亮、基线颜色）。

## 模板+调色板架构

SARibbon 采用**模板+调色板**架构生成主题 QSS。多个颜色变体共享同一个 QSS 模板，通过不同的调色板 JSON 文件产生不同的视觉效果；结构性差异则由模板和 `SARibbonThemeData` 中的结构字段（模板路径、页签指示器、边距）决定。

### 模板

模板是位于 `src/widgets/resource/templates/` 的 `.qss` 文件，包含使用 `{{token}}` 占位符代替硬编码颜色值的 CSS 规则：

```css
SARibbonBar {
    background-color: {{accent}};
    color: {{text-color}};
}
```

共有 7 份模板：

| 模板文件 | 使用该模板的主题 |
|---|---|
| `modern.qss` | Modern Light、Modern Blue、Modern Green、Modern Dark、Modern Midnight |
| `engineering.qss` | Engineering Light、Engineering Dark、Engineering Silver、Engineering Amber、Engineering Blueprint、Engineering Drafting，以及 High Contrast Yellow / Cyan / White |
| `win7.qss` | Windows 7 Aero |
| `office2013.qss` | Office 2013 White |
| `office2016.qss` | Office 2016 Blue、Office 2016 Green、Office 2016 Dark |
| `classic.qss` | Classic Blue、Classic Silver |
| `tonal.qss` | Tonal Light、Tonal Dark |

!!! note "industrial.qss 已改名"
    原 `industrial.qss` 在 3.0 改名为 `engineering.qss`，由 Engineering 与 High Contrast 两个系列共用。该模板去掉了 tab 行与内容区之间的分割线：选中页签改用内容区背景填充，视觉上与面板连通；页签与内容区之间不再画一条横线。

### 调色板

调色板是位于 `src/core/resource/palettes/` 的 `.json` 文件，定义用于填充模板中 `{{token}}` 占位符的颜色标记。每个调色板包含三个部分：

- **`keyColors`**（必填）— 主要设计标记：`accent`、`content-bg`、`text-color` 等
- **`derived`**（可选）— 从键色按变亮/变暗规则计算的颜色，例如 `accent-hover` 由 `accent` 按 `darken`/`lighten` 规则派生
- **`fixed`**（可选）— 不依赖键色的绝对颜色值

共有 23 个调色板文件，每个主题一个：

| 调色板文件 | 主题 |
|---|---|
| `modern-light.json` | Modern Light |
| `modern-blue.json` | Modern Blue |
| `modern-green.json` | Modern Green |
| `modern-dark.json` | Modern Dark |
| `modern-midnight.json` | Modern Midnight |
| `engineering-light.json` | Engineering Light |
| `engineering-dark.json` | Engineering Dark |
| `engineering-silver.json` | Engineering Silver |
| `engineering-amber.json` | Engineering Amber |
| `engineering-blueprint.json` | Engineering Blueprint |
| `engineering-drafting.json` | Engineering Drafting |
| `high-contrast-yellow.json` | High Contrast Yellow |
| `high-contrast-cyan.json` | High Contrast Cyan |
| `high-contrast-white.json` | High Contrast White |
| `win7-aero.json` | Windows 7 Aero |
| `office2013-white.json` | Office 2013 White |
| `office2016-blue.json` | Office 2016 Blue |
| `office2016-green.json` | Office 2016 Green |
| `office2016-dark.json` | Office 2016 Dark |
| `classic-blue.json` | Classic Blue |
| `classic-silver.json` | Classic Silver |
| `tonal-light.json` | Tonal Light |
| `tonal-dark.json` | Tonal Dark |

### 颜色查找

解析 `{{token}}` 占位符时，调色板按以下优先级查找：**derived** → **keyColors** → **fixed**。如果调色板 JSON 中 `isDark` 为 `true`，派生规则会自动反转方向（变暗变为变亮，反之亦然），以保持深色主题中的正确对比度。

### 公共 API

| API | 头文件 | 说明 |
|---|---|---|
| `SA::getBuiltInRibbonThemeQss(SARibbonTheme)` | `SARibbonUtil.h` | 返回完全解析的 QSS 字符串（基础 + 模板 + 默认调色板） |
| `SA::applyRibbonTheme(w, bar, theme)` | `SARibbonThemeManager.h` | 使用默认调色板应用内置主题 |
| `SA::applyRibbonTheme(w, bar, theme, palette)` | `SARibbonThemeManager.h` | 使用自定义调色板应用内置主题（支持自定义颜色变体） |
| `SA::setEnableSystemDarkModeAutoSwitch(bool)` / `SA::isEnableSystemDarkModeAutoSwitch()` | `SARibbonCore/SARibbonCoreUtil.h`（`SARibbonUtil.h` 转发包含） | 开闭/查询系统暗色模式触发的默认主题自动切换 |
| `SARibbonThemeData::families()` 等系列查询方法 | `SARibbonCore/SARibbonThemeData.h` | 查询系列、主题、显示名与页签指示器结构 |

!!! example "自定义调色板示例"
    ```cpp
    // 加载内置主题模板但使用自定义调色板颜色
    SA::SARibbonThemePalette customPalette;
    customPalette.loadFromFile(":/my-custom-palette.json");
    SA::applyRibbonTheme(mainWindow, ribbonBar(),
                         SARibbonTheme::RibbonThemeModernLight, customPalette);
    ```

## 系列扩展与路线图

### 为什么 Classic / Tonal 不是“换色”

Classic 和 Tonal 在 3.0 作为**结构系列**加入，而不是 Modern 的两套新调色板，原因是它们的差异无法只靠调色板表达：

- **Classic** 需要玻璃渐变标题栏（`header-bg`）、圆角页签（`tab-selected-bg` + 圆角边框）、圆形应用按钮（`orb-radius`）和渐变填充 hover（`hover-border` / `focus-border` 等）。这些是选择器与形状层面的差异，`modern.qss` 的扁平标题栏和方形页签无法通过换色得到。
- **Tonal** 需要无描边控件（`border: none`）、更大的圆角（8–12px）、填充式输入框，以及由 C++ 绘制的胶囊指示器。`SARibbonTabIndicator::Pill` 属于主题结构数据，不在调色板中。
- 因此 3.0 把「系列」建模为 `SARibbonThemeFamily` + 模板 + 结构字段（页签指示器、边距、模板路径），调色板只负责 token 颜色。新增主题时，换色只需新增一份 JSON；新增结构风格则需要新增模板和描述表行。

### 未来可扩展方向

以下是路线图方向，**当前版本尚未实现**，不要在项目里依赖这些能力：

- **密度轴**：把「紧凑/舒适」做成独立于系列的轴，同一系列可在紧凑工具条与舒适间距之间切换，而不是为每种密度复制一套主题。
- **accent 覆盖**：在保持系列结构的前提下允许只替换品牌强调色。当前可以通过 `SARibbonThemePalette::setAccentColor()` 在运行时改调色板，但还没有内建的「系列 + accent」二维主题模型。
- **更多高对比配色**：在 High Contrast 系列内补充更多前景/背景组合，并探索与操作系统高对比模式的联动。
- **结构参数继续表驱动**：把圆角、描边宽度、指示器尺寸等也纳入 `ThemeDescriptor`，让新增结构系列只需改数据表与模板。
- **跨前端主题选择器**：widgets 与 QML 共用 `SARibbonThemeData` 的系列/主题枚举结果，后续可把同一套分组选择器抽象为共享组件。
