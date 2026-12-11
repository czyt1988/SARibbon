#ifndef SARIBBONTHEMEMANAGER_H
#define SARIBBONTHEMEMANAGER_H
#include "SARibbonGlobal.h"
#include <QPalette>
#include <QString>

class QWidget;
class SARibbonBar;
enum class SARibbonTheme;

namespace SA
{

class SARibbonThemePalette;

// Apply a built-in ribbon theme with fixed QSS to the widget and configure ribbon bar properties
SA_RIBBON_EXPORT void applyRibbonTheme(QWidget* w, SARibbonBar* bar, SARibbonTheme theme);

// Apply a ribbon theme with custom color palette, falling back to fixed QSS if palette is empty or no template found
SA_RIBBON_EXPORT void applyRibbonTheme(QWidget* w, SARibbonBar* bar, SARibbonTheme theme,
                                       const SARibbonThemePalette& palette);

// Build the QPalette for non-ribbon widgets that matches a built-in theme (default palette for user themes)
SA_RIBBON_EXPORT QPalette themePalette(SARibbonTheme theme);

// QSS layer for non-ribbon widgets (docks, MDI workspace, tabs, menus, standard inputs); empty for user themes
SA_RIBBON_EXPORT QString themeApplicationStyleSheet(SARibbonTheme theme);

// Apply a built-in theme to the whole application: installs themePalette() and themeApplicationStyleSheet()
SA_RIBBON_EXPORT void applyThemeToApplication(SARibbonTheme theme);

// Enable or disable letting the ribbon theme also theme the whole application; enabled by default
SA_RIBBON_EXPORT void setEnableApplicationTheme(bool on);

// Query whether the ribbon theme is allowed to also theme the whole application
SA_RIBBON_EXPORT bool isEnableApplicationTheme();

}

#endif  // SARIBBONTHEMEMANAGER_H
