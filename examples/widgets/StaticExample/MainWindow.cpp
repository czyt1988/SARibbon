#include "MainWindow.h"
// The amalgamated SARibbonWidgets.h already declares every SARibbon class;
// a second include of the original per-class header is not needed.
#include "SARibbonWidgets.h"
#include <QComboBox>
#include <QTimer>
MainWindow::MainWindow(QWidget* parent) : SARibbonMainWindow(parent)
{
	setWindowIcon(QIcon(":/app/icon/SA.svg"));
	SARibbonBar* bar = ribbonBar();
	// No application button is created by default (3.0); opt in explicitly.
	bar->setApplicationButton(new SARibbonApplicationButton(tr("&File")));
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
	{
		const QList< SARibbonThemeFamily > families = SARibbon::Core::SARibbonThemeData::families();
		bool firstFamily = true;
		for (SARibbonThemeFamily family : families) {
			if (!firstFamily) {
				combo->insertSeparator(combo->count());
			}
			firstFamily = false;
			const QList< SARibbonTheme > themes = SARibbon::Core::SARibbonThemeData::themesOfFamily(family);
			for (SARibbonTheme theme : themes) {
				combo->addItem(SARibbon::Core::SARibbonThemeData::themeDisplayName(theme), static_cast< int >(theme));
			}
		}
		combo->setCurrentIndex(0);
	}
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
