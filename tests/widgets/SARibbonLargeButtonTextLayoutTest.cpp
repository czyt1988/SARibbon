#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QFontMetrics>
#include <QLayoutItem>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonPanelLayout.h"
#include "SARibbonToolButton.h"

/**
 * @brief 大按钮标题宽度预算的回归测试（紧凑两行样式 / 带菜单指示器 / 省略号）
 *
 * 背景：紧凑两行样式隐藏面板标题后，大按钮的宽高比上限仍按「控件高度 - 隐藏的标题高度」推算，
 * 同时不换行模式下菜单指示器与全角省略号都从文字区里扣宽度，导致标题被夹窄后只能显示两三个字
 * 加“...”。以下断言全部直接量测运行期字体度量，不依赖具体字体或像素常量：
 * - 隐藏标题时大按钮的高度预算必须等于面板布局实际使用的大按钮高度；
 * - 省略号不得挤占正文：能容纳 N 个字的宽度必须真的显示 N 个字再加省略号；
 * - 菜单指示器必须加宽按钮而不是压缩文字区：有菜单与无菜单时文字可用宽度相同，
 *   按钮宽度恰好增加一个指示器宽度，且 sizeHint 与最终落位宽度一致。
 */
namespace
{
QIcon testIcon()
{
    QPixmap pm(32, 32);
    pm.fill(Qt::darkCyan);
    return QIcon(pm);
}

QString repeatedCjk(int count)
{
    // U+6570 '数'：全角等宽汉字，逐字宽度一致，便于按度量推导期望字数
    return QString(count, QChar(0x6570));
}

/// 让 panel 以指定尺寸完成一次真实布局
void relayoutPanel(SARibbonPanel* panel, int width, int height)
{
    panel->resize(width, height);
    panel->layout()->setGeometry(QRect(0, 0, width, height));
}

/// 取 panel 内所有大按钮
QList< SARibbonToolButton* > largeButtonsOf(SARibbonPanel* panel)
{
    QList< SARibbonToolButton* > buttons;
    SARibbonPanelLayout* lay = panel->panelLayout();
    for (int i = 0; lay && i < lay->count(); ++i) {
        QLayoutItem* item = lay->itemAt(i);
        if (SARibbonToolButton* btn = qobject_cast< SARibbonToolButton* >(item ? item->widget() : nullptr)) {
            if (btn->isLargeRibbonButton()) {
                buttons << btn;
            }
        }
    }
    return buttons;
}

/// 建一个指定样式、不启用面板压缩的 ribbon，并填一个大按钮面板（图标必须非空，
/// 否则 QToolButton 会把无图标按钮的 style 降级为 TextOnly，走不到图标+文字的布局路径）
struct RibbonFixture
{
    SARibbonBar bar;
    SARibbonCategory* category { nullptr };
    SARibbonPanel* panel { nullptr };

    RibbonFixture(SARibbonBar::RibbonStyles style, const QStringList& labels, bool withMenu)
    {
        bar.setRibbonStyle(style);
        bar.setPanelCompressionEnabled(false);
        bar.resize(1800, 240);
        category = bar.addCategoryPage(QStringLiteral("main"));
        panel    = category->addPanel(QStringLiteral("panel"));
        for (const QString& text : labels) {
            QAction* act = new QAction(testIcon(), text, panel);
            if (withMenu) {
                act->setMenu(new QMenu(panel));
            }
            panel->addLargeAction(act);
        }
        bar.show();
        QApplication::processEvents();
    }
};

/// 标题在给定宽度下被省略后，省略号之前真正显示出来的字符数
int visibleCharCount(const QFontMetrics& fm, const QString& text, int width)
{
    const QString shown = fm.elidedText(text, Qt::ElideRight, width);
    return shown.endsWith(QChar(0x2026)) ? (shown.size() - 1) : shown.size();
}
}  // namespace

class SARibbonLargeButtonTextLayoutTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    /// 紧凑两行隐藏面板标题时，大按钮高度预算不得再扣掉隐藏标题的高度
    void testHiddenPanelTitleDoesNotShrinkHeightBudget();
    /// 不换行时超长标题的省略号不能挤占正文字数
    void testEllipsisDoesNotEatCharacters();
    /// 菜单指示器加宽按钮而不是压缩文字区（不换行/紧凑两行）
    void testMenuIndicatorWidensCompactButton();
    /// 换行的大按钮同样要为并排在文字右侧的指示器加宽，而不是挤占两行文字
    void testMenuIndicatorWidensWrappedButton();
    /// 动作文本在隐藏标签页里后设（retranslateUi 场景）时，切到该页后按钮必须按新文字重排宽度
    void testHiddenTabPicksUpWiderButtonsAfterTextSet();
};

void SARibbonLargeButtonTextLayoutTest::testHiddenPanelTitleDoesNotShrinkHeightBudget()
{
    const QString text = repeatedCjk(6);
    RibbonFixture fx(SARibbonBar::RibbonStyleCompactTwoRow, QStringList{ text }, false);
    QVERIFY(fx.panel);
    QVERIFY2(fx.panel->panelLayout()->hasLayoutGeometry(), "fixture broken: panel did not get a real layout pass");
    // 两行样式隐藏面板标题
    QCOMPARE(fx.panel->panelLayout()->isEnableShowPanelTitle(), false);

    const int layoutLargeHeight = fx.panel->panelLayout()->largeButtonHeight();
    QVERIFY2(layoutLargeHeight > 10, "fixture broken: layout large button height is not usable");
    QVERIFY2(layoutLargeHeight + fx.panel->titleHeight() > fx.panel->largeButtonHeight(),
             qPrintable(QStringLiteral("largeButtonHeight=%1 still subtracts the hidden title band (layout height=%2, "
                                       "title height=%3)")
                            .arg(fx.panel->largeButtonHeight())
                            .arg(layoutLargeHeight)
                            .arg(fx.panel->titleHeight())));
    QCOMPARE(fx.panel->largeButtonHeight(), layoutLargeHeight);

    const QList< SARibbonToolButton* > buttons = largeButtonsOf(fx.panel);
    QCOMPARE(buttons.size(), 1);
    SARibbonToolButton* btn = buttons.first();
    // sizeHint 的大按钮高度必须与真实落位高度一致（修复前按 46 算、实际画在 57 高）
    QCOMPARE(btn->sizeHint().height(), btn->height());
    QCOMPARE(btn->sizeHint().height(), layoutLargeHeight);
    QCOMPARE(btn->sizeHint().width(), btn->width());
}

void SARibbonLargeButtonTextLayoutTest::testEllipsisDoesNotEatCharacters()
{
    const QString text = repeatedCjk(24);
    RibbonFixture fx(SARibbonBar::RibbonStyleCompactTwoRow, QStringList{ text }, false);
    const QList< SARibbonToolButton* > buttons = largeButtonsOf(fx.panel);
    QCOMPARE(buttons.size(), 1);
    SARibbonToolButton* btn = buttons.first();

    const QFontMetrics fm(btn->fontMetrics());
    const int charWidth = fm.horizontalAdvance(QStringLiteral("数"));
    if (charWidth <= 0) {
        QSKIP("fixture font has no glyph for the CJK test character");
    }
    const int ellipsisWidth = fm.horizontalAdvance(QStringLiteral("…"));
    QVERIFY2(ellipsisWidth > 0, "fixture font has no ellipsis glyph");

    // 宽高比上限按正确的大按钮高度计算：能容纳 fullWidthChars 个完整汉字
    const int aspectCap      = qRound(fx.panel->largeButtonHeight() * btn->buttonMaximumAspectRatio());
    const int fullWidthChars = aspectCap / charWidth;
    QVERIFY2(fullWidthChars >= 4, "fixture broken: aspect cap does not afford at least 4 characters");

    const QRect tr = btn->textRect();
    QVERIFY(tr.isValid());
    const QString shown = fm.elidedText(text, Qt::ElideRight, tr.width());
    QVERIFY2(shown.endsWith(QChar(0x2026)), "fixture broken: the 24-character label was not elided");
    const int visible = visibleCharCount(fm, text, tr.width());
    // 修复前：textRect 宽度就是被夹窄后的上限，全角省略号再吃掉一个全角宽度，只能显示 N-1 个字
    QVERIFY2(visible >= fullWidthChars,
             qPrintable(QStringLiteral("text width=%1 (cap=%2, char=%3, ellipsis=%4) only shows %5 chars before the "
                                       "ellipsis; the cap can afford %6 chars")
                            .arg(tr.width())
                            .arg(aspectCap)
                            .arg(charWidth)
                            .arg(ellipsisWidth)
                            .arg(visible)
                            .arg(fullWidthChars)));
    // 同时不能多显示：再多一个字加省略号就放不下
    QVERIFY2((visible + 1) * charWidth + ellipsisWidth > tr.width(),
             qPrintable(QStringLiteral("text width=%1 could show %2 chars but only shows %3")
                            .arg(tr.width())
                            .arg(visible + 1)
                            .arg(visible)));
    // 文字区不含任何指示器，宽度应为上限 + 省略号宽度（±1px 取整容差）
    QVERIFY2(tr.width() >= aspectCap + ellipsisWidth - 1,
             qPrintable(QStringLiteral("textRect width=%1 did not reserve the ellipsis width (cap=%2, ellipsis=%3)")
                            .arg(tr.width())
                            .arg(aspectCap)
                            .arg(ellipsisWidth)));
}

void SARibbonLargeButtonTextLayoutTest::testMenuIndicatorWidensCompactButton()
{
    const QString shortText = repeatedCjk(4);
    const QString longText  = repeatedCjk(8);
    RibbonFixture plain(SARibbonBar::RibbonStyleCompactTwoRow, QStringList{ shortText, longText }, false);
    RibbonFixture menu(SARibbonBar::RibbonStyleCompactTwoRow, QStringList{ shortText, longText }, true);

    const QList< SARibbonToolButton* > plainButtons = largeButtonsOf(plain.panel);
    const QList< SARibbonToolButton* > menuButtons  = largeButtonsOf(menu.panel);
    QCOMPARE(plainButtons.size(), 2);
    QCOMPARE(menuButtons.size(), 2);
    for (int i = 0; i < 2; ++i) {
        SARibbonToolButton* a = plainButtons.at(i);
        SARibbonToolButton* b = menuButtons.at(i);
        QVERIFY(b->indicatorRect().isValid());
        const int indicatorWidth = b->indicatorRect().width();
        QVERIFY2(indicatorWidth > 0, "fixture broken: menu indicator has no width");

        // 按钮宽度 = 无菜单宽度 + 指示器宽度；sizeHint 与最终落位宽度一致（不能按默认 8px 算、按样式 12px 画）
        QVERIFY2(b->width() == a->width() + indicatorWidth,
                 qPrintable(QStringLiteral("idx %1: menu button width=%2, plain width=%3, indicator=%4")
                                .arg(i)
                                .arg(b->width())
                                .arg(a->width())
                                .arg(indicatorWidth)));
        QVERIFY2(b->sizeHint().width() == b->width(),
                 qPrintable(QStringLiteral("idx %1: sizeHint width=%2 != laid out width=%3")
                                .arg(i)
                                .arg(b->sizeHint().width())
                                .arg(b->width())));
        // 文字可用宽度不能被指示器压缩（±1px 取整容差）
        QVERIFY2(b->textRect().width() >= a->textRect().width() - 1,
                 qPrintable(QStringLiteral("idx %1: text width with menu=%2 < without menu=%3")
                                .arg(i)
                                .arg(b->textRect().width())
                                .arg(a->textRect().width())));
        // 指示器与文字矩形互不重叠，并位于文字右侧
        QVERIFY2(b->indicatorRect().left() > b->textRect().right(),
                 qPrintable(QStringLiteral("idx %1: indicator left=%2 overlaps text right=%3")
                                .arg(i)
                                .arg(b->indicatorRect().left())
                                .arg(b->textRect().right())));
        QVERIFY2(b->indicatorRect().right() < b->width(),
                 qPrintable(QStringLiteral("idx %1: indicator right=%2 runs past button width=%3")
                                .arg(i)
                                .arg(b->indicatorRect().right())
                                .arg(b->width())));
    }
    // 4 字短标题在有菜单时也必须完整显示，不能变成 3 个字加省略号
    const QFontMetrics fm(plainButtons.first()->fontMetrics());
    const QString plainShown = fm.elidedText(shortText, Qt::ElideRight, plainButtons.first()->textRect().width());
    const QString menuShown  = fm.elidedText(shortText, Qt::ElideRight, menuButtons.first()->textRect().width());
    QCOMPARE(plainShown, shortText);
    QCOMPARE(menuShown, shortText);
}

void SARibbonLargeButtonTextLayoutTest::testMenuIndicatorWidensWrappedButton()
{
    // 三行模式允许换行：10 个汉字在默认字号下超过单行宽高比上限，会折成两行；
    // 此时指示器并排在文字右侧，也占一整列宽度。
    const QString text = repeatedCjk(12);
    RibbonFixture plain(SARibbonBar::RibbonStyleCompactThreeRow, QStringList{ text }, false);
    RibbonFixture menu(SARibbonBar::RibbonStyleCompactThreeRow, QStringList{ text }, true);

    SARibbonToolButton* a = largeButtonsOf(plain.panel).value(0);
    SARibbonToolButton* b = largeButtonsOf(menu.panel).value(0);
    QVERIFY(a && b);
    const QFontMetrics fm(a->fontMetrics());
    if (fm.horizontalAdvance(QStringLiteral("数")) <= 0) {
        QSKIP("fixture font has no glyph for the CJK test character");
    }
    QCOMPARE(a->isEnableWordWrap(), true);
    QCOMPARE(b->isEnableWordWrap(), true);
    QVERIFY2(b->indicatorRect().isValid(), "fixture broken: wrapped menu button has no indicator");
    const int indicatorWidth = b->indicatorRect().width();

    // 按钮为指示器额外加宽；文字区宽度与无菜单一致（以前 sizeHint 按默认 8px 留、绘制按 12px 扣，白少 4px）
    QVERIFY2(b->sizeHint().width() == b->width(),
             qPrintable(QStringLiteral("wrapped menu button sizeHint width=%1 != laid out width=%2")
                            .arg(b->sizeHint().width())
                            .arg(b->width())));
    QVERIFY2(b->width() >= a->width() + indicatorWidth - 1,
             qPrintable(QStringLiteral("wrapped menu button width=%1 did not grow by indicator=%2 over plain width=%3")
                            .arg(b->width())
                            .arg(indicatorWidth)
                            .arg(a->width())));
    QVERIFY2(b->textRect().width() >= a->textRect().width() - 1,
             qPrintable(QStringLiteral("wrapped text width with menu=%1 < without menu=%2")
                            .arg(b->textRect().width())
                            .arg(a->textRect().width())));
    // 若确实折成两行，指示器在文字右侧且不重叠
    if (b->indicatorRect().height() > 12) {
        QVERIFY2(b->indicatorRect().left() > b->textRect().right(),
                 qPrintable(QStringLiteral("wrapped indicator left=%1 overlaps text right=%2")
                                .arg(b->indicatorRect().left())
                                .arg(b->textRect().right())));
    }
}

void SARibbonLargeButtonTextLayoutTest::testHiddenTabPicksUpWiderButtonsAfterTextSet()
{
    // 复现真实应用（DAWorkbench 的「数据」标签页）：动作在创建按钮时文本为空
    // （文字由之后的 retranslateUi 写入），隐藏标签页的面板先以小高度排过一次；
    // 文本写入后首次切到该标签页，按钮必须按真实大按钮高度重新计算宽度，
    // 不能停留在空文本时的最小宽度（修复前按钮 48px 宽而 sizeHint 已是 58px，
    // 4 个汉字的标题只显示成“添加…”）。
    SARibbonBar bar;
    bar.setRibbonStyle(SARibbonBar::RibbonStyleCompactTwoRow);
    bar.setPanelCompressionEnabled(false);
    bar.resize(1400, 180);

    SARibbonCategory* first      = bar.addCategoryPage(QStringLiteral("start"));
    SARibbonPanel* firstPanel    = first->addPanel(QStringLiteral("p"));
    QAction* firstAct            = new QAction(testIcon(), QString(), firstPanel);
    firstPanel->addLargeAction(firstAct);

    SARibbonCategory* data  = new SARibbonCategory();
    SARibbonPanel* operate  = new SARibbonPanel(data);
    const QStringList labels = { QStringLiteral("添加数据"), QStringLiteral("移除数据"), QStringLiteral("重命名\n数据"),
                                 QStringLiteral("导出\n单个数据"), QStringLiteral("导出\n多个数据"),
                                 QStringLiteral("导出Excel") };
    QList< QAction* > acts;
    for (const QString& label : labels) {
        QAction* act = new QAction(testIcon(), QString(), operate);
        acts.append(act);
        operate->addLargeAction(act);
    }
    data->addPanel(operate);
    SARibbonPanel* exportPanel = new SARibbonPanel(data);
    QAction* exportAct         = new QAction(testIcon(), QString(), exportPanel);
    exportAct->setMenu(new QMenu(exportPanel));
    exportPanel->addLargeAction(exportAct, QToolButton::MenuButtonPopup);
    data->addPanel(exportPanel);
    bar.addCategoryPage(data);

    bar.show();
    QApplication::processEvents();
    // 窗口已显示、数据标签页从未激活时写入文本
    firstAct->setText(QStringLiteral("添加数据"));
    for (int i = 0; i < labels.size(); ++i) {
        acts[ i ]->setText(labels[ i ]);
    }
    exportAct->setText(QStringLiteral("导出数据"));
    QApplication::processEvents();

    bar.setCurrentIndex(1);
    QApplication::processEvents();

    const QList< SARibbonToolButton* > buttons = largeButtonsOf(operate);
    QCOMPARE(buttons.size(), labels.size());
    for (int i = 0; i < buttons.size(); ++i) {
        SARibbonToolButton* btn = buttons.at(i);
        QVERIFY2(btn->width() == btn->sizeHint().width(),
                 qPrintable(QStringLiteral("hidden-tab button \"%1\" kept stale laid-out width %2 (sizeHint now %3)")
                                .arg(btn->text())
                                .arg(btn->width())
                                .arg(btn->sizeHint().width())));
        QVERIFY2(btn->height() == btn->sizeHint().height(),
                 qPrintable(QStringLiteral("hidden-tab button \"%1\" height %2 != sizeHint height %3")
                                .arg(btn->text())
                                .arg(btn->height())
                                .arg(btn->sizeHint().height())));
    }
    const QList< SARibbonToolButton* > menuButtons = largeButtonsOf(exportPanel);
    QCOMPARE(menuButtons.size(), 1);
    SARibbonToolButton* exportBtn = menuButtons.first();
    QVERIFY2(exportBtn->width() == exportBtn->sizeHint().width(),
             qPrintable(QStringLiteral("menu button kept stale width %1 (sizeHint %2)")
                            .arg(exportBtn->width())
                            .arg(exportBtn->sizeHint().width())));
    QVERIFY2(exportBtn->indicatorRect().isValid() && exportBtn->indicatorRect().width() > 0,
             "menu button lost its indicator");

    // 若字体含该汉字字形：4 字标题必须完整显示（修复前为“添加…”两个汉字加省略号）
    const QFontMetrics fm(buttons.first()->fontMetrics());
    if (fm.horizontalAdvance(QStringLiteral("数")) > 0) {
        for (SARibbonToolButton* btn : buttons) {
            QString plain = btn->text();
            plain.remove(QLatin1Char('\n'));
            const QString shown = fm.elidedText(plain, Qt::ElideRight, btn->textRect().width());
            QVERIFY2(shown == plain,
                     qPrintable(QStringLiteral("button text \"%1\" still elided to \"%2\" (text width=%3)")
                                    .arg(plain)
                                    .arg(shown)
                                    .arg(btn->textRect().width())));
        }
    }
}

QTEST_MAIN(SARibbonLargeButtonTextLayoutTest)
#include "SARibbonLargeButtonTextLayoutTest.moc"
