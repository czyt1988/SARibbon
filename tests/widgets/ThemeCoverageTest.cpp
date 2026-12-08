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
    void testEveryThemeHasHoverBorder();
    void testDarkThemeHoverIsVisible();
    void testDarkAndHighContrastTabHoverIsVisible();
    void testOffice2016TabStateTokens();
    void testOffice2013TabBaseline();

private:
    QList<SARibbonTheme> allThemes() const;
    QStringList keySelectors() const;
    QString resourceDir() const;
    double luminance(const QColor& c) const;
    double contrastRatio(const QColor& fg, const QColor& bg) const;
    QColor parseColor(const QString& colorStr) const;
    QColor extractBackgroundColor(const QString& qss, const QString& selector) const;
    QColor extractForegroundColor(const QString& qss, const QString& selector) const;
    QColor themeColor(SARibbonTheme theme, const QString& token) const;
    int colorDistance(const QColor& a, const QColor& b) const;
};

QList<SARibbonTheme> ThemeCoverageTest::allThemes() const
{
    // Drive the coverage from the core family table: a theme added to any family
    // is covered automatically, and a family that stops resolving its palettes
    // fails here instead of silently disappearing from the list.
    QList<SARibbonTheme> themes;
    const QList<SARibbonThemeFamily> families = SARibbon::Core::SARibbonThemeData::families();
    for (SARibbonThemeFamily family : families) {
        themes += SARibbon::Core::SARibbonThemeData::themesOfFamily(family);
    }
    return themes;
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

QColor ThemeCoverageTest::themeColor(SARibbonTheme theme, const QString& token) const
{
    SA::SARibbonThemePalette palette;
    if (!palette.loadFromFile(SARibbon::Core::SARibbonThemeData::themePalettePath(theme))) {
        return QColor();
    }
    return palette.color(token);
}

int ThemeCoverageTest::colorDistance(const QColor& a, const QColor& b) const
{
    if (!a.isValid() || !b.isValid()) {
        return -1;
    }
    // Chebyshev distance in RGB: the largest single-channel step is what the eye
    // notices on a flat surface, so it is a better "is the hover visible?" probe
    // than an averaged Euclidean distance.
    return qMax(qAbs(a.red() - b.red()),
                qMax(qAbs(a.green() - b.green()), qAbs(a.blue() - b.blue())));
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
    // Resolve every theme's template/palette through the same core mapping the
    // runtime uses, then load the file from the source tree. This keeps the test
    // honest when a palette or template is renamed: no second hand-written map.
    const QString rdir    = resourceDir();
    const QString prefix  = QStringLiteral(":/SARibbonTheme/resource/");
    const QList<SARibbonTheme> themes = allThemes();
    for (SARibbonTheme theme : themes) {
        const QString templateRel = SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme).mid(prefix.size());
        QVERIFY2(!templateRel.isEmpty(),
                 QString("No template path for theme %1").arg(static_cast<int>(theme)).toUtf8().constData());
        const QString templatePath = rdir + "/" + templateRel;
        QFile templateFile(templatePath);
        QVERIFY2(templateFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 QString("Failed to open template for theme %1: %2")
                     .arg(static_cast<int>(theme))
                     .arg(templatePath).toUtf8().constData());

        QString templateQss = QString::fromUtf8(templateFile.readAll());
        QVERIFY2(!templateQss.isEmpty(),
                 QString("Template should not be empty for theme %1")
                     .arg(static_cast<int>(theme)).toUtf8().constData());

        // Verify key selectors exist in the template QSS
        for (const auto& selector : keySelectors()) {
            QVERIFY2(templateQss.contains(selector),
                     QString("Theme %1 missing selector: %2")
                         .arg(static_cast<int>(theme))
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
        // The 4.5:1 gate is the contract for the modern families (Modern,
        // Engineering, High Contrast, Classic, Tonal). The legacy Office and
        // Windows 7 palettes predate it and are intentionally left untouched.
        const SARibbonThemeFamily family = SARibbon::Core::SARibbonThemeData::themeFamily(theme);
        const bool modernFamilies = (family != SARibbonThemeFamily::Windows7)
                                    && (family != SARibbonThemeFamily::Office2013)
                                    && (family != SARibbonThemeFamily::Office2016);
        if (modernFamilies && barBg.isValid() && barFg.isValid()) {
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
        if (modernFamilies && categoryBg.isValid() && toolFg.isValid()) {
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

void ThemeCoverageTest::testEveryThemeHasHoverBorder()
{
    // The QSS templates paint the hover frame from the hover-border token, so
    // every built-in palette must resolve it. "transparent" is an explicit
    // opt-out (the outline-free Tonal Light hover); anything else has to be a
    // real color that stands apart from the surface it is drawn on, otherwise
    // the hover frame would be invisible again.
    for (SARibbonTheme theme : allThemes()) {
        SA::SARibbonThemePalette palette;
        const QString palettePath = SARibbon::Core::SARibbonThemeData::themePalettePath(theme);
        QVERIFY2(palette.loadFromFile(palettePath),
                 QString("Failed to load " + palettePath).toUtf8().constData());

        const QString raw = palette.rawValue(QStringLiteral("hover-border"));
        QVERIFY2(!raw.isEmpty(),
                 QString("Theme %1 palette %2 has no hover-border token")
                     .arg(static_cast< int >(theme))
                     .arg(palettePath)
                     .toUtf8()
                     .constData());
        if (raw == QLatin1String("transparent")) {
            continue;
        }
        const QColor hoverBorder = palette.color(QStringLiteral("hover-border"));
        QVERIFY2(hoverBorder.isValid(),
                 QString("Theme %1 hover-border %2 is not a color")
                     .arg(static_cast< int >(theme))
                     .arg(raw)
                     .toUtf8()
                     .constData());
        if (hoverBorder.alpha() == 0) {
            // Explicit opt-out of the frame (the value may be spelled
            // "transparent" or "#00RRGGBB"); nothing to be visible.
            continue;
        }
        QVERIFY2(colorDistance(hoverBorder, palette.color(QStringLiteral("content-bg"))) >= 8,
                 QString("Theme %1 hover-border %2 is indistinguishable from content-bg")
                     .arg(static_cast< int >(theme))
                     .arg(raw)
                     .toUtf8()
                     .constData());
    }
}

void ThemeCoverageTest::testDarkThemeHoverIsVisible()
{
    // Dark surfaces are where the old "darken the content-bg" hover rule
    // vanished (#252526 -> #282829). Every dark theme must now lift or tint its
    // hover fill enough to be seen, and the pressed fill must step further than
    // the hover fill so the two states stay distinguishable.
    for (SARibbonTheme theme : allThemes()) {
        if (!SARibbon::Core::SARibbonThemeData::isDarkTheme(theme)) {
            continue;
        }
        const QColor bg      = themeColor(theme, QStringLiteral("content-bg"));
        const QColor hover   = themeColor(theme, QStringLiteral("content-hover-bg"));
        const QColor pressed = themeColor(theme, QStringLiteral("content-pressed-bg"));
        QVERIFY2(bg.isValid() && hover.isValid() && pressed.isValid(),
                 QString("Theme %1 misses content-bg/content-hover-bg/content-pressed-bg")
                     .arg(static_cast< int >(theme))
                     .toUtf8()
                     .constData());

        const int hoverStep   = colorDistance(bg, hover);
        const int pressedStep = colorDistance(bg, pressed);
        QVERIFY2(hoverStep >= 12,
                 QString("Theme %1 hover fill is too close to content-bg (channel step %2)")
                     .arg(static_cast< int >(theme))
                     .arg(hoverStep)
                     .toUtf8()
                     .constData());
        QVERIFY2(pressedStep > hoverStep,
                 QString("Theme %1 pressed fill (%2) must step further than hover (%3)")
                     .arg(static_cast< int >(theme))
                     .arg(pressedStep)
                     .arg(hoverStep)
                     .toUtf8()
                     .constData());
    }
}

void ThemeCoverageTest::testDarkAndHighContrastTabHoverIsVisible()
{
    // The Engineering/High Contrast families used an 8% white wash over the
    // header, which moved a single RGB step on near-black surfaces. Every dark
    // theme and every High Contrast variant must now show a hover fill that is
    // distinguishable from the tab bar and keeps the hover caption readable.
    auto compositeOver = [](const QColor& fg, const QColor& bg) -> QColor {
        const qreal a = fg.alphaF();
        auto mix      = [ a ](int top, int bottom) { return qRound(top * a + bottom * (1.0 - a)); };
        return QColor(mix(fg.red(), bg.red()), mix(fg.green(), bg.green()), mix(fg.blue(), bg.blue()));
    };
    for (SARibbonTheme theme : allThemes()) {
        const SARibbonThemeFamily family = SARibbon::Core::SARibbonThemeData::themeFamily(theme);
        if (!SARibbon::Core::SARibbonThemeData::isDarkTheme(theme) && family != SARibbonThemeFamily::HighContrast) {
            continue;
        }
        SA::SARibbonThemePalette palette;
        QVERIFY2(palette.loadFromFile(SARibbon::Core::SARibbonThemeData::themePalettePath(theme)),
                 "Failed to load tab-hover palette");
        QFile templateFile(SARibbon::Core::SARibbonThemeData::themeTemplatePath(theme));
        QVERIFY(templateFile.open(QIODevice::ReadOnly | QIODevice::Text));
        const QString qss = SA::replaceQssTokens(QString::fromUtf8(templateFile.readAll()), palette);

        const QColor header    = palette.color(QStringLiteral("accent"));
        const QColor hoverBg   = extractBackgroundColor(qss, QStringLiteral("SARibbonTabBar::tab:hover:!selected"));
        const QColor hoverFg   = extractForegroundColor(qss, QStringLiteral("SARibbonTabBar::tab:hover:!selected"));
        QVERIFY2(hoverBg.isValid() && hoverFg.isValid(),
                 QString("Theme %1 has no tab hover foreground/background").arg(int(theme)).toUtf8().constData());
        const QColor surface = hoverBg.alpha() < 255 ? compositeOver(hoverBg, header) : hoverBg;

        QVERIFY2(colorDistance(surface, header) >= 12,
                 QString("Theme %1 tab hover fill is indistinguishable from the tab bar (step %2)")
                     .arg(int(theme))
                     .arg(colorDistance(surface, header))
                     .toUtf8()
                     .constData());
        QVERIFY2(contrastRatio(hoverFg, surface) >= 4.5,
                 QString("Theme %1 tab hover caption contrast %2 is below 4.5:1")
                     .arg(int(theme))
                     .arg(contrastRatio(hoverFg, surface))
                     .toUtf8()
                     .constData());
    }
}

void ThemeCoverageTest::testOffice2016TabStateTokens()
{
    // Office 2016 Dark's selected tab used to be content-bg on a near-identical
    // header. The shared template now paints the selected tab from tab-bg and a
    // top rule from tab-selected-top-border, and hover from tab-hover-bg; every
    // variant must supply those tokens.
    const QList< SARibbonTheme > themes = SARibbon::Core::SARibbonThemeData::themesOfFamily(SARibbonThemeFamily::Office2016);
    QVERIFY(!themes.isEmpty());
    for (SARibbonTheme theme : themes) {
        SA::SARibbonThemePalette palette;
        QVERIFY(palette.loadFromFile(SARibbon::Core::SARibbonThemeData::themePalettePath(theme)));
        QVERIFY2(!palette.rawValue(QStringLiteral("tab-hover-bg")).isEmpty(),
                 QString("Theme %1 misses tab-hover-bg").arg(int(theme)).toUtf8().constData());
        QVERIFY2(!palette.rawValue(QStringLiteral("tab-selected-top-border")).isEmpty(),
                 QString("Theme %1 misses tab-selected-top-border").arg(int(theme)).toUtf8().constData());
    }

    // The Dark variant specifically has to stand out from its header.
    SA::SARibbonThemePalette dark;
    QVERIFY(dark.loadFromFile(SARibbon::Core::SARibbonThemeData::themePalettePath(
        SARibbonTheme::RibbonThemeOffice2016Dark)));
    const QColor header    = dark.color(QStringLiteral("accent"));
    const QColor selected  = dark.color(QStringLiteral("tab-bg"));
    const QColor text      = dark.color(QStringLiteral("tab-text"));
    const QColor topBorder = dark.color(QStringLiteral("tab-selected-top-border"));
    QVERIFY2(colorDistance(selected, header) >= 20,
             "Office 2016 Dark selected tab must stand apart from the header");
    QVERIFY2(contrastRatio(text, selected) >= 4.5,
             "Office 2016 Dark selected tab caption contrast is below 4.5:1");
    QVERIFY2(topBorder.isValid() && topBorder.alpha() > 0,
             "Office 2016 Dark selected tab needs a visible top rule");
}

void ThemeCoverageTest::testOffice2013TabBaseline()
{
    // Office 2013 is the one family whose Metro tab row carries a visible
    // baseline; every other theme must leave it disabled (the previous theme's
    // line must not leak across a theme switch).
    QVERIFY(SARibbon::Core::SARibbonThemeData::themeBaselineColor(
                SARibbonTheme::RibbonThemeOffice2013White)
                .isValid());
    for (SARibbonTheme theme : allThemes()) {
        if (theme == SARibbonTheme::RibbonThemeOffice2013White) {
            continue;
        }
        QVERIFY2(!SARibbon::Core::SARibbonThemeData::themeBaselineColor(theme).isValid(),
                 QString("Theme %1 must not paint a tab baseline").arg(int(theme)).toUtf8().constData());
    }
}

QTEST_MAIN(ThemeCoverageTest)

#include "ThemeCoverageTest.moc"
