#ifndef MAINWIDGET_H
#define MAINWIDGET_H

#include <QList>
#include <QWidget>

class QComboBox;
class RibbonWidget;

namespace Ui {
class MainWidget;
}

class MainWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MainWidget(QWidget *parent = nullptr);
    ~MainWidget();

private Q_SLOTS:
    void onRibbonThemeChanged(int index);

private:
    void setupThemeSelector();

private:
    Ui::MainWidget *ui;
    QComboBox* m_themeCombo { nullptr };
    QList< RibbonWidget* > m_ribbons;
};

#endif // MAINWIDGET_H
