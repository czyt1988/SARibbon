#include <QtTest>
#include <QApplication>
#include <QAction>
#include <QIcon>
#include <QImage>
#include <QPixmap>
#include <QStyle>
#include "SARibbonMainWindow.h"
#include "SARibbonBar.h"

/**
 * @brief 隐藏面板按钮（minimum mode button）图标测试
 *
 * 断言：按钮图标在任何模式切换后都与当前模式一致——点击按钮、双击tab（经由setMinimumMode）、
 * 代码调用；setMinimumModeButtonIcon设置的图标在点击后不会被style的标准图标覆盖。
 */
class SARibbonMinimumModeButtonTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void testStandardIconFollowsMode();
    void testCustomIconKeptAfterClick();
    void testCustomIconFollowsSetMinimumMode();
    void testNullIconFallsBackToStandard();
};

namespace
{
QImage iconImage(const QIcon& icon)
{
    return icon.pixmap(QSize(16, 16)).toImage();
}

QIcon solidIcon(const QColor& c)
{
    QPixmap pm(16, 16);
    pm.fill(c);
    return QIcon(pm);
}

QImage standardImage(QWidget* w, bool isMinimum)
{
    return iconImage(w->style()->standardIcon(
        isMinimum ? QStyle::SP_TitleBarUnshadeButton : QStyle::SP_TitleBarShadeButton, nullptr));
}
}  // namespace

void SARibbonMinimumModeButtonTest::testStandardIconFollowsMode()
{
    SARibbonMainWindow w;
    w.resize(800, 600);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    SARibbonBar* bar = w.ribbonBar();
    bar->showMinimumModeButton(true);
    QAction* act = bar->minimumModeAction();
    QVERIFY(act != nullptr);
    QCOMPARE(iconImage(act->icon()), standardImage(bar, false));

    // 双击tab走的是setMinimumMode，图标也要跟着变
    bar->setMinimumMode(true);
    QCOMPARE(iconImage(act->icon()), standardImage(bar, true));
    bar->setMinimumMode(false);
    QCOMPARE(iconImage(act->icon()), standardImage(bar, false));
}

void SARibbonMinimumModeButtonTest::testCustomIconKeptAfterClick()
{
    SARibbonMainWindow w;
    w.resize(800, 600);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    SARibbonBar* bar = w.ribbonBar();
    bar->showMinimumModeButton(true);
    QAction* act = bar->minimumModeAction();
    const QIcon normalIcon  = solidIcon(Qt::red);
    const QIcon minimumIcon = solidIcon(Qt::blue);
    bar->setMinimumModeButtonIcon(normalIcon, minimumIcon);
    QCOMPARE(iconImage(act->icon()), iconImage(normalIcon));

    act->trigger();
    QVERIFY(bar->isMinimumMode());
    QCOMPARE(iconImage(act->icon()), iconImage(minimumIcon));

    act->trigger();
    QVERIFY(!bar->isMinimumMode());
    QCOMPARE(iconImage(act->icon()), iconImage(normalIcon));
}

void SARibbonMinimumModeButtonTest::testCustomIconFollowsSetMinimumMode()
{
    SARibbonMainWindow w;
    w.resize(800, 600);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    SARibbonBar* bar = w.ribbonBar();
    // 先设置图标再显示按钮，图标同样生效
    const QIcon normalIcon  = solidIcon(Qt::red);
    const QIcon minimumIcon = solidIcon(Qt::blue);
    bar->setMinimumModeButtonIcon(normalIcon, minimumIcon);
    bar->showMinimumModeButton(true);
    QAction* act = bar->minimumModeAction();
    QCOMPARE(iconImage(act->icon()), iconImage(normalIcon));

    bar->setMinimumMode(true);
    QCOMPARE(iconImage(act->icon()), iconImage(minimumIcon));
}

void SARibbonMinimumModeButtonTest::testNullIconFallsBackToStandard()
{
    SARibbonMainWindow w;
    w.resize(800, 600);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    SARibbonBar* bar = w.ribbonBar();
    bar->showMinimumModeButton(true);
    QAction* act = bar->minimumModeAction();
    bar->setMinimumModeButtonIcon(solidIcon(Qt::red), solidIcon(Qt::blue));
    bar->setMinimumModeButtonIcon(QIcon(), QIcon());
    QCOMPARE(iconImage(act->icon()), standardImage(bar, false));
}

QTEST_MAIN(SARibbonMinimumModeButtonTest)

#include "SARibbonMinimumModeButtonTest.moc"
