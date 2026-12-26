#ifndef SARIBBONQMLKEYTIPCONTROLLER_P_H
#define SARIBBONQMLKEYTIPCONTROLLER_P_H
#include <SARibbonCore/SARibbonKeyTip.h>
#include <SARibbonCore/SARibbonKeyTipSession.h>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVector>

class QAction;
class QEvent;
class QKeyEvent;
class QQuickItem;
class QQuickWindow;
class SARibbonQmlKeyTipNativeFilter;

namespace SARibbonQml
{

class RibbonBar;
class RibbonCategory;

/**
 * \if ENGLISH
 * @brief Private application-event controller for QML Key Tips
 * @details Collects visible QML targets from one RibbonBar, drives the shared
 * core session, creates the window-level rendering leaf and owns the async
 * tab-scope handoff. It never installs a second window-level key filter.
 * \endif
 *
 * \if CHINESE
 * @brief QML Key Tips 的私有应用事件控制器
 * @details 从单个 RibbonBar 采集可见 QML 目标、驱动 core 共用状态机、创建窗口级渲染叶子，
 * 并负责页签作用域的异步切换交接；绝不再安装第二个窗口级按键过滤器。
 * \endif
 */
class RibbonKeyTipController : public QObject
{
public:
    explicit RibbonKeyTipController(RibbonBar* bar);
    ~RibbonKeyTipController() override;

    bool isActive() const;
    void detach();
    void dismiss();
    void onEnabledChanged();
    void syncAttachment();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Target
    {
        enum class Kind
        {
            ApplicationButton,
            ToolButton,
            Tab
        };
        Kind kind { Kind::ToolButton };
        QPointer< QQuickItem > item;
        QPointer< QAction > action;
        QPointer< RibbonCategory > category;
        bool actionBound { false };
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

    bool handleKeyPress(QObject* watched, QKeyEvent* event);
    bool handleKeyRelease(QObject* watched, QKeyEvent* event);
    bool handleShortcutOverride(QObject* watched, QKeyEvent* event);
    bool handleInputOutput(const SARibbon::Core::SARibbonKeyTipSession::InputOutput& output);
    bool activateTarget(const QString& id);
    bool openScopeTarget(const QString& id);
    void onLayoutChanged();
    void finishPendingScope(quint64 generation, bool finalAttempt);
    void cancelPendingScope();

    Collected collectRoot(bool reportWarnings) const;
    Collected collectCommandScope(RibbonCategory* category, bool reportWarnings) const;

    void syncApplicationFilter(bool install);
    bool isAttached() const;
    bool canEnterBase() const;
    bool belongsToTargetWindow(QObject* watched) const;
    bool hasBlockingPopup() const;
    void hideToolTips();
    bool isPureAltModifiers(Qt::KeyboardModifiers modifiers) const;
    char tipCharForEvent(QKeyEvent* event) const;
    static bool isModifierKey(int key);
    void feedbackBeep();

    void ensureOverlay();
    void hideOverlay();
    void updateOverlay();
    void setActiveFlag(bool active);
    void enterRoot(const Collected& root);
    void exitToOff();
    void collapseOwnedMinimumPreview();
    void releaseWindowClaim();
    void connectWindowSignals();

    QPointer< RibbonBar > mBar;
    QPointer< QQuickWindow > mWindow;
    QPointer< QQuickWindow > mClaimedWindow;
    QPointer< QQuickItem > mOverlay;
    SARibbonQmlKeyTipNativeFilter* mNativeFilter { nullptr };
    QPointer< RibbonCategory > mPendingScopeCategory;
    QHash< QString, Target > mTargets;
    QSet< QString > mRuntimeDisabled;
    SARibbon::Core::SARibbonKeyTipSession mSession;
    State mState { State::Off };
    bool mAppFilterInstalled { false };
    bool mActiveFlag { false };
    bool mConflictWarned { false };
    bool mWaitingForScope { false };
    bool mOwnsMinimumPreview { false };  ///< Controller expanded the minimum-mode preview for a tab scope
    bool mScopeLayoutSeen { false };
    bool mScopeFinalQueued { false };
    quint64 mScopeGeneration { 0 };
    int mSuppressedKey { 0 };
    int mBeepCount { 0 };
};

}

#endif  // SARIBBONQMLKEYTIPCONTROLLER_P_H
