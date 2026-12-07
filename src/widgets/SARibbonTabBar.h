#ifndef SARIBBONTABBAR_H
#define SARIBBONTABBAR_H
#include "SARibbonGlobal.h"
#include <QTabBar>
#include <QMargins>
#include <QColor>

/**
 * \if ENGLISH
 * @brief Ribbon tab bar widget for SARibbon framework
 * \endif
 *
 * \if CHINESE
 * @brief SARibbon框架的Ribbon标签栏部件
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonTabBar : public QTabBar
{
	Q_OBJECT
public:
	// Constructs a SARibbonTabBar instance
	explicit SARibbonTabBar(QWidget* parent = nullptr);
    // Destructor
    ~SARibbonTabBar();
	// Gets the tab margin
	const QMargins& tabMargin() const;
	// Sets the tab margin
	void setTabMargin(const QMargins& tabMargin);
	// Gets the selected-tab indicator style
	SARibbonTabIndicator tabIndicatorStyle() const;
	// Sets the selected-tab indicator style
	void setTabIndicatorStyle(SARibbonTabIndicator indicator);
	// Gets the selected-tab indicator color; an invalid color disables it
	QColor tabUnderlineColor() const;
	// Sets the selected-tab indicator color; an invalid color disables it
	void setTabUnderlineColor(const QColor& color);

protected:
	// Estimates the size of a tab
	QSize tabSizeHint(int index) const;
	// Paints the tab bar and the selected-tab indicator
	void paintEvent(QPaintEvent* event) override;

private:
	QMargins m_tabMargin;
	SARibbonTabIndicator m_indicator { SARibbonTabIndicator::Underline };
	QColor m_tabUnderlineColor;
};

#endif  // SARIBBONTABBAR_H
