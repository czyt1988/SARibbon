#include <QtTest>
#include <QApplication>
#include <QFile>
#include <QSet>
#include "SARibbonGlobal.h"
#include "SARibbonThemeData.h"

/**
 * @brief Tests for the built-in theme descriptor table (SA::SARibbonThemeData)
 * @details Guards the two properties the theme chooser and the theme manager rely on:
 *          every built-in theme has a palette and a template resource, and the family
 *          table covers every built-in theme exactly once. Also pins the historical
 *          2.x enum values so a future reordering cannot silently break binaries.
 */
class SARibbonThemeDataTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testHistoricalThemeValuesAreStable();
    void testEveryBuiltInThemeIsComplete();
    void testFamilyTableCoversEveryThemeOnce();
    void testThemeFamiliesOfNewThemes();
    void testTabIndicatorByFamily();
    void testLegacyThemesKeepTheirFiles();
};

void SARibbonThemeDataTest::testHistoricalThemeValuesAreStable()
{
    // Values 0-9 are part of the 2.x API contract; the 3.0 families are additive.
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeWindows7), 0);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2013), 1);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2016Blue), 2);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2016Green), 3);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2016Dark), 4);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2021Blue), 5);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2021Green), 6);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeOffice2021Dark), 7);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeDark), 8);
    QCOMPARE(static_cast< int >(SARibbonTheme::RibbonThemeDark2), 9);
}

void SARibbonThemeDataTest::testEveryBuiltInThemeIsComplete()
{
    int themeCount = 0;
    for (SARibbonThemeFamily family : SA::SARibbonThemeData::families()) {
        for (SARibbonTheme theme : SA::SARibbonThemeData::themesOfFamily(family)) {
            ++themeCount;
            QVERIFY2(SA::SARibbonThemeData::isBuiltInTheme(theme), "built-in theme missing from the table");
            QVERIFY2(!SA::SARibbonThemeData::themeDisplayName(theme).isEmpty(), "theme has no display name");

            const QString palettePath = SA::SARibbonThemeData::themePalettePath(theme);
            QVERIFY2(!palettePath.isEmpty(), qPrintable(QStringLiteral("empty palette path: %1").arg(SA::SARibbonThemeData::themeDisplayName(theme))));
            QVERIFY2(QFile::exists(palettePath), qPrintable(QStringLiteral("missing palette: %1").arg(palettePath)));

            const QString templatePath = SA::SARibbonThemeData::themeTemplatePath(theme);
            QVERIFY2(!templatePath.isEmpty(), qPrintable(QStringLiteral("empty template path: %1").arg(SA::SARibbonThemeData::themeDisplayName(theme))));
            QVERIFY2(QFile::exists(templatePath), qPrintable(QStringLiteral("missing template: %1").arg(templatePath)));
        }
    }
    QCOMPARE(themeCount, 30);
    QCOMPARE(SA::SARibbonThemeData::families().size(), 8);
}

void SARibbonThemeDataTest::testFamilyTableCoversEveryThemeOnce()
{
    QSet< int > seen;
    for (SARibbonThemeFamily family : SA::SARibbonThemeData::families()) {
        const QList< SARibbonTheme > themes = SA::SARibbonThemeData::themesOfFamily(family);
        QVERIFY2(!themes.isEmpty(), "family without themes");
        for (SARibbonTheme theme : themes) {
            QVERIFY2(!seen.contains(static_cast< int >(theme)), "theme listed in more than one family");
            seen.insert(static_cast< int >(theme));
            QCOMPARE(SA::SARibbonThemeData::themeFamily(theme), family);
        }
        QCOMPARE(SA::SARibbonThemeData::defaultThemeOfFamily(family), themes.first());
    }
}

void SARibbonThemeDataTest::testThemeFamiliesOfNewThemes()
{
    // The 3.0 families must not fall back to the historical values.
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeModernLight), SARibbonThemeFamily::Modern);
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeEngineeringBlueprint), SARibbonThemeFamily::Engineering);
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeHighContrastWhite), SARibbonThemeFamily::HighContrast);
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeClassicSilver), SARibbonThemeFamily::Classic);
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeTonalDark), SARibbonThemeFamily::Tonal);
    // Office 2021 / Dark / Dark2 were merged into Modern by 3.0.
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeOffice2021Blue), SARibbonThemeFamily::Modern);
    QCOMPARE(SA::SARibbonThemeData::themeFamily(SARibbonTheme::RibbonThemeDark2), SARibbonThemeFamily::Modern);

    // Dark flag vs dark-header flag are independent dimensions.
    QVERIFY(SA::SARibbonThemeData::isDarkTheme(SARibbonTheme::RibbonThemeModernDark));
    QVERIFY(!SA::SARibbonThemeData::isDarkHeaderTheme(SARibbonTheme::RibbonThemeModernLight));
    QVERIFY(SA::SARibbonThemeData::isDarkHeaderTheme(SARibbonTheme::RibbonThemeOffice2016Blue));
    QVERIFY(SA::SARibbonThemeData::isDarkHeaderTheme(SARibbonTheme::RibbonThemeModernBlue));
    QVERIFY(!SA::SARibbonThemeData::isDarkTheme(SARibbonTheme::RibbonThemeModernBlue));
}

void SARibbonThemeDataTest::testTabIndicatorByFamily()
{
    // Structural identity: Modern underlines, Tonal pills, everything else lets QSS fill the tab.
    QCOMPARE(SA::SARibbonThemeData::themeTabIndicator(SARibbonTheme::RibbonThemeModernLight), SARibbonTabIndicator::Underline);
    QCOMPARE(SA::SARibbonThemeData::themeTabIndicator(SARibbonTheme::RibbonThemeModernMidnight), SARibbonTabIndicator::Underline);
    QCOMPARE(SA::SARibbonThemeData::themeTabIndicator(SARibbonTheme::RibbonThemeTonalLight), SARibbonTabIndicator::Pill);
    QCOMPARE(SA::SARibbonThemeData::themeTabIndicator(SARibbonTheme::RibbonThemeEngineeringLight), SARibbonTabIndicator::None);
    QCOMPARE(SA::SARibbonThemeData::themeTabIndicator(SARibbonTheme::RibbonThemeOffice2016Blue), SARibbonTabIndicator::None);
    // User-defined themes are not described by the table.
    QCOMPARE(SA::SARibbonThemeData::themeTabIndicator(SARibbonTheme::RibbonThemeUserDefine), SARibbonTabIndicator::None);
}

void SARibbonThemeDataTest::testLegacyThemesKeepTheirFiles()
{
    // The historical palettes/templates must stay the 2.x files, so upgrading does not
    // change the appearance of an existing application.
    QCOMPARE(SA::SARibbonThemeData::themePalettePath(SARibbonTheme::RibbonThemeOffice2016Blue),
             QStringLiteral(":/SARibbonTheme/resource/palettes/office2016-blue.json"));
    QCOMPARE(SA::SARibbonThemeData::themeTemplatePath(SARibbonTheme::RibbonThemeOffice2016Blue),
             QStringLiteral(":/SARibbonTheme/resource/templates/office2016.qss"));
    QCOMPARE(SA::SARibbonThemeData::themePalettePath(SARibbonTheme::RibbonThemeDark),
             QStringLiteral(":/SARibbonTheme/resource/palettes/dark-default.json"));
    QCOMPARE(SA::SARibbonThemeData::defaultTheme(), SARibbonTheme::RibbonThemeOffice2021Blue);
}

QTEST_MAIN(SARibbonThemeDataTest)
#include "SARibbonThemeDataTest.moc"
