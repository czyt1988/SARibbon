#include <QtTest>
#include "SARibbonThemePalette.h"
#include "SARibbonUtil.h"
#include "SARibbonGlobal.h"
#include <SARibbonCore/SARibbonThemeData.h>
#include <QFile>
#include <QRegularExpression>
#include <QSet>

class TestThemePalette : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void testLoadFromJson();
    void testDerivation();
    void testDarkDerivation();
    void testBlendDerivation();
    void testTokenReplacement();
    void testOpacityModifier();
    void testTransparentTokenPreserved();
    void testQssTokenCoverage();
    void testPaletteAutoLoading();
    void testPaletteAutoLoadingWin7();
    void testAllPalettesLoad();
    void testNewPalettesContainAllTokens();
    void testWin7AndOffice2013TokenCoverage();
    void testSetterRecalculateDerived();
    void testDarkSetterRecalculate();
    void testVariablesPriority();
};

void TestThemePalette::initTestCase()
{
#if defined(SA_RIBBON_WIDGETS_STATIC) || defined(SARIBBON_BUILD_STATIC_LIBS) || defined(QT_STATIC)
    // Static library builds: the widgets archive member carrying the qrc objects
    // is only pulled in when referenced — the Q_INIT_RESOURCE reference here is
    // exactly what pulls it (palette fixtures live in :/SARibbonTheme/...).
    Q_INIT_RESOURCE(SARibbonResource);
#endif
}

void TestThemePalette::testLoadFromJson()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test-blue",
        "isDark": false,
        "keyColors": {
            "accent": "#225497",
            "content-bg": "#f1f1f1"
        }
    })";

    bool success = palette.loadFromJson(json);
    QVERIFY(success);
    QCOMPARE(palette.color("accent").name(), QColor("#225497").name());
    QCOMPARE(palette.color("content-bg").name(), QColor("#f1f1f1").name());
    QCOMPARE(palette.isDark(), false);
}

void TestThemePalette::testDerivation()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test",
        "isDark": false,
        "keyColors": {
            "accent": "#225497"
        },
        "derived": {
            "accent-hover": {"fn": "lighten", "base": "accent", "amount": 15}
        }
    })";

    palette.loadFromJson(json);
    QColor hover = palette.color("accent-hover");
    QVERIFY(hover.isValid());
    QVERIFY(hover.lightness() > QColor("#225497").lightness());
}

void TestThemePalette::testDarkDerivation()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test-dark",
        "isDark": true,
        "keyColors": {
            "accent": "#225497"
        },
        "derived": {
            "accent-hover": {"fn": "lighten", "base": "accent", "amount": 15}
        }
    })";

    palette.loadFromJson(json);
    QColor hover = palette.color("accent-hover");
    // In dark mode, lighten becomes darken
    QVERIFY(hover.lightness() < QColor("#225497").lightness());
}

void TestThemePalette::testBlendDerivation()
{
    // "blend" mixes a second token into the base and is NOT direction-reversed by
    // isDark: the hover tokens of every family rely on that so a dark palette can
    // lift its surface with an accent tint (the hover state used to vanish when
    // it was derived with darken on a near-black content background).
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test-blend",
        "isDark": true,
        "keyColors": {
            "content-bg": "#202020",
            "brand": "#4080c0"
        },
        "derived": {
            "content-hover-bg": {"fn": "blend", "base": "content-bg", "with": "brand", "amount": 25}
        }
    })";
    QVERIFY(palette.loadFromJson(json));
    QCOMPARE(palette.color("content-hover-bg"), QColor(0x28, 0x38, 0x48));

    // A runtime base change recomputes the blend, like every other derived token.
    palette.setContentBgColor(QColor("#000000"));
    QCOMPARE(palette.color("content-hover-bg"), QColor(0x10, 0x20, 0x30));
}

void TestThemePalette::testTransparentTokenPreserved()
{
    // A palette token may opt out with "transparent"; the alpha has to survive
    // both the token accessors and the QSS expansion, otherwise the stylesheet
    // gets opaque black (#000000) instead of a transparent frame.
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test-alpha",
        "keyColors": { "content-bg": "#fef7ff" },
        "fixed": { "hover-border": "transparent" }
    })";
    QVERIFY(palette.loadFromJson(json));
    QCOMPARE(palette.rawValue("hover-border"), QString("#00000000"));
    QCOMPARE(palette.variables().value("hover-border"), QString("#00000000"));

    const QString qss = SA::replaceQssTokens(
        QStringLiteral("SARibbonToolButton:hover { border-color: {{hover-border}}; }"), palette);
    QVERIFY2(qss.contains(QStringLiteral("#00000000")), qPrintable(qss));
}

void TestThemePalette::testTokenReplacement()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test",
        "keyColors": {
            "accent": "#225497",
            "content-bg": "#f1f1f1"
        }
    })";
    palette.loadFromJson(json);

    QString templateQss = "SARibbonBar { background: {{accent}}; }";
    QString result        = SA::replaceQssTokens(templateQss, palette);
    QCOMPARE(result, QString("SARibbonBar { background: #225497; }"));
}

void TestThemePalette::testOpacityModifier()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test",
        "keyColors": {"accent": "#225497"}
    })";
    palette.loadFromJson(json);

    QString templateQss = "QToolButton { bg: {{accent|opacity(0.5)}}; }";
    QString result        = SA::replaceQssTokens(templateQss, palette);
    QCOMPARE(result, QString("QToolButton { bg: #80225497; }"));
}

namespace
{
// Every built-in theme, in family/presentation order. Derived from the core
// descriptor table so a new theme or family is covered without editing a list.
QList< SARibbonTheme > allBuiltInThemes()
{
    QList< SARibbonTheme > themes;
    const QList< SARibbonThemeFamily > families = SARibbon::Core::SARibbonThemeData::families();
    for (SARibbonThemeFamily family : families) {
        themes += SARibbon::Core::SARibbonThemeData::themesOfFamily(family);
    }
    return themes;
}

QList< SARibbonThemeFamily > legacyFamilies()
{
    return { SARibbonThemeFamily::Windows7, SARibbonThemeFamily::Office2013, SARibbonThemeFamily::Office2016 };
}
}  // namespace

void TestThemePalette::testQssTokenCoverage()
{
    // Every built-in theme is rendered from its own template; after replacement
    // no {{token}} may survive. This catches a missing palette token and a
    // descriptor row pointing at the wrong template.
    const QList< SARibbonTheme > themes = allBuiltInThemes();
    QVERIFY(!themes.isEmpty());
    for (SARibbonTheme theme : themes) {
        const QString templatePath = SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme);
        QFile templateFile(templatePath);
        QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 QString("Failed to open template for theme %1: %2")
                     .arg(static_cast< int >(theme))
                     .arg(templatePath)
                     .toUtf8()
                     .constData());

        SA::SARibbonThemePalette palette;
        const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        QVERIFY2(palette.loadFromFile(palettePath),
                 QString("Failed to load palette for theme %1: %2")
                     .arg(static_cast< int >(theme))
                     .arg(palettePath)
                     .toUtf8()
                     .constData());

        const QString qss = SA::replaceQssTokens(QString::fromUtf8(templateFile.readAll()), palette);
        QVERIFY2(!qss.contains(QStringLiteral("{{")),
                 QString("Unreplaced palette token in theme %1").arg(static_cast< int >(theme)).toUtf8().constData());
    }
}

void TestThemePalette::testPaletteAutoLoading()
{
    for (SARibbonTheme theme : allBuiltInThemes()) {
        const QString path = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        QVERIFY2(!path.isEmpty(),
                 QString("No palette path for theme %1").arg(static_cast< int >(theme)).toUtf8().constData());
        QVERIFY2(QFile::exists(path),
                 QString("Palette resource for theme %1 should exist at %2")
                     .arg(static_cast< int >(theme))
                     .arg(path)
                     .toUtf8()
                     .constData());
    }
}

void TestThemePalette::testPaletteAutoLoadingWin7()
{
    // The legacy families keep their period-specific palette and template pairs.
    for (SARibbonThemeFamily family : legacyFamilies()) {
        for (SARibbonTheme theme : SARibbon::Core::SARibbonThemeData::themesOfFamily(family)) {
            const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
            const QString templatePath = SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme);
            QVERIFY2(!palettePath.isEmpty() && QFile::exists(palettePath),
                     QString("Legacy palette missing for theme %1").arg(static_cast< int >(theme)).toUtf8().constData());
            QVERIFY2(!templatePath.isEmpty() && QFile::exists(templatePath),
                     QString("Legacy template missing for theme %1").arg(static_cast< int >(theme)).toUtf8().constData());
        }
    }
}

void TestThemePalette::testAllPalettesLoad()
{
    // Verify every palette JSON can be loaded by SARibbonThemePalette::loadFromFile.
    for (SARibbonTheme theme : allBuiltInThemes()) {
        const QString path = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        SA::SARibbonThemePalette palette;
        QVERIFY2(palette.loadFromFile(path),
                 QString("Failed to load palette from %1 (theme %2)")
                     .arg(path)
                     .arg(static_cast< int >(theme))
                     .toUtf8()
                     .constData());
    }
}

void TestThemePalette::testNewPalettesContainAllTokens()
{
    // Generalised token gate: every palette must define every token its own
    // template uses. A renamed or added token shows up here, not as a silent
    // empty QSS value at runtime.
    const QRegularExpression tokenRe("\\{\\{([^}|]+)");
    for (SARibbonTheme theme : allBuiltInThemes()) {
        QFile templateFile(SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme));
        QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 QString("Failed to open template for theme %1").arg(static_cast< int >(theme)).toUtf8().constData());
        const QString templateQss = QString::fromUtf8(templateFile.readAll());

        QSet< QString > requiredTokens;
        QRegularExpressionMatchIterator it = tokenRe.globalMatch(templateQss);
        while (it.hasNext()) {
            requiredTokens.insert(it.next().captured(1));
        }
        QVERIFY2(!requiredTokens.isEmpty(),
                 QString("Template for theme %1 has no tokens").arg(static_cast< int >(theme)).toUtf8().constData());

        const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        SA::SARibbonThemePalette palette;
        QVERIFY2(palette.loadFromFile(palettePath),
                 QString("Failed to load palette: %1").arg(palettePath).toUtf8().constData());

        const QHash< QString, QString > vars = palette.variables();
        for (const QString& token : requiredTokens) {
            QVERIFY2(vars.contains(token),
                     QString("Palette %1 missing required token '%2'").arg(palettePath).arg(token).toUtf8().constData());
        }
    }
}

void TestThemePalette::testWin7AndOffice2013TokenCoverage()
{
    // Named regression guard for the legacy templates: they use a different
    // token vocabulary than the modern families, so keep an explicit check even
    // though testNewPalettesContainAllTokens covers them generically.
    const QRegularExpression tokenRe("\\{\\{([^}|]+)");
    for (SARibbonThemeFamily family : legacyFamilies()) {
        for (SARibbonTheme theme : SARibbon::Core::SARibbonThemeData::themesOfFamily(family)) {
            QFile templateFile(SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme));
            QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                     QString("Failed to open template for theme %1").arg(static_cast< int >(theme)).toUtf8().constData());
            const QString templateQss = QString::fromUtf8(templateFile.readAll());

            QSet< QString > requiredTokens;
            QRegularExpressionMatchIterator it = tokenRe.globalMatch(templateQss);
            while (it.hasNext()) {
                requiredTokens.insert(it.next().captured(1));
            }

            const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
            SA::SARibbonThemePalette palette;
            QVERIFY2(palette.loadFromFile(palettePath),
                     QString("Failed to load palette: %1").arg(palettePath).toUtf8().constData());
            const QHash< QString, QString > vars = palette.variables();
            for (const QString& token : requiredTokens) {
                QVERIFY2(vars.contains(token),
                         QString("Palette %1 missing token '%2' required by the legacy template")
                             .arg(palettePath)
                             .arg(token)
                             .toUtf8()
                             .constData());
            }
        }
    }
}


void TestThemePalette::testSetterRecalculateDerived()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test-recalc",
        "isDark": false,
        "keyColors": {
            "accent": "#225497"
        },
        "derived": {
            "accent-hover": {"fn": "lighten", "base": "accent", "amount": 15},
            "accent-pressed": {"fn": "darken", "base": "accent", "amount": 10}
        }
    })";

    palette.loadFromJson(json);
    QString originalHover = palette.color("accent-hover").name();
    QString originalPressed = palette.color("accent-pressed").name();

    // Change accent color
    palette.setAccentColor(QColor("#ff0000"));

    // Derived colors should be recalculated
    QString newHover = palette.color("accent-hover").name();
    QString newPressed = palette.color("accent-pressed").name();

    QVERIFY2(newHover != originalHover,
             "accent-hover should change after setAccentColor");
    QVERIFY2(newPressed != originalPressed,
             "accent-pressed should change after setAccentColor");

    // Verify derived colors are based on new accent
    QColor newAccent("#ff0000");
    QColor expectedHover = newAccent.lighter(115);  // lighten 15%
    QCOMPARE(palette.color("accent-hover").name(), expectedHover.name());

    QColor expectedPressed = newAccent.darker(110);  // darken 10%
    QCOMPARE(palette.color("accent-pressed").name(), expectedPressed.name());
}

void TestThemePalette::testDarkSetterRecalculate()
{
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "test-dark-recalc",
        "isDark": true,
        "keyColors": {
            "accent": "#225497"
        },
        "derived": {
            "accent-hover": {"fn": "lighten", "base": "accent", "amount": 15}
        }
    })";

    palette.loadFromJson(json);

    // In dark mode, lighten becomes darken
    QColor originalHover = palette.color("accent-hover");
    QVERIFY2(originalHover.lightness() < QColor("#225497").lightness(),
             "Dark mode: lighten should actually darken");

    palette.setAccentColor(QColor("#ff0000"));

    QColor newHover = palette.color("accent-hover");
    // Dark mode reversal: lighten -> darker
    QVERIFY2(newHover.lightness() < QColor("#ff0000").lightness(),
             "Dark mode: after setter, lighten should still darken");
    QVERIFY2(newHover != originalHover,
             "Derived color should change after setter");
}

void TestThemePalette::testVariablesPriority()
{
    // Test that variables() priority matches color() lookup order:
    // derived > key > fixed
    SA::SARibbonThemePalette palette;
    QByteArray json = R"({
        "name": "priority-test",
        "isDark": false,
        "keyColors": {
            "dupe-token": "#ff0000",
            "key-only": "#00ff00"
        },
        "derived": {
            "dupe-token": {"fn": "lighten", "base": "key-only", "amount": 10}
        },
        "fixed": {
            "dupe-token": "#0000ff",
            "fixed-only": "#808080"
        }
    })";

    palette.loadFromJson(json);

    // "dupe-token" exists in all three layers
    // color() should return derived value (lighten of key-only)
    QColor colorResult = palette.color("dupe-token");
    QString varResult   = palette.variables().value("dupe-token");

    // Both should agree
    QCOMPARE(varResult, colorResult.name());

    // Verify derived wins: dupe-token should be lighten(#00ff00, 10), NOT #ff0000 or #0000ff
    QVERIFY(colorResult.lightness() > QColor("#00ff00").lightness());

    // "key-only" exists only in key layer
    QCOMPARE(palette.color("key-only").name(), QColor("#00ff00").name());
    QCOMPARE(palette.variables().value("key-only"), QColor("#00ff00").name());

    // "fixed-only" exists only in fixed layer
    QCOMPARE(palette.color("fixed-only").name(), QColor("#808080").name());
    QCOMPARE(palette.variables().value("fixed-only"), QColor("#808080").name());
}

QTEST_MAIN(TestThemePalette)
#include "tst_themepalette.moc"
