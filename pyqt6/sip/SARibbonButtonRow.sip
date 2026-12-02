%Import QtWidgets/QtWidgetsmod.sip

class SARibbonButtonRow : QWidget
{
    %TypeHeaderCode
    #include <SARibbonButtonRow.h>
    %End

public:
    explicit SARibbonButtonRow(QWidget* parent /TransferThis/ = Q_NULLPTR);
    ~SARibbonButtonRow();

    void addAction(QAction* action);
    void addActions(const QList<QAction*>& actions);
    void insertAction(QAction* before, QAction* action);
    void insertActions(QAction* before, const QList<QAction*>& actions);
    void removeAction(QAction* action);
    QList<QAction*> actions() const;
    QWidget* widgetForAction(QAction* action) const;

    QAction* addWidget(QWidget* widget /TransferThis/);
    QAction* addSeparator();
    void addMenuAction(QAction* menuAction, QToolButton::ToolButtonPopupMode mode = QToolButton::InstantPopup);
    QAction* addMenuAction(QMenu* menu, QToolButton::ToolButtonPopupMode mode = QToolButton::InstantPopup);

    QSize iconSize() const;
    void setIconSize(const QSize& size);

signals:
    void actionTriggered(QAction* action);
};

class SARibbonQuickAccessBar : SARibbonButtonRow
{
    %TypeHeaderCode
    #include <SARibbonQuickAccessBar.h>
    %End

public:
    explicit SARibbonQuickAccessBar(QWidget* parent /TransferThis/ = Q_NULLPTR);
    ~SARibbonQuickAccessBar();
};

class SARibbonAccessoryBar : SARibbonButtonRow
{
    %TypeHeaderCode
    #include <SARibbonAccessoryBar.h>
    %End

public:
    explicit SARibbonAccessoryBar(QWidget* parent /TransferThis/ = Q_NULLPTR);
    ~SARibbonAccessoryBar();
};
