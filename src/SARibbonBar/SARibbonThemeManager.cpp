#include "SARibbonThemeManager.h"
#include "SARibbonBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonUtil.h"
#include "SARibbonThemePalette.h"
#include "SARibbonThemeData.h"
#include <QMargins>
#include <QColor>
#include <QFile>
#include <QIODevice>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <QHash>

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

}