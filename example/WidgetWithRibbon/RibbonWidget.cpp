#include "RibbonWidget.h"
#include "InnerWidget.h"
#include "SARibbonBar.h"
#include "SARibbonCategory.h"
#include "SARibbonGallery.h"
#include "SARibbonPanel.h"
#include "SARibbonQuickAccessBar.h"

#include <QAction>
#include <QComboBox>
#include <QFontComboBox>
#include <QIcon>
#include <QSlider>
#include <QSpinBox>

RibbonWidget::RibbonWidget(QWidget* parent) : RibbonWidget(RibbonPreset::TextEditor, parent)
{
}

RibbonWidget::RibbonWidget(RibbonPreset preset, QWidget* parent) : SARibbonWidget(parent), m_preset(preset)
{
    // Every tab keeps its own SARibbonBar, that is what makes ribbon switching visible
    SARibbonBar* bar = ribbonBar();
    setupRibbonBar(bar);
    buildRibbon(bar);
    setWidget(new InnerWidget());
    appendLog(QStringLiteral("ribbon ready - trigger any action to see feedback"));
}

RibbonWidget::~RibbonWidget()
{
}

RibbonWidget::RibbonPreset RibbonWidget::preset() const
{
    return m_preset;
}

QString RibbonWidget::presetName() const
{
    switch (m_preset) {
    case RibbonPreset::TextEditor:
        return QStringLiteral("TextEditor");
    case RibbonPreset::ImageEditor:
        return QStringLiteral("ImageEditor");
    case RibbonPreset::DataAnalysis:
        return QStringLiteral("DataAnalysis");
    }
    return QStringLiteral("Unknown");
}

QString RibbonWidget::qualifiedName(const QString& localName) const
{
    // Prefix object names with the preset so the three ribbons never collide in the customize registry
    return presetName() + QLatin1Char('.') + localName;
}

void RibbonWidget::setupRibbonBar(SARibbonBar* bar)
{
    // QWidget mode: no title row, compact style is the better fit
    bar->setTitleVisible(false);
    bar->setRibbonStyle(SARibbonBar::RibbonStyleCompactThreeRow);
    bar->setApplicationButton(nullptr);

    SARibbonQuickAccessBar* qbar = bar->quickAccessBar();
    qbar->addAction(createAction(tr("Undo"), ":/icon/icon/undo.svg", QStringLiteral("actionUndo")));
    qbar->addAction(createAction(tr("Redo"), ":/icon/icon/redo.svg", QStringLiteral("actionRedo")));
}

void RibbonWidget::buildRibbon(SARibbonBar* bar)
{
    switch (m_preset) {
    case RibbonPreset::TextEditor: {
        buildTextEditor(bar);
        break;
    }
    case RibbonPreset::ImageEditor: {
        buildImageEditor(bar);
        break;
    }
    case RibbonPreset::DataAnalysis: {
        buildDataAnalysis(bar);
        break;
    }
    }
}

void RibbonWidget::buildTextEditor(SARibbonBar* bar)
{
    // ---------------------------------------------------------------- Home
    SARibbonCategory* home = createCategory(bar, tr("Home"), QStringLiteral("categoryHome"));

    SARibbonPanel* clipboard = createPanel(home, tr("Clipboard"), QStringLiteral("panelClipboard"));
    clipboard->addLargeAction(createAction(tr("Cut"), ":/icon/text/cut.svg", QStringLiteral("actionCut")));
    clipboard->addLargeAction(createAction(tr("Copy"), ":/icon/text/copy.svg", QStringLiteral("actionCopy")));
    clipboard->addLargeAction(createAction(tr("Paste"), ":/icon/text/paste.svg", QStringLiteral("actionPaste")));

    SARibbonPanel* font = createPanel(home, tr("Font"), QStringLiteral("panelFont"));
    font->addSmallAction(createAction(tr("Bold"), ":/icon/text/bold.svg", QStringLiteral("actionBold"), true));
    font->addSmallAction(createAction(tr("Italic"), ":/icon/text/italic.svg", QStringLiteral("actionItalic"), true));
    font->addSmallAction(
        createAction(tr("Underline"), ":/icon/text/underline.svg", QStringLiteral("actionUnderline"), true));
    QFontComboBox* fontFamily = new QFontComboBox(font);
    fontFamily->setObjectName(qualifiedName(QStringLiteral("comboFontFamily")));
    fontFamily->setMinimumWidth(150);
    fontFamily->setToolTip(tr("Font family"));
    font->addSmallWidget(fontFamily);
    QSpinBox* fontSize = new QSpinBox(font);
    fontSize->setObjectName(qualifiedName(QStringLiteral("spinFontSize")));
    fontSize->setRange(8, 96);
    fontSize->setValue(11);
    fontSize->setFixedWidth(64);
    fontSize->setToolTip(tr("Font size"));
    font->addSmallWidget(fontSize);

    SARibbonPanel* paragraph = createPanel(home, tr("Paragraph"), QStringLiteral("panelParagraph"));
    paragraph->addSmallAction(
        createAction(tr("Align Left"), ":/icon/text/align-left.svg", QStringLiteral("actionAlignLeft"), true));
    paragraph->addSmallAction(
        createAction(tr("Align Center"), ":/icon/text/align-center.svg", QStringLiteral("actionAlignCenter"), true));
    paragraph->addSmallAction(
        createAction(tr("Align Right"), ":/icon/text/align-right.svg", QStringLiteral("actionAlignRight"), true));
    paragraph->addSeparator();
    QList< QAction* > listStyles;
    listStyles << createAction(tr("Bullet List"), ":/icon/text/bullet.svg", QStringLiteral("actionBulletList"))
               << createAction(tr("Numbered List"), ":/icon/text/bullet.svg", QStringLiteral("actionNumberedList"))
               << createAction(tr("Multilevel List"), ":/icon/text/bullet.svg", QStringLiteral("actionMultilevelList"));
    createGallery(paragraph, QStringLiteral("galleryListStyles"), tr("List Styles"), listStyles);

    // ---------------------------------------------------------------- Insert
    SARibbonCategory* insert = createCategory(bar, tr("Insert"), QStringLiteral("categoryInsert"));

    SARibbonPanel* tables = createPanel(insert, tr("Tables"), QStringLiteral("panelTables"));
    tables->addLargeAction(createAction(tr("Table"), ":/icon/text/table.svg", QStringLiteral("actionTable")));
    tables->addSmallAction(
        createAction(tr("Select Rows"), ":/icon/text/table.svg", QStringLiteral("actionSelectRows")));
    tables->addSmallAction(
        createAction(tr("Delete Table"), ":/icon/text/table.svg", QStringLiteral("actionDeleteTable")));
    tables->addMediumAction(
        createAction(tr("Table Properties"), ":/icon/text/table.svg", QStringLiteral("actionTableProperties")));

    SARibbonPanel* illustrations = createPanel(insert, tr("Illustrations"), QStringLiteral("panelIllustrations"));
    illustrations->addLargeAction(
        createAction(tr("Picture"), ":/icon/text/image.svg", QStringLiteral("actionPicture")));
    illustrations->addSmallAction(
        createAction(tr("Online Pictures"), ":/icon/text/image.svg", QStringLiteral("actionOnlinePictures")));
    illustrations->addSmallAction(
        createAction(tr("Screenshot"), ":/icon/text/image.svg", QStringLiteral("actionScreenshot")));
    illustrations->addSmallAction(
        createAction(tr("Change Picture"), ":/icon/text/image.svg", QStringLiteral("actionChangePicture")));

    SARibbonPanel* quickParts = createPanel(insert, tr("Quick Parts"), QStringLiteral("panelQuickParts"));
    quickParts->addLargeAction(
        createAction(tr("Quick Parts"), ":/icon/text/quick-parts.svg", QStringLiteral("actionQuickParts")));
    quickParts->addSmallAction(
        createAction(tr("Document Property"), ":/icon/text/quick-parts.svg", QStringLiteral("actionDocumentProperty")));
    quickParts->addSmallAction(
        createAction(tr("Field"), ":/icon/text/quick-parts.svg", QStringLiteral("actionField")));
    quickParts->addSmallAction(
        createAction(tr("AutoText"), ":/icon/text/quick-parts.svg", QStringLiteral("actionAutoText")));
}

void RibbonWidget::buildImageEditor(SARibbonBar* bar)
{
    // ---------------------------------------------------------------- Adjust
    SARibbonCategory* adjust = createCategory(bar, tr("Adjust"), QStringLiteral("categoryAdjust"));

    SARibbonPanel* transform = createPanel(adjust, tr("Transform"), QStringLiteral("panelTransform"));
    transform->addLargeAction(createAction(tr("Crop"), ":/icon/image/crop.svg", QStringLiteral("actionCrop")));
    transform->addLargeAction(createAction(tr("Rotate"), ":/icon/image/rotate.svg", QStringLiteral("actionRotate")));
    transform->addMediumAction(createAction(tr("Flip"), ":/icon/image/flip.svg", QStringLiteral("actionFlip")));

    SARibbonPanel* lightColor = createPanel(adjust, tr("Light and Color"), QStringLiteral("panelLightColor"));
    lightColor->addLargeAction(
        createAction(tr("Brightness"), ":/icon/image/brightness.svg", QStringLiteral("actionBrightness")));
    lightColor->addLargeAction(
        createAction(tr("Contrast"), ":/icon/image/contrast.svg", QStringLiteral("actionContrast")));
    lightColor->addSmallAction(
        createAction(tr("Reset Adjustments"), ":/icon/image/reset.svg", QStringLiteral("actionResetAdjustments")));

    QSlider* brightnessSlider = new QSlider(Qt::Horizontal, lightColor);
    brightnessSlider->setObjectName(qualifiedName(QStringLiteral("sliderBrightness")));
    brightnessSlider->setRange(-100, 100);
    brightnessSlider->setValue(0);
    brightnessSlider->setFixedWidth(110);
    brightnessSlider->setToolTip(tr("Brightness"));
    lightColor->addSmallWidget(brightnessSlider);
    connect(brightnessSlider, &QSlider::sliderReleased, this, [ this, brightnessSlider ]() {
        appendLog(QStringLiteral("brightness slider released at %1").arg(brightnessSlider->value()));
    });

    QSlider* contrastSlider = new QSlider(Qt::Horizontal, lightColor);
    contrastSlider->setObjectName(qualifiedName(QStringLiteral("sliderContrast")));
    contrastSlider->setRange(-100, 100);
    contrastSlider->setValue(0);
    contrastSlider->setFixedWidth(110);
    contrastSlider->setToolTip(tr("Contrast"));
    lightColor->addSmallWidget(contrastSlider);
    connect(contrastSlider, &QSlider::sliderReleased, this, [ this, contrastSlider ]() {
        appendLog(QStringLiteral("contrast slider released at %1").arg(contrastSlider->value()));
    });

    // ---------------------------------------------------------------- Filters
    SARibbonCategory* filters = createCategory(bar, tr("Filters"), QStringLiteral("categoryFilters"));

    SARibbonPanel* presets = createPanel(filters, tr("Presets"), QStringLiteral("panelFilterPresets"));
    QList< QAction* > presetActions;
    presetActions << createAction(
                         tr("Original"), ":/icon/image/filter-original.svg", QStringLiteral("actionFilterOriginal"))
                  << createAction(tr("Monochrome"), ":/icon/image/filter-mono.svg", QStringLiteral("actionFilterMono"))
                  << createAction(tr("Warm"), ":/icon/image/filter-warm.svg", QStringLiteral("actionFilterWarm"))
                  << createAction(tr("Cool"), ":/icon/image/filter-cool.svg", QStringLiteral("actionFilterCool"))
                  << createAction(tr("Vivid"), ":/icon/image/filter-vivid.svg", QStringLiteral("actionFilterVivid"));
    createGallery(presets, QStringLiteral("galleryFilterPresets"), tr("Filter Presets"), presetActions);

    SARibbonPanel* effects = createPanel(filters, tr("Effects"), QStringLiteral("panelFilterEffects"));
    effects->addLargeAction(
        createAction(tr("Apply Filter"), ":/icon/image/filter-vivid.svg", QStringLiteral("actionApplyFilter")));
    effects->addLargeAction(
        createAction(tr("Reset Filters"), ":/icon/image/reset.svg", QStringLiteral("actionResetFilters")));
}

void RibbonWidget::buildDataAnalysis(SARibbonBar* bar)
{
    // ---------------------------------------------------------------- Data
    SARibbonCategory* data = createCategory(bar, tr("Data"), QStringLiteral("categoryData"));

    SARibbonPanel* source = createPanel(data, tr("Source"), QStringLiteral("panelDataSource"));
    QComboBox* dataSource = new QComboBox(source);
    dataSource->setObjectName(qualifiedName(QStringLiteral("comboDataSource")));
    dataSource->addItem(tr("Sales Database"));
    dataSource->addItem(tr("CSV File"));
    dataSource->addItem(tr("REST API"));
    dataSource->addItem(tr("Data Warehouse"));
    dataSource->setMinimumWidth(150);
    dataSource->setToolTip(tr("Data source"));
    source->addSmallWidget(dataSource);
    source->addSmallAction(createAction(tr("Refresh"), ":/icon/data/refresh.svg", QStringLiteral("actionRefresh")));
    source->addSmallAction(
        createAction(tr("Connection Settings"), ":/icon/data/import.svg", QStringLiteral("actionConnectionSettings")));
    source->addLargeAction(createAction(tr("Import"), ":/icon/data/import.svg", QStringLiteral("actionImport")));
    connect(dataSource, QOverload< int >::of(&QComboBox::activated), this, [ this, dataSource ](int index) {
        appendLog(QStringLiteral("data source \"%1\" selected").arg(dataSource->itemText(index)));
    });

    SARibbonPanel* dataTransform = createPanel(data, tr("Transform"), QStringLiteral("panelDataTransform"));
    dataTransform->addLargeAction(
        createAction(tr("Filter"), ":/icon/data/filter.svg", QStringLiteral("actionFilter")));
    dataTransform->addLargeAction(createAction(tr("Sort"), ":/icon/data/sort.svg", QStringLiteral("actionSort")));
    dataTransform->addSmallAction(
        createAction(tr("Clear Filters"), ":/icon/data/reset.svg", QStringLiteral("actionClearFilters")));
    dataTransform->addSmallAction(
        createAction(tr("Remove Duplicates"), ":/icon/data/filter.svg", QStringLiteral("actionRemoveDuplicates")));
    dataTransform->addSmallAction(
        createAction(tr("Validate"), ":/icon/data/refresh.svg", QStringLiteral("actionValidate")));

    // ---------------------------------------------------------------- Chart
    SARibbonCategory* chart = createCategory(bar, tr("Chart"), QStringLiteral("categoryChart"));

    SARibbonPanel* charts = createPanel(chart, tr("Charts"), QStringLiteral("panelChartTypes"));
    QList< QAction* > chartActions;
    chartActions << createAction(tr("Bar Chart"), ":/icon/data/chart-bar.svg", QStringLiteral("actionChartBar"))
                 << createAction(tr("Line Chart"), ":/icon/data/chart-line.svg", QStringLiteral("actionChartLine"))
                 << createAction(tr("Pie Chart"), ":/icon/data/chart-pie.svg", QStringLiteral("actionChartPie"));
    createGallery(charts, QStringLiteral("galleryChartTypes"), tr("Chart Types"), chartActions);

    SARibbonPanel* labels = createPanel(chart, tr("Labels"), QStringLiteral("panelChartLabels"));
    labels->addLargeAction(createAction(tr("Chart Title"), QString(), QStringLiteral("actionChartTitle")));
    labels->addMediumAction(createAction(tr("Axis Titles"), QString(), QStringLiteral("actionAxisTitles"), true));
    labels->addSmallAction(createAction(tr("Legend"), QString(), QStringLiteral("actionLegend"), true));
    labels->addSmallAction(createAction(tr("Data Labels"), QString(), QStringLiteral("actionDataLabels"), true));

    // ---------------------------------------------------------------- Report
    SARibbonCategory* report = createCategory(bar, tr("Report"), QStringLiteral("categoryReport"));

    SARibbonPanel* exportPanel = createPanel(report, tr("Export"), QStringLiteral("panelReportExport"));
    exportPanel->addLargeAction(
        createAction(tr("Export PDF"), ":/icon/data/export.svg", QStringLiteral("actionExportPdf")));
    exportPanel->addLargeAction(
        createAction(tr("Export Excel"), ":/icon/data/export.svg", QStringLiteral("actionExportExcel")));
    exportPanel->addSmallAction(createAction(tr("Print"), ":/icon/data/print.svg", QStringLiteral("actionPrint")));
    exportPanel->addSmallAction(
        createAction(tr("Print Preview"), ":/icon/data/print.svg", QStringLiteral("actionPrintPreview")));
}

SARibbonCategory* RibbonWidget::createCategory(SARibbonBar* bar, const QString& title, const QString& objectName)
{
    SARibbonCategory* category = new SARibbonCategory(title);
    category->setObjectName(qualifiedName(objectName));
    bar->addCategoryPage(category);
    return category;
}

SARibbonPanel* RibbonWidget::createPanel(SARibbonCategory* category, const QString& title, const QString& objectName)
{
    SARibbonPanel* panel = category->addPanel(title);
    panel->setObjectName(qualifiedName(objectName));
    return panel;
}

SARibbonGallery* RibbonWidget::createGallery(SARibbonPanel* panel,
                                             const QString& objectName,
                                             const QString& groupTitle,
                                             const QList< QAction* >& actions)
{
    SARibbonGallery* gallery = panel->addGallery();
    gallery->setObjectName(qualifiedName(objectName));
    SARibbonGalleryGroup* group = gallery->addCategoryActions(groupTitle, actions);
    group->setGalleryGroupStyle(SARibbonGalleryGroup::IconWithText);
    group->setGridMinimumWidth(72);
    gallery->setCurrentViewGroup(group);
    return gallery;
}

QAction* RibbonWidget::createAction(const QString& text,
                                    const QString& iconPath,
                                    const QString& objectName,
                                    bool checkable)
{
    QAction* act = new QAction(this);
    act->setText(text);
    if (!iconPath.isEmpty()) {
        act->setIcon(QIcon(iconPath));
    }
    act->setObjectName(qualifiedName(objectName));
    act->setCheckable(checkable);
    connect(act, &QAction::triggered, this, [ this, act ](bool checked) {
        QString message = QStringLiteral("action \"%1\" triggered").arg(act->text());
        if (act->isCheckable()) {
            message += checked ? QStringLiteral(" (checked)") : QStringLiteral(" (unchecked)");
        }
        appendLog(message);
    });
    return act;
}

void RibbonWidget::appendLog(const QString& message)
{
    InnerWidget* inner = qobject_cast< InnerWidget* >(widget());
    if (inner) {
        inner->appendText(QStringLiteral("[%1] %2").arg(presetName(), message));
    }
}
