#include "SARibbonPanelCompressedButton.h"
#include "SARibbonPanel.h"
#include "SARibbonUtil.h"
#include <QPainter>
#include <QPolygonF>

SARibbonPanelCompressedButton::SARibbonPanelCompressedButton(QWidget* parent)
    : SARibbonToolButton(parent)
{
    setButtonType(LargeButton);
    setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    setEnableWordWrap(true);
    setFocusPolicy(Qt::NoFocus);
    setObjectName(QStringLiteral("SARibbonPanelCompressedButton"));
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

void SARibbonPanelCompressedButton::paintEvent(QPaintEvent* e)
{
    SARibbonToolButton::paintEvent(e);
    QPainter p(this);
    paintPopupIndicator(p);
}

/**
 * \if ENGLISH
 * @brief Paint a small down arrow in the lower corner to advertise the popup
 * \endif
 *
 * \if CHINESE
 * @brief 在按钮下角绘制一个小下箭头，提示该按钮会弹出面板
 * \endif
 */
void SARibbonPanelCompressedButton::paintPopupIndicator(QPainter& p)
{
    const int w = width();
    const int h = height();
    if ((w < 16) || (h < 16)) {
        return;
    }
    const int arrowWidth  = 7;
    const int arrowHeight = 4;
    const int margin      = 3;
    const qreal left      = SA::saIsRTL() ? margin : (w - margin - arrowWidth);
    const qreal top       = h - margin - arrowHeight;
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
