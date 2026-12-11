#include "SARibbonPanelPopup.h"
#include "SARibbonPanel.h"
#include "SARibbonUtil.h"
#include <QAction>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QPainter>
#include <QScreen>
#include <QVBoxLayout>

namespace
{
constexpr int kPopupFrameMargin = 3;  ///< Border plus padding around the hosted panel
constexpr int kPopupAnchorGap   = 2;  ///< Gap between the compressed button and the popup
}

SARibbonPanelPopup::SARibbonPanelPopup(QWidget* parent) : QFrame(parent)
{
    setWindowFlags(Qt::Popup);
    setAttribute(Qt::WA_DeleteOnClose, false);
    setFocusPolicy(Qt::StrongFocus);
    setObjectName(QStringLiteral("SARibbonPanelPopup"));
    mContentLayout = new QVBoxLayout(this);
    mContentLayout->setContentsMargins(kPopupFrameMargin, kPopupFrameMargin, kPopupFrameMargin, kPopupFrameMargin);
    mContentLayout->setSpacing(0);
}

SARibbonPanelPopup::~SARibbonPanelPopup()
{
    releasePanel();
}

/**
 * \if ENGLISH
 * @brief Show the given panel below the anchor rectangle
 * @details The panel is re-parented into the popup, so it keeps all of its widgets and their state.
 *          Its width is the panel's natural (fully expanded) width and its height is the ribbon content
 *          height, which reproduces the appearance of a directly displayed panel.
 * \endif
 *
 * \if CHINESE
 * @brief 在锚点矩形下方显示指定面板
 * @details 面板会被重新挂到弹出窗口内，因而保留全部控件及其状态。宽度取面板自然（完全展开）宽度，
 *          高度取 ribbon 内容高度，从而复现面板直接显示时的外观。
 * \endif
 */
void SARibbonPanelPopup::showForPanel(SARibbonPanel* panel, const QRect& anchorGlobalRect, int contentHeight)
{
    if (nullptr == panel) {
        return;
    }
    // Clicking the same compressed button again toggles the popup
    if (isVisible() && (mPanel.data() == panel)) {
        closePanel();
        return;
    }
    if (isVisible()) {
        hide();
    }
    releasePanel();

    mPanel          = panel;
    mOriginalParent = panel->parentWidget();
    panel->setParent(this);
    mContentLayout->addWidget(panel);
    panel->show();
    mActionConnection = QObject::connect(panel, &SARibbonPanel::actionTriggered, this, [ this ](QAction*) {
        closePanel();
    });

    // Measure the panel at the ribbon content height so its width is the fully expanded width
    const int height = qMax(contentHeight, 1);
    panel->setGeometry(0, 0, 4000, height);
    int width = qMax(panel->sizeHint().width(), 1);

    QRect available;
    if (QScreen* screen = QGuiApplication::screenAt(anchorGlobalRect.center())) {
        available = screen->availableGeometry();
    } else if (QScreen* screen = QGuiApplication::primaryScreen()) {
        available = screen->availableGeometry();
    }
    if (available.isValid()) {
        width  = qMin(width, qMax(available.width() - 2 * kPopupFrameMargin - 8, 120));
        contentHeight = qMin(height, qMax(available.height() - 2 * kPopupFrameMargin - 8, 80));
    } else {
        contentHeight = height;
    }

    const int outerWidth  = width + 2 * kPopupFrameMargin;
    const int outerHeight = contentHeight + 2 * kPopupFrameMargin;
    resize(outerWidth, outerHeight);

    int x = SA::saIsRTL() ? (anchorGlobalRect.right() - outerWidth + 1) : anchorGlobalRect.left();
    int y = anchorGlobalRect.bottom() + kPopupAnchorGap;
    if (available.isValid()) {
        if (x + outerWidth > available.right()) {
            x = available.right() - outerWidth;
        }
        if (x < available.left()) {
            x = available.left();
        }
        if (y + outerHeight > available.bottom()) {
            const int above = anchorGlobalRect.top() - outerHeight - kPopupAnchorGap;
            y = (above >= available.top()) ? above : qMax(available.top(), available.bottom() - outerHeight);
        }
        if (y < available.top()) {
            y = available.top();
        }
    }
    move(x, y);
    show();
    raise();
    setFocus(Qt::PopupFocusReason);
    // The layout places the panel inside the frame once the popup has its final geometry
    panel->setGeometry(QRect(QPoint(kPopupFrameMargin, kPopupFrameMargin), QSize(width, contentHeight)));
}

/**
 * \if ENGLISH
 * @brief Close the popup and restore the panel
 * \endif
 *
 * \if CHINESE
 * @brief 关闭弹出窗口并归还原面板
 * \endif
 */
void SARibbonPanelPopup::closePanel()
{
    if (isVisible()) {
        hide();
    } else {
        releasePanel();
    }
}

SARibbonPanel* SARibbonPanelPopup::hostedPanel() const
{
    return mPanel.data();
}

bool SARibbonPanelPopup::isShowing(const SARibbonPanel* panel) const
{
    return isVisible() && (mPanel.data() == panel);
}

void SARibbonPanelPopup::releasePanel()
{
    QObject::disconnect(mActionConnection);
    mActionConnection = QMetaObject::Connection();
    SARibbonPanel* panel = mPanel.data();
    if (nullptr == panel) {
        return;
    }
    if (mContentLayout) {
        mContentLayout->removeWidget(panel);
    }
    QWidget* parent = mOriginalParent.data();
    if (parent) {
        panel->setParent(parent);
    }
    panel->hide();
    mPanel          = nullptr;
    mOriginalParent = nullptr;
    Q_EMIT panelClosed();
}

void SARibbonPanelPopup::paintEvent(QPaintEvent* e)
{
    // 内置主题的 QSS 为 SARibbonPanelPopup 提供了背景/边框（content-bg / border-color），
    // 此时交给 QFrame 按样式表绘制；未挂主题样式表（独立使用）时退回调色板绘制。
    bool hasThemeStyleSheet = false;
    for (QWidget* p = parentWidget(); p; p = p->parentWidget()) {
        if (!p->styleSheet().isEmpty()) {
            hasThemeStyleSheet = true;
            break;
        }
    }
    if (hasThemeStyleSheet) {
        QFrame::paintEvent(e);
        return;
    }
    QPainter p(this);
    const QRect r = rect();
    p.fillRect(r, palette().color(QPalette::Window));
    p.setPen(palette().color(QPalette::Mid));
    p.drawRect(r.adjusted(0, 0, -1, -1));
}

void SARibbonPanelPopup::hideEvent(QHideEvent* e)
{
    releasePanel();
    QFrame::hideEvent(e);
}

void SARibbonPanelPopup::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Escape) {
        closePanel();
        e->accept();
        return;
    }
    QFrame::keyPressEvent(e);
}
