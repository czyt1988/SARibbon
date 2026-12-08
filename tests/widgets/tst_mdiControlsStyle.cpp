#include <QtTest>
#include <QApplication>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QTextEdit>
#include "SARibbonBar.h"
#include "SARibbonMainWindow.h"

/**
 * @brief Regression guard for the MDI corner controls of a maximized sub window
 * @details When a QMdiSubWindow is maximized, Qt moves the private QMdi::ControllerWidget
 *          (the self-drawn minimize/restore/close controls) into the menu bar corner. A
 *          SARibbonMainWindow uses its SARibbonBar as the menu widget, so those controls end
 *          up in the ribbon title row. Qt6's Windows style paints the theme parts at half
 *          resolution and scales them up for large requests (QTBUG-75927 workaround), which
 *          made the glyphs blurry; SARibbonBarLayout used to install a vector-glyph proxy
 *          style there, and the fix was silently lost when the region-table layout replaced
 *          that class. This test pins the behaviour to the region layout.
 */
class TestMdiControlsStyle : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testMaximizedSubWindowControlsUseVectorStyle();
};

void TestMdiControlsStyle::testMaximizedSubWindowControlsUseVectorStyle()
{
    SARibbonMainWindow window;
    window.resize(1200, 800);
    QMdiArea* mdiArea = new QMdiArea(&window);
    mdiArea->setObjectName(QStringLiteral("testMdiArea"));
    window.setCentralWidget(mdiArea);

    QMdiSubWindow* subWindow = mdiArea->addSubWindow(new QTextEdit());
    subWindow->setAttribute(Qt::WA_DeleteOnClose);
    subWindow->show();
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QApplication::processEvents();

    QWidget* beforeMaximize = window.ribbonBar()->cornerWidget(Qt::TopRightCorner);
    QVERIFY2(beforeMaximize == nullptr, "A non-maximized sub window must not occupy the ribbon corner");

    subWindow->showMaximized();
    QApplication::processEvents();
    // The bar coalesces ChildAdded into a deferred relayout (0 ms timer), so let it run.
    QTest::qWait(50);
    QApplication::processEvents();

    QWidget* corner = window.ribbonBar()->cornerWidget(Qt::TopRightCorner);
    QVERIFY2(corner != nullptr, "Qt moves the MDI controller widget into the menu bar corner");
    QCOMPARE(QString::fromLatin1(corner->metaObject()->className()), QStringLiteral("QMdi::ControllerWidget"));
    QVERIFY2(corner->property("sa_mdiControlsStyleApplied").toBool(),
             "the region layout must apply SARibbonMdiControlsStyle to the MDI controller widget");
}

QTEST_MAIN(TestMdiControlsStyle)
#include "tst_mdiControlsStyle.moc"
