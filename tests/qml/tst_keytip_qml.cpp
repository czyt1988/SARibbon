#include <QtTest>
#include <QAction>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QVariantList>
#include <QVariantMap>
#include <memory>
#include <SARibbonQml/SARibbonQmlBar.h>
#include <SARibbonQml/SARibbonQmlCategory.h>
#include <SARibbonQml/SARibbonQmlTab.h>
#include <SARibbonQml/SARibbonQmlTheme.h>
#include <SARibbonQml/SARibbonQmlToolButton.h>
#include <SARibbonQml/SARibbonQmlTypes.h>

using namespace SARibbonQml;

class KeyTipBackend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAction* actionSave READ actionSave CONSTANT)
    Q_PROPERTY(QAction* actionCopy READ actionCopy CONSTANT)
    Q_PROPERTY(QAction* actionMenu READ actionMenu CONSTANT)
    Q_PROPERTY(QAction* actionPicture READ actionPicture CONSTANT)
    Q_PROPERTY(QAction* actionZoom READ actionZoom CONSTANT)
    Q_PROPERTY(QAction* actionUndo READ actionUndo CONSTANT)
    Q_PROPERTY(QAction* actionRedo READ actionRedo CONSTANT)
    Q_PROPERTY(QAction* actionHelp READ actionHelp CONSTANT)
public:
    explicit KeyTipBackend(QObject* parent = nullptr) : QObject(parent)
    {
        mSave = make(QStringLiteral("Save"), QStringLiteral("actSave"));
        mCopy = make(QStringLiteral("Copy"), QStringLiteral("actCopy"));
        mCopy->setCheckable(true);
        mMenu    = make(QStringLiteral("Paste"), QStringLiteral("actPaste"));
        mPicture = make(QStringLiteral("Picture"), QStringLiteral("actPicture"));
        mZoom    = make(QStringLiteral("Zoom"), QStringLiteral("actZoom"));
        mUndo    = make(QStringLiteral("Undo"), QStringLiteral("actUndo"));
        mRedo    = make(QStringLiteral("Redo"), QStringLiteral("actRedo"));
        mRedo->setEnabled(false);
        mHelp = make(QStringLiteral("Help"), QStringLiteral("actHelp"));
    }

    QAction* actionSave() const
    {
        return mSave;
    }
    QAction* actionCopy() const
    {
        return mCopy;
    }
    QAction* actionMenu() const
    {
        return mMenu;
    }
    QAction* actionPicture() const
    {
        return mPicture;
    }
    QAction* actionZoom() const
    {
        return mZoom;
    }
    QAction* actionUndo() const
    {
        return mUndo;
    }
    QAction* actionRedo() const
    {
        return mRedo;
    }
    QAction* actionHelp() const
    {
        return mHelp;
    }

private:
    QAction* make(const QString& text, const QString& name)
    {
        QAction* action = new QAction(text, this);
        action->setObjectName(name);
        return action;
    }

    QAction* mSave { nullptr };
    QAction* mCopy { nullptr };
    QAction* mMenu { nullptr };
    QAction* mPicture { nullptr };
    QAction* mZoom { nullptr };
    QAction* mUndo { nullptr };
    QAction* mRedo { nullptr };
    QAction* mHelp { nullptr };
};

namespace
{
QString sceneSource(bool backstage = false, bool startMinimumMode = false)
{
    QString src = QStringLiteral(R"QML(import QtQuick 2.12
import QtQuick.Controls 2.12
import SARibbon 3.0
Item {
    id: scene
    width: 1100
    height: 420
    RibbonBar {
        id: bar
        objectName: "bar"
        x: 12
        y: 8
        width: parent.width - 24
        applicationLabel: "File"
        __START_MINIMUM__
        __APPLICATION_HOST__
        RibbonCategory {
            objectName: "catHome"
            title: "Home"
            keyTip: "H"
            RibbonPanel {
                panelTitle: "Clipboard"
                RibbonToolButton { objectName: "saveBtn"; action: backend.actionSave; proportion: Ribbon.Large }
                RibbonToolButton { objectName: "copyBtn"; action: backend.actionCopy; proportion: Ribbon.Small }
                RibbonToolButton {
                    objectName: "menuBtn"
                    action: backend.actionMenu
                    proportion: Ribbon.Large
                    popupMode: Ribbon.InstantPopup
                    menuActions: [ RibbonAction { objectName: "menuItem1"; text: "Menu item" } ]
                }
            }
        }
        RibbonCategory {
            objectName: "catInsert"
            title: "Insert"
            keyTip: "I"
            RibbonPanel {
                panelTitle: "Pictures"
                RibbonToolButton { objectName: "pictureBtn"; action: backend.actionPicture; proportion: Ribbon.Large }
            }
        }
        RibbonCategory {
            objectName: "catView"
            title: "View"
            keyTip: "V"
            RibbonPanel {
                panelTitle: "Zoom"
                RibbonToolButton { objectName: "zoomBtn"; action: backend.actionZoom; proportion: Ribbon.Large }
            }
        }
        RibbonQuickAccessBar {
            objectName: "qat"
            RibbonToolButton { objectName: "qatSave"; action: backend.actionSave }
            RibbonToolButton { objectName: "qatUndo"; action: backend.actionUndo }
            RibbonToolButton { objectName: "qatRedo"; action: backend.actionRedo }
        }
        RibbonAccessoryBar {
            objectName: "accessory"
            RibbonToolButton { objectName: "helpBtn"; action: backend.actionHelp }
        }
    }
    RibbonTextField {
        objectName: "editor"
        x: 24
        y: 372
        width: 240
        height: 28
        text: "keep"
    }
}
)QML");
    if (backstage) {
        src.replace(QStringLiteral("__APPLICATION_HOST__"),
                    QStringLiteral("RibbonApplicationWindow { objectName: \"backstage\"; width: 300; height: 200; }"));
    } else {
        src.replace(
            QStringLiteral("__APPLICATION_HOST__"), QStringLiteral("applicationMenuActions: [ RibbonAction { objectName: \"appMenuItem\"; text: \"Application item\" } ]"));
    }
    src.replace(QStringLiteral("__START_MINIMUM__"),
                startMinimumMode ? QStringLiteral("minimumMode: true") : QString());
    return src;
}
}  // namespace

struct QmlTipFixture
{
    KeyTipBackend backend;
    QQmlEngine engine;
    QQmlComponent* component { nullptr };
    std::unique_ptr< QQuickView > view;
    QQuickItem* root { nullptr };
    RibbonBar* bar { nullptr };
    RibbonCategory* home { nullptr };
    RibbonCategory* insert { nullptr };
    RibbonCategory* viewCat { nullptr };
    RibbonToolButton* saveButton { nullptr };
    RibbonToolButton* copyButton { nullptr };
    RibbonToolButton* menuButton { nullptr };
    QQuickItem* editor { nullptr };

    explicit QmlTipFixture(bool backstage = false, bool startMinimumMode = false)
    {
        saRibbonRegisterQmlTypes(&engine);
        engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
        component = new QQmlComponent(&engine);
        component->setData(sceneSource(backstage, startMinimumMode).toUtf8(), QUrl());
        QObject* rootObj = component->create();
        if (!rootObj) {
            qWarning().noquote() << "QML scene create failed:" << component->errorString();
            return;
        }
        root = qobject_cast< QQuickItem* >(rootObj);
        view.reset(new QQuickView(&engine, nullptr));
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->resize(1100, 420);
        root->setParentItem(view->contentItem());
        view->setContent(QUrl(), component, rootObj);
        view->show();
        QTest::qWaitForWindowExposed(view.get());
        view->requestActivate();
        QTest::qWait(60);
        QCoreApplication::processEvents();

        bar = qobject_cast< RibbonBar* >(root->findChild< QObject* >(QStringLiteral("bar")));
        if (!bar) {
            return;
        }
        home       = qobject_cast< RibbonCategory* >(root->findChild< QObject* >(QStringLiteral("catHome")));
        insert     = qobject_cast< RibbonCategory* >(root->findChild< QObject* >(QStringLiteral("catInsert")));
        viewCat    = qobject_cast< RibbonCategory* >(root->findChild< QObject* >(QStringLiteral("catView")));
        saveButton = qobject_cast< RibbonToolButton* >(root->findChild< QObject* >(QStringLiteral("saveBtn")));
        copyButton = qobject_cast< RibbonToolButton* >(root->findChild< QObject* >(QStringLiteral("copyBtn")));
        menuButton = qobject_cast< RibbonToolButton* >(root->findChild< QObject* >(QStringLiteral("menuBtn")));
        editor     = qobject_cast< QQuickItem* >(root->findChild< QObject* >(QStringLiteral("editor")));
        bar->setApplicationButtonKeyTip(QStringLiteral("F"));
        bar->setActionKeyTip(backend.actionSave(), QStringLiteral("S"));
        bar->setActionKeyTip(backend.actionCopy(), QStringLiteral("C"));
        bar->setActionKeyTip(backend.actionMenu(), QStringLiteral("P"));
        bar->setActionKeyTip(backend.actionPicture(), QStringLiteral("P"));
        bar->setActionKeyTip(backend.actionZoom(), QStringLiteral("Z"));
        bar->setActionKeyTip(backend.actionHelp(), QStringLiteral("A"));
        for (int i = 0; i < 8; ++i) {
            QCoreApplication::processEvents();
            QTest::qWait(10);
            if (home && home->isVisible() && saveButton && saveButton->width() > 0) {
                break;
            }
        }
    }

    ~QmlTipFixture()
    {
        view.reset();
        QCoreApplication::processEvents();
    }

    QQuickItem* overlay() const
    {
        return view ? view->contentItem()->findChild< QQuickItem* >(QStringLiteral("SARibbonKeyTipOverlay")) : nullptr;
    }

    QVariantList model() const
    {
        QQuickItem* o = overlay();
        return o ? o->property("entries").toList() : QVariantList();
    }

    QStringList texts() const
    {
        QStringList out;
        for (const QVariant& v : model()) {
            out.append(v.toMap().value(QStringLiteral("text")).toString());
        }
        return out;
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

    bool modelEnabled(const QString& text) const
    {
        return modelForText(text).value(QStringLiteral("enabled")).toBool();
    }

    QRectF badgeRect(const QString& text) const
    {
        const QVariantMap m = modelForText(text);
        if (m.isEmpty()) {
            return QRectF();
        }
        return QRectF(m.value(QStringLiteral("x")).toDouble(),
                      m.value(QStringLiteral("y")).toDouble(),
                      m.value(QStringLiteral("w")).toDouble(),
                      m.value(QStringLiteral("h")).toDouble());
    }

    void process(int cycles = 3)
    {
        for (int i = 0; i < cycles; ++i) {
            QCoreApplication::processEvents();
            QTest::qWait(5);
        }
    }

    void pressAlt()
    {
        QTest::keyPress(view.get(), Qt::Key_Alt);
        process();
    }

    void releaseAlt()
    {
        QTest::keyRelease(view.get(), Qt::Key_Alt);
        process();
    }

    void typeKey(int key, Qt::KeyboardModifiers mods = Qt::NoModifier)
    {
        QTest::keyClick(view.get(), static_cast< Qt::Key >(key), mods);
        process();
    }

    bool previewExpanded() const
    {
        return bar && bar->property("minimumModeExpanded").toBool();
    }

    RibbonTab* tabNamed(const QString& text) const
    {
        if (!bar) {
            return nullptr;
        }
        for (RibbonTab* tab : bar->findChildren< RibbonTab* >()) {
            if (tab && tab->isVisible() && tab->text() == text) {
                return tab;
            }
        }
        return nullptr;
    }

    void clickTab(const QString& text)
    {
        RibbonTab* tab = tabNamed(text);
        if (!tab) {
            return;
        }
        const QPointF center = tab->mapToScene(QPointF(tab->width() / 2, tab->height() / 2));
        QTest::mouseClick(view.get(), Qt::LeftButton, Qt::NoModifier, center.toPoint());
        process();
    }

    bool configureMultiLetterTips()
    {
        if (!bar) {
            return false;
        }
        bool ok = bar->setActionKeyTip(backend.actionSave(), QStringLiteral("FSX"));
        ok      = bar->setActionKeyTip(backend.actionCopy(), QStringLiteral("FC")) && ok;
        ok      = bar->setActionKeyTip(backend.actionMenu(), QStringLiteral("P")) && ok;
        ok      = bar->setActionKeyTip(backend.actionPicture(), QStringLiteral("IP")) && ok;
        ok      = bar->setActionKeyTip(backend.actionZoom(), QStringLiteral("ZP")) && ok;
        process();
        return ok;
    }

    void closeApplicationMenu()
    {
        if (bar && bar->qmlLeaf()) {
            QMetaObject::invokeMethod(bar->qmlLeaf(), "closeAppMenu");
        }
        process();
    }
};

bool sendKey(QWindow* target, QEvent::Type type, int key, const QString& text, Qt::KeyboardModifiers mods)
{
    QKeyEvent event(type, key, mods, text);
    return QCoreApplication::sendEvent(target, &event);
}

class TestKeyTipQml : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void apiAndRootLayer();
    void tabScopeAsyncAndEsc();
    void directEntryShortcutAndMenu();
    void editorFocusAndRepeats();
    void geometryAndLifecycle();
    void conflictsWarnAutoNumberYields();
    void disabledHiddenRealtimeAndInvalid();
    void popupGuardAndApplicationMenu();
    void backstagePopupBlocksAndCloses();
    void rapidTabSwitchAndGenerationInvalidation();
    void featureToggleDeactivationAndWindowLifecycle();
    void normalModeMultiLetterScope();
    void minimumModeRootAndCommandScope();
    void minimumModeDirectEntryAndTabSwitch();
    void minimumModeUserExpandedPreviewPreserved();
    void minimumModeMenuAndApplicationButton();
    void minimumModeDisabledAndExitPaths();
    void minimumModeStartsCollapsed();
};

void TestKeyTipQml::initTestCase()
{
    qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");
}

void TestKeyTipQml::apiAndRootLayer()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(f.bar->isKeyTipsEnabled());
    QVERIFY(!f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->applicationButtonKeyTip(), QStringLiteral("F"));

    QSignalSpy categorySpy(f.home, &RibbonCategory::keyTipChanged);
    f.home->setKeyTip(QStringLiteral(" h "));
    QCOMPARE(f.home->keyTip(), QStringLiteral("H"));
    QCOMPARE(categorySpy.count(), 0);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("invalid Key Tip")));
    f.home->setKeyTip(QStringLiteral("H-"));
    QCOMPARE(f.home->keyTip(), QStringLiteral("H"));
    QVERIFY(f.bar->setActionKeyTip(f.backend.actionSave(), QStringLiteral("S")));
    QVERIFY(!f.backend.actionSave()->property("keyTip").isValid());

    f.pressAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QQuickItem* overlay = f.overlay();
    QVERIFY(overlay);
    QVERIFY(overlay->isVisible());
    QCOMPARE(overlay->parentItem(), f.view->contentItem());
    QCOMPARE(overlay->z(), 10000.0);
    QVERIFY(!overlay->hasActiveFocus());
    QVERIFY(!overlay->activeFocusOnTab());

    const QStringList actual = f.texts();
    for (const QString& tip : { QStringLiteral("F"),
                                QStringLiteral("H"),
                                QStringLiteral("I"),
                                QStringLiteral("V"),
                                QStringLiteral("A"),
                                QStringLiteral("1"),
                                QStringLiteral("2"),
                                QStringLiteral("3") }) {
        QVERIFY2(actual.contains(tip), qPrintable(QStringLiteral("missing root tip %1 in %2").arg(tip, actual.join(","))));
    }
    QVERIFY(!f.modelEnabled(QStringLiteral("3")));
    QVERIFY(f.modelEnabled(QStringLiteral("1")));
    const QRectF bounds(0, 0, f.view->width(), f.view->height());
    for (const QVariant& v : f.model()) {
        const QVariantMap m = v.toMap();
        const QRectF r(m.value("x").toDouble(), m.value("y").toDouble(), m.value("w").toDouble(), m.value("h").toDouble());
        QVERIFY(bounds.contains(r));
    }
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

void TestKeyTipQml::tabScopeAsyncAndEsc()
{
    QmlTipFixture f;
    QSignalSpy saveSpy(f.backend.actionSave(), &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.bar->currentIndex(), 0);

    f.typeKey(Qt::Key_I);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.overlay());
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->currentIndex() == 1 && f.texts().contains(QStringLiteral("P")), 2000);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.overlay()->isVisible());
    QCOMPARE(f.texts().size(), 1);
    QCOMPARE(f.texts().first(), QStringLiteral("P"));
    f.typeKey(Qt::Key_P);
    QCOMPARE(saveSpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());

    // Home -> context with three command labels, Esc pops back to root then exits.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("S")) && f.texts().contains(QStringLiteral("C"))
                                 && f.texts().contains(QStringLiteral("P")),
                             2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")), 2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

void TestKeyTipQml::directEntryShortcutAndMenu()
{
    QmlTipFixture f;
    QSignalSpy saveSpy(f.backend.actionSave(), &QAction::triggered);
    QSignalSpy menuSpy(f.backend.actionMenu(), &QAction::triggered);
    f.backend.actionSave()->setShortcut(QKeySequence(QStringLiteral("Ctrl+S")));
    f.process();
    QTest::keyClick(f.view.get(), Qt::Key_S, Qt::ControlModifier);
    f.process();
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    // QML shortcut matcher action on Alt+H yields to the Key Tip; outside the
    // mode the same shortcut still fires exactly once.
    QSignalSpy copySpy(f.backend.actionCopy(), &QAction::triggered);
    f.backend.actionCopy()->setShortcut(QKeySequence(QStringLiteral("Alt+H")));
    f.process();
    f.pressAlt();
    f.typeKey(Qt::Key_H, Qt::AltModifier);
    QCOMPARE(copySpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());
    QTest::keyClick(f.view.get(), Qt::Key_Alt);
    QTest::keyRelease(f.view.get(), Qt::Key_Alt);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    // Send the key directly to the QWindow so the matcher's window event
    // filter sees the same Alt-modified event that SendInput delivers.
    QKeyEvent shortcutPress(QEvent::KeyPress, Qt::Key_H, Qt::AltModifier, QStringLiteral("h"));
    QCoreApplication::sendEvent(f.view.get(), &shortcutPress);
    QKeyEvent shortcutRelease(QEvent::KeyRelease, Qt::Key_H, Qt::AltModifier, QStringLiteral("h"));
    QCoreApplication::sendEvent(f.view.get(), &shortcutRelease);
    f.process();
    QCOMPARE(copySpy.count(), 1);
    f.backend.actionCopy()->setShortcut(QKeySequence());
    f.process();

    f.pressAlt();
    f.typeKey(Qt::Key_H, Qt::AltModifier);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("S")), 2000);
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_S);
    QCOMPARE(saveSpy.count(), 2);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Direct Alt+1 triggers QAT save.
    f.pressAlt();
    f.typeKey(Qt::Key_1, Qt::AltModifier);
    QCOMPARE(saveSpy.count(), 3);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();

    // Menu tip opens the QML menu and never triggers the main action.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("P")), 2000);
    f.typeKey(Qt::Key_P);
    QCOMPARE(menuSpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.menuButton->isMenuVisible(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.menuButton->closeMenu();
    QTRY_VERIFY_WITH_TIMEOUT(!f.menuButton->isMenuVisible(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);

    // Pending direct entry is only valid while the key event still carries Alt.
    f.pressAlt();
    f.typeKey(Qt::Key_S);
    QCOMPARE(saveSpy.count(), 3);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
}

void TestKeyTipQml::editorFocusAndRepeats()
{
    QmlTipFixture f;
    QSignalSpy saveSpy(f.backend.actionSave(), &QAction::triggered);
    f.editor->forceActiveFocus();
    f.process();
    QVERIFY(f.editor->hasActiveFocus());
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.editor->hasActiveFocus());
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("S")), 2000);
    QVERIFY(f.editor->hasActiveFocus());
    QTest::keyPress(f.view.get(), Qt::Key_S);
    f.process();
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(f.editor->hasActiveFocus());
    QCOMPARE(f.editor->property("text").toString(), QStringLiteral("keep"));

    QKeyEvent repeat(QEvent::KeyPress, Qt::Key_S, Qt::NoModifier, QStringLiteral("s"), true);
    QCoreApplication::sendEvent(f.view.get(), &repeat);
    QTest::keyRelease(f.view.get(), Qt::Key_S);
    f.process();
    QCOMPARE(f.editor->property("text").toString(), QStringLiteral("keep"));
    QCOMPARE(saveSpy.count(), 1);
}

void TestKeyTipQml::geometryAndLifecycle()
{
    QmlTipFixture f;
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    const QRectF badge = f.badgeRect(QStringLiteral("H"));
    QVERIFY(badge.isValid());
    RibbonTab* homeTab = nullptr;
    for (RibbonTab* tab : f.bar->findChildren< RibbonTab* >()) {
        if (tab && tab->text() == QStringLiteral("Home")) {
            homeTab = tab;
            break;
        }
    }
    QVERIFY(homeTab);
    const QRectF tabRect = homeTab->mapRectToScene(QRectF(0, 0, homeTab->width(), homeTab->height()));
    QVERIFY(qAbs(badge.center().x() - tabRect.center().x()) < 1.5);
    QVERIFY(qAbs(badge.bottom() - (tabRect.bottom() - 2.0)) < 1.5);

    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("S")), 2000);
    const QRectF badgeS     = f.badgeRect(QStringLiteral("S"));
    const QRectF buttonRect = f.saveButton->mapRectToScene(QRectF(0, 0, f.saveButton->width(), f.saveButton->height()));
    QVERIFY(qAbs(badgeS.center().x() - buttonRect.center().x()) < 1.5);
    QVERIFY(qAbs(badgeS.top() - (buttonRect.top() + 2.0)) < 1.5);

    QTest::mouseClick(f.view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(40, 380));
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.view->resize(1000, 400);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());

    f.view->resize(1100, 420);
    f.process();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->setMinimumMode(false);
    f.process();
    f.bar->setKeyTipsEnabled(false);
    QVERIFY(!f.bar->isKeyTipsEnabled());
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->setKeyTipsEnabled(true);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Alt);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
}

void TestKeyTipQml::conflictsWarnAutoNumberYields()
{
    QmlTipFixture f;
    QVERIFY(f.bar->setActionKeyTip(f.backend.actionHelp(), QStringLiteral("F")));
    QSignalSpy appSpy(f.bar, &RibbonBar::applicationButtonClicked);
    QSignalSpy helpSpy(f.backend.actionHelp(), &QAction::triggered);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("ignored Key Tip F")));
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QCOMPARE(f.texts().count(QStringLiteral("F")), 1);
    f.typeKey(Qt::Key_F);
    QCOMPARE(appSpy.count(), 1);
    QCOMPARE(helpSpy.count(), 0);
    f.closeApplicationMenu();
    QTRY_VERIFY_WITH_TIMEOUT(!f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);

    // An explicit root label "1" makes the QAT auto-numbering yield.
    QVERIFY(f.bar->setActionKeyTip(f.backend.actionHelp(), QStringLiteral("1")));
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    const QStringList tips = f.texts();
    QVERIFY(tips.contains(QStringLiteral("1")));
    QVERIFY(tips.contains(QStringLiteral("2")));
    QVERIFY(tips.contains(QStringLiteral("3")));
    QVERIFY(tips.contains(QStringLiteral("4")));
    QVERIFY(!f.modelEnabled(QStringLiteral("4")));
    f.typeKey(Qt::Key_2);
    QCOMPARE(f.backend.actionSave()->isChecked(), false);
    QSignalSpy saveSpy(f.backend.actionSave(), &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_2);
    QCOMPARE(saveSpy.count(), 1);
}

void TestKeyTipQml::disabledHiddenRealtimeAndInvalid()
{
    QmlTipFixture f;
    QSignalSpy copySpy(f.backend.actionCopy(), &QAction::triggered);
    QSignalSpy redoSpy(f.backend.actionRedo(), &QAction::triggered);
    f.backend.actionCopy()->setVisible(false);
    f.process();
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("S")), 2000);
    QVERIFY(!f.texts().contains(QStringLiteral("C")));
    f.typeKey(Qt::Key_Escape);
    f.typeKey(Qt::Key_Escape);
    f.backend.actionCopy()->setVisible(true);
    f.process();

    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.modelEnabled(QStringLiteral("C")), 2000);
    f.backend.actionCopy()->setEnabled(false);
    f.process();
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.modelEnabled(QStringLiteral("C")));
    f.backend.actionCopy()->setEnabled(true);
    f.process();
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_3);
    QCOMPARE(redoSpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Q);
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
}

void TestKeyTipQml::popupGuardAndApplicationMenu()
{
    QmlTipFixture f;
    QSignalSpy appSpy(f.bar, &RibbonBar::applicationButtonClicked);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_F);
    QCOMPARE(appSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->qmlLeaf() && f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.closeApplicationMenu();
    QTRY_VERIFY_WITH_TIMEOUT(!f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
}

void TestKeyTipQml::backstagePopupBlocksAndCloses()
{
    QmlTipFixture f(true);
    QVERIFY(f.bar);
    QSignalSpy appSpy(f.bar, &RibbonBar::applicationButtonClicked);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_F);
    QCOMPARE(appSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->qmlLeaf() && f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->requestApplicationWindowClose();
    QTRY_VERIFY_WITH_TIMEOUT(!f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
}

void TestKeyTipQml::rapidTabSwitchAndGenerationInvalidation()
{
    QmlTipFixture f;
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    // Two scope requests before the first polish: only the last target wins.
    QTest::keyClick(f.view.get(), Qt::Key_I);
    QTest::keyClick(f.view.get(), Qt::Key_V);
    QCoreApplication::processEvents();
    QTest::qWait(40);
    f.process();
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->currentIndex() == 2 && f.texts() == QStringList({ QStringLiteral("Z") }), 2000);
    QVERIFY(f.overlay()->isVisible());
    f.typeKey(Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")), 2000);

    // Alt cancels a pending switch before its layout callback arrives.
    QTest::keyClick(f.view.get(), Qt::Key_I);
    QTest::keyClick(f.view.get(), Qt::Key_Alt);
    QTest::keyRelease(f.view.get(), Qt::Key_Alt);
    QCoreApplication::processEvents();
    QTest::qWait(40);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());

    // An external tab switch while waiting invalidates the pending scope.
    f.pressAlt();
    f.releaseAlt();
    QTest::keyClick(f.view.get(), Qt::Key_I);
    f.bar->setCurrentIndex(0);
    QCoreApplication::processEvents();
    QTest::qWait(40);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

void TestKeyTipQml::featureToggleDeactivationAndWindowLifecycle()
{
    QmlTipFixture f;
    QSignalSpy enabledSpy(f.bar, &RibbonBar::keyTipsEnabledChanged);
    QSignalSpy activeSpy(f.bar, &RibbonBar::keyTipsActiveChanged);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(activeSpy.count() >= 1);
    f.bar->setKeyTipsEnabled(false);
    QVERIFY(!f.bar->isKeyTipsEnabled());
    QVERIFY(!f.bar->isKeyTipsActive());
    QCOMPARE(enabledSpy.count(), 1);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->setKeyTipsEnabled(true);
    QCOMPARE(enabledSpy.count(), 2);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.bar->setMinimumMode(false);
    f.process();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.view->hide();
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
    f.view->show();
    f.view->requestActivate();
    QTest::qWait(60);
    f.process();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);

    // Window deactivation (another window takes activation) clears active badges.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QQuickView other;
    other.resize(240, 120);
    other.show();
    other.requestActivate();
    QTest::qWait(80);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

/**
 * @brief Normal (non-minimized) mode multi-letter command scope
 * @details Two double-letter labels share the first key under Home: S filters
 *          the layer to the full two-letter badges SF/SO (single-letter P is
 *          hidden), the second key activates the matching action. Backspace
 *          restores the full scope and Esc walks the scope stack back out.
 */
void TestKeyTipQml::normalModeMultiLetterScope()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(!f.bar->isMinimumMode());
    QVERIFY(f.bar->setActionKeyTip(f.backend.actionSave(), QStringLiteral("SF")));
    QVERIFY(f.bar->setActionKeyTip(f.backend.actionCopy(), QStringLiteral("SO")));
    QVERIFY(f.bar->setActionKeyTip(f.backend.actionMenu(), QStringLiteral("P")));
    f.process();
    QSignalSpy saveSpy(f.backend.actionSave(), &QAction::triggered);
    QSignalSpy copySpy(f.backend.actionCopy(), &QAction::triggered);

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());

    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("SF")) && f.texts().contains(QStringLiteral("SO"))
                                 && f.texts().contains(QStringLiteral("P")) && f.texts().size() == 3,
                             2000);
    // First letter keeps only the matching prefix; badges keep both letters.
    f.typeKey(Qt::Key_S);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    QCOMPARE(f.texts(), QStringList({ QStringLiteral("SF"), QStringLiteral("SO") }));
    QVERIFY(!f.modelForText(QStringLiteral("SF")).isEmpty());
    QVERIFY(!f.modelForText(QStringLiteral("SO")).isEmpty());
    QVERIFY(f.modelForText(QStringLiteral("S")).isEmpty());
    QVERIFY(!f.texts().contains(QStringLiteral("P")));
    // Second letter triggers the matching action (SF -> Save).
    f.typeKey(Qt::Key_F);
    QCOMPARE(saveSpy.count(), 1);
    QCOMPARE(copySpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());

    // The other branch of the same prefix: SO -> Copy.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 3, 2000);
    f.typeKey(Qt::Key_S);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    f.typeKey(Qt::Key_O);
    QCOMPARE(copySpy.count(), 1);
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());

    // Backspace clears the prefix; Esc pops the scope then exits.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 3, 2000);
    f.typeKey(Qt::Key_S);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    f.typeKey(Qt::Key_Backspace);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 3, 2000);
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")) && f.texts().contains(QStringLiteral("I"))
                                 && f.texts().contains(QStringLiteral("V")),
                             2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
}

/**
 * @brief Collapsed bar: Alt shows the root layer, a tab Key Tip expands the
 *        inline preview, waits for layout and exposes the command scope
 * @details Double-letter prefixes filter and activate inside the preview;
 *          Backspace/Esc walk the scope stack without collapsing the preview
 *          until the whole Key Tips session exits.
 */
void TestKeyTipQml::minimumModeRootAndCommandScope()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(f.configureMultiLetterTips());

    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.previewExpanded());
    QVERIFY(!f.home->isVisible());
    QVERIFY(!f.bar->isKeyTipsActive());
    const int collapsedHeight = int(f.bar->height());
    QVERIFY(collapsedHeight > 0);

    // Alt enters the root layer over the still-collapsed tab row.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.previewExpanded());
    QVERIFY(!f.home->isVisible());
    QVERIFY(f.overlay() && f.overlay()->isVisible());
    const QStringList root = f.texts();
    for (const QString& tip : { QStringLiteral("F"), QStringLiteral("H"), QStringLiteral("I"), QStringLiteral("V"),
                                QStringLiteral("A"), QStringLiteral("1"), QStringLiteral("2"), QStringLiteral("3") }) {
        QVERIFY2(root.contains(tip), qPrintable(QStringLiteral("missing root tip %1 in %2").arg(tip, root.join(","))));
    }
    QCOMPARE(f.bar->currentIndex(), 0);

    // Root badges keep the normal tab-row placement while collapsed.
    RibbonTab* homeTab = f.tabNamed(QStringLiteral("Home"));
    QVERIFY(homeTab);
    const QRectF tabRect = homeTab->mapRectToScene(QRectF(0, 0, homeTab->width(), homeTab->height()));
    const QRectF homeBadge = f.badgeRect(QStringLiteral("H"));
    QVERIFY(homeBadge.isValid());
    QVERIFY(qAbs(homeBadge.center().x() - tabRect.center().x()) < 1.5);
    QVERIFY(qAbs(homeBadge.bottom() - (tabRect.bottom() - 2.0)) < 1.5);

    // A tab Key Tip expands the preview, waits for the relayout and only then
    // pushes the command scope (mixed single/double/triple-letter tips).
    QSignalSpy expandedSpy(f.bar, &RibbonBar::minimumModeExpandedChanged);
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.home->isVisible());
    QVERIFY(!f.insert->isVisible());
    QVERIFY(expandedSpy.count() >= 1);
    // The preview overlays below the bar: the bar itself stays collapsed.
    QCOMPARE(int(f.bar->height()), collapsedHeight);
    QVERIFY(f.bar->height() < f.home->y() + f.home->height());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("FSX")) && f.texts().contains(QStringLiteral("FC"))
                                 && f.texts().contains(QStringLiteral("P")) && f.texts().size() == 3,
                             2000);
    QVERIFY(f.overlay()->isVisible());
    const QRectF saveRect   = f.saveButton->mapRectToScene(QRectF(0, 0, f.saveButton->width(), f.saveButton->height()));
    const QRectF saveBadge  = f.badgeRect(QStringLiteral("FSX"));
    QVERIFY(saveBadge.isValid());
    QVERIFY(qAbs(saveBadge.center().x() - saveRect.center().x()) < 1.5);
    QVERIFY(qAbs(saveBadge.top() - (saveRect.top() + 2.0)) < 1.5);

    // Three-letter path: F narrows to FSX/FC, S to FSX alone, X activates.
    f.typeKey(Qt::Key_F);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    QVERIFY(f.texts().contains(QStringLiteral("FSX")));
    QVERIFY(f.texts().contains(QStringLiteral("FC")));
    QVERIFY(!f.texts().contains(QStringLiteral("P")));
    QSignalSpy saveSpy(f.backend.actionSave(), &QAction::triggered);
    f.typeKey(Qt::Key_S);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts() == QStringList({ QStringLiteral("FSX") }), 2000);
    f.typeKey(Qt::Key_X);
    QCOMPARE(saveSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible());
    QVERIFY(!f.overlay()->isVisible());

    // Double-letter path: F filters, C activates the copy action.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.home->isVisible() && f.texts().size() == 3, 2000);
    f.typeKey(Qt::Key_F);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    QSignalSpy copySpy(f.backend.actionCopy(), &QAction::triggered);
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible());

    // Backspace clears a prefix; Esc pops the scope back to root and collapses the
    // preview the controller expanded, matching the widgets frontend.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.home->isVisible() && f.texts().size() == 3, 2000);
    f.typeKey(Qt::Key_F);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    f.typeKey(Qt::Key_Backspace);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 3, 2000);
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")) && f.texts().contains(QStringLiteral("I"))
                                 && f.texts().contains(QStringLiteral("V")),
                             2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible());
    QVERIFY(!f.overlay()->isVisible());

    // Alt press exits an active command scope and collapses the owned preview.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.texts().contains(QStringLiteral("FSX")), 2000);
    f.typeKey(Qt::Key_Alt);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.overlay()->isVisible());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());

    // A mouse click on another tab during an owned preview scope dismisses Key
    // Tips and then follows the normal minimum-mode tab-click preview path.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.home->isVisible() && f.texts().size() == 3, 2000);
    f.clickTab(QStringLiteral("Insert"));
    QTRY_VERIFY_WITH_TIMEOUT(!f.bar->isKeyTipsActive(), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->currentIndex() == 1, 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.insert->isVisible(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible());
    QVERIFY(!f.overlay()->isVisible());
    QTest::mouseClick(f.view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(40, 380));
    f.process();
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.insert->isVisible());
}

/**
 * @brief Direct Alt+TabTip entry, rapid tab switching and preview-preserving
 *        scope changes inside minimum mode
 */
void TestKeyTipQml::minimumModeDirectEntryAndTabSwitch()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(f.configureMultiLetterTips());
    QSignalSpy pictureSpy(f.backend.actionPicture(), &QAction::triggered);

    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(!f.previewExpanded());

    // Direct entry while Alt is held: Alt+I opens the Insert scope (IP badge),
    // then releasing Alt must not cancel the pending preview handoff.
    f.pressAlt();
    f.typeKey(Qt::Key_I, Qt::AltModifier);
    f.releaseAlt();
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->isKeyTipsActive() && f.previewExpanded() && f.bar->currentIndex() == 1, 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts() == QStringList({ QStringLiteral("IP") }), 2000);
    QVERIFY(f.insert && f.insert->isVisible());
    QVERIFY(!f.home->isVisible());
    QVERIFY(f.bar->isMinimumMode());
    f.typeKey(Qt::Key_I);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts() == QStringList({ QStringLiteral("IP") }), 2000);
    f.typeKey(Qt::Key_P);
    QCOMPARE(pictureSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.insert->isVisible());

    // From the root layer, switching to another tab expands a fresh preview and
    // waits for the new page's layout.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.texts().contains(QStringLiteral("FSX"))
                                 && f.texts().size() == 3,
                             2000);
    f.typeKey(Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")) && f.texts().contains(QStringLiteral("I"))
                                 && f.texts().contains(QStringLiteral("V")),
                             2000);
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_V);
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->currentIndex() == 2 && f.previewExpanded(), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts() == QStringList({ QStringLiteral("ZP") }), 2000);
    QVERIFY(f.viewCat && f.viewCat->isVisible());
    QVERIFY(!f.home->isVisible() && !f.insert->isVisible());
    f.typeKey(Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")) && f.texts().contains(QStringLiteral("I")), 2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible() && !f.insert->isVisible() && !f.viewCat->isVisible());

    // Two tab requests before the first relayout: the latest generation wins
    // and the intermediate preview expansion does not dismiss the session.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QTest::keyClick(f.view.get(), Qt::Key_I);
    QTest::keyClick(f.view.get(), Qt::Key_V);
    QCoreApplication::processEvents();
    QTest::qWait(40);
    f.process();
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->currentIndex() == 2 && f.texts() == QStringList({ QStringLiteral("ZP") }), 2000);
    QVERIFY(f.previewExpanded());
    QVERIFY(f.viewCat && f.viewCat->isVisible());
    f.typeKey(Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")), 2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.viewCat->isVisible());

    // An external tab switch while the preview handoff is pending invalidates
    // the scope and collapses the owned preview.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QTest::keyClick(f.view.get(), Qt::Key_I);
    QVERIFY(f.bar->currentIndex() == 1);
    QVERIFY(f.previewExpanded());
    f.bar->setCurrentIndex(0);
    QCoreApplication::processEvents();
    QTest::qWait(40);
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.insert->isVisible());

    // Esc while the scope handoff is still pending cancels it and collapses the
    // owned preview immediately, without waiting for the layout callback.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QTest::keyClick(f.view.get(), Qt::Key_I);
    QVERIFY(f.previewExpanded());
    QTest::keyClick(f.view.get(), Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
}

/**
 * @brief A preview the user expanded before Alt is not collapsed by Key Tips
 * @details Also covers entering Key Tips with the preview already open and
 *          switching tabs from that state; the normal outside-click dismissal
 *          still belongs to the bar afterwards.
 */
void TestKeyTipQml::minimumModeUserExpandedPreviewPreserved()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(f.configureMultiLetterTips());

    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(!f.previewExpanded());
    f.clickTab(QStringLiteral("Home"));
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded(), 2000);
    QVERIFY(f.home->isVisible());
    QVERIFY(f.bar->isMinimumMode());

    // Alt enters the root layer over the user-expanded preview.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.previewExpanded());
    QVERIFY(f.texts().contains(QStringLiteral("F")) && f.texts().contains(QStringLiteral("H")));

    // Same (current) tab scope is already laid out, so the command scope is
    // available immediately and the preview stays user-owned.
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("FSX")) && f.texts().contains(QStringLiteral("FC"))
                                 && f.texts().contains(QStringLiteral("P")) && f.texts().size() == 3,
                             2000);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.previewExpanded());
    f.typeKey(Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")), 2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.process();
    QVERIFY(f.previewExpanded());
    QVERIFY(f.home->isVisible());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.overlay()->isVisible());

    // Switching to another tab through Key Tips with the preview already open
    // must leave it open after an action trigger exits the session as well.
    QSignalSpy pictureSpy(f.backend.actionPicture(), &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_I);
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->currentIndex() == 1 && f.texts() == QStringList({ QStringLiteral("IP") }), 2000);
    QVERIFY(f.previewExpanded());
    QVERIFY(f.insert && f.insert->isVisible());
    f.typeKey(Qt::Key_I);
    QVERIFY(f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts() == QStringList({ QStringLiteral("IP") }), 2000);
    f.typeKey(Qt::Key_P);
    QCOMPARE(pictureSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    f.process();
    QVERIFY(f.previewExpanded());
    QVERIFY(f.insert->isVisible());
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.overlay()->isVisible());

    // The bar's own outside-click preview dismissal still works afterwards.
    QTest::mouseClick(f.view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(40, 380));
    f.process();
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.insert->isVisible());
}

/**
 * @brief Application button and preview menu buttons triggered by Key Tips in
 *        minimum mode: the owned preview collapses while the popup opens.
 */
void TestKeyTipQml::minimumModeMenuAndApplicationButton()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(f.configureMultiLetterTips());
    QSignalSpy appSpy(f.bar, &RibbonBar::applicationButtonClicked);

    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(!f.previewExpanded());

    // Root application-button tip opens the app menu without touching the preview.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_F);
    QCOMPARE(appSpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
    QVERIFY(f.bar->isMinimumMode());
    QTRY_VERIFY_WITH_TIMEOUT(f.bar->qmlLeaf() && f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.closeApplicationMenu();
    QTRY_VERIFY_WITH_TIMEOUT(!f.bar->qmlLeaf()->property("keyTipBlockingPopupOpen").toBool(), 2000);

    // Menu button inside the preview: the menu opens, the owned preview
    // collapses and the menu is a real blocking popup until closed.
    QSignalSpy menuSpy(f.backend.actionMenu(), &QAction::triggered);
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.texts().size() == 3, 2000);
    f.typeKey(Qt::Key_P);
    QCOMPARE(menuSpy.count(), 0);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QTRY_VERIFY_WITH_TIMEOUT(f.menuButton->isMenuVisible(), 2000);
    QVERIFY(!f.home->isVisible());
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    f.menuButton->closeMenu();
    QTRY_VERIFY_WITH_TIMEOUT(!f.menuButton->isMenuVisible(), 2000);
    f.process();
    QVERIFY(!f.previewExpanded());

    // Once the popup is gone the root layer is reachable again.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
}

/**
 * @brief Disabled tabs/commands in minimum mode and the non-key exit paths
 *        (focus loss / mouse click) collapse only the controller-owned preview
 */
void TestKeyTipQml::minimumModeDisabledAndExitPaths()
{
    QmlTipFixture f;
    QVERIFY(f.bar);
    QVERIFY(f.configureMultiLetterTips());
    QSignalSpy copySpy(f.backend.actionCopy(), &QAction::triggered);

    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(!f.previewExpanded());

    // Disabled tab at the root layer: the tip does not expand the preview.
    f.insert->setEnabled(false);
    f.process();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_I);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
    QTRY_VERIFY_WITH_TIMEOUT(!f.modelEnabled(QStringLiteral("I")), 2000);
    QVERIFY(f.texts().contains(QStringLiteral("H")));
    QCOMPARE(f.bar->currentIndex(), 0);
    // Root items are resolved when the root scope is entered: leave and
    // re-enter after enabling the tab to pick up its live enabled state.
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
    f.insert->setEnabled(true);
    f.process();
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    f.typeKey(Qt::Key_I);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.bar->currentIndex() == 1, 2000);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts() == QStringList({ QStringLiteral("IP") }), 2000);
    QVERIFY(f.insert && f.insert->isVisible());

    // Esc back to root, then exit; preview collapses.
    f.typeKey(Qt::Key_Escape);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("H")), 2000);
    f.typeKey(Qt::Key_Escape);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());

    // Disabled command in the command scope: beep keeps the session and prefix.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.texts().size() == 3, 2000);
    f.backend.actionCopy()->setEnabled(false);
    f.process();
    f.typeKey(Qt::Key_F);
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().size() == 2, 2000);
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 0);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.previewExpanded());
    QTRY_VERIFY_WITH_TIMEOUT(!f.modelEnabled(QStringLiteral("FC")), 2000);
    f.backend.actionCopy()->setEnabled(true);
    f.process();
    f.typeKey(Qt::Key_C);
    QCOMPARE(copySpy.count(), 1);
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());

    // Window hide (focus loss): the owned preview collapses with the session.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.texts().contains(QStringLiteral("FSX")), 2000);
    f.view->hide();
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.overlay()->isVisible());
    f.view->show();
    f.view->requestActivate();
    QTest::qWait(60);
    f.process();

    // Leaving minimum mode while only the root layer is active cancels Key Tips.
    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
    f.bar->setMinimumMode(false);
    f.process();
    QVERIFY(!f.bar->isMinimumMode());
    QVERIFY(!f.bar->isKeyTipsActive());
    QVERIFY(!f.overlay()->isVisible());
    // Restore minimum mode for the outside-click case below.
    f.bar->setMinimumMode(true);
    f.process();
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.previewExpanded());
    f.view->requestActivate();
    QTest::qWait(80);
    f.process();

    // A mouse press outside the preview exits and collapses the owned preview.
    f.pressAlt();
    f.releaseAlt();
    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.texts().contains(QStringLiteral("FSX")), 2000);
    QTest::mouseClick(f.view.get(), Qt::LeftButton, Qt::NoModifier, QPoint(40, 380));
    f.process();
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible());
    QVERIFY(!f.overlay()->isVisible());

}

/**
 * @brief Bar declared with minimumMode: true from the start
 * @details The categories were never shown in normal mode; the first tab Key
 *          Tip must still wait for the expanded page's layout and produce the
 *          command scope, then exit back to the collapsed state.
 */
void TestKeyTipQml::minimumModeStartsCollapsed()
{
    QmlTipFixture f(false, true);
    QVERIFY(f.bar);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(f.configureMultiLetterTips());
    QVERIFY(!f.previewExpanded());
    QVERIFY(!f.home->isVisible());

    f.pressAlt();
    f.releaseAlt();
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(!f.previewExpanded());
    QVERIFY(f.texts().contains(QStringLiteral("H")) && f.texts().contains(QStringLiteral("F")));

    f.typeKey(Qt::Key_H);
    QTRY_VERIFY_WITH_TIMEOUT(f.previewExpanded() && f.home->isVisible(), 2000);
    QVERIFY(f.bar->isKeyTipsActive());
    QVERIFY(f.bar->isMinimumMode());
    QTRY_VERIFY_WITH_TIMEOUT(f.texts().contains(QStringLiteral("FSX")) && f.texts().contains(QStringLiteral("FC"))
                                 && f.texts().contains(QStringLiteral("P")) && f.texts().size() == 3,
                             2000);
    QVERIFY(f.overlay() && f.overlay()->isVisible());

    // Alt exits the command scope and collapses the owned preview.
    f.pressAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
    QTRY_VERIFY_WITH_TIMEOUT(!f.previewExpanded(), 2000);
    QVERIFY(f.bar->isMinimumMode());
    QVERIFY(!f.home->isVisible());
    QVERIFY(!f.overlay()->isVisible());
    f.releaseAlt();
    QVERIFY(!f.bar->isKeyTipsActive());
}

QTEST_MAIN(TestKeyTipQml)

#include "tst_keytip_qml.moc"
