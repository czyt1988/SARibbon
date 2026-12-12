#include "AppTheme.h"

#include "SARibbonThemeData.h"
#include "SARibbonThemeManager.h"
#include "SARibbonThemePalette.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHash>
#include <QPalette>
#include <QScreen>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QWidget>
#include <QWidgetList>
#include <QtGlobal>

/**
 * \if ENGLISH
 * @brief Implementation of the example chrome token table and stylesheet
 * @details Token resolution has two sources. SARibbonThemePalette (loaded from
 *          SARibbonThemeData::themePalettePath()) supplies the tokens the ribbon theme itself uses:
 *          brand, content background, text, hairlines. Everything the ribbon does not define
 *          (muted text, hover fills, accent ink, status colours) is derived from those, and the
 *          application palette fills whatever a custom palette JSON left out. The result is one
 *          token table that stays correct for all 30 built-in themes instead of a second palette
 *          that would only be right for a light/dark pair.
 *
 *          The status colours (success/warning/danger) have no counterpart in the ribbon palettes,
 *          so they are the two fixed values of the design spec, one per appearance. Nothing else in
 *          this file uses a literal colour.
 * @note sync() also records the palette JSON path, so applyToApplication() can skip the palette
 *       install for user-defined themes whose palette does not exist as a resource.
 * \endif
 *
 * \if CHINESE
 * @brief 示例外壳令牌表与样式表的实现
 * @details 令牌有两个来源。SARibbonThemePalette（由 SARibbonThemeData::themePalettePath() 加载）
 *          提供 ribbon 主题自用的令牌：品牌色、内容背景、文字、发丝线。ribbon 没有定义的令牌
 *          （次要文字、悬停填充、强调色上的墨色、状态色）由这些派生，自定义调色板 JSON 漏掉的令牌
 *          则由应用调色板兜底。最终得到一张对全部 30 个内置主题都正确的令牌表，而不是一套只对
 *          一浅一深成立的第二份调色板。
 *
 *          状态色（success/warning/danger）在 ribbon 调色板里没有对应令牌，因此采用设计规范里
 *          两种外观各一组固定值。本文件其余位置不使用字面颜色。
 * @note sync() 还会记录调色板 JSON 路径，applyToApplication() 因此可以跳过用户自定义主题的
 *       调色板安装（那类主题没有对应的资源文件）。
 * \endif
 */
namespace
{

/**
 * \if ENGLISH
 * @brief Cached state of the last sync() call
 * @details The chrome asks for tokens from paint code, so the table has to be reachable without a
 *          parameter. A function-local static keeps the object alive for the whole application and
 *          avoids static initialization order problems.
 * \endif
 *
 * \if CHINESE
 * @brief 最近一次 sync() 的缓存状态
 * @details 自绘代码需要随时取令牌，因此令牌表必须能不带参数访问。使用函数内静态变量让对象存活到
 *          应用结束，同时避免静态初始化顺序问题。
 * \endif
 */
struct ThemeState
{
    bool synced { false };                                          ///< Whether sync() has run
    SARibbonTheme theme { SARibbonTheme::RibbonThemeModernLight };   ///< Source ribbon theme
    AppTheme::Colors colors;                                         ///< Resolved token table
    QString palettePath;                                             ///< Palette JSON of the theme
    bool paletteLoaded { false };                                    ///< Whether that JSON loaded
    bool dark { false };                                             ///< Dark appearance of the theme
};

// The process wide theme state
ThemeState& state()
{
    static ThemeState instance;
    return instance;
}

// Relative luminance of a colour, 0 = black, 1 = white
qreal relativeLuminance(const QColor& color)
{
    return (0.299 * color.redF()) + (0.587 * color.greenF()) + (0.114 * color.blueF());
}

// Neutral ink that stays readable on top of the given fill
QColor contrastInk(const QColor& fill)
{
    // Only used when a palette JSON defines no brand-text token. The two ends are neutral, not a
    // theme colour, so using them cannot break a dark theme the way a hardcoded white would.
    return relativeLuminance(fill) > 0.6 ? QColor(0x10, 0x16, 0x1f) : QColor(0xff, 0xff, 0xff);
}

// The colour when valid, otherwise the fallback
QColor validOr(const QColor& color, const QColor& fallback)
{
    return color.isValid() ? color : fallback;
}

// First valid colour of a token list, resolved against a loaded palette
QColor firstToken(const SA::SARibbonThemePalette& palette, bool loaded, const QStringList& tokens)
{
    if (!loaded) {
        return QColor();
    }
    for (const QString& token : tokens) {
        const QColor color = palette.color(token);
        if (color.isValid()) {
            return color;
        }
    }
    return QColor();
}

// CSS representation of a colour: #rrggbb when opaque, rgba() when translucent
QString qssColor(const QColor& color)
{
    if (!color.isValid()) {
        return QStringLiteral("transparent");
    }
    if (color.alpha() == 255) {
        return color.name(QColor::HexRgb);
    }
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(color.alpha());
}

// Point size of the base application font, 9pt when it is pixel sized or unset
qreal basePointSize()
{
    const QFont appFont = QGuiApplication::font();
    if (appFont.pointSizeF() > 0.0) {
        return appFont.pointSizeF();
    }
    if (appFont.pixelSize() > 0) {
        // 96 dpi reference conversion; the family still comes from the application font.
        return appFont.pixelSize() * 72.0 / 96.0;
    }
    return 9.0;
}

// CSS pt value of a point size, without a trailing ".0"
QString ptToken(qreal pointSize)
{
    const qreal clamped = qMax(6.0, pointSize);
    QString text        = QString::number(clamped, 'f', 1);
    if (text.endsWith(QLatin1String(".0"))) {
        text.chop(2);
    }
    return text;
}

// Resolve {{token}} placeholders of the stylesheet template
QString resolveSheet(QString sheet, const QHash< QString, QString >& tokens)
{
    for (auto it = tokens.constBegin(); it != tokens.constEnd(); ++it) {
        sheet.replace(QLatin1String("{{") + it.key() + QLatin1String("}}"), it.value());
    }
    return sheet;
}

// Stylesheet template of the example chrome, written against design tokens
QString sheetTemplate()
{
    return QStringLiteral(R"(
/* == Example chrome ======================================================
   Owned by the demo, not by the library: the start page, the workspace
   chrome, the dock inspector and the backstage. Colours come from AppTheme
   tokens, so this sheet follows every built-in ribbon theme. Sizes keep the
   16 / 12 / 8 spacing rhythm of the design spec.
   ======================================================================== */

/* -- Start page ---------------------------------------------------------- */
#homePage {
    background-color: {{window}};
}

#homeScroll,
#homeScroll > QWidget,
#homeScroll > QWidget > QWidget,
#homeContent,
#homeColumn {
    background-color: transparent;
    border: none;
}

#homeHeroCard {
    background-color: {{heroSurface}};
    border: 1px solid {{heroBorder}};
    border-radius: 8px;
}

#homeHeroTitle {
    color: {{text}};
}

#homeHeroSubtitle {
    color: {{textMuted}};
    font-size: {{bodyPt}}pt;
}

#homeHeroDocument {
    color: {{textDisabled}};
    font-size: {{captionPt}}pt;
}

#homeVersionPill {
    color: {{accent}};
    background-color: {{accentSoft}};
    border: 1px solid {{accentSoftEdge}};
    border-radius: 4px;
    padding: 1px 7px;
    font-size: {{captionPt}}pt;
}

#homeSectionLabel {
    color: {{textMuted}};
}

#homePrimaryButton {
    background-color: {{accent}};
    color: {{accentInk}};
    border: 1px solid {{accent}};
    border-radius: 6px;
    padding: 7px 18px;
    font-size: {{bodyPt}}pt;
}

#homePrimaryButton:hover {
    background-color: {{accentHover}};
    border-color: {{accentHover}};
}

#homePrimaryButton:pressed {
    background-color: {{accentPressed}};
    border-color: {{accentPressed}};
}

#homePrimaryButton:disabled {
    background-color: {{surfaceAlt}};
    color: {{textDisabled}};
    border-color: {{border}};
}

#homeSecondaryButton {
    background-color: {{controlBg}};
    color: {{text}};
    border: 1px solid {{border}};
    border-radius: 6px;
    padding: 7px 18px;
    font-size: {{bodyPt}}pt;
}

#homeSecondaryButton:hover {
    background-color: {{hover}};
    border-color: {{accent}};
}

#homeSecondaryButton:pressed {
    background-color: {{pressed}};
    border-color: {{accent}};
}

#homeConsoleCard {
    background-color: {{surface}};
    border: 1px solid {{border}};
    border-radius: 8px;
}

#homeConsoleTitle {
    color: {{textMuted}};
}

#homeConsoleHint {
    color: {{textMuted}};
}

#homeConsoleEmpty {
    color: {{textMuted}};
    font-size: {{captionPt}}pt;
}

#homeConsoleDivider {
    background-color: {{divider}};
    border: none;
    max-height: 1px;
}

#homeFooterHint {
    color: {{textMuted}};
    font-size: {{captionPt}}pt;
}

#homeConsoleHost {
    background-color: {{surfaceAlt}};
    border: 1px solid {{divider}};
    border-radius: 6px;
}

#homeConsoleHost QPlainTextEdit,
#homeConsoleHost QTextEdit,
#homeConsoleHost QTextBrowser,
#homeConsoleHost QListWidget {
    background-color: transparent;
    color: {{text}};
    border: none;
    /* Bottom padding keeps the last, partially visible log line off the inset border: a clipped
       line that touches the frame reads as a rendering bug, one that floats 8px above it reads as
       a scroll view. */
    padding: 6px 8px 8px 8px;
    font-size: {{captionPt}}pt;
    selection-background-color: {{selection}};
    selection-color: {{text}};
}

/* -- Backstage (ApplicationWidget) --------------------------------------- */
#ApplicationWidget {
    background-color: {{window}};
}

#navPanel {
    background-color: {{surfaceAlt}};
    border-right: 1px solid {{divider}};
}

#navTitle {
    color: {{accent}};
    font-size: {{titlePt}}pt;
    font-weight: 600;
    padding: 18px 12px 10px 20px;
}

#navList {
    background-color: transparent;
    border: none;
    outline: none;
    font-size: {{bodyPt}}pt;
}

#navList::item {
    color: {{text}};
    padding: 9px 20px 9px 8px;
    border: none;
    border-radius: 4px;
}

#navList::item:selected {
    background-color: {{accentSoft}};
    color: {{accent}};
}

#navList::item:hover:!selected {
    background-color: {{hover}};
}

#contentTitle {
    color: {{text}};
    font-size: {{displayPt}}pt;
    font-weight: 600;
}

#contentSubTitle {
    color: {{textMuted}};
    font-size: {{captionPt}}pt;
}

#closeButton {
    border: none;
    background-color: transparent;
    padding: 6px;
    border-radius: 4px;
}

#closeButton:hover {
    background-color: {{hover}};
}

#closeButton:pressed {
    background-color: {{pressed}};
}

#headerLine,
#homeLine1 {
    background-color: {{divider}};
    border: none;
}

#footerLabel {
    color: {{textMuted}};
    font-size: {{captionPt}}pt;
}

#documentPathLabel {
    color: {{textMuted}};
    font-size: {{bodyPt}}pt;
}

#newHint,
#aboutText {
    color: {{textMuted}};
    font-size: {{bodyPt}}pt;
}

#versionLabel {
    color: {{accent}};
    font-size: {{captionPt}}pt;
}

#recentTitle {
    color: {{text}};
    font-size: {{bodyPt}}pt;
    font-weight: 600;
}

#recentList {
    background-color: transparent;
    border: 1px solid {{divider}};
    border-radius: 6px;
}

#recentList::item {
    color: {{text}};
    padding: 6px 8px;
    border-radius: 4px;
}

#recentList::item:selected {
    background-color: {{accentSoft}};
    color: {{text}};
}

#recentList::item:hover {
    background-color: {{hover}};
}

/* Backstage command rows and template tiles. They carry the appRole dynamic property set by
   ApplicationWidget; the class selector form is kept for .ui forms that use a class property. */
QLabel[appRole="sectionTitle"],
QLabel.sectionTitle {
    color: {{textMuted}};
    font-size: {{sectionPt}}pt;
    font-weight: 600;
}

QPushButton[appRole="fileAction"],
QPushButton.fileAction {
    text-align: left;
    border: 1px solid {{border}};
    border-radius: 6px;
    background-color: {{controlBg}};
    color: {{text}};
    padding: 8px 12px;
    font-size: {{bodyPt}}pt;
}

QPushButton[appRole="fileAction"]:hover,
QPushButton.fileAction:hover {
    background-color: {{hover}};
    border-color: {{accent}};
}

QPushButton[appRole="fileAction"]:pressed,
QPushButton.fileAction:pressed {
    background-color: {{pressed}};
    border-color: {{accent}};
}

QToolButton[appRole="templateTile"],
QToolButton.templateTile {
    text-align: center;
    border: 1px solid {{border}};
    border-radius: 8px;
    background-color: {{controlBg}};
    color: {{text}};
    padding: 10px;
    font-size: {{captionPt}}pt;
}

QToolButton[appRole="templateTile"]:hover,
QToolButton.templateTile:hover {
    background-color: {{hover}};
    border-color: {{accent}};
}

QToolButton[appRole="templateTile"]:pressed,
QToolButton.templateTile:pressed {
    background-color: {{pressed}};
    border-color: {{accent}};
}

/* -- MainWindow chrome contract -----------------------------------------
   The workspace, dock inspector and status bar opt in with a dynamic
   property, so their object names stay a private detail of MainWindow. */

QLabel[appRole="title"] {
    color: {{text}};
    font-size: {{titlePt}}pt;
    font-weight: 600;
}

QLabel[appRole="caption"] {
    color: {{textMuted}};
    font-size: {{captionPt}}pt;
}

QLabel[appRole="value"] {
    color: {{text}};
    font-size: {{bodyPt}}pt;
}

QWidget[appRole="card"] {
    background-color: {{surface}};
    border: 1px solid {{border}};
    border-radius: 8px;
}

QWidget[appRole="inset"] {
    background-color: {{surfaceAlt}};
    border: 1px solid {{divider}};
    border-radius: 6px;
}

QWidget[appRole="hairline"] {
    background-color: {{divider}};
    border: none;
    max-height: 1px;
}

/* -- Workspace boundary ---------------------------------------------------
   The line under the ribbon must run the full width of the window. Qt draws
   a partial one (the tab bar's "base" line) that stops at the last tab, and
   the inspector dock sits on that same row, so the boundary looked
   interrupted. MainWindow turns the base line off and every surface on that
   row draws its own top line here: dock title, tab bar and each tab. */
QDockWidget::title {
    border-top: 1px solid {{divider}};
}

QTabWidget#workspaceTabs > QTabBar {
    border-top: 1px solid {{divider}};
}

QTabWidget#workspaceTabs > QTabBar::tab {
    border-top: 1px solid {{divider}};
}

QStatusBar {
    background-color: {{window}};
    border-top: 1px solid {{divider}};
}

QStatusBar::item {
    border: none;
}

QStatusBar QLabel {
    color: {{textMuted}};
    font-size: {{captionPt}}pt;
}
)");
}

// Token map handed to resolveSheet()
QHash< QString, QString > sheetTokens(const AppTheme::Colors& colors)
{
    QHash< QString, QString > tokens;
    const bool dark = state().dark;

    tokens.insert(QStringLiteral("window"), qssColor(colors.window));
    tokens.insert(QStringLiteral("surface"), qssColor(colors.surface));
    tokens.insert(QStringLiteral("surfaceAlt"), qssColor(colors.surfaceAlt));
    tokens.insert(QStringLiteral("border"), qssColor(colors.border));
    tokens.insert(QStringLiteral("divider"), qssColor(colors.divider));
    tokens.insert(QStringLiteral("text"), qssColor(colors.text));
    tokens.insert(QStringLiteral("textMuted"), qssColor(colors.textMuted));
    tokens.insert(QStringLiteral("textDisabled"), qssColor(colors.textDisabled));
    tokens.insert(QStringLiteral("accent"), qssColor(colors.accent));
    tokens.insert(QStringLiteral("accentInk"), qssColor(colors.accentInk));
    tokens.insert(QStringLiteral("accentSoft"), qssColor(colors.accentSoft));
    tokens.insert(QStringLiteral("accentSoftEdge"), qssColor(AppTheme::blend(colors.accent, colors.surface, 0.55)));
    tokens.insert(QStringLiteral("accentHover"), qssColor(AppTheme::blend(colors.accent, colors.text, dark ? 0.18 : 0.12)));
    tokens.insert(QStringLiteral("accentPressed"),
                  qssColor(AppTheme::blend(colors.accent, colors.text, dark ? 0.30 : 0.24)));
    tokens.insert(QStringLiteral("controlBg"),
                  qssColor(dark ? AppTheme::blend(colors.surface, colors.text, 0.08) : colors.surfaceAlt));
    tokens.insert(QStringLiteral("hover"), qssColor(colors.hover));
    tokens.insert(QStringLiteral("pressed"), qssColor(colors.pressed));
    tokens.insert(QStringLiteral("selection"), qssColor(AppTheme::blend(colors.surface, colors.accent, dark ? 0.35 : 0.22)));
    tokens.insert(QStringLiteral("heroSurface"), qssColor(AppTheme::blend(colors.surface, colors.accent, dark ? 0.07 : 0.04)));
    tokens.insert(QStringLiteral("heroBorder"), qssColor(AppTheme::blend(colors.border, colors.accent, 0.30)));
    tokens.insert(QStringLiteral("success"), qssColor(colors.success));
    tokens.insert(QStringLiteral("warning"), qssColor(colors.warning));
    tokens.insert(QStringLiteral("danger"), qssColor(colors.danger));

    const qreal base = basePointSize();
    tokens.insert(QStringLiteral("bodyPt"), ptToken(base));
    tokens.insert(QStringLiteral("captionPt"), ptToken(base - 1.0));
    tokens.insert(QStringLiteral("sectionPt"), ptToken(base - 1.0));
    tokens.insert(QStringLiteral("titlePt"), ptToken(base + 4.0));
    tokens.insert(QStringLiteral("displayPt"), ptToken(base + 7.0));
    return tokens;
}

// Derive the token table from a palette JSON (when available) and the application palette
void buildColors(const SA::SARibbonThemePalette& palette, bool paletteLoaded, bool dark)
{
    AppTheme::Colors colors;
    const QPalette appPalette = QGuiApplication::palette();

    const QColor contentBg = validOr(firstToken(palette, paletteLoaded, { QStringLiteral("content-bg") }),
                                     appPalette.color(QPalette::Window));
    const QColor textColor = validOr(firstToken(palette, paletteLoaded, { QStringLiteral("text-color") }),
                                     appPalette.color(QPalette::WindowText));
    const QColor brand = validOr(firstToken(palette, paletteLoaded, { QStringLiteral("brand") }),
                                 appPalette.color(QPalette::Highlight));

    QColor border = firstToken(palette,
                               paletteLoaded,
                               { QStringLiteral("bar-border"),
                                 QStringLiteral("border-color"),
                                 QStringLiteral("panel-border"),
                                 QStringLiteral("menu-border") });
    if (!border.isValid()) {
        border = validOr(appPalette.color(QPalette::Mid), AppTheme::blend(contentBg, textColor, 0.12));
    }

    // Surfaces: the ribbon content colour is the card surface; the page behind the cards moves one
    // step away from it, so a card always reads as a raised surface on both appearances.
    colors.window     = dark ? contentBg.darker(120) : contentBg;
    colors.surface    = contentBg;
    colors.surfaceAlt = dark ? contentBg.darker(106) : contentBg.darker(103);

    colors.border  = border;
    colors.divider = AppTheme::blend(border, colors.surface, dark ? 0.45 : 0.35);

    colors.text = textColor;

    QColor muted = firstToken(palette, paletteLoaded, { QStringLiteral("subtitle"), QStringLiteral("ribbon-text") });
    if (!muted.isValid()) {
        muted = AppTheme::blend(textColor, contentBg, 0.42);
    }
    colors.textMuted    = muted;
    colors.textDisabled = validOr(firstToken(palette, paletteLoaded, { QStringLiteral("text-disabled") }),
                                  AppTheme::blend(muted, colors.surface, 0.45));

    colors.accent = brand;
    colors.accentInk =
        validOr(firstToken(palette, paletteLoaded, { QStringLiteral("brand-text") }), contrastInk(brand));
    colors.accentSoft = AppTheme::withAlpha(brand, dark ? 0.18 : 0.10);

    colors.hover   = AppTheme::blend(colors.surface, colors.text, dark ? 0.10 : 0.05);
    colors.pressed = AppTheme::blend(colors.surface, colors.text, dark ? 0.16 : 0.09);

    // Status colours are semantic, not theme derived; these are the two fixed values of the design
    // spec table because no built-in ribbon palette defines them.
    colors.success = dark ? QColor(0x4a, 0xde, 0x80) : QColor(0x15, 0x80, 0x3d);
    colors.warning = dark ? QColor(0xfb, 0xbf, 0x24) : QColor(0xb4, 0x53, 0x09);
    colors.danger  = dark ? QColor(0xf8, 0x71, 0x71) : QColor(0xb9, 0x1c, 0x1c);

    state().colors = colors;
    state().dark   = dark;
}

// Font derived from the application font by a point size delta and a weight
QFont derivedFont(qreal deltaPt, QFont::Weight weight)
{
    QFont font = QGuiApplication::font();
    if (font.pointSizeF() > 0.0) {
        font.setPointSizeF(qMax(6.0, font.pointSizeF() + deltaPt));
    } else if (font.pixelSize() > 0) {
        font.setPixelSize(qMax(8, font.pixelSize() + qRound(deltaPt * 96.0 / 72.0)));
    }
    font.setWeight(weight);
    return font;
}

}  // namespace

/**
 * \if ENGLISH
 * @brief Recompute the design tokens from a ribbon theme
 * @details Loads the theme's palette JSON, derives the full token table and records the appearance.
 *          Call it whenever the ribbon theme changes and once before the first window is built; the
 *          rest of the chrome reads the result through colors().
 * @param theme Ribbon theme that is about to become active
 * \endif
 *
 * \if CHINESE
 * @brief 由 ribbon 主题重新计算设计令牌
 * @details 加载主题的调色板 JSON，推导完整令牌表并记录外观。ribbon 主题变化时调用，并在创建第一个
 *          窗口之前调用一次；外壳的其余部分通过 colors() 读取结果。
 * @param theme 即将生效的 ribbon 主题
 * \endif
 */
void AppTheme::sync(SARibbonTheme theme)
{
    ThemeState& current = state();
    current.theme       = theme;
    current.palettePath = SA::SARibbonThemeData::themePalettePath(theme);

    SA::SARibbonThemePalette palette;
    current.paletteLoaded = false;
    if (!current.palettePath.isEmpty()) {
        current.paletteLoaded = palette.loadFromFile(current.palettePath);
    }

    bool dark = false;
    if (SA::SARibbonThemeData::isBuiltInTheme(theme)) {
        dark = SA::SARibbonThemeData::isDarkTheme(theme);
    } else if (current.paletteLoaded) {
        // User-defined theme with a palette: trust the palette's own isDark flag.
        dark = palette.isDark();
    } else {
        // Nothing to derive from: fall back to the application palette so a hand-built dark palette
        // still gets dark chrome.
        dark = QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
    }

    buildColors(palette, current.paletteLoaded, dark);
    current.synced = true;
}

/**
 * \if ENGLISH
 * @brief Ribbon theme the tokens were derived from
 * @return The theme passed to the last sync() call
 * \endif
 *
 * \if CHINESE
 * @brief 令牌来源的 ribbon 主题
 * @return 最近一次 sync() 传入的主题
 * \endif
 */
SARibbonTheme AppTheme::ribbonTheme()
{
    return state().theme;
}

/**
 * \if ENGLISH
 * @brief Whether the active theme is dark
 * @details Built-in themes answer through SA::SARibbonThemeData::isDarkTheme(); a user-defined theme
 *          without a palette falls back to the application window colour.
 * @return True for a dark appearance
 * \endif
 *
 * \if CHINESE
 * @brief 当前主题是否为深色
 * @details 内置主题通过 SA::SARibbonThemeData::isDarkTheme() 判断；没有调色板的用户自定义主题
 *          回退到应用窗口色判断。
 * @return 深色外观时返回 true
 * \endif
 */
bool AppTheme::isDark()
{
    if (!state().synced) {
        // Keep the answer meaningful before the first sync() (e.g. static initialisation in a widget).
        ThemeState& current = state();
        current.theme       = SA::SARibbonThemeData::defaultTheme();
        current.palettePath = SA::SARibbonThemeData::themePalettePath(current.theme);
        SA::SARibbonThemePalette palette;
        current.paletteLoaded = !current.palettePath.isEmpty() && palette.loadFromFile(current.palettePath);
        const bool dark = SA::SARibbonThemeData::isBuiltInTheme(current.theme)
                              ? SA::SARibbonThemeData::isDarkTheme(current.theme)
                              : QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
        buildColors(palette, current.paletteLoaded, dark);
        current.synced = true;
    }
    return state().dark;
}

/**
 * \if ENGLISH
 * @brief Read the current token table
 * @details The reference stays valid for the lifetime of the application; sync() overwrites its
 *          contents in place, so paint code may hold on to it but must not cache the colour values.
 * @return The resolved tokens of the active theme
 * \endif
 *
 * \if CHINESE
 * @brief 读取当前令牌表
 * @details 引用在应用生命周期内始终有效；sync() 原地覆盖其内容，因此自绘代码可以持有引用，但不要缓存
 *          其中的颜色值。
 * @return 当前主题的已解析令牌
 * \endif
 */
const AppTheme::Colors& AppTheme::colors()
{
    if (!state().synced) {
        isDark();
    }
    return state().colors;
}

/**
 * \if ENGLISH
 * @brief Display name of the current appearance
 * @return "Light" or "Dark", translated
 * \endif
 *
 * \if CHINESE
 * @brief 当前外观的显示名
 * @return 已翻译的“Light”或“Dark”
 * \endif
 */
QString AppTheme::modeName()
{
    return isDark() ? QCoreApplication::translate("AppTheme", "Dark")
                    : QCoreApplication::translate("AppTheme", "Light");
}

/**
 * \if ENGLISH
 * @brief QSS layer owned by the example
 * @details Covers the widgets the example owns rather than the library: the start page, the
 *          backstage skeleton from ApplicationWidget.ui (object names are preserved, the sheet is
 *          no longer inline in the form), the workspace chrome and a small contract of `appRole`
 *          dynamic properties the MainWindow uses for its own panels. Every colour is a token, so
 *          the whole shell follows all 30 built-in themes.
 * @return Stylesheet text for QApplication::setStyleSheet() when merged with the library layer
 * \endif
 *
 * \if CHINESE
 * @brief 归示例所有的 QSS 层
 * @details 覆盖示例自己创建的控件而不是库控件：起始页、ApplicationWidget.ui 的后台骨架
 *          （对象名保持不变，样式表不再内嵌在表单里）、工作区外壳，以及一组 `appRole` 动态属性契约，
 *          供 MainWindow 给自己的面板使用。所有颜色都来自令牌，因此整个外壳跟随全部 30 个内置主题。
 * @return 与库层合并后交给 QApplication::setStyleSheet() 的样式表文本
 * \endif
 */
QString AppTheme::styleSheet()
{
    if (!state().synced) {
        isDark();
    }
    return resolveSheet(sheetTemplate(), sheetTokens(state().colors));
}

/**
 * \if ENGLISH
 * @brief Library QSS layer plus the example layer
 * @details SA::themeApplicationStyleSheet() styles the widgets outside the ribbon (docks, tabs,
 *          menus, inputs, MDI) and returns an empty string for user-defined themes; the example
 *          layer is appended so its selectors win over the library defaults where they overlap.
 * @return The merged application stylesheet
 * \endif
 *
 * \if CHINESE
 * @brief 库 QSS 层加示例层
 * @details SA::themeApplicationStyleSheet() 负责 ribbon 之外的控件（停靠窗口、页签、菜单、输入控件、
 *          MDI），用户自定义主题返回空字符串；示例层追加在其后，重叠处由示例的选择器覆盖库默认值。
 * @return 合并后的应用样式表
 * \endif
 */
QString AppTheme::applicationStyleSheet()
{
    if (!state().synced) {
        isDark();
    }
    QString sheet = SA::themeApplicationStyleSheet(state().theme);
    const QString owned = styleSheet();
    if (!sheet.isEmpty()) {
        sheet.append(QStringLiteral("\n"));
    }
    sheet.append(owned);
    return sheet;
}

/**
 * \if ENGLISH
 * @brief Push palette, stylesheet and a repolish to every existing widget
 * @details The ribbon theme already styles the ribbon; this is the other half. The application
 *          palette is replaced with SA::themePalette() only when the application theme is enabled
 *          (SA::isEnableApplicationTheme()), then the merged stylesheet is installed. Qt repolishes
 *          the widget tree on its own for both operations, but custom painted widgets cache nothing
 *          yet sit below the top level: the loop below explicitly repolishes and repaints every
 *          widget, so a screenshot taken right after a theme switch cannot show stale chrome.
 * @note Call it from MainWindow::applyApplicationTheme() and after every sync().
 * @see sync()
 * \endif
 *
 * \if CHINESE
 * @brief 向所有已存在的控件推送调色板、样式表并重新 polish
 * @details ribbon 主题只给 ribbon 上色，本函数负责另一半。仅当应用主题联动开启
 *          （SA::isEnableApplicationTheme()）时用 SA::themePalette() 替换应用调色板，然后安装合并后的
 *          样式表。两次操作 Qt 都会自行重新 polish 控件树，但自绘控件虽然不缓存内容却位于顶层之下：
 *          下面的循环显式重新 polish 并重绘每个控件，保证主题切换后立刻截图不会出现旧外观。
 * @note 在 MainWindow::applyApplicationTheme() 中调用，并在每次 sync() 之后调用。
 * @see sync()
 * \endif
 */
void AppTheme::applyToApplication()
{
    QApplication* app = qobject_cast< QApplication* >(QCoreApplication::instance());
    if (!app) {
        return;
    }
    if (!state().synced) {
        sync(ribbonTheme());
    }
    if (SA::isEnableApplicationTheme() && state().paletteLoaded) {
        app->setPalette(SA::themePalette(state().theme));
    }
    app->setStyleSheet(applicationStyleSheet());

    const QWidgetList topLevels = app->topLevelWidgets();
    for (QWidget* widget : topLevels) {
        if (!widget) {
            continue;
        }
        if (QStyle* widgetStyle = widget->style()) {
            widgetStyle->unpolish(widget);
            widgetStyle->polish(widget);
        }
        widget->update();
    }
    // Custom painted descendants (start page cards, badges, readouts) repaint from the tokens, so
    // they need an explicit update even though Qt already re-polished them.
    const QWidgetList allWidgets = app->allWidgets();
    for (QWidget* widget : allWidgets) {
        if (widget) {
            widget->update();
        }
    }
}

/**
 * \if ENGLISH
 * @brief Display font: base + 7pt, weight 600
 * @details Used by the start page hero title and the largest numbers of the chrome. The family is
 *          never set here: it always comes from QApplication::font().
 * @return The display font
 * \endif
 *
 * \if CHINESE
 * @brief 展示字体：基准 + 7pt，字重 600
 * @details 用于起始页 Hero 标题与外壳中最大的数字。这里从不设置字体族：始终继承
 *          QApplication::font()。
 * @return 展示字体
 * \endif
 */
QFont AppTheme::displayFont()
{
    return derivedFont(7.0, QFont::DemiBold);
}

/**
 * \if ENGLISH
 * @brief Title font: base + 4pt, weight 600
 * @return The title font
 * \endif
 *
 * \if CHINESE
 * @brief 标题字体：基准 + 4pt，字重 600
 * @return 标题字体
 * \endif
 */
QFont AppTheme::titleFont()
{
    return derivedFont(4.0, QFont::DemiBold);
}

/**
 * \if ENGLISH
 * @brief Section font: base - 1pt, weight 600, letter spread for the uppercase labels
 * @details The design spec asks for uppercase section labels with 0.06em letter spacing; QSS cannot
 *          express letter spacing, so callers use this font and set the text in upper case.
 * @return The section label font
 * \endif
 *
 * \if CHINESE
 * @brief 小节标题字体：基准 - 1pt，字重 600，并加大字距用于大写标签
 * @details 设计规范要求大写小节标签并带 0.06em 字距；QSS 无法表达字距，因此调用方使用本字体并
 *          把文本设为大写。
 * @return 小节标题字体
 * \endif
 */
QFont AppTheme::sectionFont()
{
    QFont font = derivedFont(-1.0, QFont::DemiBold);
    font.setLetterSpacing(QFont::PercentageSpacing, 106.0);
    return font;
}

/**
 * \if ENGLISH
 * @brief Caption font: base - 1pt, normal weight
 * @return The caption font
 * \endif
 *
 * \if CHINESE
 * @brief 说明文字字体：基准 - 1pt，常规字重
 * @return 说明字体
 * \endif
 */
QFont AppTheme::captionFont()
{
    return derivedFont(-1.0, QFont::Normal);
}

/**
 * \if ENGLISH
 * @brief Monospace font for metric readouts
 * @details QFontDatabase::systemFont(FixedFont) keeps the family platform native; the point size is
 *          aligned with the caption font so a readout sits level with its label.
 * @return The fixed pitch font of the platform
 * \endif
 *
 * \if CHINESE
 * @brief 用于指标读数的等宽字体
 * @details QFontDatabase::systemFont(FixedFont) 保留平台原生字体族；字号与说明文字对齐，让读数与
 *          标签在同一基线上。
 * @return 平台固定宽度字体
 * \endif
 */
QFont AppTheme::monoFont()
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (font.pointSizeF() > 0.0) {
        font.setPointSizeF(qMax(6.0, basePointSize() - 1.0));
    }
    return font;
}

/**
 * \if ENGLISH
 * @brief Scale a logical pixel value by the primary screen device pixel ratio
 * @details Only for values that must be expressed in device pixels (render sizes handed to
 *          AppIcons::pixmap(), rasterised decorations). Qt already maps logical widget geometry to
 *          device pixels, so layout measurements must not be scaled twice.
 * @param value Value in logical pixels
 * @return The value multiplied by the primary screen ratio, at least 1
 * \endif
 *
 * \if CHINESE
 * @brief 按主屏设备像素比缩放逻辑像素值
 * @details 仅用于必须以设备像素表达的值（交给 AppIcons::pixmap() 的渲染尺寸、光栅化装饰）。Qt 已经把
 *          控件的逻辑几何映射到设备像素，因此布局尺寸不能重复缩放。
 * @param value 逻辑像素值
 * @return 乘以主屏比例后的值，至少为 1
 * \endif
 */
int AppTheme::dp(int value)
{
    qreal ratio = 1.0;
    if (const QScreen* screen = QGuiApplication::primaryScreen()) {
        const qreal screenRatio = screen->devicePixelRatio();
        if (screenRatio > 0.0) {
            ratio = screenRatio;
        }
    }
    return qMax(1, qRound(value * ratio));
}

/**
 * \if ENGLISH
 * @brief Blend two colours
 * @details Linear interpolation in RGB with the alpha of `from` preserved: result = from * (1 -
 *          amount) + to * amount. Used for every derived token, so a translucent accent stays
 *          translucent when it is blended into a surface.
 * @param from Start colour
 * @param to End colour
 * @param amount 0 = from, 1 = to
 * @return The blended colour
 * \endif
 *
 * \if CHINESE
 * @brief 混合两个颜色
 * @details RGB 线性插值，保留 `from` 的透明度：结果 = from * (1 - amount) + to * amount。
 *          所有派生令牌都走这里，因此半透明强调色混入表面后仍然半透明。
 * @param from 起始颜色
 * @param to 目标颜色
 * @param amount 0 = from，1 = to
 * @return 混合后的颜色
 * \endif
 */
QColor AppTheme::blend(const QColor& from, const QColor& to, qreal amount)
{
    const qreal t = qBound(0.0, amount, 1.0);
    QColor result;
    result.setRed(qRound(from.red() * (1.0 - t) + to.red() * t));
    result.setGreen(qRound(from.green() * (1.0 - t) + to.green() * t));
    result.setBlue(qRound(from.blue() * (1.0 - t) + to.blue() * t));
    result.setAlpha(from.alpha());
    return result;
}

/**
 * \if ENGLISH
 * @brief Multiply the alpha of a colour
 * @details The RGB channels are kept, so an accent token can be reused for a pill or a badge
 *          background without inventing a second colour.
 * @param color Source colour
 * @param alpha Multiplier in 0..1, clamped
 * @return The colour with its alpha multiplied
 * \endif
 *
 * \if CHINESE
 * @brief 乘以颜色的透明度
 * @details 保留 RGB 通道，因此同一个强调色令牌可以直接用于胶囊标签或徽标背景，不必再造一个颜色。
 * @param color 源颜色
 * @param alpha 0..1 的乘数，超界会被截断
 * @return 透明度被乘过的颜色
 * \endif
 */
QColor AppTheme::withAlpha(const QColor& color, qreal alpha)
{
    QColor result = color;
    const qreal factor = qBound(0.0, alpha, 1.0);
    result.setAlphaF(qBound(0.0, color.alphaF() * factor, 1.0));
    return result;
}
