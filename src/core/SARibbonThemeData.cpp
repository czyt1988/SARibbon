#include "SARibbonThemeData.h"
#include <SARibbonCore/SARibbonCoreUtil.h>
#include <QMargins>
#include <QString>

namespace SARibbon
{
namespace Core
{

// ===================================================
// Theme descriptor table
// ===================================================
//
// Every built-in theme is one row: palette, QSS template, dark flags, tab
// margin, context colors, context highlight and baseline. Before this table the
// same data lived in five maps plus two switches, so adding a theme meant
// touching seven places and a forgotten row failed silently. Keep new themes to
// one row here; the palette JSON and the QSS template are the only other files
// a built-in theme needs.
namespace
{

// Highlight function: produce a darker variant of the context category color
static const SARibbonFpContextCategoryHighlight s_csDarkerHighlight = [](const QColor& c) -> QColor {
    return c.darker();
};

// Highlight function: produce a more vibrant variant of the context category color
static const SARibbonFpContextCategoryHighlight s_csVibrantHighlight = [](const QColor& c) -> QColor {
    return SA::makeColorVibrant(c);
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
    SARibbonFpContextCategoryHighlight contextHighlight;
    QColor baseline;
};

// Presentation order: family order, then the variants of each family. The theme
// values are allocated in blocks of ten per family (see SARibbonEnums.h); this
// table is the single source of family membership, display name and structure.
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
      // Metro's tab row has a hairline above the category surface. The selected
      // tab paints its white bottom border over the line, so the active tab
      // stays visually joined to the content while the other tabs sit on the
      // rule (Office 2013 look).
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
 * @details Modern Light preserves the historical default appearance (neutral
 *          light header with a blue accent) after the Office 2021 naming was
 *          retired in 3.0.
 * \endif
 *
 * \if CHINESE
 * @brief 库的默认主题
 * @details 3.0 移除 Office 2021 命名后，Modern Light 保持历史默认外观
 *          （中性浅灰标题栏 + 蓝色强调）。
 * \endif
 */
SARibbonTheme SARibbonThemeData::defaultTheme()
{
    return SARibbonTheme::RibbonThemeModernLight;
}

/**
 * \if ENGLISH
 * @brief All built-in families in presentation order
 * @details This is the order a theme chooser should use: the recommended Modern
 *          family first, then Engineering, accessibility, the three legacy
 *          lineages, and finally the 3.0 structural additions (Classic, Tonal).
 * \endif
 *
 * \if CHINESE
 * @brief 按展示顺序返回全部内置系列
 * @details 主题选择器应使用该顺序：推荐的 Modern 首先，随后是 Engineering、
 *          无障碍高对比、三个经典时代系列，最后是 3.0 新增的结构系列
 *          （Classic、Tonal）。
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
 * @brief Resolve the family of a built-in theme
 * @details User-defined themes report Modern because they keep the palette the
 *          caller loaded and have no structural family of their own.
 * \endif
 *
 * \if CHINESE
 * @brief 解析内置主题所属系列
 * @details 用户自定义主题返回 Modern：它保留调用方装入的调色板，本身没有
 *          结构系列。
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
 * @details A stable fallback for examples and diagnostics; applications that need
 *          localization should translate the enum themselves.
 * \endif
 *
 * \if CHINESE
 * @brief 系列的英文显示名
 * @details 供示例与诊断使用的稳定回退值；需要本地化的应用应自行翻译枚举。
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
 * @details Mirrors the descriptor table; user-defined themes return
 *          "User Defined".
 * \endif
 *
 * \if CHINESE
 * @brief 内置主题的英文显示名
 * @details 与描述表一致；用户自定义主题返回 "User Defined"。
 * \endif
 */
QString SARibbonThemeData::themeDisplayName(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? QString::fromLatin1(descriptor->displayName) : QStringLiteral("User Defined");
}

/**
 * \if ENGLISH
 * @brief Themes of a family in presentation order
 * \endif
 *
 * \if CHINESE
 * @brief 按展示顺序返回某系列的主题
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
 * @brief Default variant of a family
 * @details The first theme of the family in presentation order, or Modern Light
 *          for an unknown family.
 * \endif
 *
 * \if CHINESE
 * @brief 系列默认变体
 * @details 取该系列在展示顺序中的第一个主题；未知系列返回 Modern Light。
 * \endif
 */
SARibbonTheme SARibbonThemeData::defaultThemeOfFamily(SARibbonThemeFamily family)
{
    const QList< SARibbonTheme > themes = themesOfFamily(family);
    return themes.isEmpty() ? defaultTheme() : themes.first();
}

/**
 * \if ENGLISH
 * @brief Whether the theme is one of the built-in themes
 * \endif
 *
 * \if CHINESE
 * @brief 判断主题是否为内置主题
 * \endif
 */
bool SARibbonThemeData::isBuiltInTheme(SARibbonTheme theme)
{
    return findDescriptor(theme) != nullptr;
}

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
 *          and then re-listed as a switch here; the descriptor table now owns
 *          the mapping and both front ends call this one function, so the
 *          resource prefix ":/SARibbonTheme/resource" is guaranteed identical
 *          everywhere. RibbonThemeUserDefine deliberately returns an empty
 *          string: a user-defined theme has no built-in palette, and the caller
 *          must keep whatever palette the user loaded instead of silently
 *          falling back to the previous theme's colors.
 * \endif
 *
 * \if CHINESE
 * @brief 解析主题对应的内置调色板资源路径
 * @details 主题 -> 调色板 JSON 映射的唯一来源。原先该 switch 在四个编译单元里
 *          逐字重复，后又在 SARibbonThemeData 里重列一遍；现在映射由描述表持有，
 *          两个前端都调用本函数，资源前缀 ":/SARibbonTheme/resource" 因此处处一致。
 *          RibbonThemeUserDefine 刻意返回空串：自定义主题没有内置调色板，调用方
 *          必须保留用户已加载的调色板，而不是静默沿用上一个主题的色值。
 * \endif
 */
QString SARibbonThemeData::themePalettePath(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? QString::fromLatin1(descriptor->palettePath) : QString();
}

/**
 * \if ENGLISH
 * @brief Resolve the QSS template resource path of a theme
 * @details Single source of truth for the theme -> QSS template mapping. The
 *          Modern family shares modern.qss (flat chrome, accent underline); the
 *          Engineering family and the High Contrast family share engineering.qss
 *          (square tabs, filled selected tab, denser chrome, no divider above the
 *          content); the Classic and Tonal families own classic.qss and tonal.qss.
 *          Office 2016, Office 2013 and Windows 7 keep their period-specific
 *          templates.
 * \endif
 *
 * \if CHINESE
 * @brief 解析主题对应的 QSS 模板资源路径
 * @details 主题 -> QSS 模板映射的唯一来源。Modern 系列共用 modern.qss（扁平 chrome、
 *          accent 下划线）；Engineering 系列与 High Contrast 系列共用 engineering.qss
 *          （直角、选中页签填充、更紧凑的 chrome、内容区上方无分割线）；Classic 与
 *          Tonal 系列分别使用 classic.qss 与 tonal.qss；Office 2016、Office 2013 与
 *          Windows 7 保留各自的时代风格模板。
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
 * @details Structural identity, not a palette color: Modern paints an underline,
 *          Tonal a pill, Engineering fills the selected tab from QSS, and the
 *          legacy families leave the indicator to their own template.
 * \endif
 *
 * \if CHINESE
 * @brief 标签栏绘制的选中标签指示器
 * @details 这是结构身份而非调色板颜色：Modern 绘制下划线，Tonal 绘制胶囊，
 *          Engineering 由 QSS 填充选中页签，经典主题族则交给各自模板。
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
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->isDark : false;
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
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->isDarkHeader : false;
}

QMargins SARibbonThemeData::themeMargins(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->margins : QMargins();
}

QList< QColor > SARibbonThemeData::themeContextColorList(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->contextColors : QList< QColor >();
}

SARibbonFpContextCategoryHighlight SARibbonThemeData::themeContextHighlight(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->contextHighlight : SARibbonFpContextCategoryHighlight();
}

QColor SARibbonThemeData::themeBaselineColor(SARibbonTheme theme)
{
    const ThemeDescriptor* descriptor = findDescriptor(theme);
    return descriptor ? descriptor->baseline : QColor();
}

}
}
