#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QWidget>
#include <memory>
#include "SARibbonBar.h"
#include "SARibbonAccessoryBar.h"
#include "SARibbonApplicationButton.h"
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
 *          S3 onward the region table owns every rectangle, so the non-overlap
 *          check requires exactly zero overlap (adjacency is not overlap).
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
    // The application button is opt-in since 3.0, so the tests that exercise its region
    // slot have to install one explicitly.
    bar.setApplicationButton(new SARibbonApplicationButton(&bar));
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
    void testSpacingAndInset();
    void testVerticalExpansionNoOverlap();
    void testVerticalExpansionFollowsMergedState();
    void testApplicationButtonIsOptIn();
};

void TestBarRegions::testNoRegionOverlap()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        // Use the public region widget list (corners included) rather than a local
        // subset: a compressed entry must show up here, not silently disappear.
        QList< QWidget* > widgets;
        for (QWidget* w : bar->regionHitTestWidgets()) {
            if (w && w->isVisibleTo(bar.get())) {
                widgets.append(w);
            }
        }
        for (QWidget* w : widgets) {
            QVERIFY2(!w->geometry().isEmpty(),
                     qPrintable(QStringLiteral("%1: %2 has an empty geometry")
                                    .arg(caseName(c))
                                    .arg(w->objectName())));
        }
        for (int i = 0; i < widgets.size(); ++i) {
            for (int j = i + 1; j < widgets.size(); ++j) {
                const QRect a = widgets.at(i)->geometry();
                const QRect b = widgets.at(j)->geometry();
                const QRect inter = a.intersected(b);
                QVERIFY2(inter.isEmpty(),
                         qPrintable(QStringLiteral("%1: %2 [%3] overlaps %4 [%5]")
                                        .arg(caseName(c),
                                             widgets.at(i)->objectName(),
                                             rectToString(a),
                                             widgets.at(j)->objectName(),
                                             rectToString(b))));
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
    auto visibleWidth = [](QWidget* w) { return (w && w->isVisibleTo(w->parentWidget())) ? w->width() : 0; };
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        // S3 target: SARibbonBar itself owns the width contract (the deleted
        // QLayout no longer exists) and every region entry is accounted for.
        const int minWidth = bar->minimumSizeHint().width();
        QVERIFY(bar->layout() == nullptr);
        QVERIFY(minWidth >= bar->ribbonTabBar()->minimumSizeHint().width());

        // The minimum is per row: loose = max(title row, tab row), compact = one row.
        const QMargins tabMargins = bar->ribbonTabBar()->tabMargin();
        const int tabWidth        = bar->ribbonTabBar()->sizeHint().width() + tabMargins.left() + tabMargins.right();
        int expected = 0;
        if (SARibbonBar::isCompactStyle(c.style)) {
            expected = visibleWidth(bar->quickAccessBar()) + visibleWidth(bar->accessoryBar())
                     + visibleWidth(bar->applicationButton()) + visibleWidth(bar->titleIconWidget()) + tabWidth;
        } else {
            const int titleRow = visibleWidth(bar->titleIconWidget()) + visibleWidth(bar->quickAccessBar());
            const int tabRow   = visibleWidth(bar->applicationButton()) + tabWidth + visibleWidth(bar->accessoryBar());
            expected           = qMax(titleRow, tabRow);
        }
        QVERIFY2(minWidth >= expected,
                 qPrintable(QStringLiteral("%1: minimumSizeHint %2 < per-row expected %3")
                                .arg(caseName(c))
                                .arg(minWidth)
                                .arg(expected)));
        // Upper bound: the solver must not over-report either.
        QVERIFY2(minWidth <= expected + 4 * 8,
                 qPrintable(QStringLiteral("%1: minimumSizeHint %2 implausibly above per-row %3")
                                .arg(caseName(c))
                                .arg(minWidth)
                                .arg(expected)));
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

    // Turning the expansion off restores the icon the setter hid.
    bar->setApplicationButtonVerticalExpansion(false);
    QApplication::processEvents();
    QVERIFY(bar->titleIconWidget()->isVisibleTo(bar.get()));
    QVERIFY(bar->applicationButton()->height() <= bar->tabBarHeight());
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
    QVERIFY(!trailing->isVisibleTo(bar.get()));
    QVERIFY(bar->removeButtonRow(leading));
    QVERIFY(bar->buttonRows(Region::TitleRowLeading).isEmpty());
    QVERIFY(!leading->isVisibleTo(bar.get()));
    QVERIFY(!bar->removeButtonRow(trailing));

    // Extensibility gate (plan 08 §8 gate 4): the remaining two regions need
    // only a table entry — no geometry code changes.
    SARibbonButtonRow* tabLeadingRow = bar->addButtonRow(Region::TabRowLeading);
    SARibbonButtonRow* titleTrailingRow = bar->addButtonRow(Region::TitleRowTrailing);
    tabLeadingRow->addAction(new QAction(QStringLiteral("TL1"), tabLeadingRow));
    titleTrailingRow->addAction(new QAction(QStringLiteral("TT1"), titleTrailingRow));
    QApplication::processEvents();
    QVERIFY(tabLeadingRow->geometry().top() >= bar->titleBarHeight());
    QCOMPARE(titleTrailingRow->geometry().right(), bar->width() - 1 - bar->contentsMargins().right());
    QVERIFY(bar->removeButtonRow(tabLeadingRow));
    QVERIFY(bar->removeButtonRow(titleTrailingRow));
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
    QWidget* app                       = bar->applicationButton();
    // Pre-refactor the compact style ignored the switch completely (title icon
    // stayed visible, button kept the single-row height): assert both effects.
    QVERIFY(bar->titleIconWidget()->isVisibleTo(bar.get()));
    bar->setApplicationButtonVerticalExpansion(true);
    QApplication::processEvents();
    QVERIFY(!bar->titleIconWidget()->isVisibleTo(bar.get()));
    QVERIFY(app->isVisibleTo(bar.get()));
    // Compact merges the rows, so the expanded button fills the single row.
    QVERIFY(app->height() >= bar->titleBarHeight() - 2);
    QVERIFY(app->geometry().right() < bar->ribbonTabBar()->geometry().left());

    // Round trip: turning the switch off restores the icon and the single-row layout.
    bar->setApplicationButtonVerticalExpansion(false);
    QApplication::processEvents();
    QVERIFY(bar->titleIconWidget()->isVisibleTo(bar.get()));
    QVERIFY(app->height() <= bar->titleBarHeight());
}

void TestBarRegions::testSpacingAndInset()
{
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        const QMargins border = bar->contentsMargins();
        const int spacing     = 2;
        const int inset       = 1;
        const bool loose      = SARibbonBar::isLooseStyle(c.style);
        QWidget* titleIcon    = bar->titleIconWidget();
        QWidget* app          = bar->applicationButton();
        QWidget* tabBar       = bar->ribbonTabBar();
        QWidget* qab          = bar->quickAccessBar();
        QWidget* accessory    = bar->accessoryBar();

        auto gap = [&c](QWidget* left, QWidget* right) {
            if (c.direction == Qt::LeftToRight) {
                return right->geometry().left() - left->geometry().right() - 1;
            }
            return left->geometry().left() - right->geometry().right() - 1;
        };

        // Every rowSpan=1 entry is inset 1px from the top and bottom of its row.
        QCOMPARE(titleIcon->geometry().top(), border.top() + inset);
        QCOMPARE(titleIcon->geometry().height(), bar->titleBarHeight() - 2 * inset);
        QCOMPARE(tabBar->geometry().height(), loose ? bar->tabBarHeight() : bar->titleBarHeight() - 2 * inset);
        if (loose) {
            // Title row: title icon -> quick access bar; tab row: app -> tab bar -> accessory.
            QVERIFY2(gap(titleIcon, qab) == spacing, qPrintable(caseName(c)));
            QVERIFY2(gap(app, tabBar) == spacing, qPrintable(caseName(c)));
            QVERIFY2(gap(tabBar, accessory) == spacing, qPrintable(caseName(c)));
            QCOMPARE(app->geometry().height(), bar->tabBarHeight() - 2 * inset);
            QCOMPARE(accessory->geometry().height(), bar->tabBarHeight() - 2 * inset);
        } else {
            // Compact merged row: title icon -> app -> tab bar; qab -> accessory.
            QVERIFY2(gap(titleIcon, app) == spacing, qPrintable(caseName(c)));
            QVERIFY2(gap(app, tabBar) == spacing, qPrintable(caseName(c)));
            QVERIFY2(gap(qab, accessory) == spacing, qPrintable(caseName(c)));
            QCOMPARE(app->geometry().height(), bar->titleBarHeight() - 2 * inset);
            QCOMPARE(accessory->geometry().height(), bar->titleBarHeight() - 2 * inset);
        }
    }
}

void TestBarRegions::testVerticalExpansionNoOverlap()
{
    // Regression guard for the loose-style expansion: the expanded application
    // button spans both rows, so the tab row must reserve its width. Before the
    // fix the tab bar started at x=0 and the first tabs were drawn on top of it.
    for (const BarCase& c : allCases()) {
        std::unique_ptr< SARibbonBar > bar = makeBar(c);
        bar->setApplicationButtonVerticalExpansion(true);
        QApplication::processEvents();

        QWidget* app = bar->applicationButton();
        QVERIFY(app && app->isVisibleTo(bar.get()));
        if (SARibbonBar::isLooseStyle(c.style)) {
            QCOMPARE(app->geometry().top(), bar->contentsMargins().top() + 1);
            QCOMPARE(app->geometry().height(), bar->titleBarHeight() + bar->tabBarHeight() - 2);
        }
        // No region widget may intersect the application button.
        for (QWidget* w : bar->regionHitTestWidgets()) {
            if (!w || w == app || !w->isVisibleTo(bar.get())) {
                continue;
            }
            QVERIFY2(!w->geometry().intersects(app->geometry()),
                     qPrintable(QStringLiteral("%1: %2 [%3] overlaps expanded app button [%4]")
                                    .arg(caseName(c))
                                    .arg(w->objectName(), rectToString(w->geometry()), rectToString(app->geometry()))));
        }
        // And no two region widgets may overlap each other.
        QList< QWidget* > widgets;
        for (QWidget* w : bar->regionHitTestWidgets()) {
            if (w && w->isVisibleTo(bar.get())) {
                widgets.append(w);
            }
        }
        for (int i = 0; i < widgets.size(); ++i) {
            for (int j = i + 1; j < widgets.size(); ++j) {
                QVERIFY2(!widgets.at(i)->geometry().intersects(widgets.at(j)->geometry()),
                         qPrintable(QStringLiteral("%1: %2 overlaps %3")
                                        .arg(caseName(c), widgets.at(i)->objectName(), widgets.at(j)->objectName())));
            }
        }
    }
}

void TestBarRegions::testVerticalExpansionFollowsMergedState()
{
    // The row reservation must follow the actual merged state (tabOnTitle), not
    // the style: the two are independent public properties.
    struct Case
    {
        SARibbonBar::RibbonStyles style;
        bool tabOnTitle;
    };
    const QList< Case > cases = {
        { SARibbonBar::RibbonStyleLooseThreeRow, true },    // loose but merged → one row, no spacer
        { SARibbonBar::RibbonStyleCompactThreeRow, false }, // compact but two rows → spacer needed
    };
    for (const Case& tc : cases) {
        std::unique_ptr< SARibbonBar > bar = makeBar({ tc.style, Qt::LeftToRight });
        bar->setTabOnTitle(tc.tabOnTitle);
        bar->setApplicationButtonVerticalExpansion(true);
        QApplication::processEvents();

        QWidget* app = bar->applicationButton();
        QVERIFY(app && app->isVisibleTo(bar.get()));
        QList< QWidget* > widgets;
        for (QWidget* w : bar->regionHitTestWidgets()) {
            if (w && w->isVisibleTo(bar.get())) {
                widgets.append(w);
            }
        }
        for (int i = 0; i < widgets.size(); ++i) {
            for (int j = i + 1; j < widgets.size(); ++j) {
                QVERIFY2(!widgets.at(i)->geometry().intersects(widgets.at(j)->geometry()),
                         qPrintable(QStringLiteral("%1 tabOnTitle=%2: %3 overlaps %4")
                                        .arg(QString::number(int(tc.style)),
                                             QString::number(tc.tabOnTitle),
                                             widgets.at(i)->objectName(),
                                             widgets.at(j)->objectName())));
            }
        }
        if (!tc.tabOnTitle && !SARibbonBar::isCompactStyle(tc.style)) {
            // Two independent rows: the tab row starts after the expanded button.
            QVERIFY(bar->ribbonTabBar()->geometry().left() > app->geometry().right());
        }
    }
}

/**
 * @brief The application button is opt-in since 3.0
 * @details A default empty application button in the title row looks like a defect, so the
 *          bar no longer builds one. Applications that want the Office-style "File" entry
 *          install their own button through setApplicationButton().
 */
void TestBarRegions::testApplicationButtonIsOptIn()
{
    SARibbonBar bar;
    QVERIFY2(bar.applicationButton() == nullptr, "no application button is created by default");

    auto* button = new SARibbonApplicationButton();
    bar.setApplicationButton(button);
    QCOMPARE(bar.applicationButton(), static_cast< QAbstractButton* >(button));

    bar.setApplicationButton(nullptr);
    QVERIFY(bar.applicationButton() == nullptr);
}

QTEST_MAIN(TestBarRegions)

#include "tst_barRegions.moc"
