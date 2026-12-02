#ifndef SARIBBONWINDOWCONTROL_H
#define SARIBBONWINDOWCONTROL_H
#include "SARibbonGlobal.h"
#include <QWidget>

namespace SA
{

/**
 * \if ENGLISH
 * @brief Shared window-control operations for the title icon menu and the system buttons
 * @details Both entry points used to duplicate the same showNormal/showMaximized/
 * showMinimized/close calls. Keeping them in one place also fixes the S4 change:
 * the system button bar is now a child of SARibbonBar, so it must operate on
 * window() rather than parentWidget().
 * \endif
 *
 * \if CHINESE
 * @brief 标题图标菜单与系统按钮共用的窗口控制操作
 * @details 两处入口原本各自重复 showNormal/showMaximized/showMinimized/close。
 * 收口到一处同时修正 S4 带来的变化：系统按钮条现在是 SARibbonBar 的子控件，
 * 必须对 window() 而不是 parentWidget() 操作。
 * \endif
 */
namespace WindowControl
{
// Minimize the top-level window
void minimize(QWidget* w);
// Toggle maximize / restore
void toggleMaximize(QWidget* w);
// Restore to normal state
void restore(QWidget* w);
// Close the top-level window
void close(QWidget* w);
// Start the system keyboard move mode (Windows: WM_SYSCOMMAND SC_MOVE)
void beginSystemMove(QWidget* w);
// Start the system keyboard resize mode (Windows: WM_SYSCOMMAND SC_SIZE)
void beginSystemSize(QWidget* w);
}  // namespace WindowControl

}  // namespace SA

#endif  // SARIBBONWINDOWCONTROL_H
