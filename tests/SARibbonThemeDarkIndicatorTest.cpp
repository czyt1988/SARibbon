#include <QtTest>
#include <QApplication>
#include <QIcon>
#include <QImage>
#include <QPalette>
#include <QStyleFactory>

#include "SARibbonGlobal.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonGallery.h"
#include "SARibbonMainWindow.h"
#include "SARibbonPanel.h"
#include "SARibbonThemeData.h"
#include "SARibbonThemeManager.h"
#include "SARibbonThemePalette.h"
#include "SARibbonUtil.h"

/**
 * \if ENGLISH
 * @brief Regression test for the control indicators and the application-wide theme linkage
 * @details Covers the two dark-theme glyph bugs (combo/spin arrows are QSS images, gallery paging
 *          buttons are icons) plus the palette/QSS helpers that let non-ribbon windows follow the
 *          ribbon theme. The checks iterate the whole built-in theme table, so a newly added family
 *          or palette is covered automatically.
 * \endif
 *
 * \if CHINESE
 * @brief 控制按钮指示器与应用级主题联动的回归测试
 * @details 覆盖两个深色主题图元问题（组合框/微调框箭头是 QSS 图片，Gallery 分页按钮是图标），
 *          以及让非 ribbon 窗口跟随 ribbon 主题的调色板/QSS 辅助函数。检查遍历整张内置主题表，
 *          因此新增系列或调色板会自动纳入覆盖。
 * \endif
 */
class SARibbonThemeDarkIndicatorTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testIndicatorAssetsFollowTheme();
    void testThemeApplicationStyleSheetCoverage();
    void testGalleryButtonsFollowTheme();
    void testGalleryFollowsThemeSwitch();
    void testApplicationPaletteMatchesTheme();
    void testApplicationThemeSwitch();

private:
    static QList< SARibbonTheme > builtInThemes();
    static int maxGlyphLightness(const QIcon& icon);
};

QList< SARibbonTheme > SARibbonThemeDarkIndicatorTest::builtInThemes()
{
    QList< SARibbonTheme > themes;
    const QList< SARibbonThemeFamily > families = SA::SARibbonThemeData::families();
    for (SARibbonThemeFamily family : families) {
        themes += SA::SARibbonThemeData::themesOfFamily(family);
    }
    return themes;
}

int SARibbonThemeDarkIndicatorTest::maxGlyphLightness(const QIcon& icon)
{
    const QImage image = icon.pixmap(QSize(11, 10)).toImage();
    if (image.isNull()) {
        return -1;
    }
    int brightest = -1;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() > 0) {
                brightest = qMax(brightest, c.lightness());
            }
        }
    }
    return brightest;
}

void SARibbonThemeDarkIndicatorTest::testIndicatorAssetsFollowTheme()
{
    const QList< SARibbonTheme > themes = builtInThemes();
    QVERIFY(!themes.isEmpty());
    for (SARibbonTheme theme : themes) {
        const QString qss = SA::getBuiltInRibbonThemeQss(theme);
        QVERIFY2(!qss.isEmpty(), qPrintable(QString("empty QSS for theme %1").arg(static_cast< int >(theme))));
        // Every template token must resolve; the spin-box rules are part of that contract.
        QVERIFY2(!qss.contains(QStringLiteral("{{")),
                 qPrintable(QString("unresolved token in theme %1").arg(static_cast< int >(theme))));
        QVERIFY2(qss.contains(QStringLiteral("SARibbonPanel > QSpinBox::up-arrow")),
                 qPrintable(QString("missing spin-box arrow rule in theme %1").arg(static_cast< int >(theme))));

        const bool dark            = SA::SARibbonThemeData::isDarkTheme(theme);
        const QString expectedDown = dark ? QStringLiteral("ArrowDownDark.png") : QStringLiteral("ArrowDown.png");
        const QString expectedUp   = dark ? QStringLiteral("ArrowUpDark.png") : QStringLiteral("ArrowUp.png");
        QVERIFY2(qss.contains(expectedDown),
                 qPrintable(QString("wrong down arrow for theme %1").arg(static_cast< int >(theme))));
        QVERIFY2(qss.contains(expectedUp),
                 qPrintable(QString("wrong up arrow for theme %1").arg(static_cast< int >(theme))));
        if (dark) {
            QVERIFY(!qss.contains(QStringLiteral("url(:/SARibbon/image/resource/ArrowDown.png)")));
        } else {
            QVERIFY(!qss.contains(QStringLiteral("ArrowDownDark.png")));
        }
    }
}

void SARibbonThemeDarkIndicatorTest::testThemeApplicationStyleSheetCoverage()
{
    const QList< SARibbonTheme > themes = builtInThemes();
    for (SARibbonTheme theme : themes) {
        const QString qss = SA::themeApplicationStyleSheet(theme);
        QVERIFY2(!qss.isEmpty(),
                 qPrintable(QString("empty application QSS for theme %1").arg(static_cast< int >(theme))));
        QVERIFY2(!qss.contains(QStringLiteral("{{")),
                 qPrintable(QString("unresolved token in app QSS for theme %1").arg(static_cast< int >(theme))));
        // The sheet must cover the surfaces the user asked about.
        QVERIFY(qss.contains(QStringLiteral("QDockWidget::title")));
        QVERIFY(qss.contains(QStringLiteral("QMdiArea")));
        QVERIFY(qss.contains(QStringLiteral("QSpinBox::down-arrow")));

        const bool dark = SA::SARibbonThemeData::isDarkTheme(theme);
        QVERIFY2(qss.contains(dark ? QStringLiteral("ArrowDownDark.png") : QStringLiteral("ArrowDown.png")),
                 qPrintable(QString("application QSS arrow mismatch for theme %1").arg(static_cast< int >(theme))));
    }

    // A user-defined theme owns its palette and stylesheet.
    QVERIFY(SA::themeApplicationStyleSheet(SARibbonTheme::RibbonThemeUserDefine).isEmpty());
}

void SARibbonThemeDarkIndicatorTest::testGalleryButtonsFollowTheme()
{
    SARibbonMainWindow w;
    SARibbonBar* bar = w.ribbonBar();
    QVERIFY(bar != nullptr);
    SARibbonCategory* page = new SARibbonCategory();
    bar->addCategoryPage(page);
    SARibbonPanel* panel = new SARibbonPanel();
    page->addPanel(panel);
    SARibbonGallery* gallery = panel->addGallery();
    QVERIFY(gallery != nullptr);

    const QList< SARibbonGalleryButton* > buttons = gallery->findChildren< SARibbonGalleryButton* >();
    QCOMPARE(buttons.size(), 3);

    w.setRibbonTheme(SARibbonTheme::RibbonThemeModernDark);
    QVERIFY(gallery->isDarkSurface());
    for (SARibbonGalleryButton* button : buttons) {
        const int lightness = maxGlyphLightness(button->icon());
        QVERIFY2(lightness > 200, qPrintable(QString("paging glyph is not light on a dark theme: %1").arg(lightness)));
    }

    w.setRibbonTheme(SARibbonTheme::RibbonThemeModernLight);
    QVERIFY(!gallery->isDarkSurface());
    for (SARibbonGalleryButton* button : buttons) {
        const int lightness = maxGlyphLightness(button->icon());
        QVERIFY2(lightness >= 0 && lightness < 60,
                 qPrintable(QString("paging glyph is not dark on a light theme: %1").arg(lightness)));
    }
}

void SARibbonThemeDarkIndicatorTest::testGalleryFollowsThemeSwitch()
{
    SARibbonMainWindow w;
    SARibbonBar* bar       = w.ribbonBar();
    SARibbonCategory* page = new SARibbonCategory();
    bar->addCategoryPage(page);
    SARibbonPanel* panel = new SARibbonPanel();
    page->addPanel(panel);
    SARibbonGallery* gallery = panel->addGallery();

    // Walk the dark themes: the icon variant must follow each switch, including the families that
    // the old hard-coded switch in SARibbonGallery did not know about.
    const QList< SARibbonTheme > themes = builtInThemes();
    for (SARibbonTheme theme : themes) {
        w.setRibbonTheme(theme);
        const bool dark = SA::SARibbonThemeData::isDarkTheme(theme);
        QCOMPARE(gallery->isDarkSurface(), dark);
        const QList< SARibbonGalleryButton* > buttons = gallery->findChildren< SARibbonGalleryButton* >();
        for (SARibbonGalleryButton* button : buttons) {
            const int lightness = maxGlyphLightness(button->icon());
            if (dark) {
                QVERIFY2(lightness > 200,
                         qPrintable(QString("dark theme %1 kept a dark glyph").arg(static_cast< int >(theme))));
            } else {
                QVERIFY2(lightness >= 0 && lightness < 60,
                         qPrintable(QString("light theme %1 kept a light glyph").arg(static_cast< int >(theme))));
            }
        }
    }
}

void SARibbonThemeDarkIndicatorTest::testApplicationPaletteMatchesTheme()
{
    const QPalette dark = SA::themePalette(SARibbonTheme::RibbonThemeModernDark);
    QVERIFY(dark.color(QPalette::Window).lightness() < 60);
    QVERIFY(dark.color(QPalette::WindowText).lightness() > 190);
    QVERIFY(dark.color(QPalette::Inactive, QPalette::Window).lightness() < 60);
    QVERIFY(dark.color(QPalette::Disabled, QPalette::Window).lightness() < 60);

    const QPalette light = SA::themePalette(SARibbonTheme::RibbonThemeModernLight);
    QVERIFY(light.color(QPalette::Window).lightness() > 200);
    QVERIFY(light.color(QPalette::WindowText).lightness() < 80);

    // User-defined themes have no built-in palette; the platform default is returned untouched.
    const QPalette user = SA::themePalette(SARibbonTheme::RibbonThemeUserDefine);
    QCOMPARE(user.color(QPalette::Window), QPalette().color(QPalette::Window));
}

void SARibbonThemeDarkIndicatorTest::testApplicationThemeSwitch()
{
    // Enabled by default: the previous behavior (ribbon theme also themes the application) stays.
    QVERIFY(SA::isEnableApplicationTheme());

    const QPalette originalPalette = qApp->palette();
    const QString originalSheet    = qApp->styleSheet();
    auto restoreApplicationState   = qScopeGuard([ originalPalette, originalSheet ]() {
        SA::setEnableApplicationTheme(true);
        qApp->setPalette(originalPalette);
        qApp->setStyleSheet(originalSheet);
    });

    SA::applyThemeToApplication(SARibbonTheme::RibbonThemeModernDark);
    const QColor darkWindow = SA::themePalette(SARibbonTheme::RibbonThemeModernDark).color(QPalette::Window);
    QCOMPARE(qApp->palette().color(QPalette::Window), darkWindow);
    const QString darkSheet = qApp->styleSheet();
    QVERIFY(!darkSheet.isEmpty());

    // With the switch off, applyThemeToApplication() must leave the application palette and
    // stylesheet alone: that is what keeps a user-owned global theme intact.
    SA::setEnableApplicationTheme(false);
    QVERIFY(!SA::isEnableApplicationTheme());
    SA::applyThemeToApplication(SARibbonTheme::RibbonThemeModernLight);
    QCOMPARE(qApp->styleSheet(), darkSheet);
    QCOMPARE(qApp->palette().color(QPalette::Window), darkWindow);

    // The pure generators keep working while the switch is off; applications can still merge them.
    QVERIFY(!SA::themeApplicationStyleSheet(SARibbonTheme::RibbonThemeModernLight).isEmpty());

    // Re-enabling restores the linkage immediately.
    SA::setEnableApplicationTheme(true);
    SA::applyThemeToApplication(SARibbonTheme::RibbonThemeModernLight);
    QCOMPARE(qApp->palette().color(QPalette::Window),
             SA::themePalette(SARibbonTheme::RibbonThemeModernLight).color(QPalette::Window));
}

QTEST_MAIN(SARibbonThemeDarkIndicatorTest)

#include "SARibbonThemeDarkIndicatorTest.moc"
