# 主题联动：让整个应用跟随或脱离 Ribbon 主题

`setRibbonTheme()` 只给 Ribbon 自己上色，停靠窗口、MDI 工作区、对话框、菜单和普通输入控件仍使用**应用调色板**。本页说明如何设置 Ribbon 主题、如何让其余窗口一起跟随、如何用一个全局开关**禁止**这种联动，以及应用自己已有样式表/调色板时应该怎么处理。

**特性**

- ✅ **一步联动**：`SA::applyThemeToApplication(theme)` 同时装主题调色板与面向非 ribbon 控件的 QSS
- ✅ **全局开关**：`SA::setEnableApplicationTheme(false)` 让主题只影响 ribbon，应用保留自己的调色板与样式表（默认开启，即保持既有行为）
- ✅ **可拆分**：`themePalette()` / `themeApplicationStyleSheet()` 是纯生成函数，可与应用自己的样式表自由合并
- ✅ **运行时切换**：连接 `ribbonThemeChanged`，停靠窗口、MDI、对话框随主题即时变化
- ✅ **不打扰业务**：以上 API 都不会修改 `SARibbon*` 控件之外的任何应用数据

## 1. 为什么 Ribbon 主题不会自动影响其余窗口

`setRibbonTheme()` 本质上是对**承载 ribbon 的窗口**调用 `setStyleSheet()`，样式表只作用于该窗口和它的子孙控件（`SARibbon*`），所以：

| 对象 | 由谁决定颜色 | 是否跟随 ribbon 主题 |
|------|--------------|----------------------|
| Ribbon 标题栏、Tab、Panel、按钮 | ribbon 自己的 QSS | ✅ 跟随 |
| 停靠窗口内容、MDI 子窗口、对话框、菜单、普通输入控件 | `QApplication` 的调色板 + 应用级 QSS | ❌ 不跟随（默认） |
| `QMdiSubWindow` 的标题栏/系统按钮 | 平台 QStyle 绘制 | ❌ 既不响应 QPalette 也不响应 QSS |

要让第二行跟随主题，需要补两半，SARibbon 已把它们封装成函数：

| 机制 | 函数 | 覆盖对象 |
|------|------|----------|
| `QPalette` | `SA::themePalette(theme)` | 所有从调色板取色的标准控件：文本、背景、输入框、按钮文字、选中色、禁用态、失焦态 |
| 应用级 QSS | `SA::themeApplicationStyleSheet(theme)` | 平台样式不响应调色板的部分：`QDockWidget::title`、`QTabBar::tab`、`QMenu`、`QMdiArea`、`QHeaderView`、`QLineEdit`/`QComboBox`/`QSpinBox` 及其下拉与微调箭头、对话框里的 `QPushButton` 等 |
| 一步应用 | `SA::applyThemeToApplication(theme)` | 同时把上面两者设置到 `qApp` 上 |

## 2. 先设置 Ribbon 主题

Ribbon 主题通过 `SARibbonMainWindow::setRibbonTheme()` 或 `SARibbonWidget::setRibbonTheme()` 设置，参数是 `SARibbonTheme` 枚举：

```cpp
#include "SARibbonMainWindow.h"

MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
{
    // 内置主题：8 个系列 30 套，默认是 RibbonThemeOffice2021Blue
    setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
}
```

主题变化时 `SARibbonMainWindow` / `SARibbonWidget` 会发出 `ribbonThemeChanged(SARibbonTheme)` 信号——本页所有联动逻辑都挂在这个信号上，不要自己记录主题状态。主题切换的完整列表、暗色模式自动切换等细节见 [Ribbon主题](./SARibbon-theme.md)。

!!! note "构造函数中设置主题"
    某些 Qt 版本在构造函数里直接调用 `setRibbonTheme()` 不完全生效，可改用 `QTimer::singleShot(0, this, [this]{ setRibbonTheme(...); });` 推迟到事件循环开始后执行，原因见 [Ribbon主题](./SARibbon-theme.md) 的「动态切换主题示例」一节。

## 3. 三种集成策略

先明确应用自己的主题由谁管理，再选策略：

```mermaid
flowchart TD
    A[main: 创建 QApplication] --> B{应用是否自己管理全局主题}
    B -->|否 希望整个应用跟随 ribbon| C[保持开关默认开启]
    B -->|是| D{还需要主题影响其余窗口吗}
    D -->|不需要 只要 ribbon 变| E[调用 setEnableApplicationTheme false]
    D -->|需要 但必须保留自己的样式| F[自行合并 themePalette 与 themeApplicationStyleSheet]
    C --> G[connect ribbonThemeChanged 后调用 applyThemeToApplication]
    E --> H[窗口只调用 setRibbonTheme]
    F --> I[切换主题时重建合并后的样式表]
```

| 场景 | 全局开关 | 推荐做法 |
|------|----------|----------|
| 应用没有自己的全局主题，希望停靠窗口/对话框也跟随 ribbon | 默认开启，无需调用 | `applyThemeToApplication(theme)` |
| 应用有自己的全局样式表或调色板，且不想被 SARibbon 覆盖 | `SA::setEnableApplicationTheme(false)` | 只调用 `setRibbonTheme()`，其余什么都不做 |
| 应用有自己的全局样式表，但希望两者共存 | 保持默认开启（本策略不调用 `applyThemeToApplication`，开关不参与） | 自行合并：`setStyleSheet(themeApplicationStyleSheet(theme) + 自己的 QSS)` |
| 应用有自己的 `QStyle`（自绘主题引擎） | 建议关闭开关 | 只调用 `setRibbonTheme()`，样式由自己的 QStyle 负责 |

## 4. 策略一：整个应用跟随 Ribbon 主题（默认）

### 4.1 在 main 中不需要做任何事

开关默认开启，`applyThemeToApplication()` 可以直接使用。注意开关应在创建窗口之前设置（本策略保持默认即可，无需调用），因此 `main.cpp` 非常干净：

```cpp
#include "mainwindow.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    MainWindow w;  // SARibbonMainWindow 子类
    w.show();
    return a.exec();
}
```

### 4.2 在主窗口中联动

在构造函数里连接 `ribbonThemeChanged`，并在启动时先应用一次当前主题（默认是 `RibbonThemeOffice2021Blue`）：

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>
#include <QMdiArea>

MainWindow::MainWindow(QWidget* par) : SARibbonMainWindow(par)
{
    // ... 构建界面 ...

    connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, &MainWindow::applyApplicationTheme);
    applyApplicationTheme(ribbonTheme());  // 启动时同步一次
}

void MainWindow::applyApplicationTheme(SARibbonTheme theme)
{
    // 主题只影响 ribbon 时（见策略二），这里直接返回
    if (!SA::isEnableApplicationTheme()) {
        return;
    }
    SA::applyThemeToApplication(theme);
    // QMdiArea 用自己的 background 画刷画工作区，调色板与 QSS 都改不了它，需显式写入
    if (mMdiArea) {
        mMdiArea->setBackground(QBrush(qApp->palette().color(QPalette::Window)));
    }
}
```

`example/MainWindowExample` 就是这种写法，效果截图与各主题外观见 [Ribbon主题](./SARibbon-theme.md) 的「主题总览」一节。

### 4.3 这半套样式表会覆盖什么

`themeApplicationStyleSheet()` 只包含非 ribbon 控件规则（窗口表面、状态栏、菜单栏、停靠窗口标题、页签、MDI 区域、菜单与提示、列表/表头、标准输入控件、复选框、分组框、对话框按钮），**不包含任何 `SARibbon*` 选择器**，因此不会和 ribbon 自己的 QSS 抢样式。它生成的资源引用（下拉/微调箭头）会按主题深浅自动选择 `ArrowDown.png` 或 `ArrowDownDark.png`。

## 5. 策略二：禁止联动（全局开关）

如果应用自己已经有完整主题（自己的调色板、自己的样式表、或由第三方 UI 框架管理），不希望 Ribbon 改写它们，就在 **main 函数创建任何窗口之前**关闭全局开关：

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);

    // 关闭「ribbon 主题联动整个应用」：默认开启，这里关闭
    // 此后 applyThemeToApplication() 变成空操作，qApp 的调色板与样式表都不会被 SARibbon 替换
    SA::setEnableApplicationTheme(false);

    MainWindow w;  // 窗口里只调用 setRibbonTheme()，ribbon 依然正常换肤
    w.show();
    return a.exec();
}
```

关闭后行为如下：

| 行为 | 开关开启（默认） | 开关关闭 |
|------|------------------|----------|
| `setRibbonTheme()` 换肤 ribbon | ✅ | ✅ |
| `applyThemeToApplication(theme)` | 设置 `qApp` 调色板 + 应用级 QSS | 立即返回，不做任何事 |
| `SA::themePalette(theme)` | 正常返回主题调色板 | 正常返回（纯生成函数，不受开关影响） |
| `SA::themeApplicationStyleSheet(theme)` | 正常返回主题 QSS 层 | 正常返回（纯生成函数，不受开关影响） |
| 应用已设置的 `qApp->palette()` / `qApp->styleSheet()` | 会被替换 | 保持原样 |

几个容易误解的点：

!!! note "开关的边界"
    - 开关是**进程级**全局设置，默认开启；在 `QApplication` 之前或之后调用都可以，但必须在第一次 `applyThemeToApplication()` 之前
    - 开关只决定**之后的** `applyThemeToApplication()` 是否生效，**不会回滚**已经装上的调色板/样式表
    - 开关不影响 `themePalette()` / `themeApplicationStyleSheet()`：应用仍可自行取用并合并（见策略三）
    - 开关不影响显式的 `setRibbonTheme()` / `setPalette()` / `setStyleSheet()` 调用

`example/MainWindowExample` 提供了命令行开关演示这个模式，可用于对比两种观感：

```powershell
build\bin\Release\MainWindowExample.exe --ribbon-only
```

## 6. 策略三：应用已有自己的样式，如何共存

核心原则：`applyThemeToApplication()` 会**整体替换** `qApp->styleSheet()`，所以只要应用自己也有全局样式表，就不要再用它，而是把两半取出来自己合并。合并时**主题层在前、应用层在后**，同等优先级下应用层胜出。

### 6.1 应用有全局样式表，想同时保留

```cpp
#include "SARibbonThemeManager.h"
#include <QApplication>

class ThemeBridge : public QObject
{
public:
    ThemeBridge(const QString& applicationQss, QObject* parent = nullptr)
        : QObject(parent), mApplicationQss(applicationQss)
    {
    }

    void apply(SARibbonTheme theme)
    {
        // 1) 调色板：让没有被子样式表覆盖到的控件也跟着主题
        qApp->setPalette(SA::themePalette(theme));
        // 2) 样式表：主题层 + 应用层，应用层在后，冲突时以应用层为准
        qApp->setStyleSheet(SA::themeApplicationStyleSheet(theme) + QLatin1Char('\n') + mApplicationQss);
    }

private:
    QString mApplicationQss;  ///< 应用自己的全局 QSS，只读保存，每次重建时复用
};
```

使用时把 `ThemeBridge::apply` 连接到 `ribbonThemeChanged`（并像策略一那样启动时调用一次）即可。切换主题时整张样式表会被重建，因此 `mApplicationQss` 必须是**完整、自洽**的一份字符串，而不是某次 `qApp->styleSheet()` 的残留。

### 6.2 想保留自己的调色板，只借用主题的 QSS 层

如果应用自己维护 `QPalette`（例如支持浅色/深色切换），只想让停靠窗口、页签、菜单这些“平台样式画不好”的部分跟随 ribbon：

```cpp
void MainWindow::applyApplicationTheme(SARibbonTheme theme)
{
    // 不调用 qApp->setPalette()，保留应用自己的调色板
    qApp->setStyleSheet(SA::themeApplicationStyleSheet(theme) + QLatin1Char('\n') + mApplicationQss);
}
```

!!! warning "这样做的前提"
    `themeApplicationStyleSheet()` 里写死了主题色，它覆盖到的控件（停靠窗口标题、页签、菜单、MDI 区域、标准输入控件）会显示主题色，而未被覆盖的控件（`QLabel`、普通 `QPushButton`、自定义控件）仍使用你的调色板。两套色板不一致时观感会割裂，因此更推荐 6.1 的做法，或干脆关闭联动（策略二）。

### 6.3 完全不想让 Ribbon 参与应用样式

如果应用主题由第三方框架（Fusion 皮肤、自研 QStyle、QML 主界面）完全掌控，直接用策略二关闭开关：

```cpp
SA::setEnableApplicationTheme(false);
```

窗口里只保留 `setRibbonTheme()`（以及你自己的 QSS 叠加逻辑），没有任何应用级副作用。

### 6.4 选择速查

| 应用已有的东西 | 建议 |
|----------------|------|
| 只有某个窗口的 `setStyleSheet()`（窗口级 QSS） | 用策略一即可：应用级 QSS 与窗口级 QSS 各管各的，窗口级优先 |
| `qApp->setStyleSheet()` 全局样式表 | 策略三 6.1：合并，而不是替换 |
| `qApp->setPalette()` 自定义调色板 | 策略三 6.1（两者一起换）或 6.2（只换 QSS 层），冲突明显时改用策略二 |
| 自研 `QStyle` / 第三方皮肤框架 | 策略二：关闭联动 |
| 用户自定义主题 `RibbonThemeUserDefine` | 三个函数对它都是空操作，应用自己管理调色板与样式表 |

## 7. 运行时切换与“还原”

因为 `ribbonThemeChanged` 在每次 `setRibbonTheme()` 后都会发出，上面所有策略都能做到运行时切换。如果中途需要恢复成应用原本的主题（例如进入“跟随系统”模式），先在启动时保存原始状态：

```cpp
// 启动时保存
const QPalette originalPalette = qApp->palette();
const QString originalStyleSheet = qApp->styleSheet();

// 需要还原时
SA::setEnableApplicationTheme(false);     // 阻止 SARibbon 再次改写
qApp->setPalette(originalPalette);
qApp->setStyleSheet(originalStyleSheet);
```

`qApp->setPalette()` 只影响没有显式设置过自己的调色板的控件；已经单独 `setPalette()` 过的窗口不会被覆盖，需要的话请自行处理。

## 8. 调色板映射关系

`themePalette()` 把主题调色板 JSON 翻译成 `QPalette` 角色：

| 调色板标记 | QPalette 角色 |
|-----------|---------------|
| `content-bg` | `Window`、`Button` |
| `text-color` | `WindowText`、`Text`、`ButtonText` |
| `input-bg` | `Base` |
| `selection-bg` | `Highlight`（前景自动取可读色 `selection-text`） |
| `menu-border` / `border-color` | 边框相关角色 |
| 主题深浅 | 自动生成 `Disabled` / `Inactive` 颜色组，禁用控件与失焦窗口不会退回系统浅色 |

## 9. 常见问题

!!! warning "QMdiSubWindow 的标题栏"
    MDI 子窗口的标题栏和最小化/还原/关闭按钮由平台 QStyle 绘制，**既不响应 QSS 也不响应 QPalette**。联动的范围是工作区底色、子窗口内容和停靠窗口；若连子窗口边框也要跟随主题，请改用由调色板驱动的 QStyle（如 Fusion）：

    ```cpp
    #include <QStyleFactory>
    QApplication::setStyle(QStyleFactory::create("Fusion"));  // 建议在创建窗口前调用
    ```

    使用 Fusion 时，`QMdiSubWindow` 在构造时取当时的调色板：运行时切换主题后，已存在的子窗口标题栏可能保留旧色，重建子窗口或重启后一致。可在构造主窗口之前先调用一次 `SA::applyThemeToApplication(initialTheme)`。

!!! warning "应用级样式表会影响所有控件"
    `qApp->setStyleSheet()` 的优先级高于平台样式，但低于控件自己的 `setStyleSheet()`。设置后所有窗口会重新计算样式，属于较重的操作；主题切换本身不频繁，可以接受，但不要在绘制/滚动等高频路径中调用。

!!! note "自定义主题"
    `RibbonThemeUserDefine` 没有内置调色板 JSON，`themePalette()` 返回平台默认调色板、`themeApplicationStyleSheet()` 返回空字符串、`applyThemeToApplication()` 不做任何事。自定义主题的应用级样式需要应用自行编写（可参考 [自定义Ribbon主题](./design-your-theme.md) 与 [JSON主题配置](./json-theme-config.md)）。

## 10. API 速查

| API | 头文件 | 说明 |
|-----|--------|------|
| `SA::applyThemeToApplication(theme)` | `SARibbonThemeManager.h` | 一步设置 `qApp` 调色板 + 非 ribbon QSS 层；受全局开关控制 |
| `SA::setEnableApplicationTheme(bool)` | `SARibbonThemeManager.h` | 全局开关，默认 `true`；`false` 时主题只影响 ribbon |
| `SA::isEnableApplicationTheme()` | `SARibbonThemeManager.h` | 查询开关状态，可在自己的联动代码里据此提前返回 |
| `SA::themePalette(theme)` | `SARibbonThemeManager.h` | 生成与主题匹配的 `QPalette`（纯函数，可自行设置） |
| `SA::themeApplicationStyleSheet(theme)` | `SARibbonThemeManager.h` | 生成非 ribbon 控件的 QSS 层（纯函数，可自行合并） |
| `ribbonThemeChanged(SARibbonTheme)` | `SARibbonMainWindow` / `SARibbonWidget` | 主题变化信号，联动逻辑挂在这里 |
| `SARibbonGallery::setDarkSurface(bool)` | `SARibbonGallery.h` | 手动切换 Gallery 分页按钮字形（主题引擎会自动调用） |

## 11. 参考资料

- [Ribbon主题](./SARibbon-theme.md)：全部内置主题、系列描述表、动态切换
- [自定义Ribbon主题](./design-your-theme.md)：用 QSS 编写完全自定义主题
- [JSON主题配置](./json-theme-config.md)：调色板 JSON 的字段与派生规则
- 示例：`example/MainWindowExample`（默认联动，`--ribbon-only` 演示关闭联动）
