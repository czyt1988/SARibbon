#include "SARibbonWindowControl.h"
#include <QApplication>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace SA
{
namespace WindowControl
{

void minimize(QWidget* w)
{
    if (w) {
        w->showMinimized();
    }
}

void toggleMaximize(QWidget* w)
{
    if (!w) {
        return;
    }
    if (w->isMaximized()) {
        w->showNormal();
    } else {
        w->showMaximized();
    }
}

void restore(QWidget* w)
{
    if (w) {
        w->showNormal();
    }
}

void close(QWidget* w)
{
    if (w) {
        w->close();
    }
}

void beginSystemMove(QWidget* w)
{
    if (!w) {
        return;
    }
    if (w->isMaximized() || w->isFullScreen()) {
        // The system refuses to move a maximized/fullscreen window: restore first.
        w->showNormal();
        QApplication::processEvents();
    }
#ifdef Q_OS_WIN
    if (WId hwnd = w->winId()) {
        // 0x0002 is the keyboard-trigger flag (WM_SYSCOMMAND SC_MOUSEMENU convention);
        // without it the system starts moving at the current mouse position.
        ::SendMessage(reinterpret_cast< HWND >(hwnd), WM_SYSCOMMAND, SC_MOVE | 0x0002, 0);
        return;
    }
#endif
    w->setFocus();
}

void beginSystemSize(QWidget* w)
{
    if (!w) {
        return;
    }
    if (w->isMaximized() || w->isFullScreen()) {
        w->showNormal();
        QApplication::processEvents();
    }
#ifdef Q_OS_WIN
    if (WId hwnd = w->winId()) {
        ::SendMessage(reinterpret_cast< HWND >(hwnd), WM_SYSCOMMAND, SC_SIZE | 0x0002, 0);
        return;
    }
#endif
    w->setFocus();
}

}  // namespace WindowControl
}  // namespace SA
