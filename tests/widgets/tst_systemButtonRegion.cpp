#include <QtTest>
#include <QApplication>
#include "SARibbonAccessoryBar.h"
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
    bar->setRibbonStyle(SARibbonBar::RibbonStyles(style));
    window.resize(1000, 600);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QApplication::processEvents();

    SARibbonSystemButtonBar* systemBar = window.windowButtonBar();
    QVERIFY(systemBar != nullptr);
    QCOMPARE(systemBar->parentWidget(), static_cast< QWidget* >(bar));
    QVERIFY(systemBar->isVisibleTo(bar));

    const QMargins border = bar->contentsMargins();
    if (direction == Qt::LeftToRight) {
        QCOMPARE(systemBar->geometry().right(), bar->width() - 1 - border.right());
    } else {
        QCOMPARE(systemBar->geometry().left(), border.left());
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
    int visibleWidths = systemBar->width();
    for (QWidget* w : { static_cast< QWidget* >(bar->quickAccessBar()),
                        static_cast< QWidget* >(bar->accessoryBar()),
                        static_cast< QWidget* >(bar->applicationButton()),
                        static_cast< QWidget* >(bar->titleIconWidget()) }) {
        if (w && w->isVisibleTo(bar)) {
            visibleWidths += w->width();
        }
    }
    const QMargins tabMargins = bar->ribbonTabBar()->tabMargin();
    visibleWidths += bar->ribbonTabBar()->sizeHint().width() + tabMargins.left() + tabMargins.right();
    QVERIFY2(bar->minimumSizeHint().width() >= visibleWidths,
             qPrintable(QStringLiteral("minimum width %1 < visible region widths %2")
                            .arg(bar->minimumSizeHint().width())
                            .arg(visibleWidths)));

    // Internal buttons stay inside the region entry.
    if (systemBar->closeButton()) {
        QVERIFY(systemBar->closeButton()->geometry().right() < systemBar->width());
    }

    QApplication::setLayoutDirection(Qt::LeftToRight);
}

QTEST_MAIN(TestSystemButtonRegion)

#include "tst_systemButtonRegion.moc"
