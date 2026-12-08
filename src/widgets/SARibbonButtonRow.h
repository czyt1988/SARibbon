#ifndef SARIBBONBUTTONROW_H
#define SARIBBONBUTTONROW_H
#include "SARibbonGlobal.h"
#include <QToolButton>
#include <QWidget>

class QAction;
class QMenu;

/**
 * \if ENGLISH
 * @brief Horizontal container that holds buttons or arbitrary widgets, like QToolBar without drag/float
 * @details A button row is a plain QWidget that owns an ordered list of actions. Each
 * non-widget action becomes a SARibbonToolButton(SmallButton), matching the button
 * look used inside panels. Row buttons render toolbar-style by default: icon only,
 * with the caption taking the slot when a command carries no icon (a row is the
 * replacement of the QToolBar containers, contract D11). Callers that want another
 * icon/text layout set it on the view returned by widgetForAction(). The row's
 * iconSize (default: the style's small icon size) is applied to every button it
 * creates (QToolBar semantics), so configuring it before adding actions sizes the
 * whole row. QWidgetAction entries host the caller's widget as-is and do not enter
 * the customization system (contract D6 two-level semantics).
 * @note Deliberately no setMovable/setFloatable/setOrientation/extension menu: those
 * make no sense in a fixed bar region, and folding trailing actions into an extension
 * menu is exactly what the old layout avoided for the quick access bar.
 * \endif
 *
 * \if CHINESE
 * @brief 横向按钮排容器：按顺序放按钮或任意控件，用法类似 QToolBar，但没有拖动/浮动/折叠菜单
 * @details 按钮排是一个普通 QWidget，内部维护有序的 action 列表。非 QWidgetAction 的条目
 * 生成 SARibbonToolButton(SmallButton)，与面板内按钮外观统一；条目按钮默认按工具栏方式渲染：
 * 仅显示图标，命令没有图标时改由文字占据该位置（按钮排是 QToolBar 容器的替代者，契约 D11）。
 * 需要其他图标/文字排布的调用方，在 widgetForAction() 返回的按钮上显式设置样式即可。
 * 按钮排的 iconSize（默认取样式的小图标尺寸）会套用到它新建的每个按钮上（QToolBar 语义），
 * 因此在添加 action 之前设置它即可统一整排图标大小。
 * QWidgetAction 条目直接承载调用方的控件，不进定制体系（契约 D6 两级语义）。
 * @note 刻意不提供 setMovable/setFloatable/setOrientation/扩展菜单：固定区域里没有意义；
 * "宽度不足时把末项折进扩展菜单"正是旧布局拒绝缩放快速访问栏的原因。
 * \endif
 */
class SA_RIBBON_EXPORT SARibbonButtonRow : public QWidget
{
    Q_OBJECT
    SA_RIBBON_DECLARE_PRIVATE(SARibbonButtonRow)
public:
    // Constructor
    explicit SARibbonButtonRow(QWidget* parent = nullptr);
    // Destructor
    ~SARibbonButtonRow();

    // Add an action to the end of the row
    void addAction(QAction* action);
    // Add actions to the end of the row
    void addActions(const QList< QAction* >& actions);
    // Insert an action before `before`
    void insertAction(QAction* before, QAction* action);
    // Insert actions before `before`
    void insertActions(QAction* before, const QList< QAction* >& actions);
    // Remove an action from the row
    void removeAction(QAction* action);
    // Get the ordered action list
    QList< QAction* > actions() const;
    // Get the widget that represents the action, or nullptr
    QWidget* widgetForAction(QAction* action) const;

    // Wrap a widget into a QWidgetAction and add it
    QAction* addWidget(QWidget* widget);
    // Add a separator
    QAction* addSeparator();
    // Add an action that carries a menu and set its popup mode
    void addMenuAction(QAction* menuAction, QToolButton::ToolButtonPopupMode mode = QToolButton::InstantPopup);
    // Add the menu's menuAction and set its popup mode
    QAction* addMenuAction(QMenu* menu, QToolButton::ToolButtonPopupMode mode = QToolButton::InstantPopup);

    // Get the icon size
    QSize iconSize() const;
    // Set the icon size
    void setIconSize(const QSize& size);

    // Tallest minimum height among QWidgetAction-hosted widgets (0 when none)
    int hostedWidgetMinimumHeight() const;

Q_SIGNALS:
    /**
     * \if ENGLISH
     * @brief Emitted when one of the row's action buttons is triggered
     * @param action The triggered action
     * \endif
     *
     * \if CHINESE
     * @brief 按钮排中某个 action 按钮被触发时发射
     * @param action 被触发的 action
     * \endif
     */
    void actionTriggered(QAction* action);

public:
    // Recommended size: sum of the child widths
    QSize sizeHint() const override;
    // Minimum size: same as sizeHint (no extension menu)
    QSize minimumSizeHint() const override;

protected:
    // Create/remove button views for action events
    bool event(QEvent* e) override;
    // Re-position the child views
    void resizeEvent(QResizeEvent* e) override;
};

#endif  // SARIBBONBUTTONROW_H
