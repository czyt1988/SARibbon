#include "MainWidget.h"
#include "ui_MainWidget.h"
#include "RibbonWidget.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>

namespace
{
/// One entry of the theme selector; mirrors MainWindowExample's ribbonthemes.h so the
/// three ribbons can be themed without depending on another example's headers.
struct ThemeEntry
{
    SARibbonTheme theme;
    const char* name;
    const char* family;
};

// 2.x exposes a flat SARibbonTheme enum: keep this table in presentation order.
const ThemeEntry s_themeEntries[] = {
    { SARibbonTheme::RibbonThemeWindows7, "Windows 7", "Classic" },
    { SARibbonTheme::RibbonThemeOffice2013, "Office 2013", "Office 2013" },
    { SARibbonTheme::RibbonThemeOffice2016Blue, "Office 2016 Blue", "Office 2016" },
    { SARibbonTheme::RibbonThemeOffice2016Green, "Office 2016 Green", "Office 2016" },
    { SARibbonTheme::RibbonThemeOffice2016Dark, "Office 2016 Dark", "Office 2016" },
    { SARibbonTheme::RibbonThemeOffice2021Blue, "Office 2021 Blue", "Office 2021" },
    { SARibbonTheme::RibbonThemeOffice2021Green, "Office 2021 Green", "Office 2021" },
    { SARibbonTheme::RibbonThemeOffice2021Dark, "Office 2021 Dark", "Office 2021" },
    { SARibbonTheme::RibbonThemeDark, "Dark", "Dark" },
    { SARibbonTheme::RibbonThemeDark2, "Dark 2", "Dark" },
};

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

    QString currentFamily;
    for (const ThemeEntry& entry : s_themeEntries) {
        if (!currentFamily.isEmpty() && currentFamily != QLatin1String(entry.family)) {
            m_themeCombo->insertSeparator(m_themeCombo->count());
        }
        currentFamily = QLatin1String(entry.family);
        m_themeCombo->addItem(tr(entry.name), static_cast< int >(entry.theme));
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
