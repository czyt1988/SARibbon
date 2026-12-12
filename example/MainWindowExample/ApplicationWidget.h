#ifndef APPLICATIONWIDGET_H
#define APPLICATIONWIDGET_H

#include <QString>
#include <QWidget>
#include "SARibbonApplicationWidget.h"
class QLayout;
class SARibbonMainWindow;
namespace Ui
{
class ApplicationWidget;
}

/**
 * \if ENGLISH
 * @brief Office Word style "backstage" view shown when the application button is clicked
 * @details A SARibbonApplicationWidget subclass: it covers the main window, slides in from
 *          the left and closes on Esc, on the close button or on a mask click. The skeleton
 *          (navigation list, page stack, footer) is declared in ApplicationWidget.ui; the
 *          data (navigation entries, template tiles, recent files, printers) is filled in
 *          code so the example shows how to mix a .ui form with runtime content.
 * @note Bind it with SARibbonMainWindow::setApplicationWidget() so the application button
 *       toggles it, and connect commandTriggered() to react to the backstage commands.
 * \endif
 *
 * \if CHINESE
 * @brief 模仿 Office Word 的“文件”后台视图，由应用按钮点击弹出
 * @details SARibbonApplicationWidget 的派生类：覆盖主窗口、从左侧滑入，
 *          支持 Esc 键、关闭按钮和点击遮罩关闭。框架（导航列表、页面栈、底栏）在
 *          ApplicationWidget.ui 中声明，数据（导航项、模板磁贴、最近文件、打印机）在代码中填充，
 *          用于演示 .ui 表单与运行期内容的混合用法。
 * @note 通过 SARibbonMainWindow::setApplicationWidget() 绑定后，应用按钮即可切换其显示；
 *       连接 commandTriggered() 响应后台视图里的命令。
 * \endif
 */
class ApplicationWidget : public SARibbonApplicationWidget
{
    Q_OBJECT

public:
    // Constructor
    explicit ApplicationWidget(SARibbonMainWindow* parent = nullptr);
    // Destructor
    ~ApplicationWidget();

Q_SIGNALS:
    /**
     * \if ENGLISH
     * @brief Emitted when the user activates a backstage command
     * @param command Human readable command description, e.g. "New: Blank document"
     * \endif
     *
     * \if CHINESE
     * @brief 用户激活后台视图中的命令时发射
     * @param command 命令的可读描述，例如“新建：空白文档”
     * \endif
     */
    void commandTriggered(const QString& command);

protected:
    // Paints the themed page background of the backstage
    void paintEvent(QPaintEvent* event) override;
    // Repaints the backstage and re-applies the themed icons when the palette or the style changes
    void changeEvent(QEvent* event) override;

private:
    // Fills the navigation list with the page entries
    void setupNavigation();
    // Fills the "Home" page with recent documents and template tiles
    void setupHomePage();
    // Fills the "New" page with template tiles
    void setupNewPage();
    // Fills the "Open" page with recent documents
    void setupOpenPage();
    // Fills the "Print" page with printers
    void setupPrintPage();
    // Fills the "About" page with the version string
    void setupAboutPage();
    // Builds the template tiles of one host layout
    void fillTemplateTiles(QLayout* host);
    // Switches the visible page for a navigation row
    void onNavigationChanged(int row);
    // Emits commandTriggered() and hides the backstage for command-only entries
    void runCommand(const QString& command);

private:
    Ui::ApplicationWidget* ui;
};

#endif  // APPLICATIONWIDGET_H
