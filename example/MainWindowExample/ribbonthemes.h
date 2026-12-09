#ifndef RIBBONTHEMES_H
#define RIBBONTHEMES_H

#include "SARibbonGlobal.h"
#include <QString>
#include <QVector>

/**
 * @brief One entry of the example's theme selector / theme gallery
 * @details 2.x exposes a flat SARibbonTheme enum without a family descriptor, so the
 *          presentation order and the family labels live here and are shared by the
 *          theme combo box in MainWindow and by ThemeGallery::captureAll().
 */
struct RibbonThemeEntry
{
    SARibbonTheme theme;
    QString name;
    QString family;
};

/// Built-in 2.x themes in presentation order, grouped by family
inline const QVector< RibbonThemeEntry >& ribbonThemeEntries()
{
    static const QVector< RibbonThemeEntry > s_entries = {
        { SARibbonTheme::RibbonThemeWindows7, QStringLiteral("Windows 7"), QStringLiteral("Classic") },
        { SARibbonTheme::RibbonThemeOffice2013, QStringLiteral("Office 2013"), QStringLiteral("Office 2013") },
        { SARibbonTheme::RibbonThemeOffice2016Blue, QStringLiteral("Office 2016 Blue"), QStringLiteral("Office 2016") },
        { SARibbonTheme::RibbonThemeOffice2016Green, QStringLiteral("Office 2016 Green"), QStringLiteral("Office 2016") },
        { SARibbonTheme::RibbonThemeOffice2016Dark, QStringLiteral("Office 2016 Dark"), QStringLiteral("Office 2016") },
        { SARibbonTheme::RibbonThemeOffice2021Blue, QStringLiteral("Office 2021 Blue"), QStringLiteral("Office 2021") },
        { SARibbonTheme::RibbonThemeOffice2021Green, QStringLiteral("Office 2021 Green"), QStringLiteral("Office 2021") },
        { SARibbonTheme::RibbonThemeOffice2021Dark, QStringLiteral("Office 2021 Dark"), QStringLiteral("Office 2021") },
        { SARibbonTheme::RibbonThemeDark, QStringLiteral("Dark"), QStringLiteral("Dark") },
        { SARibbonTheme::RibbonThemeDark2, QStringLiteral("Dark 2"), QStringLiteral("Dark") },
    };
    return s_entries;
}

#endif  // RIBBONTHEMES_H
