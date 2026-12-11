#include "SARibbonThemeManager.h"
#include "SARibbonBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonGallery.h"
#include "SARibbonUtil.h"
#include "SARibbonThemePalette.h"
#include "SARibbonThemeData.h"
#include <QMargins>
#include <QColor>
#include <QFile>
#include <QIODevice>
#include <QDir>
#include <QCoreApplication>
#include <QApplication>
#include <QDebug>
#include <QHash>
#include <QPalette>

namespace SA
{

// ===================================================
// Theme data
// ===================================================
// Every built-in theme's palette, template, margin, context colors, highlight
// and baseline live in SA::SARibbonThemeData (one row per theme). This file only
// applies them, so adding a theme never means editing the maps that used to live
// here.
// ===================================================
// QSS resource text cache
// ===================================================

/**
 * \if ENGLISH
 * @brief Load text content from a Qt resource path with static caching
 * @details The file content is cached in a static QHash for the lifetime of the process.
 *          Repeated calls with the same path return the cached content without disk I/O.
 *          Qt resources are memory-mapped, so the initial read is already fast, but this
 *          avoids redundant string allocations on repeated theme switches.
 * @param path Qt resource path (e.g. ":/SARibbonTheme/resource/theme-base.qss")
 * @return File content as a UTF-8 string, or an empty string if the file cannot be opened
 * \endif
 *
 * \if CHINESE
 * @brief 从 Qt 资源路径加载文本内容，带有静态缓存
 * @details 文件内容缓存在静态 QHash 中，生命周期为整个进程。
 *          使用相同路径的重复调用返回缓存内容，无需磁盘 I/O。
 *          Qt 资源文件是内存映射的，因此首次读取已经很快，但此函数
 *          避免了重复主题切换时的冗余字符串分配。
 * @param path Qt 资源路径（如 ":/SARibbonTheme/resource/theme-base.qss"）
 * @return 文件内容的 UTF-8 字符串，若无法打开则返回空字符串
 * \endif
 */
static QString loadResourceText(const QString& path)
{
    static QHash< QString, QString > cache;
    auto it = cache.constFind(path);
    if (it != cache.constEnd()) {
        return it.value();
    }
    QFile f(path);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        cache[path] = QString::fromUtf8(f.readAll());
        return cache[path];
    }
    return QString();
}

void applyRibbonTheme(QWidget* w, SARibbonBar* bar, SARibbonTheme theme)
{
    SARibbonThemePalette palette;
    QString palettePath = SARibbonThemeData::themePalettePath(theme);
    if (!palettePath.isEmpty()) {
        if (palette.loadFromFile(palettePath)) {
            applyRibbonTheme(w, bar, theme, palette);
            return;
        }
        qWarning() << "applyRibbonTheme: failed to load palette" << palettePath
                     << "for theme" << static_cast<int>(theme) << "- falling back to built-in QSS";
    }
    applyRibbonTheme(w, bar, theme, SARibbonThemePalette());
}

/**
 * \if ENGLISH
 * @brief Apply a ribbon theme with custom color palette
 *
 * This overload loads the QSS template for the specified theme and replaces color tokens
 * using the provided palette. If the palette is empty or no template is found for the theme,
 * it falls back to loading the base QSS only (without theme-specific colors).
 *
 * After applying the stylesheet, the function also configures theme-dependent ribbon bar
 * properties: tab bar margins, context category colors, context category highlight function,
 * and tab bar baseline color.
 *
 * @param w The widget that receives the QSS stylesheet
 * @param bar The SARibbonBar whose theme-dependent properties are configured (may be null)
 * @param theme The built-in ribbon theme to apply
 * @param palette The color palette for token replacement in the QSS template
 * \endif
 *
 * \if CHINESE
 * @brief 使用自定义调色板应用ribbon主题
 *
 * 此重载加载指定主题的QSS模板，并使用提供的调色板替换颜色标记。
 * 如果调色板为空或主题没有对应的模板，则回退到仅加载基础QSS（不含主题特定颜色）。
 *
 * 应用样式表后，此函数还会配置主题依赖的ribbon栏属性：标签栏边距、上下文标签颜色、
 * 上下文标签高亮函数以及标签栏基线颜色。
 *
 * @param w 接收QSS样式表的窗口部件
 * @param bar 需要配置主题依赖属性的SARibbonBar（可为null）
 * @param theme 要应用的内置ribbon主题
 * @param palette 用于QSS模板中标记替换的调色板
 * \endif
 */
void applyRibbonTheme(QWidget* w, SARibbonBar* bar, SARibbonTheme theme,
                      const SARibbonThemePalette& palette)
{
    // If palette is provided and a template exists, use template-based approach
    QString templatePath = SARibbonThemeData::themeTemplatePath(theme);
    if (palette.variables().size() > 0 && !templatePath.isEmpty() && w) {
        QString baseQss = loadResourceText(":/SARibbonTheme/resource/theme-base.qss");

        // Load the QSS template
        QString templateQss = loadResourceText(templatePath);
        if (!templateQss.isEmpty()) {
            // Replace {{token}} placeholders with palette colors
            QString processedQss = SA::replaceQssTokens(templateQss, palette);
            w->setStyleSheet(baseQss + "\n" + processedQss);
        } else {
            // Template file not found, fall back to base QSS
            qWarning() << "applyRibbonTheme: template not found:" << templatePath
                       << "- falling back to base QSS";
            w->setStyleSheet(loadResourceText(":/SARibbonTheme/resource/theme-base.qss"));
        }
    } else if (w) {
        // Empty palette — fall back to base QSS only
        w->setStyleSheet(loadResourceText(":/SARibbonTheme/resource/theme-base.qss"));
    }

    // 1b. The gallery paging buttons carry their arrows as icons, which QSS cannot recolor, so the
    //     theme engine tells every gallery under the themed widget which surface it sits on.
    if (w) {
        const bool darkSurface    = palette.isDark();
        const QList< SARibbonGallery* > galleries = w->findChildren< SARibbonGallery* >();
        for (SARibbonGallery* gallery : galleries) {
            gallery->setDarkSurface(darkSurface);
        }
    }

    if (!bar) {
        return;
    }

    // 2. Adjust the tab bar to the theme: margin and selected-tab indicator. The
    //    indicator style is structural theme data (not a template-path guess):
    //    Modern asks for Underline, Tonal for Pill, Engineering and the legacy
    //    families for None (their QSS fills the selected tab). The palette still
    //    supplies the indicator color; None ignores it.
    if (SARibbonTabBar* tab = bar->ribbonTabBar()) {
        tab->setTabMargin(SARibbonThemeData::themeMargins(theme));
        const SARibbonTabIndicator indicator = SARibbonThemeData::themeTabIndicator(theme);
        tab->setTabIndicatorStyle(indicator);
        tab->setTabUnderlineColor(indicator == SARibbonTabIndicator::None
                                      ? QColor()
                                      : palette.color(QStringLiteral("tab-accent")));
    }

    // 3. Set context category color list
    bar->setContextCategoryColorList(SARibbonThemeData::themeContextColorList(theme));

    // 4. Register context category highlight function
    bar->setContextCategoryColorHighLight(SARibbonThemeData::themeContextHighlight(theme));

    // 5. Set tab bar baseline color
    bar->setTabBarBaseLineColor(SARibbonThemeData::themeBaselineColor(theme));
}

/**
 * \if ENGLISH
 * @brief Build the QPalette that matches a built-in theme
 * @details The ribbon QSS only styles ribbon widgets; everything else (dock contents, MDI
 *          documents, dialogs) takes its colors from QPalette. This loads the theme's palette JSON
 *          and translates it with SARibbonThemePalette::toQPalette(), so an application can hand
 *          the same palette to QApplication and keep non-ribbon windows in sync.
 * @param theme Built-in theme; RibbonThemeUserDefine has no built-in palette
 * @return The matching palette, or the platform default palette when the theme has no palette JSON
 * \endif
 *
 * \if CHINESE
 * @brief 构建与内置主题匹配的 QPalette
 * @details ribbon 的 QSS 只给 ribbon 控件上色；其余界面（停靠窗口内容、MDI 文档、对话框）的颜色
 *          来自 QPalette。本函数加载主题的调色板 JSON，并用 SARibbonThemePalette::toQPalette()
 *          翻译，应用因此可以把同一份调色板交给 QApplication，让非 ribbon 窗口一起跟随主题。
 * @param theme 内置主题；RibbonThemeUserDefine 没有内置调色板
 * @return 匹配的调色板；主题没有调色板 JSON 时返回平台默认调色板
 * \endif
 */
QPalette themePalette(SARibbonTheme theme)
{
    const QString palettePath = SARibbonThemeData::themePalettePath(theme);
    if (palettePath.isEmpty()) {
        return QPalette();
    }
    SARibbonThemePalette palette;
    if (!palette.loadFromFile(palettePath)) {
        qWarning() << "themePalette: failed to load palette" << palettePath << "for theme"
                   << static_cast< int >(theme);
        return QPalette();
    }
    return palette.toQPalette(QPalette());
}

/**
 * \if ENGLISH
 * @brief QSS for non-ribbon widgets of a built-in theme
 * @details Loads theme-application.qss and resolves its tokens with the theme's palette JSON. The
 *          sheet covers window surfaces, dock titles, tabs, the MDI workspace, menus, item views
 *          and standard inputs. It is deliberately separate from the ribbon QSS: apply it to
 *          QApplication (or merge it with an application-owned sheet) and keep
 *          SARibbonMainWindow::setRibbonTheme() for the ribbon itself.
 * @param theme Built-in theme; RibbonThemeUserDefine returns an empty string
 * @return The resolved application QSS, or an empty string when the theme has no palette JSON
 * \endif
 *
 * \if CHINESE
 * @brief 内置主题面向非 ribbon 控件的 QSS
 * @details 加载 theme-application.qss，并用主题的调色板 JSON 解析其中的标记。样式表覆盖窗口表面、
 *          停靠窗口标题、页签、MDI 工作区、菜单、列表视图和标准输入控件。它与 ribbon 的 QSS
 *          刻意分开：把它设置到 QApplication（或与应用程序自己的样式表合并），ribbon 本身仍由
 *          SARibbonMainWindow::setRibbonTheme() 负责。
 * @param theme 内置主题；RibbonThemeUserDefine 返回空字符串
 * @return 已解析的应用级 QSS；主题没有调色板 JSON 时返回空字符串
 * \endif
 */
QString themeApplicationStyleSheet(SARibbonTheme theme)
{
    const QString palettePath = SARibbonThemeData::themePalettePath(theme);
    if (palettePath.isEmpty()) {
        return QString();
    }
    SARibbonThemePalette palette;
    if (!palette.loadFromFile(palettePath)) {
        qWarning() << "themeApplicationStyleSheet: failed to load palette" << palettePath << "for theme"
                   << static_cast< int >(theme);
        return QString();
    }
    const QString templateQss = loadResourceText(":/SARibbonTheme/resource/theme-application.qss");
    if (templateQss.isEmpty()) {
        qWarning() << "themeApplicationStyleSheet: application QSS resource is missing";
        return QString();
    }
    return replaceQssTokens(templateQss, palette);
}

/**
 * \if ENGLISH
 * @brief Storage of the application-theme switch
 * @details A function-local static avoids static initialization order problems, matching
 *          SA::setEnableSystemDarkModeAutoSwitch().
 * @return Reference to the switch
 * \endif
 *
 * \if CHINESE
 * @brief 应用级主题联动开关的存储
 * @details 使用函数内静态变量而非全局静态变量，避免静态初始化顺序问题，与
 *          SA::setEnableSystemDarkModeAutoSwitch() 保持一致。
 * @return 开关变量的引用
 * \endif
 */
static bool& applicationThemeFlag()
{
    static bool enable = true;
    return enable;
}

/**
 * \if ENGLISH
 * @brief Apply a built-in theme to the whole application
 * @details Convenience wrapper for the common "the ribbon theme also themes the rest of the app"
 *          setup: installs themePalette() on QApplication and its non-ribbon QSS layer
 *          (themeApplicationStyleSheet()). The ribbon bar is not touched here, so pair this with
 *          SARibbonMainWindow::setRibbonTheme() / SARibbonWidget::setRibbonTheme(), for example
 *          from the ribbonThemeChanged signal.
 *
 *          This function does nothing when SA::setEnableApplicationTheme(false) has been called:
 *          the switch lets an application keep its own palette and stylesheet while the ribbon
 *          still follows its theme. It only gates this function; themePalette() and
 *          themeApplicationStyleSheet() stay pure generators and can always be merged manually.
 *
 *          Two Qt limits are worth knowing:
 *          - The application stylesheet is replaced, so call this before loading an application
 *            owned sheet, or merge themeApplicationStyleSheet() into that sheet yourself.
 *          - QMdiSubWindow draws its title bar with the platform style, which ignores both QSS and
 *            QPalette; switch to a palette-driven style such as Fusion if the frame itself must
 *            follow the theme.
 * @param theme Built-in theme; RibbonThemeUserDefine is a no-op because the application owns the
 *              palette and stylesheet of a user-defined theme
 * @sa setEnableApplicationTheme()
 * \endif
 *
 * \if CHINESE
 * @brief 把内置主题应用到整个应用
 * @details 面向「ribbon 主题也管理应用其余部分」这一常见需求的便捷封装：把 themePalette() 设置到
 *          QApplication，并设置面向非 ribbon 控件的样式表层（themeApplicationStyleSheet()）。
 *          本函数不触碰 ribbon，因此应与 SARibbonMainWindow::setRibbonTheme() /
 *          SARibbonWidget::setRibbonTheme() 配合使用，例如连接到 ribbonThemeChanged 信号。
 *
 *          调用 SA::setEnableApplicationTheme(false) 后本函数不做任何事：该开关让应用保留自己的
 *          调色板与样式表，而 ribbon 仍然跟随自己的主题。开关只作用于本函数；themePalette() 与
 *          themeApplicationStyleSheet() 始终是纯生成函数，任何时候都可以自行取用并合并。
 *
 *          Qt 的两个限制值得注意：
 *          - 应用级样式表会被替换：请在本函数之后再加载应用自己的样式表，或自行把
 *            themeApplicationStyleSheet() 合并进应用样式表。
 *          - QMdiSubWindow 的标题栏由平台样式绘制，既不响应 QSS 也不响应 QPalette；若连子窗口边框
 *            都要跟随主题，请改用 Fusion 这类由调色板驱动的样式。
 * @param theme 内置主题；RibbonThemeUserDefine 不做任何事，因为自定义主题的调色板与样式表由应用
 *              自行管理
 * @sa setEnableApplicationTheme()
 * \endif
 */
void applyThemeToApplication(SARibbonTheme theme)
{
    if (!qApp || !isEnableApplicationTheme()) {
        return;
    }
    const QString palettePath = SARibbonThemeData::themePalettePath(theme);
    if (palettePath.isEmpty()) {
        // A user-defined theme owns its palette and stylesheet; silently do nothing.
        return;
    }
    SARibbonThemePalette palette;
    if (!palette.loadFromFile(palettePath)) {
        qWarning() << "applyThemeToApplication: failed to load palette" << palettePath << "for theme"
                   << static_cast< int >(theme);
        return;
    }
    qApp->setPalette(palette.toQPalette(QPalette()));
    qApp->setStyleSheet(themeApplicationStyleSheet(theme));
}

/**
 * \if ENGLISH
 * @brief Enable or disable letting the ribbon theme also theme the whole application
 * @details Switching a ribbon theme only paints SARibbon* widgets, so dock contents, the MDI
 *          workspace, dialogs and ordinary inputs keep the application palette until
 *          applyThemeToApplication() installs a theme palette and an application QSS layer. Call
 *          this function with @c false before creating the application's windows (typically at the
 *          top of main) to keep that from happening: the ribbon still follows its own theme, but
 *          the application palette and stylesheet are never replaced by SARibbon.
 *
 *          The switch is enabled by default, preserving the existing behavior. It is a
 *          process-wide setting that only affects later applyThemeToApplication() calls; it does
 *          not roll back a palette or stylesheet that is already installed, and it does not affect
 *          themePalette() / themeApplicationStyleSheet(), which only generate strings and palettes.
 * @param on true to let the ribbon theme theme the whole application (default), false to theme the
 *           ribbon only
 * @sa isEnableApplicationTheme()
 * @sa applyThemeToApplication()
 * \endif
 *
 * \if CHINESE
 * @brief 开启或关闭「ribbon 主题联动设置整个应用」
 * @details 切换 ribbon 主题只会给 SARibbon* 控件上色，停靠窗口内容、MDI 工作区、对话框和普通输入
 *          控件仍使用应用调色板；只有调用 applyThemeToApplication() 才会把主题调色板与应用级 QSS
 *          装到 QApplication 上。若不想让 SARibbon 改写应用自己的调色板与样式表，可在创建窗口之前
 *          （通常在 main 开头）调用本函数并传入 @c false：此后 ribbon 仍跟随自己的主题切换，但应用
 *          调色板和样式表不会再被 SARibbon 替换。
 *
 *          开关默认开启，保持既有行为。它是进程级全局设置，只影响之后的 applyThemeToApplication()
 *          调用；不会回滚已经装上的调色板或样式表，也不影响 themePalette() /
 *          themeApplicationStyleSheet()（这两个函数只负责生成，取用与否由应用决定）。
 * @param on true 允许 ribbon 主题联动整个应用（默认），false 让主题只影响 ribbon
 * @sa isEnableApplicationTheme()
 * @sa applyThemeToApplication()
 * \endif
 */
void setEnableApplicationTheme(bool on)
{
    applicationThemeFlag() = on;
}

/**
 * \if ENGLISH
 * @brief Query whether the ribbon theme may also theme the whole application
 * @return true when applyThemeToApplication() is allowed to install the theme palette and the
 *         application QSS layer (default), false otherwise
 * @sa setEnableApplicationTheme()
 * \endif
 *
 * \if CHINESE
 * @brief 查询「ribbon 主题联动设置整个应用」是否开启
 * @return 允许 applyThemeToApplication() 设置主题调色板与应用级 QSS 时返回 true（默认），
 *         否则返回 false
 * @sa setEnableApplicationTheme()
 * \endif
 */
bool isEnableApplicationTheme()
{
    return applicationThemeFlag();
}

}