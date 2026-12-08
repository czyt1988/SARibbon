#include "SARibbonTabBar.h"
#include <QStyleOptionTab>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>

/**
 * \if ENGLISH
 * @brief Constructs a SARibbonTabBar instance
 * @param parent Parent widget
 * \endif
 *
 * \if CHINESE
 * @brief 构造一个 SARibbonTabBar 实例
 * @param parent 父窗口部件
 * \endif
 */
SARibbonTabBar::SARibbonTabBar(QWidget* parent) : QTabBar(parent), m_tabMargin(6, 0, 0, 0)
{
	setExpanding(false);
}

/**
 * \if ENGLISH
 * @brief Destructor
 * \endif
 *
 * \if CHINESE
 * @brief 析构函数
 * \endif
 */
SARibbonTabBar::~SARibbonTabBar()
{
}

/**
 * \if ENGLISH
 * @brief Gets the tab margin
 * @return The tab margin
 * \endif
 *
 * \if CHINESE
 * @brief 获取tab边距
 * @return tab边距
 * \endif
 */
const QMargins& SARibbonTabBar::tabMargin() const
{
	return (m_tabMargin);
}

/**
 * \if ENGLISH
 * @brief Sets the tab margin
 * @param tabMargin The tab margin to set
 * \endif
 *
 * \if CHINESE
 * @brief 设置tab边距
 * @param tabMargin 要设置的tab边距
 * \endif
 */
void SARibbonTabBar::setTabMargin(const QMargins& tabMargin)
{
	m_tabMargin = tabMargin;
}

/**
 * \if ENGLISH
 * @brief Gets the selected-tab indicator style
 * @return Indicator style; None means the theme QSS owns the selected tab
 * \endif
 *
 * \if CHINESE
 * @brief 获取选中标签指示器样式
 * @return 指示器样式；None 表示选中态完全交给主题 QSS
 * \endif
 */
SARibbonTabIndicator SARibbonTabBar::tabIndicatorStyle() const
{
    return m_indicator;
}

/**
 * \if ENGLISH
 * @brief Sets the selected-tab indicator style
 * @details Modern themes ask for Underline, Tonal themes for Pill, and the
 *          legacy / Engineering families for None because their QSS fills the
 *          selected tab. The style is structural theme data
 *          (SARibbonThemeData::themeTabIndicator), never a palette color.
 * @param indicator Indicator style
 * \endif
 *
 * \if CHINESE
 * @brief 设置选中标签指示器样式
 * @details Modern 系列使用 Underline，Tonal 系列使用 Pill，经典/Engineering
 *          系列使用 None（由 QSS 填充选中页签）。该样式属于结构主题数据
 *          （SARibbonThemeData::themeTabIndicator），不是调色板颜色。
 * @param indicator 指示器样式
 * \endif
 */
void SARibbonTabBar::setTabIndicatorStyle(SARibbonTabIndicator indicator)
{
    if (m_indicator == indicator) {
        return;
    }
    m_indicator = indicator;
    update();
}

/**
 * \if ENGLISH
 * @brief Gets the selected-tab underline color
 * @return Underline color; an invalid color means "no underline"
 * \endif
 *
 * \if CHINESE
 * @brief 获取选中标签下划线颜色
 * @return 下划线颜色；无效颜色表示不绘制下划线
 * \endif
 */
QColor SARibbonTabBar::tabUnderlineColor() const
{
    return m_tabUnderlineColor;
}

/**
 * \if ENGLISH
 * @brief Sets the selected-tab underline color
 * @details Modern themes paint the accent underline in C++ instead of relying on
 *          QTabBar's stylesheet border, which some Qt styles clip when the tab is
 *          exactly as tall as the tab bar. An invalid color disables the line.
 * @param color Underline color
 * \endif
 *
 * \if CHINESE
 * @brief 设置选中标签下划线颜色
 * @details 现代主题用 C++ 绘制 accent 下划线，而不依赖 QTabBar 的 QSS 边框——
 *          当标签高度刚好等于标签栏高度时，部分 Qt 样式会把下边框裁掉。
 *          无效颜色表示不绘制。
 * @param color 下划线颜色
 * \endif
 */
void SARibbonTabBar::setTabUnderlineColor(const QColor& color)
{
    if (m_tabUnderlineColor == color) {
        return;
    }
    m_tabUnderlineColor = color;
    update();
}

/**
 * \if ENGLISH
 * @brief Paints the tab bar and the selected-tab underline
 * @param event Paint event
 * \endif
 *
 * \if CHINESE
 * @brief 绘制标签栏与选中标签下划线
 * @param event 绘制事件
 * \endif
 */
void SARibbonTabBar::paintEvent(QPaintEvent* event)
{
    QTabBar::paintEvent(event);
    if (m_indicator == SARibbonTabIndicator::None || !m_tabUnderlineColor.isValid() || currentIndex() < 0) {
        return;
    }
    const QRect r = tabRect(currentIndex());
    if (r.isEmpty()) {
        return;
    }
    // Use the widget height, not the cached tab rect bottom: QTabBar may keep a
    // tab-size hint from an earlier layout that is taller than the (fixed-height)
    // ribbon tab bar, and a line at that bottom would be clipped away.
    const int inset = 8;
    int lineH       = qMin(3, height());
    int width       = qMax(0, r.width() - 2 * inset);
    int y           = height() - lineH;
    int radius      = 1.5;
    if (m_indicator == SARibbonTabIndicator::Pill) {
        // Material-style active indicator: a short rounded pill centered under
        // the label, not a full-width rule. Clamp to the tab width so a narrow
        // tab cannot paint outside its own rect.
        lineH = qMin(3, qMax(1, height() / 8));
        width = qMin(qBound(20, int(r.width() * 0.5), 48), qMax(0, r.width() - 6));
        // The tab is only as tall as the tab bar, and the label is vertically
        // centered in it, so the pill has to sit at the very bottom: the old
        // "6px above the bottom" offset pushed it through the label and it read
        // as a strikethrough instead of an indicator. Compute the label's line
        // box from font metrics (that is what QTabBar centers) and skip the
        // pill when the tab is too short to keep a gap.
        const int labelBottom = r.center().y() + fontMetrics().height() / 2;
        y                     = height() - lineH - 1;
        if (y <= labelBottom) {
            return;
        }
        radius = lineH / 2.0;
    }
    if (width <= 0 || lineH <= 0) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath path;
    const QRectF line(r.center().x() - width / 2.0, y, width, lineH);
    path.addRoundedRect(line, radius, radius);
    painter.fillPath(path, m_tabUnderlineColor);
}

/**
 * \if ENGLISH
 * @brief Estimates the size of a tab
 *
 * Unlike the system default tabbar, SARibbonTabBar's tab height is the same as the tabbar height, and does not consider vertical distribution
 * @param index The index of the tab
 * @return The estimated size of the tab
 * \endif
 *
 * \if CHINESE
 * @brief tab的尺寸预估
 *
 * 有别于系统默认的tabbar，SARibbonTabBar的tab高度和tabbar高度一致，且不考虑纵向分布情况
 * @param index tab的索引
 * @return tab的预估尺寸
 * \endif
 */
QSize SARibbonTabBar::tabSizeHint(int index) const
{
    if (index < 0) {
        return QSize();
    }
	QStyleOptionTab opt;
	initStyleOption(&opt, index);
	int hframe            = style()->pixelMetric(QStyle::PM_TabBarTabHSpace, &opt, this);
	const QFontMetrics fm = fontMetrics();

	int widgetWidth = 0;
	int padding     = 0;
	if (!opt.leftButtonSize.isEmpty()) {
		padding += 4;
		widgetWidth += opt.leftButtonSize.width();
	}
	if (!opt.rightButtonSize.isEmpty()) {
		padding += 4;
		widgetWidth += opt.rightButtonSize.width();
	}
	if (!opt.icon.isNull()) {
		padding += 4;
	}
	const int textWidth = fm.size(Qt::TextShowMnemonic, opt.text).width();
    QSize csz           = QSize(textWidth + opt.iconSize.width() + hframe + widgetWidth + padding, height());
    return style()->sizeFromContents(QStyle::CT_TabBarTab, &opt, csz, this);
}
