// Consumer TU for the 3.0 package: namespaced include path + SARibbon::Widgets target.
#include <QApplication>
#include <SARibbonWidgets/SARibbonBar.h>
#include <SARibbonWidgets/SARibbonMainWindow.h>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    SARibbonBar bar;
    bar.setContentsMargins(0, 0, 0, 0);
    // 3.0 creates the application button on demand (2.x created it by default)
    bar.setApplicationButton(nullptr);
    return 0;
}
