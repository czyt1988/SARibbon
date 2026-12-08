#include <QtTest>
#include <QApplication>
#include "SARibbonAccessoryBar.h"
#include "SARibbonApplicationButton.h"
#include "SARibbonBar.h"
#include "SARibbonMainWindow.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonTitleIconWidget.h"
#include <QAbstractButton>

/**
 * @brief System button bar as a region entry (plan 08 S4, defect C)
 * @details The system button bar no longer positions itself: it is the last entry
 *          of the title row trailing region, so every style reserves its width and
 *          no region control overlaps it. The bar's region table also feeds the
 *          main window hit-test lists.
 */
class TestSystemButtonRegion : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testSystemButtonsInRegion_data();
    void testSystemButtonsInRegion();
    void testNativeFrameHasNoSystemButtons();
};

void TestSystemButtonRegion::testSystemButtonsInRegion_data()
{
    QTest::addColumn< int >("style");
    QTest::addColumn< int >("directionInt");

    QTest::newRow("loose-ltr") << int(SARibbonBar::RibbonStyleLooseThreeRow) << int(Qt::LeftToRight);
    QTest::newRow("loose-rtl") << int(SARibbonBar::RibbonStyleLooseThreeRow) << int(Qt::RightToLeft);
    QTest::newRow("compact-ltr") << int(SARibbonBar::RibbonStyleCompactThreeRow) << int(Qt::LeftToRight);
    QTest::newRow("compact-rtl") << int(SARibbonBar::RibbonStyleCompactThreeRow) << int(Qt::RightToLeft);
}

void TestSystemButtonRegion::testSystemButtonsInRegion()
{
    QFETCH(int, style);
    QFETCH(int, directionInt);
    const Qt::LayoutDirection direction = Qt::LayoutDirection(directionInt);
    QApplication::setLayoutDirection(direction);
    SARibbonMainWindow window;
    SARibbonBar* bar = window.ribbonBar();
    QVERIFY(bar != nullptr);
    // The application button is opt-in since 3.0; install one so the width
    // accounting below still covers its region slot.
    bar->setApplicationButton(new SARibbonApplicationButton(bar));
    bar->setRibbonStyle(SARibbonBar::RibbonStyles(style));
    window.resize(1000, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QApplication::processEvents();

    SARibbonSystemButtonBar* systemBar = window.windowButtonBar();
    QVERIFY(systemBar != nullptr);
    QCOMPARE(systemBar->parentWidget(), static_cast< QWidget* >(bar));
    QVERIFY(systemBar->isVisibleTo(bar));

    // Caption buttons reach the window edge (full-height, no vertical inset): the
    // close fill must not look detached from the frame.
    if (direction == Qt::LeftToRight) {
        QCOMPARE(systemBar->geometry().right(), bar->width() - 1);
        QCOMPARE(systemBar->geometry().top(), 0);
        QCOMPARE(systemBar->height(), bar->titleBarHeight());
    } else {
        QCOMPARE(systemBar->geometry().left(), 0);
        QCOMPARE(systemBar->geometry().top(), 0);
        QCOMPARE(systemBar->height(), bar->titleBarHeight());
    }
    QVERIFY(bar->rect().contains(systemBar->geometry()));
    QVERIFY(systemBar->height() > 0);

    // No overlap with any other region control (defect C: every style reserves).
    QList< QWidget* > others;
    others.append(bar->quickAccessBar());
    others.append(bar->accessoryBar());
    others.append(bar->ribbonTabBar());
    others.append(bar->applicationButton());
    others.append(bar->titleIconWidget());
    for (QWidget* other : others) {
        if (other && other->isVisibleTo(bar) && !other->geometry().isEmpty()) {
            QVERIFY2(!systemBar->geometry().intersects(other->geometry()),
                     qPrintable(QStringLiteral("system button bar overlaps a region control")));
        }
    }

    // Defect C: every style reserves the system button width. In the merged
    // compact row the tab bar and accessory bar must stay on the inner side; in
    // the loose style the system buttons share the title row, so only the
    // minimum-width accounting can prove the reservation.
    const bool compact = bar->isCompactStyle();
    if (compact) {
        if (direction == Qt::LeftToRight) {
            QVERIFY(bar->ribbonTabBar()->geometry().right() < systemBar->geometry().left());
            QVERIFY(bar->accessoryBar()->geometry().right() < systemBar->geometry().left());
        } else {
            QVERIFY(bar->ribbonTabBar()->geometry().left() > systemBar->geometry().right());
            QVERIFY(bar->accessoryBar()->geometry().left() > systemBar->geometry().right());
        }
    }
    // The minimum width is per row (loose: max of the two rows; compact: one row).
    auto widthOf = [](QWidget* w) { return (w && w->isVisibleTo(w->parentWidget())) ? w->width() : 0; };
    const QMargins tabMargins = bar->ribbonTabBar()->tabMargin();
    const int tabBarWidth     = bar->ribbonTabBar()->sizeHint().width() + tabMargins.left() + tabMargins.right();
    int expectedMinimum = 0;
    if (compact) {
        expectedMinimum = widthOf(bar->quickAccessBar()) + widthOf(bar->accessoryBar())
                        + widthOf(bar->applicationButton()) + widthOf(bar->titleIconWidget())
                        + widthOf(systemBar) + tabBarWidth;
    } else {
        const int titleRow = widthOf(bar->quickAccessBar()) + widthOf(bar->titleIconWidget()) + widthOf(systemBar);
        const int tabRow   = widthOf(bar->applicationButton()) + tabBarWidth + widthOf(bar->accessoryBar());
        expectedMinimum     = qMax(titleRow, tabRow);
    }
    QVERIFY2(bar->minimumSizeHint().width() >= expectedMinimum,
             qPrintable(QStringLiteral("minimum width %1 < expected %2")
                            .arg(bar->minimumSizeHint().width())
                            .arg(expectedMinimum)));

    // Internal buttons stay inside the region entry.
    if (systemBar->closeButton()) {
        QVERIFY(systemBar->closeButton()->geometry().right() < systemBar->width());
    }

    QApplication::setLayoutDirection(Qt::LeftToRight);
}

void TestSystemButtonRegion::testNativeFrameHasNoSystemButtons()
{
    // Non-ribbon-frame window: no system button bar is created, and the remaining
    // region controls must not overlap in the loose style (G1 after S4).
    SARibbonMainWindow window(nullptr,
                              SARibbonMainWindowStyleFlag::UseRibbonMenuBar | SARibbonMainWindowStyleFlag::UseNativeFrame,
                              Qt::WindowFlags());
    SARibbonBar* bar = window.ribbonBar();
    QVERIFY(bar != nullptr);
    bar->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
    window.resize(1000, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QApplication::processEvents();

    QVERIFY(window.windowButtonBar() == nullptr);
    QList< QWidget* > widgets;
    widgets.append(bar->quickAccessBar());
    widgets.append(bar->accessoryBar());
    widgets.append(bar->ribbonTabBar());
    widgets.append(bar->applicationButton());
    widgets.append(bar->titleIconWidget());
    for (int i = 0; i < widgets.size(); ++i) {
        for (int j = i + 1; j < widgets.size(); ++j) {
            QWidget* a = widgets.at(i);
            QWidget* b = widgets.at(j);
            if (!a || !b || !a->isVisibleTo(bar) || !b->isVisibleTo(bar)) {
                continue;
            }
            QVERIFY2(!a->geometry().intersects(b->geometry()),
                     qPrintable(QStringLiteral("native frame: region controls overlap")));
        }
    }
}

QTEST_MAIN(TestSystemButtonRegion)

#include "tst_systemButtonRegion.moc"
