#include "SARibbonPanelItem.h"
#include "SARibbonGallery.h"

/**
 * \if ENGLISH
 * @brief Constructs a SARibbonPanelItem instance
 * @param widget The widget to wrap
 * \endif
 *
 * \if CHINESE
 * @brief 构造一个 SARibbonPanelItem 实例
 * @param widget 要包装的窗口部件
 * \endif
 */
SARibbonPanelItem::SARibbonPanelItem(QWidget* widget)
    : QWidgetItem(widget), itemWillSetGeometry(resultGeometry), action(nullptr), customWidget(false)
{
}

/**
 * \if ENGLISH
 * @brief Destructor
 * \endif
 *
 * \if CHINESE
 * @brief 析构函数
 * \endif
 */
SARibbonPanelItem::~SARibbonPanelItem()
{
}

/**
 * \if ENGLISH
 * @brief Checks if the item is empty
 * @return true if the item is empty, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 检查项是否为空
 * @return 如果项为空则返回true，否则返回false
 * \endif
 */
bool SARibbonPanelItem::isEmpty() const
{
    return (action == nullptr || !action->isVisible());
}

/**
 * \if ENGLISH
 * @brief Contract isHidden: action not visible (2.x isEmpty semantics, plan-02 S5.1-1)
 * \endif
 *
 * \if CHINESE
 * @brief 契约 isHidden：action 不可见（2.x isEmpty 语义，计划 02 S5.1-1）
 * \endif
 */
bool SARibbonPanelItem::isHidden() const
{
    return isEmpty();
}

/**
 * \if ENGLISH
 * @brief Contract applyGeometry: delegate to QWidgetItem::setGeometry (plan-02 S5.1-1)
 * \endif
 *
 * \if CHINESE
 * @brief 契约 applyGeometry：转 QWidgetItem::setGeometry（计划 02 S5.1-1）
 * \endif
 */
void SARibbonPanelItem::applyGeometry(const QRect& rect)
{
    setGeometry(rect);
}

/**
 * \if ENGLISH
 * @brief Disambiguation override: forward to QWidgetItem (plan-02 S5.1-1)
 * \endif
 *
 * \if CHINESE
 * @brief 消歧覆写：转调 QWidgetItem 实现（计划 02 S5.1-1）
 * \endif
 */
QSize SARibbonPanelItem::sizeHint() const
{
    return QWidgetItem::sizeHint();
}

Qt::Orientations SARibbonPanelItem::expandingDirections() const
{
    return QWidgetItem::expandingDirections();
}

/**
 * \if ENGLISH
 * @brief Contract maximumWidth: the wrapped widget's ceiling
 * @details 2.x read item->widget()->maximumWidth() directly (QLayoutItem has no
 * maximumWidth virtual); the contract must expose the same value, otherwise the engine
 * sees "unlimited" and the expanding panel is stretched past what its content
 * (e.g. a gallery with setMaximumWidth) can absorb.
 * \endif
 *
 * \if CHINESE
 * @brief 契约 maximumWidth：包裹控件的宽度上限
 * @details 2.x 直接读 item->widget()->maximumWidth()（QLayoutItem 没有 maximumWidth 虚函数）；
 * 契约必须暴露同一个值，否则引擎看到的是“不限宽”，可扩展 panel 会被拉伸到超出内容
 * （如 setMaximumWidth 限宽的 gallery）能吸收的宽度。
 * \endif
 */
int SARibbonPanelItem::maximumWidth() const
{
    // Qt5 QLayoutItem::widget() is non-const (Qt6 adds a const overload)
    QWidget* w = const_cast< SARibbonPanelItem* >(this)->widget();
    if (!w) {
        return SARibbon::Core::SARibbonAbstractLayoutItem::UnlimitedWidth;
    }
    return w->maximumWidth();
}

/**
 * \if ENGLISH
 * @brief Contract stretchFactor: forward to SARibbonGallery when the wrapped widget is one (plan-02 S5.1-1)
 * \endif
 *
 * \if CHINESE
 * @brief 契约 stretchFactor：包裹的控件是 Gallery 时转发其拉伸系数（计划 02 S5.1-1）
 * \endif
 */
int SARibbonPanelItem::stretchFactor() const
{
    // Qt5 QLayoutItem::widget() is non-const (Qt6 adds a const overload);
    // const_cast through the base keeps the contract const-correct on both
    QWidget* w = const_cast< SARibbonPanelItem* >(this)->widget();
    if (SARibbonGallery* gallery = qobject_cast< SARibbonGallery* >(w)) {
        return gallery->stretchFactor();
    }
    return 0;
}
