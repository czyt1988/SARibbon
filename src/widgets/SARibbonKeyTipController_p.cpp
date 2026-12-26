#include "SARibbonKeyTipController_p.h"
#include "SARibbonKeyTipOverlay_p.h"
#include "SARibbonAccessoryBar.h"
#include "SARibbonBar.h"
#include "SARibbonButtonRow.h"
#include "SARibbonCategory.h"
#include "SARibbonColorToolButton.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonStackedWidget.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonToolButton.h"
#include <SARibbonCore/SARibbonKeyTipLayout.h>
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QInputMethod>
#include <QKeyEvent>
#include <QMenu>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QWidgetAction>
#include <QWindow>
#include <algorithm>
#include <functional>

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <windows.h>

class SARibbonWidgetsKeyTipNativeFilter : public QAbstractNativeEventFilter
{
public:
    std::function< void(const MSG&) > onNativeGuard;

    bool nativeEventFilter(const QByteArray& eventType,
                           void* message,
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
                           qintptr* result
#else
                           long* result
#endif
                           ) override
    {
        Q_UNUSED(result)
        if (!message || !eventType.contains("windows")) {
            return false;
        }
        MSG* msg            = static_cast< MSG* >(message);
        const bool menuLoop = (msg->message == WM_ENTERMENULOOP);
        const bool systemCombo =
            (msg->message == WM_SYSKEYDOWN
             && (msg->wParam == VK_SPACE || msg->wParam == VK_TAB || msg->wParam == VK_ESCAPE || msg->wParam == VK_F4));
        if ((menuLoop || systemCombo) && onNativeGuard) {
            onNativeGuard(*msg);
        }
        return false;
    }
};
#endif

namespace
{
constexpr int kBadgePaddingHorizontal = 5;
constexpr int kBadgePaddingVertical   = 2;

QHash< QWindow*, QPointer< SARibbonKeyTipController > >& windowClaims()
{
    static QHash< QWindow*, QPointer< SARibbonKeyTipController > > claims;
    return claims;
}

bool isAsciiAlphaNumeric(QChar ch)
{
    const ushort u = ch.unicode();
    return (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9');
}

char uppercaseTipChar(QChar ch)
{
    if (ch >= QLatin1Char('a') && ch <= QLatin1Char('z')) {
        return static_cast< char >(ch.unicode() - 'a' + 'A');
    }
    return static_cast< char >(ch.unicode());
}
}  // namespace

SARibbonKeyTipController::SARibbonKeyTipController(SARibbonBar* bar) : QObject(bar), mBar(bar)
{
    if (!bar) {
        return;
    }
    mBarFilterInstalled = true;
    bar->installEventFilter(this);
    QGuiApplication* app = qobject_cast< QGuiApplication* >(QCoreApplication::instance());
    if (app) {
        connect(app, &QGuiApplication::focusWindowChanged, this, [ this ](QWindow* window) {
            if (mState == State::Off || isOwnWindow(window)) {
                return;
            }
            if (mSuppressFocusDismiss) {
                return;
            }
            // A preview collapse temporarily leaves no focus window; the main window
            // is still the active widget window while focus is being restored.
            if (!window && mTopWidget && mTopWidget->isActiveWindow()) {
                return;
            }
            mRestoreFocusOnCollapse = false;
            dismiss();
        });
        connect(app, &QGuiApplication::applicationStateChanged, this, [ this ](Qt::ApplicationState state) {
            Q_UNUSED(state)
            if (mState != State::Off) {
                mRestoreFocusOnCollapse = false;
                dismiss();
            }
        });
        if (QInputMethod* im = QGuiApplication::inputMethod()) {
            connect(im, &QInputMethod::visibleChanged, this, [ this ]() {
                if (QGuiApplication::inputMethod() && QGuiApplication::inputMethod()->isVisible() && mState != State::Off) {
                    dismiss();
                }
            });
        }
    }
}

SARibbonKeyTipController::~SARibbonKeyTipController()
{
    detach();
}

bool SARibbonKeyTipController::isActive() const
{
    return mState == State::Active;
}

void SARibbonKeyTipController::detach()
{
    exitToOff();
    mState         = State::Off;
    mSuppressedKey = 0;
    syncApplicationFilter(false);
    if (mBarFilterInstalled && mBar && mBarFilterInstalled) {
        mBar->removeEventFilter(this);
        mBarFilterInstalled = false;
    }
    releaseWindowClaim();
    if (mOverlay) {
        mOverlay->hide();
    }
}

void SARibbonKeyTipController::dismiss()
{
    exitToOff();
    mState         = State::Off;
    mSuppressedKey = 0;
}

void SARibbonKeyTipController::onEnabledChanged()
{
    if (mBar && mBar->isKeyTipsEnabled()) {
        syncAttachment();
    } else {
        dismiss();
        syncApplicationFilter(false);
    }
}

/**
 * \if ENGLISH
 * @brief React to the bar switching between minimum and normal mode
 * @details Entering minimum mode always cancels active Key Tips (the content area
 * collapses). Leaving minimum mode also cancels them when they own the popup preview,
 * so the popup is collapsed before the bar turns it into an inline widget.
 * \endif
 *
 * \if CHINESE
 * @brief 响应 ribbon bar 在最小模式与正常模式之间切换
 * @details 进入最小模式时始终取消正在显示的 Key Tips（内容区折叠）。离开最小模式时，
 * 若当前 Key Tips 正持有弹出预览，也先取消，以便在 bar 把弹出窗口切回内联控件前收起预览。
 * \endif
 */
void SARibbonKeyTipController::onRibbonModeChanged(bool minimum)
{
    // Any mode switch cancels an active layer, including leaving minimum mode
    // while only the root badges are visible and no popup preview is owned.
    if (minimum || mPreviewActive || (mBar && mBar->isMinimumMode())) {
        dismiss();
    }
}

/**
 * \if ENGLISH
 * @brief React when the bar shows the minimum-mode popup outside a Key Tips preview
 * @details A popup opened by the mouse or by programmatic tab switching is a genuine
 * blocking popup. If Key Tips are currently showing, dismiss them instead of mistaking
 * that popup for their own preview.
 * \endif
 *
 * \if CHINESE
 * @brief 当 ribbon bar 在 Key Tips 预览之外显示最小化弹窗时响应
 * @details 由鼠标或程序化切换页签打开的弹窗是真正的外部弹窗。若 Key Tips 正在显示，
 * 直接取消它，而不是把这个弹窗误当作 Key Tips 自己的预览。
 * \endif
 */
void SARibbonKeyTipController::onExternalPreviewShown()
{
    if (!mPreviewActive && mState != State::Off) {
        mRestoreFocusOnCollapse = false;
        dismiss();
    }
}

/**
 * \if ENGLISH
 * @brief Collapse the minimum-mode preview popup owned by Key Tips
 * @details Clears the preview flag before hiding so the resulting hide/focus events are
 * not mistaken for an external dismissal. Focus returns to the widget that had it before
 * the preview opened, with the ribbon tab bar as fallback, and the main window is
 * reactivated because hiding a Qt::Popup does not restore it on every platform.
 * \endif
 *
 * \if CHINESE
 * @brief 收起由 Key Tips 持有的最小模式弹出预览
 * @details 在隐藏前清除预览标记，避免随之而来的隐藏/焦点事件被误判为外部退出。
 * 焦点恢复到预览打开前的控件（失效时退回页签栏），并重新激活主窗口，
 * 因为隐藏 Qt::Popup 并非在所有平台都会自动恢复激活。
 * \endif
 */
void SARibbonKeyTipController::collapsePreview()
{
    if (!mPreviewActive) {
        return;
    }
    const QPointer< QWindow > previewWin = previewWindow();
    QPointer< SARibbonStackedWidget > stack = mBar ? mBar->ribbonStackedWidget() : nullptr;
    mPreviewActive          = false;
    mSuppressFocusDismiss   = true;
    mIgnoreNextMainActivate = true;
    QPointer< SARibbonBar > barGuard(mBar);
    if (mBar) {
        mBar->hideMinimumModeKeyTipPreview();
    }
    if (mPreviewAnimationDisabled) {
        mPreviewAnimationDisabled = false;
        if (stack) {
            stack->setUseAnimation(true);
        }
    }
    QPointer< QWidget > focus = mFocusBeforePreview;
    mFocusBeforePreview.clear();
    if (barGuard) {
        QWidget* top = barGuard->window();
        QWindow* focusWindow = QGuiApplication::focusWindow();
        // Restore focus/activation only while the main window still owns the
        // foreground. When the dismissal was caused by the user switching to
        // another window or application, stealing activation back would be wrong.
        const bool shouldRestoreFocus =
            top && top->isVisible() && QApplication::applicationState() == Qt::ApplicationActive && top->isActiveWindow()
            && mRestoreFocusOnCollapse
            && (!focusWindow || focusWindow == barGuard->window()->windowHandle() || focusWindow == targetWindow()
                || (previewWin && focusWindow == previewWin));
        if (shouldRestoreFocus) {
            if (focus && focus->isVisible() && focus->isEnabled() && focus->window() == top) {
                focus->setFocus(Qt::OtherFocusReason);
            } else if (SARibbonTabBar* tabBar = barGuard->ribbonTabBar()) {
                tabBar->setFocus(Qt::OtherFocusReason);
            }
            top->activateWindow();
        }
    }
    QTimer::singleShot(0, this, [ this ]() { mSuppressFocusDismiss = false; });
}

void SARibbonKeyTipController::exitToOff()
{
    mState = State::Off;
    collapsePreview();
    mSession.leave();
    mTargets.clear();
    mRuntimeDisabled.clear();
    hideOverlay();
    setActiveFlag(false);
}

bool SARibbonKeyTipController::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == mBar.data()) {
        return handleBarEvent(watched, event);
    }
    if (!mBar || !mTopWidget || !mTargetWindow) {
        return false;
    }
    return handleAppEvent(watched, event);
}

bool SARibbonKeyTipController::handleBarEvent(QObject* watched, QEvent* event)
{
    Q_UNUSED(watched)
    if (!mBar) {
        return false;
    }
    switch (event->type()) {
    case QEvent::Show:
    case QEvent::ParentChange:
    case QEvent::WinIdChange:
    case QEvent::Polish:
        syncAttachment();
        break;
    case QEvent::Hide:
        mRestoreFocusOnCollapse = false;
        dismiss();
        syncApplicationFilter(false);
        releaseWindowClaim();
        mTargetWindow.clear();
        break;
    case QEvent::EnabledChange:
        if (!mBar->isEnabled()) {
            dismiss();
        }
        break;
    default:
        break;
    }
    return false;
}

bool SARibbonKeyTipController::handleAppEvent(QObject* watched, QEvent* event)
{
    if (!mBar || !mTopWidget || !mTargetWindow) {
        return false;
    }
    const QEvent::Type type = event->type();

    // An externally hidden/closed preview (e.g. the popup auto-closes after a click
    // outside) ends the whole Key Tips session. Our own collapsePreview() clears
    // mPreviewActive before hiding, so its hide event falls through here.
    if (mPreviewActive && (watched == previewWidget() || watched == previewWindow())) {
        if (type == QEvent::Hide || type == QEvent::Close) {
            dismiss();
            return false;
        }
    }

    if (watched == mTopWidget.data() || watched == mTargetWindow.data()) {
        switch (type) {
        case QEvent::Resize:
            if (mState != State::Off) {
                dismiss();
            }
            return false;
        case QEvent::Hide:
        case QEvent::Close:
        case QEvent::WindowBlocked:
        case QEvent::ApplicationActivate:
            if (mState != State::Off) {
                mRestoreFocusOnCollapse = false;
                dismiss();
            }
            return false;
        case QEvent::WindowDeactivate:
            // Showing our own Qt::Popup preview may deactivate the main window; that
            // is not a user focus loss. Genuine focus moves are caught by
            // focusWindowChanged / applicationStateChanged.
            // Collapsing our own popup / taking over an external ribbon popup can
            // deactivate the main window before its activation event arrives.
            if (isPreviewShown() || mIgnoreNextMainActivate) {
                return false;
            }
            if (mState != State::Off) {
                dismiss();
            }
            return false;
        case QEvent::WindowActivate:
            if (isPreviewShown() || mIgnoreNextMainActivate) {
                mIgnoreNextMainActivate = false;
                return false;
            }
            if (mState != State::Off) {
                dismiss();
            }
            return false;
        case QEvent::WindowStateChange:
            if (mState != State::Off) {
                mRestoreFocusOnCollapse = false;
                dismiss();
            }
            return false;
        default:
            break;
        }
    }

    if (type == QEvent::InputMethod) {
        if (mState != State::Off && belongsToTargetWindow(watched)) {
            dismiss();
        }
        return false;
    }

    if (type == QEvent::MouseButtonPress || type == QEvent::Wheel) {
        if (!belongsToTargetWindow(watched)) {
            return false;
        }
        if (mState == State::Pending) {
            dismiss();
        } else if (mState == State::Active) {
            dismiss();
        }
        return false;
    }

    if (type == QEvent::ShortcutOverride) {
        if (!belongsToTargetWindow(watched)) {
            return false;
        }
        return handleShortcutOverride(watched, static_cast< QKeyEvent* >(event));
    }
    if (type == QEvent::KeyPress) {
        if (!belongsToTargetWindow(watched)) {
            return false;
        }
        return handleKeyPress(watched, static_cast< QKeyEvent* >(event));
    }
    if (type == QEvent::KeyRelease) {
        if (!belongsToTargetWindow(watched)) {
            return false;
        }
        return handleKeyRelease(watched, static_cast< QKeyEvent* >(event));
    }
    return false;
}

bool SARibbonKeyTipController::handleShortcutOverride(QObject* watched, QKeyEvent* event)
{
    Q_UNUSED(watched)
    const int key      = event->key();
    const bool pureAlt = (key == Qt::Key_Alt) && isPureAltModifiers(event->modifiers());

    if (mState == State::Off) {
        if (mSuppressedKey != 0 && key == mSuppressedKey && event->isAutoRepeat()) {
            event->accept();
            return true;
        }
        if (!pureAlt || !canEnterBase()) {
            return false;
        }
        const Collected root = collectRoot(false);
        if (root.items.isEmpty()) {
            return false;
        }
        event->accept();
        return true;
    }

    if (mState == State::AltCancelLatch) {
        if (pureAlt) {
            event->accept();
            return true;
        }
        return false;
    }

    if (!canEnterBase()) {
        dismiss();
        return false;
    }

    if (mState == State::Pending) {
        if (pureAlt) {
            event->accept();
            return true;
        }
        if (isModifierKey(key)) {
            return false;
        }
        if (!event->modifiers().testFlag(Qt::AltModifier)) {
            dismiss();
            return false;
        }
        const char ch = tipCharForEvent(event);
        if (ch != 0) {
            const QChar tipChar  = QChar::fromLatin1(ch);
            const Collected root = collectRoot(false);
            for (const auto& item : root.items) {
                if (item.keyTip.startsWith(tipChar)) {
                    event->accept();
                    return true;
                }
            }
        }
        dismiss();
        return false;
    }

    if (mState == State::Active) {
        if (pureAlt || key == Qt::Key_Escape || key == Qt::Key_Backspace) {
            event->accept();
            return true;
        }
        if (tipCharForEvent(event) != 0) {
            event->accept();
            return true;
        }
        exitToOff();
        return false;
    }
    return false;
}

bool SARibbonKeyTipController::handleKeyPress(QObject* watched, QKeyEvent* event)
{
    Q_UNUSED(watched)
    if (!mBar) {
        return false;
    }
    const int key = event->key();

    if (mState == State::Off) {
        if (mSuppressedKey != 0) {
            if (key == mSuppressedKey && event->isAutoRepeat()) {
                return true;
            }
            mSuppressedKey = 0;
        }
        if (key != Qt::Key_Alt || event->isAutoRepeat()) {
            return false;
        }
        if (!isPureAltModifiers(event->modifiers()) || !canEnterBase()) {
            return false;
        }
        const Collected root = collectRoot(false);
        if (root.items.isEmpty()) {
            return false;
        }
        // Alt takes over from a minimum-mode content popup that was opened by the
        // bar (mouse/programmatic currentChanged): close it so the root layer sits
        // on a clean main window again. The release then enters the root normally.
        mIgnoreNextMainActivate = false;
        closeExternalRibbonPopupForRoot();
        mState = State::Pending;
        return true;
    }

    if (mState == State::AltCancelLatch) {
        return key == Qt::Key_Alt;
    }

    if (!canEnterBase()) {
        dismiss();
        return false;
    }

    if (mState == State::Pending) {
        if (key == Qt::Key_Alt) {
            return true;
        }
        if (event->isAutoRepeat()) {
            return true;
        }
        if (key == Qt::Key_Escape) {
            dismiss();
            return false;
        }
        if (!event->modifiers().testFlag(Qt::AltModifier)) {
            dismiss();
            return false;
        }
        const char ch = tipCharForEvent(event);
        if (ch != 0) {
            const Collected root = collectRoot(true);
            const QChar tipChar  = QChar::fromLatin1(ch);
            bool prefix          = false;
            for (const auto& item : root.items) {
                if (item.keyTip.startsWith(tipChar)) {
                    prefix = true;
                    break;
                }
            }
            if (prefix) {
                mSession.leave();
                mTargets = root.targets;
                mRuntimeDisabled.clear();
                if (!mSession.enter(root.items)) {
                    exitToOff();
                    return true;
                }
                mState                  = State::Active;
                mRestoreFocusOnCollapse = true;
                setActiveFlag(true);
                updateOverlay();
                const auto output = mSession.input(ch);
                handleInputOutput(output);
                if (output.result == SARibbon::Core::SARibbonKeyTipSession::InputResult::Activate && mState == State::Off) {
                    mSuppressedKey = key;
                }
                return true;
            }
        }
        dismiss();
        return false;
    }

    if (mState == State::Active) {
        if (event->isAutoRepeat()) {
            return true;
        }
        if (key == Qt::Key_Alt) {
            exitToOff();
            mState = State::AltCancelLatch;
            return true;
        }
        if (key == Qt::Key_Escape) {
            const auto result = mSession.back();
            if (result == SARibbon::Core::SARibbonKeyTipSession::BackResult::Exited || !mSession.isActive()) {
                exitToOff();
            } else {
                // Popping the command scope while it owns the minimum-mode preview
                // must collapse the popup and move the overlay back to the main window.
                if (mPreviewActive && mSession.scopeDepth() <= 1) {
                    collapsePreview();
                }
                updateOverlay();
            }
            return true;
        }
        if (key == Qt::Key_Backspace) {
            if (mSession.backspace()) {
                updateOverlay();
            }
            return true;
        }
        const char ch = tipCharForEvent(event);
        if (ch != 0) {
            const auto output = mSession.input(ch);
            handleInputOutput(output);
            if (output.result == SARibbon::Core::SARibbonKeyTipSession::InputResult::Activate && mState == State::Off) {
                mSuppressedKey = key;
            }
            return true;
        }
        exitToOff();
        return false;
    }
    return false;
}

bool SARibbonKeyTipController::handleKeyRelease(QObject* watched, QKeyEvent* event)
{
    Q_UNUSED(watched)
    const int key = event->key();
    if (key != Qt::Key_Alt) {
        if (mSuppressedKey != 0 && key == mSuppressedKey) {
            mSuppressedKey = 0;
            return true;
        }
        return false;
    }

    if (mState == State::Off) {
        return false;
    }
    if (mState == State::AltCancelLatch) {
        mState = State::Off;
        return true;
    }
    if (!canEnterBase()) {
        dismiss();
        return false;
    }
    if (mState == State::Active) {
        // Direct entry may still have Alt held; its release must keep badges visible.
        return true;
    }
    if (mState == State::Pending) {
        mState = State::Off;
        if (!canEnterBase()) {
            exitToOff();
            return false;
        }
        const Collected root = collectRoot(true);
        if (root.items.isEmpty()) {
            exitToOff();
            return false;
        }
        mSession.leave();
        mTargets = root.targets;
        mRuntimeDisabled.clear();
        if (!mSession.enter(root.items)) {
            exitToOff();
            return false;
        }
        mState                  = State::Active;
        mRestoreFocusOnCollapse = true;
        setActiveFlag(true);
        updateOverlay();
        return true;
    }
    return false;
}

bool SARibbonKeyTipController::handleInputOutput(const SARibbon::Core::SARibbonKeyTipSession::InputOutput& output)
{
    using Result = SARibbon::Core::SARibbonKeyTipSession::InputResult;
    switch (output.result) {
    case Result::Prefix:
        updateOverlay();
        return true;
    case Result::Disabled:
        QApplication::beep();
        return true;
    case Result::Invalid:
        QApplication::beep();
        return true;
    case Result::Activate:
        return activateTarget(output.id, 0);
    case Result::OpenScope:
        return openScopeTarget(output.id);
    }
    return false;
}

bool SARibbonKeyTipController::activateTarget(const QString& id, int keyCode)
{
    Q_UNUSED(keyCode)
    if (!mBar) {
        return false;
    }
    const Target target = mTargets.value(id);
    if (target.kind == Target::Kind::ApplicationButton) {
        QAbstractButton* button = qobject_cast< QAbstractButton* >(target.widget.data());
        if (!button || !button->isVisible() || !button->isVisibleTo(mBar)) {
            exitToOff();
            return true;
        }
        if (!button->isEnabled()) {
            mRuntimeDisabled.insert(id);
            updateOverlay();
            QApplication::beep();
            return true;
        }
        mRuntimeDisabled.remove(id);
        QPointer< QAbstractButton > guard(button);
        exitToOff();
        if (guard) {
            guard->click();
        }
        return true;
    }

    if (target.kind == Target::Kind::ToolButton) {
        QToolButton* button = qobject_cast< QToolButton* >(target.widget.data());
        QAction* action     = target.action.data();
        if (!button || !action || !button->isVisible() || !button->isVisibleTo(mBar) || !action->isVisible()) {
            exitToOff();
            return true;
        }
        if (!button->isEnabled() || !action->isEnabled() || !mBar->isEnabled()) {
            mRuntimeDisabled.insert(id);
            updateOverlay();
            QApplication::beep();
            return true;
        }
        mRuntimeDisabled.remove(id);
        QPointer< QToolButton > buttonGuard(button);
        QPointer< QAction > actionGuard(action);
        const bool hasMenu = (button->menu() != nullptr || action->menu() != nullptr);
        exitToOff();
        if (!buttonGuard) {
            return true;
        }
        if (hasMenu) {
            buttonGuard->showMenu();
        } else if (actionGuard) {
            actionGuard->trigger();
        }
        return true;
    }
    exitToOff();
    return true;
}

bool SARibbonKeyTipController::openScopeTarget(const QString& id)
{
    if (!mBar) {
        return false;
    }
    const Target target = mTargets.value(id);
    if (target.kind != Target::Kind::Tab || !target.category) {
        exitToOff();
        return true;
    }
    QPointer< SARibbonCategory > category = target.category;
    SARibbonTabBar* tabBar                = mBar->ribbonTabBar();
    const int index                       = mBar->categoryIndex(category);
    if (!category || !tabBar || index < 0) {
        exitToOff();
        return true;
    }
    if (!tabBar->isTabEnabled(index) || !mBar->isEnabled()) {
        mRuntimeDisabled.insert(id);
        updateOverlay();
        QApplication::beep();
        return true;
    }
    mRuntimeDisabled.remove(id);
    hideOverlay();
    const bool minimumMode = mBar->isMinimumMode();
    if (minimumMode) {
        // Remember the focus owner before the popup window takes focus so that
        // collapsing the preview restores the user's previous editing context.
        mFocusBeforePreview = QApplication::focusWidget();
        mPreviewActive      = true;
        // A show animation starts with a zero-height popup; Key Tips need the
        // command widgets laid out synchronously to collect and anchor badges.
        if (SARibbonStackedWidget* stack = mBar->ribbonStackedWidget()) {
            if (stack->isUseAnimation()) {
                stack->setUseAnimation(false);
                mPreviewAnimationDisabled = true;
            }
        }
    }
    mBar->setCurrentIndex(index);
    if (!mBar || !category) {
        if (mBar) {
            exitToOff();
        }
        return true;
    }
    if (minimumMode) {
        // Switching tabs already shows the popup non-modally through
        // onCurrentRibbonTabChanged; re-selecting the current tab emits no signal,
        // so ask the bar explicitly. The helper is idempotent when already visible.
        mBar->showMinimumModeKeyTipPreview();
    }
    if (category) {
        category->updateItemGeometry();
    }
    const Collected child = collectCommandScope(category, true);
    if (child.items.isEmpty()) {
        exitToOff();
        return true;
    }
    for (auto it = child.targets.cbegin(); it != child.targets.cend(); ++it) {
        mTargets.insert(it.key(), it.value());
    }
    if (!mSession.pushScope(QString::number(index), child.items)) {
        exitToOff();
        return true;
    }
    mRuntimeDisabled.clear();
    mState = State::Active;
    updateOverlay();
    return true;
}

SARibbonKeyTipController::Collected SARibbonKeyTipController::collectRoot(bool reportWarnings) const
{
    Collected result;
    if (!mBar) {
        return result;
    }
    QWidget* top = topWidget();
    if (!top) {
        return result;
    }
    const QRect topRect = top->rect();
    QVector< SARibbon::Core::SARibbonKeyTipItem > candidates;
    QHash< QString, Target > localTargets;
    auto nextId = [ &candidates ]() { return QStringLiteral("root:%1").arg(candidates.size()); };

    auto mappedVisibleRect = [ & ](QWidget* widget, QRect* rectOut) -> bool {
        if (!widget || !widget->isVisibleTo(mBar) || widget->width() <= 0 || widget->height() <= 0) {
            return false;
        }
        const QRect r = rectInTop(widget);
        if (r.isEmpty() || !r.intersects(topRect)) {
            return false;
        }
        if (rectOut) {
            *rectOut = r;
        }
        return true;
    };

    // 1. Application button.
    if (QAbstractButton* appButton = mBar->applicationButton()) {
        const QString tip = mBar->applicationButtonKeyTip();
        QRect rect;
        if (!tip.isEmpty() && mappedVisibleRect(appButton, &rect)) {
            const QString id = nextId();
            SARibbon::Core::SARibbonKeyTipItem item;
            item.id         = id;
            item.keyTip     = tip;
            item.anchor     = QRectF(rect);
            item.enabled    = appButton->isEnabled() && mBar->isEnabled();
            item.opensScope = false;
            item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
            candidates.append(item);
            Target target;
            target.kind   = Target::Kind::ApplicationButton;
            target.widget = appButton;
            localTargets.insert(id, target);
        }
    }

    // 2. Visible real tabs (including context tabs), mapped through tabData.
    if (SARibbonTabBar* tabBar = mBar->ribbonTabBar()) {
        if (tabBar->isVisibleTo(mBar) && tabBar->isVisible() && tabBar->width() > 0 && tabBar->height() > 0) {
            const QRect tabBarRect  = tabBar->rect();
            const QRect tabBarInTop = rectInTop(tabBar);
            for (int i = 0; i < tabBar->count(); ++i) {
                const QRect tabRect = tabBar->tabRect(i);
                if (tabRect.isEmpty() || !tabRect.intersects(tabBarRect)) {
                    continue;
                }
                const QRect tabInTop = QRect(tabBar->mapTo(top, tabRect.topLeft()), tabRect.size());
                if (!tabInTop.intersects(tabBarInTop) || !tabInTop.intersects(topRect)) {
                    continue;
                }
                SARibbonCategory* category = mBar->categoryByIndex(i);
                if (!category) {
                    continue;
                }
                const QString tip = category->keyTip();
                if (tip.isEmpty()) {
                    continue;
                }
                const QString id = nextId();
                SARibbon::Core::SARibbonKeyTipItem item;
                item.id     = id;
                item.keyTip = tip;
                item.anchor = QRectF(tabInTop);
                item.enabled = tabBar->isTabEnabled(i) && tabBar->isEnabled() && category->isEnabled() && mBar->isEnabled();
                item.opensScope = true;
                item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
                candidates.append(item);
                Target target;
                target.kind     = Target::Kind::Tab;
                target.widget   = tabBar;
                target.category = category;
                localTargets.insert(id, target);
            }
        }
    }

    auto collectRow = [ & ](SARibbonButtonRow* row) {
        QRect rowRect;
        if (!row || !mappedVisibleRect(row, &rowRect)) {
            return;
        }
        const QList< QAction* > actions = row->actions();
        for (QAction* action : actions) {
            if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                continue;
            }
            SARibbonToolButton* button = qobject_cast< SARibbonToolButton* >(row->widgetForAction(action));
            if (!button || button->defaultAction() != action || qobject_cast< SARibbonColorToolButton* >(button)) {
                continue;
            }
            if (!button->isVisibleTo(row) || !button->isVisibleTo(mBar) || !action->isVisible()) {
                continue;
            }
            const QRect buttonRect = rectInTop(button);
            if (buttonRect.isEmpty() || !buttonRect.intersects(rowRect) || !buttonRect.intersects(topRect)) {
                continue;
            }
            const QString tip = mBar->keyTipForAction(action);
            if (tip.isEmpty()) {
                continue;
            }
            const QString id = nextId();
            SARibbon::Core::SARibbonKeyTipItem item;
            item.id         = id;
            item.keyTip     = tip;
            item.anchor     = QRectF(buttonRect);
            item.enabled    = button->isEnabled() && action->isEnabled() && row->isEnabled() && mBar->isEnabled();
            item.opensScope = false;
            item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
            candidates.append(item);
            Target target;
            target.kind   = Target::Kind::ToolButton;
            target.widget = button;
            target.action = action;
            localTargets.insert(id, target);
        }
    };

    // 3. Visible non-QAT button rows: user rows by region and the accessory row.
    using Region              = SARibbon::Core::SARibbonBarRegion;
    const Region regions[ 4 ] = {
        Region::TitleRowLeading, Region::TitleRowTrailing, Region::TabRowLeading, Region::TabRowTrailing
    };
    for (Region region : regions) {
        const QList< SARibbonButtonRow* > rows = mBar->buttonRows(region);
        for (SARibbonButtonRow* row : rows) {
            collectRow(row);
        }
        if (region == Region::TabRowTrailing) {
            if (SARibbonAccessoryBar* accessory =
                    mBar->findChild< SARibbonAccessoryBar* >(QStringLiteral("objSARibbonAccessoryBar"))) {
                collectRow(accessory);
            }
        }
    }

    // 3b. Custom actions added to the title-row window button group. The built-in
    // minimize/maximize/close buttons are separate QToolButtons, so only actions
    // explicitly added to the group's SARibbonButtonRow and carrying a Key Tip are
    // collected here.
    if (SARibbonSystemButtonBar* systemBar =
            mBar->findChild< SARibbonSystemButtonBar* >(QStringLiteral("objSARibbonSystemButtonBar"))) {
        if (SARibbonButtonRow* row =
                systemBar->findChild< SARibbonButtonRow* >(QStringLiteral("SASystemButtonGroup"))) {
            collectRow(row);
        }
    }

    // 4. Visible quick access buttons, auto-numbered 1-9.
    if (SARibbonQuickAccessBar* qat = mBar->quickAccessBar()) {
        QRect qatRect;
        if (mappedVisibleRect(qat, &qatRect)) {
            const QList< QAction* > actions = qat->actions();
            for (QAction* action : actions) {
                if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                    continue;
                }
                SARibbonToolButton* button = qobject_cast< SARibbonToolButton* >(qat->widgetForAction(action));
                if (!button || button->defaultAction() != action || qobject_cast< SARibbonColorToolButton* >(button)) {
                    continue;
                }
                if (!button->isVisibleTo(qat) || !button->isVisibleTo(mBar) || !action->isVisible()) {
                    continue;
                }
                const QRect buttonRect = rectInTop(button);
                if (buttonRect.isEmpty() || !buttonRect.intersects(qatRect) || !buttonRect.intersects(topRect)) {
                    continue;
                }
                const QString id = nextId();
                SARibbon::Core::SARibbonKeyTipItem item;
                item.id           = id;
                item.autoNumbered = true;
                item.anchor       = QRectF(buttonRect);
                item.enabled      = button->isEnabled() && action->isEnabled() && qat->isEnabled() && mBar->isEnabled();
                item.opensScope   = false;
                item.placement    = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
                candidates.append(item);
                Target target;
                target.kind   = Target::Kind::ToolButton;
                target.widget = button;
                target.action = action;
                localTargets.insert(id, target);
            }
        }
    }

    const SARibbon::Core::SARibbonKeyTipResolveResult resolved = SARibbon::Core::SARibbonKeyTip::resolve(candidates);
    if (reportWarnings) {
        for (const auto& rejection : resolved.rejected) {
            qWarning().noquote() << "SARibbonBar: ignored Key Tip" << rejection.keyTip << "for" << rejection.id << "-"
                                 << SARibbon::Core::SARibbonKeyTip::rejectReasonText(rejection.reason);
        }
    }
    result.items = resolved.items;
    for (const auto& item : resolved.items) {
        result.targets.insert(item.id, localTargets.value(item.id));
    }
    return result;
}

/**
 * \if ENGLISH
 * @brief Collect command-layer Key Tip targets from one category page
 * @details Collects both direct SARibbonToolButtons of each visible panel and the
 * buttons owned by SARibbonButtonRows embedded in the panel (for example via
 * panel->addWidget(row, Medium)). Row buttons whose action is a widget action,
 * separator or colour button are skipped, the same as direct buttons. Targets from
 * both sources are ordered by their visual y/x position, duplicate buttons/actions
 * are emitted once, and anchors are mapped into the current overlay root so badges
 * line up in normal mode and in the minimum-mode preview popup alike.
 * \endif
 *
 * \if CHINESE
 * @brief 从一个 category 页面采集命令层 Key Tip 目标
 * @details 同时采集每个可见 panel 的直接 SARibbonToolButton，以及嵌入在 panel 中的
 * SARibbonButtonRow（例如 panel->addWidget(row, Medium)）所拥有的按钮。与直接按钮一样，
 * 跳过控件 action、分隔符和颜色按钮。两类目标按整体视觉 y/x 排序，重复的按钮/动作只生成
 * 一次，锚点映射到当前覆盖层根控件，从而在普通模式与最小化预览弹窗中都能对齐。
 * \endif
 */
SARibbonKeyTipController::Collected SARibbonKeyTipController::collectCommandScope(SARibbonCategory* category,
                                                                                  bool reportWarnings) const
{
    Collected result;
    if (!mBar || !category) {
        return result;
    }
    QWidget* root = overlayRoot();
    if (!root || !root->isVisible()) {
        return result;
    }
    if (!category->isVisible() || !category->isVisibleTo(root)) {
        return result;
    }
    const QRect rootRect     = root->rect();
    const QRect categoryRect = rectInRoot(category, root);
    if (categoryRect.isEmpty() || !categoryRect.intersects(rootRect)) {
        return result;
    }

    QVector< SARibbon::Core::SARibbonKeyTipItem > candidates;
    QHash< QString, Target > localTargets;
    auto nextId = [ &candidates ]() { return QStringLiteral("cmd:%1").arg(candidates.size()); };

    const QList< SARibbonPanel* > panels = category->panelList();
    for (SARibbonPanel* panel : panels) {
        if (!panel || !panel->isVisible() || !panel->isVisibleTo(root) || category->isPanelCompressed(panel)) {
            continue;
        }
        struct OrderedButton
        {
            SARibbonToolButton* button;
            QPoint topLeftInCategory;
        };
        QVector< OrderedButton > ordered;
        QSet< SARibbonToolButton* > seenButtons;
        auto appendButton = [ & ](SARibbonToolButton* button) {
            if (!button || !button->isVisible() || seenButtons.contains(button)) {
                return;
            }
            seenButtons.insert(button);
            ordered.append({ button, button->mapTo(category, QPoint(0, 0)) });
        };

        // Direct action buttons of the panel.
        const QList< SARibbonToolButton* > buttons = panel->ribbonToolButtons();
        for (SARibbonToolButton* button : buttons) {
            appendButton(button);
        }
        // Buttons hosted by SARibbonButtonRows placed inside this panel. The rows
        // are direct panel children created by `panel->addWidget(row, ...)`.
        const QList< SARibbonButtonRow* > rows =
            panel->findChildren< SARibbonButtonRow* >(QString(), Qt::FindDirectChildrenOnly);
        for (SARibbonButtonRow* row : rows) {
            if (!row || !row->isVisible() || !row->isVisibleTo(root)) {
                continue;
            }
            const QList< QAction* > rowActions = row->actions();
            for (QAction* action : rowActions) {
                if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                    continue;
                }
                SARibbonToolButton* button = qobject_cast< SARibbonToolButton* >(row->widgetForAction(action));
                if (!button || button->defaultAction() != action || qobject_cast< SARibbonColorToolButton* >(button)) {
                    continue;
                }
                if (!button->isVisibleTo(row) || !button->isVisibleTo(root)) {
                    continue;
                }
                appendButton(button);
            }
        }
        std::sort(ordered.begin(), ordered.end(), [](const OrderedButton& a, const OrderedButton& b) {
            if (a.topLeftInCategory.y() != b.topLeftInCategory.y()) {
                return a.topLeftInCategory.y() < b.topLeftInCategory.y();
            }
            if (a.topLeftInCategory.x() != b.topLeftInCategory.x()) {
                return a.topLeftInCategory.x() < b.topLeftInCategory.x();
            }
            return std::less< SARibbonToolButton* >()(a.button, b.button);
        });
        QSet< QAction* > seenActions;
        for (const OrderedButton& entry : ordered) {
            SARibbonToolButton* button = entry.button;
            if (qobject_cast< SARibbonColorToolButton* >(button)) {
                continue;
            }
            QAction* action = button->defaultAction();
            if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                continue;
            }
            if (seenActions.contains(action)) {
                continue;
            }
            if (!button->isVisibleTo(panel) || !button->isVisibleTo(category) || !button->isVisibleTo(root)
                || !action->isVisible()) {
                continue;
            }
            const QRect buttonRect = rectInRoot(button, root);
            if (buttonRect.isEmpty() || !buttonRect.intersects(categoryRect) || !buttonRect.intersects(rootRect)) {
                continue;
            }
            const QString tip = mBar->keyTipForAction(action);
            if (tip.isEmpty()) {
                continue;
            }
            seenActions.insert(action);
            const QString id = nextId();
            SARibbon::Core::SARibbonKeyTipItem item;
            item.id      = id;
            item.keyTip  = tip;
            item.anchor  = QRectF(buttonRect);
            item.enabled = button->isEnabled() && action->isEnabled() && panel->isEnabled() && category->isEnabled()
                           && mBar->isEnabled();
            item.opensScope = false;
            item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::TopCenterInside;
            candidates.append(item);
            Target target;
            target.kind   = Target::Kind::ToolButton;
            target.widget = button;
            target.action = action;
            localTargets.insert(id, target);
        }
    }

    const SARibbon::Core::SARibbonKeyTipResolveResult resolved = SARibbon::Core::SARibbonKeyTip::resolve(candidates);
    if (reportWarnings) {
        for (const auto& rejection : resolved.rejected) {
            qWarning().noquote() << "SARibbonBar: ignored Key Tip" << rejection.keyTip << "for" << rejection.id << "-"
                                 << SARibbon::Core::SARibbonKeyTip::rejectReasonText(rejection.reason);
        }
    }
    result.items = resolved.items;
    for (const auto& item : resolved.items) {
        result.targets.insert(item.id, localTargets.value(item.id));
    }
    return result;
}

void SARibbonKeyTipController::syncAttachment()
{
    if (!mBar) {
        return;
    }
    QWidget* top = mBar->window();
    if (top != mTopWidget.data()) {
        collapsePreview();
        if (mOverlay) {
            mOverlay->hide();
            mOverlay->deleteLater();
            mOverlay.clear();
        }
        releaseWindowClaim();
        dismiss();
        mTopWidget    = top;
        mTargetWindow = top ? top->windowHandle() : nullptr;
    }
    if (!top || !mBar->isVisible() || !top->isVisible() || !mBar->isKeyTipsEnabled()) {
        dismiss();
        syncApplicationFilter(false);
        releaseWindowClaim();
        mTargetWindow.clear();
        return;
    }
    QWindow* window = top->windowHandle();
    if (!window) {
        syncApplicationFilter(false);
        return;
    }
    if (mClaimedWindow != window) {
        releaseWindowClaim();
        auto& claims                                = windowClaims();
        QPointer< SARibbonKeyTipController >& claim = claims[ window ];
        if (claim && claim != this) {
            if (!mConflictWarned) {
                qWarning() << "SARibbonBar: more than one ribbon bar in the same top-level window;"
                           << "Key Tips disabled on the extra bar";
                mConflictWarned = true;
            }
            mTargetWindow.clear();
            syncApplicationFilter(false);
            return;
        }
        claim          = this;
        mClaimedWindow = window;
        connect(window, &QObject::destroyed, this, [ this, window ]() {
            if (windowClaims().value(window) == this) {
                windowClaims().remove(window);
            }
            if (mClaimedWindow == window) {
                mClaimedWindow.clear();
            }
            if (mTargetWindow == window) {
                dismiss();
                mTargetWindow.clear();
                mTopWidget.clear();
                syncApplicationFilter(false);
            }
        });
    }
    mTargetWindow = window;
    syncApplicationFilter(true);
}

void SARibbonKeyTipController::releaseWindowClaim()
{
    if (!mClaimedWindow) {
        return;
    }
    auto& claims = windowClaims();
    auto it      = claims.find(mClaimedWindow.data());
    if (it != claims.end() && it.value() == this) {
        claims.erase(it);
    }
    mClaimedWindow.clear();
}

void SARibbonKeyTipController::syncApplicationFilter(bool install)
{
    QCoreApplication* app = QCoreApplication::instance();
    if (!app) {
        mAppFilterInstalled = false;
        return;
    }
    if (install && !mAppFilterInstalled) {
        app->installEventFilter(this);
        mAppFilterInstalled = true;
    } else if (!install && mAppFilterInstalled) {
        app->removeEventFilter(this);
        mAppFilterInstalled = false;
    }
#ifdef Q_OS_WIN
    if (install && !mNativeFilter) {
        mNativeFilter                = new SARibbonWidgetsKeyTipNativeFilter;
        mNativeFilter->onNativeGuard = [ this ](const MSG& msg) {
            QWindow* window = targetWindow();
            if (mState != State::Off && window && window->handle() && reinterpret_cast< HWND >(window->winId()) == msg.hwnd) {
                dismiss();
            }
        };
        app->installNativeEventFilter(mNativeFilter);
    } else if (!install && mNativeFilter) {
        app->removeNativeEventFilter(mNativeFilter);
        delete mNativeFilter;
        mNativeFilter = nullptr;
    }
#endif
}

QWidget* SARibbonKeyTipController::topWidget() const
{
    if (mTopWidget) {
        return mTopWidget.data();
    }
    return mBar ? mBar->window() : nullptr;
}

QWindow* SARibbonKeyTipController::targetWindow() const
{
    if (mTargetWindow) {
        return mTargetWindow.data();
    }
    QWidget* top = topWidget();
    return top ? top->windowHandle() : nullptr;
}

SARibbonStackedWidget* SARibbonKeyTipController::previewWidget() const
{
    if (!mPreviewActive || !mBar) {
        return nullptr;
    }
    return mBar->ribbonStackedWidget();
}

bool SARibbonKeyTipController::isPreviewShown() const
{
    SARibbonStackedWidget* preview = previewWidget();
    return preview && preview->isVisible() && preview->isPopupMode();
}

bool SARibbonKeyTipController::isRibbonPopupVisible() const
{
    if (!mBar || !mBar->isMinimumMode()) {
        return false;
    }
    SARibbonStackedWidget* stack = mBar->ribbonStackedWidget();
    return stack && stack->isVisible() && stack->isPopupMode();
}

QWindow* SARibbonKeyTipController::ribbonPopupWindow() const
{
    if (!mBar) {
        return nullptr;
    }
    SARibbonStackedWidget* stack = mBar->ribbonStackedWidget();
    return stack ? stack->windowHandle() : nullptr;
}

QWidget* SARibbonKeyTipController::overlayRoot() const
{
    if (isPreviewShown()) {
        return previewWidget();
    }
    return topWidget();
}

QWindow* SARibbonKeyTipController::previewWindow() const
{
    QWidget* preview = previewWidget();
    return preview ? preview->windowHandle() : nullptr;
}

bool SARibbonKeyTipController::isOwnWindow(QWindow* window) const
{
    if (!window) {
        return false;
    }
    if (window == mTargetWindow) {
        return true;
    }
    if (!mBar || !mBar->isMinimumMode()) {
        return false;
    }
    return window == ribbonPopupWindow();
}

bool SARibbonKeyTipController::canEnterBase() const
{
    if (!mBar || !mBar->isKeyTipsEnabled() || !mBar->isEnabled() || !mBar->isVisible()) {
        return false;
    }
    QWidget* top    = topWidget();
    QWindow* window = targetWindow();
    if (!top || !window || !top->isVisible() || !window->isVisible() || !top->isEnabled()) {
        return false;
    }
    const bool previewShown   = isPreviewShown();
    const bool externalPopup  = isRibbonPopupVisible() && !mPreviewActive;
    if (previewShown || externalPopup) {
        // The popup is a Qt::Popup top-level: it is the active popup widget and may
        // own the focus window (offscreen) or leave the focus window on the main
        // window while its focus widget lives in the popup (Windows).
        QWindow* popupWindow = ribbonPopupWindow();
        QWindow* focusWindow = QGuiApplication::focusWindow();
        if (!popupWindow || !popupWindow->isVisible()) {
            return false;
        }
        if (focusWindow != window && focusWindow != popupWindow) {
            return false;
        }
    } else {
        if (!top->isActiveWindow() || !window->isActive()) {
            return false;
        }
        QWindow* focusWindow = QGuiApplication::focusWindow();
        if (focusWindow != window) {
            // After collapsing the minimum-mode popup some platforms/plugins leave
            // the hidden popup window reported as the focus window until activation
            // settles. The main window is still active, so treat that as stale.
            SARibbonStackedWidget* stack = mBar->ribbonStackedWidget();
            const bool staleMinModeFocus =
                mBar->isMinimumMode() && stack && !stack->isVisible()
                && (!focusWindow || (stack->windowHandle() && focusWindow == stack->windowHandle()));
            if (!staleMinModeFocus) {
                return false;
            }
        }
    }
    if (QGuiApplication::modalWindow()) {
        return false;
    }
    if (QApplication::activeModalWidget()) {
        return false;
    }
    if (QWidget* activePopup = QApplication::activePopupWidget()) {
        // The ribbon's own minimum-mode popup is ours, not a blocking popup. This
        // covers the Key Tips preview as well as a content popup opened by the bar.
        const bool ownPopup = (previewShown || externalPopup) && activePopup == mBar->ribbonStackedWidget();
        if (!ownPopup) {
            return false;
        }
    }
    if (QInputMethod* im = QGuiApplication::inputMethod()) {
        if (im->isVisible()) {
            return false;
        }
    }
    return true;
}

bool SARibbonKeyTipController::belongsToTargetWindow(QObject* watched) const
{
    if (!watched || !mTopWidget) {
        return false;
    }
    if (QWidget* widget = qobject_cast< QWidget* >(watched)) {
        if (widget->window() == mTopWidget.data()) {
            return true;
        }
        if (mBar && mBar->isMinimumMode()) {
            SARibbonStackedWidget* stack = mBar->ribbonStackedWidget();
            return stack && widget->window() == stack;
        }
        return false;
    }
    if (QWindow* window = qobject_cast< QWindow* >(watched)) {
        if (window == mTargetWindow.data()) {
            return true;
        }
        if (mBar && mBar->isMinimumMode()) {
            SARibbonStackedWidget* stack = mBar->ribbonStackedWidget();
            return stack && stack->windowHandle() && window == stack->windowHandle();
        }
        return false;
    }
    return false;
}

/**
 * \if ENGLISH
 * @brief Close an already visible minimum-mode content popup before showing root Key Tips
 * @details The bar opens its content popup non-modally when the current tab changes in
 * minimum mode. Pressing Alt while that popup is visible takes over from it: the popup
 * is hidden, focus returns to the ribbon tab bar and the root layer is drawn on the main
 * window. Nothing happens when the visible popup is already the Key Tips preview.
 * \endif
 *
 * \if CHINESE
 * @brief 在显示根层 Key Tips 前关闭已可见的最小化内容弹窗
 * @details 最小模式下当前页签变化时，ribbon bar 会非模态打开内容弹窗。弹窗可见时按 Alt
 * 会接管它：隐藏弹窗、把焦点交还页签栏，并在主窗口显示根层。若可见弹窗已是 Key Tips
 * 预览则不做任何处理。
 * \endif
 */
void SARibbonKeyTipController::closeExternalRibbonPopupForRoot()
{
    if (!mBar || !isRibbonPopupVisible() || mPreviewActive) {
        return;
    }
    QWidget* top = mBar->window();
    mSuppressFocusDismiss = true;
    mIgnoreNextMainActivate = true;
    mBar->hideMinimumModeKeyTipPreview();
    if (SARibbonTabBar* tabBar = mBar->ribbonTabBar()) {
        tabBar->setFocus(Qt::OtherFocusReason);
    }
    // Reactivate after hiding: on some platforms the owner window only becomes
    // inactive once the Qt::Popup has been hidden, so checking before hide skipped
    // the activation and left the root layer without a valid active window.
    if (top && top->isVisible()) {
        top->activateWindow();
        QApplication::setActiveWindow(top);
    }
    QTimer::singleShot(0, this, [ this ]() { mSuppressFocusDismiss = false; });
}

bool SARibbonKeyTipController::isPureAltModifiers(Qt::KeyboardModifiers modifiers) const
{
    const Qt::KeyboardModifiers forbidden = Qt::ControlModifier | Qt::ShiftModifier | Qt::MetaModifier
                                            | Qt::GroupSwitchModifier;
    return (modifiers & forbidden) == 0;
}

char SARibbonKeyTipController::tipCharForEvent(QKeyEvent* event) const
{
    if (!event || !isPureAltModifiers(event->modifiers())) {
        return 0;
    }
    const QString text = event->text();
    if (text.size() == 1 && isAsciiAlphaNumeric(text.at(0))) {
        return uppercaseTipChar(text.at(0));
    }
    const int key = event->key();
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        return static_cast< char >('A' + (key - Qt::Key_A));
    }
    if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        return static_cast< char >('0' + (key - Qt::Key_0));
    }
    return 0;
}

bool SARibbonKeyTipController::isModifierKey(int key)
{
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Meta:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
        return true;
    default:
        return false;
    }
}

QRect SARibbonKeyTipController::rectInTop(QWidget* widget) const
{
    return rectInRoot(widget, topWidget());
}

QRect SARibbonKeyTipController::rectInRoot(QWidget* widget, QWidget* root) const
{
    if (!widget || !root) {
        return QRect();
    }
    return QRect(widget->mapTo(root, QPoint(0, 0)), widget->size());
}

void SARibbonKeyTipController::ensureOverlay(QWidget* top)
{
    if (!mBar || !top) {
        return;
    }
    if (!mOverlay) {
        mOverlay = new SARibbonKeyTipOverlay(top);
    }
    if (mOverlay->parentWidget() != top) {
        mOverlay->setParent(top);
    }
    mOverlay->setFont(mBar->font());
    mOverlay->setGeometry(top->rect());
}

void SARibbonKeyTipController::hideOverlay()
{
    if (mOverlay) {
        mOverlay->hide();
    }
}

void SARibbonKeyTipController::updateOverlay()
{
    if (mState != State::Active || !mBar) {
        hideOverlay();
        return;
    }
    QToolTip::hideText();
    QWidget* root = overlayRoot();
    if (!root || !root->isVisible()) {
        dismiss();
        return;
    }
    const QVector< SARibbon::Core::SARibbonKeyTipItem >& items = mSession.visibleItems();
    if (items.isEmpty()) {
        hideOverlay();
        return;
    }
    ensureOverlay(root);
    if (!mOverlay) {
        return;
    }
    const QFontMetrics fm(mBar->font());
    QVector< SARibbon::Core::SARibbonKeyTipLayoutEntry > layoutEntries;
    layoutEntries.reserve(items.size());
    for (const auto& item : items) {
        const int textWidth = fm.horizontalAdvance(item.keyTip);
        const QSizeF badgeSize(qMax(1, textWidth + 2 * kBadgePaddingHorizontal),
                               qMax(1, fm.height() + 2 * kBadgePaddingVertical));
        SARibbon::Core::SARibbonKeyTipLayoutEntry layoutEntry;
        layoutEntry.anchor    = item.anchor;
        layoutEntry.badgeSize = badgeSize;
        layoutEntry.placement = item.placement;
        layoutEntries.append(layoutEntry);
    }
    const QVector< QRectF > rects = SARibbon::Core::SARibbonKeyTipLayout::layout(layoutEntries, QRectF(root->rect()));
    QVector< SARibbonKeyTipOverlay::Entry > overlayEntries;
    overlayEntries.reserve(items.size());
    for (int i = 0; i < items.size() && i < rects.size(); ++i) {
        SARibbonKeyTipOverlay::Entry entry;
        entry.id      = items.at(i).id;
        entry.rect    = rects.at(i);
        entry.text    = items.at(i).keyTip;
        entry.enabled = items.at(i).enabled && !mRuntimeDisabled.contains(items.at(i).id);
        overlayEntries.append(entry);
    }
    mOverlay->setEntries(overlayEntries);
    mOverlay->show();
    mOverlay->raise();
}

void SARibbonKeyTipController::setActiveFlag(bool active)
{
    if (mActiveFlag == active) {
        return;
    }
    mActiveFlag = active;
    if (mBar) {
        mBar->setKeyTipsActiveInternal(active);
    }
}

void SARibbonKeyTipController::enterRoot(const Collected& root)
{
    mSession.leave();
    mTargets = root.targets;
    mRuntimeDisabled.clear();
    if (!mSession.enter(root.items)) {
        exitToOff();
        return;
    }
    mState                  = State::Active;
    mRestoreFocusOnCollapse = true;
    setActiveFlag(true);
    updateOverlay();
}
