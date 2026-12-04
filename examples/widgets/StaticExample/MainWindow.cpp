#include "MainWindow.h"
#include "SARibbonWidgets.h"
#include <QComboBox>
#include <QTimer>
MainWindow::MainWindow(QWidget* parent) : SARibbonMainWindow(parent)
{
	setWindowIcon(QIcon(":/app/icon/SA.svg"));
	SARibbonBar* bar = ribbonBar();
	bar->applicationButton()->setText(tr("&File"));
	SARibbonCategory* mainCate = bar->addCategoryPage(tr("Main"));
	SARibbonPanel* panel     = mainCate->addPanel(tr("actions"));
	panel->addAction(tr("action1"), QIcon(":/app/icon/action.svg"), QToolButton::InstantPopup);
	panel->addAction(tr("action2"), QIcon(":/app/icon/customize0.svg"), QToolButton::InstantPopup);
	panel->addAction(tr("action3"), QIcon(":/app/icon/save.svg"), QToolButton::InstantPopup);
	panel->addAction(tr("action4"), QIcon(":/app/icon/item.svg"), QToolButton::InstantPopup, SARibbonPanelItem::Small);
	panel->addAction(
		tr("action5"), QIcon(":/app/icon/folder-star.svg"), QToolButton::InstantPopup, SARibbonPanelItem::Small);
	panel->addAction(tr("action6"), QIcon(":/app/icon/test1.svg"), QToolButton::InstantPopup, SARibbonPanelItem::Small);
	SARibbonCategory* otherCate = bar->addCategoryPage(tr("Other"));
	SARibbonPanel* panel2     = otherCate->addPanel(tr("other"));
	panel2->addAction(tr("action1"), QIcon(":/app/icon/action.svg"), QToolButton::InstantPopup);
	QComboBox* combo = new QComboBox(this);
	panel2->addMediumWidget(combo);
	combo->addItem("RibbonThemeModernLight", static_cast< int >(SARibbonTheme::RibbonThemeModernLight));
	combo->addItem("RibbonThemeModernDark", static_cast< int >(SARibbonTheme::RibbonThemeModernDark));
	combo->addItem("RibbonThemeModernBlue", static_cast< int >(SARibbonTheme::RibbonThemeModernBlue));
	combo->addItem("RibbonThemeWindows7", static_cast< int >(SARibbonTheme::RibbonThemeWindows7));
	combo->addItem("RibbonThemeOffice2013", static_cast< int >(SARibbonTheme::RibbonThemeOffice2013));
	combo->addItem("RibbonThemeOffice2016Blue", static_cast< int >(SARibbonTheme::RibbonThemeOffice2016Blue));
	combo->addItem("RibbonThemeOffice2021Blue", static_cast< int >(SARibbonTheme::RibbonThemeOffice2021Blue));
	combo->addItem("RibbonThemeDark", static_cast< int >(SARibbonTheme::RibbonThemeDark));
	combo->addItem("RibbonThemeDark2", static_cast< int >(SARibbonTheme::RibbonThemeDark2));
	combo->addItem("RibbonThemeOffice2021Green", static_cast< int >(SARibbonTheme::RibbonThemeOffice2021Green));
	combo->addItem("RibbonThemeOffice2021Dark", static_cast< int >(SARibbonTheme::RibbonThemeOffice2021Dark));
	combo->addItem("RibbonThemeCadDark", static_cast< int >(SARibbonTheme::RibbonThemeCadDark));
	combo->addItem("RibbonThemeCadLight", static_cast< int >(SARibbonTheme::RibbonThemeCadLight));
	combo->addItem("RibbonThemeEngineeringLight", static_cast< int >(SARibbonTheme::RibbonThemeEngineeringLight));
	combo->addItem("RibbonThemeHmiAmber", static_cast< int >(SARibbonTheme::RibbonThemeHmiAmber));
	combo->addItem("RibbonThemeBlueprint", static_cast< int >(SARibbonTheme::RibbonThemeBlueprint));
	combo->addItem("RibbonThemeHighContrast", static_cast< int >(SARibbonTheme::RibbonThemeHighContrast));
	combo->addItem("RibbonThemeDraftingPaper", static_cast< int >(SARibbonTheme::RibbonThemeDraftingPaper));
	combo->setCurrentIndex(3);
	connect(combo, QOverload< int >::of(&QComboBox::currentIndexChanged), [ this, combo ](int index) {
		SARibbonTheme th = static_cast< SARibbonTheme >(combo->itemData(index).toInt());
		this->setRibbonTheme(th);
	});
	resize(800, 600);
	// 在构造函数设置主题会不完全生效
	// QTimer::singleShot(0, this, [ this ]() { this->setRibbonTheme(SARibbonMainWindow::RibbonThemeOffice2016Blue); });

	// more example see MainWindowExample
}

MainWindow::~MainWindow()
{
}
