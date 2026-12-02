#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QWidget>
#include <memory>
#include "SARibbonBar.h"
#include "SARibbonAccessoryBar.h"
#include "SARibbonButtonRow.h"
#include "SARibbonCategory.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonTitleIconWidget.h"

/**
 * @brief Structural assertions for the four ribbon bar regions (plan 08 S0)
 * @details Deliberately asserts only relations, never absolute coordinates, so the
 *          same test runs on the Qt5 and Qt6 lanes (contract D5, decision 14).
 *          The absolute-coordinate and screenshot goldens live in
 *          tst_barRegionGolden.cpp and only run on the Qt6 lane.
 *
 *          Pre-refactor the layout still lives in the removed 2.x bar layout, which
 *          walks widgets with `QWidget::geometry().right()` as the next x, so
 *          adjacent controls share their last pixel. The non-overlap check
 *          therefore allows at most 1px of adjacency overlap for now; S3
 *          removes that artifact and this tolerance is tightened to zero there.
 */
namespace
{

struct BarCase
{
    SARibbonBar::RibbonStyles style;
    Qt::LayoutDirection direction;
};

const QList< BarCase >& allCases()
{
    static const QList< BarCase > cases = {
        { SARibbonBar::RibbonStyleLooseThreeRow, Qt::LeftToRight },
        { SARibbonBar::RibbonStyleLooseThreeRow, Qt::RightToLeft },
        { SARibbonBar::RibbonStyleCompactThreeRow, Qt::LeftToRight },
        { SARibbonBar::RibbonStyleCompactThreeRow, Qt::RightToLeft },
        { SARibbonBar::RibbonStyleLooseTwoRow, Qt::LeftToRight },
        { SARibbonBar::RibbonStyleLooseTwoRow, Qt::RightToLeft },
        { SARibbonBar::RibbonStyleCompactTwoRow, Qt::LeftToRight },
        { SARibbonBar::RibbonStyleCompactTwoRow, Qt::RightToLeft },
        { SARibbonBar::RibbonStyleLooseSingleRow, Qt::LeftToRight },
        { SARibbonBar::RibbonStyleLooseSingleRow, Qt::RightToLeft },
        { SARibbonBar::RibbonStyleCompactSingleRow, Qt::LeftToRight },
        { SARibbonBar::RibbonStyleCompactSingleRow, Qt::RightToLeft },
    };
    return cases;
}

QString caseName(const BarCase& c)
{
    QString style;
    if (SARibbonBar::isLooseStyle(c.style)) {
        style = QStringLiteral("loose");
    } else {
        style = QStringLiteral("compact");
    }
    if (SARibbonBar::isThreeRowStyle(c.style)) {
        style += QStringLiteral("-three");
    } else if (SARibbonBar::isTwoRowStyle(c.style)) {
        style += QStringLiteral("-two");
    } else {
        style += QStringLiteral("-single");
    }
    return style + (c.direction == Qt::LeftToRight ? QStringLiteral("-ltr") : QStringLiteral("-rtl"));
}

void populateBar(SARibbonBar& bar)
{
    bar.addCategoryPage(QStringLiteral("Home"));
    bar.addCategoryPage(QStringLiteral("Edit"));
    bar.addCategoryPage(QStringLiteral("View"));
    // Deterministic action texts so the bar's size hints do not depend on theme icons.
    QAction* qa1 = new QAction(QStringLiteral("Save"), &bar);
    QAction* qa2 = new QAction(QStringLiteral("Undo"), &bar);
    bar.quickAccessBar()->addAction(qa1);
    bar.quickAccessBar()->addAction(qa2);
    QAction* r1 = new QAction(QStringLiteral("Help"), &bar);
    bar.accessoryBar()->addAction(r1);
}

std::unique_ptr< SARibbonBar > makeBar(const BarCase& c, const QSize& size = QSize(1000, 320))
{
    QApplication::setLayoutDirection(c.direction);
    std::unique_ptr< SARibbonBar > bar(new SARibbonBar());
    bar->setFont(QFont(QStringLiteral("SimSun"), 9));
    populateBar(*bar);
    bar->setRibbonStyle(c.style);
    bar->resize(size);
    bar->show();
    QApplication::processEvents();
    return bar;
}

struct NamedWidget
{
    QString tag;
    QWidget* widget;
};

QList< NamedWidget > visibleRegionWidgets(SARibbonBar* bar)
{
    const QList< NamedWidget > all = {
        { QStringLiteral("titleIcon"), bar->titleIconWidget() },
        { QStringLiteral("applicationButton"), bar->applicationButton() },
        { QStringLiteral("quickAccessBar"), bar->quickAccessBar() },
        { QStringLiteral("tabBar"), bar->ribbonTabBar() },
        { QStringLiteral("accessoryBar"), bar->accessoryBar() },
    };
    QList< NamedWidget > out;
    for (const NamedWidget& nw : all) {
        if (nw.widget && nw.widget->isVisibleTo(bar) && !nw.widget->geometry().isEmpty()) {
            out.append(nw);
        }
    }
    return out;
}

QString rectToString(const QRect& r)
{
    return QStringLiteral("%1,%2 %3x%4").arg(r.x()).arg(r.y()).arg(r.width()).arg(r.height());
}

}  // namespace

class TestBarRegions : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testNoRegionOverlap();
    void testLeadingAndTrailingEdges();
    void testRowBands();
    void testTabBarBetweenApplicationButtonAndTrailingGroup();
    void testQuickAccessBarOrder();
    void testMinimumWidthHint();
    void testTitleIconHiddenWhenApplicationButtonExpands();
    void testCornerWidgetRegions();
    void testAddRemoveButtonRow();
    void testTabBarScalePolicy();
    void testCompactVerticalExpansion();
};

void TestBarRegions::testNoRegionOverlap()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        const QList< NamedWidget > widgets = visibleRegionWidgets(bar.get());
        for (int i = 0; i < widgets.size(); ++i) {
            for (int j = i + 1; j < widgets.size(); ++j) {
                const QRect a = widgets.at(i).widget->geometry();
                const QRect b = widgets.at(j).widget->geometry();
                const QRect inter = a.intersected(b);
                const int overlapArea = inter.isEmpty() ? 0 : inter.width() * inter.height();
                QVERIFY2(inter.isEmpty(),
                         qPrintable(QStringLiteral("%1: %2 [%3] overlaps %4 [%5] by %6px")
                                        .arg(caseName(c),
                                             widgets.at(i).tag,
                                             rectToString(a),
                                             widgets.at(j).tag,
                                             rectToString(b))
                                        .arg(overlapArea)));
            }
        }
    }
}

void TestBarRegions::testLeadingAndTrailingEdges()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        const QMargins border = bar->contentsMargins();
        QWidget* accessoryGroup   = bar->accessoryBar();
        QVERIFY(accessoryGroup && accessoryGroup->isVisibleTo(bar.get()));
        const int lastX  = bar->width() - 1 - border.right();
        const int firstX = border.left();
        // S3 target: both styles put the trailing group flush against the border
        // (the loose style's 1px offset was defect A and is gone).
        if (c.direction == Qt::LeftToRight) {
            QCOMPARE(accessoryGroup->geometry().right(), lastX);
        } else {
            QCOMPARE(accessoryGroup->geometry().left(), firstX);
        }
    }
}

void TestBarRegions::testRowBands()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        const QMargins border = bar->contentsMargins();
        const int titleTop    = border.top();
        const int titleBottom = titleTop + bar->titleBarHeight() - 1;
        const bool loose      = SARibbonBar::isLooseStyle(c.style);
        const QRect barRect   = bar->rect();

        for (const NamedWidget& nw : visibleRegionWidgets(bar.get())) {
            const QRect g = nw.widget->geometry();
            QVERIFY2(barRect.contains(g),
                     qPrintable(QStringLiteral("%1: %2 [%3] outside bar %4")
                                    .arg(caseName(c), nw.tag, rectToString(g), rectToString(barRect))));
            if (loose) {
                // Loose style keeps title-row controls in the title band and tab-row
                // controls below it.
                const bool isTitleRow = (nw.tag == QLatin1String("titleIcon"))
                                     || (nw.tag == QLatin1String("quickAccessBar"));
                if (isTitleRow) {
                    QVERIFY2(g.top() >= titleTop && g.bottom() <= titleBottom,
                             qPrintable(QStringLiteral("%1: %2 [%3] not inside title band [%4..%5]")
                                            .arg(caseName(c), nw.tag, rectToString(g))
                                            .arg(titleTop)
                                            .arg(titleBottom)));
                } else if (nw.tag != QLatin1String("applicationButton")) {
                    QVERIFY2(g.top() >= titleBottom,
                             qPrintable(QStringLiteral("%1: %2 [%3] not inside tab band (title bottom %4)")
                                            .arg(caseName(c), nw.tag, rectToString(g))
                                            .arg(titleBottom)));
                }
            } else {
                // Compact style shares one row: every control lives in the title band.
                QVERIFY2(g.top() >= titleTop && g.bottom() <= titleBottom,
                         qPrintable(QStringLiteral("%1: %2 [%3] not inside compact title band [%4..%5]")
                                        .arg(caseName(c), nw.tag, rectToString(g))
                                        .arg(titleTop)
                                        .arg(titleBottom)));
            }
        }
    }
}

void TestBarRegions::testTabBarBetweenApplicationButtonAndTrailingGroup()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        QWidget* tabBar     = bar->ribbonTabBar();
        QWidget* appBtn     = bar->applicationButton();
        QWidget* accessoryGroup = bar->accessoryBar();
        QVERIFY(tabBar);
        if (c.direction == Qt::LeftToRight) {
            QVERIFY2(tabBar->geometry().left() >= appBtn->geometry().right(),
                     qPrintable(QStringLiteral("%1: tabbar [%2] left of app button [%3]")
                                    .arg(caseName(c), rectToString(tabBar->geometry()), rectToString(appBtn->geometry()))));
            QVERIFY2(accessoryGroup->geometry().left() >= tabBar->geometry().right()
                         || !accessoryGroup->isVisibleTo(bar.get()),
                     qPrintable(QStringLiteral("%1: right group [%2] left of tabbar [%3]")
                                    .arg(caseName(c),
                                         rectToString(accessoryGroup->geometry()),
                                         rectToString(tabBar->geometry()))));
        } else {
            QVERIFY2(tabBar->geometry().right() <= appBtn->geometry().left(),
                     qPrintable(QStringLiteral("%1: tabbar [%2] right of app button [%3]")
                                    .arg(caseName(c), rectToString(tabBar->geometry()), rectToString(appBtn->geometry()))));
        }
    }
}

void TestBarRegions::testQuickAccessBarOrder()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        QWidget* qab = bar->quickAccessBar();
        QWidget* appBtn = bar->applicationButton();
        QVERIFY(qab && qab->isVisibleTo(bar.get()));
        if (SARibbonBar::isLooseStyle(c.style)) {
            // Loose style: quick access bar lives on the title row, application
            // button on the tab row, so they must never share vertical space.
            QVERIFY2(qab->geometry().bottom() < appBtn->geometry().top(),
                     qPrintable(QStringLiteral("%1: qab [%2] app button [%3] share rows")
                                    .arg(caseName(c), rectToString(qab->geometry()), rectToString(appBtn->geometry()))));
            // Within the title row the quick access bar follows the title icon.
            QWidget* titleIcon = bar->titleIconWidget();
            if (titleIcon && titleIcon->isVisibleTo(bar.get())) {
                if (c.direction == Qt::LeftToRight) {
                    QVERIFY(qab->geometry().left() >= titleIcon->geometry().right());
                } else {
                    QVERIFY(qab->geometry().right() <= titleIcon->geometry().left());
                }
            }
        }
    }
}

void TestBarRegions::testMinimumWidthHint()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        // S3 target: SARibbonBar itself owns the width contract (the deleted
        // QLayout no longer exists) and every region entry is accounted for.
        const int minWidth = bar->minimumSizeHint().width();
        QVERIFY(bar->layout() == nullptr);
        QVERIFY2(minWidth >= bar->ribbonTabBar()->minimumSizeHint().width(),
                 qPrintable(QStringLiteral("%1: minimumSizeHint %2 < tabbar hint %3")
                                .arg(caseName(c))
                                .arg(minWidth)
                                .arg(bar->ribbonTabBar()->minimumSizeHint().width())));
        int regionWidths = 0;
        const QList< QWidget* > regionWidgets = {
            bar->applicationButton(), bar->quickAccessBar(), bar->accessoryBar(), bar->titleIconWidget()
        };
        for (QWidget* w : regionWidgets) {
            if (w && w->isVisibleTo(bar.get())) {
                regionWidths += w->width();
            }
        }
        QVERIFY2(minWidth >= regionWidths,
                 qPrintable(QStringLiteral("%1: minimumSizeHint %2 < visible region widths %3")
                                .arg(caseName(c))
                                .arg(minWidth)
                                .arg(regionWidths)));
    }
}

void TestBarRegions::testTitleIconHiddenWhenApplicationButtonExpands()
{
    QApplication::setLayoutDirection(Qt::LeftToRight);
    std::unique_ptr< SARibbonBar > bar(new SARibbonBar());
    populateBar(*bar);
    bar->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
    bar->setApplicationButtonVerticalExpansion(true);
    bar->resize(1000, 320);
    bar->show();
    QApplication::processEvents();
    QVERIFY(!bar->titleIconWidget()->isVisibleTo(bar.get()));
    QVERIFY(bar->applicationButton()->isVisibleTo(bar.get()));
    QVERIFY(bar->applicationButton()->height() > bar->titleBarHeight());
}

void TestBarRegions::testCornerWidgetRegions()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        QWidget* cornerTL = new QWidget(bar.get());
        cornerTL->setFixedSize(24, 24);
        QWidget* cornerTR = new QWidget(bar.get());
        cornerTR->setFixedSize(24, 24);
        bar->setCornerWidget(cornerTL, Qt::TopLeftCorner);
        bar->setCornerWidget(cornerTR, Qt::TopRightCorner);
        cornerTL->show();
        cornerTR->show();
        QApplication::processEvents();

        const QMargins border = bar->contentsMargins();
        const int lastX       = bar->width() - 1 - border.right();
        const int firstX      = border.left();
        // The region table owns the corner widgets; QMenuBar must not move them.
        if (c.direction == Qt::LeftToRight) {
            QCOMPARE(cornerTL->geometry().left(), firstX);
            QCOMPARE(cornerTR->geometry().right(), lastX);
        } else {
            QCOMPARE(cornerTL->geometry().right(), lastX);
            QCOMPARE(cornerTR->geometry().left(), firstX);
        }
        QCOMPARE(cornerTL->geometry().top(), border.top() + 1);
        if (SARibbonBar::isLooseStyle(c.style)) {
            QCOMPARE(cornerTR->geometry().top(), border.top() + bar->titleBarHeight() + 1);
        } else {
            QCOMPARE(cornerTR->geometry().top(), border.top() + 1);
        }
        QWidget* titleIcon = bar->titleIconWidget();
        if (titleIcon && titleIcon->isVisibleTo(bar.get())) {
            if (c.direction == Qt::LeftToRight) {
                QVERIFY(cornerTL->geometry().right() < titleIcon->geometry().left());
            } else {
                QVERIFY(cornerTL->geometry().left() > titleIcon->geometry().right());
            }
        }
    }
}

void TestBarRegions::testAddRemoveButtonRow()
{
    using Region = SARibbon::Core::SARibbonBarRegion;
    std::unique_ptr< SARibbonBar > bar = makeBar({ SARibbonBar::RibbonStyleLooseThreeRow, Qt::LeftToRight });
    SARibbonButtonRow* trailing = bar->addButtonRow(Region::TabRowTrailing);
    QVERIFY(trailing != nullptr);
    trailing->addAction(new QAction(QStringLiteral("T1"), trailing));
    SARibbonButtonRow* leading = bar->addButtonRow(Region::TitleRowLeading);
    QVERIFY(leading != nullptr);
    leading->addAction(new QAction(QStringLiteral("L1"), leading));
    QApplication::processEvents();

    QCOMPARE(bar->buttonRows(Region::TabRowTrailing), QList< SARibbonButtonRow* >({ trailing }));
    QCOMPARE(bar->buttonRows(Region::TitleRowLeading), QList< SARibbonButtonRow* >({ leading }));
    QVERIFY(trailing->isVisibleTo(bar.get()));
    QVERIFY(leading->isVisibleTo(bar.get()));
    // User rows sit in the user segment: title-leading after the quick access
    // bar, tab-trailing before the accessory bar.
    QVERIFY(leading->geometry().left() > bar->quickAccessBar()->geometry().right());
    QVERIFY(trailing->geometry().right() < bar->accessoryBar()->geometry().left());

    QVERIFY(bar->removeButtonRow(trailing));
    QVERIFY(bar->buttonRows(Region::TabRowTrailing).isEmpty());
    QVERIFY(bar->removeButtonRow(leading));
    QVERIFY(bar->buttonRows(Region::TitleRowLeading).isEmpty());
    QVERIFY(!bar->removeButtonRow(trailing));
}

void TestBarRegions::testTabBarScalePolicy()
{
    using Policy = SARibbon::Core::SARibbonBarTabBarScalePolicy;
    const auto minimumTabBarWidth = [](SARibbonBar* bar) {
        const QMargins margins = bar->ribbonTabBar()->tabMargin();
        return bar->ribbonTabBar()->sizeHint().width() + margins.left() + margins.right();
    };

    std::unique_ptr< SARibbonBar > loose = makeBar({ SARibbonBar::RibbonStyleLooseThreeRow, Qt::LeftToRight });
    QCOMPARE(loose->tabBarScalePolicy(), Policy::Fill);
    loose->setTabBarScalePolicy(Policy::FitContent);
    QCOMPARE(loose->tabBarScalePolicy(), Policy::FitContent);
    QCOMPARE(loose->ribbonTabBar()->width(), minimumTabBarWidth(loose.get()));
    loose->setTabBarScalePolicy(Policy::Fill);
    QVERIFY(loose->ribbonTabBar()->width() > minimumTabBarWidth(loose.get()));

    std::unique_ptr< SARibbonBar > compact = makeBar({ SARibbonBar::RibbonStyleCompactThreeRow, Qt::LeftToRight });
    QCOMPARE(compact->tabBarScalePolicy(), Policy::FitContent);
    QCOMPARE(compact->ribbonTabBar()->width(), minimumTabBarWidth(compact.get()));
    compact->setTabBarScalePolicy(Policy::Fill);
    QVERIFY(compact->ribbonTabBar()->width() > minimumTabBarWidth(compact.get()));
}

void TestBarRegions::testCompactVerticalExpansion()
{
    std::unique_ptr< SARibbonBar > bar = makeBar({ SARibbonBar::RibbonStyleCompactThreeRow, Qt::LeftToRight });
    bar->setApplicationButtonVerticalExpansion(true);
    QApplication::processEvents();
    QVERIFY(!bar->titleIconWidget()->isVisibleTo(bar.get()));
    QWidget* app = bar->applicationButton();
    QVERIFY(app->isVisibleTo(bar.get()));
    // Compact merges the rows, so the expanded button fills the single row.
    QVERIFY(app->height() >= bar->titleBarHeight() - 2);
    QVERIFY(app->geometry().right() < bar->ribbonTabBar()->geometry().left());
}

QTEST_MAIN(TestBarRegions)

#include "tst_barRegions.moc"
