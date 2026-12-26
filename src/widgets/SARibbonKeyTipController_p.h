#ifndef SARIBBONKEYTIPCONTROLLER_P_H
#define SARIBBONKEYTIPCONTROLLER_P_H
#include <SARibbonCore/SARibbonKeyTip.h>
#include <SARibbonCore/SARibbonKeyTipSession.h>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QVector>

class QAction;
class QEvent;
class QKeyEvent;
class QWidget;
class QWindow;
class SARibbonBar;
class SARibbonCategory;
class SARibbonKeyTipOverlay;
class SARibbonStackedWidget;
class SARibbonWidgetsKeyTipNativeFilter;

/**
 * \if ENGLISH
 * @brief Private application-event controller for widgets Key Tips
 * @details Collects visible targets from the real widgets of one SARibbonBar,
 * drives the shared core session and owns the window-level painting overlay.
 * \endif
 *
 * \if CHINESE
 * @brief Widgets Key Tips 的私有应用事件控制器
 * @details 从单个 SARibbonBar 的真实控件采集可见目标，驱动 core 共用状态机，
 * 并持有窗口级绘制覆盖层。
 * \endif
 */
class SARibbonKeyTipController : public QObject
{
public:
    explicit SARibbonKeyTipController(SARibbonBar* bar);
    ~SARibbonKeyTipController() override;

    bool isActive() const;
    // Release filters and state without touching the still-destroying bar
    void detach();
    // Cancel Pending/Active/Alt-cancel state and hide the overlay
    void dismiss();
    // Called when keyTipsEnabled turns off
    void onEnabledChanged();
    // Called before the bar switches between minimum and normal mode
    void onRibbonModeChanged(bool minimum);
    // Called when the bar shows the minimum-mode popup outside a Key Tips preview
    void onExternalPreviewShown();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Target
    {
        enum class Kind
        {
            ApplicationButton,
            Tab,
            ToolButton
        };
        Kind kind { Kind::ToolButton };
        QPointer< QWidget > widget;
        QPointer< QAction > action;
        QPointer< SARibbonCategory > category;
    };

    struct Collected
    {
        QVector< SARibbon::Core::SARibbonKeyTipItem > items;
        QHash< QString, Target > targets;
    };

    enum class State
    {
        Off,
        Pending,
        Active,
        AltCancelLatch
    };

    bool handleBarEvent(QObject* watched, QEvent* event);
    bool handleAppEvent(QObject* watched, QEvent* event);
    bool handleKeyPress(QObject* watched, QKeyEvent* event);
    bool handleKeyRelease(QObject* watched, QKeyEvent* event);
    bool handleShortcutOverride(QObject* watched, QKeyEvent* event);
    bool handleInputOutput(const SARibbon::Core::SARibbonKeyTipSession::InputOutput& output);
    bool activateTarget(const QString& id, int keyCode);
    bool openScopeTarget(const QString& id);
    void collapsePreview();

    Collected collectRoot(bool reportWarnings) const;
    Collected collectCommandScope(SARibbonCategory* category, bool reportWarnings) const;

    void syncAttachment();
    void releaseWindowClaim();
    void syncApplicationFilter(bool install);
    QWidget* topWidget() const;
    QWindow* targetWindow() const;
    SARibbonStackedWidget* previewWidget() const;
    QWidget* overlayRoot() const;
    QWindow* previewWindow() const;
    bool isPreviewShown() const;
    bool isRibbonPopupVisible() const;
    QWindow* ribbonPopupWindow() const;
    bool isOwnWindow(QWindow* window) const;
    bool canEnterBase() const;
    bool belongsToTargetWindow(QObject* watched) const;
    void closeExternalRibbonPopupForRoot();
    bool isPureAltModifiers(Qt::KeyboardModifiers modifiers) const;
    char tipCharForEvent(QKeyEvent* event) const;
    static bool isModifierKey(int key);

    QRect rectInTop(QWidget* widget) const;
    QRect rectInRoot(QWidget* widget, QWidget* root) const;
    void ensureOverlay(QWidget* top);
    void hideOverlay();
    void updateOverlay();
    void setActiveFlag(bool active);
    void enterRoot(const Collected& root);
    void exitToOff();

    QPointer< SARibbonBar > mBar;
    QPointer< QWidget > mTopWidget;
    QPointer< QWindow > mTargetWindow;
    QPointer< SARibbonKeyTipOverlay > mOverlay;
    QPointer< QWidget > mFocusBeforePreview;
    QHash< QString, Target > mTargets;
    QSet< QString > mRuntimeDisabled;
    QPointer< QWindow > mClaimedWindow;
    SARibbonWidgetsKeyTipNativeFilter* mNativeFilter { nullptr };
    SARibbon::Core::SARibbonKeyTipSession mSession;
    State mState { State::Off };
    bool mAppFilterInstalled { false };
    bool mBarFilterInstalled { false };
    bool mActiveFlag { false };
    bool mConflictWarned { false };
    bool mPreviewActive { false };
    bool mPreviewAnimationDisabled { false };
    bool mSuppressFocusDismiss { false };
    bool mIgnoreNextMainActivate { false };
    bool mRestoreFocusOnCollapse { true };
    int mSuppressedKey { 0 };
};

#endif  // SARIBBONKEYTIPCONTROLLER_P_H
