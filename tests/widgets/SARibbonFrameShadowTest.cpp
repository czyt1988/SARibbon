#include <QtTest>
#include <QApplication>
#include <QSignalSpy>
#include "SARibbonMainWindow.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

/**
 * @brief 无边框窗口系统阴影测试（GitHub #129）
 *
 * 可自动化的部分：属性默认值/往返/信号；开启阴影后窗口正常显示、不崩溃；
 * 客户区与窗口矩形一致（Qt 几何换算依赖这一点）；钩子对未处理消息不吞
 * （nativeEvent 对无关消息返回 false 走默认链）。
 * 阴影的视觉效果依赖 DWM 合成器与真实窗口管理器，属手动验证项。
 */
class SARibbonFrameShadowTest : public QObject
{
    Q_OBJECT
private slots:
    void testDefaultsAndSignals();
    void testEnableShadowWindowAlive();
    void testClientAreaCoversWholeWindow();
};

void SARibbonFrameShadowTest::testDefaultsAndSignals()
{
    SARibbonMainWindow w;
    QVERIFY(!w.isFrameShadowEnabled());  // 默认关闭，不改变既有行为
    QSignalSpy spy(&w, &SARibbonMainWindow::frameShadowEnabledChanged);
    w.setFrameShadowEnabled(true);
    QVERIFY(w.isFrameShadowEnabled());
    QCOMPARE(spy.count(), 1);
    w.setFrameShadowEnabled(true);
    QCOMPARE(spy.count(), 1);  // 相同值不重复触发
    w.setFrameShadowEnabled(false);
    QVERIFY(!w.isFrameShadowEnabled());
    QCOMPARE(spy.count(), 2);
}

void SARibbonFrameShadowTest::testEnableShadowWindowAlive()
{
    SARibbonMainWindow w;
    w.resize(800, 600);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QApplication::processEvents();

    // 运行时开关阴影：窗口不得崩溃、保持可见、几何不变
    const QRect geoBefore = w.geometry();
    w.setFrameShadowEnabled(true);
    QApplication::processEvents();
    QVERIFY(w.isVisible());
    w.setFrameShadowEnabled(false);
    QApplication::processEvents();
    QVERIFY(w.isVisible());
    QCOMPARE(w.geometry().size(), geoBefore.size());

    // 构造期开启（show 之前）：showEvent 路径应用
    SARibbonMainWindow w2;
    w2.setFrameShadowEnabled(true);
    w2.resize(600, 400);
    w2.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w2));
    QApplication::processEvents();
    QVERIFY(w2.isVisible());
    QVERIFY(w2.isFrameShadowEnabled());
    // 最大化/还原不崩溃
    w2.showMaximized();
    QApplication::processEvents();
    w2.showNormal();
    QApplication::processEvents();
    QVERIFY(w2.isVisible());
    w2.hide();
    w.hide();
}

/**
 * 开启阴影后客户区必须等于窗口矩形（Windows 非 QWK 路径）：旧实现用 DefWindowProc 保留系统
 * frame，客户区被左/右/下各裁掉一圈，而 Qt 对无边框窗口按“客户区 = 窗口”换算几何，结果窗口
 * 边缘的内容被裁掉；最大化时还会沿屏幕边留一圈边框。
 */
void SARibbonFrameShadowTest::testClientAreaCoversWholeWindow()
{
#if defined(Q_OS_WIN) && !SARIBBON_USE_3RDPARTY_FRAMELESSHELPER
    SARibbonMainWindow w;
    w.setFrameShadowEnabled(true);
    w.resize(640, 400);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QApplication::processEvents();

    const HWND hwnd = reinterpret_cast< HWND >(w.winId());
    const auto checkClientArea = [ &w, hwnd ](const char* state) {
        RECT wr {}, cr {};
        POINT origin { 0, 0 };
        QVERIFY(::GetWindowRect(hwnd, &wr));
        QVERIFY(::GetClientRect(hwnd, &cr));
        QVERIFY(::ClientToScreen(hwnd, &origin));
        const int clientW = cr.right - cr.left;
        const int clientH = cr.bottom - cr.top;
        QVERIFY2(origin.x == wr.left && origin.y == wr.top,
                 qPrintable(QStringLiteral("%1: client origin (%2,%3) != window origin (%4,%5)")
                                .arg(QLatin1String(state))
                                .arg(origin.x)
                                .arg(origin.y)
                                .arg(wr.left)
                                .arg(wr.top)));
        QVERIFY2(clientW == wr.right - wr.left && clientH == wr.bottom - wr.top,
                 qPrintable(QStringLiteral("%1: client %2x%3 != window %4x%5")
                                .arg(QLatin1String(state))
                                .arg(clientW)
                                .arg(clientH)
                                .arg(wr.right - wr.left)
                                .arg(wr.bottom - wr.top)));
        // Qt 的几何换算也要和客户区一致（1 像素容差应对小数缩放取整）
        const qreal dpr = w.devicePixelRatioF();
        QVERIFY2(qAbs(w.width() - qRound(clientW / dpr)) <= 1
                     && qAbs(w.height() - qRound(clientH / dpr)) <= 1,
                 qPrintable(QStringLiteral("%1: widget %2x%3 != client %4x%5 (dpr %6)")
                                .arg(QLatin1String(state))
                                .arg(w.width())
                                .arg(w.height())
                                .arg(clientW)
                                .arg(clientH)
                                .arg(dpr)));
    };
    checkClientArea("normal");

    w.showMaximized();
    QApplication::processEvents();
    checkClientArea("maximized");

    w.showNormal();
    QApplication::processEvents();
    checkClientArea("restored");
    w.hide();
#else
    QSKIP("原生客户区尺寸仅在 Windows 非 QWK 路径下验证");
#endif
}

QTEST_MAIN(SARibbonFrameShadowTest)

#include "SARibbonFrameShadowTest.moc"
