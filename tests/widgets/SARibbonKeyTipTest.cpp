#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QPointer>
#include <QSignalSpy>
#include <QTimer>
#include <QToolButton>
#include <QVariantList>
#include <QVariantMap>
#include <QWheelEvent>
#include <memory>
#include "SARibbonAccessoryBar.h"
#include "SARibbonApplicationButton.h"
#include "SARibbonBar.h"
#include "SARibbonButtonRow.h"
#include "SARibbonCategory.h"
#include "SARibbonMainWindow.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonStackedWidget.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonToolButton.h"

namespace
{
struct TipFixture
{
    std::unique_ptr< SARibbonMainWindow > window;
    SARibbonBar* bar { nullptr };
    SARibbonCategory* home { nullptr };
    SARibbonCategory* insert { nullptr };
    SARibbonCategory* view { nullptr };
    SARibbonPanel* homePanel { nullptr };
    QAction* save { nullptr };
    QAction* copy { nullptr };
    QAction* paste { nullptr };
    QAction* undo { nullptr };
    QAction* redo { nullptr };
    QAction* help { nullptr };
    QAction* insertAction { nullptr };
    QAction* viewAction { nullptr };
    QLineEdit* editor { nullptr };

    TipFixture()
    {
        window.reset(new SARibbonMainWindow);
        window->resize(1200, 420);
        bar = window->ribbonBar();
        bar->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
        auto* appButton = new SARibbonApplicationButton(window.get());
        appButton->setText(QStringLiteral("File"));
        bar->setApplicationButton(appButton);
        bar->setApplicationButtonKeyTip(QStringLiteral("F"));

        home   = bar->addCategoryPage(QStringLiteral("Home"));
        insert = bar->addCategoryPage(QStringLiteral("Insert"));
        view   = bar->addCategoryPage(QStringLiteral("View"));
        home->setKeyTip(QStringLiteral("H"));
        insert->setKeyTip(QStringLiteral("I"));
        view->setKeyTip(QStringLiteral("V"));

        homePanel = home->addPanel(QStringLiteral("Clipboard"));
        save      = new QAction(QStringLiteral("Save"), window.get());
        save->setObjectName(QStringLiteral("actSave"));
        copy = new QAction(QStringLiteral("Copy"), window.get());
        copy->setObjectName(QStringLiteral("actCopy"));
        copy->setCheckable(true);
        paste = new QAction(QStringLiteral("Paste"), window.get());
        paste->setObjectName(QStringLiteral("actPaste"));
        QMenu* menu = new QMenu(window.get());
        menu->addAction(QStringLiteral("Item"));
        paste->setMenu(menu);

        homePanel->addLargeAction(save);
        homePanel->addSmallAction(copy);
        homePanel->addLargeAction(paste, QToolButton::InstantPopup);
        QVERIFY(bar->setActionKeyTip(save, QStringLiteral("S")));
        QVERIFY(bar->setActionKeyTip(copy, QStringLiteral("C")));
        QVERIFY(bar->setActionKeyTip(paste, QStringLiteral("P")));

        QAction* qatUndo = new QAction(QStringLiteral("Undo"), window.get());
        qatUndo->setObjectName(QStringLiteral("actUndo"));
        QAction* qatRedo = new QAction(QStringLiteral("Redo"), window.get());
        qatRedo->setObjectName(QStringLiteral("actRedo"));
        qatRedo->setEnabled(false);
        bar->quickAccessBar()->addAction(save);
        bar->quickAccessBar()->addAction(qatUndo);
        bar->quickAccessBar()->addAction(qatRedo);
        undo = qatUndo;
        redo = qatRedo;

        help = new QAction(QStringLiteral("Help"), window.get());
        help->setObjectName(QStringLiteral("actHelp"));
        bar->accessoryBar()->addAction(help);
        QVERIFY(bar->setActionKeyTip(help, QStringLiteral("A")));

        SARibbonPanel* insertPanel = insert->addPanel(QStringLiteral("Insert"));
        insertAction               = new QAction(QStringLiteral("Picture"), window.get());
        insertAction->setObjectName(QStringLiteral("actPicture"));
        insertPanel->addLargeAction(insertAction);
        QVERIFY(bar->setActionKeyTip(insertAction, QStringLiteral("P")));

        SARibbonPanel* viewPanel = view->addPanel(QStringLiteral("View"));
        viewAction               = new QAction(QStringLiteral("Zoom"), window.get());
        viewAction->setObjectName(QStringLiteral("actZoom"));
        viewPanel->addLargeAction(viewAction);
        QVERIFY(bar->setActionKeyTip(viewAction, QStringLiteral("Z")));

        editor = new QLineEdit(window.get());
        window->setCentralWidget(editor);
        window->show();
        window->activateWindow();
        QTest::qWait(30);
        QCoreApplication::processEvents();
    }

    ~TipFixture()
    {
        window.reset();
        QCoreApplication::processEvents();
    }

    QWidget* overlay() const
    {
        return window->findChild< QWidget* >(QStringLiteral("SARibbonKeyTipOverlay"));
    }

    QVariantList model() const
    {
        QWidget* o = overlay();
        return o ? o->property("keyTipModel").toList() : QVariantList();
    }

    QStringList texts() const
    {
        QStringList out;
        for (const QVariant& v : model()) {
            out.append(v.toMap().value(QStringLiteral("text")).toString());
        }
        return out;
    }

    bool modelEnabled(const QString& text) const
    {
        for (const QVariant& v : model()) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("text")).toString() == text) {
                return m.value(QStringLiteral("enabled")).toBool();
            }
        }
        return false;
    }

    QVariantMap modelForText(const QString& text) const
    {
        for (const QVariant& v : model()) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("text")).toString() == text) {
                return m;
            }
        }
        return QVariantMap();
    }

    QRectF badgeRect(const QString& text) const
    {
        const QVariantMap m = modelForText(text);
        if (m.isEmpty()) {
            return QRectF();
        }
        return QRectF(m.value("x").toDouble(), m.value("y").toDouble(), m.value("w").toDouble(), m.value("h").toDouble());
    }

    void pressAlt()
    {
        QTest::keyPress(window.get(), Qt::Key_Alt);
        QCoreApplication::processEvents();
    }

    void releaseAlt()
    {
        QTest::keyRelease(window.get(), Qt::Key_Alt);
        QCoreApplication::processEvents();
    }

    void typeKey(int key, Qt::KeyboardModifiers mods = Qt::NoModifier)
    {
        QTest::keyClick(window.get(), static_cast< Qt::Key >(key), mods);
        QCoreApplication::processEvents();
    }

    QWidget* keyTarget() const
    {
        QWidget* target = QApplication::focusWidget();
        return target ? target : window.get();
    }

    void pressAltFocus()
    {
        QTest::keyPress(keyTarget(), Qt::Key_Alt);
        QCoreApplication::processEvents();
    }

    void releaseAltFocus()
    {
        QTest::keyRelease(keyTarget(), Qt::Key_Alt);
        QCoreApplication::processEvents();
    }

    void typeKeyToFocus(int key, Qt::KeyboardModifiers mods = Qt::NoModifier)
    {
        QTest::keyClick(keyTarget(), static_cast< Qt::Key >(key), mods);
        QCoreApplication::processEvents();
    }

    void enterKeyTips()
    {
        pressAltFocus();
        releaseAltFocus();
    }
};

bool sendKey(QWidget* target, QEvent::Type type, int key, const QString& text, Qt::KeyboardModifiers mods)
{
    QKeyEvent event(type, key, mods, text);
    return QApplication::sendEvent(target, &event);
}
}  // namespace

class SARibbonKeyTipTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void apiNormalizationAndStorage();
    void rootLayerShowsOnAltRelease();
    void rootGeometryAndRelativePlacement();
    void tabScopeAndEsc();
    void directEntryAndAltCancel();
    void disabledAndCheckable();
    void editorFocusStaysAndNoLeak();
    void menuOpensWithoutTriggeringMainAction();
    void shortcutsAndAltCollision();
    void prefixBackspaceAndBack();
    void mouseWheelAndLifecycle();
    void dynamicVisibilityAndRealtimeDisable();
    void conflictResolutionWarnsAndKeepsFirst();
    void featureToggleAndEmptyRoot();
    void multiWindowIsolation();
    void autoRepeatSuppression();
    void applicationButtonAndActionChain();
    void realtimeHiddenTargetAndOtherKeyExit();
    void pendingDirectRequiresAlt();
    void minimumModeRootAndPreview();
    void minimumModeFocusLossCollapsesPreview();
    void minimumModeModeChangeAndDisabledTab();
    void hiddenCategoriesKeepRootKeyTips();
    void embeddedButtonRowCommandTips();
    void windowButtonBarRootKeyTip();
    void minimumModeMenuCommand();
    void minimumModeExternalPopupTakeover();
    void minimumModeAnimationPreview();
};

void SARibbonKeyTipTest::apiNormalizationAndStorage()
{
    SARibbonCategory category;
    QSignalSpy tipSpy(&category, &SARibbonCategory::keyTipChanged);
    category.setKeyTip(QStringLiteral("  h1 "));
    QCOMPARE(category.keyTip(), QStringLiteral("H1"));
    QCOMPARE(tipSpy.count(), 1);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("invalid Key Tip")));
    category.setKeyTip(QStringLiteral("AB C"));
    QCOMPARE(category.keyTip(), QStringLiteral("H1"));
    category.setKeyTip(QStringLiteral("   "));
    QVERIFY(category.keyTip().isEmpty());
    QCOMPARE(tipSpy.count(), 2);

    SARibbonBar bar;
    bar.setApplicationButtonKeyTip(QStringLiteral(" f "));
    QCOMPARE(bar.applicationButtonKeyTip(), QStringLiteral("F"));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("invalid Key Tip")));
    bar.setApplicationButtonKeyTip(QStringLiteral("F-"));
    QCOMPARE(bar.applicationButtonKeyTip(), QStringLiteral("F"));
    QAction action;
    QVERIFY(bar.setActionKeyTip(&action, QStringLiteral("s")));
    QVERIFY(!action.property("keyTip").isValid());
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("invalid Key Tip")));
    QVERIFY(!bar.setActionKeyTip(&action, QStringLiteral("ABCD")));
    QVERIFY(bar.setActionKeyTip(&action, QString()));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("action is null")));
    QVERIFY(!bar.setActionKeyTip(nullptr, QStringLiteral("X")));
}

void SARibbonKeyTipTest::rootLayerShowsOnAltRelease()
{
    TipFixture f;
    QVERIFY(f.bar->isKeyTipsEnabled());
    QVERIFY(!f.bar->isKeyTipsActive());

    f.pressAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QWidget* overlay = f.overlay();
    QVERIFY(overlay);
    QVERIFY(overlay->isVisible());
    QVERIFY(overlay->testAttribute(Qt::WA_TransparentForMouseEvents));
    QCOMPARE(overlay->focusPolicy(), Qt::NoFocus);
    QCOMPARE(overlay->parentWidget(), f.window.get());
    QCOMPARE(overlay->objectName(), QStringLiteral("SARibbonKeyTipOverlay"));

    const QStringList expected = { QStringLiteral("F"), QStringLiteral("H"), QStringLiteral("I"), QStringLiteral("V"),
                                   QStringLiteral("A"), QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3") };
    const QStringList actual   = f.texts();
    QCOMPARE(actual.size(), expected.size());
    for (const QString& t : expected) {
        QVERIFY2(actual.contains(t), qPrintable(QStringLiteral("missing root tip %1 in %2").arg(t, actual.join(","))));
    }
    QVERIFY(!f.modelEnabled(QStringLiteral("3")));
    QVERIFY(f.modelEnabled(QStringLiteral("1")));

    // Badge rects stay inside the window and below their targets.
    QAction* appAction = f.save;
    Q_UNUSED(appAction)
    for (const QVariant& v : f.model()) {
        const QVariantMap m = v.toMap();
        const QRectF r(m.value("x").toDouble(), m.value("y").toDouble(), m.value("w").toDouble(), m.value("h").toDouble());
        QVERIFY(QRectF(f.window->rect()).contains(r));
    }

    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Alt);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::tabScopeAndEsc()
{
    TipFixture f;
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->currentIndex(), 0);
    const QStringList commandTips = f.texts();
    QCOMPARE(commandTips.size(), 3);
    QVERIFY(commandTips.contains(QStringLiteral("S")));
    QVERIFY(commandTips.contains(QStringLiteral("C")));
    QVERIFY(commandTips.contains(QStringLiteral("P")));

    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.texts().contains(QStringLiteral("H")));
    QVERIFY(f.texts().contains(QStringLiteral("1")));
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::rootGeometryAndRelativePlacement()
{
    TipFixture f;
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());

    auto checkInsideTarget = [ & ](const QString& text, QWidget* target, bool rootPlacement) {
        const QRectF badge = f.badgeRect(text);
        QVERIFY2(badge.isValid(), qPrintable(text));
        const QRect targetInWindow(target->mapTo(f.window.get(), QPoint(0, 0)), target->size());
        const QRectF anchor(targetInWindow);
        QVERIFY2(qAbs(badge.center().x() - anchor.center().x()) < 1.5,
                 qPrintable(QStringLiteral("badge %1 not centred on target").arg(text)));
        if (rootPlacement) {
            QVERIFY2(qAbs(badge.bottom() - (anchor.bottom() - 2.0)) < 1.5,
                     qPrintable(QStringLiteral("root badge %1 not bottom-inside").arg(text)));
        } else {
            QVERIFY2(qAbs(badge.top() - (anchor.top() + 2.0)) < 1.5,
                     qPrintable(QStringLiteral("command badge %1 not top-inside").arg(text)));
        }
        QVERIFY(QRectF(f.window->rect()).contains(badge));
    };

    checkInsideTarget(QStringLiteral("F"), f.bar->applicationButton(), true);
    QTabBar* tabBar     = f.bar->ribbonTabBar();
    const QRect tabRect = tabBar->tabRect(0);
    const QRect tabWindow(tabBar->mapTo(f.window.get(), tabRect.topLeft()), tabRect.size());
    const QRectF tabBadge = f.badgeRect(QStringLiteral("H"));
    QVERIFY(qAbs(tabBadge.center().x() - QRectF(tabWindow).center().x()) < 1.5);
    QVERIFY(qAbs(tabBadge.bottom() - (QRectF(tabWindow).bottom() - 2.0)) < 1.5);

    SARibbonToolButton* saveButton = qobject_cast< SARibbonToolButton* >(f.bar->quickAccessBar()->widgetForAction(f.save));
    QVERIFY(saveButton);
    checkInsideTarget(QStringLiteral("1"), saveButton, true);

    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    for (const QString& tip : { QStringLiteral("S"), QStringLiteral("C"), QStringLiteral("P") }) {
        QAction* action = tip == QStringLiteral("S") ? f.save : (tip == QStringLiteral("C") ? f.copy : f.paste);
        QWidget* target = f.homePanel->actionToRibbonToolButton(action);
        QVERIFY(target);
        checkInsideTarget(tip, target, false);
    }
}

void SARibbonKeyTipTest::directEntryAndAltCancel()
{
    TipFixture f;
    QSignalSpy saveSpy(f.save, &QAction::triggered);
    f.pressAlt();
    f.typeKey(Qt::Key_I, Qt::AltModifier);
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->currentIndex(), 1);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("P") }));
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_P);
    QCOMPARE(saveSpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Direct Alt+1 triggers the QAT command without waiting for release.
    QSignalSpy qatSpy(f.save, &QAction::triggered);
    f.pressAlt();
    f.typeKey(Qt::Key_1, Qt::AltModifier);
    QCOMPARE(qatSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());

    // Direct Alt+H into home then release Alt, then S triggers Save once.
    f.pressAlt();
    f.typeKey(Qt::Key_H, Qt::AltModifier);
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_S);
    QCOMPARE(qatSpy.count(), 2);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::disabledAndCheckable()
{
    TipFixture f;
    QSignalSpy copySpy(f.copy, &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    // QAT redo is disabled but still numbered "3".
    f.typeKey(Qt::Key_3);
    QVERIFY(f.bar->isKeyTipsActive());
    // Home -> toggle checkable copy once.
    f.typeKey(Qt::Key_H);
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 1);
    QVERIFY(f.copy->isChecked());
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::editorFocusStaysAndNoLeak()
{
    TipFixture f;
    f.window->activateWindow();
    f.editor->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), f.editor);
    f.editor->setText(QStringLiteral("keep"));
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(QApplication::focusWidget(), f.editor);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QCOMPARE(QApplication::focusWidget(), f.editor);
    QCOMPARE(f.editor->text(), QStringLiteral("keep"));
}

void SARibbonKeyTipTest::menuOpensWithoutTriggeringMainAction()
{
    TipFixture f;
    QSignalSpy pasteSpy(f.paste, &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.paste->menu());
    SARibbonToolButton* pasteButton = f.homePanel->actionToRibbonToolButton(f.paste);
    QVERIFY(pasteButton);
    bool sawPopup = false;
    QTimer::singleShot(0, [ &sawPopup ]() {
        if (QWidget* popup = QApplication::activePopupWidget()) {
            sawPopup = true;
            popup->close();
        }
    });
    f.typeKey(Qt::Key_P);
    QCOMPARE(pasteSpy.count(), 0);
    QVERIFY(sawPopup);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY(QApplication::activePopupWidget() == nullptr);

    // An already-open menu is a blocking popup and must not let Alt enter Key Tips.
    f.paste->menu()->popup(f.window->mapToGlobal(QPoint(20, 20)));
    QTRY_VERIFY(QApplication::activePopupWidget() != nullptr);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.paste->menu()->close();
    QTRY_VERIFY(QApplication::activePopupWidget() == nullptr);
    f.window->activateWindow();
    QApplication::setActiveWindow(f.window.get());
    QTest::qWait(20);
    QCoreApplication::processEvents();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::shortcutsAndAltCollision()
{
    TipFixture f;
    QSignalSpy saveSpy(f.save, &QAction::triggered);
    f.save->setShortcut(QKeySequence(QStringLiteral("Ctrl+S")));

    QTest::keyClick(f.window.get(), Qt::Key_S, Qt::ControlModifier);
    QCoreApplication::processEvents();
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    QAction collide(QStringLiteral("Collide"));
    collide.setShortcut(QKeySequence(QStringLiteral("Alt+H")));
    f.window->addAction(&collide);
    QSignalSpy collideSpy(&collide, &QAction::triggered);
    f.pressAlt();
    f.typeKey(Qt::Key_H, Qt::AltModifier);
    f.releaseAlt();
    QCOMPARE(collideSpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());

    QTest::keyClick(f.window.get(), Qt::Key_S, Qt::ControlModifier);
    QCoreApplication::processEvents();
    QCOMPARE(saveSpy.count(), 2);
    QVERIFY(!f.bar->isKeyTipsActive());

    QAction altQ(QStringLiteral("AltQ"));
    altQ.setShortcut(QKeySequence(QStringLiteral("Alt+Q")));
    f.window->addAction(&altQ);
    QSignalSpy altQSpy(&altQ, &QAction::triggered);
    f.pressAlt();
    QTest::keyClick(f.window.get(), Qt::Key_Q, Qt::AltModifier);
    QCoreApplication::processEvents();
    QCOMPARE(altQSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
}

void SARibbonKeyTipTest::prefixBackspaceAndBack()
{
    TipFixture f;
    SARibbonPanel* viewPanel = f.view->panelByIndex(0);
    QVERIFY(viewPanel);
    QVERIFY(f.bar->setActionKeyTip(f.viewAction, QStringLiteral("ZXA")));
    QSignalSpy viewSpy(f.viewAction, &QAction::triggered);

    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_V);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("ZXA") }));
    f.typeKey(Qt::Key_Z);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("ZXA") }));
    f.typeKey(Qt::Key_X);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("ZXA") }));
    QCOMPARE(viewSpy.count(), 0);
    f.typeKey(Qt::Key_Q);  // invalid: stays in layer and keeps prefix
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("ZXA") }));
    f.typeKey(Qt::Key_Backspace);
    f.typeKey(Qt::Key_Backspace);
    QCOMPARE(viewSpy.count(), 0);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("ZXA") }));

    f.typeKey(Qt::Key_Z);
    f.typeKey(Qt::Key_X);
    f.typeKey(Qt::Key_A);
    QCOMPARE(viewSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Esc clears a prefix first, then pops the scope, then exits root.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_V);
    f.typeKey(Qt::Key_Z);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("ZXA") }));
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.texts().contains(QStringLiteral("V")));
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::mouseWheelAndLifecycle()
{
    TipFixture f;
    auto enter = [ & ]() {
        f.pressAlt();
        f.releaseAlt();
        QVERIFY(f.bar->isKeyTipsActive());
    };

    enter();
    QTest::mouseClick(f.editor, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());

    enter();
    const QPointF localPos(10, 10);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QWheelEvent wheel(localPos,
                      f.editor->mapToGlobal(localPos.toPoint()),
                      QPoint(),
                      QPoint(0, -120),
                      Qt::NoButton,
                      Qt::NoModifier,
                      Qt::NoScrollPhase,
                      false);
#else
    QWheelEvent wheel(localPos,
                      f.editor->mapToGlobal(localPos.toPoint()),
                      QPoint(),
                      QPoint(0, -120),
                      -120,
                      Qt::Vertical,
                      Qt::NoButton,
                      Qt::NoModifier);
#endif
    QApplication::sendEvent(f.editor, &wheel);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());

    enter();
    f.window->resize(f.window->size() + QSize(40, 20));
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());

    f.window->resize(1200, 420);
    QCoreApplication::processEvents();
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    enter();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->setMinimumMode(false);
    QCoreApplication::processEvents();
    enter();
    f.window->hide();
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
    f.window->show();
    f.window->activateWindow();
    QApplication::setActiveWindow(f.window.get());
    QTest::qWait(50);
    QCoreApplication::processEvents();
    enter();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
}

void SARibbonKeyTipTest::dynamicVisibilityAndRealtimeDisable()
{
    TipFixture f;
    QSignalSpy copySpy(f.copy, &QAction::triggered);
    f.copy->setVisible(false);
    QCoreApplication::processEvents();
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.texts().contains(QStringLiteral("C")));
    QVERIFY(f.texts().contains(QStringLiteral("S")));
    f.typeKey(Qt::Key_Escape);
    f.typeKey(Qt::Key_Escape);
    f.copy->setVisible(true);
    QCoreApplication::processEvents();

    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QVERIFY(f.modelEnabled(QStringLiteral("C")));
    f.copy->setEnabled(false);
    QCoreApplication::processEvents();
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.modelEnabled(QStringLiteral("C")));
    f.copy->setEnabled(true);
    QCoreApplication::processEvents();
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::conflictResolutionWarnsAndKeepsFirst()
{
    TipFixture f;
    SARibbonPanel* viewPanel = f.view->panelByIndex(0);
    QAction* second          = new QAction(QStringLiteral("Second"), f.window.get());
    viewPanel->addLargeAction(second);
    QVERIFY(f.bar->setActionKeyTip(second, QStringLiteral("Z")));
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("ignored Key Tip Z")));
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_V);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.texts().size(), 1);
    QCOMPARE(f.texts().first(), QStringLiteral("Z"));
    QSignalSpy firstSpy(f.viewAction, &QAction::triggered);
    QSignalSpy secondSpy(second, &QAction::triggered);
    f.typeKey(Qt::Key_Z);
    QCOMPARE(firstSpy.count(), 1);
    QCOMPARE(secondSpy.count(), 0);
}

void SARibbonKeyTipTest::featureToggleAndEmptyRoot()
{
    TipFixture f;
    QSignalSpy enabledSpy(f.bar, &SARibbonBar::keyTipsEnabledChanged);
    QSignalSpy activeSpy(f.bar, &SARibbonBar::keyTipsActiveChanged);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(activeSpy.count() >= 1);
    f.bar->setKeyTipsEnabled(false);
    QVERIFY(!f.bar->isKeyTipsEnabled());
    QVERIFY(!f.bar->isKeyTipsActive());
    QCOMPARE(enabledSpy.count(), 1);
    const bool activeAfterDisable = f.bar->isKeyTipsActive();
    f.pressAlt();
    f.releaseAlt();
    QCOMPARE(f.bar->isKeyTipsActive(), activeAfterDisable);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->setKeyTipsEnabled(true);
    QCOMPARE(enabledSpy.count(), 2);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);

    // Removing every root tip leaves Alt completely untouched.
    f.bar->setKeyTipsEnabled(true);
    f.bar->setApplicationButtonKeyTip(QString());
    f.home->setKeyTip(QString());
    f.insert->setKeyTip(QString());
    f.view->setKeyTip(QString());
    QVERIFY(f.bar->setActionKeyTip(f.help, QString()));
    // Clear QAT entries by hiding their actions.
    f.save->setVisible(false);
    f.undo->setVisible(false);
    f.redo->setVisible(false);
    QCoreApplication::processEvents();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::multiWindowIsolation()
{
    TipFixture f;
    QWidget other;
    other.resize(360, 160);
    SARibbonBar* otherBar = new SARibbonBar(&other);
    other.resize(360, 260);
    SARibbonCategory* page = otherBar->addCategoryPage(QStringLiteral("Other"));
    page->setKeyTip(QStringLiteral("O"));
    other.show();
    f.window->activateWindow();
    QTest::qWait(30);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!otherBar->isKeyTipsActive());

    // Key events aimed at the other top-level must not drive the first bar.
    QTest::keyClick(&other, Qt::Key_O);
    QCoreApplication::processEvents();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!otherBar->isKeyTipsActive());

    other.activateWindow();
    QApplication::setActiveWindow(&other);
    QTest::qWait(30);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    otherBar->setFocus();
    QCoreApplication::processEvents();
    QTest::keyPress(&other, Qt::Key_Alt);
    QTest::keyRelease(&other, Qt::Key_Alt);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::autoRepeatSuppression()
{
    TipFixture f;
    f.window->activateWindow();
    f.editor->setFocus();
    f.editor->setText(QStringLiteral("abc"));
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), f.editor);
    QSignalSpy saveSpy(f.save, &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QTest::keyPress(f.editor, Qt::Key_S);
    QCoreApplication::processEvents();
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QCOMPARE(QApplication::focusWidget(), f.editor);
    QCOMPARE(f.editor->text(), QStringLiteral("abc"));

    QKeyEvent repeat(QEvent::KeyPress, Qt::Key_S, Qt::NoModifier, QStringLiteral("s"), true);
    QApplication::sendEvent(f.editor, &repeat);
    QKeyEvent release(QEvent::KeyRelease, Qt::Key_S, Qt::NoModifier, QStringLiteral("s"));
    QApplication::sendEvent(f.editor, &release);
    QCoreApplication::processEvents();
    QCOMPARE(f.editor->text(), QStringLiteral("abc"));
    QCOMPARE(saveSpy.count(), 1);
}

void SARibbonKeyTipTest::applicationButtonAndActionChain()
{
    TipFixture f;
    QSignalSpy appSpy(f.bar, &SARibbonBar::applicationButtonClicked);
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_F);
    QCOMPARE(appSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    QSignalSpy actionSpy(f.save, &QAction::triggered);
    QSignalSpy panelSpy(f.homePanel, &SARibbonPanel::actionTriggered);
    QSignalSpy categorySpy(f.home, &SARibbonCategory::actionTriggered);
    QSignalSpy barSpy(f.bar, &SARibbonBar::actionTriggered);
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    f.typeKey(Qt::Key_S);
    QCOMPARE(actionSpy.count(), 1);
    QCOMPARE(panelSpy.count(), 1);
    QCOMPARE(categorySpy.count(), 1);
    QCOMPARE(barSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::realtimeHiddenTargetAndOtherKeyExit()
{
    TipFixture f;
    QSignalSpy copySpy(f.copy, &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    f.copy->setVisible(false);
    QCoreApplication::processEvents();
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QTest::keyClick(f.window.get(), Qt::Key_Tab);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

void SARibbonKeyTipTest::pendingDirectRequiresAlt()
{
    TipFixture f;
    QSignalSpy saveSpy(f.save, &QAction::triggered);
    f.pressAlt();
    // A non-Alt key while Pending must cancel instead of being treated as a tip.
    QTest::keyClick(f.window.get(), Qt::Key_S, Qt::NoModifier);
    QCoreApplication::processEvents();
    QCOMPARE(saveSpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());

    // The normal Alt release path still shows the root badges.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::minimumModeRootAndPreview()
{
    TipFixture f;
    SARibbonStackedWidget* stack = f.bar->ribbonStackedWidget();
    QVERIFY(stack);

    // A command row embedded in the panel contributes a two-letter command.
    SARibbonButtonRow* row = new SARibbonButtonRow(f.homePanel);
    row->setObjectName(QStringLiteral("testKeyTipRow"));
    QAction* format = new QAction(QStringLiteral("Format Painter"), f.window.get());
    format->setObjectName(QStringLiteral("actFormatPainter"));
    row->addAction(format);
    QVERIFY(f.bar->setActionKeyTip(format, QStringLiteral("FP")));
    f.homePanel->addWidget(row, SARibbonPanelItem::Medium);
    QCoreApplication::processEvents();
    SARibbonToolButton* formatButton = qobject_cast< SARibbonToolButton* >(row->widgetForAction(format));
    QVERIFY(formatButton);
    QVERIFY(formatButton->isVisible());

    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(stack->isPopupMode());
    QVERIFY(!stack->isVisible());
    QVERIFY(!f.bar->isKeyTipsActive());

    // Alt in minimum mode shows the root layer over the main window.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QWidget* overlay = f.overlay();
    QVERIFY(overlay);
    QVERIFY(overlay->isVisible());
    QCOMPARE(overlay->parentWidget(), static_cast< QWidget* >(f.window.get()));
    const QStringList rootTips = f.texts();
    for (const QString& tip : { QStringLiteral("F"),
                                QStringLiteral("H"),
                                QStringLiteral("I"),
                                QStringLiteral("V"),
                                QStringLiteral("A"),
                                QStringLiteral("1"),
                                QStringLiteral("2"),
                                QStringLiteral("3") }) {
        QVERIFY2(rootTips.contains(tip), qPrintable(QStringLiteral("missing root tip %1 in %2").arg(tip, rootTips.join(","))));
    }
    QVERIFY(!f.modelEnabled(QStringLiteral("3")));

    // Re-selecting the current tab opens the non-modal popup preview and moves
    // both the command badges and the active popup ownership to Key Tips.
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QCOMPARE(f.bar->currentIndex(), 0);
    QVERIFY(stack->isVisible());
    QCOMPARE(stack->currentWidget(), static_cast< QWidget* >(f.home));
    QVERIFY(overlay->isVisible());
    QCOMPARE(overlay->parentWidget(), static_cast< QWidget* >(stack));
    QCOMPARE(overlay->geometry(), stack->rect());
    const QStringList homeTips = f.texts();
    QCOMPARE(homeTips.size(), 4);
    for (const QString& tip : { QStringLiteral("S"), QStringLiteral("C"), QStringLiteral("P"), QStringLiteral("FP") }) {
        QVERIFY2(homeTips.contains(tip), qPrintable(QStringLiteral("missing home tip %1 in %2").arg(tip, homeTips.join(","))));
    }
    QVERIFY(formatButton->isVisible());
    const QRect formatAnchor(formatButton->mapTo(stack, QPoint(0, 0)), formatButton->size());
    const QRectF formatBadge = f.badgeRect(QStringLiteral("FP"));
    QVERIFY(formatBadge.isValid());
    QVERIFY(qAbs(formatBadge.center().x() - QRectF(formatAnchor).center().x()) < 1.5);
    QVERIFY(qAbs(formatBadge.top() - (QRectF(formatAnchor).top() + 2.0)) < 1.5);
    for (const QVariant& v : f.model()) {
        const QVariantMap m = v.toMap();
        const QRectF r(m.value("x").toDouble(), m.value("y").toDouble(), m.value("w").toDouble(), m.value("h").toDouble());
        QVERIFY(QRectF(stack->rect()).contains(r));
    }

    // The embedded row button is a normal two-letter command in the preview.
    QSignalSpy formatSpy(format, &QAction::triggered);
    format->setEnabled(false);
    QCoreApplication::processEvents();
    f.typeKeyToFocus(Qt::Key_F);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("FP") }));
    QVERIFY(stack->isVisible());
    // A disabled exact hit keeps the layer and prefix alive and marks the badge disabled.
    f.typeKeyToFocus(Qt::Key_P);
    QCOMPARE(formatSpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(stack->isVisible());
    QVERIFY(!f.modelEnabled(QStringLiteral("FP")));
    format->setEnabled(true);
    QCoreApplication::processEvents();
    f.typeKeyToFocus(Qt::Key_P);
    QCOMPARE(formatSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
    QVERIFY(!overlay->isVisible());
    QTRY_VERIFY(QApplication::activePopupWidget() == nullptr);
    QVERIFY(f.window->isActiveWindow());
    QVERIFY(QApplication::focusWidget());
    QCOMPARE(QApplication::focusWidget()->window(), static_cast< QWidget* >(f.window.get()));

    // Esc pops the command scope: the popup collapses, root returns to the main window.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(stack->isVisible());
    QCOMPARE(overlay->parentWidget(), static_cast< QWidget* >(stack));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
    QVERIFY(overlay->isVisible());
    QCOMPARE(overlay->parentWidget(), static_cast< QWidget* >(f.window.get()));
    const QStringList backAtRoot = f.texts();
    QVERIFY(backAtRoot.contains(QStringLiteral("H")));
    QVERIFY(backAtRoot.contains(QStringLiteral("1")));
    QVERIFY(!backAtRoot.contains(QStringLiteral("S")));
    QVERIFY(QApplication::focusWidget());
    QCOMPARE(QApplication::focusWidget()->window(), static_cast< QWidget* >(f.window.get()));

    // Switching to another tab from the root layer opens that tab's preview scope.
    f.typeKeyToFocus(Qt::Key_I);
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->currentIndex(), 1);
    QVERIFY(stack->isVisible());
    QVERIFY(overlay->isVisible());
    QCOMPARE(overlay->parentWidget(), static_cast< QWidget* >(stack));
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("P") }));

    // Esc twice exits the whole session without leaving minimum mode.
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    QCOMPARE(overlay->parentWidget(), static_cast< QWidget* >(f.window.get()));
    QVERIFY(f.texts().contains(QStringLiteral("H")));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!overlay->isVisible());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());

    // Alt cancels an active preview as well.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(stack->isVisible());
    f.pressAltFocus();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!overlay->isVisible());
    f.releaseAltFocus();
    QVERIFY(!f.bar->isKeyTipsActive());

    // A mouse press dismisses the preview and collapses it.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(stack->isVisible());
    QTest::mouseClick(stack, Qt::LeftButton, Qt::NoModifier, QPoint(8, 8));
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!overlay->isVisible());

    // An externally hidden popup (e.g. the platform closing it) also ends the session.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(stack->isVisible());
    stack->hide();
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
    QVERIFY(!overlay->isVisible());
}

void SARibbonKeyTipTest::minimumModeFocusLossCollapsesPreview()
{
    TipFixture f;
    SARibbonStackedWidget* stack = f.bar->ribbonStackedWidget();
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(stack->isVisible());

    // Switching to another top-level window must dismiss and collapse, and must
    // not steal activation back to the ribbon window.
    QWidget other;
    other.resize(320, 180);
    other.show();
    other.activateWindow();
    QApplication::setActiveWindow(&other);
    QTest::qWait(30);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
    QVERIFY(!f.overlay()->isVisible());

    other.close();
    QCoreApplication::processEvents();
}

void SARibbonKeyTipTest::minimumModeModeChangeAndDisabledTab()
{
    TipFixture f;
    SARibbonStackedWidget* stack = f.bar->ribbonStackedWidget();

    // Switching into minimum mode from an active normal-mode session still cancels.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());

    // A disabled tab stays in the root layer and does not open a preview.
    SARibbonTabBar* tabBar = f.bar->ribbonTabBar();
    QVERIFY(tabBar);
    tabBar->setTabEnabled(1, false);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.modelEnabled(QStringLiteral("I")));
    f.typeKeyToFocus(Qt::Key_I);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    QVERIFY(f.texts().contains(QStringLiteral("H")));
    QVERIFY(!f.texts().contains(QStringLiteral("P")));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());

    // After re-enabling, a fresh session reaches the tab's command scope.
    tabBar->setTabEnabled(1, true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_I);
    QVERIFY(stack->isVisible());
    QCOMPARE(f.bar->currentIndex(), 1);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("P") }));

    // Programmatic leave-minimum while a preview is open cancels cleanly.
    f.bar->setMinimumMode(false);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isMinimumMode());
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
    QVERIFY(stack->isVisible());
    QVERIFY(!stack->isPopupMode());

    // The normal inline mode still provides its command layer.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.texts().contains(QStringLiteral("S")));
    f.typeKeyToFocus(Qt::Key_Escape);
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Leaving minimum mode while only the root layer is active (no preview popup)
    // cancels Key Tips and hides the badges as well.
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    f.bar->setMinimumMode(false);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isMinimumMode());
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

void SARibbonKeyTipTest::hiddenCategoriesKeepRootKeyTips()
{
    TipFixture f;
    SARibbonStackedWidget* stack = f.bar->ribbonStackedWidget();

    // Hiding one category removes only its tab tip; the other root candidates stay.
    f.bar->hideCategory(f.insert);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isCategoryVisible(f.insert));
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    const QStringList partial = f.texts();
    QVERIFY(partial.contains(QStringLiteral("H")));
    QVERIFY(partial.contains(QStringLiteral("V")));
    QVERIFY(!partial.contains(QStringLiteral("I")));
    QVERIFY(partial.contains(QStringLiteral("F")));
    QVERIFY(partial.contains(QStringLiteral("A")));
    QVERIFY(partial.contains(QStringLiteral("1")));
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(stack->isVisible());
    QVERIFY(f.texts().contains(QStringLiteral("S")));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Batch-hide the remaining categories in normal mode, then enter minimum mode:
    // the non-tab root candidates still work.
    f.bar->setMinimumMode(false);
    QCoreApplication::processEvents();
    f.bar->setCategoriesVisible({ f.home, f.view }, false);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isCategoryVisible(f.home));
    QVERIFY(!f.bar->isCategoryVisible(f.view));
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    const QStringList allHidden = f.texts();
    QVERIFY(allHidden.contains(QStringLiteral("F")));
    QVERIFY(allHidden.contains(QStringLiteral("A")));
    QVERIFY(allHidden.contains(QStringLiteral("1")));
    QVERIFY(!allHidden.contains(QStringLiteral("H")));
    QVERIFY(!allHidden.contains(QStringLiteral("I")));
    QVERIFY(!allHidden.contains(QStringLiteral("V")));
    QSignalSpy saveSpy(f.save, &QAction::triggered);
    f.typeKeyToFocus(Qt::Key_1);
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());

    // Restoring tabs in normal mode makes the tab tips available again.
    f.bar->setMinimumMode(false);
    QCoreApplication::processEvents();
    f.bar->setCategoriesVisible({ f.home, f.insert, f.view }, true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    const QStringList restored = f.texts();
    QVERIFY(restored.contains(QStringLiteral("H")));
    QVERIFY(restored.contains(QStringLiteral("I")));
    QVERIFY(restored.contains(QStringLiteral("V")));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Hiding the current category while already in minimum mode may leave the bar's
    // own content popup visible (currentChanged opens it non-modally). Alt still takes
    // over, closes that popup and shows the remaining root candidates.
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    f.bar->setCategoriesVisible({ f.home }, false);
    QCoreApplication::processEvents();
    QVERIFY(!f.bar->isCategoryVisible(f.home));
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    const QStringList afterMinHide = f.texts();
    QVERIFY(afterMinHide.contains(QStringLiteral("I")));
    QVERIFY(afterMinHide.contains(QStringLiteral("V")));
    QVERIFY(!afterMinHide.contains(QStringLiteral("H")));
    QVERIFY(afterMinHide.contains(QStringLiteral("F")));
    f.typeKeyToFocus(Qt::Key_V);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(stack->isVisible());
    QCOMPARE(f.bar->currentIndex(), 1);
    QVERIFY(f.texts().contains(QStringLiteral("Z")));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
}

void SARibbonKeyTipTest::embeddedButtonRowCommandTips()
{
    TipFixture f;
    SARibbonButtonRow* row = new SARibbonButtonRow(f.homePanel);
    row->setObjectName(QStringLiteral("testCommandRow"));
    QAction* bold   = new QAction(QStringLiteral("Bold"), f.window.get());
    QAction* italic = new QAction(QStringLiteral("Italic"), f.window.get());
    bold->setObjectName(QStringLiteral("actBold"));
    italic->setObjectName(QStringLiteral("actItalic"));
    row->addAction(bold);
    row->addSeparator();
    row->addAction(italic);
    QLabel* label = new QLabel(QStringLiteral("label"), row);
    row->addWidget(label);
    QVERIFY(f.bar->setActionKeyTip(bold, QStringLiteral("B")));
    QVERIFY(f.bar->setActionKeyTip(italic, QStringLiteral("IT")));
    f.homePanel->addWidget(row, SARibbonPanelItem::Medium);
    QCoreApplication::processEvents();
    QVERIFY(row->isVisible());

    QSignalSpy boldSpy(bold, &QAction::triggered);
    QSignalSpy italicSpy(italic, &QAction::triggered);
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    const QStringList tips = f.texts();
    QCOMPARE(tips.size(), 5);
    for (const QString& tip : { QStringLiteral("S"), QStringLiteral("C"), QStringLiteral("P"), QStringLiteral("B"), QStringLiteral("IT") }) {
        QVERIFY2(tips.contains(tip), qPrintable(QStringLiteral("missing command tip %1 in %2").arg(tip, tips.join(","))));
    }

    // The row button's badge aligns with the row button.
    SARibbonToolButton* italicButton = qobject_cast< SARibbonToolButton* >(row->widgetForAction(italic));
    QVERIFY(italicButton);
    QVERIFY(italicButton->isVisible());
    const QRectF italicBadge = f.badgeRect(QStringLiteral("IT"));
    QVERIFY(italicBadge.isValid());
    const QRect italicAnchor(italicButton->mapTo(f.window.get(), QPoint(0, 0)), italicButton->size());
    QVERIFY(qAbs(italicBadge.center().x() - QRectF(italicAnchor).center().x()) < 1.5);
    QVERIFY(qAbs(italicBadge.top() - (QRectF(italicAnchor).top() + 2.0)) < 1.5);

    // A direct panel button and a row button both trigger from the same scope.
    f.typeKeyToFocus(Qt::Key_B);
    QCOMPARE(boldSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    f.enterKeyTips();
    f.typeKeyToFocus(Qt::Key_H);
    f.typeKeyToFocus(Qt::Key_I);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("IT") }));
    f.typeKeyToFocus(Qt::Key_T);
    QCOMPARE(italicSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void SARibbonKeyTipTest::windowButtonBarRootKeyTip()
{
    TipFixture f;
    SARibbonSystemButtonBar* systemBar = f.window->windowButtonBar();
    QVERIFY(systemBar);
    QAction* login = new QAction(QStringLiteral("Login"), f.window.get());
    login->setObjectName(QStringLiteral("actLogin"));
    QSignalSpy loginSpy(login, &QAction::triggered);
    systemBar->addAction(login);
    QVERIFY(f.bar->setActionKeyTip(login, QStringLiteral("L")));
    f.bar->updateRibbonGeometry();
    QCoreApplication::processEvents();

    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.texts().contains(QStringLiteral("L")));
    // The built-in minimize/maximize/close glyphs are not action tips.
    QVERIFY(!f.texts().contains(QStringLiteral("X")));
    QVERIFY(!f.texts().contains(QStringLiteral("C")));
    f.typeKeyToFocus(Qt::Key_L);
    QCOMPARE(loginSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    // The same title-row command is available in minimum mode's root layer.
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.texts().contains(QStringLiteral("L")));
    QVERIFY(f.texts().contains(QStringLiteral("A")));
    f.typeKeyToFocus(Qt::Key_L);
    QCOMPARE(loginSpy.count(), 2);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
}

void SARibbonKeyTipTest::minimumModeMenuCommand()
{
    TipFixture f;
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.bar->ribbonStackedWidget()->isVisible());

    QSignalSpy pasteSpy(f.paste, &QAction::triggered);
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->ribbonStackedWidget()->isVisible());

    // A menu button in the preview collapses the preview, opens its menu and
    // does not trigger the main action. The menu must stay usable afterwards.
    bool sawPopup = false;
    QTimer::singleShot(0, [ &sawPopup ]() {
        if (QWidget* popup = QApplication::activePopupWidget()) {
            sawPopup = true;
            popup->close();
        }
    });
    f.typeKeyToFocus(Qt::Key_P);
    QCOMPARE(pasteSpy.count(), 0);
    QVERIFY(sawPopup);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.bar->ribbonStackedWidget()->isVisible());
    QTRY_VERIFY(QApplication::activePopupWidget() == nullptr);
    // Closing a menu popup can leave the next test without an active window in
    // the shared Qt test process; restore the normal test fixture foreground.
    f.window->activateWindow();
    QApplication::setActiveWindow(f.window.get());
    QTest::qWait(20);
    QCoreApplication::processEvents();
}

void SARibbonKeyTipTest::minimumModeExternalPopupTakeover()
{
    TipFixture f;
    SARibbonStackedWidget* stack = f.bar->ribbonStackedWidget();
    SARibbonTabBar* tabBar       = f.bar->ribbonTabBar();
    QVERIFY(stack);
    QVERIFY(tabBar);
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());

    // A normal mouse click on another tab opens the bar's own non-modal content
    // popup outside Key Tips.
    const QRect tabRect = tabBar->tabRect(1);
    QTest::mouseClick(tabBar, Qt::LeftButton, Qt::NoModifier, tabRect.center());
    QTRY_VERIFY(stack->isVisible());
    QCOMPARE(f.bar->currentIndex(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Alt takes over: it closes that popup and draws the root layer on the main window.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
    QVERIFY(f.texts().contains(QStringLiteral("H")));
    QVERIFY(f.texts().contains(QStringLiteral("I")));
    QCOMPARE(f.overlay()->parentWidget(), static_cast< QWidget* >(f.window.get()));
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!stack->isVisible());
}

void SARibbonKeyTipTest::minimumModeAnimationPreview()
{
    TipFixture f;
    SARibbonStackedWidget* stack = f.bar->ribbonStackedWidget();
    QVERIFY(stack);
    stack->setUseAnimation(true);
    f.bar->setMinimumMode(true);
    QCoreApplication::processEvents();
    QVERIFY(f.bar->isMinimumMode());

    // The preview must be laid out at full size before the command scope is
    // collected, even when the caller enabled the popup show animation.
    f.enterKeyTips();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKeyToFocus(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(stack->isVisible());
    QVERIFY(!stack->isUseAnimation());
    QVERIFY(f.texts().contains(QStringLiteral("S")));
    QVERIFY(f.badgeRect(QStringLiteral("S")).isValid());

    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!stack->isVisible());
    QVERIFY(stack->isUseAnimation());
    f.typeKeyToFocus(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(stack->isUseAnimation());
    QVERIFY(f.bar->isMinimumMode());
}

QTEST_MAIN(SARibbonKeyTipTest)

#include "SARibbonKeyTipTest.moc"
