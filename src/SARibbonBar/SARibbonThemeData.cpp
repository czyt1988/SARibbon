#include "SARibbonThemeData.h"
#include "SARibbonUtil.h"
#include <QString>

namespace SA
{

// ===================================================
// Theme descriptor table
// ===================================================
//
// Every built-in theme is one row: family, display name, palette, QSS template,
// tab indicator, dark flags, tab margin, context colors, context highlight and
// baseline. The palette JSON and the QSS template are the only other files a
// built-in theme needs.
namespace
{

// Highlight function: produce a darker variant of the context category color
static const SARibbonThemeContextHighlight s_csDarkerHighlight = [](const QColor& c) -> QColor {
    return c.darker();
};

// Highlight function: produce a more vibrant variant of the context category color
static const SARibbonThemeContextHighlight s_csVibrantHighlight = [](const QColor& c) -> QColor {
    return SA::makeColorVibrant(c);
};

// Highlight function: fixed accent used by the 2.x Office 2021 blue theme
static const SARibbonThemeContextHighlight s_csOffice2021Highlight = [](const QColor&) -> QColor {
    return QColor(39, 96, 167);
};

struct ThemeDescriptor
{
    SARibbonTheme theme;
    SARibbonThemeFamily family;
    const char* displayName;
    const char* palettePath;
    const char* templatePath;
    SARibbonTabIndicator tabIndicator;
    bool isDark;
    bool isDarkHeader;
    QMargins margins;
    QList< QColor > contextColors;
    SARibbonThemeContextHighlight contextHighlight;
    QColor baseline;
};

// Presentation order: family order, then the variants of each family. The 2.x
// historical themes keep their values; the 3.0 additions follow the same family
// they were merged into (Office 2021 / Dark / Dark2 -> Modern) so a theme
// chooser shows the historical variants next to their successors.
static const ThemeDescriptor s_themeDescriptors[] = {
    // ---- Modern ----------------------------------------------------------
    { SARibbonTheme::RibbonThemeModernLight,
      SARibbonThemeFamily::Modern,
      "Modern Light",
      ":/SARibbonTheme/resource/palettes/modern-light.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      SARibbonTabIndicator::Underline,
      false,
      false,
      QMargins(4, 0, 4, 0),
      { QColor(215, 231, 247) },
      [](const QColor&) -> QColor { return QColor(15, 108, 189); },
      QColor() },
    { SARibbonTheme::RibbonThemeModernBlue,
      SARibbonThemeFamily::Modern,
      "Modern Blue",
      ":/SARibbonTheme/resource/palettes/modern-blue.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      SARibbonTabIndicator::Underline,
      false,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(215, 231, 247) },
      [](const QColor&) -> QColor { return QColor(15, 108, 189); },
      QColor() },
    { SARibbonTheme::RibbonThemeModernGreen,
      SARibbonThemeFamily::Modern,
      "Modern Green",
      ":/SARibbonTheme/resource/palettes/modern-green.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      SARibbonTabIndicator::Underline,
      false,
      false,
      QMargins(4, 0, 4, 0),
      { QColor(180, 200, 180) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeModernDark,
      SARibbonThemeFamily::Modern,
      "Modern Dark",
      ":/SARibbonTheme/resource/palettes/modern-dark.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      SARibbonTabIndicator::Underline,
      true,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(47, 74, 95) },
      [](const QColor&) -> QColor { return QColor(76, 194, 255); },
      QColor() },
    { SARibbonTheme::RibbonThemeModernMidnight,
      SARibbonThemeFamily::Modern,
      "Modern Midnight",
      ":/SARibbonTheme/resource/palettes/modern-midnight.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      SARibbonTabIndicator::Underline,
      true,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(42, 141, 181) },
      s_csVibrantHighlight,
      QColor() },
    // Historical 2.x themes merged into the Modern family
    { SARibbonTheme::RibbonThemeOffice2021Blue,
      SARibbonThemeFamily::Modern,
      "Office 2021 Blue",
      ":/SARibbonTheme/resource/palettes/office2021-blue.json",
      ":/SARibbonTheme/resource/templates/office2021.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(5, 0, 5, 0),
      { QColor(209, 207, 209) },
      s_csOffice2021Highlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Green,
      SARibbonThemeFamily::Modern,
      "Office 2021 Green",
      ":/SARibbonTheme/resource/palettes/office2021-green.json",
      ":/SARibbonTheme/resource/templates/office2021.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(5, 0, 5, 0),
      { QColor(180, 200, 180) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Dark,
      SARibbonThemeFamily::Modern,
      "Office 2021 Dark",
      ":/SARibbonTheme/resource/palettes/office2021-dark.json",
      ":/SARibbonTheme/resource/templates/office2021.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(5, 0, 5, 0),
      { QColor(80, 80, 80) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeDark,
      SARibbonThemeFamily::Modern,
      "Dark",
      ":/SARibbonTheme/resource/palettes/dark-default.json",
      ":/SARibbonTheme/resource/templates/dark.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeDark2,
      SARibbonThemeFamily::Modern,
      "Dark 2",
      ":/SARibbonTheme/resource/palettes/dark2-default.json",
      ":/SARibbonTheme/resource/templates/dark2.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(42, 141, 181) },
      s_csVibrantHighlight,
      QColor() },

    // ---- Engineering -----------------------------------------------------
    { SARibbonTheme::RibbonThemeEngineeringLight,
      SARibbonThemeFamily::Engineering,
      "Engineering Light",
      ":/SARibbonTheme/resource/palettes/engineering-light.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(0, 0, 0, 0),
      { QColor(220, 230, 240) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeEngineeringDark,
      SARibbonThemeFamily::Engineering,
      "Engineering Dark",
      ":/SARibbonTheme/resource/palettes/engineering-dark.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(2, 0, 2, 0),
      { QColor(63, 91, 112) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeEngineeringSilver,
      SARibbonThemeFamily::Engineering,
      "Engineering Silver",
      ":/SARibbonTheme/resource/palettes/engineering-silver.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(2, 0, 2, 0),
      { QColor(201, 216, 228) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeEngineeringAmber,
      SARibbonThemeFamily::Engineering,
      "Engineering Amber",
      ":/SARibbonTheme/resource/palettes/engineering-amber.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(2, 0, 2, 0),
      { QColor(90, 62, 20) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeEngineeringBlueprint,
      SARibbonThemeFamily::Engineering,
      "Engineering Blueprint",
      ":/SARibbonTheme/resource/palettes/engineering-blueprint.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(2, 0, 2, 0),
      { QColor(30, 74, 94) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeEngineeringDrafting,
      SARibbonThemeFamily::Engineering,
      "Engineering Drafting",
      ":/SARibbonTheme/resource/palettes/engineering-drafting.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(1, 0, 1, 0),
      { QColor(227, 213, 192) },
      s_csDarkerHighlight,
      QColor() },

    // ---- High Contrast ---------------------------------------------------
    { SARibbonTheme::RibbonThemeHighContrastYellow,
      SARibbonThemeFamily::HighContrast,
      "High Contrast Yellow",
      ":/SARibbonTheme/resource/palettes/high-contrast-yellow.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(0, 0, 0, 0),
      { QColor(255, 212, 0) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeHighContrastCyan,
      SARibbonThemeFamily::HighContrast,
      "High Contrast Cyan",
      ":/SARibbonTheme/resource/palettes/high-contrast-cyan.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(0, 0, 0, 0),
      { QColor(0, 212, 255) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeHighContrastWhite,
      SARibbonThemeFamily::HighContrast,
      "High Contrast White",
      ":/SARibbonTheme/resource/palettes/high-contrast-white.json",
      ":/SARibbonTheme/resource/templates/engineering.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(0, 0, 0, 0),
      { QColor(0, 90, 200) },
      s_csDarkerHighlight,
      QColor() },

    // ---- Windows 7 -------------------------------------------------------
    { SARibbonTheme::RibbonThemeWindows7,
      SARibbonThemeFamily::Windows7,
      "Windows 7",
      ":/SARibbonTheme/resource/palettes/win7-default.json",
      ":/SARibbonTheme/resource/templates/win7.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeWindows7Aero,
      SARibbonThemeFamily::Windows7,
      "Windows 7 Aero",
      ":/SARibbonTheme/resource/palettes/win7-aero.json",
      ":/SARibbonTheme/resource/templates/win7.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor() },

    // ---- Office 2013 -----------------------------------------------------
    { SARibbonTheme::RibbonThemeOffice2013,
      SARibbonThemeFamily::Office2013,
      "Office 2013",
      ":/SARibbonTheme/resource/palettes/office2013-default.json",
      ":/SARibbonTheme/resource/templates/office2013.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor(186, 201, 219) },
    { SARibbonTheme::RibbonThemeOffice2013White,
      SARibbonThemeFamily::Office2013,
      "Office 2013 White",
      ":/SARibbonTheme/resource/palettes/office2013-white.json",
      ":/SARibbonTheme/resource/templates/office2013.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor(186, 201, 219) },

    // ---- Office 2016 -----------------------------------------------------
    { SARibbonTheme::RibbonThemeOffice2016Blue,
      SARibbonThemeFamily::Office2016,
      "Office 2016 Blue",
      ":/SARibbonTheme/resource/palettes/office2016-blue.json",
      ":/SARibbonTheme/resource/templates/office2016.qss",
      SARibbonTabIndicator::None,
      false,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(18, 64, 120) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2016Green,
      SARibbonThemeFamily::Office2016,
      "Office 2016 Green",
      ":/SARibbonTheme/resource/palettes/office2016-green.json",
      ":/SARibbonTheme/resource/templates/office2016.qss",
      SARibbonTabIndicator::None,
      false,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(24, 96, 48) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2016Dark,
      SARibbonThemeFamily::Office2016,
      "Office 2016 Dark",
      ":/SARibbonTheme/resource/palettes/office2016-dark.json",
      ":/SARibbonTheme/resource/templates/office2016.qss",
      SARibbonTabIndicator::None,
      true,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(60, 60, 60) },
      s_csDarkerHighlight,
      QColor() },

    // ---- Classic ---------------------------------------------------------
    { SARibbonTheme::RibbonThemeClassicBlue,
      SARibbonThemeFamily::Classic,
      "Classic Blue",
      ":/SARibbonTheme/resource/palettes/classic-blue.json",
      ":/SARibbonTheme/resource/templates/classic.qss",
      SARibbonTabIndicator::None,
      false,
      true,
      QMargins(3, 0, 3, 0),
      { QColor(170, 200, 235) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeClassicSilver,
      SARibbonThemeFamily::Classic,
      "Classic Silver",
      ":/SARibbonTheme/resource/palettes/classic-silver.json",
      ":/SARibbonTheme/resource/templates/classic.qss",
      SARibbonTabIndicator::None,
      false,
      false,
      QMargins(3, 0, 3, 0),
      { QColor(200, 205, 210) },
      s_csDarkerHighlight,
      QColor() },

    // ---- Tonal -----------------------------------------------------------
    { SARibbonTheme::RibbonThemeTonalLight,
      SARibbonThemeFamily::Tonal,
      "Tonal Light",
      ":/SARibbonTheme/resource/palettes/tonal-light.json",
      ":/SARibbonTheme/resource/templates/tonal.qss",
      SARibbonTabIndicator::Pill,
      false,
      true,
      QMargins(6, 0, 6, 0),
      { QColor(231, 222, 248) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeTonalDark,
      SARibbonThemeFamily::Tonal,
      "Tonal Dark",
      ":/SARibbonTheme/resource/palettes/tonal-dark.json",
      ":/SARibbonTheme/resource/templates/tonal.qss",
      SARibbonTabIndicator::Pill,
      true,
      true,
      QMargins(6, 0, 6, 0),
      { QColor(74, 55, 110) },
      s_csVibrantHighlight,
      QColor() }
};

const ThemeDescriptor* findDescriptor(SARibbonTheme theme)
{
    for (const ThemeDescriptor& descriptor : s_themeDescriptors) {
        if (descriptor.theme == theme) {
            return &descriptor;
        }
    }
    return nullptr;
}

}  // namespace

/**
 * \if ENGLISH
 * @brief The default theme of the library
 * @details 2.x keeps RibbonThemeOffice2021Blue as its default so existing applications do not
 *          change appearance after upgrading.
 * \endif
 *
 * \if CHINESE
 * @brief 库的默认主题
 * @details 2.x 保持 RibbonThemeOffice2021Blue 为默认值，升级后的既有应用外观不变。
 * \endif
 */
SARibbonTheme SARibbonThemeData::defaultTheme()
{
    return SARibbonTheme::RibbonThemeOffice2021Blue;
}

/**
 * \if ENGLISH
 * @brief All built-in families in presentation order
 * @details This is the order a theme chooser should use: the Modern family first, then Engineering,
 *          accessibility, the three legacy lineages, and finally the structural additions
 *          (Classic, Tonal).
 * \endif
 *
 * \if CHINESE
 * @brief 按展示顺序返回全部内置系列
 * @details 主题选择器应使用该顺序：Modern 首先，随后是 Engineering、无障碍高对比、三个经典
 *          时代系列，最后是新增的结构系列（Classic、Tonal）。
 * \endif
 */
QList< SARibbonThemeFamily > SARibbonThemeData::families()
{
    return { SARibbonThemeFamily::Modern,
             SARibbonThemeFamily::Engineering,
             SARibbonThemeFamily::HighContrast,
             SARibbonThemeFamily::Windows7,
             SARibbonThemeFamily::Office2013,
             SARibbonThemeFamily::Office2016,
             SARibbonThemeFamily::Classic,
             SARibbonThemeFamily::Tonal };
}

/**
 * \if ENGLISH
 * @brief Family of a built-in theme
 * @param theme Theme to resolve
 * @return Family of the theme; user-defined themes report Modern
 * \endif
 *
 * \if CHINESE
 * @brief 内置主题所属的系列
 * @param theme 要解析的主题
 * @return 主题所属系列；用户自定义主题按 Modern 处理
 * \endif
 */
SARibbonThemeFamily SARibbonThemeData::themeFamily(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->family : SARibbonThemeFamily::Modern;
}

/**
 * \if ENGLISH
 * @brief English display name of a family
 * @param family Family to name
 * @return Display name, translated by the caller when a translator is installed
 * \endif
 *
 * \if CHINESE
 * @brief 系列的英文显示名
 * @param family 要命名的系列
 * @return 显示名，安装翻译器后可由调用方翻译
 * \endif
 */
QString SARibbonThemeData::familyDisplayName(SARibbonThemeFamily family)
{
    switch (family) {
    case SARibbonThemeFamily::Modern:
        return QStringLiteral("Modern");
    case SARibbonThemeFamily::Engineering:
        return QStringLiteral("Engineering");
    case SARibbonThemeFamily::HighContrast:
        return QStringLiteral("High Contrast");
    case SARibbonThemeFamily::Windows7:
        return QStringLiteral("Windows 7");
    case SARibbonThemeFamily::Office2013:
        return QStringLiteral("Office 2013");
    case SARibbonThemeFamily::Office2016:
        return QStringLiteral("Office 2016");
    case SARibbonThemeFamily::Classic:
        return QStringLiteral("Classic");
    case SARibbonThemeFamily::Tonal:
        return QStringLiteral("Tonal");
    }
    return QString();
}

/**
 * \if ENGLISH
 * @brief English display name of a built-in theme
 * @param theme Theme to name
 * @return Display name, or an empty string for a user-defined theme
 * \endif
 *
 * \if CHINESE
 * @brief 内置主题的英文显示名
 * @param theme 要命名的主题
 * @return 显示名；用户自定义主题返回空字符串
 * \endif
 */
QString SARibbonThemeData::themeDisplayName(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? QString::fromLatin1(descriptor->displayName) : QString();
}

/**
 * \if ENGLISH
 * @brief Themes of a family in presentation order
 * @param family Family to enumerate
 * @return Themes that belong to the family
 * \endif
 *
 * \if CHINESE
 * @brief 按展示顺序返回某个系列的主题
 * @param family 要枚举的系列
 * @return 属于该系列的主题
 * \endif
 */
QList< SARibbonTheme > SARibbonThemeData::themesOfFamily(SARibbonThemeFamily family)
{
    QList< SARibbonTheme > themes;
    for (const ThemeDescriptor& descriptor : s_themeDescriptors) {
        if (descriptor.family == family) {
            themes.append(descriptor.theme);
        }
    }
    return themes;
}

/**
 * \if ENGLISH
 * @brief Default variant of a family (the first one in presentation order)
 * @param family Family to query
 * @return First theme of the family, or the library default when the family is empty
 * \endif
 *
 * \if CHINESE
 * @brief 系列的默认变体（展示顺序里的第一个）
 * @param family 要查询的系列
 * @return 该系列的第一个主题；系列为空时返回库默认主题
 * \endif
 */
SARibbonTheme SARibbonThemeData::defaultThemeOfFamily(SARibbonThemeFamily family)
{
    const QList< SARibbonTheme > themes = themesOfFamily(family);
    return themes.isEmpty() ? defaultTheme() : themes.first();
}

/**
 * \if ENGLISH
 * @brief Whether a theme is one of the built-in themes
 * @param theme Theme to test
 * @return true for a theme described by the table
 * \endif
 *
 * \if CHINESE
 * @brief 判断主题是否为内置主题
 * @param theme 要测试的主题
 * @return 表中存在的主题返回 true
 * \endif
 */
bool SARibbonThemeData::isBuiltInTheme(SARibbonTheme theme)
{
    return findDescriptor(theme) != nullptr;
}

/**
 * \if ENGLISH
 * @brief Built-in palette resource path of a theme
 * @param theme Theme to query
 * @return Palette JSON resource path, or an empty string for a user-defined theme
 * \endif
 *
 * \if CHINESE
 * @brief 主题的内置调色板资源路径
 * @param theme 要查询的主题
 * @return 调色板 JSON 资源路径；用户自定义主题返回空字符串
 * \endif
 */
QString SARibbonThemeData::themePalettePath(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? QString::fromLatin1(descriptor->palettePath) : QString();
}

/**
 * \if ENGLISH
 * @brief Built-in QSS template resource path of a theme
 * @param theme Theme to query
 * @return Template QSS resource path, or an empty string for a user-defined theme
 * \endif
 *
 * \if CHINESE
 * @brief 主题的内置 QSS 模板资源路径
 * @param theme 要查询的主题
 * @return 模板 QSS 资源路径；用户自定义主题返回空字符串
 * \endif
 */
QString SARibbonThemeData::themeTemplatePath(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? QString::fromLatin1(descriptor->templatePath) : QString();
}

/**
 * \if ENGLISH
 * @brief Selected-tab indicator painted by the tab bar
 * @param theme Theme to query
 * @return Indicator style; None means the theme QSS draws the selected tab
 * \endif
 *
 * \if CHINESE
 * @brief 标签栏绘制的选中标签指示器
 * @param theme 要查询的主题
 * @return 指示器样式；None 表示选中态由主题 QSS 绘制
 * \endif
 */
SARibbonTabIndicator SARibbonThemeData::themeTabIndicator(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->tabIndicator : SARibbonTabIndicator::None;
}

/**
 * \if ENGLISH
 * @brief Whether a built-in theme is a dark theme
 * @param theme Theme to query
 * @return true for a dark theme; user-defined themes report false
 * \endif
 *
 * \if CHINESE
 * @brief 判断内置主题是否为深色主题
 * @param theme 要查询的主题
 * @return 深色主题返回 true；用户自定义主题按浅色处理
 * \endif
 */
bool SARibbonThemeData::isDarkTheme(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->isDark : false;
}

/**
 * \if ENGLISH
 * @brief Whether a built-in theme paints a dark or strongly colored title row
 * @details A theme can have a light content area but still need light glyphs on the header
 *          (Office 2016 blue/green, Modern Blue, Classic Blue, Tonal Light).
 * @param theme Theme to query
 * @return true when the caption row needs light icons and text
 * \endif
 *
 * \if CHINESE
 * @brief 判断内置主题是否使用深色或深色相的标题栏
 * @details 某些主题内容区是浅色，但标题栏是深蓝/深绿，同样需要浅色图元
 *          （Office 2016 蓝/绿、Modern Blue、Classic Blue、Tonal Light）。
 * @param theme 要查询的主题
 * @return 标题行需要浅色图标与文字时返回 true
 * \endif
 */
bool SARibbonThemeData::isDarkHeaderTheme(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->isDarkHeader : false;
}

/**
 * \if ENGLISH
 * @brief Tab margin per theme (affects SARibbonContextCategory drawing)
 * @param theme Theme to query
 * @return Tab margin; an empty margin for a user-defined theme
 * \endif
 *
 * \if CHINESE
 * @brief 主题对应的标签边距（影响 SARibbonContextCategory 绘制）
 * @param theme 要查询的主题
 * @return 标签边距；用户自定义主题返回空边距
 * \endif
 */
QMargins SARibbonThemeData::themeMargins(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->margins : QMargins();
}

/**
 * \if ENGLISH
 * @brief Context category color list per theme
 * @param theme Theme to query
 * @return Context category colors; empty means "use the bar defaults"
 * \endif
 *
 * \if CHINESE
 * @brief 主题对应的上下文标签颜色列表
 * @param theme 要查询的主题
 * @return 上下文标签颜色；为空表示沿用 ribbonbar 的默认值
 * \endif
 */
QList< QColor > SARibbonThemeData::themeContextColorList(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->contextColors : QList< QColor >();
}

/**
 * \if ENGLISH
 * @brief Context category highlight function per theme
 * @param theme Theme to query
 * @return Highlight function; null for a user-defined theme
 * \endif
 *
 * \if CHINESE
 * @brief 主题对应的上下文标签高亮函数
 * @param theme 要查询的主题
 * @return 高亮函数；用户自定义主题返回空函数
 * \endif
 */
SARibbonThemeContextHighlight SARibbonThemeData::themeContextHighlight(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->contextHighlight : SARibbonThemeContextHighlight();
}

/**
 * \if ENGLISH
 * @brief Tab bar baseline color per theme (only the Office 2013 family has a visible baseline)
 * @param theme Theme to query
 * @return Baseline color; an invalid color means "no baseline"
 * \endif
 *
 * \if CHINESE
 * @brief 主题对应的标签栏基线色（仅 Office 2013 系列可见）
 * @param theme 要查询的主题
 * @return 基线色；无效颜色表示不绘制基线
 * \endif
 */
QColor SARibbonThemeData::themeBaselineColor(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->baseline : QColor();
}

}  // namespace SA
