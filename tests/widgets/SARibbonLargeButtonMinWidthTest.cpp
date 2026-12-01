#include <QtTest>
#include <QApplication>
#include <QAction>
#include <QFontMetrics>
#include <QLayoutItem>
#include "SARibbonPanel.h"
#include "SARibbonPanelLayout.h"
#include "SARibbonToolButton.h"

/**
 * @brief 大按钮最小宽度（largeButtonMinimumWidthRatio）默认值测试
 *
 * 约定：大按钮的宽度下限是「面板大按钮高度 × largeButtonMinimumWidthRatio」，当文字比这个下限窄
 * （典型是两个汉字）时按钮宽度就是这个下限。默认值必须足够紧凑，两个汉字的大按钮不能被撑得
 * 比文字宽出很多；同时下限仍然要能把图标和文字包住，不能比图标还窄。
 */
namespace
{
/// 让 panel 以指定尺寸完成一次真实布局
void relayoutPanel(SARibbonPanel* panel, int width, int height)
{
    panel->resize(width, height);
    panel->layout()->setGeometry(QRect(0, 0, width, height));
    panel->layout()->activate();
}

/// 遍历 panel 内的大按钮
QList< SARibbonToolButton* > largeButtonsOf(SARibbonPanel* panel)
{
    QList< SARibbonToolButton* > buttons;
    SARibbonPanelLayout* lay = panel->panelLayout();
    for (int i = 0; lay && (i < lay->count()); ++i) {
        QLayoutItem* item = lay->itemAt(i);
        if (SARibbonToolButton* btn = qobject_cast< SARibbonToolButton* >(item ? item->widget() : nullptr)) {
            if (btn->isLargeRibbonButton()) {
                buttons << btn;
            }
        }
    }
    return buttons;
}

/// 建一个只放一个短文本大按钮的面板，返回按钮；ratio >= 0 时改写该按钮的最小宽度比例
SARibbonToolButton* singleLargeButton(SARibbonPanel* panel, const QString& text, qreal ratio = -1.0)
{
    panel->addLargeAction(new QAction(text, panel));
    relayoutPanel(panel, 400, 100);
    const QList< SARibbonToolButton* > buttons = largeButtonsOf(panel);
    SARibbonToolButton* btn                     = buttons.isEmpty() ? nullptr : buttons.first();
    if (btn && ratio >= 0.0) {
        btn->setLargeButtonMinimumWidthRatio(ratio);
        panel->layout()->invalidate();
        relayoutPanel(panel, 400, 100);
    }
    return btn;
}
}  // namespace

class SARibbonLargeButtonMinWidthTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    /// 默认比例必须是紧凑值：仍按高度算下限，但明显小于 2.9.7 的 0.75
    void testDefaultRatioIsCompact();
    /// 两个汉字这类短文本：宽度正好等于「高度 × 比例」的下限
    void testShortTextWidthEqualsMinWidthFloor();
    /// 比例置 0 时下限退化为图标宽度，短文本按钮比默认比例更窄
    void testZeroRatioIsNarrowerThanDefault();
    /// 文字比下限宽时，下限不能反过来压窄按钮
    void testLongerTextIsNotClampedByMinWidth();
};

void SARibbonLargeButtonMinWidthTest::testDefaultRatioIsCompact()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    SARibbonToolButton* btn = singleLargeButton(&panel, QStringLiteral("New"));
    QVERIFY(btn);
    const qreal ratio = btn->largeButtonMinimumWidthRatio();
    QVERIFY2(ratio > 0.3, qPrintable(QStringLiteral("min width ratio collapsed to %1").arg(ratio)));
    QVERIFY2(ratio < 0.7,
             qPrintable(QStringLiteral("default min width ratio %1 is not compact (0.75 made 2-char buttons too wide)")
                            .arg(ratio)));
}

void SARibbonLargeButtonMinWidthTest::testShortTextWidthEqualsMinWidthFloor()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    // 两个汉字：文字宽度远小于高度下限，按钮宽度由下限决定
    SARibbonToolButton* btn = singleLargeButton(&panel, QStringLiteral("打开"));
    QVERIFY(btn);
    const int largeHeight = panel.largeButtonHeight();
    QVERIFY2(largeHeight > 10, qPrintable(QStringLiteral("panel not laid out, large height=%1").arg(largeHeight)));
    const int compactWidth = btn->width();

    // 换成 2.9.7 的默认 0.75 再量一次，紧凑默认值必须比它窄
    btn->setLargeButtonMinimumWidthRatio(0.75);
    panel.layout()->invalidate();
    relayoutPanel(&panel, 400, 100);
    const int legacyWidth = btn->width();

    QVERIFY2(compactWidth < legacyWidth,
             qPrintable(QStringLiteral("compact width %1 not narrower than 0.75 width %2")
                            .arg(compactWidth)
                            .arg(legacyWidth)));
    // 收紧要看得出来，但不能收到比图标还窄
    QVERIFY2(compactWidth <= (legacyWidth * 9) / 10,
             qPrintable(QStringLiteral("compact width %1 only marginally narrower than %2")
                            .arg(compactWidth)
                            .arg(legacyWidth)));
    QVERIFY2(compactWidth >= btn->iconSize().width(),
             qPrintable(QStringLiteral("compact width %1 narrower than icon %2")
                            .arg(compactWidth)
                            .arg(btn->iconSize().width())));
}

void SARibbonLargeButtonMinWidthTest::testZeroRatioIsNarrowerThanDefault()
{
    SARibbonPanel defaultPanel(QStringLiteral("default"));
    SARibbonToolButton* defaultBtn = singleLargeButton(&defaultPanel, QStringLiteral("打开"));
    QVERIFY(defaultBtn);

    SARibbonPanel zeroPanel(QStringLiteral("zero"));
    SARibbonToolButton* zeroBtn = singleLargeButton(&zeroPanel, QStringLiteral("打开"), 0.0);
    QVERIFY(zeroBtn);

    QVERIFY2(zeroBtn->width() < defaultBtn->width(),
             qPrintable(QStringLiteral("ratio 0 width %1 not narrower than default %2")
                            .arg(zeroBtn->width())
                            .arg(defaultBtn->width())));
    QVERIFY2(zeroBtn->width() >= zeroBtn->iconSize().width(),
             qPrintable(QStringLiteral("ratio 0 width %1 narrower than icon %2")
                            .arg(zeroBtn->width())
                            .arg(zeroBtn->iconSize().width())));
}

void SARibbonLargeButtonMinWidthTest::testLongerTextIsNotClampedByMinWidth()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    const QString text = QStringLiteral("acquisition");
    SARibbonToolButton* btn = singleLargeButton(&panel, text);
    QVERIFY(btn);
    const int floorWidth = qRound(panel.largeButtonHeight() * btn->largeButtonMinimumWidthRatio());
    const int textWidth  = QFontMetrics(btn->font()).horizontalAdvance(text);
    QVERIFY2(btn->width() > floorWidth,
             qPrintable(QStringLiteral("\"%1\" width %2 clamped by floor %3").arg(text).arg(btn->width()).arg(floorWidth)));
    QVERIFY2(btn->width() >= textWidth,
             qPrintable(QStringLiteral("\"%1\" width %2 narrower than text %3").arg(text).arg(btn->width()).arg(textWidth)));
}

QTEST_MAIN(SARibbonLargeButtonMinWidthTest)
#include "SARibbonLargeButtonMinWidthTest.moc"
