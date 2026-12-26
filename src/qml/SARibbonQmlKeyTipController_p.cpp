#include "SARibbonQmlKeyTipController_p.h"
#include "SARibbonQmlAccessoryBar.h"
#include "SARibbonQmlAction.h"
#include "SARibbonQmlBar.h"
#include "SARibbonQmlButtonRow.h"
#include "SARibbonQmlCategory.h"
#include "SARibbonQmlColorToolButton.h"
#include "SARibbonQmlMetrics.h"
#include "SARibbonQmlPanel.h"
#include "SARibbonQmlQuickAccessBar.h"
#include "SARibbonQmlTab.h"
#include "SARibbonQmlTheme.h"
#include "SARibbonQmlToolButton.h"
#include "SARibbonQmlTypes.h"
#include <SARibbonCore/SARibbonKeyTipLayout.h>
#include <QAction>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QInputMethod>
#include <QKeyEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QWindow>
#include <algorithm>

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

class SARibbonQmlKeyTipNativeFilter : public QAbstractNativeEventFilter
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

namespace SARibbonQml
{

namespace
{
constexpr int kBadgePaddingHorizontal = 5;
constexpr int kBadgePaddingVertical   = 2;

QHash< QWindow*, QPointer< RibbonKeyTipController > >& windowClaims()
{
    static QHash< QWindow*, QPointer< RibbonKeyTipController > > claims;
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

RibbonKeyTipController::RibbonKeyTipController(RibbonBar* bar) : QObject(bar), mBar(bar)
{
    if (!bar) {
        return;
    }
    connect(bar, &QQuickItem::windowChanged, this, [ this ](QQuickWindow*) { syncAttachment(); });
    connect(bar, &QQuickItem::visibleChanged, this, [ this ]() { syncAttachment(); });
    connect(bar, &QQuickItem::widthChanged, this, [ this ]() {
        if (mState != State::Off) {
            dismiss();
        }
        syncAttachment();
    });
    connect(bar, &QQuickItem::heightChanged, this, [ this ]() {
        if (mState != State::Off) {
            dismiss();
        }
        syncAttachment();
    });
    connect(bar, &RibbonBar::layoutChanged, this, [ this ]() { onLayoutChanged(); });
    connect(bar, &RibbonBar::currentIndexChanged, this, [ this ]() {
        if (mState != State::Off && !mWaitingForScope) {
            dismiss();
        }
    });
    QGuiApplication* app = qobject_cast< QGuiApplication* >(QCoreApplication::instance());
    if (app) {
        connect(app, &QGuiApplication::focusWindowChanged, this, [ this ](QWindow* window) {
            if (mState != State::Off && window != mWindow.data()) {
                dismiss();
            }
        });
        connect(app, &QGuiApplication::applicationStateChanged, this, [ this ](Qt::ApplicationState state) {
            Q_UNUSED(state)
            if (mState != State::Off) {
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

RibbonKeyTipController::~RibbonKeyTipController()
{
    detach();
}

bool RibbonKeyTipController::isActive() const
{
    return mState == State::Active;
}

void RibbonKeyTipController::detach()
{
    setActiveFlag(false);
    cancelPendingScope();
    mSession.leave();
    mTargets.clear();
    mRuntimeDisabled.clear();
    mState         = State::Off;
    mSuppressedKey = 0;
    mOwnsMinimumPreview = false;
    syncApplicationFilter(false);
    releaseWindowClaim();
    if (mOverlay) {
        mOverlay->setParentItem(nullptr);
        mOverlay->deleteLater();
        mOverlay.clear();
    }
    if (mWindow) {
        disconnect(mWindow.data(), nullptr, this, nullptr);
        mWindow.clear();
    }
}

void RibbonKeyTipController::dismiss()
{
    exitToOff();
    mState         = State::Off;
    mSuppressedKey = 0;
}

void RibbonKeyTipController::onEnabledChanged()
{
    if (mBar && mBar->isKeyTipsEnabled()) {
        syncAttachment();
    } else {
        dismiss();
        syncApplicationFilter(false);
    }
}

void RibbonKeyTipController::cancelPendingScope()
{
    ++mScopeGeneration;
    mWaitingForScope  = false;
    mScopeLayoutSeen  = false;
    mScopeFinalQueued = false;
    mPendingScopeCategory.clear();
}

void RibbonKeyTipController::exitToOff()
{
    cancelPendingScope();
    mSession.leave();
    mTargets.clear();
    mRuntimeDisabled.clear();
    mState = State::Off;
    hideOverlay();
    setActiveFlag(false);
    collapseOwnedMinimumPreview();
}

/**
 * \if ENGLISH
 * @brief Collapse the minimum-mode category preview when Key Tips expanded it
 * @details A preview the user had already expanded before entering Key Tips is
 *          left untouched; only the expansion requested by this controller is undone.
 * \endif
 *
 * \if CHINESE
 * @brief 若最小化预览由 Key Tips 自行展开，则收起它
 * @details 进入 Key Tips 前用户已手动展开的预览保持不变，只撤销控制器请求的展开。
 * \endif
 */
void RibbonKeyTipController::collapseOwnedMinimumPreview()
{
    if (!mOwnsMinimumPreview) {
        return;
    }
    mOwnsMinimumPreview = false;
    if (mBar && mBar->isMinimumMode() && mBar->isMinimumModeExpanded()) {
        mBar->setMinimumModeExpanded(false);
    }
}

void RibbonKeyTipController::connectWindowSignals()
{
    QQuickWindow* win = mWindow.data();
    if (!win) {
        return;
    }
    QWindow* base = win;
    connect(base, &QWindow::activeChanged, this, [ this ]() {
        if (mWindow && mState != State::Off) {
            dismiss();
        }
    });
    connect(base, &QWindow::visibleChanged, this, [ this ](bool) { syncAttachment(); });
    connect(base, &QWindow::widthChanged, this, [ this ](int) {
        if (mState != State::Off) {
            dismiss();
        }
    });
    connect(base, &QWindow::heightChanged, this, [ this ](int) {
        if (mState != State::Off) {
            dismiss();
        }
    });
    connect(base, &QWindow::windowStateChanged, this, [ this ](Qt::WindowState) {
        if (mState != State::Off) {
            dismiss();
        }
    });
}

void RibbonKeyTipController::syncAttachment()
{
    if (!mBar) {
        return;
    }
    QQuickWindow* win = mBar->window();
    if (win != mWindow.data()) {
        if (mWindow) {
            disconnect(mWindow.data(), nullptr, this, nullptr);
        }
        if (mOverlay) {
            mOverlay->setParentItem(nullptr);
            mOverlay->deleteLater();
            mOverlay.clear();
        }
        releaseWindowClaim();
        dismiss();
        mWindow = win;
        if (mWindow) {
            connectWindowSignals();
        }
    }
    if (!mWindow || !mBar->isVisible() || mBar->width() <= 0 || mBar->height() <= 0 || !mWindow->isVisible()
        || !mBar->isKeyTipsEnabled()) {
        dismiss();
        syncApplicationFilter(false);
        releaseWindowClaim();
        return;
    }
    if (mClaimedWindow != mWindow.data()) {
        releaseWindowClaim();
        auto& claims                              = windowClaims();
        QPointer< RibbonKeyTipController >& claim = claims[ mWindow.data() ];
        if (claim && claim != this) {
            if (!mConflictWarned) {
                qWarning() << "RibbonBar: more than one ribbon bar in the same window;"
                           << "Key Tips disabled on the extra bar";
                mConflictWarned = true;
            }
            syncApplicationFilter(false);
            return;
        }
        claim          = this;
        mClaimedWindow = mWindow;
        connect(mWindow.data(), &QObject::destroyed, this, [ this ]() {
            if (mClaimedWindow) {
                if (windowClaims().value(mClaimedWindow.data()) == this) {
                    windowClaims().remove(mClaimedWindow.data());
                }
            }
            mClaimedWindow.clear();
            mWindow.clear();
            dismiss();
            syncApplicationFilter(false);
        });
    }
    syncApplicationFilter(true);
}

void RibbonKeyTipController::releaseWindowClaim()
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

void RibbonKeyTipController::syncApplicationFilter(bool install)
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
        mNativeFilter                = new SARibbonQmlKeyTipNativeFilter;
        mNativeFilter->onNativeGuard = [ this ](const MSG& msg) {
            if (mState != State::Off && mWindow && reinterpret_cast< HWND >(mWindow->winId()) == msg.hwnd) {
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

bool RibbonKeyTipController::isAttached() const
{
    return mAppFilterInstalled && mBar && mWindow;
}

bool RibbonKeyTipController::eventFilter(QObject* watched, QEvent* event)
{
    if (!isAttached()) {
        return false;
    }
    const QEvent::Type type = event->type();
    if (watched == mWindow.data()) {
        switch (type) {
        case QEvent::Resize:
        case QEvent::Hide:
        case QEvent::Close:
        case QEvent::WindowDeactivate:
        case QEvent::WindowBlocked:
        case QEvent::WindowStateChange:
        case QEvent::WindowActivate:
        case QEvent::ApplicationActivate:
            if (mState != State::Off) {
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
        if (mState == State::Pending || mState == State::Active) {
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

bool RibbonKeyTipController::belongsToTargetWindow(QObject* watched) const
{
    if (!watched || !mWindow) {
        return false;
    }
    if (watched == mWindow.data()) {
        return true;
    }
    if (QQuickItem* item = qobject_cast< QQuickItem* >(watched)) {
        return item->window() == mWindow.data();
    }
    if (QWindow* window = qobject_cast< QWindow* >(watched)) {
        return window == mWindow.data();
    }
    return false;
}

bool RibbonKeyTipController::hasBlockingPopup() const
{
    if (QGuiApplication::modalWindow()) {
        return true;
    }
    if (!mBar || !mWindow) {
        return true;
    }
    if (QQuickItem* leaf = mBar->qmlLeaf()) {
        if (leaf->property("keyTipBlockingPopupOpen").toBool()) {
            return true;
        }
    }
    // The minimum-mode category preview is an inline region of the bar leaf,
    // not a Popup: it never matches the Popup scan below and therefore cannot
    // be mistaken for a blocking popup.
    const QList< RibbonToolButton* > buttons = mBar->findChildren< RibbonToolButton* >();
    for (RibbonToolButton* button : buttons) {
        if (button && button->isMenuVisible()) {
            return true;
        }
    }
    const QList< QObject* > objects = mWindow->findChildren< QObject* >();
    for (QObject* object : objects) {
        if (!object || qobject_cast< QQuickItem* >(object)) {
            continue;
        }
        const QByteArray className(object->metaObject()->className());
        if (!className.contains("Popup")) {
            continue;
        }
        const QVariant opened = object->property("opened");
        if (opened.isValid() && opened.toBool()) {
            return true;
        }
        const QVariant visible = object->property("visible");
        if (visible.isValid() && visible.toBool()) {
            return true;
        }
    }
    return false;
}

bool RibbonKeyTipController::canEnterBase() const
{
    if (!mBar || !mWindow || !mBar->isKeyTipsEnabled() || !mBar->isEnabled() || !mBar->isVisible() || mBar->width() <= 0
        || mBar->height() <= 0) {
        return false;
    }
    if (!mWindow->isVisible() || !mWindow->isActive()) {
        return false;
    }
    if (QGuiApplication::focusWindow() != mWindow.data()) {
        return false;
    }
    if (QInputMethod* im = QGuiApplication::inputMethod()) {
        if (im->isVisible()) {
            return false;
        }
    }
    return !hasBlockingPopup();
}

void RibbonKeyTipController::hideToolTips()
{
    if (!mWindow) {
        return;
    }
    const QList< QObject* > objects = mWindow->findChildren< QObject* >();
    for (QObject* object : objects) {
        if (!object || !object->metaObject()->className()
            || !QByteArray(object->metaObject()->className()).contains("ToolTip")) {
            continue;
        }
        const QVariant visible = object->property("visible");
        if (visible.isValid() && visible.toBool()) {
            QMetaObject::invokeMethod(object, "close");
        }
    }
}

bool RibbonKeyTipController::isPureAltModifiers(Qt::KeyboardModifiers modifiers) const
{
    const Qt::KeyboardModifiers forbidden = Qt::ControlModifier | Qt::ShiftModifier | Qt::MetaModifier
                                            | Qt::GroupSwitchModifier;
    return (modifiers & forbidden) == 0;
}

char RibbonKeyTipController::tipCharForEvent(QKeyEvent* event) const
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

bool RibbonKeyTipController::isModifierKey(int key)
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

void RibbonKeyTipController::feedbackBeep()
{
    ++mBeepCount;
#ifdef Q_OS_WIN
    ::MessageBeep(MB_OK);
#endif
}

bool RibbonKeyTipController::handleShortcutOverride(QObject* watched, QKeyEvent* event)
{
    Q_UNUSED(watched)
    const int key      = event->key();
    const bool pureAlt = key == Qt::Key_Alt && isPureAltModifiers(event->modifiers());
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

bool RibbonKeyTipController::handleKeyPress(QObject* watched, QKeyEvent* event)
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
        if (key == Qt::Key_Alt || event->isAutoRepeat()) {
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
                cancelPendingScope();
                if (!mSession.enter(root.items)) {
                    exitToOff();
                    return true;
                }
                mState = State::Active;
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
            if (mWaitingForScope) {
                exitToOff();
                return true;
            }
            const auto result = mSession.back();
            if (result == SARibbon::Core::SARibbonKeyTipSession::BackResult::Exited || !mSession.isActive()) {
                exitToOff();
            } else {
                // Popping back to the root layer collapses a preview the controller
                // expanded, matching the widgets frontend; a preview the user opened
                // before Key Tips stays theirs and is left untouched.
                if (result == SARibbon::Core::SARibbonKeyTipSession::BackResult::ScopePopped
                    && mSession.scopeDepth() <= 1) {
                    collapseOwnedMinimumPreview();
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

bool RibbonKeyTipController::handleKeyRelease(QObject* watched, QKeyEvent* event)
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
        enterRoot(root);
        return true;
    }
    return false;
}

bool RibbonKeyTipController::handleInputOutput(const SARibbon::Core::SARibbonKeyTipSession::InputOutput& output)
{
    using Result = SARibbon::Core::SARibbonKeyTipSession::InputResult;
    switch (output.result) {
    case Result::Prefix:
        updateOverlay();
        return true;
    case Result::Disabled:
    case Result::Invalid:
        feedbackBeep();
        return true;
    case Result::Activate:
        return activateTarget(output.id);
    case Result::OpenScope:
        return openScopeTarget(output.id);
    }
    return false;
}

bool RibbonKeyTipController::activateTarget(const QString& id)
{
    if (!mBar) {
        return false;
    }
    const Target target = mTargets.value(id);
    if (target.kind == Target::Kind::ApplicationButton) {
        if (!mBar->isVisible() || !mBar->isEnabled() || mBar->applicationButtonRect().width() <= 0) {
            exitToOff();
            return true;
        }
        mRuntimeDisabled.remove(id);
        exitToOff();
        mBar->activateApplicationButton();
        return true;
    }
    if (target.kind == Target::Kind::ToolButton) {
        RibbonToolButton* button = qobject_cast< RibbonToolButton* >(target.item.data());
        QAction* action          = target.action.data();
        if (!button || (target.actionBound && !action) || !button->isVisible() || button->width() <= 0
            || button->height() <= 0 || (action && !action->isVisible())) {
            exitToOff();
            return true;
        }
        if (!button->isEnabled() || (action && !action->isEnabled()) || !mBar->isEnabled()) {
            mRuntimeDisabled.insert(id);
            updateOverlay();
            feedbackBeep();
            return true;
        }
        mRuntimeDisabled.remove(id);
        QPointer< RibbonToolButton > buttonGuard(button);
        QPointer< QAction > actionGuard(action);
        const bool hasMenu = button->hasMenu();
        exitToOff();
        if (!buttonGuard) {
            return true;
        }
        if (hasMenu) {
            buttonGuard->openMenu();
        } else if (actionGuard) {
            actionGuard->trigger();
        } else {
            buttonGuard->click();
        }
        return true;
    }
    exitToOff();
    return true;
}

void RibbonKeyTipController::finishPendingScope(quint64 generation, bool finalAttempt)
{
    if (!mBar || !mWaitingForScope || generation != mScopeGeneration) {
        return;
    }
    const QVector< RibbonCategory* > cats = mBar->effectiveCategories();
    RibbonCategory* expected              = mPendingScopeCategory.data();
    if (!expected || cats.value(mBar->currentIndex()) != expected) {
        exitToOff();
        return;
    }
    if (!expected->isVisible() || expected->width() <= 0 || expected->height() <= 0) {
        if (finalAttempt) {
            exitToOff();
        }
        return;
    }
    const Collected child = collectCommandScope(expected, true);
    if (child.items.isEmpty()) {
        if (finalAttempt) {
            exitToOff();
        }
        return;
    }
    mWaitingForScope = false;
    mPendingScopeCategory.clear();
    for (auto it = child.targets.cbegin(); it != child.targets.cend(); ++it) {
        mTargets.insert(it.key(), it.value());
    }
    if (!mSession.pushScope(QString::number(mBar->currentIndex()), child.items)) {
        exitToOff();
        return;
    }
    mRuntimeDisabled.clear();
    mState = State::Active;
    updateOverlay();
}

void RibbonKeyTipController::onLayoutChanged()
{
    if (!mWaitingForScope) {
        return;
    }
    mScopeLayoutSeen = true;
    finishPendingScope(mScopeGeneration, false);
    if (mWaitingForScope && !mScopeFinalQueued) {
        mScopeFinalQueued        = true;
        const quint64 generation = mScopeGeneration;
        QTimer::singleShot(0, this, [ this, generation ]() {
            if (generation == mScopeGeneration && mWaitingForScope) {
                finishPendingScope(generation, true);
            }
        });
    }
}

bool RibbonKeyTipController::openScopeTarget(const QString& id)
{
    if (!mBar) {
        return false;
    }
    const Target target = mTargets.value(id);
    if (target.kind != Target::Kind::Tab || !target.category) {
        exitToOff();
        return true;
    }
    RibbonTab* tab                        = qobject_cast< RibbonTab* >(target.item.data());
    QPointer< RibbonCategory > category   = target.category;
    const QVector< RibbonCategory* > cats = mBar->effectiveCategories();
    const int index                       = cats.indexOf(category);
    if (!tab || !category || index < 0 || !tab->isVisible()) {
        exitToOff();
        return true;
    }
    if (!tab->isEnabled() || !category->isEnabled() || !mBar->isEnabled()) {
        mRuntimeDisabled.insert(id);
        updateOverlay();
        feedbackBeep();
        return true;
    }
    mRuntimeDisabled.remove(id);
    const bool currentTab = (cats.value(mBar->currentIndex()) == category);
    if (currentTab && category->isVisible() && category->width() > 0 && category->height() > 0) {
        hideOverlay();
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

    hideOverlay();
    cancelPendingScope();
    mWaitingForScope         = true;
    mScopeLayoutSeen         = false;
    mScopeFinalQueued        = false;
    mPendingScopeCategory    = category;
    const quint64 generation = mScopeGeneration;
    if (index != mBar->currentIndex()) {
        mBar->setCurrentIndex(index);
    } else {
        mBar->setCurrentIndex(index);
        // Same index: setCurrentIndex returns early, so nudge the bar to run
        // the layout pass that publishes the pending category geometry.
        mBar->polish();
    }
    // Minimum mode: the current category is hidden until the preview is
    // expanded. Expand it for the scope handoff and remember ownership so the
    // exit path restores the collapsed bar; a preview the user had already
    // expanded before Key Tips stays theirs.
    if (mBar->isMinimumMode() && !mBar->isMinimumModeExpanded()) {
        mOwnsMinimumPreview = true;
        mBar->setMinimumModeExpanded(true);
    }
    QTimer::singleShot(0, this, [ this, generation ]() {
        if (generation == mScopeGeneration && mWaitingForScope && mScopeLayoutSeen && !mScopeFinalQueued) {
            mScopeFinalQueued = true;
            QTimer::singleShot(0, this, [ this, generation ]() {
                if (generation == mScopeGeneration && mWaitingForScope) {
                    finishPendingScope(generation, true);
                }
            });
        }
    });
    return true;
}

RibbonKeyTipController::Collected RibbonKeyTipController::collectRoot(bool reportWarnings) const
{
    Collected result;
    if (!mBar || !mWindow) {
        return result;
    }
    const QRectF bounds(0, 0, mWindow->width(), mWindow->height());
    QVector< SARibbon::Core::SARibbonKeyTipItem > candidates;
    QHash< QString, Target > localTargets;
    auto nextId = [ &candidates ]() { return QStringLiteral("root:%1").arg(candidates.size()); };

    // 1. Application button (host-published rect, no QQuickItem).
    {
        const QRectF rect = mBar->mapRectToScene(mBar->applicationButtonRect());
        const QString tip = mBar->applicationButtonKeyTip();
        if (!tip.isEmpty() && rect.width() > 0 && rect.height() > 0 && rect.intersects(bounds)) {
            const QString id = nextId();
            SARibbon::Core::SARibbonKeyTipItem item;
            item.id         = id;
            item.keyTip     = tip;
            item.anchor     = rect;
            item.enabled    = mBar->isEnabled();
            item.opensScope = false;
            item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
            candidates.append(item);
            Target target;
            target.kind = Target::Kind::ApplicationButton;
            localTargets.insert(id, target);
        }
    }

    // 2. Effective visible tabs (normal + active context tabs).
    {
        const QVector< RibbonTab* > tabs      = mBar->effectiveTabs();
        const QVector< RibbonCategory* > cats = mBar->effectiveCategories();
        for (int i = 0; i < tabs.size() && i < cats.size(); ++i) {
            RibbonTab* tab           = tabs[ i ];
            RibbonCategory* category = cats[ i ];
            if (!tab || !category || !tab->isVisible() || tab->width() <= 0 || tab->height() <= 0) {
                continue;
            }
            const QRectF rect = tab->mapRectToScene(QRectF(0, 0, tab->width(), tab->height()));
            if (!rect.intersects(bounds)) {
                continue;
            }
            const QString tip = category->keyTip();
            if (tip.isEmpty()) {
                continue;
            }
            const QString id = nextId();
            SARibbon::Core::SARibbonKeyTipItem item;
            item.id         = id;
            item.keyTip     = tip;
            item.anchor     = rect;
            item.enabled    = tab->isEnabled() && category->isEnabled() && mBar->isEnabled();
            item.opensScope = true;
            item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
            candidates.append(item);
            Target target;
            target.kind     = Target::Kind::Tab;
            target.item     = tab;
            target.category = category;
            localTargets.insert(id, target);
        }
    }

    // 3. Accessory row (non-QAT, action-mapped buttons only).
    if (RibbonAccessoryBar* accessory = mBar->mAccessoryBar) {
        if (accessory->isVisible() && accessory->width() > 0 && accessory->height() > 0) {
            const QRectF rowRect = accessory->mapRectToScene(QRectF(0, 0, accessory->width(), accessory->height()));
            if (rowRect.intersects(bounds)) {
                for (int i = 0; i < accessory->buttonCount(); ++i) {
                    RibbonToolButton* button = accessory->buttonAt(i);
                    if (!button || qobject_cast< RibbonColorToolButton* >(button) || !button->isVisible()
                        || button->width() <= 0 || button->height() <= 0) {
                        continue;
                    }
                    QAction* action = button->action();
                    if (!action || !action->isVisible()) {
                        continue;
                    }
                    const QString tip = mBar->keyTipForAction(action);
                    if (tip.isEmpty()) {
                        continue;
                    }
                    const QRectF rect = button->mapRectToScene(QRectF(0, 0, button->width(), button->height()));
                    if (!rect.intersects(rowRect) || !rect.intersects(bounds)) {
                        continue;
                    }
                    const QString id = nextId();
                    SARibbon::Core::SARibbonKeyTipItem item;
                    item.id      = id;
                    item.keyTip  = tip;
                    item.anchor  = rect;
                    item.enabled = button->isEnabled() && action->isEnabled() && accessory->isEnabled()
                                   && mBar->isEnabled();
                    item.opensScope = false;
                    item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
                    candidates.append(item);
                    Target target;
                    target.kind        = Target::Kind::ToolButton;
                    target.item        = button;
                    target.action      = action;
                    target.actionBound = true;
                    localTargets.insert(id, target);
                }
            }
        }
    }

    // 4. Quick access buttons, auto-numbered 1-9 in display order.
    if (RibbonQuickAccessBar* qat = mBar->mQuickAccessBar) {
        if (qat->isVisible() && qat->width() > 0 && qat->height() > 0) {
            const QRectF rowRect = qat->mapRectToScene(QRectF(0, 0, qat->width(), qat->height()));
            if (rowRect.intersects(bounds)) {
                for (int i = 0; i < qat->buttonCount(); ++i) {
                    RibbonToolButton* button = qat->buttonAt(i);
                    if (!button || qobject_cast< RibbonColorToolButton* >(button) || !button->isVisible()
                        || button->width() <= 0 || button->height() <= 0) {
                        continue;
                    }
                    QAction* action = button->action();
                    if (action && !action->isVisible()) {
                        continue;
                    }
                    const QRectF rect = button->mapRectToScene(QRectF(0, 0, button->width(), button->height()));
                    if (!rect.intersects(rowRect) || !rect.intersects(bounds)) {
                        continue;
                    }
                    const QString id = nextId();
                    SARibbon::Core::SARibbonKeyTipItem item;
                    item.id           = id;
                    item.autoNumbered = true;
                    item.anchor       = rect;
                    item.enabled      = button->isEnabled() && (!action || action->isEnabled()) && qat->isEnabled()
                                   && mBar->isEnabled();
                    item.opensScope = false;
                    item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::BottomCenterInside;
                    candidates.append(item);
                    Target target;
                    target.kind        = Target::Kind::ToolButton;
                    target.item        = button;
                    target.action      = action;
                    target.actionBound = action != nullptr;
                    localTargets.insert(id, target);
                }
            }
        }
    }

    const SARibbon::Core::SARibbonKeyTipResolveResult resolved = SARibbon::Core::SARibbonKeyTip::resolve(candidates);
    if (reportWarnings) {
        for (const auto& rejection : resolved.rejected) {
            qWarning().noquote() << "RibbonBar: ignored Key Tip" << rejection.keyTip << "for" << rejection.id << "-"
                                 << SARibbon::Core::SARibbonKeyTip::rejectReasonText(rejection.reason);
        }
    }
    result.items = resolved.items;
    for (const auto& item : resolved.items) {
        result.targets.insert(item.id, localTargets.value(item.id));
    }
    return result;
}

RibbonKeyTipController::Collected RibbonKeyTipController::collectCommandScope(RibbonCategory* category,
                                                                              bool reportWarnings) const
{
    Collected result;
    if (!mBar || !mWindow || !category || !category->isVisible() || category->width() <= 0 || category->height() <= 0) {
        return result;
    }
    const QRectF bounds(0, 0, mWindow->width(), mWindow->height());
    const QRectF categoryScene = category->mapRectToScene(QRectF(0, 0, category->width(), category->height()));
    if (!categoryScene.intersects(bounds)) {
        return result;
    }
    QVector< SARibbon::Core::SARibbonKeyTipItem > candidates;
    QHash< QString, Target > localTargets;
    auto nextId = [ &candidates ]() { return QStringLiteral("cmd:%1").arg(candidates.size()); };

    for (int p = 0; p < category->panelCount(); ++p) {
        RibbonPanel* panel = category->panelAt(p);
        if (!panel || !panel->isVisible() || panel->width() <= 0 || panel->height() <= 0) {
            continue;
        }
        for (int i = 0; i < panel->childItemCount(); ++i) {
            RibbonToolButton* button = qobject_cast< RibbonToolButton* >(panel->childItemAt(i));
            if (!button || qobject_cast< RibbonColorToolButton* >(button)) {
                continue;
            }
            QAction* action = button->action();
            if (!action || !action->isVisible()) {
                continue;
            }
            if (!button->isVisible() || button->width() <= 0 || button->height() <= 0) {
                continue;
            }
            const QRectF rect = button->mapRectToScene(QRectF(0, 0, button->width(), button->height()));
            if (!rect.intersects(categoryScene) || !rect.intersects(bounds)) {
                continue;
            }
            const QString tip = mBar->keyTipForAction(action);
            if (tip.isEmpty()) {
                continue;
            }
            const QString id = nextId();
            SARibbon::Core::SARibbonKeyTipItem item;
            item.id      = id;
            item.keyTip  = tip;
            item.anchor  = rect;
            item.enabled = button->isEnabled() && action->isEnabled() && panel->isEnabled() && category->isEnabled()
                           && mBar->isEnabled();
            item.opensScope = false;
            item.placement  = SARibbon::Core::SARibbonKeyTipPlacement::TopCenterInside;
            candidates.append(item);
            Target target;
            target.kind        = Target::Kind::ToolButton;
            target.item        = button;
            target.action      = action;
            target.actionBound = true;
            localTargets.insert(id, target);
        }
    }

    const SARibbon::Core::SARibbonKeyTipResolveResult resolved = SARibbon::Core::SARibbonKeyTip::resolve(candidates);
    if (reportWarnings) {
        for (const auto& rejection : resolved.rejected) {
            qWarning().noquote() << "RibbonBar: ignored Key Tip" << rejection.keyTip << "for" << rejection.id << "-"
                                 << SARibbon::Core::SARibbonKeyTip::rejectReasonText(rejection.reason);
        }
    }
    result.items = resolved.items;
    for (const auto& item : resolved.items) {
        result.targets.insert(item.id, localTargets.value(item.id));
    }
    return result;
}

void RibbonKeyTipController::ensureOverlay()
{
    if (!mBar || !mWindow) {
        return;
    }
    QQuickItem* content = mWindow->contentItem();
    if (!content) {
        return;
    }
    if (mOverlay && mOverlay->parentItem() == content) {
        return;
    }
    if (mOverlay) {
        mOverlay->setParentItem(nullptr);
        mOverlay->deleteLater();
        mOverlay.clear();
    }
    QQmlEngine* engine = qmlEngine(mBar.data());
    if (!engine) {
        if (mBar->window()) {
            engine = qmlEngine(mBar->window());
        }
    }
    if (!engine) {
        qWarning() << "RibbonBar KeyTips: no QML engine reachable for overlay leaf";
        return;
    }
    QQmlComponent component(engine, SARibbonQmlLeafUrls::keyTipOverlayLeaf());
    QObject* obj = component.create(engine->rootContext());
    if (!obj) {
        qWarning().noquote() << "RibbonBar KeyTips: overlay leaf create failed:" << component.errorString();
        return;
    }
    QQuickItem* item = qobject_cast< QQuickItem* >(obj);
    if (!item) {
        obj->deleteLater();
        return;
    }
    item->setParentItem(content);
    item->setParent(content);
    item->setZ(10000);
    item->setVisible(false);
    mOverlay = item;
}

void RibbonKeyTipController::hideOverlay()
{
    if (mOverlay) {
        mOverlay->setVisible(false);
        mOverlay->setProperty("entries", QVariantList());
    }
}

void RibbonKeyTipController::updateOverlay()
{
    if (mState != State::Active || mWaitingForScope || !mBar || !mWindow) {
        hideOverlay();
        return;
    }
    hideToolTips();
    const QVector< SARibbon::Core::SARibbonKeyTipItem >& items = mSession.visibleItems();
    if (items.isEmpty()) {
        hideOverlay();
        return;
    }
    ensureOverlay();
    if (!mOverlay) {
        return;
    }
    const QFont font = RibbonMetrics::instance()->font();
    const QFontMetrics fm(font);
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
    const QRectF bounds(0, 0, mWindow->width(), mWindow->height());
    const QVector< QRectF > rects = SARibbon::Core::SARibbonKeyTipLayout::layout(layoutEntries, bounds);
    QVariantList model;
    model.reserve(items.size());
    for (int i = 0; i < items.size() && i < rects.size(); ++i) {
        const QRectF overlayRect = mOverlay->mapRectFromScene(rects.at(i));
        QVariantMap row;
        row.insert(QStringLiteral("id"), items.at(i).id);
        row.insert(QStringLiteral("x"), overlayRect.x());
        row.insert(QStringLiteral("y"), overlayRect.y());
        row.insert(QStringLiteral("w"), overlayRect.width());
        row.insert(QStringLiteral("h"), overlayRect.height());
        row.insert(QStringLiteral("text"), items.at(i).keyTip);
        row.insert(QStringLiteral("enabled"), items.at(i).enabled && !mRuntimeDisabled.contains(items.at(i).id));
        model.append(row);
    }
    mOverlay->setProperty("entries", model);
    mOverlay->setVisible(!model.isEmpty());
}

void RibbonKeyTipController::setActiveFlag(bool active)
{
    if (mActiveFlag == active) {
        return;
    }
    mActiveFlag = active;
    if (mBar) {
        mBar->setKeyTipsActiveInternal(active);
    }
}

void RibbonKeyTipController::enterRoot(const Collected& root)
{
    mSession.leave();
    mTargets = root.targets;
    mRuntimeDisabled.clear();
    cancelPendingScope();
    if (!mSession.enter(root.items)) {
        exitToOff();
        return;
    }
    mState = State::Active;
    setActiveFlag(true);
    updateOverlay();
}

}
