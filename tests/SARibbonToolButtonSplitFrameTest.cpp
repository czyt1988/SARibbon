#include <QtTest>
#include <QApplication>
#include <QCursor>
#include <QImage>
#include <QMenu>
#include <QMouseEvent>
#include "SARibbonToolButton.h"

/**
 * \if ENGLISH
 * @brief Regression test for the whole-button frame of MenuButtonPopup buttons
 * @details When the mouse hovers one zone of a split (MenuButtonPopup) button, only
 *          that zone is filled with the hover background, but the frame must belong
 *          to the whole button: the other zone must not lose its hover-colored frame,
 *          otherwise the button reads as a small floating button instead of one
 *          button with a highlighted half.
 *          The test gives :hover a conspicuous red frame through a button-local
 *          stylesheet, then renders off-screen with grab() and asserts that the frame
 *          pixel of the non-hovered zone is hover-colored. Synthetic move events plus
 *          WA_UnderMouse provide the hover state, so no real window or desktop is needed.
 * \endif
 *
 * \if CHINESE
 * @brief MenuButtonPopup 分区高亮时整颗按钮外框的回归测试
 * @details 分割按钮（MenuButtonPopup）悬停时只有鼠标所在的区域填充 hover 底色，
 *          但外框属于整颗按钮：另一个区域的外框也必须保持 hover 色，否则按钮看起来
 *          像一颗悬空的小按钮，而不是“一颗按钮、半区高亮”。
 *          测试用按钮本地 QSS 给 :hover 一个显眼的红框，然后离屏 grab() 渲染，
 *          断言未悬停区域的外框像素也是 hover 色。悬停状态由合成的鼠标移动事件和
 *          WA_UnderMouse 提供，不需要真实窗口或桌面环境（可在无头 CI 上运行）。
 * \endif
 */
namespace
{
// 合成鼠标移动事件让按钮进入 hover 状态：QAbstractButton 的悬停状态和
// QStyleOptionToolButton 的 State_MouseOver 都由 WA_UnderMouse 与鼠标事件驱动。
// 不发送 QEnterEvent，是为了同时兼容 Qt5（Qt5 没有 QEnterEvent 类型）。
void simulateHover(SARibbonToolButton& btn, const QPoint& pos)
{
    btn.setAttribute(Qt::WA_UnderMouse, true);
    QMouseEvent move(QEvent::MouseMove, QPointF(pos), btn.mapToGlobal(pos), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(&btn, &move);
    QApplication::processEvents();
}

// paintEvent 会丢弃“真实光标不在按钮上”的悬停状态，而这个测试只做离屏渲染。
// 把按钮摆到光标正好落在 hoverPos 的位置，测试就不依赖桌面光标停在哪里，
// 也不需要移动用户的鼠标。
void placeUnderCursor(SARibbonToolButton& btn, const QPoint& hoverPos)
{
    btn.move(QCursor::pos() - hoverPos);
}

// 抗锯齿边缘是混合色，用松阈值判定“红框色”
bool isRedDominant(const QRgb& rgb)
{
    return qRed(rgb) > 150 && qGreen(rgb) < 120 && qBlue(rgb) < 120;
}

bool isHoverFill(const QRgb& rgb)
{
    return qAbs(qRed(rgb) - 0xdd) < 12 && qAbs(qGreen(rgb) - 0xdd) < 12 && qAbs(qBlue(rgb) - 0xdd) < 12;
}

bool isBaseFill(const QRgb& rgb)
{
    return qRed(rgb) > 245 && qGreen(rgb) > 245 && qBlue(rgb) > 245;
}

// 统计某一行里满足条件的像素数：文字/图标会挡住部分背景，不能只看单点
int countInRow(const QImage& img, int y, bool (*pred)(const QRgb&))
{
    int count = 0;
    for (int x = 2; x < img.width() - 2; ++x) {
        if (pred(img.pixel(x, y))) {
            ++count;
        }
    }
    return count;
}

const char* kTestQss = "SARibbonToolButton {"
                       "  background-color: #ffffff;"
                       "  border: 1px solid #ffffff;"
                       "  border-radius: 4px;"
                       "}"
                       "SARibbonToolButton:hover {"
                       "  background-color: #dddddd;"
                       "  border: 1px solid #ff0000;"
                       "}";
}  // namespace

class SARibbonToolButtonSplitFrameTest : public QObject
{
    Q_OBJECT
private slots:
    void testLargeButtonWholeFrameOnActionHover();
    void testSmallButtonWholeFrameOnActionHover();
};

void SARibbonToolButtonSplitFrameTest::testLargeButtonWholeFrameOnActionHover()
{
    SARibbonToolButton btn;
    btn.setFocusPolicy(Qt::NoFocus);
    btn.setButtonType(SARibbonToolButton::LargeButton);
    QPixmap pm(16, 16);
    pm.fill(Qt::blue);
    btn.setIcon(QIcon(pm));
    btn.setText(QStringLiteral("Menu Button"));
    QMenu menu(&btn);
    menu.addAction(QStringLiteral("Item"));
    btn.setMenu(&menu);
    btn.setPopupMode(QToolButton::MenuButtonPopup);
    btn.setStyleSheet(QString::fromLatin1(kTestQss));
    // 固定字号 + 关闭换行，让文字带高度只由字号决定，不随平台的字体度量漂移
    QFont f = btn.font();
    f.setPixelSize(16);
    btn.setFont(f);
    btn.setEnableWordWrap(false);
    // 用足够高的按钮保证文字带（菜单区）只占底部一段
    btn.resize(120, 220);

    // 第一次绘制先算出动作区/菜单区，之后鼠标位置才有意义
    placeUnderCursor(btn, QPoint(60, 20));
    btn.grab();
    simulateHover(btn, QPoint(60, 20));  // 上半部分（图标区）
    const QImage img = btn.grab().toImage();

    // 分区确实生效：图标区是 hover 底色，文字带保持常态底色
    // （文字带里会有文字像素，所以按整行统计背景像素而不是只看单点）
    QVERIFY2(countInRow(img, 60, isHoverFill) > img.width() / 2,
             qPrintable(QStringLiteral("hover fill pixels in icon zone: %1").arg(countInRow(img, 60, isHoverFill))));
    QVERIFY2(countInRow(img, img.height() - 12, isBaseFill) >= 8,
             qPrintable(
                 QStringLiteral("base fill pixels in text zone: %1").arg(countInRow(img, img.height() - 12, isBaseFill))));

    // 整颗按钮的外框都必须是 hover 色
    QVERIFY2(isRedDominant(img.pixel(60, 0)), "top frame must be hover-colored");
    QVERIFY2(isRedDominant(img.pixel(60, img.height() - 1)), "bottom frame must be hover-colored");
    QVERIFY2(isRedDominant(img.pixel(0, img.height() - 12)), "left frame of the menu zone must be hover-colored");
    QVERIFY2(isRedDominant(img.pixel(img.width() - 1, img.height() - 12)),
             "right frame of the menu zone must be hover-colored");
}

void SARibbonToolButtonSplitFrameTest::testSmallButtonWholeFrameOnActionHover()
{
    SARibbonToolButton btn;
    btn.setFocusPolicy(Qt::NoFocus);
    btn.setButtonType(SARibbonToolButton::SmallButton);
    QPixmap pm(16, 16);
    pm.fill(Qt::blue);
    btn.setIcon(QIcon(pm));
    btn.setText(QStringLiteral("Button"));
    QMenu menu(&btn);
    menu.addAction(QStringLiteral("Item"));
    btn.setMenu(&menu);
    btn.setPopupMode(QToolButton::MenuButtonPopup);
    btn.setStyleSheet(QString::fromLatin1(kTestQss));
    btn.resize(160, 28);

    placeUnderCursor(btn, QPoint(12, 14));
    btn.grab();
    simulateHover(btn, QPoint(12, 14));  // 左侧（动作区）
    const QImage img = btn.grab().toImage();

    // 分区确实生效：动作区是 hover 底色，尾部箭头区保持常态底色
    // （y=2 落在图标/文字之上、外框环带之下，取色不受图形内容影响）
    QVERIFY2(isHoverFill(img.pixel(60, 2)), qPrintable(img.pixelColor(60, 2).name()));
    QVERIFY2(isBaseFill(img.pixel(img.width() - 6, 2)), qPrintable(img.pixelColor(img.width() - 6, 2).name()));

    // 整颗按钮的外框都必须是 hover 色
    QVERIFY2(isRedDominant(img.pixel(img.width() - 1, 14)), "right frame of the menu zone must be hover-colored");
    QVERIFY2(isRedDominant(img.pixel(60, img.height() - 1)), "bottom frame must be hover-colored");
}

QTEST_MAIN(SARibbonToolButtonSplitFrameTest)

#include "SARibbonToolButtonSplitFrameTest.moc"
