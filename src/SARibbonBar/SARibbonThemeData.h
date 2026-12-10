#ifndef SARIBBONTHEMEDATA_H
#define SARIBBONTHEMEDATA_H
#include "SARibbonGlobal.h"
#include <QColor>
#include <QList>
#include <QMargins>
#include <QString>
#include <functional>

namespace SA
{

// Context category highlight function type (same signature as SARibbonBar::FpContextCategoryHighlight)
using SARibbonThemeContextHighlight = std::function< QColor(const QColor&) >;

/**
 * \if ENGLISH
 * @brief Static descriptor table of the built-in ribbon themes
 * @details A built-in theme is one row in a single table: family, display name, palette JSON, QSS
 *          template, tab indicator, dark flags, tab margin, context category colors, context
 *          highlight and baseline color. Before this table the same data lived in five maps plus
 *          two switches inside SARibbonThemeManager / SARibbonUtil, so adding a theme meant touching
 *          several places and a forgotten row failed silently.
 *
 *          The table is descriptor-only: it stores no current theme. The active theme stays on
 *          SARibbonMainWindow / SARibbonWidget, so the same data can feed the theme chooser of an
 *          example, the QML front end and the widgets theme manager without a global singleton.
 * @note The historical 2.x themes are part of the table so a theme chooser lists everything that
 *       SARibbon can render. Office 2021 / Dark / Dark2 belong to the Modern family because 3.0
 *       merged them there; their palette and template stay the 2.x files.
 * \endif
 *
 * \if CHINESE
 * @brief 内置 ribbon 主题的静态描述表
 * @details 一个内置主题是同一张表里的一行：系列、显示名、调色板 JSON、QSS 模板、页签指示器、
 *          深色标记、标签边距、上下文标签颜色、上下文高亮函数和基线色。此前同一份数据散落在
 *          SARibbonThemeManager / SARibbonUtil 的五张 map 和两个 switch 里，新增主题要改多处，
 *          漏掉一处也不会报错。
 *
 *          本类只提供描述数据，不保存当前主题：当前主题仍由 SARibbonMainWindow / SARibbonWidget
 *          持有，因此同一份表可以同时供示例的主题选择器、QML 前端和 widgets 主题管理器使用，
 *          无需全局单例。
 * @note 表里也包含 2.x 的历史主题，主题选择器因此能列出 SARibbon 能渲染的全部主题。
 *       Office 2021 / Dark / Dark2 归入 Modern 系列（3.0 把它们并入了该系列），调色板与模板
 *       仍沿用 2.x 的既有文件。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonThemeData
{
public:
    // The default theme of the library (kept as the 2.x default)
    static SARibbonTheme defaultTheme();

    // All built-in families in presentation order
    static QList< SARibbonThemeFamily > families();

    // Family of a built-in theme; user-defined themes report Modern
    static SARibbonThemeFamily themeFamily(SARibbonTheme theme);

    // English family name, suitable as a fallback when no translation is loaded
    static QString familyDisplayName(SARibbonThemeFamily family);

    // English theme name, suitable as a fallback when no translation is loaded
    static QString themeDisplayName(SARibbonTheme theme);

    // Themes of a family in presentation order
    static QList< SARibbonTheme > themesOfFamily(SARibbonThemeFamily family);

    // Default variant of a family (the first one in presentation order)
    static SARibbonTheme defaultThemeOfFamily(SARibbonThemeFamily family);

    // Whether the theme is one of the built-in themes
    static bool isBuiltInTheme(SARibbonTheme theme);

    // Built-in palette resource path of a theme (empty for RibbonThemeUserDefine)
    static QString themePalettePath(SARibbonTheme theme);

    // Built-in QSS template resource path of a theme (empty for RibbonThemeUserDefine)
    static QString themeTemplatePath(SARibbonTheme theme);

    // Selected-tab indicator painted by the tab bar (None for the legacy families)
    static SARibbonTabIndicator themeTabIndicator(SARibbonTheme theme);

    // Whether a built-in theme is a dark theme
    static bool isDarkTheme(SARibbonTheme theme);

    // Whether a built-in theme paints a dark (or strongly colored) title row
    static bool isDarkHeaderTheme(SARibbonTheme theme);

    // Tab margin per theme (affects SARibbonContextCategory drawing)
    static QMargins themeMargins(SARibbonTheme theme);

    // Context category color list per theme
    static QList< QColor > themeContextColorList(SARibbonTheme theme);

    // Context category highlight function per theme
    static SARibbonThemeContextHighlight themeContextHighlight(SARibbonTheme theme);

    // Tab bar baseline color per theme (only the Office 2013 family has a visible baseline)
    static QColor themeBaselineColor(SARibbonTheme theme);
};

}  // namespace SA

#endif  // SARIBBONTHEMEDATA_H
