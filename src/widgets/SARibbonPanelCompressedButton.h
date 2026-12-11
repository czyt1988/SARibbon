#ifndef SARIBBONPANELCOMPRESSEDBUTTON_H
#define SARIBBONPANELCOMPRESSEDBUTTON_H
#include "SARibbonGlobal.h"
#include "SARibbonToolButton.h"
#include <QPointer>

class SARibbonPanel;
class QStyleOptionToolButton;

/**
 * \if ENGLISH
 * @brief Large button that represents a compressed panel in a SARibbonCategory
 * @details When a panel does not fit in the category width and panel compression is enabled, the whole
 *          panel is replaced by one large button showing the panel icon and name. Clicking the button
 *          opens a popup that hosts the original panel. This class only draws the button; the category
 *          layout decides when it is visible and where it is placed.
 * \endif
 *
 * \if CHINESE
 * @brief 表示被压缩面板的大按钮
 * @details 当面板在 category 宽度内显示不下且启用了面板压缩时，整个面板会被一个显示面板图标和名称的
 *          大按钮替代，点击该按钮会弹出一个承载原面板的弹出窗口。本类只负责按钮的绘制，何时显示以及
 *          显示在哪里由 category 的布局决定。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonPanelCompressedButton : public SARibbonToolButton
{
    Q_OBJECT
public:
    // Constructor for SARibbonPanelCompressedButton
    explicit SARibbonPanelCompressedButton(QWidget* parent = nullptr);
    // Destructor for SARibbonPanelCompressedButton
    ~SARibbonPanelCompressedButton() Q_DECL_OVERRIDE;

    // Bind the button to the panel it represents
    void setPanel(SARibbonPanel* panel);
    // Get the panel this button represents
    SARibbonPanel* panel() const;

    // Size hint
    QSize sizeHint() const Q_DECL_OVERRIDE;
    // Minimum size hint
    QSize minimumSizeHint() const Q_DECL_OVERRIDE;

protected:
    // Paint the dropdown arrow inside the rect reserved by the base layout
    void paintIndicator(QPainter& p, const QStyleOptionToolButton& opt, const QRect& indicatorDrawRect)
        Q_DECL_OVERRIDE;

private:
    // Refresh icon, text and metrics from the bound panel
    void updateFromPanel();

private:
    QPointer< SARibbonPanel > mPanel;  ///< Panel represented by this button
    qint64 mIconCacheKey { 0 };        ///< Cache key of the last applied panel icon
    QString mLastName;                 ///< Last applied panel name
    QSize mLastLargeIconSize;          ///< Last applied large icon size
    QSize mLastSmallIconSize;          ///< Last applied small icon size
    bool mMetricsApplied { false };    ///< Whether font related metrics were applied once
};

#endif  // SARIBBONPANELCOMPRESSEDBUTTON_H
