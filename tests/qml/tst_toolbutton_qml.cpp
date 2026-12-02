#include <QtTest>
#include <QQuickView>
#include <QQuickItem>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QImage>
#include <QColor>
#include <QPainter>
#include <QTemporaryDir>
#include <QUrl>
#include <memory>
#include <SARibbonQml/SARibbonQmlGlobal.h>
#include <SARibbonQml/SARibbonQmlTheme.h>

/**
 * @brief Pixel regression for the MenuButtonPopup single-button painting model
 * @details The QML tool button used to paint a MenuButtonPopup as two adjacent
 *          Rectangle panels: the action zone carried its own rounded corners and
 *          (when checked) its own 1px border, so the menu boundary showed a
 *          full-width interior border line and the rounded corners left a seam.
 *          The widgets front end was already fixed to paint ONE button whose
 *          hover tint is clipped out of the whole-button panel (commit c599c28);
 *          this test pins the same model on the QML leaf.
 *
 *          A checked large MenuButtonPopup renders a static frame (no hover is
 *          required, which keeps the case reliable under the offscreen
 *          platform). The test reads the host-published hit zones, maps the
 *          zone boundary to scene pixels and asserts:
 *          1. the boundary row carries no text-color line (only the two outer
 *             frame pixels may be near the text color);
 *          2. the whole-button frame still exists on the outer edge.
 */
class TestToolButtonQml : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void checkedLargeMenuButtonPaintsOneFrame();

private:
    static int countNear(const QImage& img, int x0, int x1, int y, const QColor& color, int tolerance = 8);
};

int TestToolButtonQml::countNear(const QImage& img, int x0, int x1, int y, const QColor& color, int tolerance)
{
    if (y < 0 || y >= img.height()) {
        return 0;
    }
    x0 = qBound(0, x0, img.width());
    x1 = qBound(0, x1, img.width());
    int count = 0;
    for (int x = x0; x < x1; ++x) {
        const QRgb rgb = img.pixel(x, y);
        if (qAbs(qRed(rgb) - color.red()) <= tolerance && qAbs(qGreen(rgb) - color.green()) <= tolerance
            && qAbs(qBlue(rgb) - color.blue()) <= tolerance) {
            ++count;
        }
    }
    return count;
}

void TestToolButtonQml::checkedLargeMenuButtonPaintsOneFrame()
{
    QQmlEngine engine;
    saRibbonRegisterQmlTypes(&engine);

    // The host keeps TextBesideIcon only when the button carries an icon (an
    // icon-less large button falls back to TextOnly, which turns the whole
    // caption box into the menu zone). A throwaway PNG keeps the real large
    // layout without depending on an example asset.
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    QImage iconImage(16, 16, QImage::Format_ARGB32_Premultiplied);
    iconImage.fill(Qt::transparent);
    {
        QPainter painter(&iconImage);
        painter.fillRect(2, 2, 12, 12, QColor(Qt::darkGray));
    }
    const QString iconPath = tempDir.filePath(QStringLiteral("icon.png"));
    QVERIFY(iconImage.save(iconPath));
    const QString iconUrl = QUrl::fromLocalFile(iconPath).toString();

    // A standalone large button gives deterministic geometry: the host still
    // owns actionRect/menuRect, but no panel layout pass can move the item
    // between the hit-zone read and the grab.
    const QString src = QStringLiteral(R"QML(import QtQuick 2.12
import SARibbon 3.0
Item {
    width: 360
    height: 240
    RibbonAction {
        id: command
        text: "Checked"
        iconSource: "%1"
        checkable: true
        checked: true
    }
    RibbonToolButton {
        objectName: "checkedLarge"
        x: 20
        y: 20
        width: 160
        height: 160
        action: command
        proportion: Ribbon.Large
        // single-line caption: the text is vertically centered inside its
        // strip, so the zone-boundary row stays free of glyph ink and any
        // text-color pixels there can only come from a painted border
        wordWrap: false
        popupMode: Ribbon.MenuButtonPopup
        menuActions: [
            RibbonAction { text: "one" },
            RibbonAction { text: "two" }
        ]
    }
})QML")
                              .arg(iconUrl);

    QQmlComponent component(&engine);
    component.setData(src.toUtf8(), QUrl());
    std::unique_ptr< QObject > rootObj(component.create());
    QVERIFY2(rootObj, qPrintable(component.errorString()));
    auto* rootItem = qobject_cast< QQuickItem* >(rootObj.get());
    QVERIFY(rootItem);

    QQuickView view(&engine, nullptr);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.resize(360, 240);
    rootItem->setParentItem(view.contentItem());
    view.setContent(QUrl(), &component, rootObj.release());
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));

    auto* btn = view.rootObject()->findChild< QQuickItem* >(QStringLiteral("checkedLarge"));
    QVERIFY(btn);
    QTRY_VERIFY(btn->width() > 0 && btn->height() > 0);
    QTRY_VERIFY(btn->property("largeType").toBool());
    QTRY_VERIFY(btn->property("checked").toBool());
    QVERIFY(btn->property("hasMenu").toBool());

    // host-published hit zones, in the button's local coordinates
    const QRectF action = btn->property("actionRect").toRectF();
    const QRectF menu   = btn->property("menuRect").toRectF();
    QVERIFY(action.isValid());
    QVERIFY(menu.isValid());
    QVERIFY(action.height() > 2);
    QVERIFY(menu.height() > 2);
    QVERIFY(qAbs(action.height() - menu.top()) < 0.01);
    QVERIFY(menu.top() > 2 && menu.top() < btn->height() - 2);

    // Let the scene render the checked state, then sample the real frame.
    QTest::qWait(50);
    const QImage frame = view.grabWindow();
    QVERIFY(!frame.isNull());
    const qreal dpr = frame.devicePixelRatio() > 0 ? frame.devicePixelRatio() : 1.0;

    const QPointF btnTopLeft = btn->mapToScene(QPointF(0, 0));
    const QPointF menuTopLeft = btn->mapToScene(QPointF(menu.x(), menu.y()));
    const int left  = qRound(btnTopLeft.x() * dpr);
    const int right = qRound((btnTopLeft.x() + btn->width()) * dpr);
    const int top   = qRound(btnTopLeft.y() * dpr);
    const int boundary = qRound(menuTopLeft.y() * dpr);
    const QColor textColor = SARibbonQml::RibbonTheme::instance()->textColor();

    // ---- assertion 1: no interior border on the zone boundary ----
    // The old leaf painted the action-zone border along the shared edge; that
    // line is inside the button and must disappear. The check covers the row
    // on either side of the boundary because the border stroke may rasterize
    // one pixel above the published strip top.
    const int interiorLimit = 6;
    const int boundaryPixels = countNear(frame, left, right, boundary, textColor);
    const int abovePixels    = countNear(frame, left, right, boundary - 1, textColor);
    QVERIFY2(abovePixels <= interiorLimit,
             qPrintable(QStringLiteral("interior border line on the row above the zone boundary: %1 text-color pixels")
                            .arg(abovePixels)));
    QVERIFY2(boundaryPixels <= interiorLimit,
             qPrintable(QStringLiteral("interior border line on the zone boundary row: %1 text-color pixels")
                            .arg(boundaryPixels)));

    // ---- assertion 2: the whole-button outer frame is still painted ----
    // The rounded corners drop a few pixels; a solid checked frame must still
    // leave a line of nearly the button width on the top edge.
    const int frameTop     = countNear(frame, left, right, top, textColor);
    const int frameTopPlus = countNear(frame, left, right, top + 1, textColor);
    const int frameBest    = qMax(frameTop, frameTopPlus);
    QVERIFY2(frameBest >= (right - left) * 3 / 4,
             qPrintable(QStringLiteral("checked button must keep one outer frame: %1 of %2 text-color pixels")
                            .arg(frameBest)
                            .arg(right - left)));

    // the left edge column must carry the same frame (a one-sided paint bug
    // would still pass the top-edge count)
    int leftColumn = 0;
    for (int y = top; y < qRound((btnTopLeft.y() + btn->height()) * dpr); ++y) {
        if (y < 0 || y >= frame.height() || left < 0 || left >= frame.width()) {
            continue;
        }
        const QRgb rgb = frame.pixel(left, y);
        if (qAbs(qRed(rgb) - textColor.red()) <= 8 && qAbs(qGreen(rgb) - textColor.green()) <= 8
            && qAbs(qBlue(rgb) - textColor.blue()) <= 8) {
            ++leftColumn;
        }
    }
    QVERIFY2(leftColumn >= qRound(btn->height() * dpr) * 3 / 4,
             qPrintable(QStringLiteral("checked button must keep a left frame: %1 text-color pixels").arg(leftColumn)));
}

QTEST_MAIN(TestToolButtonQml)
#include "tst_toolbutton_qml.moc"
