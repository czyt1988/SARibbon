#include <QtTest>
#include <QApplication>
#include <QAction>
#include <QWidget>
#include <QScrollBar>
#include <QScreen>
#include <QSizeGrip>
#include "SARibbonGallery.h"
#include "SARibbonThemeManager.h"

/**
 * \if ENGLISH
 * @brief Regression tests for the gallery popup width, alignment and surface
 * @details The popup must match the inline gallery's width and left edge, hang
 *          directly below it, size its height from the content (scrolling when
 *          the content cannot fit), keep every group at its natural height, and
 *          use a white surface in light themes even when the theme's panel
 *          background is grey.
 * \endif
 *
 * \if CHINESE
 * @brief Gallery 弹窗宽度、对齐与底色的回归测试
 * @details 弹窗必须与内联 Gallery 等宽、左缘对齐、紧贴其下缘；高度按内容
 *          计算（放不下时滚动）；每组保持自然高度；浅色主题下即使面板底色
 *          是灰色，弹窗内容区也必须是白色。
 * \endif
 */
class SARibbonGalleryPopupLayoutTest : public QObject
{
    Q_OBJECT

private slots:
    void popupMatchesGalleryWidthAndPosition();
    void popupContentDoesNotSqueeze();
    void popupClampsHeightAtScreenBottom();
    void popupRemembersUserSize();
    void popupClampsUserSizeToScreen();
    void popupKeepsMinimumSize();
    void popupBackgroundIsWhiteInLightTheme();

private:
    struct Fixture
    {
        QWidget window;
        SARibbonGallery* gallery { nullptr };
        QList< SARibbonGalleryGroup* > groups;
        QList< QAction* > actions;
    };

    static void addGroup(Fixture& f, const QString& title, int itemCount);
    static void makeGallery(Fixture& f, const QList< int >& itemCounts, int galleryWidth = 300, int galleryHeight = 80);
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
 * @brief The popup is exactly as wide as the gallery, left aligned, below it
 */
void SARibbonGalleryPopupLayoutTest::popupMatchesGalleryWidthAndPosition()
{
    Fixture f;
    makeGallery(f, { 5, 3 }, 300, 80);
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    QVERIFY(viewport->isVisible());

    const QRect anchor(f.gallery->mapToGlobal(QPoint(0, 0)), f.gallery->size());
    const QRect popup = viewport->geometry();
    QCOMPARE(anchor.width(), 300);
    QVERIFY2(qAbs(popup.width() - anchor.width()) <= 1,
             qPrintable(QStringLiteral("popup width %1 != gallery width %2").arg(popup.width()).arg(anchor.width())));
    QVERIFY2(qAbs(popup.left() - anchor.left()) <= 1, "the popup sticks to the gallery's left edge");
    QVERIFY2(qAbs(popup.top() - anchor.top()) <= 1, "the popup's top edge is flush with the gallery's top edge");

    // 8 items at this width fit without scrolling
    QVERIFY2(!viewport->verticalScrollBar()->isVisible(), "a short gallery still fits without scrolling");
    QVERIFY2(popup.height() > 0 && popup.height() < QGuiApplication::primaryScreen()->availableGeometry().height(),
             "the height is the content height, not the screen height");
}

/**
 * @brief Too much content scrolls instead of squeezing the groups
 */
void SARibbonGalleryPopupLayoutTest::popupContentDoesNotSqueeze()
{
    Fixture f;
    makeGallery(f, { 42 }, 300, 80);
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    const QRect anchor(f.gallery->mapToGlobal(QPoint(0, 0)), f.gallery->size());
    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
    const QRect popup = viewport->geometry();
    QVERIFY2(qAbs(popup.width() - anchor.width()) <= 1, "the narrow popup keeps the gallery width");
    QVERIFY2(popup.bottom() <= avail.bottom(), "the popup stays on screen");

    SARibbonGalleryGroup* group = f.groups.first();
    const int natural           = group->heightForWidth(group->width());
    QVERIFY2(group->height() + 2 >= natural, "the group keeps its natural height instead of the 70px minimum");
    QVERIFY2(viewport->verticalScrollBar()->isVisible(), "content that does not fit scrolls");
}

/**
 * @brief A gallery near the screen bottom keeps its top edge and scrolls
 */
void SARibbonGalleryPopupLayoutTest::popupClampsHeightAtScreenBottom()
{
    Fixture f;
    makeGallery(f, { 30 }, 300, 80);
    // 把图库放到窗口底部：弹窗仍从图库上缘向下展开，高度只能到屏幕底边
    f.gallery->move(20, 430);
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    const QRect anchor(f.gallery->mapToGlobal(QPoint(0, 0)), f.gallery->size());
    const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
    const QRect popup = viewport->geometry();
    QVERIFY2(qAbs(popup.top() - anchor.top()) <= 1,
             "the top edge stays attached to the gallery even near the screen bottom");
    QVERIFY2(popup.bottom() <= avail.bottom(), "the popup does not run past the screen bottom");
    QVERIFY2(viewport->verticalScrollBar()->isVisible(), "the clamped height scrolls the overflowing content");
}

/**
 * @brief A grip drag is remembered for the following popups
 */
void SARibbonGalleryPopupLayoutTest::popupRemembersUserSize()
{
    Fixture f;
    makeGallery(f, { 5, 3 });
    showPopup(f);
    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    const QSize fitted = fittedSize(f);
    QVERIFY(fitted.isValid());

    // 模拟右下角手柄拖动：可见状态下改变尺寸（宽度可以与图库不同）
    const QSize userSize(360, 300);
    viewport->resize(userSize);
    QTest::qWait(20);
    QVERIFY(viewport->hasUserPopupSize());
    QCOMPARE(viewport->userPopupSize(), userSize);

    hidePopup(f);
    showPopup(f);
    QCOMPARE(fittedSize(f), userSize);

    // 清除后回到与图库等宽的默认尺寸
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
 * @brief A remembered size is clamped to the screen
 */
void SARibbonGalleryPopupLayoutTest::popupClampsUserSizeToScreen()
{
    Fixture f;
    makeGallery(f, { 5, 3 });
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

/**
 * @brief The popup surface is white in light themes, even with a grey panel theme
 */
void SARibbonGalleryPopupLayoutTest::popupBackgroundIsWhiteInLightTheme()
{
    Fixture f;
    makeGallery(f, { 5, 3 });
    // Office 2016 Blue's panel/content background is #f1f1f1; the popup must
    // still be a white document surface.
    SA::applyRibbonTheme(&f.window, nullptr, SARibbonTheme::RibbonThemeOffice2016Blue);
    showPopup(f);

    SARibbonGalleryViewport* viewport = f.gallery->getPopupViewPort();
    QVERIFY(viewport);
    QCOMPARE(viewport->palette().color(QPalette::Window), QColor(Qt::white));
    QCOMPARE(viewport->widget()->palette().color(QPalette::Window), QColor(Qt::white));

    const QImage shot = viewport->grab().toImage();
    QVERIFY(!shot.isNull());
    // 内容区左上角的空白处必须是白色（边框在 1px 内）
    const QColor pixel = shot.pixelColor(4, 4);
    QVERIFY2(pixel == QColor(Qt::white), qPrintable(QStringLiteral("popup background is %1").arg(pixel.name())));
}

QTEST_MAIN(SARibbonGalleryPopupLayoutTest)
#include "SARibbonGalleryPopupLayoutTest.moc"
