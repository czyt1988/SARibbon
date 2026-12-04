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
    const char* palettePath;
    const char* templatePath;
    bool isDark;
    bool isDarkHeader;
    QMargins margins;
    QList< QColor > contextColors;
    SARibbonFpContextCategoryHighlight contextHighlight;
    QColor baseline;
};

// Order is informational only; lookups scan the table.
static const ThemeDescriptor s_themeDescriptors[] = {
    { SARibbonTheme::RibbonThemeWindows7,
      ":/SARibbonTheme/resource/palettes/win7-default.json",
      ":/SARibbonTheme/resource/templates/win7.qss",
      false,
      false,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2013,
      ":/SARibbonTheme/resource/palettes/office2013-default.json",
      ":/SARibbonTheme/resource/templates/office2013.qss",
      false,
      false,
      QMargins(5, 0, 0, 0),
      {},
      s_csVibrantHighlight,
      QColor(186, 201, 219) },
    { SARibbonTheme::RibbonThemeOffice2016Blue,
      ":/SARibbonTheme/resource/palettes/office2016-blue.json",
      ":/SARibbonTheme/resource/templates/office2016.qss",
      false,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(18, 64, 120) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2016Green,
      ":/SARibbonTheme/resource/palettes/office2016-green.json",
      ":/SARibbonTheme/resource/templates/office2016.qss",
      false,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(24, 96, 48) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2016Dark,
      ":/SARibbonTheme/resource/palettes/office2016-dark.json",
      ":/SARibbonTheme/resource/templates/office2016.qss",
      true,
      true,
      QMargins(5, 0, 0, 0),
      { QColor(60, 60, 60) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Blue,
      ":/SARibbonTheme/resource/palettes/office2021-blue.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      false,
      false,
      QMargins(4, 0, 4, 0),
      { QColor(209, 207, 209) },
      [](const QColor&) -> QColor { return QColor(39, 96, 167); },
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Green,
      ":/SARibbonTheme/resource/palettes/office2021-green.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      false,
      false,
      QMargins(4, 0, 4, 0),
      { QColor(180, 200, 180) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeOffice2021Dark,
      ":/SARibbonTheme/resource/palettes/office2021-dark.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      true,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(80, 80, 80) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeDark,
      ":/SARibbonTheme/resource/palettes/dark-default.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      true,
      true,
      QMargins(4, 0, 4, 0),
      {},
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeDark2,
      ":/SARibbonTheme/resource/palettes/dark2-default.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      true,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(42, 141, 181) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeModernLight,
      ":/SARibbonTheme/resource/palettes/modern-light.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      false,
      false,
      QMargins(4, 0, 4, 0),
      { QColor(215, 231, 247) },
      [](const QColor&) -> QColor { return QColor(15, 108, 189); },
      QColor() },
    { SARibbonTheme::RibbonThemeModernDark,
      ":/SARibbonTheme/resource/palettes/modern-dark.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      true,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(47, 74, 95) },
      [](const QColor&) -> QColor { return QColor(76, 194, 255); },
      QColor() },
    { SARibbonTheme::RibbonThemeModernBlue,
      ":/SARibbonTheme/resource/palettes/modern-blue.json",
      ":/SARibbonTheme/resource/templates/modern.qss",
      false,
      true,
      QMargins(4, 0, 4, 0),
      { QColor(215, 231, 247) },
      [](const QColor&) -> QColor { return QColor(15, 108, 189); },
      QColor() },
    { SARibbonTheme::RibbonThemeCadDark,
      ":/SARibbonTheme/resource/palettes/cad-dark.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      true,
      true,
      QMargins(2, 0, 2, 0),
      { QColor(63, 91, 112) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeCadLight,
      ":/SARibbonTheme/resource/palettes/cad-light.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      false,
      false,
      QMargins(2, 0, 2, 0),
      { QColor(201, 216, 228) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeEngineeringLight,
      ":/SARibbonTheme/resource/palettes/engineering-light.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      false,
      false,
      QMargins(0, 0, 0, 0),
      { QColor(220, 230, 240) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeHmiAmber,
      ":/SARibbonTheme/resource/palettes/hmi-amber.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      true,
      true,
      QMargins(2, 0, 2, 0),
      { QColor(90, 62, 20) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeBlueprint,
      ":/SARibbonTheme/resource/palettes/blueprint.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      true,
      true,
      QMargins(2, 0, 2, 0),
      { QColor(30, 74, 94) },
      s_csVibrantHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeHighContrast,
      ":/SARibbonTheme/resource/palettes/high-contrast.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      true,
      true,
      QMargins(0, 0, 0, 0),
      { QColor(255, 212, 0) },
      s_csDarkerHighlight,
      QColor() },
    { SARibbonTheme::RibbonThemeDraftingPaper,
      ":/SARibbonTheme/resource/palettes/drafting-paper.json",
      ":/SARibbonTheme/resource/templates/industrial.qss",
      false,
      false,
      QMargins(1, 0, 1, 0),
      { QColor(227, 213, 192) },
      s_csDarkerHighlight,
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
 * @details Single source of truth for the theme -> QSS template mapping. The modern
 *          theme family (Office 2021 / Dark / Dark2 / Modern) shares one token-driven
 *          modern.qss so structural polish lands once; the industrial family shares
 *          industrial.qss (square tabs, filled selected tab, denser chrome);
 *          Office 2016, Office 2013 and Windows 7 keep their period-specific templates.
 * \endif
 *
 * \if CHINESE
 * @brief 解析主题对应的 QSS 模板资源路径
 * @details 主题 -> QSS 模板映射的唯一来源。现代主题族（Office 2021 / Dark / Dark2 /
 *          Modern）共用一份 token 驱动的 modern.qss；工业主题族共用 industrial.qss
 *          （直角、选中页签填充、更紧凑的 chrome）；Office 2016、Office 2013 与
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
