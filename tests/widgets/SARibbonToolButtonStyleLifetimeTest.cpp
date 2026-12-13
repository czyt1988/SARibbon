#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QStyle>
#include <QToolButton>
#include <QWidget>

#include "SARibbonToolButton.h"

namespace
{
/**
 * @brief 在父对象析构期间回查父对象样式的探针控件
 *
 * 子控件由 QWidget 基类在私有数据释放之后删除，删除期间做一次样式查询正是崩溃发生的条件：
 * 私有数据里的代理样式已经释放，而 QWidget::setStyle() 为装样式表的应用创建的
 * QStyleSheetStyle 包装器仍以它为 base。
 */
class StyleProbeWidget : public QWidget
{
public:
    explicit StyleProbeWidget(QWidget* parent) : QWidget(parent)
    {
    }

    ~StyleProbeWidget() override
    {
        QWidget* p = parentWidget();
        if (!p) {
            return;
        }
        // QStyleSheetStyle::pixelMetric 会转发给 base——base 悬空时就是 0xC0000005
        if (QStyle* st = p->style()) {
            (void)st->pixelMetric(QStyle::PM_ButtonIconSize, nullptr, p);
        }
    }
};
}

/**
 * @brief 应用级样式表下销毁 RibbonToolButton 的回归测试（2.x b21250eb 移植到 3.0）
 *
 * SARibbonToolButton 在私有数据里持有自定义代理样式（SARibbonToolButtonProxyStyle），并通过
 * setStyle() 交给控件。装有应用级样式表时，QWidget::setStyle() 会把该代理样式再包进一个
 * QStyleSheetStyle，包装器以裸指针 base 指向私有数据里的代理样式。
 *
 * 析构顺序是关键：派生类析构函数体 → 成员（私有数据，连同代理样式）→ QToolButton/QWidget
 * 基类析构，而基类析构才删除子控件。删除子控件期间仍会做样式查询，包装器于是通过已释放的
 * base 调用像素度量，表现为退出时 0xC0000005（Linux 上为段错误）。
 *
 * 修复方式是在 SARibbonToolButton 析构函数体里、私有数据仍有效时 setStyle(nullptr)，提前
 * 摘掉包装器。本测试用「父对象析构期间回查父对象样式的探针子控件」把该时序固定下来：修复前
 * 以进程崩溃失败，修复后通过。testProbeOnPlainToolButton 是对照组——同样的探针挂在原生
 * QToolButton 上不崩溃，说明崩溃来自本类自己的代理样式，而不是探针用法本身。
 *
 * 注意：这类生命周期问题的回归防线只能是"别崩"，与 SARibbonParamGridTest::testPanelDestructionWithGrid
 * 同一思路。
 */
class SARibbonToolButtonStyleLifetimeTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void cleanup();

    void testDestroyPlainButtonUnderApplicationStyleSheet();
    void testProbeOnPlainToolButton();
    void testStyleLookupDuringTeardown();
    void testStyleLookupDuringTeardownRepeatedly();
};

void SARibbonToolButtonStyleLifetimeTest::cleanup()
{
    qApp->setStyleSheet(QString());
}

/**
 * @brief 基础场景：应用级样式表 + 带普通子控件的按钮
 */
void SARibbonToolButtonStyleLifetimeTest::testDestroyPlainButtonUnderApplicationStyleSheet()
{
    qApp->setStyleSheet(QStringLiteral("QWidget { color: #123456; }"));

    SARibbonToolButton* btn = new SARibbonToolButton();
    btn->setText(QStringLiteral("plain"));
    QWidget* child = new QWidget(btn);
    child->setStyleSheet(QStringLiteral("background: #ffffff;"));
    QVERIFY(btn->style() != nullptr);

    delete btn;
    QVERIFY(true);
}

/**
 * @brief 对照组：同样的探针挂在原生 QToolButton 上
 *
 * 这里不崩溃，说明探针用法本身安全，崩溃来自 SARibbonToolButton 自己的代理样式。
 */
void SARibbonToolButtonStyleLifetimeTest::testProbeOnPlainToolButton()
{
    qApp->setStyleSheet(QStringLiteral("QWidget { color: #123456; }"));

    QToolButton* btn = new QToolButton();
    btn->setText(QStringLiteral("plain probe"));
    new StyleProbeWidget(btn);

    delete btn;
    QVERIFY(true);
}

/**
 * @brief 核心回归：子控件在父对象析构期间回查父对象样式
 */
void SARibbonToolButtonStyleLifetimeTest::testStyleLookupDuringTeardown()
{
    qApp->setStyleSheet(QStringLiteral("QWidget { color: #123456; }"));

    SARibbonToolButton* btn = new SARibbonToolButton();
    btn->setText(QStringLiteral("probe"));
    // 探针必须是子控件：它在基类析构删除子控件时运行，此时私有数据已经释放
    new StyleProbeWidget(btn);

    delete btn;
    QVERIFY(true);
}

/**
 * @brief 反复创建销毁：缓存/连接残留也会在这里暴露
 */
void SARibbonToolButtonStyleLifetimeTest::testStyleLookupDuringTeardownRepeatedly()
{
    qApp->setStyleSheet(QStringLiteral("QWidget { color: #123456; }"));

    for (int i = 0; i < 5; ++i) {
        SARibbonToolButton* btn = new SARibbonToolButton();
        btn->setText(QStringLiteral("probe %1").arg(i));
        new StyleProbeWidget(btn);
        delete btn;
    }
    QVERIFY(true);
}

QTEST_MAIN(SARibbonToolButtonStyleLifetimeTest)
#include "SARibbonToolButtonStyleLifetimeTest.moc"
