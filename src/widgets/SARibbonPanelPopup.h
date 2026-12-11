#ifndef SARIBBONPANELPOPUP_H
#define SARIBBONPANELPOPUP_H
#include "SARibbonGlobal.h"
#include <QFrame>
#include <QPointer>

class QVBoxLayout;
class SARibbonPanel;

/**
 * \if ENGLISH
 * @brief Popup window that hosts a compressed SARibbonPanel
 * @details The popup temporarily re-parents the original panel into itself, so the panel is shown exactly
 *          as if it were displayed in the ribbon (same buttons, galleries and custom widgets). It is
 *          placed below the compressed panel button and closed by clicking outside, pressing Escape or
 *          triggering any action of the panel. When it closes the panel moves back to its category and
 *          is hidden again.
 * \endif
 *
 * \if CHINESE
 * @brief 承载被压缩 SARibbonPanel 的弹出窗口
 * @details 弹出窗口会把原面板临时重新挂到自己下面，因此面板里的按钮、Gallery 和自定义控件都与在
 *          ribbon 中直接显示时完全一致。窗口显示在被压缩面板按钮的下方，点击外部、按 Esc 或触发面板
 *          内任意 action 都会关闭；关闭后面板会重新挂回 category 并恢复隐藏。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonPanelPopup : public QFrame
{
    Q_OBJECT
public:
    // Constructor for SARibbonPanelPopup
    explicit SARibbonPanelPopup(QWidget* parent = nullptr);
    // Destructor for SARibbonPanelPopup
    ~SARibbonPanelPopup() Q_DECL_OVERRIDE;

    // Show the panel below the given anchor rectangle (in global coordinates)
    void showForPanel(SARibbonPanel* panel, const QRect& anchorGlobalRect, int contentHeight);
    // Close the popup and give the panel back to its original parent
    void closePanel();
    // Get the panel hosted by the popup, nullptr when closed
    SARibbonPanel* hostedPanel() const;
    // Check whether the popup is currently showing the given panel
    bool isShowing(const SARibbonPanel* panel) const;

protected:
    // Paint event
    void paintEvent(QPaintEvent* e) Q_DECL_OVERRIDE;
    // Hide event, gives the panel back to its category
    void hideEvent(QHideEvent* e) Q_DECL_OVERRIDE;
    // Key press event, Escape closes the popup
    void keyPressEvent(QKeyEvent* e) Q_DECL_OVERRIDE;

Q_SIGNALS:
    /**
     * \if ENGLISH
     * @brief Emitted after the popup released its panel and closed
     * \endif
     *
     * \if CHINESE
     * @brief 弹出窗口关闭并归还原面板后发出
     * \endif
     */
    void panelClosed();

private:
    // Move the panel back to its original parent
    void releasePanel();

private:
    QVBoxLayout* mContentLayout { nullptr };      ///< Layout hosting the panel
    QPointer< SARibbonPanel > mPanel;             ///< Panel currently hosted
    QPointer< QWidget > mOriginalParent;          ///< Parent the panel is given back to
    QMetaObject::Connection mActionConnection;    ///< Connection closing the popup on action trigger
};

#endif  // SARIBBONPANELPOPUP_H
