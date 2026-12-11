#include <QtTest>
#include <QApplication>
#include <QWidget>
#include <QAction>
#include <QIcon>
#include <QFontMetrics>
#include <QPixmap>
#include <QPointer>
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonPanelCompressedButton.h"
#include "SARibbonPanelPopup.h"

/**
 * @brief 面板压缩模式（宽度不足时压缩成图标按钮 + 弹出面板）测试
 *
 * 约定：
 * - 默认开启压缩；宽度不足时从右往左逐个把面板压缩成按钮，直到放得下
 * - 全部压缩仍放不下时才回退到水平滚动
 * - 关闭压缩后保持原来的纯滚动策略
 * - 点击压缩按钮弹出承载原面板的 Popup，关闭后原面板回到 category 并隐藏
 */
namespace
{
constexpr int kCategoryHeight = 130;
constexpr int kWideWidth      = 2000;

QIcon makeIcon(QColor color)
{
    QPixmap pixmap(24, 24);
    pixmap.fill(color);
    return QIcon(pixmap);
}

void addLargeActions(SARibbonPanel* panel, int count)
{
    for (int i = 0; i < count; ++i) {
        QAction* act = new QAction(QStringLiteral("action%1").arg(i), panel);
        act->setIcon(makeIcon(QColor(30 + 40 * i, 120, 200)));
        panel->addLargeAction(act);
    }
}

void forceLayout(SARibbonCategory& category, int width, int height = kCategoryHeight)
{
    category.setGeometry(0, 0, width, height);
    if (QLayout* lay = category.layout()) {
        lay->invalidate();
        lay->activate();
    }
    QApplication::processEvents();
}

SARibbonPanelCompressedButton* compressedButtonOf(SARibbonCategory& category, SARibbonPanel* panel)
{
    const QList< SARibbonPanelCompressedButton* > buttons = category.findChildren< SARibbonPanelCompressedButton* >();
    for (SARibbonPanelCompressedButton* button : buttons) {
        if (button->panel() == panel) {
            return button;
        }
    }
    return nullptr;
}

struct CategoryFixture
{
    QWidget host;
    SARibbonCategory category;
    SARibbonPanel* panelA { nullptr };
    SARibbonPanel* panelB { nullptr };
    SARibbonPanel* panelC { nullptr };
    int naturalWidthA { 0 };
    int naturalWidthB { 0 };
    int naturalWidthC { 0 };
    int naturalTotal { 0 };
    int compressedWidthA { 0 };
    int compressedWidthB { 0 };
    int compressedWidthC { 0 };

    CategoryFixture() : host(), category(&host)
    {
        host.resize(kWideWidth, kCategoryHeight);
        // 测试需要反复缩窄 category；放开布局对父控件最小尺寸的约束
        category.layout()->setSizeConstraint(QLayout::SetNoConstraint);
        category.setGeometry(0, 0, kWideWidth, kCategoryHeight);
        panelA = category.addPanel(QStringLiteral("Alpha"));
        panelA->setPanelIcon(makeIcon(Qt::red));
        panelB = category.addPanel(QStringLiteral("Beta"));
        panelB->setPanelIcon(makeIcon(Qt::green));
        panelC = category.addPanel(QStringLiteral("Gamma"));
        panelC->setPanelIcon(makeIcon(Qt::blue));
        addLargeActions(panelA, 4);
        addLargeActions(panelB, 4);
        addLargeActions(panelC, 4);
        host.show();
        QApplication::processEvents();
        forceLayout(category, kWideWidth);

        naturalWidthA = panelA->sizeHint().width();
        naturalWidthB = panelB->sizeHint().width();
        naturalWidthC = panelC->sizeHint().width();
        naturalTotal  = category.sizeHint().width();

        // 触发全部压缩以测量压缩按钮的宽度，然后恢复完整显示
        forceLayout(category, 1);
        compressedWidthA = compressedButtonOf(category, panelA) ? compressedButtonOf(category, panelA)->sizeHint().width() : 0;
        compressedWidthB = compressedButtonOf(category, panelB) ? compressedButtonOf(category, panelB)->sizeHint().width() : 0;
        compressedWidthC = compressedButtonOf(category, panelC) ? compressedButtonOf(category, panelC)->sizeHint().width() : 0;
        forceLayout(category, kWideWidth);
    }

    int widthForOneCollapse(int naturalWidth, int compressedWidth) const
    {
        // 引擎的压缩决策总量包含 category layout 的 contentsMargins，而 category.sizeHint()
        // 只反映面板+分割线的几何总宽，所以这里要把边距加回去，才能精确落在“只压缩一个面板”的阈值上
        const QMargins mag = category.layout() ? category.layout()->contentsMargins() : QMargins();
        return naturalTotal + mag.left() + mag.right() - (naturalWidth - compressedWidth);
    }
};
}  // namespace

class SARibbonPanelCompressionTest : public QObject
{
    Q_OBJECT
private slots:
    void testCompressFromRight();
    void testExpandWhenWidthGrows();
    void testDisabledKeepsScrolling();
    void testExplicitCollapseOrder();
    void testCanCompressFalseIsSkipped();
    void testPopupHostsPanel();
    void testPopupClosesOnPanelAction();
    void testRemovePanelWhilePopupOpen();
    void testCompressUnderRTL();
    void testBarPropertyPropagation();
    void testDropdownIndicatorReserved();
};

void SARibbonPanelCompressionTest::testCompressFromRight()
{
    CategoryFixture fx;
    QVERIFY2((fx.naturalWidthA > 0) && (fx.naturalWidthB > 0), "panel size hints not available");
    QVERIFY2((fx.compressedWidthC > 0) && (fx.compressedWidthC < fx.naturalWidthC), "compressed button width invalid");
    const int width = fx.widthForOneCollapse(fx.naturalWidthC, fx.compressedWidthC);
    forceLayout(fx.category, width);

    QVERIFY2(fx.category.isPanelCompressed(fx.panelC), "right-most panel should be compressed first");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelB), "middle panel must stay expanded when one collapse is enough");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelA), "left-most panel must stay expanded");
    QVERIFY2(fx.panelC->isHidden(), "compressed panel must be hidden in the category");

    SARibbonPanelCompressedButton* button = compressedButtonOf(fx.category, fx.panelC);
    QVERIFY2(button != nullptr, "compressed button not created");
    QVERIFY2(button->isVisible(), "compressed button must be visible");
    QCOMPARE(button->text(), QStringLiteral("Gamma"));
    QVERIFY2(!button->icon().isNull(), "compressed button must show the configured panel icon");
    QVERIFY2(button->width() < fx.naturalWidthC, "compressed button must be narrower than the panel");
    QVERIFY2(fx.category.sizeHint().width() <= width, "compressed layout must fit into the category width");
}

void SARibbonPanelCompressionTest::testExpandWhenWidthGrows()
{
    CategoryFixture fx;
    const int narrowWidth = fx.widthForOneCollapse(fx.naturalWidthC, fx.compressedWidthC);
    forceLayout(fx.category, narrowWidth);
    QVERIFY(fx.category.isPanelCompressed(fx.panelC));

    forceLayout(fx.category, kWideWidth);
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelA), "panel A must expand again");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelB), "panel B must expand again");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelC), "panel C must expand again");
    QVERIFY2(!fx.panelC->isHidden(), "expanded panel must be visible");
}

void SARibbonPanelCompressionTest::testDisabledKeepsScrolling()
{
    CategoryFixture fx;
    fx.category.setPanelCompressionEnabled(false);
    QVERIFY(!fx.category.isPanelCompressionEnabled());
    forceLayout(fx.category, fx.naturalWidthA + 20);

    QVERIFY2(!fx.category.isPanelCompressed(fx.panelA), "compression disabled must not compress A");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelB), "compression disabled must not compress B");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelC), "compression disabled must not compress C");
    QVERIFY2(!fx.panelC->isHidden(), "panels must stay visible when compression is disabled");
}

void SARibbonPanelCompressionTest::testExplicitCollapseOrder()
{
    CategoryFixture fx;
    // Alpha is listed first, so it must be compressed before the right-most panel
    fx.category.setPanelCollapseOrder({ fx.panelA });
    const int width = fx.widthForOneCollapse(fx.naturalWidthA, fx.compressedWidthA);
    forceLayout(fx.category, width);

    QVERIFY2(fx.category.isPanelCompressed(fx.panelA), "explicitly listed panel must be compressed first");
    QVERIFY2(!fx.category.isPanelCompressed(fx.panelC), "right-most panel should stay expanded when the order is explicit");
}

void SARibbonPanelCompressionTest::testCanCompressFalseIsSkipped()
{
    CategoryFixture fx;
    fx.panelC->setCanCompress(false);
    const int width = fx.widthForOneCollapse(fx.naturalWidthB, fx.compressedWidthB);
    forceLayout(fx.category, width);

    QVERIFY2(!fx.category.isPanelCompressed(fx.panelC), "panel with canCompress=false must not be compressed");
    QVERIFY2(fx.category.isPanelCompressed(fx.panelB), "the next candidate from the right must be compressed instead");
}

void SARibbonPanelCompressionTest::testPopupHostsPanel()
{
    CategoryFixture fx;
    const int width = fx.widthForOneCollapse(fx.naturalWidthC, fx.compressedWidthC);
    forceLayout(fx.category, width);
    QVERIFY(fx.category.isPanelCompressed(fx.panelC));
    SARibbonPanelCompressedButton* button = compressedButtonOf(fx.category, fx.panelC);
    QVERIFY(button != nullptr);

    QTest::mouseClick(button, Qt::LeftButton);
    QApplication::processEvents();

    const QList< SARibbonPanelPopup* > popups = fx.category.findChildren< SARibbonPanelPopup* >();
    QVERIFY2(!popups.isEmpty(), "popup not created");
    SARibbonPanelPopup* popup = popups.first();
    QVERIFY2(popup->isVisible(), "popup must be visible after clicking the compressed button");
    QCOMPARE(popup->hostedPanel(), fx.panelC);
    QVERIFY2(fx.panelC->parentWidget() == popup, "panel must be re-parented into the popup");
    QVERIFY2(fx.panelC->isVisible(), "panel must be visible inside the popup");

    popup->closePanel();
    QApplication::processEvents();
    QVERIFY2(!popup->isVisible(), "popup must be hidden after closePanel()");
    QVERIFY2(fx.panelC->parentWidget() == &fx.category, "panel must return to its category");
    QVERIFY2(fx.panelC->isHidden(), "panel must be hidden again after the popup closes");
}

void SARibbonPanelCompressionTest::testPopupClosesOnPanelAction()
{
    CategoryFixture fx;
    const int width = fx.widthForOneCollapse(fx.naturalWidthC, fx.compressedWidthC);
    forceLayout(fx.category, width);
    SARibbonPanelCompressedButton* button = compressedButtonOf(fx.category, fx.panelC);
    QVERIFY(button != nullptr);
    QTest::mouseClick(button, Qt::LeftButton);
    QApplication::processEvents();

    const QList< SARibbonPanelPopup* > popups = fx.category.findChildren< SARibbonPanelPopup* >();
    QVERIFY(!popups.isEmpty());
    SARibbonPanelPopup* popup = popups.first();
    QVERIFY(popup->isVisible());
    QCOMPARE(popup->hostedPanel(), fx.panelC);

    // 弹窗里显示的是原面板，因此可以直接找到面板内的按钮并点击
    const QList< SARibbonToolButton* > panelButtons = fx.panelC->findChildren< SARibbonToolButton* >();
    SARibbonToolButton* clickable = nullptr;
    for (SARibbonToolButton* b : panelButtons) {
        if (b->isVisible()) {
            clickable = b;
            break;
        }
    }
    QVERIFY2(clickable != nullptr, "no visible button inside the popup");
    QSignalSpy triggeredSpy(fx.panelC, &SARibbonPanel::actionTriggered);
    QTest::mouseClick(clickable, Qt::LeftButton);
    QApplication::processEvents();

    QVERIFY2(!popup->isVisible(), "popup must close after a panel action is triggered");
    QVERIFY2(triggeredSpy.count() >= 1, "clicking a button inside the popup must trigger its action");
    QVERIFY2(fx.panelC->parentWidget() == &fx.category, "panel must return to its category");
}

void SARibbonPanelCompressionTest::testRemovePanelWhilePopupOpen()
{
    CategoryFixture fx;
    const int width = fx.widthForOneCollapse(fx.naturalWidthC, fx.compressedWidthC);
    forceLayout(fx.category, width);
    SARibbonPanelCompressedButton* button = compressedButtonOf(fx.category, fx.panelC);
    QVERIFY(button != nullptr);
    QTest::mouseClick(button, Qt::LeftButton);
    QApplication::processEvents();
    const QList< SARibbonPanelPopup* > popups = fx.category.findChildren< SARibbonPanelPopup* >();
    QVERIFY(!popups.isEmpty());
    SARibbonPanelPopup* popup = popups.first();
    QVERIFY(popup->isVisible());

    // 删除正在被弹窗承载的面板：弹窗必须先关闭并归还面板，再完成删除
    QPointer< SARibbonPanel > guard(fx.panelC);
    fx.category.removePanel(fx.panelC);
    QApplication::processEvents();
    QVERIFY2(!popup->isVisible(), "popup must close when its panel is removed");
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QApplication::processEvents();
    QVERIFY2(guard.isNull(), "removed panel must be destroyed");
}

void SARibbonPanelCompressionTest::testCompressUnderRTL()
{
    const Qt::LayoutDirection oldDirection = QApplication::layoutDirection();
    QApplication::setLayoutDirection(Qt::RightToLeft);
    {
        CategoryFixture fx;
        const int width = fx.widthForOneCollapse(fx.naturalWidthC, fx.compressedWidthC);
        forceLayout(fx.category, width);
        // 默认压缩顺序按索引从后往前，在 RTL 下同样从视觉尾部开始
        QVERIFY2(fx.category.isPanelCompressed(fx.panelC), "RTL layout must compress the trailing panel");
        SARibbonPanelCompressedButton* button = compressedButtonOf(fx.category, fx.panelC);
        QVERIFY(button != nullptr);
        QVERIFY2(button->isVisible(), "compressed button must be visible in RTL");
        // RTL 下几何做了镜像：压缩按钮仍应落在 category 的可视范围内
        QVERIFY2(button->geometry().left() >= 0, "compressed button geometry must be mirrored into the category");
        QVERIFY2(button->geometry().right() <= fx.category.width(), "compressed button must stay inside the category");
    }
    QApplication::setLayoutDirection(oldDirection);
}

void SARibbonPanelCompressionTest::testBarPropertyPropagation()
{
    SARibbonBar bar;
    SARibbonCategory* category = bar.addCategoryPage(QStringLiteral("Home"));
    QVERIFY(category != nullptr);
    QVERIFY2(bar.isPanelCompressionEnabled(), "panel compression must be enabled by default");
    QVERIFY2(category->isPanelCompressionEnabled(), "category must inherit the enabled default");

    bar.setPanelCompressionEnabled(false);
    QVERIFY(!bar.isPanelCompressionEnabled());
    QVERIFY2(!category->isPanelCompressionEnabled(), "bar setting must propagate to existing categories");

    SARibbonCategory* other = bar.addCategoryPage(QStringLiteral("Other"));
    QVERIFY(other != nullptr);
    QVERIFY2(!other->isPanelCompressionEnabled(), "bar setting must propagate to categories added later");
}

/**
 * @brief 压缩面板按钮必须为下拉箭头预留空间，箭头不能和面板名文字重叠
 *
 * 压缩按钮没有菜单，早期实现是子类自己在按钮右下角画箭头、基类布局毫不知情，于是长的面板名换行后
 * 第二行会一直画到箭头所在的位置（两者重叠）。修复后按钮通过 setShowDropdownIndicator() 让基类
 * 布局为箭头预留空间：换行标题走“箭头在文字右侧”的布局，单行标题的箭头落在文字下方空出来的那一行。
 */
void SARibbonPanelCompressionTest::testDropdownIndicatorReserved()
{
    const QString longName = QStringLiteral("sa ribbon toolbutton style");
    for (const Qt::LayoutDirection direction : { Qt::LeftToRight, Qt::RightToLeft }) {
        const Qt::LayoutDirection oldDirection = QApplication::layoutDirection();
        QApplication::setLayoutDirection(direction);
        {
            QWidget host;
            SARibbonCategory category(&host);
            category.layout()->setSizeConstraint(QLayout::SetNoConstraint);
            host.resize(400, kCategoryHeight);
            SARibbonPanel* panel = category.addPanel(longName);
            panel->setPanelIcon(makeIcon(Qt::darkYellow));
            addLargeActions(panel, 2);
            host.show();
            QApplication::processEvents();
            forceLayout(category, 60);

            SARibbonPanelCompressedButton* button = compressedButtonOf(category, panel);
            QVERIFY2(button != nullptr, "compressed button not created");

            const QRect indicator = button->indicatorRect();
            const QRect text      = button->textRect();
            QVERIFY2(indicator.isValid(), "no rect reserved for the dropdown arrow");
            QVERIFY2(button->rect().contains(indicator), "reserved arrow rect must stay inside the button");
            QVERIFY2(text.isValid(), "caption rect is invalid");

            const bool arrowBesideText = (direction == Qt::LeftToRight) ? (indicator.left() > text.right())
                                                                        : (indicator.right() < text.left());
            const QFontMetrics fm(button->font());
            const bool arrowBelowText = (indicator.top() >= (text.top() + fm.lineSpacing()));
            QVERIFY2(arrowBesideText || arrowBelowText,
                     qPrintable(QStringLiteral("dropdown arrow overlaps the caption: text=%1x%2+%3+%4, "
                                               "arrow=%5x%6+%7+%8")
                                    .arg(text.width())
                                    .arg(text.height())
                                    .arg(text.x())
                                    .arg(text.y())
                                    .arg(indicator.width())
                                    .arg(indicator.height())
                                    .arg(indicator.x())
                                    .arg(indicator.y())));
            QVERIFY2(button->isShowDropdownIndicator(), "compressed button must declare its dropdown arrow");
        }
        QApplication::setLayoutDirection(oldDirection);
    }
}

QTEST_MAIN(SARibbonPanelCompressionTest)
#include "SARibbonPanelCompressionTest.moc"
