#include "SARibbonThemeData.h"
#include <SARibbonCore/SARibbonCoreUtil.h>
#include <QMargins>
#include <QString>
#include <map>

namespace SARibbon
{
namespace Core
{

// ===================================================
// Static theme data maps (moved verbatim from SARibbonThemeManager.cpp, values unchanged)
// ===================================================

// Tab margin per theme (affects SARibbonContextCategory drawing)
static const std::map< SARibbonTheme, QMargins > s_themeMargins = {
    { SARibbonTheme::RibbonThemeWindows7, QMargins(5, 0, 0, 0) },
    { SARibbonTheme::RibbonThemeOffice2013, QMargins(5, 0, 0, 0) },
    { SARibbonTheme::RibbonThemeOffice2016Blue, QMargins(5, 0, 0, 0) },
    { SARibbonTheme::RibbonThemeOffice2016Green, QMargins(5, 0, 0, 0) },
    { SARibbonTheme::RibbonThemeOffice2016Dark, QMargins(5, 0, 0, 0) },
    { SARibbonTheme::RibbonThemeDark, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeDark2, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeOffice2021Blue, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeOffice2021Green, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeOffice2021Dark, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeModernLight, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeModernDark, QMargins(4, 0, 4, 0) },
    { SARibbonTheme::RibbonThemeModernBlue, QMargins(4, 0, 4, 0) }
};

// Highlight function: produce a darker variant of the context category color
static const SARibbonFpContextCategoryHighlight s_csDarkerHighlight = [](const QColor& c) -> QColor {
    return c.darker();
};

// Highlight function: produce a more vibrant variant of the context category color
static const SARibbonFpContextCategoryHighlight s_csVibrantHighlight = [](const QColor& c) -> QColor {
    return SA::makeColorVibrant(c);
};

// Context category highlight function per theme
static const std::map< SARibbonTheme, SARibbonFpContextCategoryHighlight > s_themeContextHighlights = {
    { SARibbonTheme::RibbonThemeWindows7, s_csVibrantHighlight },
    { SARibbonTheme::RibbonThemeOffice2013, s_csVibrantHighlight },
    { SARibbonTheme::RibbonThemeDark, s_csVibrantHighlight },
    { SARibbonTheme::RibbonThemeOffice2016Blue, s_csDarkerHighlight },
    { SARibbonTheme::RibbonThemeOffice2016Green, s_csDarkerHighlight },
    { SARibbonTheme::RibbonThemeOffice2016Dark, s_csDarkerHighlight },
    { SARibbonTheme::RibbonThemeOffice2021Blue, [](const QColor&) -> QColor { return QColor(39, 96, 167); } },
    { SARibbonTheme::RibbonThemeDark2, s_csVibrantHighlight },
    { SARibbonTheme::RibbonThemeOffice2021Green, s_csVibrantHighlight },
    { SARibbonTheme::RibbonThemeOffice2021Dark, s_csVibrantHighlight },
    { SARibbonTheme::RibbonThemeModernLight, [](const QColor&) -> QColor { return QColor(15, 108, 189); } },
    { SARibbonTheme::RibbonThemeModernDark, [](const QColor&) -> QColor { return QColor(76, 194, 255); } },
    { SARibbonTheme::RibbonThemeModernBlue, [](const QColor&) -> QColor { return QColor(15, 108, 189); } }
};

// Context category color list per theme
static const std::map< SARibbonTheme, QList< QColor > > s_themeContextColorLists = {
    { SARibbonTheme::RibbonThemeWindows7, {} },
    { SARibbonTheme::RibbonThemeOffice2013, {} },
    { SARibbonTheme::RibbonThemeDark, {} },
    { SARibbonTheme::RibbonThemeOffice2016Blue, { QColor(18, 64, 120) } },
    { SARibbonTheme::RibbonThemeOffice2016Green, { QColor(24, 96, 48) } },
    { SARibbonTheme::RibbonThemeOffice2016Dark, { QColor(60, 60, 60) } },
    { SARibbonTheme::RibbonThemeOffice2021Blue, { QColor(209, 207, 209) } },
    { SARibbonTheme::RibbonThemeDark2, { QColor(42, 141, 181) } },
    { SARibbonTheme::RibbonThemeOffice2021Green, { QColor(180, 200, 180) } },
    { SARibbonTheme::RibbonThemeOffice2021Dark, { QColor(80, 80, 80) } },
    { SARibbonTheme::RibbonThemeModernLight, { QColor(215, 231, 247) } },
    { SARibbonTheme::RibbonThemeModernDark, { QColor(47, 74, 95) } },
    { SARibbonTheme::RibbonThemeModernBlue, { QColor(215, 231, 247) } }
};

// Tab bar baseline color per theme (only Office2013 has a visible baseline)
static const std::map< SARibbonTheme, QColor > s_themeBaselineColors = {
    { SARibbonTheme::RibbonThemeWindows7, QColor() },
    { SARibbonTheme::RibbonThemeOffice2013, QColor(186, 201, 219) },
    { SARibbonTheme::RibbonThemeOffice2016Blue, QColor() },
    { SARibbonTheme::RibbonThemeOffice2016Green, QColor() },
    { SARibbonTheme::RibbonThemeOffice2016Dark, QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Blue, QColor() },
    { SARibbonTheme::RibbonThemeDark, QColor() },
    { SARibbonTheme::RibbonThemeDark2, QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Green, QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Dark, QColor() },
    { SARibbonTheme::RibbonThemeModernLight, QColor() },
    { SARibbonTheme::RibbonThemeModernDark, QColor() },
    { SARibbonTheme::RibbonThemeModernBlue, QColor() }
};

SARibbonThemeData::SARibbonThemeData(QObject* parent) : QObject(parent)
{
}

SARibbonThemeData::~SARibbonThemeData()
{
    // 静态析构期 QCoreApplication 已亡：不得发射信号、不得触碰 app 对象
}

SARibbonThemeData* SARibbonThemeData::instance()
{
    static SARibbonThemeData s_themeData;  // C++11 magic static, thread-safe init
    return &s_themeData;
}

SARibbonTheme SARibbonThemeData::theme() const
{
    return mTheme;
}

void SARibbonThemeData::setTheme(SARibbonTheme theme)
{
    if (mTheme == theme) {
        return;
    }
    mTheme = theme;
    Q_EMIT themeChanged(theme);
}

SARibbonThemePalette SARibbonThemeData::palette() const
{
    return mPalette;
}

void SARibbonThemeData::setPalette(const SARibbonThemePalette& palette)
{
    mPalette = palette;
    Q_EMIT paletteChanged();
}

/**
 * \if ENGLISH
 * @brief Resolve the built-in palette resource path of a theme
 * @details The single source of truth for the theme -> palette JSON mapping.
 *          It used to be duplicated verbatim in four translation units
 *          (SARibbonMainWindow.cpp / SARibbonThemeManager.cpp / SARibbonUtil.cpp
 *          in widgets and RibbonTheme.cpp in QML); both front ends now call this
 *          one function, so the resource prefix ":/SARibbonTheme/resource" is
 *          guaranteed identical everywhere. RibbonThemeUserDefine deliberately
 *          returns an empty string: a user-defined theme has no built-in
 *          palette, and the caller must keep whatever palette the user loaded
 *          instead of silently falling back to the previous theme's colors.
 * \endif
 *
 * \if CHINESE
 * @brief 解析主题对应的内置调色板资源路径
 * @details 主题 -> 调色板 JSON 映射的唯一来源。原先该 switch 在四个编译单元里
 *          逐字重复（widgets 的 SARibbonMainWindow.cpp / SARibbonThemeManager.cpp
 *          / SARibbonUtil.cpp 与 QML 的 RibbonTheme.cpp），现两个前端都调用本函数，
 *          资源前缀 ":/SARibbonTheme/resource" 因此处处一致。
 *          RibbonThemeUserDefine 刻意返回空串：自定义主题没有内置调色板，调用方
 *          必须保留用户已加载的调色板，而不是静默沿用上一个主题的色值。
 * \endif
 */
QString SARibbonThemeData::themePalettePath(SARibbonTheme theme)
{
    switch (theme) {
    case SARibbonTheme::RibbonThemeOffice2016Blue:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2016-blue.json");
    case SARibbonTheme::RibbonThemeOffice2016Green:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2016-green.json");
    case SARibbonTheme::RibbonThemeOffice2016Dark:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2016-dark.json");
    case SARibbonTheme::RibbonThemeOffice2021Blue:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2021-blue.json");
    case SARibbonTheme::RibbonThemeOffice2021Green:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2021-green.json");
    case SARibbonTheme::RibbonThemeOffice2021Dark:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2021-dark.json");
    case SARibbonTheme::RibbonThemeDark:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/dark-default.json");
    case SARibbonTheme::RibbonThemeDark2:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/dark2-default.json");
    case SARibbonTheme::RibbonThemeWindows7:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/win7-default.json");
    case SARibbonTheme::RibbonThemeOffice2013:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/office2013-default.json");
    case SARibbonTheme::RibbonThemeModernLight:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/modern-light.json");
    case SARibbonTheme::RibbonThemeModernDark:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/modern-dark.json");
    case SARibbonTheme::RibbonThemeModernBlue:
        return QStringLiteral(":/SARibbonTheme/resource/palettes/modern-blue.json");
    case SARibbonTheme::RibbonThemeUserDefine:
    default:
        return QString();
    }
}

/**
 * \if ENGLISH
 * @brief Resolve the QSS template resource path of a theme
 * @details Single source of truth for the theme -> QSS template mapping. The modern
 *          theme family (Office 2021 / Dark / Dark2 / Modern) shares one token-driven
 *          modern.qss so structural polish lands once; Office 2016, Office 2013 and
 *          Windows 7 keep their period-specific templates.
 * \endif
 *
 * \if CHINESE
 * @brief 解析主题对应的 QSS 模板资源路径
 * @details 主题 -> QSS 模板映射的唯一来源。现代主题族（Office 2021 / Dark / Dark2 /
 *          Modern）共用一份 token 驱动的 modern.qss，结构层面的打磨只做一次；
 *          Office 2016、Office 2013 与 Windows 7 保留各自的时代风格模板。
 * \endif
 */
QString SARibbonThemeData::themeTemplatePath(SARibbonTheme theme)
{
    switch (theme) {
    case SARibbonTheme::RibbonThemeOffice2016Blue:
    case SARibbonTheme::RibbonThemeOffice2016Green:
    case SARibbonTheme::RibbonThemeOffice2016Dark:
        return QStringLiteral(":/SARibbonTheme/resource/templates/office2016.qss");
    case SARibbonTheme::RibbonThemeOffice2021Blue:
    case SARibbonTheme::RibbonThemeOffice2021Green:
    case SARibbonTheme::RibbonThemeOffice2021Dark:
    case SARibbonTheme::RibbonThemeDark:
    case SARibbonTheme::RibbonThemeDark2:
    case SARibbonTheme::RibbonThemeModernLight:
    case SARibbonTheme::RibbonThemeModernDark:
    case SARibbonTheme::RibbonThemeModernBlue:
        return QStringLiteral(":/SARibbonTheme/resource/templates/modern.qss");
    case SARibbonTheme::RibbonThemeWindows7:
        return QStringLiteral(":/SARibbonTheme/resource/templates/win7.qss");
    case SARibbonTheme::RibbonThemeOffice2013:
        return QStringLiteral(":/SARibbonTheme/resource/templates/office2013.qss");
    case SARibbonTheme::RibbonThemeUserDefine:
    default:
        return QString();
    }
}

/**
 * \if ENGLISH
 * @brief Whether a built-in theme is a dark theme
 * @details Front ends need this for decisions that are not expressible in QSS
 *          (window glyph color, icon tinting in examples, palette defaults).
 *          User-defined themes are reported as light; use the palette's isDark
 *          flag when a custom palette must drive the decision.
 * \endif
 *
 * \if CHINESE
 * @brief 判断内置主题是否为深色主题
 * @details 前端需要该信息做 QSS 无法表达的判断（窗口按钮图元颜色、示例图标染色、
 *          调色板默认值等）。用户自定义主题按浅色处理；自定义调色板需要该信息时
 *          以调色板的 isDark 字段为准。
 * \endif
 */
bool SARibbonThemeData::isDarkTheme(SARibbonTheme theme)
{
    switch (theme) {
    case SARibbonTheme::RibbonThemeOffice2016Dark:
    case SARibbonTheme::RibbonThemeOffice2021Dark:
    case SARibbonTheme::RibbonThemeDark:
    case SARibbonTheme::RibbonThemeDark2:
    case SARibbonTheme::RibbonThemeModernDark:
        return true;
    default:
        return false;
    }
}

/**
 * \if ENGLISH
 * @brief Whether a built-in theme paints a dark or strongly colored title row
 * @details A theme can have a light content area but still need light glyphs on the
 *          header (Office 2016 blue/green, Modern Blue). This is separate from
 *          isDarkTheme(), which describes the whole surface hierarchy.
 * \endif
 *
 * \if CHINESE
 * @brief 判断内置主题是否使用深色或深色相的标题栏
 * @details 某些主题内容区是浅色，但标题栏是深蓝/深绿，同样需要浅色图元
 *          （Office 2016 蓝/绿、Modern Blue）。它与描述整体明暗的
 *          isDarkTheme() 是两个维度。
 * \endif
 */
bool SARibbonThemeData::isDarkHeaderTheme(SARibbonTheme theme)
{
    switch (theme) {
    case SARibbonTheme::RibbonThemeOffice2016Blue:
    case SARibbonTheme::RibbonThemeOffice2016Green:
    case SARibbonTheme::RibbonThemeOffice2016Dark:
    case SARibbonTheme::RibbonThemeOffice2021Dark:
    case SARibbonTheme::RibbonThemeDark:
    case SARibbonTheme::RibbonThemeDark2:
    case SARibbonTheme::RibbonThemeModernDark:
    case SARibbonTheme::RibbonThemeModernBlue:
        return true;
    default:
        return false;
    }
}

QMargins SARibbonThemeData::themeMargins(SARibbonTheme theme)
{
    auto it = s_themeMargins.find(theme);
    return (it != s_themeMargins.end()) ? it->second : QMargins();
}

QList< QColor > SARibbonThemeData::themeContextColorList(SARibbonTheme theme)
{
    auto it = s_themeContextColorLists.find(theme);
    return (it != s_themeContextColorLists.end()) ? it->second : QList< QColor >();
}

SARibbonFpContextCategoryHighlight SARibbonThemeData::themeContextHighlight(SARibbonTheme theme)
{
    auto it = s_themeContextHighlights.find(theme);
    return (it != s_themeContextHighlights.end())
               ? it->second
               : SARibbonFpContextCategoryHighlight();
}

QColor SARibbonThemeData::themeBaselineColor(SARibbonTheme theme)
{
    auto it = s_themeBaselineColors.find(theme);
    return (it != s_themeBaselineColors.end()) ? it->second : QColor();
}

}
}
