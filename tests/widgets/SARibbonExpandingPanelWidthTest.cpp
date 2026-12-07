#include <QtTest>
#include <QApplication>
#include <QWidget>
#include "SARibbonCategory.h"
#include "SARibbonPanel.h"
#include "SARibbonGallery.h"
#include "SARibbonGalleryGroup.h"

/**
 * @brief 可扩展 panel 的宽度上限测试
 *
 * 约定：可扩展 panel 会吃掉 category 的剩余宽度；但当 panel 内容自身有宽度上限
 * （例如 SARibbonGallery::setMaximumWidth）时，panel 不应被拉伸得比内容能用的宽度更宽，
 * 否则多出来的宽度会在 panel 内部变成空白。
 */
namespace {
// 用固定尺寸的宿主窗口承载 category：顶层窗口会被平台按屏幕工作区夹小（1280 宽的屏、
// offscreen 的 800px 屏都会让 resize(1400) 落空），而子控件的几何不受此限制，
// 测试才能稳定依赖 1400 这个宽度
constexpr int kCategoryWidth  = 1400;
constexpr int kCategoryHeight = 120;

SARibbonGallery* addGalleryWithItems(SARibbonPanel* panel)
{
    SARibbonGallery* gallery = panel->addGallery();
    QList< QAction* > acts;
    for (int i = 0; i < 8; ++i) {
        acts.append(new QAction(QStringLiteral("item%1").arg(i), panel));
    }
    gallery->addCategoryActions(QStringLiteral("group"), acts);
    return gallery;
}

void showHostWithCategory(QWidget* host, SARibbonCategory* category)
{
    host->show();
    QApplication::processEvents();
    category->updateGeometry();
    QApplication::processEvents();
}
}  // namespace

class SARibbonExpandingPanelWidthTest : public QObject
{
    Q_OBJECT
private slots:
    void testPanelStopsAtGalleryMaximumWidth();
    void testUnlimitedGalleryFillsCategory();
};

/**
 * @brief gallery 设了 maximumWidth 时，可扩展 panel 不应超出内容可用宽度
 */
void SARibbonExpandingPanelWidthTest::testPanelStopsAtGalleryMaximumWidth()
{
    QWidget host;
    host.resize(kCategoryWidth, kCategoryHeight);
    SARibbonCategory category(&host);
    category.setGeometry(0, 0, kCategoryWidth, kCategoryHeight);

    SARibbonPanel* panel     = category.addPanel(QStringLiteral("toolbox"));
    SARibbonGallery* gallery = addGalleryWithItems(panel);
    const int galleryLimit   = 400;
    gallery->setMaximumWidth(galleryLimit);

    showHostWithCategory(&host, &category);

    QVERIFY2(gallery->width() > 0, "gallery not laid out");
    QVERIFY2(gallery->width() <= galleryLimit,
             qPrintable(QString("gallery width %1 exceeds its maximum %2").arg(gallery->width()).arg(galleryLimit)));
    // panel 宽度应与内容同量级（容差留给面板左右边距）：既不能被拉满，也不能比内容还窄
    QVERIFY2(panel->width() <= galleryLimit + 16,
             qPrintable(QString("panel width %1 stretched beyond content capability %2")
                            .arg(panel->width())
                            .arg(galleryLimit)));
    QVERIFY2(panel->width() < category.width() / 2,
             qPrintable(QString("panel width %1 should not eat the whole category %2")
                            .arg(panel->width())
                            .arg(category.width())));
    QVERIFY2(panel->width() >= gallery->width(),
             qPrintable(QString("panel width %1 smaller than gallery width %2")
                            .arg(panel->width())
                            .arg(gallery->width())));
}

/**
 * @brief gallery 不限宽时保持既有行为：可扩展 panel 吃满 category 的剩余宽度
 */
void SARibbonExpandingPanelWidthTest::testUnlimitedGalleryFillsCategory()
{
    QWidget host;
    host.resize(kCategoryWidth, kCategoryHeight);
    SARibbonCategory category(&host);
    category.setGeometry(0, 0, kCategoryWidth, kCategoryHeight);

    SARibbonPanel* panel     = category.addPanel(QStringLiteral("toolbox"));
    SARibbonGallery* gallery = addGalleryWithItems(panel);

    showHostWithCategory(&host, &category);

    QVERIFY2(gallery->width() > 0, "gallery not laid out");
    QVERIFY2(panel->width() >= 1300,
             qPrintable(QString("unlimited expanding panel should fill the category, got %1").arg(panel->width())));
    QVERIFY2(gallery->width() > gallery->minimumWidth(),
             qPrintable(QString("unlimited gallery should stretch, got %1").arg(gallery->width())));
}

QTEST_MAIN(SARibbonExpandingPanelWidthTest)
#include "SARibbonExpandingPanelWidthTest.moc"
