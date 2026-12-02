#include <QtTest>
#include <QApplication>
#include <QAction>
#include <QFontMetrics>
#include <QLayoutItem>
#include <SARibbonCore/SARibbonToolButtonLayout.h>
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonPanelLayout.h"
#include "SARibbonToolButton.h"

/**
 * @brief 大按钮最小宽度（largeButtonMinimumWidthRatio）行为测试
 *
 * 约定：大按钮的宽度下限是「由字体行高推算的大按钮基准高度 × largeButtonMinimumWidthRatio」，
 * 文字（含两侧留白）比下限窄时按钮宽度就是下限，否则由文字决定；默认 0.6 必须足够紧凑
 * （2.9.7 的 0.75 会把两个汉字的大按钮撑得过宽），同时下限不能窄于图标。
 *
 * 断言全部按当前运行时的字体度量推导期望值，不假设「两个汉字一定比下限窄」：
 * offscreen 等无字体平台会回退到占位字体，其空格宽度可达 12px，文字宽度可能反超 0.75 的
 * 下限，此时两个比例量出的宽度相同是正确行为，而不是 sizeHint 缓存没失效——缓存失效链路
 * 由 testRatioChangeRefreshesSizeHint / testBarRatioChangeReachesButtons 直接覆盖。
 */
namespace
{
// core 的布局常量（与 SARibbonToolButtonLayout 同源，测试不复制字面量）
constexpr qreal kLargeButtonHeightFactor   = SARibbon::Core::ToolButtonLayoutConstants::LARGE_BUTTON_HEIGHT_FACTOR;
constexpr qreal kLargeButtonMinWidthRatio  = SARibbon::Core::ToolButtonLayoutConstants::LARGE_BUTTON_MIN_WIDTH_RATIO;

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

/// 建一个只放一个短文本大按钮的面板，完成一次真实布局后返回按钮
SARibbonToolButton* singleLargeButton(SARibbonPanel* panel, const QString& text)
{
    panel->addLargeAction(new QAction(text, panel));
    relayoutPanel(panel, 400, 100);
    const QList< SARibbonToolButton* > buttons = largeButtonsOf(panel);
    return buttons.isEmpty() ? nullptr : buttons.first();
}

/// 按 core 的公式算下限基准高度：baseHeight = round(lineSpacing * LARGE_BUTTON_HEIGHT_FACTOR)
int minimumWidthBaseHeight(const QFontMetrics& fm)
{
    return qRound(fm.lineSpacing() * kLargeButtonHeightFactor);
}

/// 指定比例下的最小宽度下限（与 core 同序取整：先取整基准高度，再乘比例取整）
int minWidthFloor(const QFontMetrics& fm, qreal ratio)
{
    return qRound(minimumWidthBaseHeight(fm) * ratio);
}

/// 改写比例并完成一次真实布局，返回按钮宽度
int widthAtRatio(SARibbonPanel* panel, SARibbonToolButton* btn, qreal ratio)
{
    btn->setLargeButtonMinimumWidthRatio(ratio);
    panel->layout()->invalidate();
    relayoutPanel(panel, 400, 100);
    return btn->width();
}
}  // namespace

class SARibbonLargeButtonMinWidthTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    /// 默认比例必须是紧凑值：仍按高度算下限，但明显小于 2.9.7 的 0.75
    void testDefaultRatioIsCompact();
    /// 短文本宽度 = max(内容宽度, 默认下限)：下限必须真正参与计算，且不得窄于图标
    void testShortTextWidthEqualsMinWidthFloor();
    /// 运行时改比例必须立刻反映到 sizeHint，并在此后的布局中生效（缓存失效链路）
    void testRatioChangeRefreshesSizeHint();
    /// 比例 <= 0 取消高度下限：宽度回落到内容宽度，但不窄于图标
    void testZeroRatioDropsHeightFloor();
    /// 文字比下限宽时，下限不能反过来压窄按钮
    void testLongerTextIsNotClampedByMinWidth();
    /// 公开入口 SARibbonBar::setLargeButtonMinimumWidthRatio 必须把新比例送到已有按钮
    void testBarRatioChangeReachesButtons();
};

void SARibbonLargeButtonMinWidthTest::testDefaultRatioIsCompact()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    SARibbonToolButton* btn = singleLargeButton(&panel, QStringLiteral("New"));
    QVERIFY(btn);
    const qreal ratio = btn->largeButtonMinimumWidthRatio();
    QVERIFY2(qAbs(ratio - kLargeButtonMinWidthRatio) < 1e-9,
             qPrintable(QStringLiteral("default ratio %1 drifted from core constant %2")
                            .arg(ratio)
                            .arg(kLargeButtonMinWidthRatio)));
    QVERIFY2(ratio > 0.3, qPrintable(QStringLiteral("min width ratio collapsed to %1").arg(ratio)));
    QVERIFY2(ratio < 0.7,
             qPrintable(QStringLiteral("default min width ratio %1 is not compact (0.75 made 2-char buttons too wide)")
                            .arg(ratio)));
}

void SARibbonLargeButtonMinWidthTest::testShortTextWidthEqualsMinWidthFloor()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    // 两个汉字：文字宽度通常远小于高度下限，按钮宽度由下限决定
    SARibbonToolButton* btn = singleLargeButton(&panel, QStringLiteral("打开"));
    QVERIFY(btn);
    const QFontMetrics fm(btn->fontMetrics());
    const qreal defaultRatio = btn->largeButtonMinimumWidthRatio();
    QVERIFY(defaultRatio > 0.0);

    // 内容宽度：比例 <= 0 时下限退化为图标宽度，此时按钮宽度只由文字决定
    const int contentWidth = widthAtRatio(&panel, btn, 0.0);
    QVERIFY2(contentWidth > btn->iconSize().width(),
             qPrintable(QStringLiteral("text width %1 not wider than icon %2, test premise invalid")
                            .arg(contentWidth)
                            .arg(btn->iconSize().width())));

    // 默认比例下：宽度 = max(内容宽度, 默认下限)。两个分支都要覆盖——无字体平台由文字决定，
    // 正常字体平台由下限决定；只要下限没接进算法，这里就会露出实际宽度
    const int expected = qMax(contentWidth, minWidthFloor(fm, defaultRatio));
    const int actual   = widthAtRatio(&panel, btn, defaultRatio);
    QVERIFY2(actual == expected,
             qPrintable(QStringLiteral("width %1 != max(content %2, floor %3) at ratio %4")
                            .arg(actual)
                            .arg(contentWidth)
                            .arg(minWidthFloor(fm, defaultRatio))
                            .arg(defaultRatio)));
    // 下限不能把按钮压到比图标还窄
    QVERIFY2(actual >= btn->iconSize().width(),
             qPrintable(QStringLiteral("width %1 narrower than icon %2")
                            .arg(actual)
                            .arg(btn->iconSize().width())));
}

void SARibbonLargeButtonMinWidthTest::testRatioChangeRefreshesSizeHint()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    SARibbonToolButton* btn = singleLargeButton(&panel, QStringLiteral("打开"));
    QVERIFY(btn);
    const QFontMetrics fm(btn->fontMetrics());
    const int compactWidth = btn->sizeHint().width();
    // 取一个必然由下限主导的比例：3 倍基准高度远大于两个汉字的文字宽度
    const qreal wideRatio   = 3.0;
    const int wideFloor     = minWidthFloor(fm, wideRatio);
    QVERIFY2(wideFloor > compactWidth,
             qPrintable(QStringLiteral("ratio %1 floor %2 not above content width %3, test premise invalid")
                            .arg(wideRatio)
                            .arg(wideFloor)
                            .arg(compactWidth)));

    // 改比例后 sizeHint 必须立即变化：按钮内部缓存与面板按钮 sizeHint 缓存都要失效
    btn->setLargeButtonMinimumWidthRatio(wideRatio);
    QVERIFY2(btn->sizeHint().width() == wideFloor,
             qPrintable(QStringLiteral("sizeHint %1 not refreshed to floor %2 after ratio change (stale cache)")
                            .arg(btn->sizeHint().width())
                            .arg(wideFloor)));

    // 随后的真实布局必须采用新的 sizeHint
    panel.layout()->invalidate();
    relayoutPanel(&panel, 400, 100);
    QVERIFY2(btn->width() == wideFloor,
             qPrintable(QStringLiteral("layout width %1 did not pick up floor %2").arg(btn->width()).arg(wideFloor)));

    // 改回默认值必须能恢复紧凑宽度，不能单向卡死
    const qreal defaultRatio = kLargeButtonMinWidthRatio;
    const int restored       = widthAtRatio(&panel, btn, defaultRatio);
    QVERIFY2(restored == compactWidth,
             qPrintable(QStringLiteral("width %1 after restoring ratio %2, expected %3")
                            .arg(restored)
                            .arg(defaultRatio)
                            .arg(compactWidth)));
}

void SARibbonLargeButtonMinWidthTest::testZeroRatioDropsHeightFloor()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    SARibbonToolButton* btn = singleLargeButton(&panel, QStringLiteral("打开"));
    QVERIFY(btn);

    // 3.0 时宽度由下限决定；置 0 后下限只剩图标宽度，宽度必须回落到文字内容
    const int flooredWidth = widthAtRatio(&panel, btn, 3.0);
    const int zeroWidth    = widthAtRatio(&panel, btn, 0.0);
    QVERIFY2(zeroWidth < flooredWidth,
             qPrintable(QStringLiteral("ratio 0 width %1 not narrower than floored width %2")
                            .arg(zeroWidth)
                            .arg(flooredWidth)));
    QVERIFY2(zeroWidth >= btn->iconSize().width(),
             qPrintable(QStringLiteral("ratio 0 width %1 narrower than icon %2")
                            .arg(zeroWidth)
                            .arg(btn->iconSize().width())));
}

void SARibbonLargeButtonMinWidthTest::testLongerTextIsNotClampedByMinWidth()
{
    SARibbonPanel panel(QStringLiteral("panel"));
    const QString text = QStringLiteral("acquisition");
    SARibbonToolButton* btn = singleLargeButton(&panel, text);
    QVERIFY(btn);
    const QFontMetrics fm(btn->fontMetrics());
    const int floorWidth = minWidthFloor(fm, btn->largeButtonMinimumWidthRatio());
    const int textWidth  = fm.horizontalAdvance(text);
    QVERIFY2(btn->width() > floorWidth,
             qPrintable(QStringLiteral("\"%1\" width %2 clamped by floor %3").arg(text).arg(btn->width()).arg(floorWidth)));
    QVERIFY2(btn->width() >= textWidth,
             qPrintable(QStringLiteral("\"%1\" width %2 narrower than text %3").arg(text).arg(btn->width()).arg(textWidth)));
}

void SARibbonLargeButtonMinWidthTest::testBarRatioChangeReachesButtons()
{
    // panel/category 的 setter 是 protected，运行期唯一公开入口是 SARibbonBar
    SARibbonBar bar;
    bar.resize(900, 140);
    SARibbonCategory* category = bar.addCategoryPage(QStringLiteral("main"));
    QVERIFY(category);
    SARibbonPanel* panel = category->addPanel(QStringLiteral("panel"));
    QVERIFY(panel);
    panel->addLargeAction(new QAction(QStringLiteral("打开"), panel));
    bar.show();
    QApplication::processEvents();

    const QList< SARibbonToolButton* > buttons = largeButtonsOf(panel);
    QVERIFY2(!buttons.isEmpty(), "large button was not created for the action");
    SARibbonToolButton* btn = buttons.first();
    const QFontMetrics fm(btn->fontMetrics());
    const int compactWidth  = btn->sizeHint().width();
    const qreal wideRatio   = 3.0;
    const int wideFloor     = minWidthFloor(fm, wideRatio);
    QVERIFY2(wideFloor > compactWidth,
             qPrintable(QStringLiteral("ratio %1 floor %2 not above content width %3, test premise invalid")
                            .arg(wideRatio)
                            .arg(wideFloor)
                            .arg(compactWidth)));

    bar.setLargeButtonMinimumWidthRatio(wideRatio);
    QApplication::processEvents();
    QCOMPARE(btn->largeButtonMinimumWidthRatio(), wideRatio);
    QVERIFY2(btn->sizeHint().width() == wideFloor,
             qPrintable(QStringLiteral("bar-level ratio did not reach button sizeHint: %1 != %2")
                            .arg(btn->sizeHint().width())
                            .arg(wideFloor)));

    bar.setLargeButtonMinimumWidthRatio(kLargeButtonMinWidthRatio);
    QApplication::processEvents();
    QVERIFY2(btn->sizeHint().width() == compactWidth,
             qPrintable(QStringLiteral("bar-level ratio did not restore compact sizeHint: %1 != %2")
                            .arg(btn->sizeHint().width())
                            .arg(compactWidth)));
    bar.hide();
}

QTEST_MAIN(SARibbonLargeButtonMinWidthTest)
#include "SARibbonLargeButtonMinWidthTest.moc"
