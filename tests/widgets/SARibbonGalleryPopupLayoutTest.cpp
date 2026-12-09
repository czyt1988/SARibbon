#include <QtTest>
#include <QApplication>
#include <QAction>
#include <QWidget>
#include <QScrollBar>
#include <QScreen>
#include <QSizeGrip>
#include <QStyle>
#include "SARibbonGallery.h"

/**
 * \if ENGLISH
 * @brief Regression tests for the gallery popup size, layout and remembered size
 * @details Covers the "everything squeezed together" bug: the popup used to be
 *          sized from stale grid metrics, then QVBoxLayout pressed every group
 *          down to its QListView minimum. The popup must now size itself from
 *          the real content and the screen, keep every group at its natural
 *          height, scroll when even the widest popup cannot fit, and remember a
 *          size the user drags out with the bottom-right grip.
 * \endif
 *
 * \if CHINESE
 * @brief Gallery 弹窗尺寸、布局与用户尺寸记忆的回归测试
 * @details 覆盖“内容全部挤在一起”的问题：弹窗曾按过期的网格度量定尺寸，随后
 *          QVBoxLayout 把每个组压到 QListView 的最小高度。现在弹窗必须按真实
 *          内容与屏幕计算尺寸，保证组保持自然高度；即使最宽也放不下时滚动；
 *          并记住用户用右下角手柄拖出的尺寸。
 * \endif
 */
class SARibbonGalleryPopupLayoutTest : public QObject
{
    Q_OBJECT

private slots:
    void popupFitsContentWithoutSqueezing();
    void popupScrollsInsteadOfSqueezing();
    void popupFlipsAboveWhenBelowIsFull();
    void popupRemembersUserSize();
    void popupClampsUserSizeToScreen();
    void popupKeepsMinimumSize();

private:
    struct Fixture
    {
        QWidget window;
        SARibbonGallery* gallery { nullptr };
        QList< SARibbonGalleryGroup* > groups;
        QList< QAction* > actions;
    };

    static void addGroup(Fixture& f, const QString& title, int itemCount);
    static void makeGallery(Fixture& f, const QList< int >& itemCounts, int galleryWidth = 200, int galleryHeight = 80);
    static void showPopup(Fixture& f);
    static void hidePopup(Fixture& f);
    static QSize fittedSize(Fixture& f);
};

void SARibbonGalleryPopupLayoutTest::addGroup(Fixture& f, const QString& title, int itemCount)
{
    QList< QAction* > actions;
    actions.reserve(itemCount);
    for (int i = 0; i < itemCount; ++i) {
        QAction* action = new QAction(QStringLiteral("%1 item %2").arg(title).arg(i), &f.window);
        actions.append(action);
        f.actions.append(action);
    }
    SARibbonGalleryGroup* group = f.gallery->addCategoryActions(title, actions);
    group->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithText);
    group->setGridMinimumWidth(80);
    f.groups.append(group);
}

void SARibbonGalleryPopupLayoutTest::makeGallery(Fixture& f, const QList< int >& itemCounts, int galleryWidth, int galleryHeight)
{
    f.window.resize(700, 500);
    f.window.show();
    f.gallery = new SARibbonGallery(&f.window);
    f.gallery->setObjectName(QStringLiteral("testGallery"));
    f.gallery->setGeometry(20, 20, galleryWidth, galleryHeight);
    for (int i = 0; i < itemCounts.size(); ++i) {
        addGroup(f, QStringLiteral("Group %1").arg(i + 1), itemCounts.at(i));
    }
    QApplication::processEvents();
    QTest::qWait(20);
}

void SARibbonGalleryPopupLayoutTest::showPopup(Fixture& f)
{
    f.gallery->showMoreDetail();
    QTest::qWait(60);  // let the post-show refit single-shot run
}

void SARibbonGalleryPopupLayoutTest::hidePopup(Fixture& f)
{
    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    viewport->hide();
    QTest::qWait(10);
}

QSize SARibbonGalleryPopupLayoutTest::fittedSize(Fixture& f)
{
    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    return viewport ? viewport->size() : QSize();
}

/**
 * @brief The popup must not squeeze groups and must stay on screen
 */
void SARibbonGalleryPopupLayoutTest::popupFitsContentWithoutSqueezing()
{
    Fixture f;
    makeGallery(f, { 30, 12 });
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    QVERIFY(viewport->isVisible());

    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
    const QRect popup = viewport->geometry();
    QVERIFY2(avail.contains(popup),
             qPrintable(QStringLiteral("popup %1,%2 %3x%4 outside screen")
                            .arg(popup.x())
                            .arg(popup.y())
                            .arg(popup.width())
                            .arg(popup.height())));

    // 宽度按内容展开，而不是退回 QListView 的 256px sizeHint
    QVERIFY2(popup.width() > 300, "the popup widens for a multi-column gallery");
    // 42 items at 80px cells fit the screen without a scroll bar
    QVERIFY2(!viewport->verticalScrollBar()->isVisible(), "fitted content must not scroll");
    QVERIFY2(popup.height() < avail.height(), "the popup leaves the screen edges free");

    // 每个组都必须拿到自然高度：旧实现会把它们压成 70px
    for (SARibbonGalleryGroup* group : f.groups) {
        const int natural = group->heightForWidth(group->width());
        QVERIFY2(
            group->height() + 2 >= natural,
            qPrintable(
                QStringLiteral("group %1 squeezed: %2 < %3").arg(group->groupTitle()).arg(group->height()).arg(natural)));
    }
    // 内容窗口高度与视口一致（没有隐藏的溢出）
    QCOMPARE(viewport->widget()->height(), viewport->viewport()->height());
}

/**
 * @brief When even the widest popup cannot fit, scroll instead of squeeze
 */
void SARibbonGalleryPopupLayoutTest::popupScrollsInsteadOfSqueezing()
{
    Fixture f;
    makeGallery(f, { 300 });
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
    QVERIFY(viewport->verticalScrollBar()->isVisible());
    QVERIFY(viewport->geometry().height() <= avail.height());

    SARibbonGalleryGroup* group = f.groups.first();
    const int natural           = group->heightForWidth(group->width());
    QVERIFY2(group->height() + 2 >= natural, "a scrolling popup still keeps the group at its natural height");
    QVERIFY(viewport->widget()->height() > viewport->viewport()->height());
}

/**
 * @brief The popup flips above the anchor when the space below is insufficient
 */
void SARibbonGalleryPopupLayoutTest::popupFlipsAboveWhenBelowIsFull()
{
    Fixture f;
    makeGallery(f, { 12 });
    // 把图库放到窗口底部，下方只剩一条窄缝
    f.gallery->move(20, 430);
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    const QRect anchor(f.gallery->mapToGlobal(QPoint(0, 0)), f.gallery->size());
    QVERIFY2(viewport->geometry().bottom() <= anchor.top(), "the popup opens above the gallery when below is full");
}

/**
 * @brief A grip drag is remembered for the following popups
 */
void SARibbonGalleryPopupLayoutTest::popupRemembersUserSize()
{
    Fixture f;
    makeGallery(f, { 30, 12 });
    showPopup(f);
    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    const QSize fitted = fittedSize(f);
    QVERIFY(fitted.isValid());

    // 模拟右下角手柄拖动：可见状态下改变尺寸
    const QSize userSize(360, 300);
    viewport->resize(userSize);
    QTest::qWait(20);
    QVERIFY(viewport->hasUserPopupSize());
    QCOMPARE(viewport->userPopupSize(), userSize);

    hidePopup(f);
    showPopup(f);
    QCOMPARE(fittedSize(f), userSize);

    // 清除后回到按内容计算的尺寸
    viewport->clearUserPopupSize();
    QVERIFY(!viewport->hasUserPopupSize());
    hidePopup(f);
    showPopup(f);
    QCOMPARE(fittedSize(f), fitted);

    // 程序设置的尺寸同样生效
    const QSize programmatic(420, 260);
    viewport->setUserPopupSize(programmatic);
    hidePopup(f);
    showPopup(f);
    QCOMPARE(fittedSize(f), programmatic);
}

/**
 * @brief A remembered or remembered-large size is clamped to the screen
 */
void SARibbonGalleryPopupLayoutTest::popupClampsUserSizeToScreen()
{
    Fixture f;
    makeGallery(f, { 30, 12 });
    showPopup(f);
    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);

    viewport->setUserPopupSize(QSize(5000, 5000));
    hidePopup(f);
    showPopup(f);

    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
    const QRect popup = viewport->geometry();
    QVERIFY(avail.contains(popup));
    QVERIFY(popup.width() <= avail.width());
    QVERIFY(popup.height() <= avail.height());
}

/**
 * @brief The grip cannot shrink the popup below the usable minimum
 */
void SARibbonGalleryPopupLayoutTest::popupKeepsMinimumSize()
{
    Fixture f;
    makeGallery(f, { 6 });
    showPopup(f);
    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);

    QVERIFY(viewport->minimumWidth() >= 200);
    QVERIFY(viewport->minimumHeight() >= 120);
    viewport->resize(10, 10);
    QTest::qWait(20);
    QVERIFY(viewport->width() >= 200);
    QVERIFY(viewport->height() >= 120);
}

QTEST_MAIN(SARibbonGalleryPopupLayoutTest)
#include "SARibbonGalleryPopupLayoutTest.moc"
