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
#include <QToolButton>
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
            if (mState != State::Off && window != mTargetWindow) {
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
    mActiveFlag = false;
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

void SARibbonKeyTipController::exitToOff()
{
    mSession.leave();
    mTargets.clear();
    mRuntimeDisabled.clear();
    mState = State::Off;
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

    if (watched == mTopWidget.data() || watched == mTargetWindow.data()) {
        switch (type) {
        case QEvent::Resize:
            if (mState != State::Off) {
                dismiss();
            }
            return false;
        case QEvent::Hide:
        case QEvent::Close:
        case QEvent::WindowDeactivate:
        case QEvent::WindowBlocked:
        case QEvent::WindowActivate:
        case QEvent::ApplicationActivate:
            if (mState != State::Off) {
                dismiss();
            }
            return false;
        case QEvent::WindowStateChange:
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
        if (!pureAlt) {
            return false;
        }
        const Collected root = collectRoot(false);
        if (root.items.isEmpty()) {
            return false;
        }
        if (!canEnterBase() && !(isImeVisible() && canEnterIgnoringIme())) {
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
        if (!isPureAltModifiers(event->modifiers())) {
            return false;
        }
        if (!canEnterBase()) {
            if (isImeVisible() && canEnterIgnoringIme()) {
                const Collected root = collectRoot(false);
                if (!root.items.isEmpty()) {
                    mState = State::AltCancelLatch;
                    return true;
                }
            }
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
            const auto result = mSession.back();
            if (result == SARibbon::Core::SARibbonKeyTipSession::BackResult::Exited || !mSession.isActive()) {
                exitToOff();
            } else {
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
        mState = State::Active;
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
    mBar->setCurrentIndex(index);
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

SARibbonKeyTipController::Collected SARibbonKeyTipController::collectCommandScope(SARibbonCategory* category,
                                                                                  bool reportWarnings) const
{
    Collected result;
    if (!mBar || !category || !topWidget()) {
        return result;
    }
    QWidget* top = topWidget();
    if (!category->isVisibleTo(mBar) || !category->isVisible()) {
        return result;
    }
    const QRect topRect      = top->rect();
    const QRect categoryRect = rectInTop(category);
    if (categoryRect.isEmpty() || !categoryRect.intersects(topRect)) {
        return result;
    }

    QVector< SARibbon::Core::SARibbonKeyTipItem > candidates;
    QHash< QString, Target > localTargets;
    auto nextId = [ &candidates ]() { return QStringLiteral("cmd:%1").arg(candidates.size()); };

    const QList< SARibbonPanel* > panels = category->panelList();
    for (SARibbonPanel* panel : panels) {
        if (!panel || !panel->isVisibleTo(category) || !panel->isVisibleTo(mBar) || category->isPanelCompressed(panel)) {
            continue;
        }
        struct OrderedButton
        {
            SARibbonToolButton* button;
            QPoint topLeftInCategory;
        };
        QVector< OrderedButton > ordered;
        const QList< SARibbonToolButton* > buttons = panel->ribbonToolButtons();
        for (SARibbonToolButton* button : buttons) {
            if (!button) {
                continue;
            }
            ordered.append({ button, button->mapTo(category, QPoint(0, 0)) });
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
        for (const OrderedButton& entry : ordered) {
            SARibbonToolButton* button = entry.button;
            if (qobject_cast< SARibbonColorToolButton* >(button)) {
                continue;
            }
            QAction* action = button->defaultAction();
            if (!action || action->isSeparator() || qobject_cast< QWidgetAction* >(action)) {
                continue;
            }
            if (!button->isVisibleTo(panel) || !button->isVisibleTo(category) || !button->isVisibleTo(mBar)
                || !action->isVisible()) {
                continue;
            }
            const QRect buttonRect = rectInTop(button);
            if (buttonRect.isEmpty() || !buttonRect.intersects(categoryRect) || !buttonRect.intersects(topRect)) {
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

bool SARibbonKeyTipController::canEnterBase() const
{
    if (isImeVisible()) {
        return false;
    }
    return canEnterIgnoringIme();
}

bool SARibbonKeyTipController::isImeVisible() const
{
    QInputMethod* im = QGuiApplication::inputMethod();
    return im && im->isVisible();
}

bool SARibbonKeyTipController::canEnterIgnoringIme() const
{
    if (!mBar || !mBar->isKeyTipsEnabled() || !mBar->isEnabled() || !mBar->isVisible() || mBar->isMinimumMode()) {
        return false;
    }
    QWidget* top    = topWidget();
    QWindow* window = targetWindow();
    if (!top || !window || !top->isVisible() || !window->isVisible() || !top->isEnabled()) {
        return false;
    }
    if (!top->isActiveWindow() || !window->isActive()) {
        return false;
    }
    if (QGuiApplication::focusWindow() != window) {
        return false;
    }
    if (QGuiApplication::modalWindow()) {
        return false;
    }
    if (QApplication::activeModalWidget() || QApplication::activePopupWidget()) {
        return false;
    }
    return true;
}

bool SARibbonKeyTipController::belongsToTargetWindow(QObject* watched) const
{
    if (!watched || !mTopWidget) {
        return false;
    }
    if (QWidget* widget = qobject_cast< QWidget* >(watched)) {
        return widget->window() == mTopWidget.data();
    }
    if (QWindow* window = qobject_cast< QWindow* >(watched)) {
        return window == mTargetWindow.data();
    }
    return false;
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
    QWidget* top = topWidget();
    if (!widget || !top) {
        return QRect();
    }
    return QRect(widget->mapTo(top, QPoint(0, 0)), widget->size());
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
    if (mOverlay && mOverlay->isVisible()) {
        mOverlay->hide();
    }
}

void SARibbonKeyTipController::updateOverlay()
{
    if (mState != State::Active || !mBar) {
        hideOverlay();
        return;
    }
    QWidget* top = topWidget();
    if (!top || !top->isVisible()) {
        dismiss();
        return;
    }
    const QVector< SARibbon::Core::SARibbonKeyTipItem >& items = mSession.visibleItems();
    if (items.isEmpty()) {
        hideOverlay();
        return;
    }
    ensureOverlay(top);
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
    const QVector< QRectF > rects = SARibbon::Core::SARibbonKeyTipLayout::layout(layoutEntries, QRectF(top->rect()));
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
    mState = State::Active;
    setActiveFlag(true);
    updateOverlay();
}
