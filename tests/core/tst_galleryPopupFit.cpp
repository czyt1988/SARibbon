#include <QtTest>
#include <SARibbonCore/SARibbonCoreUtil.h>

/**
 * \if ENGLISH
 * @brief Unit tests for the shared gallery popup fitting helper
 * \endif
 *
 * \if CHINESE
 * @brief 共享画廊弹窗拟合函数的单元测试
 * \endif
 */
class TstGalleryPopupFit : public QObject
{
    Q_OBJECT

private slots:
    void picksNarrowestWidthThatFits();
    void usesMaxWidthWhenNothingFits();
    void sharesOneWidthAcrossGroups();
    void viewportInsetChangesColumnCount();
    void clampsMinMaxBounds();
};

void TstGalleryPopupFit::picksNarrowestWidthThatFits()
{
    QList< SA::GalleryPopupGroupMetrics > groups;
    SA::GalleryPopupGroupMetrics g;
    g.itemCount     = 30;
    g.cellWidth     = 80;
    g.cellHeight    = 80;
    g.titleHeight   = 12;
    g.viewportInset = 2;
    groups.append(g);

    // chrome: 18px horizontal, 48px vertical; the group viewport is 2px narrower
    const SA::GalleryPopupFit fit = SA::calcGalleryPopupFit(groups, 18, 48, 200, 792, 672);
    // 5 columns need a 400px viewport: 400 + 2 inset + 18 chrome = 420
    QCOMPARE(fit.width, 420);
    // 30 items / 5 columns = 6 rows
    QCOMPARE(fit.height, 48 + 12 + 6 * 80);
    QVERIFY(fit.fits);
}

void TstGalleryPopupFit::usesMaxWidthWhenNothingFits()
{
    QList< SA::GalleryPopupGroupMetrics > groups;
    SA::GalleryPopupGroupMetrics g;
    g.itemCount  = 400;
    g.cellWidth  = 80;
    g.cellHeight = 80;
    groups.append(g);

    const SA::GalleryPopupFit fit = SA::calcGalleryPopupFit(groups, 18, 30, 200, 700, 400);
    QCOMPARE(fit.width, 700);
    QVERIFY(!fit.fits);
    QVERIFY(fit.height > 400);
    // 700 - 18 chrome = 682 grid width -> 8 columns -> 50 rows
    QCOMPARE(fit.height, 30 + 50 * 80);
}

void TstGalleryPopupFit::sharesOneWidthAcrossGroups()
{
    QList< SA::GalleryPopupGroupMetrics > groups;
    SA::GalleryPopupGroupMetrics a;
    a.itemCount   = 10;
    a.cellWidth   = 50;
    a.cellHeight  = 50;
    a.titleHeight = 10;
    groups.append(a);
    SA::GalleryPopupGroupMetrics b;
    b.itemCount   = 21;
    b.cellWidth   = 50;
    b.cellHeight  = 50;
    b.titleHeight = 10;
    groups.append(b);

    // fixed width 300: grid 280 -> 5 columns for both; a is 2 rows, b is 5 rows
    const SA::GalleryPopupFit fit = SA::calcGalleryPopupFit(groups, 20, 0, 300, 300, 1000);
    QCOMPARE(fit.width, 300);
    QCOMPARE(fit.height, 10 + 2 * 50 + 10 + 5 * 50);
    QVERIFY(fit.fits);
}

void TstGalleryPopupFit::viewportInsetChangesColumnCount()
{
    QList< SA::GalleryPopupGroupMetrics > groups;
    SA::GalleryPopupGroupMetrics g;
    g.itemCount  = 10;
    g.cellWidth  = 80;
    g.cellHeight = 80;
    groups.append(g);

    // 400px grid width exactly holds 5 columns; a 2px group frame makes it 4
    QList< SA::GalleryPopupGroupMetrics > inset = groups;
    inset[ 0 ].viewportInset                    = 2;

    const SA::GalleryPopupFit noInset   = SA::calcGalleryPopupFit(groups, 0, 0, 400, 400, 1000);
    const SA::GalleryPopupFit withInset = SA::calcGalleryPopupFit(inset, 0, 0, 400, 400, 1000);
    QCOMPARE(noInset.height, 2 * 80);    // 5 columns, 2 rows
    QCOMPARE(withInset.height, 3 * 80);  // 4 columns, 3 rows
}

void TstGalleryPopupFit::clampsMinMaxBounds()
{
    QList< SA::GalleryPopupGroupMetrics > groups;
    SA::GalleryPopupGroupMetrics g;
    g.itemCount  = 1;
    g.cellWidth  = 40;
    g.cellHeight = 40;
    groups.append(g);

    // maxWidth below minWidth is raised to minWidth
    const SA::GalleryPopupFit fit = SA::calcGalleryPopupFit(groups, 0, 0, 300, 100, 1000);
    QCOMPARE(fit.width, 300);
    QVERIFY(fit.fits);

    // empty input still returns a valid width
    const SA::GalleryPopupFit empty = SA::calcGalleryPopupFit({}, 10, 10, 0, 0, 100);
    QCOMPARE(empty.width, 1);
}

QTEST_APPLESS_MAIN(TstGalleryPopupFit)
#include "tst_galleryPopupFit.moc"
