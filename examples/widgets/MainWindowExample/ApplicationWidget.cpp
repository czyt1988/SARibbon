#include "ApplicationWidget.h"
#include "ui_ApplicationWidget.h"
#include "SARibbonBar.h"
#include <QComboBox>
#include <QFileInfo>
#include <QGridLayout>
#include <QListWidgetItem>
#include <QPushButton>
#include <QStyle>
#include <QToolButton>

namespace
{
// Rows of the navigation list; the page index is stored in the item data.
enum NavRow
{
    NavHome = 0,
    NavNew,
    NavOpen,
    NavPrint,
    NavAbout,
    NavClose
};

// A template offered by the "New" page.
struct TemplateEntry
{
    const char* icon;
    QString title;
    QString description;
};
}  // namespace

/**
 * \if ENGLISH
 * @brief Build the backstage view and fill it with demo content
 * @details The base class already provides the slide-in animation, the Esc handling and the
 *          optional mask; this constructor only fills the .ui skeleton and wires the pages.
 * \endif
 *
 * \if CHINESE
 * @brief 构建后台视图并填充演示内容
 * @details 滑入动画、Esc 处理和可选遮罩由基类提供，这里只填充 .ui 骨架并连接各页面。
 * \endif
 */
ApplicationWidget::ApplicationWidget(SARibbonMainWindow* parent)
    : SARibbonApplicationWidget(parent), ui(new Ui::ApplicationWidget)
{
    ui->setupUi(this);
    // Word's backstage covers the whole client area; SARibbonApplicationWidget also supports
    // a partial panel (setWidthRatio(0.6) + setMaskWidgetEnabled(true)) for menu-like popups.
    setWidthRatio(1.0);
    setMaskWidgetEnabled(false);

    setupNavigation();
    setupNewPage();
    setupOpenPage();
    setupPrintPage();
    setupAboutPage();

    connect(ui->navList, &QListWidget::currentRowChanged, this, &ApplicationWidget::onNavigationChanged);
    connect(ui->protectButton, &QPushButton::clicked, this, [this]() { runCommand(tr("Info: Protect document")); });
    connect(ui->inspectButton, &QPushButton::clicked, this, [this]() { runCommand(tr("Info: Inspect document")); });
    connect(ui->shareButton, &QPushButton::clicked, this, [this]() { runCommand(tr("Share: invite people")); });
    connect(ui->exportButton, &QPushButton::clicked, this, [this]() { runCommand(tr("Export: create PDF")); });
    connect(ui->printButton, &QPushButton::clicked, this, [this]() {
        runCommand(tr("Print: %1 x%2").arg(ui->printerCombo->currentText()).arg(ui->copiesSpinBox->value()));
        hide();
    });
    connect(ui->browseButton, &QPushButton::clicked, this, [this]() { runCommand(tr("Open: browse...")); });
    connect(ui->recentList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        if (item) {
            runCommand(tr("Open recent: %1").arg(item->text()));
            hide();
        }
    });

    ui->navList->setCurrentRow(NavHome);
}

ApplicationWidget::~ApplicationWidget()
{
    delete ui;
}

/**
 * \if ENGLISH
 * @brief Add the navigation entries; each one maps to a page index or to the close action
 * \endif
 *
 * \if CHINESE
 * @brief 添加导航项；每项对应一个页面索引或关闭动作
 * \endif
 */
void ApplicationWidget::setupNavigation()
{
    struct NavEntry
    {
        const char* icon;
        QString text;
        int page;
    };
    const QList< NavEntry > entries = {
        { ":/icon/icon/file-home.svg", tr("Home"), 0 },
        { ":/icon/icon/file-new.svg", tr("New"), 1 },
        { ":/icon/icon/file-open.svg", tr("Open"), 2 },
        { ":/icon/icon/file-print.svg", tr("Print"), 3 },
        { ":/icon/icon/file-account.svg", tr("About"), 4 },
        { ":/icon/icon/file-close.svg", tr("Close"), -1 },
    };
    for (const NavEntry& entry : entries) {
        QListWidgetItem* item = new QListWidgetItem(QIcon(entry.icon), entry.text, ui->navList);
        item->setData(Qt::UserRole, entry.page);
    }
}

/**
 * \if ENGLISH
 * @brief Fill the "New" page with template tiles built at runtime
 * \endif
 *
 * \if CHINESE
 * @brief 在“新建”页构建运行期的模板磁贴
 * \endif
 */
void ApplicationWidget::setupNewPage()
{
    const QList< TemplateEntry > templates = {
        { ":/icon/icon/template-blank.svg", tr("Blank document"), tr("Start from an empty page") },
        { ":/icon/icon/template-report.svg", tr("Report"), tr("Charts, tables and a cover") },
        { ":/icon/icon/template-letter.svg", tr("Letter"), tr("Formal letter layout") },
        { ":/icon/icon/template-invoice.svg", tr("Invoice"), tr("Table based invoice") },
    };
    int column = 0;
    for (const TemplateEntry& entry : templates) {
        QToolButton* tile = new QToolButton(ui->templateHost);
        tile->setObjectName(QStringLiteral("templateTile%1").arg(column));
        tile->setProperty("class", QStringLiteral("templateTile"));
        tile->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        tile->setIcon(QIcon(entry.icon));
        tile->setIconSize(QSize(48, 48));
        tile->setText(entry.title);
        tile->setToolTip(entry.description);
        tile->setFixedSize(148, 118);
        tile->setCursor(Qt::PointingHandCursor);
        connect(tile, &QToolButton::clicked, this, [this, entry]() {
            runCommand(tr("New: %1").arg(entry.title));
            hide();
        });
        ui->templateGrid->addWidget(tile, 0, column);
        ++column;
    }
}

/**
 * \if ENGLISH
 * @brief Fill the "Open" page with a fake recent file list
 * \endif
 *
 * \if CHINESE
 * @brief 在“打开”页填充演示用的最近文件列表
 * \endif
 */
void ApplicationWidget::setupOpenPage()
{
    const QList< QString > recent = {
        tr("SARibbonDemo.docx"),
        tr("Release notes 3.0.docx"),
        tr("Design review.pptx"),
        tr("Budget 2026.xlsx"),
        tr("Meeting notes.txt"),
    };
    for (const QString& name : recent) {
        QListWidgetItem* item = new QListWidgetItem(QIcon(":/icon/icon/file.svg"), name, ui->recentList);
        item->setToolTip(tr("Recent document"));
    }
}

/**
 * \if ENGLISH
 * @brief Fill the "Print" page with the available printers
 * \endif
 *
 * \if CHINESE
 * @brief 在“打印”页填充可用的打印机
 * \endif
 */
void ApplicationWidget::setupPrintPage()
{
    ui->printerCombo->addItem(tr("Microsoft Print to PDF"));
    ui->printerCombo->addItem(tr("Office LaserJet M404"));
    ui->printerCombo->addItem(tr("OneNote (Desktop)"));
}

/**
 * \if ENGLISH
 * @brief Fill the "About" page with the library version
 * \endif
 *
 * \if CHINESE
 * @brief 在“关于”页填充库版本信息
 * \endif
 */
void ApplicationWidget::setupAboutPage()
{
    ui->versionLabel->setText(tr("SARibbon %1 - application widget demo").arg(SARibbonBar::versionString()));
}

/**
 * \if ENGLISH
 * @brief Switch the page for the selected navigation row, or close the backstage
 * @param row Selected navigation row
 * \endif
 *
 * \if CHINESE
 * @brief 根据选中的导航行切换页面，或关闭后台视图
 * @param row 选中的导航行
 * \endif
 */
void ApplicationWidget::onNavigationChanged(int row)
{
    if (row < 0) {
        return;
    }
    QListWidgetItem* item = ui->navList->item(row);
    if (!item) {
        return;
    }
    const int page = item->data(Qt::UserRole).toInt();
    if (page < 0) {
        hide();
        // Restore the selection so the next show starts from the Home page instead of
        // an entry that is not a page.
        ui->navList->setCurrentRow(NavHome);
        return;
    }
    if (page < ui->pageStack->count()) {
        ui->pageStack->setCurrentIndex(page);
        // Keep the headline in sync with the selected entry, the way Word's backstage does.
        ui->contentTitle->setText(item->text());
    }
}

/**
 * \if ENGLISH
 * @brief Emit the command so the host window can log it
 * @param command Command description
 * \endif
 *
 * \if CHINESE
 * @brief 发射命令，供宿主窗口记录
 * @param command 命令描述
 * \endif
 */
void ApplicationWidget::runCommand(const QString& command)
{
    Q_EMIT commandTriggered(command);
}
