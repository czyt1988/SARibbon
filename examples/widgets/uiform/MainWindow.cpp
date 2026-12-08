#include "MainWindow.h"
#include "./ui_MainWindow.h"

#include "SARibbonGallery.h"
#include "SARibbonThemeManager.h"

#include <QActionGroup>
#include <QComboBox>
#include <QFont>
#include <QIcon>
#include <QLayout>
#include <QMessageBox>
#include <QSpinBox>
#include <QStatusBar>
#include <QStringList>
#include <QTabWidget>
#include <QTextEdit>

/**
 * \if ENGLISH
 * @brief Builds the whole window from MainWindow.ui
 *
 * The form itself declares the ribbon bar, both categories, all eight panels, the
 * two small widgets and every QAction (with icon, shortcut and checkable flag).
 * The code below only performs the steps a .ui file cannot express: registering
 * the designed containers with the ribbon, giving panels their titles, choosing
 * the size of each action inside a panel, and creating the gallery.
 * \endif
 *
 * \if CHINESE
 * @brief 完全由 MainWindow.ui 构建整个窗口
 *
 * 表单本身声明了 ribbon bar、两个 category、八个 panel、两个小控件以及所有 QAction
 * （含图标、快捷键、checkable 标志）。下面的代码只做 .ui 无法表达的事情：把设计好的
 * 容器注册进 ribbon、给 panel 设置标题、决定 action 在 panel 中的大小、以及创建 gallery。
 * \endif
 */
MainWindow::MainWindow(QWidget* parent) : SARibbonMainWindow(parent), ui(new Ui::MainWindow)
{
    //! The form is the single source of truth for the structure: setupUi() creates the
    //! promoted SARibbonBar (with its categories and panels) and all QActions.
    //! 表单是结构的唯一来源：setupUi() 创建提升后的 SARibbonBar（连同 category、panel）以及所有 QAction。
    ui->setupUi(this);

    //! The ribbon is declared inside the form as the first widget of the central layout,
    //! which keeps the form preview readable and keeps uic from treating it as the central
    //! widget (uic makes any plain QMainWindow child the central widget and deletes the
    //! previous one). Detach it from that layout, then hand it to setRibbonBar(), which
    //! moves it into the QMainWindow menu slot and performs all SARibbonMainWindow wiring
    //! (window buttons, frameless hit test, theme).
    //! 表单把 ribbon 放在 central layout 的第一项，因此 uic 不会把它当作 central widget（uic 会把
    //! QMainWindow 的普通子控件当作 central widget 并销毁上一个）。先脱离该布局，再交给
    //! setRibbonBar() 放入窗口菜单槽并完成 ribbon 窗口相关配置。
    //! 如果 .ui 里还残留 QMenuBar，setupUi() 会创建它，setRibbonBar() 会连同旧的 ribbon 一起替换掉。
    if (QLayout* centralLayout = ui->centralWidget->layout()) {
        centralLayout->removeWidget(ui->ribbonBar);
    }
    setRibbonBar(ui->ribbonBar);

    //! SARibbonMainWindow applied the theme to the ribbon bar it created in its constructor.
    //! Re-apply it so the form-declared bar also gets the theme's tab indicator and baseline.
    //! 构造函数里的主题作用在它自己创建的 ribbon 上；重新应用一次，让表单声明的 ribbon 也获得
    //! 主题的标签指示器与基线颜色。
    SA::applyRibbonTheme(this, ribbonBar(), ribbonTheme());

    // ---- Step 1: register the categories declared in the form ----------------
    // A designer adds a tab by dropping another promoted SARibbonCategory widget
    // inside ribbonBar; the code registers it here with one call.
    // 设计器在 ribbonBar 内放入新的 SARibbonCategory 即可增加标签页，代码用一次调用完成注册。
    ribbonBar()->addCategoryPage(ui->categoryHome);
    ribbonBar()->addCategoryPage(ui->categoryInsert);

    // ---- Step 2: register the panels declared in the form --------------------
    // Panels are only QWidget children until they are added to the category;
    // the order of these calls is the visual order inside the category.
    // panel 在被加入 category 之前只是普通子控件，下面调用的顺序就是面板的显示顺序。
    ui->categoryHome->addPanel(ui->panelFile);
    ui->categoryHome->addPanel(ui->panelClipboard);
    ui->categoryHome->addPanel(ui->panelFont);
    ui->categoryHome->addPanel(ui->panelParagraph);
    ui->categoryHome->addPanel(ui->panelGallery);
    ui->categoryHome->addPanel(ui->panelHelp);
    ui->categoryInsert->addPanel(ui->panelTable);
    ui->categoryInsert->addPanel(ui->panelInsertObjects);

    // ---- Step 3: panel titles and action placement ---------------------------
    // The title of a panel is not stored in the .ui (it is a panel property), and
    // the size of an action (large/medium/small) is a placement decision made in
    // code via addLargeAction() / addMediumAction() / addSmallAction().
    // panel 标题不在 .ui 中（它属于 panel 自身属性），action 的大小（大/中/小）
    // 属于代码侧的放置决定，由 addLargeAction()/addMediumAction()/addSmallAction() 指定。
    ui->panelFile->setPanelName(tr("File"));
    ui->panelFile->addLargeAction(ui->actionNew);
    ui->panelFile->addLargeAction(ui->actionOpen);
    ui->panelFile->addLargeAction(ui->actionSave);
    ui->panelFile->addSmallAction(ui->actionSaveAs);
    ui->panelFile->addSmallAction(ui->actionPrint);

    ui->panelClipboard->setPanelName(tr("Clipboard"));
    ui->panelClipboard->addLargeAction(ui->actionPaste);
    ui->panelClipboard->addMediumAction(ui->actionCut);
    ui->panelClipboard->addMediumAction(ui->actionCopy);
    ui->panelClipboard->addSmallAction(ui->actionFormatPainter);

    ui->panelFont->setPanelName(tr("Font"));
    // The two widgets below were declared inside panelFont in the .ui file.
    // 下面两个控件是在 .ui 的 panelFont 里声明的。
    ui->panelFont->addSmallWidget(ui->comboFontFamily);
    ui->panelFont->addSmallWidget(ui->spinFontSize);
    ui->panelFont->addLargeAction(ui->actionBold);
    ui->panelFont->addSmallAction(ui->actionItalic);
    ui->panelFont->addSmallAction(ui->actionUnderline);

    ui->panelParagraph->setPanelName(tr("Paragraph"));
    ui->panelParagraph->addLargeAction(ui->actionBulletList);
    ui->panelParagraph->addMediumAction(ui->actionAlignLeft);
    ui->panelParagraph->addSmallAction(ui->actionAlignCenter);
    ui->panelParagraph->addSmallAction(ui->actionAlignRight);

    ui->panelGallery->setPanelName(tr("Quick Styles"));

    ui->panelHelp->setPanelName(tr("Help"));
    ui->panelHelp->addLargeAction(ui->actionAbout);

    ui->panelTable->setPanelName(tr("Table"));
    ui->panelTable->addLargeAction(ui->actionInsertTable);
    ui->panelTable->addMediumAction(ui->actionMergeCells);
    ui->panelTable->addSmallAction(ui->actionInsertRow);

    ui->panelInsertObjects->setPanelName(tr("Illustrations"));
    ui->panelInsertObjects->addLargeAction(ui->actionInsertPicture);
    ui->panelInsertObjects->addLargeAction(ui->actionInsertChart);
    ui->panelInsertObjects->addMediumAction(ui->actionInsertLink);

    // ---- Step 4: code-only content ------------------------------------------
    setupGallery();

    // Keep the three alignment actions mutually exclusive; this is command
    // semantics (QActionGroup), not something a .ui form can express for actions.
    // 三个对齐 action 互斥属于命令语义（QActionGroup），.ui 表单无法表达。
    QActionGroup* alignGroup = new QActionGroup(this);
    alignGroup->setExclusive(true);
    alignGroup->addAction(ui->actionAlignLeft);
    alignGroup->addAction(ui->actionAlignCenter);
    alignGroup->addAction(ui->actionAlignRight);
    ui->actionAlignLeft->setChecked(true);

    setupConnections();

    // Window title, icon and size come from the form; only the initial document
    // content is written here.
    // 窗口标题、图标、尺寸都来自表单，这里只写入初始文档内容。
    ui->textEdit->setHtml(tr("<h2>Building a ribbon from a Qt Designer form</h2>"
                             "<p>Every tab, panel and button of this window is declared in "
                             "<b>MainWindow.ui</b>. The ribbon is a promoted <b>SARibbonBar</b>, the tabs are "
                             "promoted <b>SARibbonCategory</b> widgets and the groups are promoted "
                             "<b>SARibbonPanel</b> widgets.</p>"
                             "<p>Click any ribbon button, switch tabs, change the font controls or pick a "
                             "gallery item &mdash; each action is logged below and in the status bar.</p>"
                             "<p>Open the <b>How to edit this form</b> tab for the designer workflow.</p>"));
    ui->statusBar->showMessage(tr("Ribbon built from MainWindow.ui"));
}

MainWindow::~MainWindow()
{
    delete ui;
}

/**
 * \if ENGLISH
 * @brief Builds the gallery that the form cannot declare
 *
 * The gallery is created in code because its items are generated at runtime. It is
 * added to the panelGallery panel that the form declares, and the selection is
 * appended to the document page.
 * \endif
 *
 * \if CHINESE
 * @brief 创建表单无法声明的 gallery
 *
 * gallery 的条目是运行时生成的，因此在代码里创建；它被加入表单声明的 panelGallery，
 * 选中条目会追加到文档页。
 * \endif
 */
void MainWindow::setupGallery()
{
    SARibbonGallery* gallery = ui->panelGallery->addGallery();

    QList< QAction* > themeActions;
    const QStringList themeNames = { tr("Azure"), tr("Amber"), tr("Emerald"), tr("Violet") };
    for (int i = 0; i < themeNames.size(); ++i) {
        QAction* action = new QAction(QIcon(QStringLiteral(":/uiform/icon/gallery-item%1.svg").arg(i + 1)),
                                      themeNames.at(i),
                                      this);
        action->setObjectName(QStringLiteral("galleryTheme%1").arg(i + 1));
        themeActions.append(action);
    }
    SARibbonGalleryGroup* themeGroup = gallery->addCategoryActions(tr("Themes"), themeActions);
    themeGroup->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithWordWrapText);
    themeGroup->setGridMinimumWidth(72);

    QList< QAction* > styleActions;
    const QStringList styleNames = { tr("Heading"), tr("Centered"), tr("Quote"), tr("Code") };
    for (int i = 0; i < styleNames.size(); ++i) {
        QAction* action = new QAction(QIcon(QStringLiteral(":/uiform/icon/gallery-item%1.svg").arg(i + 5)),
                                      styleNames.at(i),
                                      this);
        action->setObjectName(QStringLiteral("galleryStyle%1").arg(i + 1));
        styleActions.append(action);
    }
    SARibbonGalleryGroup* styleGroup = gallery->addCategoryActions(tr("Styles"), styleActions);
    styleGroup->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithWordWrapText);
    styleGroup->setGridMinimumWidth(72);

    gallery->setCurrentViewGroup(themeGroup);
    connect(gallery, &SARibbonGallery::triggered, this, &MainWindow::onGalleryTriggered);
}

/**
 * \if ENGLISH
 * @brief Connects the form actions and the two form widgets
 * \endif
 *
 * \if CHINESE
 * @brief 关联表单 action 与两个表单控件
 * \endif
 */
void MainWindow::setupConnections()
{
    const QList< QAction* > ribbonActions = { ui->actionNew,        ui->actionOpen,
                                              ui->actionSave,       ui->actionSaveAs,
                                              ui->actionPrint,      ui->actionCut,
                                              ui->actionCopy,       ui->actionPaste,
                                              ui->actionFormatPainter,
                                              ui->actionBold,       ui->actionItalic,
                                              ui->actionUnderline,  ui->actionAlignLeft,
                                              ui->actionAlignCenter, ui->actionAlignRight,
                                              ui->actionBulletList, ui->actionInsertTable,
                                              ui->actionMergeCells, ui->actionInsertRow,
                                              ui->actionInsertPicture,
                                              ui->actionInsertChart,
                                              ui->actionInsertLink, ui->actionAbout };
    for (QAction* action : ribbonActions) {
        connect(action, &QAction::triggered, this, &MainWindow::onActionTriggered);
    }

    connect(ui->comboFontFamily, &QComboBox::currentTextChanged, this, [ this ](const QString& family) {
        if (family.isEmpty()) {
            return;
        }
        ui->textEdit->setFontFamily(family);
        ui->statusBar->showMessage(tr("Font family: %1").arg(family), 3000);
    });

    // QOverload is the portable spelling for both Qt 5.12 and Qt 6 here.
    connect(ui->spinFontSize, QOverload< int >::of(&QSpinBox::valueChanged), this, [ this ](int size) {
        ui->textEdit->setFontPointSize(size);
        ui->statusBar->showMessage(tr("Font size: %1 pt").arg(size), 3000);
    });

    connect(ui->tabWidget, &QTabWidget::currentChanged, this, [ this ](int index) {
        ui->statusBar->showMessage(tr("Page: %1").arg(ui->tabWidget->tabText(index)), 3000);
    });
}

/**
 * \if ENGLISH
 * @brief Handles every triggered() sent by the actions declared in the .ui file
 *
 * The sender is used to identify the command; objectName is the stable identity
 * that the .ui file assigned, and it is what this example logs.
 * \endif
 *
 * \if CHINESE
 * @brief 处理 .ui 中声明的 action 发出的 triggered() 信号
 *
 * 通过 sender() 识别命令；objectName 是 .ui 分配的稳定标识，示例把它写进日志。
 * \endif
 */
void MainWindow::onActionTriggered()
{
    QAction* action = qobject_cast< QAction* >(sender());
    if (nullptr == action) {
        return;
    }

    if (action == ui->actionNew) {
        ui->textEdit->clear();
    } else if (action == ui->actionBold) {
        ui->textEdit->setFontWeight(action->isChecked() ? QFont::Bold : QFont::Normal);
    } else if (action == ui->actionItalic) {
        ui->textEdit->setFontItalic(action->isChecked());
    } else if (action == ui->actionUnderline) {
        ui->textEdit->setFontUnderline(action->isChecked());
    } else if (action == ui->actionAlignLeft) {
        ui->textEdit->setAlignment(Qt::AlignLeft);
    } else if (action == ui->actionAlignCenter) {
        ui->textEdit->setAlignment(Qt::AlignHCenter);
    } else if (action == ui->actionAlignRight) {
        ui->textEdit->setAlignment(Qt::AlignRight);
    } else if (action == ui->actionAbout) {
        QMessageBox::about(this,
                           tr("About the uiform example"),
                           tr("<b>uiform</b> builds a ribbon from a Qt Designer form.<br><br>"
                              "The <i>MainWindow.ui</i> form declares the SARibbonBar, both categories, "
                              "eight panels, a QTabWidget, two small widgets and 23 QActions. "
                              "MainWindow.cpp registers the designed containers, places the actions and "
                              "adds the gallery."));
    }

    QString state;
    if (action->isCheckable()) {
        state = action->isChecked() ? tr(" [checked]") : tr(" [unchecked]");
    }
    logAction(tr("%1 triggered (objectName: %2)%3").arg(action->text()).arg(action->objectName()).arg(state));
}

/**
 * \if ENGLISH
 * @brief Appends the selected gallery entry to the document page
 * @param action Triggered gallery action
 * \endif
 *
 * \if CHINESE
 * @brief 把选中的 gallery 条目追加到文档页
 * @param action 被触发的 gallery action
 * \endif
 */
void MainWindow::onGalleryTriggered(QAction* action)
{
    if (nullptr == action) {
        return;
    }
    logAction(tr("Gallery item selected: %1 (objectName: %2)").arg(action->text()).arg(action->objectName()));
}

/**
 * \if ENGLISH
 * @brief Writes one line to the document page and to the status bar
 * @param text Text to show
 * \endif
 *
 * \if CHINESE
 * @brief 向文档页和状态栏各写一行
 * @param text 要显示的文字
 * \endif
 */
void MainWindow::logAction(const QString& text)
{
    ui->textEdit->append(text);
    ui->statusBar->showMessage(text, 4000);
}
