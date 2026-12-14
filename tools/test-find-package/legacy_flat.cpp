// Consumer TU using the 2.x *flat* include style with the legacy package name:
//   2.9.x exported INTERFACE_INCLUDE_DIRECTORIES = include/SARibbonBar, so old
//   projects write #include "SARibbonBar.h" (no SARibbonBar/ prefix).
// This TU must compile by linking only SARibbonBar::SARibbonBar (no manual
// include_directories), which is what the compatibility shell has to support.
#include "SARibbonBar.h"
#include "SARibbonMainWindow.h"
#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    SARibbonBar bar;
    bar.setContentsMargins(0, 0, 0, 0);
    return 0;
}
