#ifndef SARIBBONPANELITEM_H
#define SARIBBONPANELITEM_H
#include "SARibbonGlobal.h"
#include <SARibbonCore/SARibbonAbstractLayoutItem.h>
#include <QWidgetItem>
#include <QAction>
#include <QToolButton>
class SARibbonToolButton;
/**
 * \if ENGLISH
 * @brief Abstraction for all child windows of the panel, reference Qt's toolbar
 * @details Reference Qt's toolbar, all child window content of the panel is abstracted through QAction, including gallery windows, which are also abstracted through QAction
 * @details QAction will eventually be converted to SARibbonPanelItem, each SARibbonPanelItem contains a widget, and the layout of SARibbonPanel
 * @details is based on SARibbonPanelItem
 * @details Action without window will generate a SARibbonToolButton internally
 * \endif
 *
 * \if CHINESE
 * @brief 是对panel所有子窗口的抽象，参考qt的toolbar
 * @details 参考qt的toolbar，panel所有子窗口内容都通过QAction进行抽象，包括gallery这些窗口，也是通过QAction进行抽象
 * @details QAction最终会转换为SARibbonPanelItem，每个SARibbonPanelItem都含有一个widget，SARibbonPanel的布局
 * @details 就基于SARibbonPanelItem
 * @details 无窗口的action会在内部生成一个SARibbonToolButton
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonPanelItem : public QWidgetItem, public SARibbon::Core::SARibbonAbstractLayoutItem
{
public:
	/**
	 * \if ENGLISH
	 * @brief Defines the row proportion, there are three types of proportions in ribbon: large, medium and small
	 * \endif
	 *
	 * \if CHINESE
	 * @brief 定义了行的占比，ribbon中有large，media和small三种占比
	 * \endif
	 */
	// 计划 02 S1：枚举本体已提升至 SARibbon::Core::SARibbonRowProportion（core/global/SARibbonEnums.h）。
	// 类作用域的 using 声明无法引入命名空间枚举符（MSVC C2886/标准 [namespace.udecl]，
	// 计划 round3 断言有误，见 NOTES B21），改用类型别名 + static constexpr 成员，
	// SARibbonPanelItem::Large / 类内裸名 / 隐式 int 转换三类存量用法全部保持可编译。
	using RowProportion = SARibbon::Core::SARibbonRowProportion;
	static constexpr RowProportion None   = SARibbon::Core::None;   ///< Undefined proportion, judged by expandingDirections
	static constexpr RowProportion Large  = SARibbon::Core::Large;  ///< Large proportion, fills the entire panel height
	static constexpr RowProportion Medium = SARibbon::Core::Medium; ///< Medium proportion, only works in ThreeRowMode
	static constexpr RowProportion Small  = SARibbon::Core::Small;  ///< Small proportion, occupies one row
	// Constructor for SARibbonPanelItem
	explicit SARibbonPanelItem(QWidget* widget);
	// Destructor for SARibbonPanelItem
	~SARibbonPanelItem();

	// Check if the item is empty
	bool isEmpty() const Q_DECL_OVERRIDE;

	// Contract + QLayoutItem same-signature virtuals: explicit override disambiguates
	// the two base declarations (no unique final overrider otherwise), plan-02 S5.1-1
	QSize sizeHint() const Q_DECL_OVERRIDE;
	Qt::Orientations expandingDirections() const Q_DECL_OVERRIDE;
	// Contract maximumWidth == wrapped widget's maximumWidth() (2.x item->widget()->maximumWidth()).
	// Without the override the contract default (unlimited) would hide the widget's ceiling and
	// defeat both the column cap in recalcExpandGeomArray and the expanding-panel width ceiling
	int maximumWidth() const Q_DECL_OVERRIDE;
	// Contract: Panel-side isHidden == action not visible (2.x isEmpty semantics, plan-02 S5.1-1)
	bool isHidden() const Q_DECL_OVERRIDE;
	// Contract: engine geometry application (widgets: QWidgetItem::setGeometry path)
	void applyGeometry(const QRect& rect) Q_DECL_OVERRIDE;
	// Contract stretchFactor: only the Gallery item overrides (issue #47); the
	// engine must not qobject_cast to SARibbonGallery (plan-02 S5.1-1)
	int stretchFactor() const Q_DECL_OVERRIDE;

	// plan-02 S5 Step B: rowIndex/columnIndex/isExpandItem/rowProportion live in the contract base
	// (single source of truth written by the engine); itemWillSetGeometry is a 2.x name bound
	// by reference to the contract resultGeometry so every existing consumer keeps compiling.
    QRect& itemWillSetGeometry;
    QAction* action;            /// < Record action, reference QToolBarLayoutItem
    bool customWidget;  ///< For action without window, there will actually be a SARibbonToolButton, which needs to be deleted during destruction
    // plan-07 S2: placement params live on the item, captured at add time.
    // The popup mode is owned by this placement, not by the action.
    QToolButton::ToolButtonPopupMode popupMode = QToolButton::InstantPopup;
};
#endif  // SARIBBONPANELITEM_H
