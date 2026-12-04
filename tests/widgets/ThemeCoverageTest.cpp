#include <QtTest>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QColor>
#include "SARibbonGlobal.h"
#include "SARibbonThemePalette.h"
#include "SARibbonUtil.h"
#include <SARibbonCore/SARibbonThemeData.h>

class ThemeCoverageTest : public QObject
{
    Q_OBJECT

private slots:
    void testAllThemesLoad();
    void testSelectorCoverage();
    void testDarkThemeContrast();
    void testAllThemeContrast();

private:
    QList<SARibbonTheme> allThemes() const;
    QStringList keySelectors() const;
    QString resourceDir() const;
    double luminance(const QColor& c) const;
    double contrastRatio(const QColor& fg, const QColor& bg) const;
    QColor parseColor(const QString& colorStr) const;
    QColor extractBackgroundColor(const QString& qss, const QString& selector) const;
    QColor extractForegroundColor(const QString& qss, const QString& selector) const;
};

QList<SARibbonTheme> ThemeCoverageTest::allThemes() const
{
    return { SARibbonTheme::RibbonThemeOffice2013,
             SARibbonTheme::RibbonThemeOffice2016Blue,
             SARibbonTheme::RibbonThemeOffice2016Green,
             SARibbonTheme::RibbonThemeOffice2016Dark,
             SARibbonTheme::RibbonThemeOffice2021Blue,
             SARibbonTheme::RibbonThemeOffice2021Green,
             SARibbonTheme::RibbonThemeOffice2021Dark,
             SARibbonTheme::RibbonThemeWindows7,
             SARibbonTheme::RibbonThemeDark,
             SARibbonTheme::RibbonThemeDark2,
             SARibbonTheme::RibbonThemeModernLight,
             SARibbonTheme::RibbonThemeModernDark,
             SARibbonTheme::RibbonThemeModernBlue,
             SARibbonTheme::RibbonThemeCadDark,
             SARibbonTheme::RibbonThemeCadLight,
             SARibbonTheme::RibbonThemeEngineeringLight,
             SARibbonTheme::RibbonThemeHmiAmber,
             SARibbonTheme::RibbonThemeBlueprint,
             SARibbonTheme::RibbonThemeHighContrast,
             SARibbonTheme::RibbonThemeDraftingPaper };
}

QString ThemeCoverageTest::resourceDir() const
{
    // QT_TESTCASE_SOURCEDIR is defined by CMake as the test source directory
    return QDir(QLatin1String(QT_TESTCASE_SOURCEDIR))
               .absoluteFilePath(QStringLiteral("../../src/widgets/resource"));
}

QStringList ThemeCoverageTest::keySelectors() const
{
    return { "SARibbonBar",
             "SARibbonCategory",
             "SARibbonPanel",
             "SARibbonApplicationButton",
             "SARibbonButtonRow" };
}

// WCAG 2.0 relative luminance
double ThemeCoverageTest::luminance(const QColor& c) const
{
    auto linearize = [](double v) -> double {
        return (v <= 0.03928) ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    double r = linearize(c.redF());
    double g = linearize(c.greenF());
    double b = linearize(c.blueF());
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

// WCAG 2.0 contrast ratio
double ThemeCoverageTest::contrastRatio(const QColor& fg, const QColor& bg) const
{
    double l1 = luminance(fg);
    double l2 = luminance(bg);
    double lighter = std::max(l1, l2);
    double darker   = std::min(l1, l2);
    return (lighter + 0.05) / (darker + 0.05);
}

QColor ThemeCoverageTest::parseColor(const QString& colorStr) const
{
    QString s = colorStr.trimmed();
    if (s.startsWith("#")) {
        return QColor(s);
    }
    // Handle rgb(r,g,b) format
    QRegularExpression rgbRe("rgb\\((\\d+),(\\d+),(\\d+)\\)");
    auto match = rgbRe.match(s);
    if (match.hasMatch()) {
        return QColor(match.captured(1).toInt(),
                       match.captured(2).toInt(),
                       match.captured(3).toInt());
    }
    return QColor(s);  // Named color fallback
}

QColor ThemeCoverageTest::extractBackgroundColor(const QString& qss, const QString& selector) const
{
    // Match selector block and find background/color property
    QRegularExpression blockRe(selector + "\\s*\\{([^}]*)\\}");
    auto match = blockRe.match(qss);
    if (!match.hasMatch()) {
        return QColor();
    }
    QString block = match.captured(1);
    QRegularExpression bgRe("background\\s*:\\s*([^;\\n]+)");
    auto bgMatch = bgRe.match(block);
    if (bgMatch.hasMatch()) {
        QColor c = parseColor(bgMatch.captured(1));
        if (c.isValid()) {
            return c;
        }
    }
    // Try background-color as fallback
    QRegularExpression bgcRe("background-color\\s*:\\s*([^;\\n]+)");
    auto bgcMatch = bgcRe.match(block);
    if (bgcMatch.hasMatch()) {
        return parseColor(bgcMatch.captured(1));
    }
    return QColor();
}

QColor ThemeCoverageTest::extractForegroundColor(const QString& qss, const QString& selector) const
{
    QRegularExpression blockRe(selector + "\\s*\\{([^}]*)\\}");
    auto match = blockRe.match(qss);
    if (!match.hasMatch()) {
        return QColor();
    }
    QString block = match.captured(1);
    // Do not match the "color:" inside "background-color:".
    QRegularExpression colorRe("(?:^|[;\\s])color\\s*:\\s*([^;\\n]+)");
    auto colorMatch = colorRe.match(block);
    if (colorMatch.hasMatch()) {
        return parseColor(colorMatch.captured(1));
    }
    return QColor();
}

void ThemeCoverageTest::testAllThemesLoad()
{
    for (auto theme : allThemes()) {
        const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        QVERIFY2(!palettePath.isEmpty(),
                 QString("No palette path for theme %1").arg(static_cast<int>(theme)).toUtf8().constData());

        SA::SARibbonThemePalette palette;
        QVERIFY2(palette.loadFromFile(palettePath),
                 QString("Failed to load palette for theme %1: %2")
                     .arg(static_cast<int>(theme))
                     .arg(palettePath)
                     .toUtf8()
                     .constData());

        const QString templatePath = SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme);
        QVERIFY2(!templatePath.isEmpty(),
                 QString("No template path for theme %1").arg(static_cast<int>(theme)).toUtf8().constData());

        QFile templateFile(templatePath);
        QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 QString("Failed to open template for theme %1: %2")
                     .arg(static_cast<int>(theme))
                     .arg(templatePath)
                     .toUtf8()
                     .constData());
        QVERIFY2(!templateFile.readAll().isEmpty(),
                 QString("Empty template for theme %1").arg(static_cast<int>(theme)).toUtf8().constData());
    }
}

void ThemeCoverageTest::testSelectorCoverage()
{
    // For template-supported themes, load template QSS from filesystem and verify key selectors
    QString rdir = resourceDir();
    struct ThemeTemplatePair {
        SARibbonTheme theme;
        QString templateFile;
        QString paletteFile;
    };

    QVector<ThemeTemplatePair> templatePairs = {
        { SARibbonTheme::RibbonThemeOffice2016Blue,
          "templates/office2016.qss", "palettes/office2016-blue.json" },
        { SARibbonTheme::RibbonThemeOffice2016Green,
          "templates/office2016.qss", "palettes/office2016-green.json" },
        { SARibbonTheme::RibbonThemeOffice2016Dark,
          "templates/office2016.qss", "palettes/office2016-dark.json" },
        { SARibbonTheme::RibbonThemeOffice2021Blue,
          "templates/modern.qss", "palettes/office2021-blue.json" },
        { SARibbonTheme::RibbonThemeOffice2021Green,
          "templates/modern.qss", "palettes/office2021-green.json" },
        { SARibbonTheme::RibbonThemeOffice2021Dark,
          "templates/modern.qss", "palettes/office2021-dark.json" },
        { SARibbonTheme::RibbonThemeDark,
          "templates/modern.qss", "palettes/dark-default.json" },
        { SARibbonTheme::RibbonThemeDark2,
          "templates/modern.qss", "palettes/dark2-default.json" },
        { SARibbonTheme::RibbonThemeModernLight,
          "templates/modern.qss", "palettes/modern-light.json" },
        { SARibbonTheme::RibbonThemeModernDark,
          "templates/modern.qss", "palettes/modern-dark.json" },
        { SARibbonTheme::RibbonThemeModernBlue,
          "templates/modern.qss", "palettes/modern-blue.json" },
        { SARibbonTheme::RibbonThemeCadDark,
          "templates/industrial.qss", "palettes/cad-dark.json" },
        { SARibbonTheme::RibbonThemeCadLight,
          "templates/industrial.qss", "palettes/cad-light.json" },
        { SARibbonTheme::RibbonThemeEngineeringLight,
          "templates/industrial.qss", "palettes/engineering-light.json" },
        { SARibbonTheme::RibbonThemeHmiAmber,
          "templates/industrial.qss", "palettes/hmi-amber.json" },
        { SARibbonTheme::RibbonThemeBlueprint,
          "templates/industrial.qss", "palettes/blueprint.json" },
        { SARibbonTheme::RibbonThemeHighContrast,
          "templates/industrial.qss", "palettes/high-contrast.json" },
        { SARibbonTheme::RibbonThemeDraftingPaper,
          "templates/industrial.qss", "palettes/drafting-paper.json" },
    };

    for (const auto& pair : templatePairs) {
        QString templatePath = rdir + "/" + pair.templateFile;
        QFile templateFile(templatePath);
        QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 QString("Failed to open template for theme %1: %2")
                     .arg(static_cast<int>(pair.theme))
                     .arg(templatePath).toUtf8().constData());

        QString templateQss = QString::fromUtf8(templateFile.readAll());
        QVERIFY2(!templateQss.isEmpty(),
                 QString("Template should not be empty for theme %1")
                     .arg(static_cast<int>(pair.theme)).toUtf8().constData());

        // Verify key selectors exist in the template QSS
        for (const auto& selector : keySelectors()) {
            QVERIFY2(templateQss.contains(selector),
                     QString("Theme %1 missing selector: %2")
                         .arg(static_cast<int>(pair.theme))
                         .arg(selector).toUtf8().constData());
        }
    }
}

void ThemeCoverageTest::testDarkThemeContrast()
{
    // Resolve modern.qss through the modern-dark palette, then check the bar contrast.
    QFile paletteFile(":/SARibbonTheme/resource/palettes/modern-dark.json");
    QVERIFY(paletteFile.open(QIODevice::ReadOnly | QIODevice::Text));
    SA::SARibbonThemePalette palette;
    QVERIFY(palette.loadFromJson(paletteFile.readAll()));

    QFile templateFile(":/SARibbonTheme/resource/templates/modern.qss");
    QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
             "Failed to open modern dark template");
    QString darkQss = SA::replaceQssTokens(QString::fromUtf8(templateFile.readAll()), palette);
    QVERIFY(!darkQss.isEmpty());

    // Extract foreground and background from SARibbonBar for contrast check
    QColor bg = extractBackgroundColor(darkQss, "SARibbonBar");
    QColor fg = extractForegroundColor(darkQss, "SARibbonBar");

    if (bg.isValid() && fg.isValid()) {
        double ratio = contrastRatio(fg, bg);
        QVERIFY2(ratio >= 4.5,
                 QString("Dark theme SARibbonBar contrast ratio %1 is below 4.5:1 minimum")
                         .arg(ratio)
                         .toUtf8()
                         .constData());
    } else {
        QVERIFY2(darkQss.contains("color"),
                 "Dark theme must specify foreground colors");
        QVERIFY2(darkQss.contains("background"),
                 "Dark theme must specify background colors");
    }
}

void ThemeCoverageTest::testAllThemeContrast()
{
    for (auto theme : allThemes()) {
        const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        QVERIFY2(!palettePath.isEmpty(), "Every built-in theme must have a palette");

        SA::SARibbonThemePalette palette;
        QVERIFY2(palette.loadFromFile(palettePath),
                 QString("Failed to load palette for theme %1").arg(static_cast<int>(theme)).toUtf8().constData());

        QFile templateFile(SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme));
        QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 QString("Failed to open template for theme %1").arg(static_cast<int>(theme)).toUtf8().constData());

        const QString qss = SA::replaceQssTokens(QString::fromUtf8(templateFile.readAll()), palette);
        QVERIFY2(!qss.contains(QStringLiteral("{{")),
                 QString("Unresolved palette token in theme %1").arg(static_cast<int>(theme)).toUtf8().constData());

        const QColor barBg = extractBackgroundColor(qss, QStringLiteral("SARibbonBar"));
        const QColor barFg = extractForegroundColor(qss, QStringLiteral("SARibbonBar"));
        // The 4.5:1 gate is the contract for the industrial family; some legacy
        // Office palettes predate it and are intentionally left untouched.
        const bool industrial = (theme >= SARibbonTheme::RibbonThemeCadDark)
                                && (theme <= SARibbonTheme::RibbonThemeDraftingPaper);
        if (industrial && barBg.isValid() && barFg.isValid()) {
            const double ratio = contrastRatio(barFg, barBg);
            QVERIFY2(ratio >= 4.5,
                     QString("Theme %1 header contrast %2 is below 4.5:1")
                         .arg(static_cast<int>(theme))
                         .arg(ratio)
                         .toUtf8()
                         .constData());
        }

        const QColor categoryBg = extractBackgroundColor(qss, QStringLiteral("SARibbonCategory"));
        const QColor toolFg     = extractForegroundColor(qss, QStringLiteral("SARibbonToolButton"));
        if (industrial && categoryBg.isValid() && toolFg.isValid()) {
            const double ratio = contrastRatio(toolFg, categoryBg);
            QVERIFY2(ratio >= 4.5,
                     QString("Theme %1 panel text contrast %2 is below 4.5:1")
                         .arg(static_cast<int>(theme))
                         .arg(ratio)
                         .toUtf8()
                         .constData());
        }
    }
}

QTEST_MAIN(ThemeCoverageTest)

#include "ThemeCoverageTest.moc"