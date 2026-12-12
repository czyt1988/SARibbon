#include "mainwindow.h"
#include "ui_mainwindow.h"
#if !SARIBBON_USE_3RDPARTY_FRAMELESSHELPER
#include "SAFramelessHelper.h"
#endif
#include "AppIcons.h"
#include "AppTheme.h"
#include "HomePage.h"
#include "SARibbonApplicationButton.h"
#include "SARibbonBar.h"
#include "SARibbonButtonGroupWidget.h"
#include "SARibbonCategory.h"
#include <QCheckBox>
#include "SARibbonColorToolButton.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include "SARibbonCustomizeDialog.h"
#include "SARibbonCustomizeWidget.h"
#include "SARibbonGallery.h"

#include "SARibbonMenu.h"
#include "SARibbonPanel.h"
#include "SARibbonParamGrid.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonCustomizeData.h"
#include "SARibbonToolButton.h"
#include "SARibbonCtrlContainer.h"
#include "colorWidgets/SAColorGridWidget.h"
#include "colorWidgets/SAColorPaletteGridWidget.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonApplicationWidget.h"
#include "SARibbonThemePalette.h"
#include "SARibbonThemeManager.h"
#include "ApplicationWidget.h"
#include "SARibbonThemeData.h"
#include <QAbstractButton>
#include <QActionGroup>
#include <QAction>
#include <QApplication>
#include <QBrush>
#include <QButtonGroup>
#include <QCalendarWidget>
#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFontComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QImage>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QTabWidget>
#include <QTextEdit>
#include <QTextStream>
#include <QXmlStreamWriter>
#include <QMessageBox>
#include <QShortcut>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QPointer>

/**
 * \if ENGLISH
 * @brief Macro for starting performance timing measurement
 * @details This macro creates a QElapsedTimer and starts it for measuring code execution time.
 *          It's useful for profiling and debugging performance issues.
 * \endif
 *
 * \if CHINESE
 * @brief 用于开始性能计时的宏
 * @details 此宏创建一个QElapsedTimer并启动它，用于测量代码执行时间。
 *          对于性能分析和调试非常有用。
 * \endif
 */
#define PRINT_COST_START()                                                                                             \
    QElapsedTimer __TMP_COST;                                                                                          \
    __TMP_COST.start();                                                                                                \
    int __TMP_LASTTIMES = 0

/**
 * \if ENGLISH
 * @brief Macro for printing elapsed time cost
 * @param STR Description string for the timing point
 * @details This macro prints the elapsed time since the last timing point and the total elapsed time.
 *          It outputs to both the debug console and the UI text browser.
 * \endif
 *
 * \if CHINESE
 * @brief 用于打印已用时间的宏
 * @param STR 计时点的描述字符串
 * @details 此宏打印自上一个计时点以来的已用时间和总已用时间。
 *          它同时输出到调试控制台和UI文本浏览器。
 * \endif
 */
#define PRINT_COST(STR)                                                                                                   \
    do {                                                                                                                  \
        int ___TMP_INT = __TMP_COST.elapsed();                                                                            \
        qDebug() << STR << " cost " << ___TMP_INT - __TMP_LASTTIMES << " ms (" << ___TMP_INT << ")";                      \
        ui->textBrowser->append(QString("%1 cost %2 ms(%3)").arg(STR).arg(___TMP_INT - __TMP_LASTTIMES).arg(___TMP_INT)); \
        __TMP_LASTTIMES = ___TMP_INT;                                                                                     \
    } while (0)

/**
 * \if ENGLISH
 * @brief Constructor, initializes the main window and Ribbon interface
 * @param parent Parent window pointer
 * \endif
 *
 * \if CHINESE
 * @brief 构造函数，初始化主窗口和Ribbon界面
 * @param parent 父窗口指针
 * \endif
 */
MainWindow::MainWindow(QWidget* parent, bool showOnStartup) : SARibbonMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    mShowOnStartup = showOnStartup;
    initUI();
}

/**
 * \if ENGLISH
 * @brief Destructor
 * @details Cleans up the UI resources. The icon-tint caches are keyed by raw
 *          pointers and are cleaned up from QObject::destroyed lambdas that write
 *          into them; the child actions/buttons are deleted in the base-class
 *          destructor, i.e. after this class's members are already gone, so those
 *          connections must be cut here first.
 * \endif
 *
 * \if CHINESE
 * @brief 析构函数
 * @details 清理UI资源。图标染色缓存以裸指针为键，由 QObject::destroyed 的 lambda
 *          负责清理；子动作/按钮要到基类析构时才删除，那时本类成员已经销毁，
 *          因此必须先在这里断开这些连接，否则退出时会访问已释放的缓存。
 * \endif
 */
MainWindow::~MainWindow()
{
    // The tint lambdas run while the base class deletes the child actions/buttons,
    // so drop the child -> this connections while the caches are still alive.
    const QList< QObject* > childObjects = findChildren< QObject* >();
    for (QObject* child : childObjects) {
        child->disconnect(this);
    }
    delete ui;
}

/**
 * \if ENGLISH
 * @brief Initialize the user interface
 * @details This function sets up the main window's Ribbon interface, including:
 *          - Creating the Ribbon bar with categories and panels
 *          - Setting up the Application button
 *          - Creating context categories
 *          - Setting up the quick access bar and right button group
 *          - Connecting signals and slots for various UI controls
 * \endif
 *
 * \if CHINESE
 * @brief 初始化用户界面
 * @details 此函数设置主窗口的Ribbon界面，包括：
 *          - 创建带有分类和面板的Ribbon栏
 *          - 设置应用程序按钮
 *          - 创建上下文分类
 *          - 设置快速访问栏和右侧按钮组
 *          - 连接各种UI控件的信号和槽
 * \endif
 */
void MainWindow::initUI()
{
    PRINT_COST_START();
    setWindowTitle(tr("SARibbon Studio - Untitled document[*]"));
    setWindowModified(true);

    SARibbonBar* ribbonBar = this->ribbonBar();
    setContentsMargins(0, 0, 0, 0);
    ribbonBar->setContentsMargins(4, 0, 4, 0);

    // Central area: the log view from the .ui form plus the MDI workspace this example
    // demonstrates (the standalone MdiAreaWindowExample was merged into this example).
    createWorkspace();

    connect(ribbonBar, &SARibbonBar::actionTriggered, this, [ this ](QAction* triggeredAction) {
        ui->textBrowser->append(QString("action object name=%1 triggered").arg(triggeredAction->objectName()));
    });

    createRibbonApplicationButton();

    // Tab order follows the way a document application is used: authoring commands first, then the
    // ribbon's own capabilities (layout style, theme, behaviour), then the widget catalogue, the
    // contextual/state demos and finally the dynamic-structure demos.
    SARibbonCategory* categoryHome = ribbonBar->addCategoryPage(tr("&Home"));
    categoryHome->setObjectName(("categoryHome"));
    createCategoryHome(categoryHome);
    PRINT_COST("new home page");

    SARibbonCategory* categoryDesign = new SARibbonCategory();
    categoryDesign->setCategoryName(tr("Design"));
    categoryDesign->setObjectName(("categoryDesign"));
    ribbonBar->addCategoryPage(categoryDesign);
    createCategoryDesign(categoryDesign);
    PRINT_COST("add design page");

    SARibbonCategory* categoryInsert = new SARibbonCategory();
    categoryInsert->setCategoryName(tr("Insert"));
    categoryInsert->setObjectName(("categoryInsert"));
    createCategoryInsert(categoryInsert);
    ribbonBar->addCategoryPage(categoryInsert);
    PRINT_COST("add insert page");

    SARibbonCategory* categoryContextual = new SARibbonCategory();
    categoryContextual->setCategoryName(tr("Contextual"));
    categoryContextual->setObjectName(("categoryContextual"));
    ribbonBar->addCategoryPage(categoryContextual);
    createCategoryContextual(categoryContextual);
    PRINT_COST("add contextual page");

    SARibbonCategory* categoryTypography = new SARibbonCategory();
    categoryTypography->setCategoryName(("Typography"));
    categoryTypography->setObjectName(("categoryTypography"));
    ribbonBar->addCategoryPage(categoryTypography);
    createCategoryTypography(categoryTypography);
    PRINT_COST("add typography page");

    SARibbonCategory* categoryMdi = new SARibbonCategory();
    categoryMdi->setCategoryName(tr("MDI"));
    categoryMdi->setObjectName(("categoryMdi"));
    ribbonBar->addCategoryPage(categoryMdi);
    createCategoryMdi(categoryMdi);
    PRINT_COST("add category mdi page");

    SARibbonCategory* categoryCompress = new SARibbonCategory();
    categoryCompress->setCategoryName(tr("Compress"));
    categoryCompress->setObjectName(("categoryCompress"));
    ribbonBar->addCategoryPage(categoryCompress);
    createCategoryCompression(categoryCompress);
    PRINT_COST("add category compression page");

    SARibbonCategory* categoryMore = new SARibbonCategory();
    categoryMore->setCategoryName(tr("More"));
    categoryMore->setObjectName(("categoryMore"));
    ribbonBar->addCategoryPage(categoryMore);
    createCategoryMore(categoryMore);
    PRINT_COST("add more page");

    createContextCategory1();
    PRINT_COST("add context1 category page");

    createContextCategory2();
    PRINT_COST("add context2 category page");

    createQuickAccessBar();
    PRINT_COST("add quick access bar");

    createRightButtonGroup();
    PRINT_COST("add right bar");

    createWindowButtonGroupBar();

    createActionsManager();

    setMinimumWidth(500);
    setWindowIcon(AppIcons::applicationIcon());

#if QT_VERSION_MAJOR >= 6
    connect(ui->spinBoxRibbonTitleHeight, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxRibbonTitleHeightChanged);
    connect(ui->spinBoxRibbonTabHeight, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxRibbonTabHeightChanged);
    connect(ui->spinBoxRibbonCategoryHeight, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxRibbonCategoryHeightChanged);
    connect(ui->spinBoxPanelTtitleHeight, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxRibbonPanelTtitleHeightChanged);
    connect(ui->spinBoxPanelSpacing, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxRibbonPanelSpacingChanged);
    connect(ui->spinBoxPanelSmallIconSize, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxPanelSmallIconSizeChanged);
    connect(ui->spinBoxPanelLargeIconSize, &QSpinBox::valueChanged, this, &MainWindow::onSpinBoxPanelLargeIconSizeChanged);
    connect(
        ui->doubleSpinBoxToolbuttonMaximumAspectRatio,
        &QDoubleSpinBox::valueChanged,
        this,
        &MainWindow::onDoubleSpinBoxToolbuttonMaximumAspectRatioChanged
    );
    connect(
        ui->doubleSpinBoxLargeButtonMinimumWidthRatio,
        &QDoubleSpinBox::valueChanged,
        this,
        &MainWindow::onDoubleSpinBoxLargeButtonMinimumWidthRatioChanged
    );
#else
    connect(ui->spinBoxRibbonTitleHeight, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxRibbonTitleHeightChanged);
    connect(ui->spinBoxRibbonTabHeight, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxRibbonTabHeightChanged);
    connect(
        ui->spinBoxRibbonCategoryHeight, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxRibbonCategoryHeightChanged
    );
    connect(
        ui->spinBoxPanelTtitleHeight, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxRibbonPanelTtitleHeightChanged
    );
    connect(ui->spinBoxPanelSpacing, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxRibbonPanelSpacingChanged);
    connect(
        ui->spinBoxPanelSmallIconSize, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxPanelSmallIconSizeChanged
    );
    connect(
        ui->spinBoxPanelLargeIconSize, QOverload< int >::of(&QSpinBox::valueChanged), this, &MainWindow::onSpinBoxPanelLargeIconSizeChanged
    );
    connect(
        ui->doubleSpinBoxToolbuttonMaximumAspectRatio,
        QOverload< double >::of(&QDoubleSpinBox::valueChanged),
        this,
        &MainWindow::onDoubleSpinBoxToolbuttonMaximumAspectRatioChanged
    );
    connect(
        ui->doubleSpinBoxLargeButtonMinimumWidthRatio,
        QOverload< double >::of(&QDoubleSpinBox::valueChanged),
        this,
        &MainWindow::onDoubleSpinBoxLargeButtonMinimumWidthRatioChanged
    );
#endif
    connect(ribbonBar, &SARibbonBar::currentRibbonTabChanged, this, [ this ](int tabIndex) {
        ui->textBrowser->append(QString("SARibbonBar::currentRibbonTabChanged(%1)").arg(tabIndex));
    });

    ui->spinBoxRibbonTitleHeight->setValue(this->ribbonBar()->titleBarHeight());
    ui->spinBoxRibbonTabHeight->setValue(this->ribbonBar()->tabBarHeight());
    ui->spinBoxRibbonCategoryHeight->setValue(this->ribbonBar()->categoryHeight());
    ui->spinBoxPanelTtitleHeight->setValue(this->ribbonBar()->panelTitleHeight());
    ui->spinBoxPanelSpacing->setValue(this->ribbonBar()->panelSpacing());
    ui->spinBoxPanelSmallIconSize->setValue(this->ribbonBar()->panelSmallIconSize().width());
    ui->spinBoxPanelLargeIconSize->setValue(this->ribbonBar()->panelLargeIconSize().width());
    ui->doubleSpinBoxToolbuttonMaximumAspectRatio->setValue(this->ribbonBar()->buttonMaximumAspectRatio());
    ui->doubleSpinBoxLargeButtonMinimumWidthRatio->setValue(this->ribbonBar()->largeButtonMinimumWidthRatio());

    // Snapshot the metrics once: the inspector's reset button restores exactly these values,
    // which keeps the dock safe to play with (and documents the library defaults).
    mDefaultMetrics.titleHeight      = this->ribbonBar()->titleBarHeight();
    mDefaultMetrics.tabHeight        = this->ribbonBar()->tabBarHeight();
    mDefaultMetrics.categoryHeight   = this->ribbonBar()->categoryHeight();
    mDefaultMetrics.panelTitleHeight = this->ribbonBar()->panelTitleHeight();
    mDefaultMetrics.panelSpacing     = this->ribbonBar()->panelSpacing();
    mDefaultMetrics.smallIcon        = this->ribbonBar()->panelSmallIconSize().width();
    mDefaultMetrics.largeIcon        = this->ribbonBar()->panelLargeIconSize().width();
    mDefaultMetrics.aspectRatio      = this->ribbonBar()->buttonMaximumAspectRatio();
    mDefaultMetrics.minWidthRatio    = this->ribbonBar()->largeButtonMinimumWidthRatio();

    // The inspector edits live metrics; a reset button keeps the dock usable as a playground
    // without leaving the ribbon in a broken state.
    connect(ui->buttonResetMetrics, &QPushButton::clicked, this, [ this ]() {
        SARibbonBar* bar = this->ribbonBar();
        bar->setTitleBarHeight(mDefaultMetrics.titleHeight);
        bar->setTabBarHeight(mDefaultMetrics.tabHeight);
        bar->setCategoryHeight(mDefaultMetrics.categoryHeight);
        bar->setPanelTitleHeight(mDefaultMetrics.panelTitleHeight);
        bar->setPanelSpacing(mDefaultMetrics.panelSpacing);
        bar->setPanelSmallIconSize(QSize(mDefaultMetrics.smallIcon, mDefaultMetrics.smallIcon));
        bar->setPanelLargeIconSize(QSize(mDefaultMetrics.largeIcon, mDefaultMetrics.largeIcon));
        bar->setButtonMaximumAspectRatio(mDefaultMetrics.aspectRatio);
        bar->setLargeButtonMinimumWidthRatio(mDefaultMetrics.minWidthRatio);
        ui->spinBoxRibbonTitleHeight->setValue(bar->titleBarHeight());
        ui->spinBoxRibbonTabHeight->setValue(bar->tabBarHeight());
        ui->spinBoxRibbonCategoryHeight->setValue(bar->categoryHeight());
        ui->spinBoxPanelTtitleHeight->setValue(bar->panelTitleHeight());
        ui->spinBoxPanelSpacing->setValue(bar->panelSpacing());
        ui->spinBoxPanelSmallIconSize->setValue(bar->panelSmallIconSize().width());
        ui->spinBoxPanelLargeIconSize->setValue(bar->panelLargeIconSize().width());
        ui->doubleSpinBoxToolbuttonMaximumAspectRatio->setValue(bar->buttonMaximumAspectRatio());
        ui->doubleSpinBoxLargeButtonMinimumWidthRatio->setValue(bar->largeButtonMinimumWidthRatio());
    });

    mChangeTitleBkColorTimer.setInterval(5000);
    connect(&mChangeTitleBkColorTimer, &QTimer::timeout, this, &MainWindow::onChangedTitleTimeout);
    if (qEnvironmentVariableIsSet("SARIBBON_BASE_THEME")) { const int tv = qEnvironmentVariableIntValue("SARIBBON_BASE_THEME"); QTimer::singleShot(300, this, [this,tv]() { setRibbonTheme(static_cast<SARibbonTheme>(tv)); }); }

    createStatusBarItems();
    // One handler owns everything that has to follow a theme change: the icon set, the design
    // tokens, the chrome stylesheet and the status bar. It runs once here so the first paint is
    // already themed, then again on every ribbonThemeChanged.
    connect(this, &SARibbonMainWindow::ribbonThemeChanged, this, &MainWindow::applyThemeChrome);
    applyThemeChrome(ribbonTheme());

    if (mShowOnStartup) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        QTimer::singleShot(0, this, &QWidget::showMaximized);
#else
        showMaximized();
#endif
    }
}

/**
 * \if ENGLISH
 * @brief Applies the theme-driven chrome: the themed icon set, the design tokens and the status bar
 * @details A ribbon theme only repaints ribbon widgets. The demo chrome around them (actions and
 *          menus, the start page, the layout inspector, the workspace tabs, the status bar) must
 *          follow the same theme, so every theme change pushes the new state into three helpers:
 *          - AppIcons::setMode() switches the icon set from the light to the dark variant. The icons
 *            are one design source resolved into two colour variants, so nothing is tinted at
 *            runtime and no glyph turns into a white blob on a dark header.
 *          - AppTheme::sync() rebuilds the colour tokens and the chrome QSS from the theme palette
 *          - AppTheme::applyToApplication() installs the palette plus the stylesheet layer
 *          Because the QAction icons are replaced wholesale, a light/dark switch keeps every menu,
 *          toolbar and gallery item legible, which the previous per-widget tint could not guarantee.
 * @note The icon switch rewrites the icon of every QAction in the window; the actions are rebuilt
 *       from scratch only on demand (ribbon customization), so this is the single place that owns
 *       the mapping from "icon name" to "pixmap file".
 * @param theme Theme that has just been applied
 * \endif
 *
 * \if CHINESE
 * @brief 应用由主题驱动的外壳：跟随主题的图标集、设计令牌与状态栏
 * @details ribbon 主题只重绘 ribbon 控件。围绕它的示例外壳（动作与菜单、起始页、布局检查器、
 *          工作区页签、状态栏）必须跟随同一个主题，因此每次主题变化都把新状态推给三个辅助模块：
 *          - AppIcons::setMode() 在浅色/深色两套图标之间切换。图标只有一份设计源、解析成两个
 *            色彩变体，因此运行时不需要染色，也不会在深色标题栏上把图标染成一团白色。
 *          - AppTheme::sync() 依据主题调色板重建颜色令牌与外壳 QSS
 *          - AppTheme::applyToApplication() 安装调色板与样式表层
 *          由于 QAction 的图标是整体替换的，浅/深切换后菜单、工具栏与 gallery 项都保持可读，
 *          这是之前那种逐控件染色无法保证的。
 * @note 图标切换会重写窗口内所有 QAction 的图标；动作本身只在需要时（ribbon 自定义）重建，
 *       因此这里是「图标名 → 图标文件」映射的唯一归属地。
 * @param theme 刚应用的主题
 * \endif
 */
void MainWindow::applyThemeChrome(SARibbonTheme theme)
{
    AppIcons::setMode(SA::SARibbonThemeData::isDarkTheme(theme) ? AppIcons::Mode::Dark : AppIcons::Mode::Light);
    AppTheme::sync(theme);
    if (SA::isEnableApplicationTheme()) {
        AppTheme::applyToApplication();
        if (mMdiArea) {
            mMdiArea->setBackground(QBrush(QApplication::palette().color(QPalette::Window)));
        }
    }

    // The actions were created with the icon of the previous mode; re-resolve them so menus,
    // toolbars, galleries and the customization list all show the new set.
    // A theme can have a dark header with light content (Office 2016 Blue, Modern Blue, Classic
    // Blue, Tonal Light). The ribbon then needs the dark glyphs while the caption rows sit on the
    // coloured header and need the light ones, which is the opposite icon set.
    const bool darkHeaderOnly =
        !SA::SARibbonThemeData::isDarkTheme(theme) && SA::SARibbonThemeData::isDarkHeaderTheme(theme);
    if (qEnvironmentVariableIsEmpty("SARIBBON_SKIP_ICON_REFRESH")) {
        const QList< QAction* > actions = findChildren< QAction* >();
        for (QAction* action : actions) {
            const QString name = action->property("_sa_icon_name").toString();
            if (!name.isEmpty()) {
                action->setIcon(MainWindow::resolveIcon(name));
            }
        }
    }
    // Keep the theme widgets in sync with whoever changed the theme: the combo box is the full
    // list, the two large buttons are the light/dark shortcut, and the quick access bar has a
    // toggle. Any of them can be the source of the change.
    if (mComboboxRibbonTheme) {
        const QSignalBlocker blocker(mComboboxRibbonTheme);
        const int index = mComboboxRibbonTheme->findData(static_cast< int >(theme));
        if (index >= 0) {
            mComboboxRibbonTheme->setCurrentIndex(index);
        }
    }
    const bool darkTheme = SA::SARibbonThemeData::isDarkTheme(theme);
    if (mActionThemeLight) {
        mActionThemeLight->setChecked(!darkTheme);
    }
    if (mActionThemeDark) {
        mActionThemeDark->setChecked(darkTheme);
    }

    // Caption rows: quick access bar, right button group and the window button bar are painted on
    // the theme header colour, so on a dark-header theme they get the dark icon set explicitly.
    if (darkHeaderOnly) {
        const QList< QToolButton* > buttons = findChildren< QToolButton* >();
        for (QToolButton* button : buttons) {
            const QWidget* row = button ? button->parentWidget() : nullptr;
            if (!row) {
                continue;
            }
            const QString rowName = row->objectName();
            const bool isCaptionRow = rowName == QLatin1String("objSARibbonQuickAccessBar")
                                      || rowName == QLatin1String("objSARibbonRightButtonGroup")
                                      || rowName == QLatin1String("SASystemButtonGroup");
            if (!isCaptionRow) {
                continue;
            }
            QAction* action = button->defaultAction();
            if (!action) {
                continue;
            }
            const QString iconName = action->property("_sa_icon_name").toString();
            if (!iconName.isEmpty()) {
                action->setIcon(AppIcons::icon(iconName, AppIcons::Mode::Dark));
            }
        }
    }

    updateStatusBarItems();
    if (mHomePage) {
        mHomePage->refreshTheme();
    }
}

/**
 * \if ENGLISH
 * @brief Build the status bar: a hint on the left, live theme and style readouts on the right
 * @details A ribbon application still has a status bar, and the demo uses it to surface state that
 *          would otherwise only be visible in the ribbon: the active theme family/name, the ribbon
 *          layout style, and a short hint for the current tab. The labels are the only place that
 *          needs refreshing when the theme or the style changes, so updateStatusBarItems() is called
 *          from applyThemeChrome() and from the style actions.
 * @note The status bar is created by the .ui form; this only adds the permanent widgets, so the
 *       generated ui_mainwindow.h keeps owning the object.
 * \endif
 *
 * \if CHINESE
 * @brief 构建状态栏：左侧提示，右侧实时显示主题与布局样式
 * @details ribbon 应用同样有状态栏，示例用它呈现那些本只能在 ribbon 里看到的状态：当前主题系列/名称、
 *          ribbon 布局样式，以及当前标签页的简短提示。主题或样式变化时只需要刷新这几个标签，
 *          因此 updateStatusBarItems() 由 applyThemeChrome() 与样式动作调用。
 * @note 状态栏本身由 .ui 表单创建，这里只追加永久控件，因此 ui_mainwindow.h 仍然拥有该对象。
 * \endif
 */
void MainWindow::createStatusBarItems()
{
    QStatusBar* bar = statusBar();
    if (!bar) {
        return;
    }
    bar->setSizeGripEnabled(true);
    mStatusHintLabel = new QLabel(bar);
    mStatusHintLabel->setObjectName(QStringLiteral("statusHint"));
    mStatusHintLabel->setText(tr("Ready - every control in this window is a live SARibbon feature"));
    bar->addWidget(mStatusHintLabel, 1);

    mStatusStyleLabel = new QLabel(bar);
    mStatusStyleLabel->setObjectName(QStringLiteral("statusStyle"));
    bar->addPermanentWidget(mStatusStyleLabel);

    mStatusThemeLabel = new QLabel(bar);
    mStatusThemeLabel->setObjectName(QStringLiteral("statusTheme"));
    bar->addPermanentWidget(mStatusThemeLabel);
    updateStatusBarItems();
}

/**
 * \if ENGLISH
 * @brief Refresh the status bar readouts from the active theme and ribbon style
 * \endif
 *
 * \if CHINESE
 * @brief 依据当前主题与 ribbon 样式刷新状态栏读数
 * \endif
 */
void MainWindow::updateStatusBarItems()
{
    SARibbonBar* bar = ribbonBar();
    if (!bar) {
        return;
    }
    if (mStatusThemeLabel) {
        const SARibbonTheme theme = ribbonTheme();
        mStatusThemeLabel->setText(tr("Theme: %1").arg(SA::SARibbonThemeData::themeDisplayName(theme)));
        mStatusThemeLabel->setToolTip(tr("%1 family").arg(SA::SARibbonThemeData::familyDisplayName(SA::SARibbonThemeData::themeFamily(theme))));
    }
    if (mStatusStyleLabel) {
        QString style;
        switch (bar->currentRibbonStyle()) {
        case SARibbonBar::RibbonStyleLooseThreeRow: style = tr("Loose - 3 rows"); break;
        case SARibbonBar::RibbonStyleCompactThreeRow: style = tr("Compact - 3 rows"); break;
        case SARibbonBar::RibbonStyleLooseTwoRow: style = tr("Loose - 2 rows"); break;
        case SARibbonBar::RibbonStyleCompactTwoRow: style = tr("Compact - 2 rows"); break;
        case SARibbonBar::RibbonStyleLooseSingleRow: style = tr("Loose - 1 row"); break;
        case SARibbonBar::RibbonStyleCompactSingleRow: style = tr("Compact - 1 row"); break;
        default: style = tr("Custom"); break;
        }
        mStatusStyleLabel->setText(tr("Style: %1").arg(style));
    }
}

/**
 * \if ENGLISH
 * @brief Create the Application Button for the Ribbon interface
 * @details The Application Button is located in the upper left corner of the Ribbon interface.
 *          It typically displays file-related operations such as New, Open, Save, etc.
 *          By default, SARibbonBar creates a SARibbonApplicationButton. Users can create
 *          their own application button and set it via SARibbonBar::setApplicationButton().
 *          Passing a nullptr will remove the application button.
 * \endif
 *
 * \if CHINESE
 * @brief 创建Ribbon界面的应用程序按钮
 * @details 应用程序按钮位于Ribbon界面的左上角，通常用于显示文件相关操作，如新建、打开、保存等。
 *          默认情况下，SARibbonBar会创建一个SARibbonApplicationButton。用户可以创建
 *          自己的应用程序按钮，并通过SARibbonBar::setApplicationButton()设置。
 *          传入nullptr将移除应用程序按钮。
 * \endif
 */
void MainWindow::createRibbonApplicationButton()
{
    SARibbonBar* currentRibbonBar = ribbonBar();
    if (!currentRibbonBar) {
        return;
    }
    QAbstractButton* applicationButton = currentRibbonBar->applicationButton();
    if (!applicationButton) {
        applicationButton = new SARibbonApplicationButton(this);
        currentRibbonBar->setApplicationButton(applicationButton);
    }
    applicationButton->setText(("&File"));
#ifdef USE_APPLICATION_NORMAL_MENU
    if (!mMenuApplicationBtn) {
        mMenuApplicationBtn = new SARibbonMenu(this);
        mMenuApplicationBtn->addAction(createAction("test1", "test-item"));
        mMenuApplicationBtn->addAction(createAction("test2", "menu-popup"));
        mMenuApplicationBtn->addAction(createAction("test3", "delayed-popup"));
        mMenuApplicationBtn->addAction(createAction("test4", "instant-popup"));

        // Add separator before RTL/Layout menu items
        mMenuApplicationBtn->addSeparator();

        // Add RTL toggle action
        mActionToggleRTL = createAction(tr("Switch to RTL"), "layout", "actionToggleRTL");
        connect(mActionToggleRTL, &QAction::triggered, this, &MainWindow::onToggleLayoutDirection);
        mMenuApplicationBtn->addAction(mActionToggleRTL);

        // Add Layout Direction submenu
        QMenu* menuLayoutDirection = mMenuApplicationBtn->addMenu(tr("Layout Direction"));
        menuLayoutDirection->setObjectName("menuLayoutDirection");

        // Add Alignment submenu
        QMenu* menuAlignment = mMenuApplicationBtn->addMenu(tr("Ribbon Alignment"));
        menuAlignment->setObjectName("menuAlignment");

        mActionAlignLeft = createAction(tr("Align Left"), "align-left", "actionAlignLeft");
        connect(mActionAlignLeft, &QAction::triggered, this, &MainWindow::onSetAlignmentLeft);
        menuAlignment->addAction(mActionAlignLeft);

        mActionAlignCenter = createAction(tr("Align Center"), "align-center", "actionAlignCenter");
        connect(mActionAlignCenter, &QAction::triggered, this, &MainWindow::onSetAlignmentCenter);
        menuAlignment->addAction(mActionAlignCenter);

        mActionAlignRight = createAction(tr("Align Right"), "align-right", "actionAlignRight");
        connect(mActionAlignRight, &QAction::triggered, this, &MainWindow::onSetAlignmentRight);
        menuAlignment->addAction(mActionAlignRight);

        // Add Style submenu
        QMenu* menuStyle = mMenuApplicationBtn->addMenu(tr("Ribbon Style"));
        menuStyle->setObjectName("menuStyle");

        mActionStyleLooseThreeRow =
            createAction(tr("Loose Three Row"), "layout", "actionStyleLooseThreeRow");
        connect(mActionStyleLooseThreeRow, &QAction::triggered, this, &MainWindow::onSetStyleLooseThreeRow);
        menuStyle->addAction(mActionStyleLooseThreeRow);

        mActionStyleLooseTwoRow = createAction(tr("Loose Two Row"), "layout", "actionStyleLooseTwoRow");
        connect(mActionStyleLooseTwoRow, &QAction::triggered, this, &MainWindow::onSetStyleLooseTwoRow);
        menuStyle->addAction(mActionStyleLooseTwoRow);

        mActionStyleCompactThreeRow =
            createAction(tr("Compact Three Row"), "layout", "actionStyleCompactThreeRow");
        connect(mActionStyleCompactThreeRow, &QAction::triggered, this, &MainWindow::onSetStyleCompactThreeRow);
        menuStyle->addAction(mActionStyleCompactThreeRow);

        mActionStyleCompactTwoRow =
            createAction(tr("Compact Two Row"), "layout", "actionStyleCompactTwoRow");
        connect(mActionStyleCompactTwoRow, &QAction::triggered, this, &MainWindow::onSetStyleCompactTwoRow);
        menuStyle->addAction(mActionStyleCompactTwoRow);

        mActionStyleLooseSingleRow =
            createAction(tr("Loose Single Row"), "layout", "actionStyleLooseSingleRow");
        connect(mActionStyleLooseSingleRow, &QAction::triggered, this, &MainWindow::onSetStyleLooseSingleRow);
        menuStyle->addAction(mActionStyleLooseSingleRow);

        mActionStyleCompactSingleRow =
            createAction(tr("Compact Single Row"), "layout", "actionStyleCompactSingleRow");
        connect(mActionStyleCompactSingleRow, &QAction::triggered, this, &MainWindow::onSetStyleCompactSingleRow);
        menuStyle->addAction(mActionStyleCompactSingleRow);
    }
    SARibbonApplicationButton* ribbonAppBtn = qobject_cast< SARibbonApplicationButton* >(applicationButton);
    if (!ribbonAppBtn) {
        return;
    }
    ribbonAppBtn->setMenu(mMenuApplicationBtn);
#else
    // Office Word style backstage: the ApplicationWidget is a SARibbonApplicationWidget
    // subclass whose skeleton lives in ApplicationWidget.ui. Binding it through
    // SARibbonMainWindow::setApplicationWidget() is all that is needed: the main window
    // toggles it on application button clicks and reparents it if required.
    if (!mAppWidget) {
        mAppWidget = new ApplicationWidget(this);
        setApplicationWidget(mAppWidget);
        connect(mAppWidget, &ApplicationWidget::commandTriggered, this, [ this ](const QString& command) {
            ui->textBrowser->append(tr("[backstage] %1").arg(command));
        });
    }
#endif
}

/**
 * \if ENGLISH
 * @brief Show or hide the Context Category
 * @param visible Whether to show the context category
 * @details Context Category is a special tab that is usually displayed for specific context environments,
 *          such as showing related operations when an object is selected.
 * \endif
 *
 * \if CHINESE
 * @brief 显示或隐藏上下文分类
 * @param visible 是否显示上下文分类
 * @details 上下文分类是一种特殊的标签页，通常用于特定上下文环境，比如当选择某个对象时才显示相关操作。
 * \endif
 */
void MainWindow::onShowContextCategory(bool visible)
{
    if (mContextCategory == nullptr) {
        createContextCategory1();
    }
    if (visible) {
        this->ribbonBar()->showContextCategory(mContextCategory);
    } else {
        this->ribbonBar()->hideContextCategory(mContextCategory);
    }
}

/**
 * \if ENGLISH
 * @brief Handle customize action trigger
 * @details This demonstrates how to use SARibbonCustomizeWidget to implement interface customization.
 *          The customize widget allows users to modify the ribbon layout.
 * \endif
 *
 * \if CHINESE
 * @brief 处理自定义动作触发
 * @details 这里演示了如何使用SARibbonCustomizeWidget来实现界面的自定义。
 *          自定义窗口允许用户修改Ribbon布局。
 * \endif
 */
void MainWindow::onActionCustomizeTriggered()
{
    if (nullptr == mWidgetForCustomize) {
        mWidgetForCustomize =
            new SARibbonCustomizeWidget(this, this, Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint | Qt::Dialog);
        mWidgetForCustomize->setWindowModality(Qt::ApplicationModal);
        mWidgetForCustomize->setAttribute(Qt::WA_ShowModal, true);
        mWidgetForCustomize->setupActionsManager(mActionsManager);
    }
    mWidgetForCustomize->show();
    mWidgetForCustomize->applys();
}

/**
 * \if ENGLISH
 * @brief Handle customize and save action trigger
 * @details This demonstrates how to use SARibbonCustomizeDialog to implement interface customization,
 *          and also demonstrates how to save the customized interface as an XML file.
 * \endif
 *
 * \if CHINESE
 * @brief 处理自定义并保存动作触发
 * @details 这里演示了如何使用SARibbonCustomizeDialog来实现界面的自定义，
 *          同时演示了如何把自定义的界面保存为XML文件。
 * \endif
 */
void MainWindow::onActionCustomizeAndSaveTriggered()
{
    SARibbonCustomizeDialog customizeDialog(this);
    customizeDialog.setupActionsManager(mActionsManager);
    if (!mHasApplyCustomizeXmlFile) {
        auto userResponse =
            QMessageBox::question(this, tr("question"), tr("Apply the last modification?\nIf not, local data will be reset"));
        if (userResponse == QMessageBox::Yes) {
            onActionLoadCustomizeXmlFileTriggered();
            return;
        } else {
            QFile::remove("customize.xml");
            customizeDialog.clear();
            mHasApplyCustomizeXmlFile = true;
        }
    }

    customizeDialog.fromXml("customize.xml");
    if (SARibbonCustomizeDialog::Accepted == customizeDialog.exec()) {
        if (customizeDialog.isCached())
            customizeDialog.applys();

        if (!customizeDialog.isApplied()) {
            ui->textBrowser->append("no change to save");
            return;
        }

        QByteArray xmlContent;
        QXmlStreamWriter xmlWriter(&xmlContent);
        xmlWriter.setAutoFormatting(true);
        xmlWriter.setAutoFormattingIndent(2);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        xmlWriter.setCodec("utf-8");
#endif
        xmlWriter.writeStartDocument();
        bool writeSuccess = customizeDialog.toXml(&xmlWriter);
        xmlWriter.writeEndDocument();
        if (writeSuccess) {
            QFile xmlFile("customize.xml");
            if (xmlFile.open(QIODevice::ReadWrite | QIODevice::Text | QIODevice::Truncate)) {
                QTextStream textStream(&xmlFile);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
                textStream.setCodec("utf-8");
#endif
                textStream << xmlContent;
                textStream.flush();
            }
            ui->textBrowser->append("write xml:");
            ui->textBrowser->append(xmlContent);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Handle customize and save with apply action trigger
 * @details This demonstrates how to embed SARibbonCustomizeWidget into a QDialog to implement interface customization.
 *          This approach allows better integration with your own software settings page.
 * \endif
 *
 * \if CHINESE
 * @brief 处理自定义并保存（带应用）动作触发
 * @details 这里演示了如何将SARibbonCustomizeWidget嵌入到QDialog中实现界面的自定义，
 *          这样可以让SARibbonCustomizeWidget更好地和自己的软件设置页面结合。
 * \endif
 */
void MainWindow::onActionCustomizeAndSaveWithApplyTriggered()
{
    if (!mHasApplyCustomizeXmlFile) {
        auto userResponse =
            QMessageBox::question(this, tr("question"), tr("Apply the last modification?\nIf not, local data will be reset"));
        if (userResponse == QMessageBox::Yes) {
            onActionLoadCustomizeXmlFileTriggered();
            return;
        } else {
            QFile::remove("customize.xml");
            mHasApplyCustomizeXmlFile = true;
        }
    }

    QDialog customizeDialog;
    QVBoxLayout* dialogLayout = new QVBoxLayout;
    customizeDialog.setLayout(dialogLayout);
    SARibbonCustomizeWidget* customizeWidget = new SARibbonCustomizeWidget(this, &customizeDialog);
    customizeWidget->setupActionsManager(mActionsManager);

    dialogLayout->addWidget(customizeWidget, 1);

    QDialogButtonBox* buttonBox =
        new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel | QDialogButtonBox::Apply);

    dialogLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &customizeDialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &customizeDialog, &QDialog::reject);
    connect(buttonBox, &QDialogButtonBox::clicked, &customizeDialog, [ = ](QAbstractButton* clickedButton) {
        auto buttonRole = buttonBox->buttonRole(clickedButton);
        if (buttonRole == QDialogButtonBox::ApplyRole) {
            if (customizeWidget->isCached()) {
                customizeWidget->applys();
                ui->textBrowser->append("change applied");
            } else {
                ui->textBrowser->append("no change to apply");
            }
        }
    });

    customizeWidget->fromXml("customize.xml");
    if (QDialog::Accepted == customizeDialog.exec()) {
        if (customizeWidget->isCached())
            customizeWidget->applys();

        if (!customizeWidget->isApplied()) {
            ui->textBrowser->append("no change to save");
            return;
        }

        QByteArray xmlContent;
        QXmlStreamWriter xmlWriter(&xmlContent);
        xmlWriter.setAutoFormatting(true);
        xmlWriter.setAutoFormattingIndent(2);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        xmlWriter.setCodec("utf-8");
#endif
        xmlWriter.writeStartDocument();
        bool writeSuccess = customizeWidget->toXml(&xmlWriter);
        xmlWriter.writeEndDocument();
        if (writeSuccess) {
            QFile xmlFile("customize.xml");
            if (xmlFile.open(QIODevice::ReadWrite | QIODevice::Text | QIODevice::Truncate)) {
                QTextStream textStream(&xmlFile);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
                textStream.setCodec("utf-8");
#endif
                textStream << xmlContent;
                textStream.flush();
            }
            ui->textBrowser->append("write xml:");
            ui->textBrowser->append(xmlContent);
        }
    } else {
        customizeWidget->clear();
        ui->textBrowser->append("all changes clear, the applied changes will take no effect afer restart");
    }
}

/**
 * \if ENGLISH
 * @brief Handle help action trigger
 * @details Display SARibbon library version information and author contact information.
 * \endif
 *
 * \if CHINESE
 * @brief 处理帮助动作触发
 * @details 显示SARibbon库的版本信息和作者联系方式。
 * \endif
 */
void MainWindow::onActionHelpTriggered()
{
    QMessageBox::information(
        this,
        tr("infomation"),
        tr("\n ==============="
           "\n SARibbonBar version:%1"
           "\n Author:czy"
           "\n Email:czy.t@163.com"
           "\n ===============")
            .arg(SARibbonBar::versionString())
    );
}

/**
 * \if ENGLISH
 * @brief Handle remove application button action trigger
 * @param removeButton Whether to remove the application button
 * @details Demonstrate how to dynamically add or remove the Application Button.
 * \endif
 *
 * \if CHINESE
 * @brief 处理移除应用程序按钮动作触发
 * @param removeButton 是否移除应用程序按钮
 * @details 演示如何动态添加或移除ApplicationButton。
 * \endif
 */
void MainWindow::onActionRemoveAppBtnTriggered(bool removeButton)
{
    if (removeButton) {
        ribbonBar()->setApplicationButton(nullptr);
    } else {
        SARibbonApplicationButton* newAppButton = new SARibbonApplicationButton();
        newAppButton->setText(tr("&File"));
        this->ribbonBar()->setApplicationButton(newAppButton);
        createRibbonApplicationButton();
    }
}

/**
 * \if ENGLISH
 * @brief Handle use QSS action trigger
 * @details Demonstrate how to customize Ribbon interface styles through QSS files.
 * \endif
 *
 * \if CHINESE
 * @brief 处理使用QSS动作触发
 * @details 演示如何通过QSS文件自定义Ribbon界面样式。
 * \endif
 */
void MainWindow::onActionUseQssTriggered()
{
    QFile qssFile("ribbon.qss");
    if (!qssFile.exists()) {
        QString selectedPath = QFileDialog::getOpenFileName(this, tr("select qss file"));
        if (selectedPath.isEmpty()) {
            return;
        }
        qssFile.setFileName(selectedPath);
    }
    if (!qssFile.open(QIODevice::ReadWrite)) {
        return;
    }
    QString qssContent(qssFile.readAll());
    ui->textBrowser->setText(qssContent);
    this->ribbonBar()->setStyleSheet(qssContent);
}

/**
 * \if ENGLISH
 * @brief Handle load customize XML file action trigger
 * @details Load previously saved custom configuration from XML file.
 * \endif
 *
 * \if CHINESE
 * @brief 处理加载自定义XML文件动作触发
 * @details 从XML文件加载之前保存的自定义配置。
 * \endif
 */
void MainWindow::onActionLoadCustomizeXmlFileTriggered()
{
    if (!mHasApplyCustomizeXmlFile) {
        if (!QFile::exists("customize.xml")) {
            mHasApplyCustomizeXmlFile = true;
            return;
        }
        QFile xmlFile("customize.xml");
        qDebug() << "size of customize.xml : " << xmlFile.size();
        if (xmlFile.size() <= 0) {
            mHasApplyCustomizeXmlFile = true;
            return;
        }
        mHasApplyCustomizeXmlFile = sa_apply_customize_from_xml_file("customize.xml", ribbonBar(), mActionsManager);
    }
}

/**
 * \if ENGLISH
 * @brief Handle window flag normal button action trigger
 * @param showButtons Whether to show window buttons
 * @details Control the display of window minimize, maximize, and close buttons.
 * \endif
 *
 * \if CHINESE
 * @brief 处理窗口标志普通按钮动作触发
 * @param showButtons 是否显示窗口按钮
 * @details 控制窗口的最小化、最大化和关闭按钮的显示。
 * \endif
 */
void MainWindow::onActionWindowFlagNormalButtonTriggered(bool showButtons)
{
    Qt::WindowFlags currentFlags = windowFlags();
    currentFlags.setFlag(Qt::WindowCloseButtonHint, showButtons);
    currentFlags.setFlag(Qt::WindowMinMaxButtonsHint, showButtons);
    setWindowFlags(currentFlags);
}

/**
 * \if ENGLISH
 * @brief Handle font combobox current font changed
 * @param newFont The newly selected font
 * @details When the user selects a new font in the font combobox, update the font of the Ribbon interface.
 * \endif
 *
 * \if CHINESE
 * @brief 处理字体组合框当前字体改变
 * @param newFont 新选择的字体
 * @details 当用户在字体组合框中选择新字体时，更新Ribbon界面的字体。
 * \endif
 */
void MainWindow::onFontComWidgetCurrentFontChanged(const QFont& newFont)
{
    qDebug() << "set font:" << newFont;
    ribbonBar()->setFont(newFont);
    update();
}

/**
 * \if ENGLISH
 * @brief Handle font larger action trigger
 * @details Increase the font size of the Ribbon interface.
 * \endif
 *
 * \if CHINESE
 * @brief 处理增大字体动作触发
 * @details 增大Ribbon界面字体大小。
 * \endif
 */
void MainWindow::onActionFontLargerTriggered()
{
    QFont currentFont = font();
    currentFont.setPointSize(currentFont.pointSize() + 1);
    qDebug() << "before set ribbonBar font:" << ribbonBar()->font();
    ribbonBar()->setFont(currentFont);
    update();
    qDebug() << "set font:" << currentFont;
}

/**
 * \if ENGLISH
 * @brief Handle font smaller action trigger
 * @details Decrease the font size of the Ribbon interface.
 * \endif
 *
 * \if CHINESE
 * @brief 处理减小字体动作触发
 * @details 减小Ribbon界面字体大小。
 * \endif
 */
void MainWindow::onActionFontSmallerTriggered()
{
    QFont currentFont = font();
    currentFont.setPointSize(currentFont.pointSize() - 1);
    qDebug() << "before set ribbonBar font:" << ribbonBar()->font();
    ribbonBar()->setFont(currentFont);
    update();
    qDebug() << "set font:" << currentFont;
}

/**
 * \if ENGLISH
 * @brief Handle word wrap action trigger
 * @param enableWordWrap Whether to enable word wrap
 * @details Control whether text on Ribbon buttons is displayed with line breaks.
 * \endif
 *
 * \if CHINESE
 * @brief 处理文字换行动作触发
 * @param enableWordWrap 是否启用文字换行
 * @details 控制Ribbon按钮上的文字是否换行显示。
 * \endif
 */
void MainWindow::onActionWordWrapTriggered(bool enableWordWrap)
{
    ribbonBar()->setEnableWordWrap(enableWordWrap);
    ui->textBrowser->append(tr("By using the SARibbonBar::setEnableWordWrap function, "
                               "you can set whether text breaks or not.\n"
                               "By default, the two line mode will not wrap, the three line mode will wrap.\n"
                               "You can force the two line mode to wrap, or the three line mode to not wrap"));
}

/**
 * \if ENGLISH
 * @brief Handle button group action trigger
 * @param triggeredAction The triggered action
 * @details Handle button click events in the button group, used to set title alignment.
 * \endif
 *
 * \if CHINESE
 * @brief 处理按钮组动作触发
 * @param triggeredAction 触发的动作
 * @details 处理按钮组中按钮的点击事件，用于设置标题对齐方式。
 * \endif
 */
void MainWindow::onButtonGroupActionTriggered(QAction* triggeredAction)
{
    QVariant alignmentVariant = triggeredAction->property("align");
    if (alignmentVariant.isValid()) {
        Qt::Alignment alignment = static_cast< Qt::Alignment >(alignmentVariant.toInt());
        if (!ribbonBar()) {
            return;
        }
        ribbonBar()->setWindowTitleAlignment(alignment);
    }
}

/**
 * \if ENGLISH
 * @brief Handle color button color clicked
 * @param selectedColor The selected color
 * @param clicked Whether the button was clicked
 * @details Handle color selection events for color buttons.
 * \endif
 *
 * \if CHINESE
 * @brief 处理颜色按钮颜色点击
 * @param selectedColor 选择的颜色
 * @param clicked 是否点击
 * @details 处理颜色按钮的颜色选择事件。
 * \endif
 */
void MainWindow::onColorButtonColorClicked(const QColor& selectedColor, bool clicked)
{
    Q_UNUSED(clicked);
    ui->textBrowser->append(QString("color click %1").arg(selectedColor.name()));
}

/**
 * \if ENGLISH
 * @brief Handle Ribbon theme combobox current index changed
 * @param themeIndex The index of the selected theme
 * @details Switch Ribbon interface theme.
 * \endif
 *
 * \if CHINESE
 * @brief 处理Ribbon主题组合框当前索引改变
 * @param themeIndex 选择的主题索引
 * @details 切换Ribbon界面主题。
 * \endif
 */
void MainWindow::onRibbonThemeComboBoxCurrentIndexChanged(int themeIndex)
{
    SARibbonTheme selectedTheme = static_cast< SARibbonTheme >(mComboboxRibbonTheme->itemData(themeIndex).toInt());
    setRibbonTheme(selectedTheme);
}

/**
 * \if ENGLISH
 * @brief Handle hide action trigger
 * @param hideActions Whether to hide the actions
 * @details Batch control the visibility of a group of actions.
 * \endif
 *
 * \if CHINESE
 * @brief 处理隐藏动作触发
 * @param hideActions 是否隐藏动作
 * @details 批量控制一组动作的可见性。
 * \endif
 */
void MainWindow::onActionHideActionTriggered(bool hideActions)
{
    mActionWordWrap->setVisible(hideActions);
    mActionDisable->setVisible(hideActions);
    mActionUnlock->setVisible(hideActions);
    mActionSetTextTest->setVisible(hideActions);
    mActionShowTest->setVisible(hideActions);
    mActionHideAction2->setVisible(hideActions);
    mActionHideAction4->setVisible(hideActions);
    mActionHideShowTextAct2->setVisible(hideActions);
    mActionHideShowTextAct3->setVisible(hideActions);
    mActionHideShowTextAct4->setVisible(hideActions);
    ribbonBar()->updateRibbonGeometry();
}

/**
 * \if ENGLISH
 * @brief Handle visible all action trigger
 * @param visibleAll Whether to make all actions visible
 * @details Control the visibility of all actions registered to the action manager.
 * \endif
 *
 * \if CHINESE
 * @brief 处理全部可见动作触发
 * @param visibleAll 是否全部可见
 * @details 控制所有注册到动作管理器的动作的可见性。
 * \endif
 */
void MainWindow::onActionVisibleAllTriggered(bool visibleAll)
{
    const QList< QAction* > allActions = mActionsManager->allActions();
    for (QAction* currentAction : allActions) {
        if (currentAction != mActionVisibleAll) {
            currentAction->setVisible(visibleAll);
        }
    }
    ribbonBar()->updateRibbonGeometry();
}

/**
 * \if ENGLISH
 * @brief Handle alignment center checkbox clicked
 * @param centerAligned Whether to center align
 * @details Control whether Ribbon toolbar content is center aligned.
 * \endif
 *
 * \if CHINESE
 * @brief 处理居中对齐复选框点击
 * @param centerAligned 是否居中对齐
 * @details 控制Ribbon工具栏内容是否居中对齐。
 * \endif
 */
void MainWindow::onCheckBoxAlignmentCenterClicked(bool centerAligned)
{
    if (centerAligned) {
        ribbonBar()->setRibbonAlignment(SARibbonAlignment::AlignCenter);
    } else {
        ribbonBar()->setRibbonAlignment(SARibbonAlignment::AlignLeft);
    }
}

/**
 * \if ENGLISH
 * @brief Handle Ribbon title height spinbox value changed
 * @param newHeight The new title bar height
 * @details Adjust Ribbon title bar height.
 * \endif
 *
 * \if CHINESE
 * @brief 处理Ribbon标题高度数值框值改变
 * @param newHeight 新的标题栏高度
 * @details 调整Ribbon标题栏高度。
 * \endif
 */
void MainWindow::onSpinBoxRibbonTitleHeightChanged(int newHeight)
{
    ribbonBar()->setTitleBarHeight(newHeight);
}

/**
 * \if ENGLISH
 * @brief Handle Ribbon tab height spinbox value changed
 * @param newHeight The new tab bar height
 * @details Adjust Ribbon tab bar height.
 * \endif
 *
 * \if CHINESE
 * @brief 处理Ribbon标签高度数值框值改变
 * @param newHeight 新的标签栏高度
 * @details 调整Ribbon标签栏高度。
 * \endif
 */
void MainWindow::onSpinBoxRibbonTabHeightChanged(int newHeight)
{
    ribbonBar()->setTabBarHeight(newHeight);
}

/**
 * \if ENGLISH
 * @brief Handle Ribbon category height spinbox value changed
 * @param newHeight The new category area height
 * @details Adjust Ribbon category area height.
 * \endif
 *
 * \if CHINESE
 * @brief 处理Ribbon分类高度数值框值改变
 * @param newHeight 新的分类区域高度
 * @details 调整Ribbon分类区域高度。
 * \endif
 */
void MainWindow::onSpinBoxRibbonCategoryHeightChanged(int newHeight)
{
    ribbonBar()->setCategoryHeight(newHeight);
}

/**
 * \if ENGLISH
 * @brief Handle Ribbon panel title height spinbox value changed
 * @param newHeight The new panel title height
 * @details Adjust Ribbon panel title height.
 * \endif
 *
 * \if CHINESE
 * @brief 处理Ribbon面板标题高度数值框值改变
 * @param newHeight 新的面板标题高度
 * @details 调整Ribbon面板标题高度。
 * \endif
 */
void MainWindow::onSpinBoxRibbonPanelTtitleHeightChanged(int newHeight)
{
    ribbonBar()->setPanelTitleHeight(newHeight);
}

/**
 * \if ENGLISH
 * @brief Handle Ribbon panel spacing spinbox value changed
 * @param newSpacing The new spacing between panels
 * @details Adjust the spacing between Ribbon panels.
 * \endif
 *
 * \if CHINESE
 * @brief 处理Ribbon面板间距数值框值改变
 * @param newSpacing 新的面板间距
 * @details 调整Ribbon面板之间的间距。
 * \endif
 */
void MainWindow::onSpinBoxRibbonPanelSpacingChanged(int newSpacing)
{
    ribbonBar()->setPanelSpacing(newSpacing);
}

/**
 * \if ENGLISH
 * @brief Handle panel small icon size spinbox value changed
 * @param newSize The new small icon size
 * @details Adjust the icon size of small tool buttons in Ribbon panels.
 * \endif
 *
 * \if CHINESE
 * @brief 处理面板小图标大小数值框值改变
 * @param newSize 新的小图标大小
 * @details 调整Ribbon面板中工具按钮的小图标大小。
 * \endif
 */
void MainWindow::onSpinBoxPanelSmallIconSizeChanged(int newSize)
{
    ribbonBar()->setPanelSmallIconSize(QSize(newSize, newSize));
    ribbonBar()->update();
}

/**
 * \if ENGLISH
 * @brief Handle panel large icon size spinbox value changed
 * @param newSize The new large icon size
 * @details Adjust the icon size of large tool buttons in Ribbon panels.
 * \endif
 *
 * \if CHINESE
 * @brief 处理面板大图标大小数值框值改变
 * @param newSize 新的大图标大小
 * @details 调整Ribbon面板中工具按钮的大图标大小。
 * \endif
 */
void MainWindow::onSpinBoxPanelLargeIconSizeChanged(int newSize)
{
    ribbonBar()->setPanelLargeIconSize(QSize(newSize, newSize));
    ribbonBar()->update();
}

/**
 * \if ENGLISH
 * @brief Handle tool button maximum aspect ratio spinbox value changed
 * @param newRatio The new maximum aspect ratio
 * @details Adjust the maximum aspect ratio of tool buttons.
 * \endif
 *
 * \if CHINESE
 * @brief 处理工具按钮最大宽高比数值框值改变
 * @param newRatio 新的最大宽高比
 * @details 调整工具按钮的最大宽高比。
 * \endif
 */
void MainWindow::onDoubleSpinBoxToolbuttonMaximumAspectRatioChanged(double newRatio)
{
    ribbonBar()->setButtonMaximumAspectRatio(newRatio);
}

/**
 * \if ENGLISH
 * @brief Handle large button minimum width ratio spinbox value changed
 * @param newRatio The new minimum width ratio (relative to button height)
 * @details Adjust the minimum width ratio of large buttons. Lowering this value makes
 *          short-text (e.g., two-character) large buttons more compact; 0 means the
 *          icon width is kept as the lower bound.
 * \endif
 *
 * \if CHINESE
 * @brief 处理大按钮最小宽度比例数值框值改变
 * @param newRatio 新的最小宽度比例（相对于按钮高度）
 * @details 调整大按钮的最小宽度比例。调小此值可以让短文字（如两字）大按钮更紧凑；
 *          0 表示仅以icon宽度作为下限。
 * \endif
 */
void MainWindow::onDoubleSpinBoxLargeButtonMinimumWidthRatioChanged(double newRatio)
{
    ribbonBar()->setLargeButtonMinimumWidthRatio(newRatio);
}

/**
 * \if ENGLISH
 * @brief Handle title background brush changed timeout
 * @details Periodically change the title bar background color to demonstrate dynamic effects.
 * \endif
 *
 * \if CHINESE
 * @brief 处理标题背景画刷改变超时
 * @details 周期性地改变标题栏背景颜色以演示动态效果。
 * \endif
 */
void MainWindow::onTitleBackgroundBrushChangedTimeout()
{
    static bool s_useNoBrush = true;
    s_useNoBrush             = (!s_useNoBrush);
    if (s_useNoBrush) {
        ribbonBar()->setWindowTitleTextColor(Qt::black);
        ribbonBar()->setWindowTitleBackgroundBrush(Qt::NoBrush);
    } else {
        ribbonBar()->setWindowTitleTextColor(Qt::white);
        ribbonBar()->setWindowTitleBackgroundBrush(Qt::red);
    }
    ribbonBar()->repaint();
}

/**
 * \if ENGLISH
 * @brief Handle changed title timeout
 * @details Timer slot function used to periodically change the title bar color.
 * \endif
 *
 * \if CHINESE
 * @brief 处理标题改变超时
 * @details 定时器槽函数，用于周期性地改变标题栏颜色。
 * \endif
 */
void MainWindow::onChangedTitleTimeout()
{
    static int s_toggleCounter = 0;
    auto currentRibbonBar      = ribbonBar();
    if (!currentRibbonBar) {
        return;
    }
    ++s_toggleCounter;
    if (s_toggleCounter % 2 == 0) {
        currentRibbonBar->setWindowTitleBackgroundBrush(QColor(222, 79, 79));
        currentRibbonBar->setWindowTitleTextColor(Qt::white);
        currentRibbonBar->update();
    } else {
        currentRibbonBar->setWindowTitleBackgroundBrush(Qt::NoBrush);
        currentRibbonBar->setWindowTitleTextColor(Qt::blue);
        currentRibbonBar->update();
    }
}

/**
 * \if ENGLISH
 * @brief Create other actions
 * @details Create some actions that are not directly displayed in the Ribbon interface,
 *          but can be used through customization features.
 * \endif
 *
 * \if CHINESE
 * @brief 创建其他动作
 * @details 创建一些不在Ribbon界面中直接显示的动作，但可以通过自定义功能使用。
 * \endif
 */
void MainWindow::createOtherActions()
{
    mOtherAction1     = new QAction(("text action1"), this);
    mOtherAction2     = new QAction(("text action2"), this);
    mOtherAction3     = new QAction(("text action3"), this);
    mOtherAction4     = new QAction(("text action4"), this);
    mOtherAction5     = new QAction(("text action5"), this);
    mOtherActionIcon1 = new QAction(resolveIcon(QStringLiteral("layout")), tr("Action with icon"), this);
}

/**
 * \if ENGLISH
 * @brief Handle close event
 * @param closeEvent The close event
 * @details Ask user for confirmation before closing the window.
 * \endif
 *
 * \if CHINESE
 * @brief 处理关闭事件
 * @param closeEvent 关闭事件
 * @details 在窗口关闭前询问用户确认。
 * \endif
 */
void MainWindow::closeEvent(QCloseEvent* closeEvent)
{
    auto userResponse = QMessageBox::question(this, tr("question"), tr("Confirm whether to exit"));
    if (userResponse == QMessageBox::Yes) {
        closeEvent->accept();
    } else {
        closeEvent->ignore();
    }
}

/**
 * \if ENGLISH
 * @brief Handle save action trigger
 * @details Save action demonstration - shows how to handle save operations in Ribbon.
 * \endif
 *
 * \if CHINESE
 * @brief 处理保存动作触发
 * @details 保存动作演示 - 展示如何在Ribbon中处理保存操作。
 * \endif
 */
void MainWindow::onSaveActionTriggered()
{
    ui->textBrowser->append("save action clicked");
    setWindowModified(false);
    ribbonBar()->repaint();
}

/**
 * \if ENGLISH
 * @brief Handle hide ribbon action trigger
 * @param hide Whether to hide the ribbon
 * @details Toggle between minimum and normal ribbon mode.
 * \endif
 *
 * \if CHINESE
 * @brief 处理隐藏Ribbon动作触发
 * @param hide 是否隐藏Ribbon
 * @details 在最小模式和正常模式之间切换。
 * \endif
 */
void MainWindow::onHideRibbonActionTriggered(bool hide)
{
    ribbonBar()->setMinimumMode(hide);
}

/**
 * \if ENGLISH
 * @brief Handle show/hide button action trigger
 * @param show Whether to show the button
 * @details Show or hide the built-in minimum mode button.
 * \endif
 *
 * \if CHINESE
 * @brief 处理显示/隐藏按钮动作触发
 * @param show 是否显示按钮
 * @details 显示或隐藏内置的最小化模式按钮。
 * \endif
 */
void MainWindow::onShowHideButtonActionTriggered(bool show)
{
    ribbonBar()->showMinimumModeButton(show);
}

/**
 * \if ENGLISH
 * @brief Handle show title icon action trigger
 * @param show Whether to show the title icon
 * @details Show or hide the title icon in the ribbon bar.
 * \endif
 *
 * \if CHINESE
 * @brief 处理显示标题图标动作触发
 * @param show 是否显示标题图标
 * @details 显示或隐藏Ribbon栏中的标题图标。
 * \endif
 */
void MainWindow::onShowTitleIconActionTriggered(bool show)
{
    ribbonBar()->setTitleIconVisible(show);
}

/**
 * \if ENGLISH
 * @brief Handle application button expand action trigger
 * @param expand Whether to expand the application button
 * @details Set whether the Application Button occupies the title bar and tab bar.
 * \endif
 *
 * \if CHINESE
 * @brief 处理应用程序按钮展开动作触发
 * @param expand 是否展开应用程序按钮
 * @details 设置应用程序按钮是否占用标题栏和标签栏。
 * \endif
 */
void MainWindow::onAppButtonExpandActionTriggered(bool expand)
{
    ribbonBar()->setApplicationButtonVerticalExpansion(expand);
}

/**
 * \if ENGLISH
 * @brief Handle show context action trigger
 * @param show Whether to show the context category
 * @details Show or hide the context category.
 * \endif
 *
 * \if CHINESE
 * @brief 处理显示上下文动作触发
 * @param show 是否显示上下文分类
 * @details 显示或隐藏上下文分类。
 * \endif
 */
void MainWindow::onShowContextActionTriggered(bool show)
{
    onShowContextCategory(show);
}

/**
 * \if ENGLISH
 * @brief Handle delete context action trigger
 * @details Delete the context category.
 * \endif
 *
 * \if CHINESE
 * @brief 处理删除上下文动作触发
 * @details 删除上下文分类。
 * \endif
 */
void MainWindow::onDeleteContextActionTriggered()
{
    if (mContextCategory) {
        ribbonBar()->destroyContextCategory(mContextCategory);
        mContextCategory = nullptr;
        if (mActionDeleteContext) {
            mActionDeleteContext->setDisabled(true);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Handle word wrap demo action trigger
 * @details Demonstrate text wrapping functionality.
 * \endif
 *
 * \if CHINESE
 * @brief 处理文字换行演示动作触发
 * @details 演示文字换行功能。
 * \endif
 */
void MainWindow::onWordWrapDemoActionTriggered()
{
    ui->textBrowser->append(tr("Text can be manually wrapped(use \\n), and will appear as 1 line in the case of "
                               "SARibbonBar::setEnableWordWrap (false)"));
}

/**
 * \if ENGLISH
 * @brief Handle word wrap with menu action trigger
 * @details Demonstrate text wrapping with menu functionality.
 * \endif
 *
 * \if CHINESE
 * @brief 处理带菜单的文字换行动作触发
 * @details 演示带菜单的文字换行功能。
 * \endif
 */
void MainWindow::onWordWrapWithMenuActionTriggered()
{
    ui->textBrowser->append(tr("Text can be manually wrapped(use \\n), and will appear as 1 line in the case of "
                               "SARibbonBar::setEnableWordWrap (false)"));
}

/**
 * \if ENGLISH
 * @brief Handle remove panel action trigger
 * @param category The category containing the panel
 * @param panel The panel to remove
 * @details Remove a panel from a category.
 * \endif
 *
 * \if CHINESE
 * @brief 处理移除面板动作触发
 * @param category 包含面板的分类
 * @param panel 要移除的面板
 * @details 从分类中移除面板。
 * \endif
 */
void MainWindow::onRemovePanelActionTriggered(SARibbonCategory* category, SARibbonPanel* panel)
{
    if (category && panel) {
        category->removePanel(panel);
    }
}

/**
 * \if ENGLISH
 * @brief Handle remove category action trigger
 * @param category The category to remove
 * @details Remove a category from the ribbon bar.
 * \endif
 *
 * \if CHINESE
 * @brief 处理移除分类动作触发
 * @param category 要移除的分类
 * @details 从Ribbon栏中移除分类。
 * \endif
 */
void MainWindow::onRemoveCategoryActionTriggered(SARibbonCategory* category)
{
    if (category) {
        ribbonBar()->removeCategory(category);
        category->hide();
        category->deleteLater();
    }
}

/**
 * \if ENGLISH
 * @brief Handle insert panel at start action trigger
 * @param category The category to insert the panel into
 * @details Insert a new panel at the start position (index 0).
 * \endif
 *
 * \if CHINESE
 * @brief 处理在开头插入面板动作触发
 * @param category 要插入面板的分类
 * @details 在起始位置（索引0）插入新面板。
 * \endif
 */
void MainWindow::onInsertPanelAtStartActionTriggered(SARibbonCategory* category)
{
    if (!category)
        return;
    SARibbonPanel* newPanel = new SARibbonPanel(("Inserted at 0"));
    static int insertCount  = 0;
    ++insertCount;
    QAction* newAction = new QAction("Inserted at 0\n Action " + QString::number(insertCount), newPanel);
    newPanel->addLargeAction(newAction);
    SARibbonToolButton* toolButton = newPanel->actionToRibbonToolButton(newAction);
    toolButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    category->insertPanel(newPanel, 0);
}

/**
 * \if ENGLISH
 * @brief Handle insert panel at end action trigger
 * @param category The category to insert the panel into
 * @details Insert a new panel at the end position.
 * \endif
 *
 * \if CHINESE
 * @brief 处理在末尾插入面板动作触发
 * @param category 要插入面板的分类
 * @details 在末尾位置插入新面板。
 * \endif
 */
void MainWindow::onInsertPanelAtEndActionTriggered(SARibbonCategory* category)
{
    if (!category)
        return;
    SARibbonPanel* newPanel = new SARibbonPanel(("Inserted at end"));
    static int insertCount  = 0;
    ++insertCount;
    QAction* newAction = new QAction("Inserted at end\n Action " + QString::number(insertCount), newPanel);
    newPanel->addLargeAction(newAction);
    SARibbonToolButton* toolButton = newPanel->actionToRibbonToolButton(newAction);
    toolButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    category->insertPanel(newPanel, category->panelCount());
}

/**
 * \if ENGLISH
 * @brief Handle insert panel at negative one action trigger
 * @param category The category to insert the panel into
 * @details Insert a new panel at position -1 (which appends to the end).
 * \endif
 *
 * \if CHINESE
 * @brief 处理在-1位置插入面板动作触发
 * @param category 要插入面板的分类
 * @details 在-1位置插入新面板（相当于追加到末尾）。
 * \endif
 */
void MainWindow::onInsertPanelAtNegativeOneActionTriggered(SARibbonCategory* category)
{
    if (!category)
        return;
    SARibbonPanel* newPanel = new SARibbonPanel(("Inserted at -1"));
    static int insertCount  = 0;
    ++insertCount;
    QAction* newAction = new QAction("Inserted at -1\n Action " + QString::number(insertCount), newPanel);
    newPanel->addLargeAction(newAction);
    SARibbonToolButton* toolButton = newPanel->actionToRibbonToolButton(newAction);
    toolButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    category->insertPanel(newPanel, -1);
}

/**
 * \if ENGLISH
 * @brief Handle unlock action trigger
 * @details Unlock the disabled action.
 * \endif
 *
 * \if CHINESE
 * @brief 处理解锁动作触发
 * @details 解锁被禁用的动作。
 * \endif
 */
void MainWindow::onUnlockActionTriggered()
{
    mActionDisable->setEnabled(true);
    mActionDisable->setText(("Enabled"));
}

/**
 * \if ENGLISH
 * @brief Handle set text action toggled
 * @param checked Whether the action is checked
 * @details Toggle the text of the action between Chinese and English.
 * \endif
 *
 * \if CHINESE
 * @brief 处理设置文本动作切换
 * @param checked 动作是否被选中
 * @details 在中文和英文之间切换动作的文本。
 * \endif
 */
void MainWindow::onSetTextActionToggled(bool checked)
{
    if (checked) {
        mActionSetTextTest->setText(QStringLiteral(u"setText测试"));
    } else {
        mActionSetTextTest->setText(QStringLiteral(u"set text"));
    }
}

/**
 * \if ENGLISH
 * @brief Handle show panel action toggled
 * @param checked Whether the action is checked
 * @details Toggle the visibility of the example panel.
 * \endif
 *
 * \if CHINESE
 * @brief 处理显示面板动作切换
 * @param checked 动作是否被选中
 * @details 切换示例面板的可见性。
 * \endif
 */
void MainWindow::onShowPanelActionToggled(bool checked)
{
    mPanelVisbileExample->setVisible(!checked);
    if (checked) {
        mActionShowTest->setText(tr("hide beside panel"));
    } else {
        mActionShowTest->setText(tr("show beside panel"));
    }
    ribbonBar()->repaint();
}

/**
 * \if ENGLISH
 * @brief Handle hide action 2 trigger
 * @param checked Whether the action is checked
 * @details Toggle the visibility of action 2.
 * \endif
 *
 * \if CHINESE
 * @brief 处理隐藏动作2触发
 * @param checked 动作是否被选中
 * @details 切换动作2的可见性。
 * \endif
 */
void MainWindow::onHideAction2Triggered(bool checked)
{
    if (checked) {
        mActionHideShowTextAct2->setVisible(true);
        mActionHideAction2->setText(tr("hide action2"));
    } else {
        mActionHideShowTextAct2->setVisible(false);
        mActionHideAction2->setText(tr("show action2"));
    }
}

/**
 * \if ENGLISH
 * @brief Handle hide action 4 trigger
 * @param checked Whether the action is checked
 * @details Toggle the visibility of action 4.
 * \endif
 *
 * \if CHINESE
 * @brief 处理隐藏动作4触发
 * @param checked 动作是否被选中
 * @details 切换动作4的可见性。
 * \endif
 */
void MainWindow::onHideAction4Triggered(bool checked)
{
    if (checked) {
        mActionHideShowTextAct4->setVisible(true);
        mActionHideAction4->setText(tr("hide action4"));
    } else {
        mActionHideShowTextAct4->setVisible(false);
        mActionHideAction4->setText(tr("show action4"));
    }
}

/**
 * \if ENGLISH
 * @brief Handle delete this category action trigger
 * @param category The category to delete
 * @details Delete the specified category from the ribbon bar.
 * \endif
 *
 * \if CHINESE
 * @brief 处理删除此分类动作触发
 * @param category 要删除的分类
 * @details 从Ribbon栏中删除指定的分类。
 * \endif
 */
void MainWindow::onDeleteThisCategoryActionTriggered(SARibbonCategory* category)
{
    if (category) {
        ribbonBar()->removeCategory(category);
        category->deleteLater();
    }
}

/**
 * \if ENGLISH
 * @brief Handle undo action trigger
 * @details Undo operation demonstration.
 * \endif
 *
 * \if CHINESE
 * @brief 处理撤销动作触发
 * @details 撤销操作演示。
 * \endif
 */
void MainWindow::onUndoActionTriggered()
{
    ui->textBrowser->append("undo");
}

/**
 * \if ENGLISH
 * @brief Handle redo action trigger
 * @details Redo operation demonstration.
 * \endif
 *
 * \if CHINESE
 * @brief 处理重做动作触发
 * @details 重做操作演示。
 * \endif
 */
void MainWindow::onRedoActionTriggered()
{
    ui->textBrowser->append("redo");
}

/**
 * \if ENGLISH
 * @brief Handle search editor editing finished
 * @details Process the search text when editing is finished.
 * \endif
 *
 * \if CHINESE
 * @brief 处理搜索编辑器编辑完成
 * @details 当编辑完成时处理搜索文本。
 * \endif
 */
void MainWindow::onSearchEditorEditingFinished()
{
    ui->textBrowser->append(mSearchEditor->text());
}

/**
 * \if ENGLISH
 * @brief Handle login action trigger
 * @details Login action demonstration.
 * \endif
 *
 * \if CHINESE
 * @brief 处理登录动作触发
 * @details 登录操作演示。
 * \endif
 */
void MainWindow::onLoginActionTriggered()
{
    ui->textBrowser->append("Login triggered");
}

/**
 * \if ENGLISH
 * @brief Handle add gallery item action trigger
 * @param galleryGroup The gallery group to add the item to
 * @details Add a new item to the specified gallery group.
 * \endif
 *
 * \if CHINESE
 * @brief 处理添加Gallery项动作触发
 * @param galleryGroup 要添加项的Gallery组
 * @details 向指定的Gallery组添加新项。
 * \endif
 */
void MainWindow::onAddGalleryItemActionTriggered(SARibbonGalleryGroup* galleryGroup)
{
    if (galleryGroup) {
        QAction* newAction = new QAction(resolveIcon(QStringLiteral("tile-docx")), tr("New item"));
        galleryGroup->addActionItem(newAction);
    }
}

/**
 * \if ENGLISH
 * @brief Handle change language action trigger
 * @param toEnglish Whether to change to English
 * @details Toggle between Chinese and English panel names.
 * \endif
 *
 * \if CHINESE
 * @brief 处理切换语言动作触发
 * @param toEnglish 是否切换到英文
 * @details 在中文和英文面板名称之间切换。
 * \endif
 */
void MainWindow::onChangeLanguageActionTriggered(bool toEnglish)
{
    SARibbonPanel* panelUtf8 = qobject_cast< SARibbonPanel* >(sender()->parent());
    if (toEnglish) {
        if (panelUtf8) {
            panelUtf8->setPanelName(QStringLiteral(u"show chinese char"));
        }
    } else {
        if (panelUtf8) {
            panelUtf8->setPanelName(QStringLiteral(u"中文显示测试"));
        }
    }
}

/**
 * \if ENGLISH
 * @brief Handle context category 1 action trigger
 * @param visible Whether to make the context category visible
 * @details Set the visibility of context category 1.
 * \endif
 *
 * \if CHINESE
 * @brief 处理上下文分类1动作触发
 * @param visible 是否使上下文分类可见
 * @details 设置上下文分类1的可见性。
 * \endif
 */
void MainWindow::onContextCategory1ActionTriggered(bool visible)
{
    ribbonBar()->setContextCategoryVisible(mContextCategory, visible);
}

/**
 * \if ENGLISH
 * @brief Handle context category 2 action trigger
 * @param visible Whether to make the context category visible
 * @details Set the visibility of context category 2.
 * \endif
 *
 * \if CHINESE
 * @brief 处理上下文分类2动作触发
 * @param visible 是否使上下文分类可见
 * @details 设置上下文分类2的可见性。
 * \endif
 */
void MainWindow::onContextCategory2ActionTriggered(bool visible)
{
    ribbonBar()->setContextCategoryVisible(mContextCategory2, visible);
}

/**
 * \if ENGLISH
 * @brief Build the Home category: the document-facing commands
 * @details Home is what a user sees first, so it holds the commands a document application would
 *          really offer - file, clipboard, font, paragraph, styles, editing and the split-button
 *          popup modes - laid out the way Office does it: the primary commands as large buttons,
 *          the secondary ones in small columns to their right, and the basic character styles
 *          grouped in one row under the font combo. Everything here is a real QAction owned by this
 *          window, which is what the ribbon, the quick access bar and the customization dialog all
 *          consume.
 * @param page Home category
 * \endif
 *
 * \if CHINESE
 * @brief 构建 Home 分类：面向文档的命令
 * @details Home 是用户第一眼看到的页面，因此这里放真实文档应用会提供的命令：文件、剪贴板、字体、段落、
 *          样式、编辑，以及弹出模式（split button）演示。排布遵循 Office 的习惯——主命令用大按钮，次要
 *          命令放在右侧的小按钮列，三个基本字形样式合并成字体下拉框下面的一排。这里的每一条都是本窗口
 *          真正拥有的 QAction，ribbon、快速访问栏和自定义对话框共用它们。
 * @param page Home 分类
 * \endif
 */
void MainWindow::createCategoryHome(SARibbonCategory* categoryPage)
{
    auto logDemo = [ this ](const QString& text) {
        return [ this, text ]() {
            if (ui->textBrowser) {
                ui->textBrowser->append(text);
            }
        };
    };

    // ---------------------------------------------------------------- File
    SARibbonPanel* panelFile = categoryPage->addPanel(tr("File"));
    panelFile->setObjectName(QStringLiteral("panelHomeFile"));

    QAction* actionNew = createAction(tr("New"), "file-new", "actionHomeNew");
    actionNew->setToolTip(tr("Create a new document"));
    actionNew->setShortcut(QKeySequence::New);
    connect(actionNew, &QAction::triggered, this, logDemo(tr("Home: New document")));
    panelFile->addLargeAction(actionNew);

    QAction* actionOpen = createAction(tr("Open"), "file-open", "actionHomeOpen");
    actionOpen->setToolTip(tr("Open an existing document"));
    actionOpen->setShortcut(QKeySequence::Open);
    connect(actionOpen, &QAction::triggered, this, logDemo(tr("Home: Open document")));
    panelFile->addLargeAction(actionOpen);

    QAction* actionSave = createAction(tr("Save"), "file-save", "actionHomeSave");
    actionSave->setToolTip(tr("Save the active document"));
    actionSave->setShortcut(QKeySequence(QLatin1String("Ctrl+S")));
    addAction(actionSave);
    connect(actionSave, &QAction::triggered, this, &MainWindow::onSaveActionTriggered);
    panelFile->addLargeAction(actionSave);

    QAction* actionSaveAs = createAction(tr("Save As"), "file-save-as", "actionHomeSaveAs");
    actionSaveAs->setToolTip(tr("Save the document under a new name"));
    connect(actionSaveAs, &QAction::triggered, this, logDemo(tr("Home: Save As")));
    panelFile->addSmallAction(actionSaveAs);

    QAction* actionPrint = createAction(tr("Print"), "file-print", "actionHomePrint");
    actionPrint->setToolTip(tr("Send the document to a printer"));
    connect(actionPrint, &QAction::triggered, this, logDemo(tr("Home: Print")));
    panelFile->addSmallAction(actionPrint);

    QAction* actionExport = createAction(tr("Export"), "file-export", "actionHomeExport");
    actionExport->setToolTip(tr("Export the document to another format"));
    connect(actionExport, &QAction::triggered, this, logDemo(tr("Home: Export")));
    panelFile->addSmallAction(actionExport);

    // ----------------------------------------------------------- Clipboard
    SARibbonPanel* panelClipboard = categoryPage->addPanel(tr("Clipboard"));
    panelClipboard->setObjectName(QStringLiteral("panelHomeClipboard"));

    QAction* actionPaste = createAction(tr("Paste"), "paste", "actionHomePaste");
    actionPaste->setToolTip(tr("Paste from the clipboard"));
    actionPaste->setShortcut(QKeySequence::Paste);
    connect(actionPaste, &QAction::triggered, this, logDemo(tr("Home: Paste")));
    panelClipboard->addLargeAction(actionPaste);

    QAction* actionCut = createAction(tr("Cut"), "cut", "actionHomeCut");
    actionCut->setToolTip(tr("Cut the selection to the clipboard"));
    actionCut->setShortcut(QKeySequence::Cut);
    connect(actionCut, &QAction::triggered, this, logDemo(tr("Home: Cut")));
    panelClipboard->addSmallAction(actionCut);

    QAction* actionCopy = createAction(tr("Copy"), "copy", "actionHomeCopy");
    actionCopy->setToolTip(tr("Copy the selection to the clipboard"));
    actionCopy->setShortcut(QKeySequence::Copy);
    connect(actionCopy, &QAction::triggered, this, logDemo(tr("Home: Copy")));
    panelClipboard->addSmallAction(actionCopy);

    QAction* actionPainter = createAction(tr("Format Painter"), "format-painter", "actionHomeFormatPainter");
    actionPainter->setToolTip(tr("Copy the formatting of the selection"));
    connect(actionPainter, &QAction::triggered, this, logDemo(tr("Home: Format Painter")));
    panelClipboard->addSmallAction(actionPainter);

    // ---------------------------------------------------------------- Font
    SARibbonPanel* panelFont = categoryPage->addPanel(tr("Font"));
    panelFont->setObjectName(QStringLiteral("panelHomeFont"));

    SARibbonButtonGroupWidget* fontGroup = new SARibbonButtonGroupWidget(panelFont);
    fontGroup->setObjectName(QStringLiteral("fontFamilyGroup"));
    QFontComboBox* fontComboBox = new QFontComboBox(fontGroup);
    fontComboBox->setObjectName(QStringLiteral("fontComboBox"));
    fontComboBox->setMinimumWidth(150);
    fontComboBox->setToolTip(tr("Font family (QFontComboBox inside a ribbon panel)"));
    connect(fontComboBox, &QFontComboBox::currentFontChanged, this, &MainWindow::onFontComWidgetCurrentFontChanged);
    fontGroup->addWidget(fontComboBox);
    panelFont->addMediumWidget(fontGroup);

    // The character styles and the two font-size steps are one command family, so they share a
    // single icon row under the font combo: an icon-only button group instead of five stacked text
    // buttons. This is the second row of the font group in Office, and it keeps Home narrow enough
    // to hold the gallery and the popup-mode panel without compressing anything.
    SARibbonButtonGroupWidget* fontStyleGroup = new SARibbonButtonGroupWidget(panelFont);
    fontStyleGroup->setObjectName(QStringLiteral("fontStyleGroup"));

    QAction* actionBold = createAction(tr("Bold"), "bold", "actionHomeBold");
    actionBold->setCheckable(true);
    actionBold->setToolTip(tr("Bold"));
    actionBold->setShortcut(QKeySequence::Bold);
    connect(actionBold, &QAction::toggled, this, logDemo(tr("Home: Bold toggled")));
    fontStyleGroup->addAction(actionBold);

    QAction* actionItalic = createAction(tr("Italic"), "italic", "actionHomeItalic");
    actionItalic->setCheckable(true);
    actionItalic->setToolTip(tr("Italic"));
    actionItalic->setShortcut(QKeySequence::Italic);
    connect(actionItalic, &QAction::toggled, this, logDemo(tr("Home: Italic toggled")));
    fontStyleGroup->addAction(actionItalic);

    QAction* actionUnderline = createAction(tr("Underline"), "underline", "actionHomeUnderline");
    actionUnderline->setCheckable(true);
    actionUnderline->setToolTip(tr("Underline"));
    actionUnderline->setShortcut(QKeySequence::Underline);
    connect(actionUnderline, &QAction::toggled, this, logDemo(tr("Home: Underline toggled")));
    fontStyleGroup->addAction(actionUnderline);

    fontStyleGroup->addSeparator();

    QAction* actionGrowFont = createAction(tr("Grow Font"), "font-grow", "actionHomeFontGrow");
    actionGrowFont->setToolTip(tr("Increase the font size"));
    connect(actionGrowFont, &QAction::triggered, this, &MainWindow::onActionFontLargerTriggered);
    fontStyleGroup->addAction(actionGrowFont);

    QAction* actionShrinkFont = createAction(tr("Shrink Font"), "font-shrink", "actionHomeFontShrink");
    actionShrinkFont->setToolTip(tr("Decrease the font size"));
    connect(actionShrinkFont, &QAction::triggered, this, &MainWindow::onActionFontSmallerTriggered);
    fontStyleGroup->addAction(actionShrinkFont);

    connect(fontStyleGroup, &SARibbonButtonGroupWidget::actionTriggered, this,
            &MainWindow::onButtonGroupActionTriggered);
    panelFont->addSmallWidget(fontStyleGroup);

    SARibbonPanel* panelParagraph = categoryPage->addPanel(tr("Paragraph"));
    panelParagraph->setObjectName(QStringLiteral("panelHomeParagraph"));

    SARibbonButtonGroupWidget* alignGroup = new SARibbonButtonGroupWidget(panelParagraph);
    alignGroup->setObjectName(QStringLiteral("paragraphAlignGroup"));
    // Icon-only group: the tooltip carries the label, which keeps the panel narrow and the four
    // buttons aligned like the alignment group in Office. It is a small (one row) widget so the two
    // indent commands below it stack as the same one-row rhythm: three small items, one column.
    auto addAlignAction = [ alignGroup ](const QString& tip, const QString& iconName, const QString& objectName) {
        QAction* action = new QAction(alignGroup);
        action->setIcon(AppIcons::icon(iconName));
        action->setProperty("_sa_icon_name", iconName);
        action->setObjectName(objectName);
        action->setText(tip);
        action->setToolTip(tip);
        alignGroup->addAction(action);
    };
    addAlignAction(tr("Align Left"), "align-left", "actionHomeAlignLeft");
    addAlignAction(tr("Align Center"), "align-center", "actionHomeAlignCenter");
    addAlignAction(tr("Align Right"), "align-right", "actionHomeAlignRight");
    addAlignAction(tr("Justify"), "align-justify", "actionHomeAlignJustify");
    connect(alignGroup, &SARibbonButtonGroupWidget::actionTriggered, this, &MainWindow::onButtonGroupActionTriggered);
    panelParagraph->addSmallWidget(alignGroup);

    // Increase before decrease, the order Office uses: the pair reads as one "push the paragraph in
    // / pull it out" control instead of two unrelated buttons.
    QAction* actionIndentIncrease = createAction(tr("Increase Indent"), "indent-increase", "actionHomeIndentIncrease");
    actionIndentIncrease->setToolTip(tr("Push the paragraph one tab stop to the right"));
    connect(actionIndentIncrease, &QAction::triggered, this, logDemo(tr("Home: Increase indent")));
    panelParagraph->addSmallAction(actionIndentIncrease);

    QAction* actionIndentDecrease = createAction(tr("Decrease Indent"), "indent-decrease", "actionHomeIndentDecrease");
    actionIndentDecrease->setToolTip(tr("Pull the paragraph one tab stop to the left"));
    connect(actionIndentDecrease, &QAction::triggered, this, logDemo(tr("Home: Decrease indent")));
    panelParagraph->addSmallAction(actionIndentDecrease);

    panelParagraph->addSeparator();

    QAction* actionBullets = createAction(tr("Bullets"), "bullet-list", "actionHomeBullets");
    actionBullets->setToolTip(tr("Bulleted list"));
    connect(actionBullets, &QAction::triggered, this, logDemo(tr("Home: Bulleted list")));
    panelParagraph->addSmallAction(actionBullets);

    QAction* actionNumbering = createAction(tr("Numbering"), "numbered-list", "actionHomeNumbering");
    actionNumbering->setToolTip(tr("Numbered list"));
    connect(actionNumbering, &QAction::triggered, this, logDemo(tr("Home: Numbered list")));
    panelParagraph->addSmallAction(actionNumbering);

    QAction* actionLineSpacing = createAction(tr("Line Spacing"), "line-spacing", "actionHomeLineSpacing");
    actionLineSpacing->setToolTip(tr("Line spacing"));
    connect(actionLineSpacing, &QAction::triggered, this, logDemo(tr("Home: Line spacing")));
    panelParagraph->addSmallAction(actionLineSpacing);

    // -------------------------------------------------------------- Styles
    // The style gallery every Office Home tab has: a strip of paragraph-style previews whose popup
    // offers the same list, so a document application can switch styles without leaving Home.
    SARibbonPanel* panelStyles = categoryPage->addPanel(tr("Styles"));
    panelStyles->setObjectName(QStringLiteral("panelHomeStyles"));

    SARibbonGallery* stylesGallery = panelStyles->addGallery(false);
    stylesGallery->setObjectName(QStringLiteral("homeStylesGallery"));
    auto addStyleAction = [ this, logDemo ](const QString& text, const QString& tile,
                                             const QString& objectName) -> QAction* {
        QAction* styleAction = this->createAction(text, tile, objectName);
        styleAction->setToolTip(tr("Apply the %1 paragraph style").arg(text));
        this->connect(styleAction, &QAction::triggered, this, logDemo(QStringLiteral("Home: style %1").arg(text)));
        return styleAction;
    };
    QList< QAction* > styleActions;
    styleActions.append(addStyleAction(tr("Normal"), "tile-style-normal", "actionHomeStyleNormal"));
    styleActions.append(addStyleAction(tr("Title"), "tile-style-title", "actionHomeStyleTitle"));
    styleActions.append(addStyleAction(tr("Heading 1"), "tile-style-heading", "actionHomeStyleHeading"));
    SARibbonGalleryGroup* styleGroup = stylesGallery->addCategoryActions(tr("Paragraph styles"), styleActions);
    styleGroup->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithWordWrapText);
    styleGroup->setGridMinimumWidth(74);
    stylesGallery->setCurrentViewGroup(styleGroup);

    QAction* stylesOptionAction = new QAction(this);
    stylesOptionAction->setObjectName(QStringLiteral("actionHomeStylesOption"));
    stylesOptionAction->setIcon(resolveIcon(QStringLiteral("more-horizontal")));
    stylesOptionAction->setToolTip(tr("More paragraph styles"));
    connect(stylesOptionAction, &QAction::triggered, this, logDemo(tr("Home: more styles")));
    panelStyles->setOptionAction(stylesOptionAction);

    // ------------------------------------------------------------- Editing
    SARibbonPanel* panelEditing = categoryPage->addPanel(tr("Editing"));
    panelEditing->setObjectName(QStringLiteral("panelHomeEditing"));

    QAction* actionUndo = createAction(tr("Undo"), "undo", "actionHomeUndo");
    actionUndo->setToolTip(tr("Undo the last command"));
    actionUndo->setShortcut(QKeySequence::Undo);
    connect(actionUndo, &QAction::triggered, this, &MainWindow::onUndoActionTriggered);
    panelEditing->addLargeAction(actionUndo);

    QAction* actionRedo = createAction(tr("Redo"), "redo", "actionHomeRedo");
    actionRedo->setToolTip(tr("Redo the last undone command"));
    actionRedo->setShortcut(QKeySequence::Redo);
    connect(actionRedo, &QAction::triggered, this, &MainWindow::onRedoActionTriggered);
    panelEditing->addLargeAction(actionRedo);

    QAction* actionFind = createAction(tr("Find"), "find", "actionHomeFind");
    actionFind->setShortcut(QKeySequence::Find);
    connect(actionFind, &QAction::triggered, this, logDemo(tr("Home: Find")));
    panelEditing->addSmallAction(actionFind);

    QAction* actionReplace = createAction(tr("Replace"), "replace", "actionHomeReplace");
    connect(actionReplace, &QAction::triggered, this, logDemo(tr("Home: Replace")));
    panelEditing->addSmallAction(actionReplace);

    // ---------------------------------------------------------- Popup modes
    // Moved here from the Insert page: these are the button shapes a user meets first (a split
    // menu button and its popup variants), so Home is where they belong.
    SARibbonPanel* panelPopup = categoryPage->addPanel(tr("Popup Mode"));
    panelPopup->setObjectName(QStringLiteral("panelHomePopup"));

    SARibbonMenu* demoMenu = new SARibbonMenu(this);
    for (int itemIndex = 0; itemIndex < 5; ++itemIndex) {
        QAction* menuItemAction =
            demoMenu->addAction(resolveIcon(QStringLiteral("test-item")), tr("Item %1").arg(itemIndex + 1));
        menuItemAction->setObjectName(QStringLiteral("item %1").arg(itemIndex + 1));
    }

    QAction* actionTest1 = createAction(tr("Menu Button"), "menu-popup", "actionHomeMenuButton");
    actionTest1->setData(QVariant(QStringLiteral("Test")));
    actionTest1->setMenu(demoMenu);
    actionTest1->setToolTip(tr("QToolButton::MenuButtonPopup - the arrow opens the menu"));
    panelPopup->addLargeAction(actionTest1, QToolButton::MenuButtonPopup);

    QAction* actionTest2 = createAction(tr("Instant"), "instant-popup", "actionHomeInstantPopup");
    actionTest2->setMenu(demoMenu);
    actionTest2->setToolTip(tr("QToolButton::InstantPopup - any click opens the menu"));
    panelPopup->addLargeAction(actionTest2, QToolButton::InstantPopup);

    QAction* actionDelayedPopup = createAction(tr("Delayed"), "delayed-popup", "actionHomeDelayedPopup");
    actionDelayedPopup->setMenu(demoMenu);
    actionDelayedPopup->setToolTip(tr("QToolButton::DelayedPopup - press and hold opens the menu"));
    panelPopup->addLargeAction(actionDelayedPopup, QToolButton::DelayedPopup);
    connect(actionDelayedPopup, &QAction::triggered, this, &MainWindow::onDelayedPopupCheckabletriggered);

    // The three real popup modes are the large buttons; their checkable and disabled variants are
    // the small column on their right, which keeps the panel narrow enough for Home.
    QAction* actionMenuButtonPopupCheckable =
        createAction(tr("Checkable Menu"), "folder-checkmark", "actionHomeCheckableMenu");
    actionMenuButtonPopupCheckable->setCheckable(true);
    actionMenuButtonPopupCheckable->setMenu(demoMenu);
    actionMenuButtonPopupCheckable->setToolTip(tr("Checkable action with a MenuButtonPopup"));
    panelPopup->addSmallAction(actionMenuButtonPopupCheckable, QToolButton::MenuButtonPopup);
    connect(actionMenuButtonPopupCheckable, &QAction::triggered, this, &MainWindow::onMenuButtonPopupCheckableTest);

    QAction* actionDelayedPopupCheckable =
        createAction(tr("Checkable Delayed"), "folder-table", "actionHomeCheckableDelayed");
    actionDelayedPopupCheckable->setCheckable(true);
    actionDelayedPopupCheckable->setMenu(demoMenu);
    actionDelayedPopupCheckable->setToolTip(tr("Checkable action with a DelayedPopup"));
    panelPopup->addSmallAction(actionDelayedPopupCheckable, QToolButton::DelayedPopup);
    connect(actionDelayedPopupCheckable, &QAction::triggered, this, &MainWindow::onDelayedPopupCheckableTest);

    QAction* actionDisabled = createAction(tr("Disabled"), "disable", "actionHomePopupDisabled");
    actionDisabled->setCheckable(true);
    actionDisabled->setMenu(demoMenu);
    actionDisabled->setEnabled(false);
    actionDisabled->setToolTip(tr("A permanently disabled action - it must look disabled in every theme"));
    panelPopup->addSmallAction(actionDisabled);

    QAction* popupOptionAction = new QAction(this);
    popupOptionAction->setObjectName(QStringLiteral("actionHomePopupOption"));
    popupOptionAction->setIcon(resolveIcon(QStringLiteral("more-horizontal")));
    connect(popupOptionAction, &QAction::triggered, this, logDemo(tr("Home: popup panel option")));
    panelPopup->setOptionAction(popupOptionAction);
}

/**
 * \if ENGLISH
 * @brief Build the Design category: ribbon layout style, theme, behaviour switches and colours
 * @details This is the page that showcases the library itself. It groups the six ribbon layout
 *          styles as an exclusive set of large buttons (each with its own layout diagram icon), the
 *          theme selector as a family-grouped combo plus a light/dark shortcut pair, the behaviour
 *          switches (word wrap, minimum mode, title icon, application button expansion, RTL) and the
 *          colour widgets. The layout inspector dock can be toggled from here as well.
 * @param page Design category
 * \endif
 *
 * \if CHINESE
 * @brief 构建 Design 分类：ribbon 布局样式、主题、行为开关与颜色
 * @details 这一页用来展示库本身的能力：把六种 ribbon 布局样式组织成一组互斥的大按钮（每个都有自己的
 *          布局示意图图标），主题选择器是家庭分组的组合框外加浅/深两个快捷按钮，行为开关包括自动换行、
 *          最小化模式、标题图标、应用按钮垂直扩展与 RTL，最后是颜色控件。布局检查器停靠窗口也在这里开关。
 * @param page Design 分类
 * \endif
 */
void MainWindow::createCategoryDesign(SARibbonCategory* categoryPage)
{
    // -------------------------------------------------------- Ribbon style
    SARibbonPanel* panelStyle = categoryPage->addPanel(tr("Ribbon Style"));
    panelStyle->setObjectName(QStringLiteral("panelDesignStyle"));

    mActionStyleGroup = new QActionGroup(this);
    mActionStyleGroup->setExclusive(true);

    struct StyleEntry
    {
        const char* icon;
        QString text;
        void (MainWindow::*slot)();
        SARibbonBar::RibbonStyles style;
    };
    const QVector< StyleEntry > styles = {
        { "ribbon-loose-3row", tr("Loose\n3 rows"), &MainWindow::onSetStyleLooseThreeRow, SARibbonBar::RibbonStyleLooseThreeRow },
        { "ribbon-compact-3row",
          tr("Compact\n3 rows"),
          &MainWindow::onSetStyleCompactThreeRow,
          SARibbonBar::RibbonStyleCompactThreeRow },
        { "ribbon-loose-2row", tr("Loose\n2 rows"), &MainWindow::onSetStyleLooseTwoRow, SARibbonBar::RibbonStyleLooseTwoRow },
        { "ribbon-compact-2row",
          tr("Compact\n2 rows"),
          &MainWindow::onSetStyleCompactTwoRow,
          SARibbonBar::RibbonStyleCompactTwoRow },
        { "ribbon-loose-1row", tr("Loose\n1 row"), &MainWindow::onSetStyleLooseSingleRow, SARibbonBar::RibbonStyleLooseSingleRow },
        { "ribbon-compact-1row",
          tr("Compact\n1 row"),
          &MainWindow::onSetStyleCompactSingleRow,
          SARibbonBar::RibbonStyleCompactSingleRow },
    };

    QList< QPair< QAction*, SARibbonBar::RibbonStyles > > styleActions;
    for (const StyleEntry& entry : styles) {
        QAction* action = createAction(entry.text, QString::fromLatin1(entry.icon));
        action->setCheckable(true);
        action->setToolTip(entry.text);
        connect(action, &QAction::triggered, this, entry.slot);
        mActionStyleGroup->addAction(action);
        panelStyle->addLargeAction(action);
        action->setChecked(ribbonBar()->currentRibbonStyle() == entry.style);
        styleActions.append({ action, entry.style });
    }

    // Keep the checked style in sync when the style is changed from code (customization, tests).
    connect(ribbonBar(), &SARibbonBar::ribbonStyleChanged, this, [ this, styleActions ](SARibbonBar::RibbonStyles style) {
        for (const auto& pair : styleActions) {
            pair.first->setChecked(pair.second == style);
        }
        updateStatusBarItems();
    });

    // -------------------------------------------------------------- Theme
    SARibbonPanel* panelTheme = categoryPage->addPanel(tr("Theme"));
    panelTheme->setObjectName(QStringLiteral("panelDesignTheme"));

    mActionThemeLight = createAction(tr("Light"), "theme-light", "actionThemeLight");
    mActionThemeLight->setCheckable(true);
    mActionThemeLight->setToolTip(tr("Switch to the light face of the current theme family"));
    panelTheme->addLargeAction(mActionThemeLight);

    mActionThemeDark = createAction(tr("Dark"), "theme-dark", "actionThemeDark");
    mActionThemeDark->setCheckable(true);
    mActionThemeDark->setToolTip(tr("Switch to the dark face of the current theme family"));
    panelTheme->addLargeAction(mActionThemeDark);

    QActionGroup* themeModeGroup = new QActionGroup(this);
    themeModeGroup->addAction(mActionThemeLight);
    themeModeGroup->addAction(mActionThemeDark);

    auto applyAppearance = [ this ](bool wantDark) {
        const SARibbonTheme current        = ribbonTheme();
        const SARibbonThemeFamily family   = SA::SARibbonThemeData::themeFamily(current);
        const QList< SARibbonTheme > faces = SA::SARibbonThemeData::themesOfFamily(family);
        SARibbonTheme target               = current;
        for (SARibbonTheme face : faces) {
            if (SA::SARibbonThemeData::isDarkTheme(face) == wantDark) {
                target = face;
                break;
            }
        }
        if (target != current) {
            setRibbonTheme(target);
        } else if (SA::SARibbonThemeData::isDarkTheme(current) != wantDark && SA::SARibbonThemeData::defaultThemeOfFamily(family)
                                                                                  != current) {
            setRibbonTheme(SA::SARibbonThemeData::defaultThemeOfFamily(family));
        }
    };
    connect(mActionThemeLight, &QAction::triggered, this, [ applyAppearance ]() { applyAppearance(false); });
    connect(mActionThemeDark, &QAction::triggered, this, [ applyAppearance ]() { applyAppearance(true); });

    mComboboxRibbonTheme = new QComboBox();
    mComboboxRibbonTheme->setWindowTitle(tr("RibbonTheme"));
    mComboboxRibbonTheme->setObjectName("RibbonTheme");
    {
        const QList< SARibbonThemeFamily > families = SA::SARibbonThemeData::families();
        bool firstFamily                            = true;
        for (SARibbonThemeFamily family : families) {
            const QList< SARibbonTheme > themes = SA::SARibbonThemeData::themesOfFamily(family);
            if (themes.isEmpty()) {
                continue;
            }
            if (!firstFamily) {
                mComboboxRibbonTheme->insertSeparator(mComboboxRibbonTheme->count());
            }
            firstFamily = false;
            for (SARibbonTheme theme : themes) {
                mComboboxRibbonTheme->addItem(SA::SARibbonThemeData::themeDisplayName(theme), static_cast< int >(theme));
            }
        }
    }
    mComboboxRibbonTheme->setCurrentIndex(mComboboxRibbonTheme->findData(static_cast< int >(ribbonTheme())));
    mComboboxRibbonTheme->setSizeAdjustPolicy(QComboBox::AdjustToContentsOnFirstShow);
    mComboboxRibbonTheme->setMinimumWidth(180);
    mComboboxRibbonTheme->setToolTip(tr("Every built-in theme family, live"));
    connect(
        mComboboxRibbonTheme, QOverload< int >::of(&QComboBox::currentIndexChanged), this, &MainWindow::onRibbonThemeComboBoxCurrentIndexChanged
    );
    panelTheme->addMediumWidget(mComboboxRibbonTheme);

    QCheckBox* checkBoxAppTheme = new QCheckBox(tr("Theme the whole window"));
    checkBoxAppTheme->setObjectName(QStringLiteral("checkBoxApplicationTheme"));
    checkBoxAppTheme->setChecked(SA::isEnableApplicationTheme());
    checkBoxAppTheme->setToolTip(
        tr("Apply the theme palette and stylesheet to the rest of the application, not only to the ribbon")
    );
    connect(checkBoxAppTheme, &QCheckBox::toggled, this, [ this ](bool on) {
        SA::setEnableApplicationTheme(on);
        if (on) {
            applyThemeChrome(ribbonTheme());
        } else {
            qApp->setPalette(QPalette());
            qApp->setStyleSheet(QString());
        }
    });
    panelTheme->addSmallWidget(checkBoxAppTheme);

    // ---------------------------------------------------------- Behaviour
    SARibbonPanel* panelBehaviour = categoryPage->addPanel(tr("Behaviour"));
    panelBehaviour->setObjectName(QStringLiteral("panelDesignBehaviour"));

    mActionWordWrap = createAction(tr("Word Wrap"), "word-wrap");
    mActionWordWrap->setCheckable(true);
    mActionWordWrap->setChecked(ribbonBar()->isEnableWordWrap());
    mActionWordWrap->setToolTip(tr("Let ribbon button text wrap onto two lines"));
    panelBehaviour->addLargeAction(mActionWordWrap);
    connect(mActionWordWrap, &QAction::triggered, this, &MainWindow::onActionWordWrapTriggered);

    QAction* actionHideRibbon = createAction(tr("Hide Ribbon"), "hide-ribbon", "actHideRibbon");
    actionHideRibbon->setCheckable(true);
    actionHideRibbon->setToolTip(tr("Collapse the ribbon to its tab bar"));
    panelBehaviour->addSmallAction(actionHideRibbon);
    connect(actionHideRibbon, &QAction::triggered, this, &MainWindow::onHideRibbonActionTriggered);
    connect(ribbonBar(), &SARibbonBar::ribbonModeChanged, this, [ actionHideRibbon ](SARibbonBar::RibbonMode currentMode) {
        actionHideRibbon->setChecked(currentMode == SARibbonBar::MinimumRibbonMode);
    });

    QAction* actionShowHideButton = createAction(tr("Min Mode Button"), "show-hide-button", "show hide button");
    actionShowHideButton->setCheckable(true);
    actionShowHideButton->setChecked(ribbonBar()->isMinimumModeButtonVisible());
    actionShowHideButton->setToolTip(tr("Show the button that collapses/restores the ribbon"));
    panelBehaviour->addSmallAction(actionShowHideButton);
    connect(actionShowHideButton, &QAction::triggered, this, &MainWindow::onShowHideButtonActionTriggered);

    QAction* actionShowTitleIcon = createAction(tr("Title Icon"), "title-icon", "show hide title icon");
    actionShowTitleIcon->setCheckable(true);
    actionShowTitleIcon->setChecked(ribbonBar()->isTitleIconVisible());
    actionShowTitleIcon->setToolTip(tr("Show the document icon in the ribbon title"));
    panelBehaviour->addSmallAction(actionShowTitleIcon);
    connect(actionShowTitleIcon, &QAction::triggered, this, &MainWindow::onShowTitleIconActionTriggered);

    QAction* actionAppBtnExpand = createAction(tr("Expand App Button"), "app-btn-expand");
    actionAppBtnExpand->setCheckable(true);
    actionAppBtnExpand->setChecked(ribbonBar()->isApplicationButtonVerticalExpansion());
    actionAppBtnExpand->setToolTip(tr("Let the application button fill the title bar height"));
    panelBehaviour->addSmallAction(actionAppBtnExpand);
    connect(actionAppBtnExpand, &QAction::triggered, this, [ this, actionShowTitleIcon ](bool expand) {
        onAppButtonExpandActionTriggered(expand);
        if (expand) {
            actionShowTitleIcon->setChecked(false);
        }
    });

    QAction* actionAlignCenter = createAction(tr("Center Tabs"), "layout-align-center", "actionRibbonAlignCenter");
    actionAlignCenter->setCheckable(true);
    actionAlignCenter->setToolTip(tr("Center the ribbon tab bar instead of left aligning it"));
    panelBehaviour->addSmallAction(actionAlignCenter);
    connect(actionAlignCenter, &QAction::toggled, this, &MainWindow::onCheckBoxAlignmentCenterClicked);

    mActionToggleRTL = createAction(tr("Right To Left"), "rtl", "Switch to RTL");
    mActionToggleRTL->setCheckable(true);
    mActionToggleRTL->setToolTip(tr("Mirror the whole layout for right-to-left languages"));
    panelBehaviour->addSmallAction(mActionToggleRTL);
    connect(mActionToggleRTL, &QAction::triggered, this, &MainWindow::onTriggeredLayoutDirection);

    mActionShowInspector = createAction(tr("Layout Inspector"), "metrics", "actionShowLayoutInspector");
    mActionShowInspector->setCheckable(true);
    mActionShowInspector->setChecked(true);
    mActionShowInspector->setToolTip(tr("Show the dock that edits the ribbon metrics live"));
    panelBehaviour->addSeparator();
    panelBehaviour->addSmallAction(mActionShowInspector);

    // ------------------------------------------------------------ Colours
    SARibbonPanel* panelColor = categoryPage->addPanel(tr("Colours"));
    panelColor->setObjectName(QStringLiteral("panelDesignColours"));

    auto createColorButton = [ this, panelColor ](const QColor& defaultColor) -> SARibbonColorToolButton* {
        SARibbonColorToolButton* colorButton = new SARibbonColorToolButton(panelColor);
        colorButton->setColor(defaultColor);
        colorButton->setupStandardColorMenu();
        connect(colorButton, &SARibbonColorToolButton::colorClicked, this, &MainWindow::onColorButtonColorClicked);
        return colorButton;
    };

    SARibbonColorToolButton* colorButton = createColorButton(Qt::red);
    colorButton->setObjectName("ColorFillToIcon-NoIconNoText");
    colorButton->setColorStyle(SARibbonColorToolButton::ColorFillToIcon);
    colorButton->setToolTip(tr("Fill the icon with the selected colour"));
    panelColor->addSmallWidget(colorButton);

    colorButton = createColorButton(Qt::blue);
    colorButton->setColorStyle(SARibbonColorToolButton::ColorFillToIcon);
    colorButton->setObjectName("ColorFillToIcon-HaveIconHaveText");
    colorButton->setIcon(resolveIcon(QStringLiteral("text-color")));
    colorButton->setText(tr("Text colour"));
    panelColor->addSmallWidget(colorButton);

    colorButton = createColorButton(Qt::yellow);
    colorButton->setObjectName("ColorUnderIcon-Highlight");
    colorButton->setIcon(resolveIcon(QStringLiteral("highlight-color")));
    colorButton->setText(tr("Highlight"));
    panelColor->addSmallWidget(colorButton);

    panelColor->addSeparator();
    SAColorPaletteGridWidget* colorPaletteWidget = new SAColorPaletteGridWidget(SA::getStandardColorList(), panelColor);
    colorPaletteWidget->setFactor({ 75, 120 });
    colorPaletteWidget->setToolTip(tr("SAColorPaletteGridWidget: the standard palette grid"));
    panelColor->addLargeWidget(colorPaletteWidget);

    // The dock that edits the ribbon metrics live lives in mainwindow.ui; this action is the
    // discoverable way to bring it back after closing it.
    if (ui->dockWidget) {
        mActionShowInspector->setChecked(!ui->dockWidget->isHidden());
        connect(mActionShowInspector, &QAction::toggled, ui->dockWidget, &QWidget::setVisible);
    }
}

/**
 * \if ENGLISH
 * @brief Build the Insert category: button groups, the gallery, panel widgets and the param grid
 * @details This page is the widget catalogue of the ribbon. Each panel demonstrates one family of
 *          controls: grouped tool buttons, the gallery (whose tiles come from the themed gallery
 *          icon set), arbitrary widgets hosted in a panel and the parameter grid.
 * @param page Insert category
 * \endif
 *
 * \if CHINESE
 * @brief 构建 Insert 分类：按钮组、gallery、面板内控件与参数网格
 * @details 这一页是 ribbon 的控件目录。每个面板演示一类控件：成组的工具按钮、gallery（图标来自
 *          跟随主题的 gallery 图标集）、面板里承载的任意控件，以及参数网格。
 * @param page Insert 分类
 * \endif
 */
void MainWindow::createCategoryInsert(SARibbonCategory* categoryPage)
{
    auto logDemo = [ this ](const QString& text) {
        return [ this, text ]() {
            if (ui->textBrowser) {
                ui->textBrowser->append(text);
            }
        };
    };

    // -------------------------------------------------------- Button groups
    SARibbonPanel* panelButtonGroups = new SARibbonPanel(tr("Button Group"));
    panelButtonGroups->setObjectName("CategoryInsert-panelButtonGroup");
    categoryPage->addPanel(panelButtonGroups);

    SARibbonButtonGroupWidget* buttonGroup1 = new SARibbonButtonGroupWidget(panelButtonGroups);
    buttonGroup1->setObjectName("SARibbonButtonGroupWidget1");
    QAction* insetMargin = createAction(tr("Margin"), "line-spacing", "actionInsertDecreaseMargin");
    insetMargin->setToolTip(tr("Decrease margin"));
    buttonGroup1->addAction(insetMargin);
    QAction* insetIndent = createAction(tr("Indent"), "indent-decrease", "actionInsertDecreaseIndent");
    insetIndent->setToolTip(tr("Decrease indent"));
    buttonGroup1->addAction(insetIndent);
    QAction* insetWrapLeft = createAction(tr("Wrap L"), "align-left", "actionInsertWrapLeft");
    insetWrapLeft->setToolTip(tr("Wrap text around the image on the left"));
    buttonGroup1->addAction(insetWrapLeft);
    QAction* insetWrapRight = createAction(tr("Wrap R"), "align-right", "actionInsertWrapRight");
    insetWrapRight->setToolTip(tr("Wrap text around the image on the right"));
    buttonGroup1->addAction(insetWrapRight);
    panelButtonGroups->addWidget(buttonGroup1, SARibbonPanelItem::Medium);

    SARibbonButtonGroupWidget* buttonGroup2 = new SARibbonButtonGroupWidget(panelButtonGroups);
    buttonGroup2->setObjectName("SARibbonButtonGroupWidget2");
    QAction* actionAlignRight = createAction(tr("Right"), "align-right", "actionInsertAlignRight");
    actionAlignRight->setProperty("align", (int)Qt::AlignRight | Qt::AlignVCenter);
    buttonGroup2->addAction(actionAlignRight);
    QAction* actionAlignLeft = createAction(tr("Left"), "align-left", "actionInsertAlignLeft");
    actionAlignLeft->setProperty("align", (int)Qt::AlignLeft | Qt::AlignVCenter);
    buttonGroup2->addAction(actionAlignLeft);
    QAction* actionAlignCenter = createAction(tr("Center"), "align-center", "actionInsertAlignCenter");
    actionAlignCenter->setProperty("align", (int)Qt::AlignCenter);
    buttonGroup2->addAction(actionAlignCenter);
    panelButtonGroups->addWidget(buttonGroup2, SARibbonPanelItem::Medium);
    connect(buttonGroup2, &SARibbonButtonGroupWidget::actionTriggered, this, &MainWindow::onButtonGroupActionTriggered);

    // -------------------------------------------------------------- Gallery
    SARibbonPanel* panelGallery = new SARibbonPanel(tr("Gallery"));
    panelGallery->setObjectName("CategoryInsert-panelGallery");
    categoryPage->addPanel(panelGallery);

    SARibbonGallery* gallery = panelGallery->addGallery();
    auto createGalleryAction = [ this, logDemo ](const QString& text, const QString& tile) -> QAction* {
        QAction* galleryAction = this->createAction(text, tile);
        this->connect(galleryAction, &QAction::triggered, this, logDemo(QStringLiteral("%1 triggered").arg(text)));
        return galleryAction;
    };

    QList< QAction* > galleryActions;
    galleryActions.append(createGalleryAction(tr("Word Document"), "tile-docx"));
    galleryActions.append(createGalleryAction(tr("Spreadsheet"), "tile-xlsx"));
    galleryActions.append(createGalleryAction(tr("Presentation"), "tile-pptx"));
    galleryActions.append(createGalleryAction(tr("PDF Document"), "tile-pdf"));
    galleryActions.append(createGalleryAction(tr("Plain Text"), "tile-txt"));
    galleryActions.append(createGalleryAction(tr("Image"), "tile-image"));
    SARibbonGalleryGroup* galleryGroup1 = gallery->addCategoryActions(tr("Documents"), galleryActions);
    galleryGroup1->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithWordWrapText);
    galleryGroup1->setGridMinimumWidth(86);

    galleryActions.clear();
    galleryActions.append(createGalleryAction(tr("Audio"), "tile-audio"));
    galleryActions.append(createGalleryAction(tr("Video"), "tile-video"));
    galleryActions.append(createGalleryAction(tr("Archive"), "tile-zip"));
    galleryActions.append(createGalleryAction(tr("Source Code"), "tile-code"));
    galleryActions.append(createGalleryAction(tr("Folder"), "tile-folder"));
    galleryActions.append(createGalleryAction(tr("Cloud"), "tile-cloud"));
    SARibbonGalleryGroup* galleryGroup2 = gallery->addCategoryActions(tr("Media & Other"), galleryActions);
    galleryGroup2->setGridMinimumWidth(86);
    gallery->setCurrentViewGroup(galleryGroup1);

    QAction* galleryOptionAction = new QAction(this);
    galleryOptionAction->setObjectName(("add gallery item"));
    galleryOptionAction->setIcon(resolveIcon(QStringLiteral("gallery-add")));
    galleryOptionAction->setToolTip(tr("Add a tile to the second gallery group"));
    connect(galleryOptionAction, &QAction::triggered, this, [ galleryGroup2, this ]() {
        QAction* newGalleryAction = new QAction(resolveIcon(QStringLiteral("tile-cloud")), tr("New item"));
        galleryGroup2->addActionItem(newGalleryAction);
    });
    panelGallery->setOptionAction(galleryOptionAction);

    QCheckBox* galleryCheckBox = new QCheckBox(tr("Check box"), panelGallery);
    connect(galleryCheckBox, &QCheckBox::toggled, this, logDemo(tr("Gallery panel check box toggled")));
    panelGallery->addSmallWidget(galleryCheckBox);

    QComboBox* galleryComboBox = new QComboBox(panelGallery);
    galleryComboBox->addItems({ tr("Option 1"), tr("Option 2"), tr("Option 3") });
    connect(galleryComboBox, QOverload< int >::of(&QComboBox::currentIndexChanged), this, logDemo(tr("Gallery panel combo changed")));
    panelGallery->addSmallWidget(galleryComboBox);

    QPushButton* galleryButton = new QPushButton(tr("Button"), panelGallery);
    connect(galleryButton, &QPushButton::clicked, this, logDemo(tr("Gallery panel button clicked")));
    panelGallery->addSmallWidget(galleryButton);

    // A gallery popup viewport can host arbitrary widgets next to the tiles.
    SARibbonGalleryViewport* galleryViewport = gallery->getPopupViewPort();
    QWidget* viewportCustomWidget            = new QWidget(galleryViewport);
    QVBoxLayout* viewportLay                 = new QVBoxLayout(viewportCustomWidget);
    viewportLay->setContentsMargins(6, 6, 6, 6);
    viewportLay->addWidget(new QCheckBox(tr("Check box in the gallery popup"), viewportCustomWidget));
    QComboBox* viewportCombo = new QComboBox(viewportCustomWidget);
    viewportCombo->addItems({ tr("Popup option A"), tr("Popup option B") });
    viewportLay->addWidget(viewportCombo);
    viewportLay->addStretch();
    galleryViewport->addWidget(viewportCustomWidget, tr("Custom widgets"));

    // -------------------------------------------------------------- Widgets
    SARibbonPanel* panelWidgets = new SARibbonPanel(tr("Widgets"));
    panelWidgets->setObjectName("CategoryInsert-panelWidgets");
    categoryPage->addPanel(panelWidgets);

    QComboBox* comboBoxTest = new QComboBox(this);
    comboBoxTest->setObjectName("QComboBox test");
    for (int itemIndex = 0; itemIndex < 40; ++itemIndex) {
        comboBoxTest->addItem(QString("Item %1").arg(itemIndex + 1));
    }
    comboBoxTest->setEditable(true);
    comboBoxTest->setMinimumWidth(140);
    panelWidgets->addSmallWidget(comboBoxTest);

    QLineEdit* lineEditWidget = new QLineEdit(this);
    lineEditWidget->setObjectName("Line Edit");
    lineEditWidget->setText(tr("Line edit"));
    lineEditWidget->setMinimumWidth(120);
    panelWidgets->addSmallWidget(lineEditWidget);

    panelWidgets->addSeparator();

    QCalendarWidget* calendarWidget = new QCalendarWidget(this);
    calendarWidget->setObjectName(("calendarWidget"));
    panelWidgets->addLargeWidget(calendarWidget);
    QAction* calendarOptionAction = new QAction(this);
    calendarOptionAction->setIcon(resolveIcon(QStringLiteral("more-horizontal")));
    connect(calendarOptionAction, &QAction::triggered, this, logDemo(tr("Calendar option clicked")));
    panelWidgets->setOptionAction(calendarOptionAction);

    // ----------------------------------------------------------- Param grid
    SARibbonPanel* panelParamGrid = categoryPage->addPanel(tr("Parameter Grid"));
    panelParamGrid->setObjectName(QStringLiteral("panelParamGrid"));

    SARibbonParamGrid* paramGrid = new SARibbonParamGrid(panelParamGrid);
    paramGrid->setObjectName(QStringLiteral("paramGrid"));

    QComboBox* comboChannel = new QComboBox(paramGrid);
    comboChannel->setObjectName(QStringLiteral("paramGridChannel"));
    comboChannel->addItem(tr("CH1"));
    comboChannel->addItem(tr("CH2"));
    comboChannel->addItem(tr("CH3"));
    comboChannel->addItem(tr("CH4"));
    comboChannel->setMinimumWidth(120);
    paramGrid->addRow(tr("Channel"), comboChannel);

    QComboBox* comboWindow = new QComboBox(paramGrid);
    comboWindow->setObjectName(QStringLiteral("paramGridWindow"));
    comboWindow->addItem(tr("Rectangular"));
    comboWindow->addItem(tr("Hann"));
    comboWindow->addItem(tr("Hamming"));
    comboWindow->addItem(tr("Blackman"));
    comboWindow->setMinimumWidth(96);
    paramGrid->addRow(tr("Window"), comboWindow);

    QComboBox* comboAmplitude = new QComboBox(paramGrid);
    comboAmplitude->setObjectName(QStringLiteral("paramGridAmplitude"));
    comboAmplitude->addItem(tr("Peak"));
    comboAmplitude->addItem(tr("RMS"));
    comboAmplitude->addItem(tr("Peak-Peak"));
    comboAmplitude->setMinimumWidth(118);
    paramGrid->addRow(tr("Amplitude"), comboAmplitude);

    QDoubleSpinBox* spinResolution = new QDoubleSpinBox(paramGrid);
    spinResolution->setObjectName(QStringLiteral("paramGridResolution"));
    spinResolution->setDecimals(1);
    spinResolution->setRange(0.1, 1000.0);
    spinResolution->setSingleStep(0.1);
    spinResolution->setValue(1.0);
    spinResolution->setSuffix(tr(" Hz"));
    spinResolution->setMinimumWidth(112);
    paramGrid->addRow(tr("Resolution"), spinResolution);

    // A span row keeps a read-only hint aligned with the control column of the grid.
    QLabel* labelResolutionHint = new QLabel(paramGrid);
    labelResolutionHint->setObjectName(QStringLiteral("paramGridResolutionHint"));
    labelResolutionHint->setText(tr("Delta f = %1 Hz").arg(spinResolution->value(), 0, 'f', 1));
    paramGrid->addSpanRow(labelResolutionHint);
    connect(spinResolution, QOverload< double >::of(&QDoubleSpinBox::valueChanged), this, [ labelResolutionHint ](double hz) {
        labelResolutionHint->setText(tr("Delta f = %1 Hz").arg(hz, 0, 'f', 1));
    });

    panelParamGrid->addLargeWidget(paramGrid);
}

/**
 * \if ENGLISH
 * @brief Build the Contextual category: context category triggers and action state demos
 * @details Contextual tabs are the ribbon feature that makes a tab appear only while a document
 *          object or mode is active. The first panel triggers the two context categories created by
 *          createContextCategory1/2(); the other panels exercise the action states that a host
 *          application actually toggles: enabled/disabled, checked, hidden, single line vs wrapped
 *          text and icon-only vs text-only buttons.
 * @param page Contextual category
 * \endif
 *
 * \if CHINESE
 * @brief 构建 Contextual 分类：上下文分类触发与动作状态演示
 * @details 上下文标签页是 ribbon 的一个特性：只有当文档对象或模式处于活动状态时才出现。第一个面板用于
 *          触发 createContextCategory1/2() 创建的两个上下文分类；其余面板演示宿主程序真正会切换的动作
 *          状态：启用/禁用、勾选、隐藏、单行与换行文本，以及纯图标与纯文本按钮。
 * @param page Contextual 分类
 * \endif
 */
void MainWindow::createCategoryContextual(SARibbonCategory* categoryPage)
{
    auto logDemo = [ this ](const QString& text) {
        return [ this, text ]() {
            if (ui->textBrowser) {
                ui->textBrowser->append(text);
            }
        };
    };

    SARibbonPanel* panelContext = categoryPage->addPanel(tr("Context Category"));
    panelContext->setObjectName("CategoryContextual-panelContext");

    QAction* actionShowContext = createAction(tr("Show Context"), "context-show", "actionShowContext");
    actionShowContext->setCheckable(true);
    actionShowContext->setToolTip(tr("Show or hide the context category"));
    panelContext->addLargeAction(actionShowContext);
    connect(actionShowContext, &QAction::triggered, this, &MainWindow::onShowContextCategory);

    mActionDeleteContext = createAction(tr("Delete Context"), "context-delete", "actionDeleteContext");
    mActionDeleteContext->setToolTip(tr("Destroy the context category and its pages"));
    panelContext->addLargeAction(mActionDeleteContext);
    connect(mActionDeleteContext, &QAction::triggered, this, &MainWindow::onDeleteContextActionTriggered);

    QAction* actionContextCategory1 = createAction(tr("Context 1"), "context-banner");
    actionContextCategory1->setCheckable(true);
    actionContextCategory1->setToolTip(tr("Show the first context category"));
    panelContext->addLargeAction(actionContextCategory1);
    connect(actionContextCategory1, &QAction::triggered, this, &MainWindow::onContextCategory1ActionTriggered);

    QAction* actionContextCategory2 = createAction(tr("Context 2"), "context-banner");
    actionContextCategory2->setCheckable(true);
    actionContextCategory2->setToolTip(tr("Show the second context category"));
    panelContext->addLargeAction(actionContextCategory2);
    connect(actionContextCategory2, &QAction::triggered, this, &MainWindow::onContextCategory2ActionTriggered);

    SARibbonPanel* panelStates = categoryPage->addPanel(tr("Action State"));
    panelStates->setObjectName("CategoryContextual-panelStates");

    mActionDisable = createAction(tr("Disabled"), "disable");
    mActionDisable->setDisabled(true);
    mActionDisable->setToolTip(tr("Unlock it with the action on the right"));
    panelStates->addLargeAction(mActionDisable);
    connect(mActionDisable, &QAction::triggered, this, [ this ](bool triggered) {
        Q_UNUSED(triggered);
        mActionDisable->setDisabled(true);
    });

    mActionUnlock = createAction(tr("Unlock"), "unlock");
    mActionUnlock->setShortcut(QKeySequence(QLatin1String("Ctrl+E")));
    mActionUnlock->setShortcutContext(Qt::ApplicationShortcut);
    mActionUnlock->setToolTip(tr("Enable the disabled action (Ctrl+E)"));
    panelStates->addLargeAction(mActionUnlock);
    connect(mActionUnlock, &QAction::triggered, this, &MainWindow::onUnlockActionTriggered);

    QAction* actionHideActions = createAction(tr("Hide Actions"), "visible-false");
    actionHideActions->setCheckable(true);
    actionHideActions->setChecked(true);
    actionHideActions->setToolTip(tr("Hide/show the actions of the next panel"));
    panelStates->addLargeAction(actionHideActions);
    connect(actionHideActions, &QAction::triggered, this, &MainWindow::onActionHideActionTriggered);

    SARibbonPanel* panelText = categoryPage->addPanel(tr("Button Content"));
    panelText->setObjectName("CategoryContextual-panelText");

    QAction* actionWordWrapDemo = createAction(tr("Word\nWrap"), "word-wrap");
    actionWordWrapDemo->setToolTip(tr("Word wrapping in a large button"));
    panelText->addLargeAction(actionWordWrapDemo);
    connect(actionWordWrapDemo, &QAction::triggered, this, &MainWindow::onWordWrapDemoActionTriggered);

    QAction* actionWordWrapWithMenu = createAction(tr("Wrap\n+ Menu"), "word-wrap");
    actionWordWrapWithMenu->setMenu(new SARibbonMenu(this));
    actionWordWrapWithMenu->menu()->addAction(tr("Menu entry"));
    actionWordWrapWithMenu->setToolTip(tr("Word wrapping together with a popup menu"));
    panelText->addLargeAction(actionWordWrapWithMenu);
    connect(actionWordWrapWithMenu, &QAction::triggered, this, &MainWindow::onWordWrapWithMenuActionTriggered);

    QAction* actionIconOnly = createAction(QString(), "icon-only", "ToolButtonIconOnly");
    actionIconOnly->setToolTip(tr("Icon only button"));
    panelText->addLargeAction(actionIconOnly);
    if (SARibbonToolButton* toolButton = panelText->lastAddActionButton()) {
        toolButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    }

    QAction* actionTextOnly = createAction(tr("Text Only"), "text-only", "ToolButtonTextOnly");
    actionTextOnly->setToolTip(tr("Text only button"));
    panelText->addLargeAction(actionTextOnly);
    if (SARibbonToolButton* toolButton = panelText->lastAddActionButton()) {
        toolButton->setToolButtonStyle(Qt::ToolButtonTextOnly);
    }

    QAction* actionLongText = createAction(tr("Very long button text, with a menu and wrapping"),
                                           "long-text",
                                           "long-text");
    actionLongText->setToolTip(tr("Long text, wrapped, with an option menu"));
    panelText->addLargeAction(actionLongText);

    SARibbonPanel* panelShowHide = categoryPage->addPanel(tr("Panel Visibility"));
    panelShowHide->setObjectName("CategoryContextual-panelVisibility");

    mActionSetTextTest = createAction(tr("Set Text"), "set-text");
    mActionSetTextTest->setCheckable(true);
    mActionSetTextTest->setShortcut(QKeySequence(QLatin1String("Ctrl+D")));
    mActionSetTextTest->setShortcutContext(Qt::ApplicationShortcut);
    mActionSetTextTest->setToolTip(tr("Toggle the text of the action (Ctrl+D)"));
    panelShowHide->addLargeAction(mActionSetTextTest);
    connect(mActionSetTextTest, &QAction::toggled, this, &MainWindow::onSetTextActionToggled);

    mActionShowTest = createAction(tr("Show Panel"), "visible-true");
    mActionShowTest->setCheckable(true);
    mActionShowTest->setToolTip(tr("Show or hide the panel on the right"));
    panelShowHide->addLargeAction(mActionShowTest);

    mPanelVisbileExample = categoryPage->addPanel(tr("Toggleable Panel"));
    mPanelVisbileExample->setObjectName("CategoryContextual-panelToggleable");
    mPanelVisbileExample->addLargeAction(createAction(tr("Sample A"), "test-item", "actionToggleableA"));
    mPanelVisbileExample->addLargeAction(createAction(tr("Sample B"), "long-text", "actionToggleableB"));

    connect(mActionShowTest, &QAction::toggled, this, [ this ](bool visible) {
        mPanelVisbileExample->setVisible(!visible);
        mActionShowTest->setText(visible ? tr("Show Panel") : tr("Hide Panel"));
        ribbonBar()->repaint();
    });

    SARibbonPanel* panelHideAction = categoryPage->addPanel(tr("Hide Action"));
    panelHideAction->setObjectName("CategoryContextual-panelHideAction");

    mActionHideAction2 = createAction(tr("Toggle 1"), "test-item");
    mActionHideAction4 = createAction(tr("Toggle 2"), "test-item");
    mActionHideAction2->setCheckable(true);
    mActionHideAction2->setChecked(true);
    mActionHideAction4->setCheckable(true);
    mActionHideAction4->setChecked(true);
    mActionHideShowTextAct2 = createAction(tr("Small 1"), "menu-popup");
    mActionHideShowTextAct3 = createAction(tr("Small 2"), "delayed-popup");
    mActionHideShowTextAct4 = createAction(tr("Small 3"), "instant-popup");
    panelHideAction->addLargeAction(mActionHideAction2);
    panelHideAction->addLargeAction(mActionHideAction4);
    panelHideAction->addSmallAction(mActionHideShowTextAct2);
    panelHideAction->addSmallAction(mActionHideShowTextAct3);
    panelHideAction->addSmallAction(mActionHideShowTextAct4);
    connect(mActionHideAction2, &QAction::triggered, this, &MainWindow::onHideAction2Triggered);
    connect(mActionHideAction4, &QAction::triggered, this, &MainWindow::onHideAction4Triggered);
}

/**
 * \if ENGLISH
 * @brief Build the Typography category: font widgets and the runtime font size demo
 * @details QFontComboBox and the font tool buttons have to look right inside a ribbon panel, and
 *          they have to keep working while the ribbon changes style. This page therefore keeps the
 *          original demo but presents it as a typography group: family, style buttons, a larger /
 *          smaller pair and a panel with an intentionally big font applied to it.
 * @param page Typography category
 * \endif
 *
 * \if CHINESE
 * @brief 构建 Typography 分类：字体控件与运行时字号演示
 * @details QFontComboBox 与字体工具按钮必须能在 ribbon 面板里正常显示，并且在 ribbon 切换样式后继续
 *          工作。因此这一页保留原有演示，但按排版组的方式呈现：字族、样式按钮、放大/缩小，以及一个刻意
 *          放大字体的面板。
 * @param page Typography 分类
 * \endif
 */
void MainWindow::createCategoryTypography(SARibbonCategory* categoryPage)
{
    SARibbonPanel* panelFont = categoryPage->addPanel(tr("Font"));
    panelFont->setObjectName("CategoryTypography-panelFont");

    SARibbonButtonGroupWidget* groupFontFamily = new SARibbonButtonGroupWidget(panelFont);
    groupFontFamily->setObjectName(QStringLiteral(u"group1"));
    QLabel* labelFontSize = new QLabel(groupFontFamily);
    labelFontSize->setText(tr("Family"));
    labelFontSize->setObjectName(QStringLiteral(u"labelFontSize"));
    groupFontFamily->addWidget(labelFontSize);
    QFontComboBox* fontComboBox = new QFontComboBox(groupFontFamily);
    fontComboBox->setObjectName(QStringLiteral(u"fontComboBox"));
    connect(fontComboBox, &QFontComboBox::currentFontChanged, this, &MainWindow::onFontComWidgetCurrentFontChanged);
    groupFontFamily->setWindowTitle(tr("Font family"));
    groupFontFamily->addWidget(fontComboBox);
    QAction* actionWidgetFontFamily = panelFont->addWidget(groupFontFamily, SARibbonPanelItem::Medium);
    actionWidgetFontFamily->setObjectName(QStringLiteral("Typography.Font.FontFamily"));

    SARibbonButtonGroupWidget* groupFontTools = new SARibbonButtonGroupWidget(panelFont);
    groupFontTools->setObjectName(QStringLiteral(u"group2"));
    groupFontTools->addAction(createAction(tr("Bold"), "bold"));
    groupFontTools->addAction(createAction(tr("Italic"), "italic"));
    groupFontTools->addAction(createAction(tr("Underline"), "underline"));
    groupFontTools->addSeparator();
    groupFontTools->addAction(createAction(tr("Align Left"), "align-left"));
    groupFontTools->addAction(createAction(tr("Align Center"), "align-center"));
    groupFontTools->addAction(createAction(tr("Align Right"), "align-right"));
    groupFontTools->addAction(createAction(tr("Justify"), "align-justify"));
    groupFontTools->setWindowTitle(tr("Font tools"));
    QAction* actionWidgetFontTools = panelFont->addWidget(groupFontTools, SARibbonPanelItem::Medium);
    actionWidgetFontTools->setObjectName(QStringLiteral("Typography.Font.FontTools"));

    panelFont->addSeparator();

    QAction* actionLargerFontSize = createAction(tr("Larger"), "font-grow", "actLargerFontSize");
    panelFont->addLargeAction(actionLargerFontSize);

    QAction* actionSmallFontSize = createAction(tr("Smaller"), "font-shrink", "actSmallFontSize");
    panelFont->addLargeAction(actionSmallFontSize);

    connect(actionLargerFontSize, &QAction::triggered, this, &MainWindow::onActionFontLargerTriggered);
    connect(actionSmallFontSize, &QAction::triggered, this, &MainWindow::onActionFontSmallerTriggered);

    SARibbonPanel* panelFontSize = categoryPage->addPanel(tr("Large Font"));
    panelFontSize->setObjectName("CategoryTypography-panelLargeFont");
    QFont panelFontSetting       = font();
    panelFontSetting.setPointSize(14);
    panelFontSize->setFont(panelFontSetting);
    QAction* actionLargeFontText = createAction(tr("Larger Font Text"), "long-text", "actLargeFontText");
    actionLargeFontText->setToolTip(tr("A panel with a 14pt font applied to it"));
    panelFontSize->addLargeAction(actionLargeFontText);
}

/**
 * \if ENGLISH
 * @brief Build the More category: dynamic structure demos and window level switches
 * @details The remaining demos that do not belong to a document command: removing a panel, removing
 *          or inserting a category page at a position, detaching the ribbon from the window
 *          (application button removal), loading a QSS file or a customization XML, the 1px frame
 *          border and the DWM shadow switches, and the language switch that proves the whole UI is
 *          translatable at runtime.
 * @param page More category
 * \endif
 *
 * \if CHINESE
 * @brief 构建 More 分类：动态结构演示与窗口级开关
 * @details 其余不属于文档命令的演示：移除面板、移除/在指定位置插入分类页、解绑 ribbon 与窗口的关系
 *          （移除应用按钮）、加载 QSS 文件或自定义 XML、1px 窗口边框与 DWM 阴影开关，以及证明整个
 *          界面可以在运行时切换语言的语言切换演示。
 * @param page More 分类
 * \endif
 */
void MainWindow::createCategoryMore(SARibbonCategory* categoryPage)
{
    auto logDemo = [ this ](const QString& text) {
        return [ this, text ]() {
            if (ui->textBrowser) {
                ui->textBrowser->append(text);
            }
        };
    };

    SARibbonPanel* panelRemoveTest   = categoryPage->addPanel(tr("Remove"));
    panelRemoveTest->setObjectName("CategoryMore-panelRemove");
    SARibbonPanel* panelCategoryTest = categoryPage->addPanel(tr("Dynamic Category"));
    panelCategoryTest->setObjectName("CategoryMore-panelDynamic");

    QAction* actionRemovePanel = createAction(tr("Remove Panel"), "remove");
    QPointer< SARibbonPanel > panelCategoryTestPtr = panelCategoryTest;
    connect(actionRemovePanel, &QAction::triggered, this, [ this, categoryPage, panelCategoryTestPtr, actionRemovePanel ]() {
        if (panelCategoryTestPtr) {
            onRemovePanelActionTriggered(categoryPage, panelCategoryTestPtr);
            actionRemovePanel->setDisabled(true);
        }
    });
    panelRemoveTest->addLargeAction(actionRemovePanel);

    QAction* actionRemoveCategory = createAction(tr("Remove Category"), "remove-page");
    connect(actionRemoveCategory, &QAction::triggered, this, [ this, categoryPage, actionRemoveCategory ]() {
        onRemoveCategoryActionTriggered(categoryPage);
        actionRemoveCategory->setDisabled(true);
    });
    panelCategoryTest->addLargeAction(actionRemoveCategory);

    QAction* actionInsertPanelAt0   = createAction(tr("Insert At 0"), "insert-panel");
    QAction* actionInsertPanelAtEnd = createAction(tr("Insert At End"), "insert-panel");
    QAction* actionInsertPanelAtNeg = createAction(tr("Insert At -1"), "insert-panel");
    connect(actionInsertPanelAt0, &QAction::triggered, this, [ this, categoryPage ]() {
        onInsertPanelAtStartActionTriggered(categoryPage);
    });
    connect(actionInsertPanelAtEnd, &QAction::triggered, this, [ this, categoryPage ]() {
        onInsertPanelAtEndActionTriggered(categoryPage);
    });
    connect(actionInsertPanelAtNeg, &QAction::triggered, this, [ this, categoryPage ]() {
        onInsertPanelAtNegativeOneActionTriggered(categoryPage);
    });
    panelCategoryTest->addLargeAction(actionInsertPanelAt0);
    panelCategoryTest->addLargeAction(actionInsertPanelAtEnd);
    panelCategoryTest->addLargeAction(actionInsertPanelAtNeg);

    SARibbonPanel* panelWindow = categoryPage->addPanel(tr("Window"));
    panelWindow->setObjectName("CategoryMore-panelWindow");

    QAction* actionRemoveAppBtn = createAction(tr("Remove App Button"), "remove");
    actionRemoveAppBtn->setCheckable(true);
    actionRemoveAppBtn->setToolTip(tr("Detach the application button from the ribbon"));
    connect(actionRemoveAppBtn, &QAction::toggled, this, &MainWindow::onActionRemoveAppBtnTriggered);
    panelWindow->addLargeAction(actionRemoveAppBtn);

    QAction* actionNormalButton = createAction(tr("Normal Buttons"), "window-frame");
    actionNormalButton->setCheckable(true);
    actionNormalButton->setChecked(true);
    actionNormalButton->setToolTip(tr("Show the normal window buttons next to the caption buttons"));
    connect(actionNormalButton, &QAction::triggered, this, &MainWindow::onActionWindowFlagNormalButtonTriggered);
    panelWindow->addLargeAction(actionNormalButton);

    QAction* actionFrameBorder = createAction(tr("Frame Border"), "window-frame");
    actionFrameBorder->setCheckable(true);
    actionFrameBorder->setChecked(false);
    actionFrameBorder->setToolTip(tr("Draw a 1px border around the frameless window"));
    connect(actionFrameBorder, &QAction::triggered, this, [ this ](bool on) {
        setFrameBorderEnabled(on);
        if (on) {
            setFrameBorderColor(QColor(0x80, 0x80, 0x80));
        }
        if (ui->textBrowser) {
            ui->textBrowser->append(QString("window frame border %1").arg(on ? "on" : "off"));
        }
    });
    panelWindow->addSmallAction(actionFrameBorder);

    QAction* actionFrameShadow = createAction(tr("Frame Shadow"), "window-frame");
    actionFrameShadow->setCheckable(true);
    actionFrameShadow->setChecked(false);
    actionFrameShadow->setToolTip(tr("Ask DWM for a system shadow (Windows, non QWindowKit path)"));
    connect(actionFrameShadow, &QAction::triggered, this, [ this ](bool on) {
        setFrameShadowEnabled(on);
        if (ui->textBrowser) {
            ui->textBrowser->append(QString("window frame shadow %1").arg(on ? "on" : "off"));
        }
    });
    panelWindow->addSmallAction(actionFrameShadow);

    SARibbonPanel* panelCustomize = categoryPage->addPanel(tr("Customization"));
    panelCustomize->setObjectName("CategoryMore-panelCustomize");

    QAction* actionCustomize = createAction(tr("Customize"), "customize", "actionMoreCustomize");
    actionCustomize->setToolTip(tr("Open the ribbon customization dialog"));
    connect(actionCustomize, &QAction::triggered, this, &MainWindow::onActionCustomizeTriggered);
    panelCustomize->addLargeAction(actionCustomize);

    QAction* actionCustomizeSave = createAction(tr("Customize\nand Save"), "save-xml");
    connect(actionCustomizeSave, &QAction::triggered, this, &MainWindow::onActionCustomizeAndSaveTriggered);
    panelCustomize->addLargeAction(actionCustomizeSave);

    QAction* actionCustomizeApply = createAction(tr("Customize\nApply"), "customize-reset");
    connect(actionCustomizeApply, &QAction::triggered, this, &MainWindow::onActionCustomizeAndSaveWithApplyTriggered);
    panelCustomize->addLargeAction(actionCustomizeApply);

    QAction* actionUseQss = createAction(tr("Load QSS"), "use-qss");
    actionUseQss->setToolTip(tr("Load an application stylesheet from a file"));
    connect(actionUseQss, &QAction::triggered, this, &MainWindow::onActionUseQssTriggered);
    panelCustomize->addSmallAction(actionUseQss);

    QAction* actionLoadCustomizeXmlFile = createAction(tr("Load XML"), "load-xml");
    actionLoadCustomizeXmlFile->setToolTip(tr("Load a ribbon layout from a customization XML file"));
    connect(actionLoadCustomizeXmlFile, &QAction::triggered, this, &MainWindow::onActionLoadCustomizeXmlFileTriggered);
    panelCustomize->addSmallAction(actionLoadCustomizeXmlFile);

    SARibbonPanel* panelLanguage = categoryPage->addPanel(tr("Language"));
    panelLanguage->setObjectName("CategoryMore-panelLanguage");

    QAction* actionChangeText = createAction(tr("Show In Chinese"), "language", "actionChangeText");
    actionChangeText->setCheckable(true);
    actionChangeText->setChecked(false);
    connect(actionChangeText, &QAction::triggered, this, &MainWindow::onChangeLanguageActionTriggered);
    panelLanguage->addLargeAction(actionChangeText);
}

/**
 * \if ENGLISH
 * @brief Create the central workspace: the start page and the MDI workspace
 * @details The window has two workspaces instead of one log view:
 *          - "Start" hosts the HomePage: hero card, quick actions, a feature grid that navigates the
 *            ribbon, and the demo log console docked at the bottom (the log is where every demo
 *            command reports itself, so it is useful, not decoration).
 *          - "MDI workspace" hosts the QMdiArea, which is the same demonstration the standalone
 *            MdiAreaWindowExample used to provide: sub windows, cascade/tile, tabbed view, and the
 *            framed maximize controls that move into the ribbon corner.
 *          The log view (QTextBrowser) is declared in mainwindow.ui as the central widget; it is
 *          reparented into the start page, and setCentralWidget() then deletes the now empty .ui
 *          central widget.
 * \endif
 *
 * \if CHINESE
 * @brief 创建中央工作区：起始页 + MDI 工作区
 * @details 窗口用两个工作区取代原来的单一日志视图：
 *          - "Start" 承载 HomePage：Hero 卡片、快捷操作、可跳转 ribbon 的功能网格，以及停靠在底部
 *            的演示日志控制台（所有演示命令都会在这里报告自己，所以它是有用信息而不是装饰）。
 *          - "MDI workspace" 承载 QMdiArea，提供原先独立 MdiAreaWindowExample 的演示：子窗口、
 *            层叠/平铺、页签视图，以及最大化后移动到 ribbon 角落的自绘窗口控件。
 *          日志视图（QTextBrowser）在 mainwindow.ui 中声明为中央窗口部件，这里把它重新挂到起始页，
 *          随后 setCentralWidget() 会删除已经变空的 .ui 中央窗口部件。
 * \endif
 */
void MainWindow::createWorkspace()
{
    mWorkspaceTabs = new QTabWidget(this);
    mWorkspaceTabs->setObjectName(QStringLiteral("workspaceTabs"));
    mWorkspaceTabs->setDocumentMode(true);
    mWorkspaceTabs->setTabPosition(QTabWidget::North);
    // The tab bar draws Qt's "base" line on its first row; it stops at the last tab and is then
    // partly covered by the inspector dock, so the workspace boundary looked interrupted. The
    // example owns that boundary instead (see the workspace rule in AppTheme::sheetTemplate()).
    mWorkspaceTabs->tabBar()->setDrawBase(false);

    mHomePage = new HomePage(mWorkspaceTabs);
    mHomePage->setObjectName(QStringLiteral("homePage"));
    mHomePage->setDocumentName(tr("Untitled document"));
    if (ui->textBrowser) {
        mHomePage->setConsoleWidget(ui->textBrowser);
    }
    mWorkspaceTabs->addTab(mHomePage, tr("Start"));
    connect(mHomePage, &HomePage::commandTriggered, this, &MainWindow::onHomeCommandTriggered);

    mMdiArea = new QMdiArea(mWorkspaceTabs);
    mMdiArea->setObjectName(QStringLiteral("mdiArea"));
    mMdiArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mMdiArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    mWorkspaceTabs->addTab(mMdiArea, tr("Workspace"));

    setCentralWidget(mWorkspaceTabs);
    connect(mMdiArea, &QMdiArea::subWindowActivated, this, &MainWindow::onMdiSubWindowActivated);
}

/**
 * \if ENGLISH
 * @brief Handle a command emitted by the start page
 * @details The start page never touches the ribbon directly: it reports a command id and this slot
 *          routes it to the ribbon or to the workspace. Keeping the routing here means the page
 *          stays a pure presentation widget and the ids are the only coupling.
 * @param command Command id, see HomePage.h
 * \endif
 *
 * \if CHINESE
 * @brief 处理起始页发出的命令
 * @details 起始页从不直接操作 ribbon：它发出命令 id，由本槽转发给 ribbon 或工作区。把转发集中在这里
 *          可以让起始页保持为纯展示控件，唯一的耦合就是这些 id。
 * @param command 命令 id，见 HomePage.h
 * \endif
 */
void MainWindow::onHomeCommandTriggered(const QString& command)
{
    SARibbonBar* bar = ribbonBar();
    auto logCommand   = [ this, command ]() {
        if (ui->textBrowser) {
            ui->textBrowser->append(tr("Start page: %1").arg(command));
        }
    };

    if (command == QLatin1String("backstage")) {
        if (bar && bar->applicationButton()) {
            bar->applicationButton()->click();
        }
        return;
    }
    if (command == QLatin1String("customize")) {
        onActionCustomizeTriggered();
        return;
    }
    if (command == QLatin1String("help")) {
        onActionHelpTriggered();
        return;
    }
    if (command == QLatin1String("new")) {
        if (mWorkspaceTabs && mMdiArea) {
            mWorkspaceTabs->setCurrentWidget(mMdiArea);
            onMdiNewWindowTriggered();
        }
        return;
    }
    if (command == QLatin1String("mdi")) {
        if (mWorkspaceTabs && mMdiArea) {
            mWorkspaceTabs->setCurrentWidget(mMdiArea);
        }
        if (bar) {
            const int index = bar->categoryIndex(bar->categoryByObjectName(QStringLiteral("categoryMdi")));
            if (index >= 0) {
                bar->setCurrentIndex(index);
            }
        }
        return;
    }
    if (command == QLatin1String("theme-light") || command == QLatin1String("theme-dark")) {
        if (mActionThemeLight && mActionThemeDark) {
            if (command == QLatin1String("theme-dark")) {
                mActionThemeDark->trigger();
            } else {
                mActionThemeLight->trigger();
            }
        }
        return;
    }
    if (command == QLatin1String("toggle-mode")) {
        if (mActionThemeDark) {
            if (SA::SARibbonThemeData::isDarkTheme(ribbonTheme())) {
                if (mActionThemeLight) {
                    mActionThemeLight->trigger();
                }
            } else {
                mActionThemeDark->trigger();
            }
        }
        return;
    }
    if (command.startsWith(QLatin1String("tab:"))) {
        const int index = command.mid(4).toInt();
        if (bar && bar->categoryByIndex(index)) {
            bar->setCurrentIndex(index);
        }
        return;
    }
    if (command == QLatin1String("layout")) {
        if (bar) {
            const int index = bar->categoryIndex(bar->categoryByObjectName(QStringLiteral("categoryDesign")));
            if (index >= 0) {
                bar->setCurrentIndex(index);
            }
        }
        return;
    }
    logCommand();
}

/**
 * \if ENGLISH
 * @brief Create the MDI category: window creation, arrangement and the workspace view mode
 * \endif
 *
 * \if CHINESE
 * @brief 创建 MDI 分类：窗口创建、排列以及工作区视图模式
 * \endif
 */
void MainWindow::createCategoryMdi(SARibbonCategory* page)
{
    SARibbonPanel* panelWindows = page->addPanel(tr("Windows"));
    panelWindows->setObjectName(QStringLiteral("panelMdiWindows"));

    QAction* actNewWindow = createAction(tr("New Window"), "window-new", "actionMdiNewWindow");
    actNewWindow->setToolTip(tr("Add a document sub window to the MDI workspace"));
    connect(actNewWindow, &QAction::triggered, this, &MainWindow::onMdiNewWindowTriggered);
    panelWindows->addLargeAction(actNewWindow);

    QAction* actCloseAll = createAction(tr("Close All"), "window-close-all", "actionMdiCloseAll");
    connect(actCloseAll, &QAction::triggered, this, &MainWindow::onMdiCloseAllTriggered);
    panelWindows->addLargeAction(actCloseAll);

    SARibbonPanel* panelLayout = page->addPanel(tr("Layout"));
    panelLayout->setObjectName(QStringLiteral("panelMdiLayout"));
    QAction* actCascade = createAction(tr("Cascade"), "window-cascade", "actionMdiCascade");
    connect(actCascade, &QAction::triggered, this, &MainWindow::onMdiCascadeTriggered);
    panelLayout->addLargeAction(actCascade);

    QAction* actTile = createAction(tr("Tile"), "window-tile", "actionMdiTile");
    connect(actTile, &QAction::triggered, this, &MainWindow::onMdiTileTriggered);
    panelLayout->addLargeAction(actTile);

    SARibbonPanel* panelView = page->addPanel(tr("Workspace"));
    panelView->setObjectName(QStringLiteral("panelMdiWorkspace"));
    QCheckBox* tabbedView = new QCheckBox(tr("Tabbed view"));
    tabbedView->setObjectName(QStringLiteral("checkBoxMdiTabbedView"));
    tabbedView->setToolTip(tr("Switch the MDI area between sub window and tabbed view"));
    connect(tabbedView, &QCheckBox::toggled, this, [ this ](bool on) {
        if (mMdiArea) {
            mMdiArea->setViewMode(on ? QMdiArea::TabbedView : QMdiArea::SubWindowView);
        }
    });
    panelView->addSmallWidget(tabbedView);
}

/**
 * \if ENGLISH
 * @brief Build the panel compression demo page
 * @details Shrink the window with this page active: panels that do not fit are replaced by one large
 *          button that shows the panel icon and name. Clicking that button opens the original panel in a
 *          popup. The first panel carries a checkable action that toggles the feature at runtime.
 * \endif
 *
 * \if CHINESE
 * @brief 构建面板压缩演示页
 * @details 缩小窗口即可看到放不下的面板被压缩成显示面板图标和名称的大按钮，点击按钮以弹出窗口显示原面板。
 *          第一个面板里有一个可勾选 action，可在运行时开关该功能。
 * \endif
 */
void MainWindow::createCategoryCompression(SARibbonCategory* page)
{
    // Every demo panel carries two named commands so the collapsed button and its popup read like
    // a real tool panel instead of "Panel A / Panel B".
    auto addDemoPanel = [ this, page ](const QString& title,
                                     const QString& panelIcon,
                                     const QString& objectName,
                                     const QString& firstText,
                                     const QString& firstIcon,
                                     const QString& secondText,
                                     const QString& secondIcon) {
        SARibbonPanel* panel = page->addPanel(title);
        panel->setObjectName(objectName);
        // The compression icon falls back to the icon of the first action when it is not set.
        panel->setPanelIcon(resolveIcon(panelIcon));
        QAction* first = createAction(firstText, firstIcon, objectName + QStringLiteral("ActionA"));
        first->setToolTip(firstText);
        panel->addLargeAction(first);
        QAction* second = createAction(secondText, secondIcon, objectName + QStringLiteral("ActionB"));
        second->setToolTip(secondText);
        panel->addLargeAction(second);
        return panel;
    };

    SARibbonPanel* clipboard = addDemoPanel(tr("Clipboard"),
                                            QStringLiteral("paste"),
                                            QStringLiteral("panelCompressClipboard"),
                                            tr("Paste"),
                                            QStringLiteral("paste"),
                                            tr("Copy"),
                                            QStringLiteral("copy"));
    QAction* toggleCompression = createAction(tr("Panel Compression"),
                                              QStringLiteral("compression"),
                                              QStringLiteral("actionTogglePanelCompression"));
    toggleCompression->setCheckable(true);
    toggleCompression->setChecked(ribbonBar()->isPanelCompressionEnabled());
    toggleCompression->setToolTip(tr("Enable or disable panel compression at runtime"));
    connect(toggleCompression, &QAction::toggled, this, [ this ](bool on) {
        if (SARibbonBar* bar = ribbonBar()) {
            bar->setPanelCompressionEnabled(on);
        }
    });
    clipboard->addLargeAction(toggleCompression);

    addDemoPanel(tr("Font"),
                 QStringLiteral("bold"),
                 QStringLiteral("panelCompressFont"),
                 tr("Bold"),
                 QStringLiteral("bold"),
                 tr("Italic"),
                 QStringLiteral("italic"));
    addDemoPanel(tr("Paragraph"),
                 QStringLiteral("align-left"),
                 QStringLiteral("panelCompressParagraph"),
                 tr("Align Left"),
                 QStringLiteral("align-left"),
                 tr("Align Right"),
                 QStringLiteral("align-right"));

    // A panel with a custom widget: the popup shows the original panel, widget included.
    SARibbonPanel* editing = addDemoPanel(tr("Editing"),
                                          QStringLiteral("undo"),
                                          QStringLiteral("panelCompressEditing"),
                                          tr("Undo"),
                                          QStringLiteral("undo"),
                                          tr("Redo"),
                                          QStringLiteral("redo"));
    QComboBox* combo = new QComboBox();
    combo->addItems({ tr("Option 1"), tr("Option 2"), tr("Option 3") });
    combo->setToolTip(tr("A plain widget stays interactive inside the compressed panel popup"));
    editing->addWidget(combo, SARibbonPanelItem::Large);

    addDemoPanel(tr("View"),
                 QStringLiteral("visible-true"),
                 QStringLiteral("panelCompressView"),
                 tr("Zoom In"),
                 QStringLiteral("search"),
                 tr("Zoom Out"),
                 QStringLiteral("find"));}

/**
 * \if ENGLISH
 * @brief Add a document sub window to the MDI workspace and show the workspace tab
 * @details Every sub window is connected to onMdiSubWindowStateChanged() so the frameless
 *          helper knows about the maximize/restore controls Qt puts into the ribbon corner.
 * \endif
 *
 * \if CHINESE
 * @brief 向 MDI 工作区添加文档子窗口，并切换到工作区标签页
 * @details 每个子窗口都连接到 onMdiSubWindowStateChanged()，这样无边框框架才能知道
 *          Qt 放入 ribbon 角落的最大化/还原控件。
 * \endif
 */
void MainWindow::onMdiNewWindowTriggered()
{
    if (!mMdiArea) {
        return;
    }
    QTextEdit* editor = new QTextEdit();
    editor->setPlainText(tr("Document %1\n\n"
                            "Maximize this sub window: Qt moves its minimize/restore/close\n"
                            "controls into the ribbon bar corner, and SARibbon paints them\n"
                            "with sharp vector glyphs instead of the scaled theme parts.")
                             .arg(mMdiArea->subWindowList().size() + 1));
    QMdiSubWindow* subWindow = mMdiArea->addSubWindow(editor);
    subWindow->setAttribute(Qt::WA_DeleteOnClose);
    subWindow->setWindowTitle(tr("Document %1").arg(mMdiArea->subWindowList().size()));
    subWindow->resize(420, 300);
    subWindow->show();
    connect(subWindow, &QMdiSubWindow::windowStateChanged, this, &MainWindow::onMdiSubWindowStateChanged);
    if (mWorkspaceTabs) {
        mWorkspaceTabs->setCurrentWidget(mMdiArea);
    }
}

/**
 * \if ENGLISH
 * @brief Arrange the MDI sub windows in a cascade
 * \endif
 *
 * \if CHINESE
 * @brief 以层叠方式排列 MDI 子窗口
 * \endif
 */
void MainWindow::onMdiCascadeTriggered()
{
    if (mMdiArea) {
        mMdiArea->cascadeSubWindows();
    }
}

/**
 * \if ENGLISH
 * @brief Tile the MDI sub windows
 * \endif
 *
 * \if CHINESE
 * @brief 以平铺方式排列 MDI 子窗口
 * \endif
 */
void MainWindow::onMdiTileTriggered()
{
    if (mMdiArea) {
        mMdiArea->tileSubWindows();
    }
}

/**
 * \if ENGLISH
 * @brief Close all MDI sub windows
 * \endif
 *
 * \if CHINESE
 * @brief 关闭所有 MDI 子窗口
 * \endif
 */
void MainWindow::onMdiCloseAllTriggered()
{
    if (mMdiArea) {
        mMdiArea->closeAllSubWindows();
    }
}

/**
 * \if ENGLISH
 * @brief Register the MDI corner controls for the frameless helper after a sub window change
 * @details Maximizing a sub window makes Qt replace the menu bar corner widget, so the
 *          hit-test registration has to follow it. Both subWindowActivated and
 *          windowStateChanged are connected: closing every window while maximized and then
 *          creating a new one fires only the former.
 * \endif
 *
 * \if CHINESE
 * @brief 子窗口变化后把 MDI 角落控件注册到无边框框架
 * @details 子窗口最大化时 Qt 会替换菜单栏角落控件，命中测试注册必须跟着更新。
 *          subWindowActivated 和 windowStateChanged 都要连接：最大化状态下关闭所有窗口
 *          再新建时只会触发前者。
 * \endif
 */
void MainWindow::onMdiSubWindowActivated(QMdiSubWindow* window)
{
#if SARIBBON_USE_3RDPARTY_FRAMELESSHELPER
    if (window) {
        SARibbonBar* ribbon = ribbonBar();
        QWidget* corner     = ribbon ? ribbon->cornerWidget(Qt::TopRightCorner) : nullptr;
        if (corner && corner != mMdiCornerWidget) {
            setFramelessHitTestVisible(corner);
            mMdiCornerWidget = corner;
        }
    }
#else
    Q_UNUSED(window);
#endif
}

/**
 * \if ENGLISH
 * @brief Register the MDI corner controls for the frameless helper when a sub window is maximized
 * \endif
 *
 * \if CHINESE
 * @brief 子窗口最大化时把 MDI 角落控件注册到无边框框架
 * \endif
 */
void MainWindow::onMdiSubWindowStateChanged(Qt::WindowStates oldState, Qt::WindowStates newState)
{
    Q_UNUSED(oldState);
#if SARIBBON_USE_3RDPARTY_FRAMELESSHELPER
    if (newState.testFlag(Qt::WindowMaximized)) {
        SARibbonBar* ribbon = ribbonBar();
        QWidget* corner     = ribbon ? ribbon->cornerWidget(Qt::TopRightCorner) : nullptr;
        if (corner && corner != mMdiCornerWidget) {
            setFramelessHitTestVisible(corner);
            mMdiCornerWidget = corner;
        }
    }
#else
    Q_UNUSED(newState);
#endif
}

/**
 * \if ENGLISH
 * @brief Create context category 1
 * @details Create context-related category pages, which are usually displayed under specific conditions.
 *          Context categories are special tabs that appear when certain objects or modes are active.
 * \endif
 *
 * \if CHINESE
 * @brief 创建上下文分类1
 * @details 创建上下文相关的分类页面，这类页面通常在特定条件下才显示。
 *          上下文分类是当某些对象或模式处于活动状态时出现的特殊标签页。
 * \endif
 */
void MainWindow::createContextCategory1()
{
    SARibbonBar* currentRibbonBar = ribbonBar();
    mContextCategory              = currentRibbonBar->addContextCategory(tr("Table Tools"), QColor(), 1);

    SARibbonCategory* contextCategoryPage1 = mContextCategory->addCategoryPage(tr("Design"));
    createContextCategoryPage1(contextCategoryPage1);

    SARibbonCategory* contextCategoryPage2 = mContextCategory->addCategoryPage(tr("Layout"));
    createContextCategoryPage2(contextCategoryPage2);
}

/**
 * \if ENGLISH
 * @brief Create context category 2
 * @details Create another context tag, demonstrating the management of multiple context tags.
 * \endif
 *
 * \if CHINESE
 * @brief 创建上下文分类2
 * @details 创建另一个上下文标签，演示多个上下文标签的管理。
 * \endif
 */
void MainWindow::createContextCategory2()
{
    SARibbonBar* currentRibbonBar = ribbonBar();
    mContextCategory2             = currentRibbonBar->addContextCategory(tr("Image Tools"), QColor(), 2);
    mContextCategory2->addCategoryPage(tr("Format"));
    mContextCategory2->addCategoryPage(tr("Size"));
}

/**
 * \if ENGLISH
 * @brief Create first context category page content
 * @param categoryPage First context category page pointer
 * @details Build content for the first context category page, demonstrating the unique features of context pages.
 *          This function shows how to:
 *          - Control action visibility
 *          - Enable/disable actions dynamically
 *          - Use keyboard shortcuts in context pages
 * \endif
 *
 * \if CHINESE
 * @brief 创建第一个上下文分类页面内容
 * @param categoryPage 第一个上下文分类页面指针
 * @details 构建第一个上下文分类页面的内容，演示上下文页面的特有功能。
 *          此函数演示如何：
 *          - 控制动作可见性
 *          - 动态启用/禁用动作
 *          - 在上下文页面中使用键盘快捷键
 * \endif
 */
void MainWindow::createContextCategoryPage1(SARibbonCategory* categoryPage)
{
    SARibbonPanel* panelShowHide = categoryPage->addPanel(tr("show and hide test"));

    QAction* actionHideActions = createAction("hide action", "visible-false");
    actionHideActions->setCheckable(true);
    actionHideActions->setChecked(true);
    panelShowHide->addLargeAction(actionHideActions);
    connect(actionHideActions, &QAction::triggered, this, &MainWindow::onActionHideActionTriggered);

    mActionDisable = createAction(tr("Disable"), "enable");
    mActionDisable->setDisabled(true);
    panelShowHide->addLargeAction(mActionDisable);
    connect(mActionDisable, &QAction::triggered, this, [ this ](bool triggered) {
        Q_UNUSED(triggered);
        mActionDisable->setDisabled(true);
    });

    mActionUnlock = createAction(tr("unlock"), "unlock");
    mActionUnlock->setShortcut(QKeySequence(QLatin1String("Ctrl+E")));
    mActionUnlock->setShortcutContext(Qt::ApplicationShortcut);
    panelShowHide->addLargeAction(mActionUnlock);
    connect(mActionUnlock, &QAction::triggered, this, &MainWindow::onUnlockActionTriggered);

    QAction* actionShortText = createAction(tr("1"), "unlock");
    actionShortText->setToolTip(tr("very short string"));
    panelShowHide->addLargeAction(actionShortText);

    mActionSetTextTest = createAction("set text", "set-text");
    mActionSetTextTest->setCheckable(true);
    mActionSetTextTest->setShortcut(QKeySequence(QLatin1String("Ctrl+D")));
    mActionSetTextTest->setShortcutContext(Qt::ApplicationShortcut);
    panelShowHide->addLargeAction(mActionSetTextTest);
    connect(mActionSetTextTest, &QAction::toggled, this, &MainWindow::onSetTextActionToggled);

    mActionShowTest = createAction("show beside panel", "visible-true");

    mActionShowTest->setCheckable(true);
    panelShowHide->addLargeAction(mActionShowTest);

    mPanelVisbileExample = categoryPage->addPanel(tr("show/hide"));
    mPanelVisbileExample->addLargeAction(mActionSetTextTest);

    connect(mActionShowTest, &QAction::toggled, this, [ this ](bool visible) {
        mPanelVisbileExample->setVisible(!visible);
        if (visible) {
            mActionShowTest->setText(tr("hide beside panel"));
        } else {
            mActionShowTest->setText(tr("show beside panel"));
        }
        ribbonBar()->repaint();
    });

    SARibbonPanel* panelShowHideAction = categoryPage->addPanel(("show/hide action test"));

    mActionHideAction2 = createAction("hide action 2", "test-item");
    mActionHideAction4 = createAction("hide action 4", "test-item");
    mActionHideAction2->setCheckable(true);
    mActionHideAction2->setChecked(true);
    mActionHideAction4->setCheckable(true);
    mActionHideAction4->setChecked(true);
    mActionHideShowTextAct2 = createAction("action2", "menu-popup");
    mActionHideShowTextAct3 = createAction("action3", "delayed-popup");
    mActionHideShowTextAct4 = createAction("action4", "instant-popup");
    panelShowHideAction->addLargeAction(mActionHideAction2);
    panelShowHideAction->addLargeAction(mActionHideAction4);
    panelShowHideAction->addSmallAction(mActionHideShowTextAct2);
    panelShowHideAction->addSmallAction(mActionHideShowTextAct3);
    panelShowHideAction->addSmallAction(mActionHideShowTextAct4);
    connect(mActionHideAction2, &QAction::triggered, this, &MainWindow::onHideAction2Triggered);
    connect(mActionHideAction4, &QAction::triggered, this, &MainWindow::onHideAction4Triggered);

    SARibbonPanel* panelWidget            = categoryPage->addPanel(("widget"));
    QSpinBox* spinBoxWidget               = new QSpinBox(this);
    SARibbonCtrlContainer* ctrlContainer1 = new SARibbonCtrlContainer(panelWidget);
    ctrlContainer1->setContainerWidget(spinBoxWidget);
    ctrlContainer1->setText(tr("spinbox:"));
    ctrlContainer1->setEnableShowIcon(false);
    ctrlContainer1->setMaximumHeight(fontMetrics().lineSpacing() * 1.5);
    panelWidget->addMediumWidget(ctrlContainer1);

    QLineEdit* lineEditWidget             = new QLineEdit(this);
    SARibbonCtrlContainer* ctrlContainer2 = new SARibbonCtrlContainer(panelWidget);
    ctrlContainer2->setContainerWidget(lineEditWidget);
    ctrlContainer2->setText(tr("linedit:"));
    ctrlContainer2->setEnableShowIcon(false);
    ctrlContainer2->setMaximumHeight(fontMetrics().lineSpacing() * 1.5);
    panelWidget->addMediumWidget(ctrlContainer2);
}

/**
 * \if ENGLISH
 * @brief Create second context category page content
 * @param categoryPage Second context category page pointer
 * @details Build content for the second context category page, demonstrating special layouts and control combinations.
 *          This function shows how to:
 *          - Delete categories dynamically
 *          - Create custom panel layouts with different item sizes
 *          - Use separators in panels
 * \endif
 *
 * \if CHINESE
 * @brief 创建第二个上下文分类页面内容
 * @param categoryPage 第二个上下文分类页面指针
 * @details 构建第二个上下文分类页面的内容，展示特殊布局和控件组合。
 *          此函数演示如何：
 *          - 动态删除分类
 *          - 创建具有不同项目大小的自定义面板布局
 *          - 在面板中使用分隔符
 * \endif
 */
void MainWindow::createContextCategoryPage2(SARibbonCategory* categoryPage)
{
    SARibbonPanel* panelDeleteTest = categoryPage->addPanel(tr("Delete Page"));

    QAction* actionDeleteThisCategory = createAction("delete this category", "remove-page");
    panelDeleteTest->addLargeAction(actionDeleteThisCategory);
    connect(actionDeleteThisCategory, &QAction::triggered, this, [ this, categoryPage ]() {
        onDeleteThisCategoryActionTriggered(categoryPage);
    });

    SARibbonPanel* panelLayout = categoryPage->addPanel(tr("Mixed Row Layout"));

    panelLayout->addAction(
        createAction("Large", "layout", "@Large1"), QToolButton::InstantPopup, SARibbonPanelItem::Large
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small1"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small2"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addSeparator();
    panelLayout->addAction(
        createAction("Small", "layout", "@Small3"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small4"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small5"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small6"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addSeparator();
    panelLayout->addAction(
        createAction("Large", "layout", "@Large2"), QToolButton::InstantPopup, SARibbonPanelItem::Large
    );
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium1"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium2"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small7"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium3"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Large", "layout", "@Large3"), QToolButton::InstantPopup, SARibbonPanelItem::Large
    );
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium4"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium5"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Large", "layout", "@Large4"), QToolButton::InstantPopup, SARibbonPanelItem::Large
    );
    panelLayout->addSeparator();
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium6"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Large", "layout", "@Large5"), QToolButton::InstantPopup, SARibbonPanelItem::Large
    );
    panelLayout->addAction(
        createAction("Medium", "layout", "@Medium7"), QToolButton::InstantPopup, SARibbonPanelItem::Medium
    );
    panelLayout->addAction(
        createAction("Small", "layout", "@Small8"), QToolButton::InstantPopup, SARibbonPanelItem::Small
    );
}

/**
 * \if ENGLISH
 * @brief Create quick access toolbar
 * @details Build quick access toolbar, placing commonly used operation buttons.
 *          The quick access toolbar is located at the top of the ribbon bar and provides
 *          quick access to frequently used commands.
 * \endif
 *
 * \if CHINESE
 * @brief 创建快速访问工具栏
 * @details 构建快速访问工具栏，放置常用的操作按钮。
 *          快速访问工具栏位于Ribbon栏的顶部，提供对常用命令的快速访问。
 * \endif
 */
void MainWindow::createQuickAccessBar()
{
    SARibbonQuickAccessBar* quickAccessBar = ribbonBar()->quickAccessBar();

    // A one-click light/dark switch in the quick access bar: the most visible proof that the demo
    // follows its theme, and the entry point most reviewers look for first.
    QAction* actionAppearance = createAction(tr("Dark mode"), "theme-dark", "actionQuickAppearance");
    actionAppearance->setCheckable(true);
    actionAppearance->setToolTip(tr("Switch the whole application between the light and dark face of the theme"));
    connect(actionAppearance, &QAction::triggered, this, [ this ](bool wantDark) {
        QAction* target = wantDark ? mActionThemeDark : mActionThemeLight;
        if (target) {
            target->trigger();
        }
    });
    connect(this, &SARibbonMainWindow::ribbonThemeChanged, actionAppearance, [ actionAppearance ](SARibbonTheme theme) {
        actionAppearance->setChecked(SA::SARibbonThemeData::isDarkTheme(theme));
    });
    actionAppearance->setChecked(SA::SARibbonThemeData::isDarkTheme(ribbonTheme()));
    quickAccessBar->addAction(actionAppearance);

    QAction* actionSave = createAction("save", "file-save", "save-quickbar");
    quickAccessBar->addAction(actionSave);
    quickAccessBar->addSeparator();

    QAction* actionUndo = createAction("undo", "undo");
    actionUndo->setShortcut(QKeySequence("Ctrl+Shift+z"));
    actionUndo->setShortcutContext(Qt::ApplicationShortcut);
    quickAccessBar->addAction(actionUndo);

    QAction* actionRedo = createAction("redo", "redo");
    actionRedo->setShortcut(QKeySequence("Ctrl+z"));
    actionRedo->setShortcutContext(Qt::ApplicationShortcut);
    quickAccessBar->addAction(actionRedo);

    connect(actionUndo, &QAction::triggered, this, &MainWindow::onUndoActionTriggered);
    connect(actionRedo, &QAction::triggered, this, &MainWindow::onRedoActionTriggered);

    quickAccessBar->addSeparator();

    QMenu* menuPresentationFile1 = new QMenu("Presentation File 1", this);
    menuPresentationFile1->setIcon(resolveIcon(QStringLiteral("presentation-file")));
    for (int fileIndex = 0; fileIndex < 10; ++fileIndex) {
        menuPresentationFile1->addAction(createAction(QString("file%1 - 1").arg(fileIndex + 1), "file-new"));
    }
    quickAccessBar->addMenuAction(menuPresentationFile1->menuAction());

    QMenu* menuPresentationFile2 = new QMenu("Presentation File 2", this);
    menuPresentationFile2->setIcon(resolveIcon(QStringLiteral("presentation-file")));
    for (int fileIndex = 0; fileIndex < 10; ++fileIndex) {
        menuPresentationFile2->addAction(createAction(QString("file%1 - 2").arg(fileIndex + 1), "file-new"));
    }
    quickAccessBar->addMenuAction(menuPresentationFile2, QToolButton::MenuButtonPopup);

    QAction* actionCustomize = createAction("customize", "customize-reset", "customize2");
    quickAccessBar->addAction(actionCustomize);
    connect(actionCustomize, &QAction::triggered, this, &MainWindow::onActionCustomizeTriggered);

    QAction* actionCustomizeAndSave = createAction("customize and save", "customize");
    quickAccessBar->addAction(actionCustomizeAndSave);
    connect(actionCustomizeAndSave, &QAction::triggered, this, &MainWindow::onActionCustomizeAndSaveTriggered);

    QAction* actionCustomizeAndSaveWithApply = createAction("customize and save with apply", "customize");
    quickAccessBar->addAction(actionCustomizeAndSaveWithApply);
    connect(actionCustomizeAndSaveWithApply, &QAction::triggered, this, &MainWindow::onActionCustomizeAndSaveWithApplyTriggered);

    mSearchEditor = new QLineEdit(this);
    mSearchEditor->setMinimumWidth(150);
    mSearchEditor->setPlaceholderText("Search");
    quickAccessBar->addWidget(mSearchEditor);
    connect(mSearchEditor, &QLineEdit::editingFinished, this, &MainWindow::onSearchEditorEditingFinished);
}

/**
 * \if ENGLISH
 * @brief Create right button group
 * @details RightButtonGroup is a toolbar on the right side of the ribbonbar where you can place some shortcut icons.
 *          This is useful for placing help buttons, settings, and other frequently accessed commands.
 * \endif
 *
 * \if CHINESE
 * @brief 创建右侧按钮组
 * @details RightButtonGroup是在Ribbon栏右边的工具栏，可以放置一些快捷图标。
 *          这对于放置帮助按钮、设置和其他经常访问的命令非常有用。
 * \endif
 */
void MainWindow::createRightButtonGroup()
{
    SARibbonBar* currentRibbonBar = ribbonBar();
    if (!currentRibbonBar) {
        return;
    }
    SARibbonButtonGroupWidget* rightBar = currentRibbonBar->rightButtonGroup();
    // 右侧栏和系统按钮栏各有一个 help 命令，objectName 必须唯一，
    // 否则动作管理器按 key 注册时会报重复 key
    QAction* actionHelp                 = createAction(tr("help"), "help", "actionHelpRightButtonGroup");
    mActionVisibleAll                   = createAction(tr("Visible"), "visible-true");
    mActionVisibleAll->setCheckable(true);
    mActionVisibleAll->setChecked(true);
    connect(actionHelp, &QAction::triggered, this, &MainWindow::onActionHelpTriggered);
    connect(mActionVisibleAll, &QAction::triggered, this, &MainWindow::onActionVisibleAllTriggered);
    rightBar->addAction(actionHelp);
    rightBar->addAction(mActionVisibleAll);
}

/**
 * \if ENGLISH
 * @brief Create window button group bar
 * @details Add custom tool buttons next to system window buttons (minimize, maximize, close).
 *          This allows you to add custom buttons to the title bar area.
 * \endif
 *
 * \if CHINESE
 * @brief 创建窗口按钮组栏
 * @details 在系统窗口按钮（最小化、最大化、关闭）旁边添加自定义工具按钮。
 *          这允许您在标题栏区域添加自定义按钮。
 * \endif
 */
void MainWindow::createWindowButtonGroupBar()
{
    SARibbonSystemButtonBar* windowButtonBar = this->windowButtonBar();
    if (!windowButtonBar) {
        return;
    }
    QAction* actionLogin = new QAction(resolveIcon(QStringLiteral("login")), tr("Login"), this);
    QAction* actionHelp  = createAction(tr("help"), "help", "actionHelpWindowButtonBar");
    connect(actionLogin, &QAction::triggered, this, &MainWindow::onLoginActionTriggered);
    connect(actionHelp, &QAction::triggered, this, &MainWindow::onActionHelpTriggered);
    windowButtonBar->addAction(actionLogin);
    windowButtonBar->addAction(actionHelp);
}

/**
 * \if ENGLISH
 * @brief Create ActionsManager
 * @details Create ActionsManager to manage actions and customize SARibbonBar.
 *          The ActionsManager is essential for:
 *          - Managing all actions in the application
 *          - Enabling ribbon customization features
 *          - Categorizing actions for the customize dialog
 * \endif
 *
 * \if CHINESE
 * @brief 创建动作管理器
 * @details 创建ActionsManager来管理动作并自定义SARibbonBar。
 *          ActionsManager对于以下功能至关重要：
 *          - 管理应用程序中的所有动作
 *          - 启用Ribbon自定义功能
 *          - 为自定义对话框分类动作
 * \endif
 */
void MainWindow::createActionsManager()
{
    createOtherActions();
    mTagForActionText = SARibbonActionsManager::UserDefineActionTag + 1;
    mTagForActionIcon = SARibbonActionsManager::UserDefineActionTag + 2;

    mActionsManager = new SARibbonActionsManager(ribbonBar());

    mActionsManager->registeAction(mOtherAction1, SARibbonActionsManager::CommonlyUsedActionTag);
    mActionsManager->registeAction(mOtherAction3, SARibbonActionsManager::CommonlyUsedActionTag);
    mActionsManager->registeAction(mOtherAction5, SARibbonActionsManager::CommonlyUsedActionTag);
    mActionsManager->registeAction(mOtherActionIcon1, SARibbonActionsManager::CommonlyUsedActionTag);

    mActionsManager->registeAction(mOtherAction1, mTagForActionText);
    mActionsManager->registeAction(mOtherAction2, mTagForActionText);
    mActionsManager->registeAction(mOtherAction3, mTagForActionText);
    mActionsManager->registeAction(mOtherAction4, mTagForActionText);
    mActionsManager->registeAction(mOtherAction5, mTagForActionText);

    mActionsManager->registeAction(mOtherActionIcon1, mTagForActionIcon);

    // 快速访问栏的动作允许自定义（issue #67）：注册进动作管理器，
    // 使自定义对话框的"快速访问栏"视图可检索并增删移这些动作
    // （createQuickAccessBar 先于本函数执行，此处从快速访问栏遍历注册）
    if (SARibbonQuickAccessBar* quickAccessBar = ribbonBar()->quickAccessBar()) {
        const QList< QAction* > quickActions = quickAccessBar->actions();
        for (QAction* act : quickActions) {
            if (!act->isSeparator()) {
                SARibbonCustomizeData::setCanCustomize(act);
                mActionsManager->registeAction(act, SARibbonActionsManager::CommonlyUsedActionTag);
            }
        }
    }

    mActionsManager->setTagName(SARibbonActionsManager::CommonlyUsedActionTag, tr("in common use"));
    mActionsManager->setTagName(mTagForActionText, tr("no icon action"));
    mActionsManager->setTagName(mTagForActionIcon, tr("have icon action"));
}

/**
 * \if ENGLISH
 * @brief Create an action with text, icon, and object name
 * @param text Action text
 * @param iconPath Icon path
 * @param objName Object name
 * @return Created action pointer
 * @details This is a helper function to create QAction objects with consistent settings.
 *          The object name is important for action management and customization.
 * \endif
 *
 * \if CHINESE
 * @brief 创建带有文本、图标和对象名称的动作
 * @param text 动作文本
 * @param iconPath 图标路径
 * @param objName 对象名称
 * @return 创建的动作指针
 * @details 这是一个辅助函数，用于创建具有一致设置的QAction对象。
 *          对象名称对于动作管理和自定义非常重要。
 * \endif
 */
QAction* MainWindow::createAction(const QString& text, const QString& iconPath, const QString& objName)
{
    QAction* newAction = new QAction(this);
    newAction->setText(text);
    newAction->setIcon(MainWindow::resolveIcon(iconPath));
    newAction->setObjectName(objName);
    newAction->setProperty("_sa_icon_name", iconPath);
    return newAction;
}

/**
 * \if ENGLISH
 * @brief Create an action with text and icon (overloaded version)
 * @param text Action text
 * @param iconPath Icon path
 * @return Created action pointer
 * @details This overloaded version auto-generates an object name based on the text.
 * \endif
 *
 * \if CHINESE
 * @brief 创建带有文本和图标的动作（重载版本）
 * @param text 动作文本
 * @param iconPath 图标路径
 * @return 创建的动作指针
 * @details 此重载版本根据文本自动生成对象名称。
 * \endif
 */
QAction* MainWindow::createAction(const QString& text, const QString& iconPath)
{
    QAction* newAction = new QAction(this);
    newAction->setText(text);
    newAction->setIcon(MainWindow::resolveIcon(iconPath));
    newAction->setObjectName(text);
    newAction->setProperty("_sa_icon_name", iconPath);
    return newAction;
}

/**
 * \if ENGLISH
 * @brief Resolve an icon reference into a theme-aware QIcon
 * @details The example names its icons instead of storing resource paths: "file-save" resolves to
 *          `:/icons/light/file-save.svg` or `:/icons/dark/file-save.svg` depending on the active
 *          mode, and "tile-docx" resolves through the gallery set. Keeping the lookup in one place
 *          means the whole ribbon follows a theme switch without a second icon set in the sources.
 *          A reference that still looks like a resource path is passed through unchanged, so
 *          callers may mix names and plain files.
 * @param reference Icon name or resource path
 * @return The themed icon, or a null icon when the name does not exist
 * \endif
 *
 * \if CHINESE
 * @brief 把图标引用解析成跟随主题的 QIcon
 * @details 示例使用图标名而不是资源路径："file-save" 会按当前模式解析成
 *          `:/icons/light/file-save.svg` 或 `:/icons/dark/file-save.svg`，"tile-docx" 走 gallery
 *          图标集。把解析集中在一处，切换主题时整个 ribbon 都会跟随，而不需要在源码里维护第二套图标。
 *          仍然形如资源路径的引用会原样透传，因此调用方可以混用图标名和普通文件。
 * @param reference 图标名或资源路径
 * @return 跟随主题的图标；名字不存在时返回空图标
 * \endif
 */
QIcon MainWindow::resolveIcon(const QString& reference)
{
    if (reference.isEmpty()) {
        return QIcon();
    }
    if (reference.startsWith(QLatin1String(":/")) || reference.contains(QLatin1Char('/'))) {
        return QIcon(reference);
    }
    if (reference.startsWith(QLatin1String("tile-"))) {
        return AppIcons::galleryIcon(reference);
    }
    return AppIcons::icon(reference);
}

/**
 * \if ENGLISH
 * @brief Test the checkable function in menu button popup mode
 * @param checked Whether the button is checked
 * \endif
 *
 * \if CHINESE
 * @brief 测试菜单按钮弹出模式下的可检查功能
 * @param checked 是否选中
 * \endif
 */
void MainWindow::onMenuButtonPopupCheckableTest(bool checked)
{
    ui->textBrowser->append(QString("MenuButtonPopupCheckableTest : %1").arg(checked));
}

/**
 * \if ENGLISH
 * @brief Test the checkable function in instant popup mode
 * @param checked Whether the button is checked
 * \endif
 *
 * \if CHINESE
 * @brief 测试即时弹出模式下的可检查功能
 * @param checked 是否选中
 * \endif
 */
void MainWindow::onInstantPopupCheckableTest(bool checked)
{
    ui->textBrowser->append(QString("InstantPopupCheckableTest : %1").arg(checked));
}

/**
 * \if ENGLISH
 * @brief Test the checkable function in delayed popup mode
 * @param checked Whether the button is checked
 * \endif
 *
 * \if CHINESE
 * @brief 测试延迟弹出模式下的可检查功能
 * @param checked 是否选中
 * \endif
 */
void MainWindow::onDelayedPopupCheckableTest(bool checked)
{
    ui->textBrowser->append(QString("DelayedPopupCheckableTest : %1").arg(checked));
}

/**
 * \if ENGLISH
 * @brief Handle trigger events for checkable actions in menu button popup mode
 * @param checked Whether the button is checked
 * \endif
 *
 * \if CHINESE
 * @brief 处理菜单按钮弹出模式下可检查动作的触发事件
 * @param checked 是否选中
 * \endif
 */
void MainWindow::onMenuButtonPopupCheckabletriggered(bool checked)
{
    ui->textBrowser->append(QString("MenuButtonPopupCheckabletriggered : %1").arg(checked));
}

/**
 * \if ENGLISH
 * @brief Handle trigger events for checkable actions in instant popup mode
 * @param checked Whether the button is checked
 * \endif
 *
 * \if CHINESE
 * @brief 处理即时弹出模式下可检查动作的触发事件
 * @param checked 是否选中
 * \endif
 */
void MainWindow::onInstantPopupCheckabletriggered(bool checked)
{
    ui->textBrowser->append(QString("InstantPopupCheckabletriggered : %1").arg(checked));
}

/**
 * \if ENGLISH
 * @brief Handle trigger events for checkable actions in delayed popup mode
 * @param checked Whether the button is checked
 * @details This also demonstrates how to use SARibbonToolButton::setPopupMode(QToolButton::DelayedPopup)
 *          to set the menu pop-up method to delayed pop-up.
 * \endif
 *
 * \if CHINESE
 * @brief 处理延迟弹出模式下可检查动作的触发事件
 * @param checked 是否选中
 * @details 这也演示了如何使用SARibbonToolButton::setPopupMode(QToolButton::DelayedPopup)
 *          方法设置菜单弹出方式为延迟弹出。
 * \endif
 */
void MainWindow::onDelayedPopupCheckabletriggered(bool checked)
{
    Q_UNUSED(checked);
    ui->textBrowser->append(tr("The SARibbonToolButton::setPopupMode(QToolButton::DelayedPopup) method "
                               "can be used to set the menu pop-up method to delayed pop-up. "
                               "This also demonstrates manually setting text wrapping"));
}

/**
 * \if ENGLISH
 * @brief Toggle layout direction between RTL and LTR
 * @details Switches the application layout direction between Right-to-Left and Left-to-Right.
 *          This demonstrates RTL support in the SARibbon library.
 * \endif
 *
 * \if CHINESE
 * @brief 切换布局方向（RTL/LTR）
 * @details 在从右到左（RTL）和从左到右（LTR）布局方向之间切换应用程序布局。
 *          这演示了SARibbon库中的RTL支持。
 * \endif
 */
void MainWindow::onTriggeredLayoutDirection()
{
    if (qApp->layoutDirection() == Qt::LeftToRight) {
        qApp->setLayoutDirection(Qt::RightToLeft);
        ui->textBrowser->append(tr("Layout direction changed to RTL (Right-to-Left)"));
        if (mActionToggleRTL) {
            mActionToggleRTL->setText(tr("Switch to LTR"));
        }
    } else {
        qApp->setLayoutDirection(Qt::LeftToRight);
        ui->textBrowser->append(tr("Layout direction changed to LTR (Left-to-Right)"));
        if (mActionToggleRTL) {
            mActionToggleRTL->setText(tr("Switch to RTL"));
        }
    }
    updateGeometry();
}

/**
 * \if ENGLISH
 * @brief Set ribbon alignment to left
 * @details Sets the ribbon alignment to left-aligned mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon左对齐
 * @details 将Ribbon对齐方式设置为左对齐模式。
 * \endif
 */
void MainWindow::onSetAlignmentLeft()
{
    ribbonBar()->setRibbonAlignment(SARibbonAlignment::AlignLeft);
    ui->textBrowser->append(tr("Ribbon alignment set to Left"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon alignment to center
 * @details Sets the ribbon alignment to center-aligned mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon居中对齐
 * @details 将Ribbon对齐方式设置为居中对齐模式。
 * \endif
 */
void MainWindow::onSetAlignmentCenter()
{
    ribbonBar()->setRibbonAlignment(SARibbonAlignment::AlignCenter);
    ui->textBrowser->append(tr("Ribbon alignment set to Center"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon alignment to right
 * @details Sets the ribbon alignment to right-aligned mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon右对齐
 * @details 将Ribbon对齐方式设置为右对齐模式。
 * \endif
 */
void MainWindow::onSetAlignmentRight()
{
    ribbonBar()->setRibbonAlignment(SARibbonAlignment::AlignRight);
    ui->textBrowser->append(tr("Ribbon alignment set to Right"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon style to Loose Three Row
 * @details Sets the ribbon style to Loose Three Row mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon样式为宽松三行
 * @details 将Ribbon样式设置为宽松三行模式。
 * \endif
 */
void MainWindow::onSetStyleLooseThreeRow()
{
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleLooseThreeRow);
    ui->textBrowser->append(tr("Ribbon style set to Loose Three Row"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon style to Loose Two Row
 * @details Sets the ribbon style to Loose Two Row mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon样式为宽松两行
 * @details 将Ribbon样式设置为宽松两行模式。
 * \endif
 */
void MainWindow::onSetStyleLooseTwoRow()
{
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleLooseTwoRow);
    ui->textBrowser->append(tr("Ribbon style set to Loose Two Row"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon style to Compact Three Row
 * @details Sets the ribbon style to Compact Three Row mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon样式为紧凑三行
 * @details 将Ribbon样式设置为紧凑三行模式。
 * \endif
 */
void MainWindow::onSetStyleCompactThreeRow()
{
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleCompactThreeRow);
    ui->textBrowser->append(tr("Ribbon style set to Compact Three Row"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon style to Compact Two Row
 * @details Sets the ribbon style to Compact Two Row mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon样式为紧凑两行
 * @details 将Ribbon样式设置为紧凑两行模式。
 * \endif
 */
void MainWindow::onSetStyleCompactTwoRow()
{
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleCompactTwoRow);
    ui->textBrowser->append(tr("Ribbon style set to Compact Two Row"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon style to Loose Single Row
 * @details Sets the ribbon style to Loose Single Row mode, which is an ultra-compact single-row layout
 *          with icon-right-text display, no panel titles, and no gallery scroll buttons.
 *          This mimics the Outlook 2025/OneNote 2025 ribbon interface.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon样式为宽松单行
 * @details 将Ribbon样式设置为宽松单行模式，这是一种超紧凑的单行布局，
 *          图标在左文字在右显示，无面板标题，无图库滚动按钮。
 *          模仿Outlook 2025/OneNote 2025功能区界面。
 * \endif
 */
void MainWindow::onSetStyleLooseSingleRow()
{
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleLooseSingleRow);
    ui->textBrowser->append(tr("Ribbon style set to Loose Single Row"));
}

/**
 * \if ENGLISH
 * @brief Set ribbon style to Compact Single Row
 * @details Sets the ribbon style to Compact Single Row mode, which is an ultra-compact single-row layout
 *          with icon-right-text display, no panel titles, and no gallery scroll buttons.
 *          This mimics the Outlook 2025/OneNote 2025 ribbon interface in compact mode.
 * \endif
 *
 * \if CHINESE
 * @brief 设置Ribbon样式为紧凑单行
 * @details 将Ribbon样式设置为紧凑单行模式，这是一种超紧凑的单行布局，
 *          图标在左文字在右显示，无面板标题，无图库滚动按钮。
 *          模仿紧凑模式下的Outlook 2025/OneNote 2025功能区界面。
 * \endif
 */
void MainWindow::onSetStyleCompactSingleRow()
{
    ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleCompactSingleRow);
    ui->textBrowser->append(tr("Ribbon style set to Compact Single Row"));
}
