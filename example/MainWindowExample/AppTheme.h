#ifndef APPTHEME_H
#define APPTHEME_H

#include <QColor>
#include <QFont>
#include <QString>

#include "SARibbonGlobal.h"

class QWidget;

/**
 * \if ENGLISH
 * @brief Design tokens and chrome stylesheet for the example, derived from the active ribbon theme
 * @details A ribbon theme only styles ribbon widgets. The demo chrome around the ribbon (start
 *          page, workspace tabs, status bar, dock inspector, backstage) is hand painted or QSS
 *          styled, so it needs its own token table. Rather than hardcoding a second palette, the
 *          tokens are derived from the active theme: SARibbonThemePalette supplies the brand accent
 *          and surface/text key colours, the application palette supplies the rest. That keeps the
 *          example correct for all 30 built-in themes instead of only for a light/dark pair.
 *
 *          sync() must be called whenever the ribbon theme changes (MainWindow does it from
 *          ribbonThemeChanged) and before the first window is built.
 * @note Custom painted widgets must repaint on QEvent::PaletteChange and QEvent::StyleChange;
 *       applyToApplication() pushes those events to every existing widget.
 * @see AppIcons
 * \endif
 *
 * \if CHINESE
 * @brief 示例程序的设计令牌与非 ribbon 界面样式表，由当前 ribbon 主题推导
 * @details ribbon 主题只负责 ribbon 控件。示例围绕 ribbon 的外壳（起始页、工作区页签、状态栏、
 *          布局检查器、backstage）是自绘或 QSS 定制的，因此需要一套自己的令牌表。这里不硬编码
 *          第二份调色板，而是从当前主题推导：SARibbonThemePalette 提供品牌强调色与表面/文字的关键色，
 *          其余取自应用调色板。这样示例在全部 30 个内置主题下都正确，而不是只支持一浅一深。
 *
 *          主题切换时必须调用 sync()（MainWindow 在 ribbonThemeChanged 里完成），并在创建第一个
 *          窗口之前调用一次。
 * @note 自绘控件必须在 QEvent::PaletteChange 与 QEvent::StyleChange 时重绘；
 *       applyToApplication() 会把这两个事件推送给所有已存在的控件。
 * @see AppIcons
 * \endif
 */
namespace AppTheme
{
/// Resolved colour tokens of the active theme
struct Colors
{
    QColor window;        ///< Page background
    QColor surface;       ///< Cards, raised rows
    QColor surfaceAlt;    ///< Inset / zebra surface
    QColor border;        ///< Hairline border
    QColor divider;       ///< Inner rule
    QColor text;          ///< Primary text
    QColor textMuted;     ///< Secondary text
    QColor textDisabled;  ///< Disabled text
    QColor accent;        ///< Brand accent
    QColor accentInk;     ///< Ink on accent fill
    QColor accentSoft;    ///< Accent at low alpha (pills, badges)
    QColor hover;         ///< Hover background
    QColor pressed;       ///< Pressed background
    QColor success;       ///< Ok status
    QColor warning;       ///< Warning status
    QColor danger;        ///< Destructive status
};

// Recompute the tokens from the given ribbon theme
void sync(SARibbonTheme theme);

// Ribbon theme the tokens were derived from
SARibbonTheme ribbonTheme();

// True when the active theme is dark
bool isDark();

// Read the current token table
const Colors& colors();

// Display name of the current mode, e.g. "Light" / "Dark"
QString modeName();

// QSS layer owned by the example (start page, workspace, dock, backstage)
QString styleSheet();

// Library layer plus the example layer, ready for QApplication::setStyleSheet()
QString applicationStyleSheet();

// Push palette, stylesheet and a repolish/repaint to every existing widget
void applyToApplication();

// Fonts derived from QApplication::font()
QFont displayFont();
QFont titleFont();
QFont sectionFont();
QFont captionFont();
QFont monoFont();

// Scale a logical pixel value by the primary screen device pixel ratio
int dp(int value);

// Blend two colours by amount (0..1 towards `to`)
QColor blend(const QColor& from, const QColor& to, qreal amount);

// Same colour with an alpha multiplier (0..1)
QColor withAlpha(const QColor& color, qreal alpha);
}  // namespace AppTheme

#endif  // APPTHEME_H
