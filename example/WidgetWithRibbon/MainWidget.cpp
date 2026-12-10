#include "MainWidget.h"
#include "ui_MainWidget.h"
#include "RibbonWidget.h"
#include "SARibbonThemeData.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>

namespace
{
// Default theme of SARibbonWidget, used when no ribbon could report its theme
constexpr SARibbonTheme s_fallbackTheme = SARibbonTheme::RibbonThemeOffice2021Blue;
}  // namespace

MainWidget::MainWidget(QWidget* parent) : QWidget(parent), ui(new Ui::MainWidget)
{
    ui->setupUi(this);

    // Three tabs, three genuinely different ribbons: switching the tab switches the whole ribbon bar
    m_ribbons << new RibbonWidget(RibbonWidget::RibbonPreset::TextEditor, this)
              << new RibbonWidget(RibbonWidget::RibbonPreset::ImageEditor, this)
              << new RibbonWidget(RibbonWidget::RibbonPreset::DataAnalysis, this);
    ui->tabWidget->addTab(m_ribbons.at(0), tr("Text"));
    ui->tabWidget->addTab(m_ribbons.at(1), tr("Image"));
    ui->tabWidget->addTab(m_ribbons.at(2), tr("Data"));
    ui->tabWidget->setTabToolTip(0, tr("TextEditor preset: Home and Insert ribbons"));
    ui->tabWidget->setTabToolTip(1, tr("ImageEditor preset: Adjust and Filters ribbons"));
    ui->tabWidget->setTabToolTip(2, tr("DataAnalysis preset: Data, Chart and Report ribbons"));

    setupThemeSelector();
}

MainWidget::~MainWidget()
{
    delete ui;
}

void MainWidget::setupThemeSelector()
{
    // One selector above the tabs drives all three ribbons; no theme combo is duplicated inside a panel
    QHBoxLayout* themeRow = new QHBoxLayout;
    themeRow->setContentsMargins(4, 2, 4, 0);
    QLabel* label = new QLabel(tr("Ribbon theme:"), this);
    m_themeCombo = new QComboBox(this);
    m_themeCombo->setObjectName(QStringLiteral("comboRibbonTheme"));
    m_themeCombo->setToolTip(tr("Applies the same theme to all three ribbon presets"));

    bool firstFamily = true;
    const QList< SARibbonThemeFamily > families = SA::SARibbonThemeData::families();
    for (SARibbonThemeFamily family : families) {
        const QList< SARibbonTheme > themes = SA::SARibbonThemeData::themesOfFamily(family);
        if (themes.isEmpty()) {
            continue;
        }
        if (!firstFamily) {
            m_themeCombo->insertSeparator(m_themeCombo->count());
        }
        firstFamily = false;
        for (SARibbonTheme theme : themes) {
            m_themeCombo->addItem(SA::SARibbonThemeData::themeDisplayName(theme), static_cast< int >(theme));
        }
    }

    // Start from the theme the first ribbon actually resolved (may follow the OS dark mode)
    const SARibbonTheme initialTheme = m_ribbons.isEmpty() ? s_fallbackTheme : m_ribbons.first()->ribbonTheme();
    m_themeCombo->setCurrentIndex(m_themeCombo->findData(static_cast< int >(initialTheme)));

    themeRow->addWidget(label);
    themeRow->addWidget(m_themeCombo);
    themeRow->addStretch(1);
    ui->verticalLayout->insertLayout(0, themeRow);

    connect(m_themeCombo,
            QOverload< int >::of(&QComboBox::currentIndexChanged),
            this,
            &MainWidget::onRibbonThemeChanged);
}

void MainWidget::onRibbonThemeChanged(int index)
{
    const SARibbonTheme theme = static_cast< SARibbonTheme >(m_themeCombo->itemData(index).toInt());
    for (RibbonWidget* ribbon : m_ribbons) {
        ribbon->setRibbonTheme(theme);
    }
}
