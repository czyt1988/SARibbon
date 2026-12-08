#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "SARibbonMainWindow.h"

class QAction;

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public SARibbonMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private Q_SLOTS:
    // Handles triggered() from every action that lives in the .ui file
    void onActionTriggered();
    // Appends the selected gallery item to the document page
    void onGalleryTriggered(QAction* action);

private:
    // Builds the gallery, which is generated in code rather than designed
    void setupGallery();
    // Connects the form actions and the two form widgets to their behaviour
    void setupConnections();
    // Writes one line to the document page and to the status bar
    void logAction(const QString& text);

    Ui::MainWindow* ui;
};
#endif  // MAINWINDOW_H
