#include <QtTest>
#include <QVector>
#include <SARibbonCore/SARibbonBarRegion.h>

/**
 * @brief Unit tests for SARibbonBarRegionLayoutEngine (plan 08 S1)
 * @details Pure core test: no widgets, no QApplication. Locks the seven
 *          placement rules of plan 08 section 5.3, including the minimum-width
 *          accounting fix for defect D and the RTL mirroring.
 */
namespace
{

using Engine = SARibbon::Core::SARibbonBarRegionLayoutEngine;
using Region = SARibbon::Core::SARibbonBarRegion;
using Policy = SARibbon::Core::SARibbonBarTabBarScalePolicy;

Engine::Item item(int width, int height, int rowSpan = 1)
{
    Engine::Item it;
    it.size = QSize(width, height);
    it.rowSpan = rowSpan;
    return it;
}

Engine::Input baseInput()
{
    Engine::Input in;
    in.barRect          = QRect(0, 0, 500, 100);
    in.border           = QMargins(0, 0, 0, 0);
    in.titleRowHeight   = 25;
    in.tabRowHeight     = 26;
    in.spacing          = 0;
    in.verticalInset    = 1;
    in.tabBarVisible    = true;
    in.tabBarMinimumWidth = 120;
    in.tabBarScale      = Policy::Fill;
    in.tabBarAlignment  = Qt::AlignLeft;
    return in;
}

Engine::Input fourRegionInput()
{
    Engine::Input in = baseInput();
    in.items[ int(Region::TitleRowLeading) ]  = { item(100, 23) };
    in.items[ int(Region::TitleRowTrailing) ] = { item(80, 23) };
    in.items[ int(Region::TabRowLeading) ]    = { item(40, 24) };
    in.items[ int(Region::TabRowTrailing) ]   = { item(60, 24) };
    return in;
}

}  // namespace

class TestBarRegionsSolver : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testEmptyInput();
    void testLooseLayout();
    void testLooseSpacing();
    void testRtlMirror();
    void testCompactMergedRow();
    void testCompactFitContentAlignment();
    void testTabBarScaleAndAlignment();
    void testRowSpanTwo();
    void testClamping();
    void testMinimumWidthAccountsEveryEntry();
    void testInset();
};

void TestBarRegionsSolver::testEmptyInput()
{
    Engine::Input in = baseInput();
    const Engine::Output out = Engine::solve(in);
    QVERIFY(out.tabBarRect.isValid());
    QCOMPARE(out.tabBarRect, QRect(0, 25, 500, 26));
    QCOMPARE(out.minimumWidth, 120);
    for (int i = 0; i < 4; ++i) {
        QVERIFY(out.itemRects[ i ].isEmpty());
    }
}

void TestBarRegionsSolver::testLooseLayout()
{
    const Engine::Input in = fourRegionInput();
    const Engine::Output out = Engine::solve(in);

    QCOMPARE(out.itemRects[ int(Region::TitleRowLeading) ].at(0), QRect(0, 1, 100, 23));
    QCOMPARE(out.itemRects[ int(Region::TitleRowTrailing) ].at(0), QRect(420, 1, 80, 23));
    QCOMPARE(out.itemRects[ int(Region::TabRowLeading) ].at(0), QRect(0, 26, 40, 24));
    QCOMPARE(out.itemRects[ int(Region::TabRowTrailing) ].at(0), QRect(440, 26, 60, 24));
    QCOMPARE(out.tabBarRect, QRect(40, 25, 400, 26));
    // Window title keeps the free band of the title row.
    QCOMPARE(out.titleTextRect, QRect(100, 0, 320, 25));
}

void TestBarRegionsSolver::testLooseSpacing()
{
    Engine::Input in = fourRegionInput();
    in.spacing = 5;
    const Engine::Output out = Engine::solve(in);
    QCOMPARE(out.itemRects[ int(Region::TitleRowLeading) ].at(0), QRect(0, 1, 100, 23));
    QCOMPARE(out.itemRects[ int(Region::TitleRowTrailing) ].at(0), QRect(420, 1, 80, 23));
    QCOMPARE(out.tabBarRect, QRect(45, 25, 390, 26));
    QCOMPARE(out.titleTextRect, QRect(105, 0, 310, 25));
}

void TestBarRegionsSolver::testRtlMirror()
{
    Engine::Input in = fourRegionInput();
    in.rightToLeft = true;
    const Engine::Output out = Engine::solve(in);
    // Leading group hugs the right edge, trailing group the left edge.
    QCOMPARE(out.itemRects[ int(Region::TitleRowLeading) ].at(0), QRect(400, 1, 100, 23));
    QCOMPARE(out.itemRects[ int(Region::TitleRowTrailing) ].at(0), QRect(0, 1, 80, 23));
    QCOMPARE(out.itemRects[ int(Region::TabRowLeading) ].at(0), QRect(460, 26, 40, 24));
    QCOMPARE(out.itemRects[ int(Region::TabRowTrailing) ].at(0), QRect(0, 26, 60, 24));
    QCOMPARE(out.tabBarRect, QRect(60, 25, 400, 26));
    QCOMPARE(out.titleTextRect, QRect(80, 0, 320, 25));
}

void TestBarRegionsSolver::testCompactMergedRow()
{
    Engine::Input in = fourRegionInput();
    in.tabsOnTitleRow = true;
    in.tabBarScale    = Policy::FitContent;
    const Engine::Output out = Engine::solve(in);

    // [title leading][tab leading][tab bar][tab trailing][title trailing]
    QCOMPARE(out.itemRects[ int(Region::TitleRowLeading) ].at(0), QRect(0, 1, 100, 23));
    QCOMPARE(out.itemRects[ int(Region::TabRowLeading) ].at(0), QRect(100, 1, 40, 23));
    QCOMPARE(out.tabBarRect, QRect(140, 1, 120, 23));
    QCOMPARE(out.itemRects[ int(Region::TabRowTrailing) ].at(0), QRect(360, 1, 60, 23));
    QCOMPARE(out.itemRects[ int(Region::TitleRowTrailing) ].at(0), QRect(420, 1, 80, 23));
    // Window title sits between the fit-content tab bar and the trailing group.
    QCOMPARE(out.titleTextRect, QRect(260, 0, 100, 25));
}

void TestBarRegionsSolver::testCompactFitContentAlignment()
{
    Engine::Input in = fourRegionInput();
    in.tabsOnTitleRow = true;
    in.tabBarScale    = Policy::FitContent;
    in.tabBarAlignment = Qt::AlignRight;
    Engine::Output out = Engine::solve(in);
    // Middle band is [140, 360); a 120-wide bar aligned right starts at 240.
    QCOMPARE(out.tabBarRect, QRect(240, 1, 120, 23));

    in.tabBarAlignment = Qt::AlignHCenter;
    out = Engine::solve(in);
    QCOMPARE(out.tabBarRect, QRect(190, 1, 120, 23));
}

void TestBarRegionsSolver::testTabBarScaleAndAlignment()
{
    Engine::Input in = baseInput();
    in.tabBarMinimumWidth = 120;
    in.tabBarAlignment    = Qt::AlignRight;
    // Fill ignores alignment: the tab bar owns the whole band.
    QCOMPARE(Engine::solve(in).tabBarRect, QRect(0, 25, 500, 26));

    in.tabBarScale = Policy::FitContent;
    QCOMPARE(Engine::solve(in).tabBarRect, QRect(380, 25, 120, 26));

    in.tabBarAlignment = Qt::AlignHCenter;
    QCOMPARE(Engine::solve(in).tabBarRect, QRect(190, 25, 120, 26));

    in.tabBarAlignment = Qt::AlignLeft;
    QCOMPARE(Engine::solve(in).tabBarRect, QRect(0, 25, 120, 26));
}

void TestBarRegionsSolver::testRowSpanTwo()
{
    Engine::Input in = baseInput();
    in.items[ int(Region::TitleRowLeading) ] = { item(100, 49, 2) };
    const Engine::Output out = Engine::solve(in);
    // A rowSpan=2 entry spans the title and tab rows, inset on both sides.
    QCOMPARE(out.itemRects[ int(Region::TitleRowLeading) ].at(0), QRect(0, 1, 100, 49));
}

void TestBarRegionsSolver::testClamping()
{
    Engine::Input in = baseInput();
    in.barRect = QRect(0, 0, 100, 100);
    in.items[ int(Region::TitleRowLeading) ] = { item(80, 23), item(80, 23) };
    in.items[ int(Region::TitleRowTrailing) ] = { item(60, 23) };
    const Engine::Output out = Engine::solve(in);

    const QRect first = out.itemRects[ int(Region::TitleRowLeading) ].at(0);
    const QRect second = out.itemRects[ int(Region::TitleRowLeading) ].at(1);
    const QRect trailing = out.itemRects[ int(Region::TitleRowTrailing) ].at(0);
    QCOMPARE(trailing, QRect(40, 1, 60, 23));
    QCOMPARE(first, QRect(0, 1, 40, 23));
    QCOMPARE(second.width(), 0);
    // Nothing overlaps, and the tab bar never gets a negative width.
    QVERIFY(out.tabBarRect.width() >= 0);
    QVERIFY(first.right() < trailing.left());
}

void TestBarRegionsSolver::testMinimumWidthAccountsEveryEntry()
{
    Engine::Input in = baseInput();
    in.spacing = 4;
    int expected = 120;  // tab bar minimum
    QCOMPARE(Engine::solve(in).minimumWidth, expected);

    in.items[ int(Region::TitleRowLeading) ] = { item(10, 23), item(20, 23) };
    expected += 10 + 20 + 4 * 2;  // two new entries and two new gaps
    QCOMPARE(Engine::solve(in).minimumWidth, expected);

    in.items[ int(Region::TitleRowTrailing) ] = { item(30, 23) };
    expected += 30 + 4;
    QCOMPARE(Engine::solve(in).minimumWidth, expected);

    in.items[ int(Region::TabRowLeading) ] = { item(40, 24) };
    expected += 40 + 4;
    QCOMPARE(Engine::solve(in).minimumWidth, expected);

    in.items[ int(Region::TabRowTrailing) ] = { item(50, 24) };
    expected += 50 + 4;
    QCOMPARE(Engine::solve(in).minimumWidth, expected);

    // Hiding the tab bar removes its contribution and one gap.
    in.tabBarVisible = false;
    QCOMPARE(Engine::solve(in).minimumWidth, expected - 120 - 4);

    // Border is part of the minimum width.
    in.border = QMargins(3, 0, 7, 0);
    QCOMPARE(Engine::solve(in).minimumWidth, expected - 120 - 4 + 10);
}

void TestBarRegionsSolver::testInset()
{
    Engine::Input in = fourRegionInput();
    in.verticalInset = 2;
    const Engine::Output out = Engine::solve(in);
    QCOMPARE(out.itemRects[ int(Region::TitleRowLeading) ].at(0), QRect(0, 2, 100, 21));
    QCOMPARE(out.itemRects[ int(Region::TabRowLeading) ].at(0), QRect(0, 27, 40, 22));
    QCOMPARE(out.tabBarRect, QRect(40, 25, 400, 26));
}

QTEST_GUILESS_MAIN(TestBarRegionsSolver)

#include "tst_barRegionsSolver.moc"
