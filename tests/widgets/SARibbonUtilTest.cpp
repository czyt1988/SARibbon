#include <QtTest>
#include <QApplication>
#include <QIcon>
#include <QPixmap>
#include "SARibbonGlobal.h"
#include "SARibbonUtil.h"

class SARibbonUtilTest : public QObject
{
    Q_OBJECT

private slots:
    void testSaIsRTL();
    void testSaMirrorX();
    void testIconToPixmapUsesDevicePixelRatio();
};

void SARibbonUtilTest::testSaIsRTL()
{
    // Test LTR mode (default)
    QApplication::setLayoutDirection(Qt::LeftToRight);
    QVERIFY(!SA::saIsRTL());

    // Test RTL mode
    QApplication::setLayoutDirection(Qt::RightToLeft);
    QVERIFY(SA::saIsRTL());

    // Reset to LTR
    QApplication::setLayoutDirection(Qt::LeftToRight);
}

void SARibbonUtilTest::testSaMirrorX()
{
    // Test LTR mode
    QApplication::setLayoutDirection(Qt::LeftToRight);
    QCOMPARE(SA::saMirrorX(10, 100, 20), 10);
    QCOMPARE(SA::saMirrorX(0, 100, 10), 0);
    QCOMPARE(SA::saMirrorX(70, 100, 30), 70);

    // Test RTL mode
    QApplication::setLayoutDirection(Qt::RightToLeft);
    // Formula: containerWidth - x - elementWidth
    QCOMPARE(SA::saMirrorX(10, 100, 20), 100 - 10 - 20); // 70
    QCOMPARE(SA::saMirrorX(0, 100, 10), 100 - 0 - 10); // 90
    QCOMPARE(SA::saMirrorX(70, 100, 30), 100 - 70 - 30); // 0

    // Reset to LTR
    QApplication::setLayoutDirection(Qt::LeftToRight);
}

void SARibbonUtilTest::testIconToPixmapUsesDevicePixelRatio()
{
    const QIcon icon(QStringLiteral(QT_TESTCASE_SOURCEDIR "/../../src/widgets/resource/define-color.svg"));
    QVERIFY(!icon.isNull());

    const QSize logicalSize(20, 20);
    const QList< qreal > ratios{ 1.25, 1.5, 2.0 };
    for (const qreal dpr : ratios) {
        const QPixmap pixmap = SA::iconToPixmap(icon, logicalSize, dpr);

        QCOMPARE(pixmap.devicePixelRatio(), dpr);
        QCOMPARE(pixmap.size(), QSize(qRound(logicalSize.width() * dpr), qRound(logicalSize.height() * dpr)));

        const QImage image = pixmap.toImage();
        QVERIFY(!image.isNull());
        int paintedPixels = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < image.width(); ++x) {
                paintedPixels += (qAlpha(image.pixel(x, y)) > 0) ? 1 : 0;
            }
        }
        QVERIFY2(paintedPixels > 0, "iconToPixmap returned an empty image");
    }
}

QTEST_MAIN(SARibbonUtilTest)

#include "SARibbonUtilTest.moc"
