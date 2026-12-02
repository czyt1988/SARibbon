#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QFile>
#include <QImage>
#include <QTextStream>
#include <memory>
#include "SARibbonBar.h"
#include "SARibbonButtonGroupWidget.h"
#include "SARibbonCategory.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonTabBar.h"
#include "SARibbonTitleIconWidget.h"

/**
 * @brief Absolute-coordinate and screenshot goldens for the ribbon bar regions (plan 08 S0)
 * @details Recorded on the Qt6 lane only (contract D5 discipline 3): the Qt5 offscreen
 *          lane has no font rendering, so every recorded width would be noise.
 *          The bar font is pinned before showing, same technique as
 *          tests/core/tst_panelLayoutGolden.cpp, so recorded values stay stable.
 *
 *          Regenerate with SARIBBON_GOLDEN_REGEN=1. Every regenerated value must be
 *          explained in golden_bar_regions_expected_changes.md when it differs from
 *          the S0 baseline (plan 08 S3 acceptance gate).
 */
namespace
{

struct GoldenCase
{
    QString name;
    SARibbonBar::RibbonStyles style;
    Qt::LayoutDirection direction;
};

QList< GoldenCase > goldenMatrix()
{
    return {
        { QStringLiteral("loose-three-ltr"), SARibbonBar::RibbonStyleLooseThreeRow, Qt::LeftToRight },
        { QStringLiteral("loose-three-rtl"), SARibbonBar::RibbonStyleLooseThreeRow, Qt::RightToLeft },
        { QStringLiteral("loose-two-ltr"), SARibbonBar::RibbonStyleLooseTwoRow, Qt::LeftToRight },
        { QStringLiteral("loose-two-rtl"), SARibbonBar::RibbonStyleLooseTwoRow, Qt::RightToLeft },
        { QStringLiteral("loose-single-ltr"), SARibbonBar::RibbonStyleLooseSingleRow, Qt::LeftToRight },
        { QStringLiteral("loose-single-rtl"), SARibbonBar::RibbonStyleLooseSingleRow, Qt::RightToLeft },
        { QStringLiteral("compact-three-ltr"), SARibbonBar::RibbonStyleCompactThreeRow, Qt::LeftToRight },
        { QStringLiteral("compact-three-rtl"), SARibbonBar::RibbonStyleCompactThreeRow, Qt::RightToLeft },
        { QStringLiteral("compact-two-ltr"), SARibbonBar::RibbonStyleCompactTwoRow, Qt::LeftToRight },
        { QStringLiteral("compact-two-rtl"), SARibbonBar::RibbonStyleCompactTwoRow, Qt::RightToLeft },
        { QStringLiteral("compact-single-ltr"), SARibbonBar::RibbonStyleCompactSingleRow, Qt::LeftToRight },
        { QStringLiteral("compact-single-rtl"), SARibbonBar::RibbonStyleCompactSingleRow, Qt::RightToLeft },
    };
}

std::unique_ptr< SARibbonBar > buildBar(const GoldenCase& c)
{
    QApplication::setLayoutDirection(c.direction);
    std::unique_ptr< SARibbonBar > bar(new SARibbonBar());
    bar->setFont(QFont(QStringLiteral("SimSun"), 9));
    bar->addCategoryPage(QStringLiteral("Home"));
    bar->addCategoryPage(QStringLiteral("Edit"));
    bar->addCategoryPage(QStringLiteral("View"));
    bar->quickAccessBar()->addAction(new QAction(QStringLiteral("Save"), bar.get()));
    bar->quickAccessBar()->addAction(new QAction(QStringLiteral("Undo"), bar.get()));
    bar->rightButtonGroup()->addAction(new QAction(QStringLiteral("Help"), bar.get()));
    bar->setRibbonStyle(c.style);
    bar->resize(1000, 320);
    bar->show();
    QApplication::processEvents();
    return bar;
}

void appendWidget(QTextStream& s, const QString& tag, QWidget* w, QWidget* bar)
{
    if (!w || !w->isVisibleTo(bar)) {
        s << tag << "=hidden\n";
        return;
    }
    const QRect g = w->geometry();
    s << tag << "=" << g.x() << "," << g.y() << "," << g.width() << "," << g.height() << "\n";
}

QString dumpBar(SARibbonBar* bar)
{
    QString out;
    QTextStream s(&out);
    s << "bar=" << bar->width() << "x" << bar->height() << "\n";
    s << "style=" << int(bar->currentRibbonStyle()) << " rtl=" << (QApplication::layoutDirection() == Qt::RightToLeft ? 1 : 0)
      << " tabOnTitle=" << (bar->isTabOnTitle() ? 1 : 0) << "\n";
    const QMargins border = bar->contentsMargins();
    s << "margins=" << border.left() << "," << border.top() << "," << border.right() << "," << border.bottom() << "\n";
    if (bar->applicationButton()) {
        const QSize appHint = bar->applicationButton()->sizeHint();
        s << "applicationButtonHint=" << appHint.width() << "x" << appHint.height() << "\n";
    }
    appendWidget(s, QStringLiteral("titleIcon"), bar->titleIconWidget(), bar);
    appendWidget(s, QStringLiteral("applicationButton"), bar->applicationButton(), bar);
    appendWidget(s, QStringLiteral("quickAccessBar"), bar->quickAccessBar(), bar);
    appendWidget(s, QStringLiteral("tabBar"), bar->ribbonTabBar(), bar);
    appendWidget(s, QStringLiteral("rightButtonGroup"), bar->rightButtonGroup(), bar);
    s << "titleBarHeight=" << bar->titleBarHeight() << " tabBarHeight=" << bar->tabBarHeight()
      << " categoryHeight=" << bar->categoryHeight() << "\n";
    s << "minimumSizeHint=" << bar->minimumSizeHint().width() << "x" << bar->minimumSizeHint().height() << "\n";
    SARibbonTabBar* tabBar = bar->ribbonTabBar();
    s << "tabRects=";
    for (int i = 0; i < tabBar->count(); ++i) {
        const QRect r = tabBar->tabRect(i);
        s << (i ? ";" : "") << r.x() << "," << r.y() << "," << r.width() << "," << r.height();
    }
    s << "\n";
    return out;
}

bool compareImages(const QImage& actual, const QImage& expected, QString* detail)
{
    if (actual.size() != expected.size()) {
        *detail = QStringLiteral("size %1x%2 vs %3x%4")
                      .arg(actual.width())
                      .arg(actual.height())
                      .arg(expected.width())
                      .arg(expected.height());
        return false;
    }
    if (actual.format() != expected.format()) {
        // Different pixel formats still compare pixel values through convertToFormat.
        return compareImages(actual.convertToFormat(QImage::Format_ARGB32),
                             expected.convertToFormat(QImage::Format_ARGB32),
                             detail);
    }
    int mismatches = 0;
    QPoint firstMismatch;
    for (int y = 0; y < actual.height(); ++y) {
        for (int x = 0; x < actual.width(); ++x) {
            if (actual.pixel(x, y) != expected.pixel(x, y)) {
                if (0 == mismatches) {
                    firstMismatch = QPoint(x, y);
                }
                ++mismatches;
            }
        }
    }
    if (mismatches > 0) {
        *detail = QStringLiteral("%1 mismatching pixels, first at %2,%3")
                      .arg(mismatches)
                      .arg(firstMismatch.x())
                      .arg(firstMismatch.y());
        return false;
    }
    return true;
}

}  // namespace

class TestBarRegionGolden : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void goldenGeometry();
    void screenshotGoldens();
};

void TestBarRegionGolden::goldenGeometry()
{
#if !defined(Q_OS_WIN) || (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
    QSKIP("ribbon bar goldens are recorded on Windows/Qt6; Qt5 lane has no font rendering");
#else
    QString blob;
    for (const GoldenCase& c : goldenMatrix()) {
        std::unique_ptr< SARibbonBar > bar = buildBar(c);
        blob += QStringLiteral("=== case: ") + c.name + QLatin1Char('\n');
        blob += dumpBar(bar.get());
    }

    const QString goldenPath = QStringLiteral(QT_TESTCASE_SOURCEDIR) + QStringLiteral("/golden_bar_regions.txt");
    if (qEnvironmentVariableIsSet("SARIBBON_GOLDEN_REGEN")) {
        QFile out(goldenPath);
        QVERIFY2(out.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text), qPrintable(out.errorString()));
        QTextStream s(&out);
        s << blob;
        out.close();
        QSKIP("SARIBBON_GOLDEN_REGEN set: baseline regenerated");
    }
    QFile in(goldenPath);
    QVERIFY2(in.open(QIODevice::ReadOnly | QIODevice::Text), qPrintable(in.errorString()));
    const QString expected = QString::fromUtf8(in.readAll());
    QCOMPARE(blob, expected);
#endif
}

void TestBarRegionGolden::screenshotGoldens()
{
#if !defined(Q_OS_WIN) || (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
    QSKIP("ribbon bar screenshots are recorded on Windows/Qt6; Qt5 lane has no font rendering");
#else
    struct ShotCase
    {
        QString name;
        SARibbonBar::RibbonStyles style;
        Qt::LayoutDirection direction;
    };
    const QList< ShotCase > cases = {
        { QStringLiteral("loose-ltr"), SARibbonBar::RibbonStyleLooseThreeRow, Qt::LeftToRight },
        { QStringLiteral("loose-rtl"), SARibbonBar::RibbonStyleLooseThreeRow, Qt::RightToLeft },
        { QStringLiteral("compact-ltr"), SARibbonBar::RibbonStyleCompactThreeRow, Qt::LeftToRight },
        { QStringLiteral("compact-rtl"), SARibbonBar::RibbonStyleCompactThreeRow, Qt::RightToLeft },
    };
    const bool regen = qEnvironmentVariableIsSet("SARIBBON_GOLDEN_REGEN");
    for (const ShotCase& sc : cases) {
        GoldenCase gc { sc.name, sc.style, sc.direction };
        std::unique_ptr< SARibbonBar > bar = buildBar(gc);
        const QImage actual = bar->grab().toImage();
        const QString path = QStringLiteral(QT_TESTCASE_SOURCEDIR) + QStringLiteral("/golden_bar_regions_")
                           + sc.name + QStringLiteral(".png");
        if (regen) {
            QVERIFY2(actual.save(path, "PNG"), qPrintable(QStringLiteral("cannot write ") + path));
            continue;
        }
        const QImage expected(path);
        QVERIFY2(!expected.isNull(), qPrintable(QStringLiteral("missing reference image ") + path));
        QString detail;
        const bool same = compareImages(actual, expected, &detail);
        if (!same) {
            const QString actualPath = path + QStringLiteral(".actual.png");
            actual.save(actualPath, "PNG");
        }
        QVERIFY2(same, qPrintable(QStringLiteral("%1 screenshot mismatch: %2 (actual written to %3.actual.png)")
                                      .arg(sc.name, detail, path)));
    }
    if (regen) {
        QSKIP("SARIBBON_GOLDEN_REGEN set: screenshot baselines regenerated");
    }
#endif
}

QTEST_MAIN(TestBarRegionGolden)

#include "tst_barRegionGolden.moc"
