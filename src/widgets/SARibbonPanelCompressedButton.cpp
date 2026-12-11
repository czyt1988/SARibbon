#include "SARibbonPanelCompressedButton.h"
#include "SARibbonPanel.h"
#include <QPainter>
#include <QPolygonF>
#include <QStyleOption>

SARibbonPanelCompressedButton::SARibbonPanelCompressedButton(QWidget* parent)
    : SARibbonToolButton(parent)
{
    setButtonType(LargeButton);
    setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    setEnableWordWrap(true);
    setFocusPolicy(Qt::NoFocus);
    setObjectName(QStringLiteral("SARibbonPanelCompressedButton"));
    // 按钮没有菜单，但点击会弹出面板：让基类布局为下拉箭头预留空间，箭头由 paintIndicator() 自绘
    setShowDropdownIndicator(true);
}

SARibbonPanelCompressedButton::~SARibbonPanelCompressedButton()
{
    if (mPanel) {
        QObject::disconnect(mPanel.data(), nullptr, this, nullptr);
    }
}

/**
 * \if ENGLISH
 * @brief Bind the button to a panel
 * @details The button reads the panel icon, name and icon sizes from the bound panel, and follows
 *          later changes through the panel's panelIconChanged/panelNameChanged signals.
 * \endif
 *
 * \if CHINESE
 * @brief 绑定按钮所表示的面板
 * @details 按钮从绑定的面板读取图标、名称和图标尺寸，并通过面板的 panelIconChanged/panelNameChanged
 *          信号跟随后续变化。
 * \endif
 */
void SARibbonPanelCompressedButton::setPanel(SARibbonPanel* panel)
{
    if (mPanel.data() == panel) {
        updateFromPanel();
        return;
    }
    if (mPanel) {
        QObject::disconnect(mPanel.data(), nullptr, this, nullptr);
    }
    mPanel = panel;
    // Force a full refresh against the new panel
    mIconCacheKey      = -1;
    mLastName.clear();
    mLastLargeIconSize = QSize();
    mLastSmallIconSize = QSize();
    mMetricsApplied    = false;
    if (panel) {
        QObject::connect(panel, &SARibbonPanel::panelIconChanged, this, [ this ](const QIcon&) { updateFromPanel(); });
        QObject::connect(panel, &SARibbonPanel::panelNameChanged, this, [ this ](const QString&) {
            updateFromPanel();
        });
        setLargeButtonMinimumWidthRatio(panel->largeButtonMinimumWidthRatio());
        setButtonMaximumAspectRatio(panel->buttonMaximumAspectRatio());
        mMetricsApplied = true;
    }
    updateFromPanel();
    invalidateSizeHint();
    updateGeometry();
}

SARibbonPanel* SARibbonPanelCompressedButton::panel() const
{
    return mPanel.data();
}

void SARibbonPanelCompressedButton::updateFromPanel()
{
    SARibbonPanel* panel = mPanel.data();
    if (nullptr == panel) {
        if (!mLastName.isEmpty()) {
            mLastName.clear();
            setText(QString());
        }
        if (0 != mIconCacheKey) {
            mIconCacheKey = 0;
            setIcon(QIcon());
        }
        return;
    }
    const QIcon icon = panel->effectivePanelIcon();
    if (icon.cacheKey() != mIconCacheKey) {
        mIconCacheKey = icon.cacheKey();
        setIcon(icon);
    }
    const QString name = panel->panelName();
    if (name != mLastName) {
        mLastName = name;
        setText(name);
        setAccessibleName(name);
    }
    const QSize largeIconSize = panel->largeIconSize();
    if (largeIconSize != mLastLargeIconSize) {
        mLastLargeIconSize = largeIconSize;
        setLargeIconSize(largeIconSize);
    }
    const QSize smallIconSize = panel->smallIconSize();
    if (smallIconSize != mLastSmallIconSize) {
        mLastSmallIconSize = smallIconSize;
        setSmallIconSize(smallIconSize);
    }
    if (!mMetricsApplied) {
        setLargeButtonMinimumWidthRatio(panel->largeButtonMinimumWidthRatio());
        setButtonMaximumAspectRatio(panel->buttonMaximumAspectRatio());
        setEnableWordWrap(true);
        mMetricsApplied = true;
    }
}

QSize SARibbonPanelCompressedButton::sizeHint() const
{
    QSize s = SARibbonToolButton::sizeHint();
    if (mPanel) {
        // Keep the compressed button at least as wide as the panel icon plus margins, so a small
        // min-width-ratio cannot clip the icon. The extra pixels leave room for the popup arrow.
        const int iconWidth = mPanel->largeIconSize().width();
        s.setWidth(qMax(s.width(), iconWidth + 10));
    }
    return s;
}

QSize SARibbonPanelCompressedButton::minimumSizeHint() const
{
    return sizeHint();
}

/**
 * \if ENGLISH
 * @brief Paint the popup arrow inside the rect reserved by the base layout
 * @details The arrow is drawn centred in the reserved rect, so its width is already excluded from the
 *          text rect by SARibbonToolButton (wrapped captions keep the arrow to the right of the text,
 *          single line captions keep it in the free second line below the text).
 * \endif
 *
 * \if CHINESE
 * @brief 在基类布局预留出来的矩形内绘制弹出箭头
 * @details 箭头居中绘制在预留矩形内，其宽度已经被 SARibbonToolButton 从文字矩形中扣除
 *          （换行标题的箭头在文字右侧，单行标题的箭头在文字下方空出来的第二行）。
 * \endif
 *
 * @param p The painter to use / 用于绘制的painter
 * @param opt The style option for the tool button / 工具按钮的样式选项
 * @param indicatorDrawRect The rect reserved for the arrow / 为箭头预留的矩形
 */
void SARibbonPanelCompressedButton::paintIndicator(QPainter& p,
                                                   const QStyleOptionToolButton& opt,
                                                   const QRect& indicatorDrawRect)
{
    Q_UNUSED(opt)
    if (!indicatorDrawRect.isValid()) {
        return;
    }
    const int arrowWidth  = qMin(7, indicatorDrawRect.width());
    const int arrowHeight = qMin(4, indicatorDrawRect.height());
    if ((arrowWidth < 3) || (arrowHeight < 2)) {
        return;
    }
    const qreal left = indicatorDrawRect.left() + (indicatorDrawRect.width() - arrowWidth) / 2.0;
    const qreal top  = indicatorDrawRect.top() + (indicatorDrawRect.height() - arrowHeight) / 2.0;
    QPolygonF arrow;
    arrow << QPointF(left, top) << QPointF(left + arrowWidth, top) << QPointF(left + arrowWidth / 2.0, top + arrowHeight);
    QColor color = palette().color(foregroundRole());
    if (!isEnabled()) {
        color = palette().color(QPalette::Disabled, foregroundRole());
    }
    color.setAlphaF(0.75);
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPolygon(arrow);
    p.restore();
}
