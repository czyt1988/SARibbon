#include "ApplicationWidget.h"
#include "ui_ApplicationWidget.h"
#include "AppIcons.h"
#include "AppTheme.h"
#include "SARibbonBar.h"
#include <QAbstractButton>
#include <QBoxLayout>
#include <QComboBox>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QGridLayout>
#include <QLayout>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPainter>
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

// Item data role holding the themed icon name of a navigation entry
constexpr int IconNameRole = Qt::UserRole + 1;

// A template offered by the "New" page.
struct TemplateEntry
{
    const char* icon;
    QString title;
    QString description;
};

// A recently used document shown on the "Home" and "Open" pages.
struct RecentEntry
{
    const char* icon;
    QString name;
    QString detail;
};

// Templates offered by the "Home" and "New" pages.
QList< TemplateEntry > demoTemplates()
{
    return { { "template-blank", ApplicationWidget::tr("Blank document"), ApplicationWidget::tr("Start from an empty page") },
             { "template-report", ApplicationWidget::tr("Report"), ApplicationWidget::tr("Charts, tables and a cover") },
             { "template-letter", ApplicationWidget::tr("Letter"), ApplicationWidget::tr("Formal letter layout") },
             { "template-invoice", ApplicationWidget::tr("Invoice"), ApplicationWidget::tr("Table based invoice") } };
}

// Recently used documents, newest first.
QList< RecentEntry > demoRecentFiles()
{
    return { { "tile-docx", ApplicationWidget::tr("SARibbonDemo.docx"), ApplicationWidget::tr("Edited 2 minutes ago") },
             { "tile-docx", ApplicationWidget::tr("Release notes 3.0.docx"), ApplicationWidget::tr("Edited yesterday") },
             { "tile-pptx", ApplicationWidget::tr("Design review.pptx"), ApplicationWidget::tr("Edited last week") },
             { "tile-xlsx", ApplicationWidget::tr("Budget 2026.xlsx"), ApplicationWidget::tr("Edited last week") },
             { "tile-txt", ApplicationWidget::tr("Meeting notes.txt"), ApplicationWidget::tr("Edited last month") } };
}

/**
 * \if ENGLISH
 * @brief Themed icon of the new icon set, with a fallback to the legacy resource tree
 * @details The example is migrating from `:/icon/icon/<name>.svg` to the themed
 *          `:/icons/light|dark/<name>.svg` sets. Until every icon is regenerated the backstage keeps
 *          its glyphs by trying the new set first and the legacy folder second; a name missing from
 *          both simply yields a null icon.
 * @param name Icon name from the design manifest
 * @return The themed icon, or a null icon
 * \endif
 *
 * \if CHINESE
 * @brief 新图标集的图标，回退到旧的资源目录
 * @details 示例正在从 `:/icon/icon/<name>.svg` 迁移到跟随主题的 `:/icons/light|dark/<name>.svg`。
 *          在每个图标重新生成之前，后台视图先取新图标集、再回退旧目录，从而保留字形；两处都没有的
 *          名字返回空图标。
 * @param name 设计清单里的图标名
 * @return 主题图标；不存在时返回空图标
 * \endif
 */
QIcon themedIcon(const QString& name)
{
    // Gallery tiles live in their own icon set; everything else resolves through the ribbon set.
    QIcon icon = name.startsWith(QLatin1String("tile-")) ? AppIcons::galleryIcon(name) : AppIcons::icon(name);
    if (!icon.isNull()) {
        return icon;
    }
    const QString legacyPath = QStringLiteral(":/icon/icon/%1.svg").arg(name);
    // Only build a QIcon when the legacy file exists: QIcon of a missing resource logs a warning and
    // the old resource tree is gone from resouce.qrc once the themed set covers every icon.
    return QFile::exists(legacyPath) ? QIcon(legacyPath) : QIcon();
}

/**
 * \if ENGLISH
 * @brief Re-apply the themed icons of the navigation list, the recent files and the command widgets
 * @details Called once after the skeleton is filled and again from changeEvent(), because a ribbon
 *          theme switch changes the icon mode: the icons are resolved through AppIcons, so every
 *          widget that caches one has to ask again. Widgets opt in with an "iconName" property,
 *          which keeps the object names of the .ui untouched.
 * @param widget The backstage widget to walk
 * \endif
 *
 * \if CHINESE
 * @brief 重新应用导航列表、最近文件与命令控件的主题图标
 * @details 在骨架填充之后调用一次，之后由 changeEvent() 再次调用：ribbon 主题切换会改变图标模式，
 *          图标通过 AppIcons 解析，因此每个缓存了图标的控件都必须重新查询。控件通过 "iconName"
 *          动态属性参与，从而保持 .ui 里的对象名不变。
 * @param widget 需要遍历的后台视图控件
 * \endif
 */
void applyBackstageIcons(QWidget* widget)
{
    if (!widget) {
        return;
    }
    if (QListWidget* navigation = widget->findChild< QListWidget* >(QStringLiteral("navList"))) {
        for (int row = 0; row < navigation->count(); ++row) {
            if (QListWidgetItem* item = navigation->item(row)) {
                const QString iconName = item->data(IconNameRole).toString();
                if (!iconName.isEmpty()) {
                    item->setIcon(themedIcon(iconName));
                }
            }
        }
    }
    // Both recent lists store the icon name per row so a theme switch can resolve it again.
    const QList< QListWidget* > recentLists = { widget->findChild< QListWidget* >(QStringLiteral("recentList")),
                                                widget->findChild< QListWidget* >(QStringLiteral("homeRecentList")) };
    for (QListWidget* recent : recentLists) {
        if (!recent) {
            continue;
        }
        for (int row = 0; row < recent->count(); ++row) {
            if (QListWidgetItem* item = recent->item(row)) {
                const QString iconName = item->data(IconNameRole).toString();
                item->setIcon(themedIcon(iconName.isEmpty() ? QStringLiteral("tile-docx") : iconName));
            }
        }
    }
    const QList< QAbstractButton* > buttons = widget->findChildren< QAbstractButton* >();
    for (QAbstractButton* button : buttons) {
        if (!button) {
            continue;
        }
        const QString iconName = button->property("iconName").toString();
        if (!iconName.isEmpty()) {
            button->setIcon(themedIcon(iconName));
        }
    }
}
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
    // The backstage is painted by AppTheme::styleSheet(); a styled background is what makes the
    // QFrame honour that background rule without a hand written paintEvent.
    setAttribute(Qt::WA_StyledBackground, true);
    // Word's backstage covers the whole client area; SARibbonApplicationWidget also supports
    // a partial panel (setWidthRatio(0.6) + setMaskWidgetEnabled(true)) for menu-like popups.
    setWidthRatio(1.0);
    setMaskWidgetEnabled(false);

    setupNavigation();
    setupHomePage();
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

    // The colours and sizes of the backstage live in AppTheme::styleSheet(), which keys off these
    // dynamic properties (and off the object names the .ui already provides). The .ui no longer
    // carries an inline light-only stylesheet.
    const QList< QPushButton* > fileActions = { ui->protectButton,
                                                ui->inspectButton,
                                                ui->shareButton,
                                                ui->exportButton,
                                                ui->browseButton,
                                                ui->printButton };
    for (QPushButton* button : fileActions) {
        if (button) {
            button->setProperty("appRole", QStringLiteral("fileAction"));
        }
    }
    // The .ui no longer carries icon references: the themed set is resolved by name, so a theme
    // switch only needs applyBackstageIcons() to run again.
    if (ui->protectButton) {
        ui->protectButton->setProperty("iconName", QStringLiteral("file-protect"));
    }
    if (ui->inspectButton) {
        ui->inspectButton->setProperty("iconName", QStringLiteral("file-inspect"));
    }
    if (ui->shareButton) {
        ui->shareButton->setProperty("iconName", QStringLiteral("file-share"));
    }
    if (ui->exportButton) {
        ui->exportButton->setProperty("iconName", QStringLiteral("file-export"));
    }
    if (ui->printButton) {
        ui->printButton->setProperty("iconName", QStringLiteral("file-print"));
    }
    if (ui->closeButton) {
        ui->closeButton->setProperty("iconName", QStringLiteral("file-close"));
    }
    if (ui->labelProtect) {
        ui->labelProtect->setProperty("appRole", QStringLiteral("sectionTitle"));
    }
    applyBackstageIcons(this);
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
        { "file-home", tr("Home"), 0 },
        { "file-new", tr("New"), 1 },
        { "file-open", tr("Open"), 2 },
        { "file-print", tr("Print"), 3 },
        { "file-account", tr("About"), 4 },
        { "file-close", tr("Close"), -1 },
    };
    for (const NavEntry& entry : entries) {
        QListWidgetItem* item = new QListWidgetItem(themedIcon(QString::fromLatin1(entry.icon)), entry.text, ui->navList);
        item->setData(Qt::UserRole, entry.page);
        // Kept here so applyBackstageIcons() can resolve the glyph again after a theme switch.
        item->setData(IconNameRole, QString::fromLatin1(entry.icon));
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
void ApplicationWidget::fillTemplateTiles(QLayout* host)
{
    if (!host) {
        return;
    }
    // Remove a previous run first: a theme switch re-creates the tiles so their icons follow
    // the icon set, and a second set of tiles would otherwise be appended.
    while (QLayoutItem* item = host->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
    int column = 0;
    const QList< TemplateEntry > templates = demoTemplates();
    for (const TemplateEntry& entry : templates) {
        QToolButton* tile = new QToolButton();
        tile->setObjectName(QStringLiteral("templateTile%1").arg(column));
        tile->setProperty("class", QStringLiteral("templateTile"));
        tile->setProperty("appRole", QStringLiteral("templateTile"));
        tile->setProperty("iconName", QString::fromLatin1(entry.icon));
        tile->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        tile->setIcon(themedIcon(QString::fromLatin1(entry.icon)));
        tile->setIconSize(QSize(40, 40));
        tile->setText(entry.title);
        tile->setToolTip(entry.description);
        tile->setMinimumSize(132, 96);
        tile->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        tile->setCursor(Qt::PointingHandCursor);
        connect(tile, &QToolButton::clicked, this, [ this, entry ]() {
            runCommand(tr("New: %1").arg(entry.title));
            hide();
        });
        host->addWidget(tile);
        ++column;
    }
    if (auto* box = qobject_cast< QBoxLayout* >(host)) {
        box->addStretch(1);
    }
}

/**
 * \if ENGLISH
 * @brief Fill the "Home" page with the recent documents and the template strip
 * @details Word's backstage Home page is a summary: document state, protection commands, recent
 *          files and a way to start something new. The .ui carries only the skeleton and the state
 *          block, so the two lists are built here from the same demo data the "Open" and "New"
 *          pages use.
 * \endif
 *
 * \if CHINESE
 * @brief 用最近文档与模板条填充“主页”
 * @details Word 的后台主页是一个概要页：文档状态、保护命令、最近文件和新建入口。.ui 只提供骨架与状态区，
 *          因此两个列表在这里用与“打开”“新建”页相同的演示数据构建。
 * \endif
 */
void ApplicationWidget::setupHomePage()
{
    if (ui->homeRecentList) {
        ui->homeRecentList->setIconSize(QSize(24, 24));
        const QList< RecentEntry > recent = demoRecentFiles();
        for (const RecentEntry& entry : recent) {
            QListWidgetItem* item = new QListWidgetItem(ui->homeRecentList);
            item->setText(QStringLiteral("%1\n%2").arg(entry.name, entry.detail));
            item->setIcon(themedIcon(QString::fromLatin1(entry.icon)));
            item->setData(IconNameRole, QString::fromLatin1(entry.icon));
            item->setToolTip(tr("Open %1").arg(entry.name));
        }
        connect(ui->homeRecentList, &QListWidget::itemDoubleClicked, this, [ this ](QListWidgetItem* item) {
            if (item) {
                runCommand(tr("Open recent: %1").arg(item->text().section(QLatin1Char('\n'), 0, 0)));
                hide();
            }
        });
    }
    fillTemplateTiles(ui->homeTemplateGrid);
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
    fillTemplateTiles(ui->templateGrid);
}

void ApplicationWidget::setupOpenPage()
{
    if (!ui->recentList) {
        return;
    }
    const QList< RecentEntry > recent = demoRecentFiles();
    for (const RecentEntry& entry : recent) {
        QListWidgetItem* item = new QListWidgetItem(themedIcon(QString::fromLatin1(entry.icon)), entry.name, ui->recentList);
        item->setToolTip(entry.detail);
    }
}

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

/**
 * \if ENGLISH
 * @brief Paints the themed page background of the backstage
 * @details The backstage covers the whole client area, so its background is the page surface of the
 *          active theme. Painting it here instead of leaving it to a QSS background rule keeps the
 *          panel correct in the two cases a stylesheet cannot cover: a host that never installs
 *          AppTheme::applicationStyleSheet(), and Qt's own behaviour of re-deriving widget palettes
 *          from the platform style whenever an application stylesheet is set. The QSS rule stays in
 *          AppTheme::styleSheet() for the border and future tweaks.
 * @param event Paint event
 * \endif
 *
 * \if CHINESE
 * @brief 绘制后台视图的主题页面背景
 * @details 后台视图覆盖整个客户区，因此其背景就是当前主题的页面表面。在这里绘制而不是交给 QSS 背景规则，
 *          可以覆盖样式表无法处理的两种情况：宿主没有安装 AppTheme::applicationStyleSheet()，以及 Qt 在
 *          设置应用级样式表时会用平台样式重新推导控件调色板的行为。AppTheme::styleSheet() 里仍保留该规则，
 *          用于边框与后续微调。
 * @param event 绘制事件
 * \endif
 */
void ApplicationWidget::paintEvent(QPaintEvent* event)
{
    {
        QPainter painter(this);
        painter.fillRect(rect(), AppTheme::colors().window);
    }
    SARibbonApplicationWidget::paintEvent(event);
}

/**
 * \if ENGLISH
 * @brief Repaint the backstage when the palette or the style changes
 * @details The backstage is styled by AppTheme::styleSheet(); AppTheme::applyToApplication() only
 *          repaints top level windows, and this widget is a child of the main window, so it has to
 *          react on its own. Qt sends QEvent::PaletteChange / QEvent::StyleChange to every widget
 *          when the application palette or stylesheet is replaced, which is exactly the theme
 *          switch path: re-resolve the themed icons here and repaint the page tree.
 * @param event Change event
 * \endif
 *
 * \if CHINESE
 * @brief 调色板或样式变化时重绘后台视图
 * @details 后台视图由 AppTheme::styleSheet() 定样式；AppTheme::applyToApplication() 只重绘顶层窗口，
 *          而本控件是主窗口的子控件，因此必须自己响应。应用调色板或样式表被替换时 Qt 会向每个控件发送
 *          QEvent::PaletteChange / QEvent::StyleChange，这正是主题切换的路径：在这里重新解析主题图标
 *          并重绘整个页面。
 * @param event 变更事件
 * \endif
 */
void ApplicationWidget::changeEvent(QEvent* event)
{
    switch (event->type()) {
    case QEvent::PaletteChange:
    case QEvent::StyleChange:
    case QEvent::FontChange: {
        applyBackstageIcons(this);
        const QList< QWidget* > widgets = findChildren< QWidget* >();
        for (QWidget* widget : widgets) {
            if (widget) {
                widget->update();
            }
        }
        update();
        break;
    }
    default:
        break;
    }
    SARibbonApplicationWidget::changeEvent(event);
}
