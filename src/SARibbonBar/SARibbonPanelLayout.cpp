#include "SARibbonPanelLayout.h"
#include "SARibbonPanelOptionButton.h"
#include "SARibbonSeparatorWidget.h"
#include "SARibbonElementManager.h"
#include <QWidgetAction>
#include <QQueue>
#include <algorithm>
#include "SARibbonPanel.h"
#include "SARibbonPanelItem.h"
#include "SARibbonGallery.h"
#include "SARibbonQt5Compat.hpp"
#include "SARibbonUtil.h"

#ifndef SARibbonPanelLayout_DEBUG_PRINT
#define SARibbonPanelLayout_DEBUG_PRINT 0
#endif

#if SARibbonPanelLayout_DEBUG_PRINT
#include <QDebug>
// 调试插桩：日志序号 + doLayout嵌套深度，用于观察布局循环
static int s_p_debug_seq                  = 0;
static thread_local int s_p_doLayoutDepth = 0;
#endif

#if SARibbonPanelLayout_DEBUG_PRINT
#ifndef SARibbonPanelLayout_HELP_DRAW_RECT
#define SARibbonPanelLayout_HELP_DRAW_RECT(p, rect)                                                                    \
    do {                                                                                                               \
        p.save();                                                                                                      \
        QPen _pen(Qt::DashLine);                                                                                       \
        _pen.setColor(Qt::blue);                                                                                       \
        p.setPen(_pen);                                                                                                \
        p.setBrush(QBrush());                                                                                          \
        p.drawRect(rect);                                                                                              \
        p.restore();                                                                                                   \
    } while (0)
#endif  // SARibbonPanelLayout_HELP_DRAW_RECT
#endif  // SARibbonPanelLayout_DEBUG_PRINT
/**
 * \if ENGLISH
 * @brief Constructs a SARibbonPanelLayout instance
 * @param p Parent widget
 * \endif
 *
 * \if CHINESE
 * @brief 构造一个 SARibbonPanelLayout 实例
 * @param p 父窗口部件
 * \endif
 */
SARibbonPanelLayout::SARibbonPanelLayout(QWidget* p) : QLayout(p), mColumnCount(0), mDirty(true)
{
    setSpacing(1);
    SARibbonPanel* tb = qobject_cast< SARibbonPanel* >(p);

    if (!tb) {
        return;
    }
}

/**
 * \if ENGLISH
 * @brief Destructor for SARibbonPanelLayout
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonPanelLayout析构函数
 * \endif
 */
SARibbonPanelLayout::~SARibbonPanelLayout()
{
    // 参考QToolBarLayout
    while (!mItems.isEmpty()) {
        SARibbonPanelItem* item = mItems.takeFirst();
        if (QWidgetAction* widgetAction = qobject_cast< QWidgetAction* >(item->action)) {
            if (item->customWidget) {
                widgetAction->releaseWidget(item->widget());
            }
        }
        delete item;
    }
}

/**
 * \if ENGLISH
 * @brief Finds the index of an action in the layout
 * @param action The action to find
 * @return The index of the action, or -1 if not found
 * \endif
 *
 * \if CHINESE
 * @brief 在布局中查找一个action的索引
 * @param action 要查找的action
 * @return action的索引，如果未找到则返回-1
 * \endif
 */
int SARibbonPanelLayout::indexByAction(QAction* action) const
{
    for (int i = 0; i < mItems.count(); ++i) {
        if (mItems.at(i)->action == action) {
            return (i);
        }
    }
    return (-1);
}

/**
 * \if ENGLISH
 * @brief Gets the SARibbonPanel that owns this layout
 * @return A pointer to the parent SARibbonPanel, or nullptr if not found
 * \endif
 *
 * \if CHINESE
 * @brief 获取拥有此布局的SARibbonPanel
 * @return 指向父SARibbonPanel的指针，如果未找到则返回nullptr
 * \endif
 */
SARibbonPanel* SARibbonPanelLayout::ribbonPanel() const
{
    return qobject_cast< SARibbonPanel* >(parentWidget());
}

/**
 * \if ENGLISH
 * @brief Adds an item to the layout (not supported)
 *
 * This layout only accepts items created from `QAction` via `insertAction`. Calling this function
 * directly will result in a warning.
 *
 * @param item The layout item to add
 * \endif
 *
 * \if CHINESE
 * @brief 向布局添加一个项目（不支持）
 *
 * 此布局仅接受通过 `insertAction` 从 `QAction` 创建的项目。直接调用此函数将导致警告。
 *
 * @param item 要添加的布局项目
 * \endif
 */
void SARibbonPanelLayout::addItem(QLayoutItem* item)
{
    Q_UNUSED(item);
    qWarning("SARibbonPanelLayout::addItem(): please use addAction() instead");
    return;
}

/**
 * \if ENGLISH
 * @brief Inserts an action at a specific index
 *
 * This is the primary method for adding content to the layout. It creates a `SARibbonPanelItem`
 * from the `QAction` and inserts it at the specified position.
 *
 * @param index The index at which to insert the action
 * @param act The action to insert
 * @param rp The row proportion for the action
 * \endif
 *
 * \if CHINESE
 * @brief 在指定索引处插入一个action
 *
 * 这是向布局添加内容的主要方法。它从 `QAction` 创建一个 `SARibbonPanelItem` 并将其插入到指定位置。
 *
 * @param index 插入action的索引
 * @param act 要插入的action
 * @param rp action的行占比
 * \endif
 */
void SARibbonPanelLayout::insertAction(int index, QAction* act, SARibbonPanelItem::RowProportion rp)
{
    index                   = qMax(0, index);
    index                   = qMin(mItems.count(), index);
    SARibbonPanelItem* item = createItem(act, rp);

    if (item) {
        mItems.insert(index, item);
        // 标记需要重新计算尺寸
        invalidate();
    }
}

/**
 * \if ENGLISH
 * @brief Sets the option action for the panel
 *
 * The option action is displayed as a button in the panel's title area.
 * Pass `nullptr` to remove the current option action.
 *
 * @param action The option action, or nullptr to remove
 * \endif
 *
 * \if CHINESE
 * @brief 为面板设置选项action
 *
 * 选项action显示在面板标题区域的一个按钮中。
 * 传入 `nullptr` 以移除当前的选项action。
 *
 * @param action 选项action，或传入nullptr以移除
 * \endif
 */
void SARibbonPanelLayout::setOptionAction(QAction* action)
{
    SARibbonPanel* p = ribbonPanel();
    if (!p) {
        return;
    }
    if (action) {
        // 创建option action
        if (nullptr == mOptionActionBtn) {
            mOptionActionBtn = RibbonSubElementFactory->createRibbonPanelOptionButton(p);
            QObject::connect(mOptionActionBtn, &SARibbonToolButton::triggered, p, &SARibbonPanel::actionTriggered);
            // 确保m_optionActionBtn在label之上
            if (mTitleLabel) {
                mTitleLabel->stackUnder(mOptionActionBtn);
            }
        }
        mOptionActionBtn->setDefaultAction(action);
        if (action->icon().isNull()) {
            mOptionActionBtn->setIcon(QIcon(":/SARibbon/image/resource/ribbonPanelOptionButton.png"));
        }
        // 标记需要重新计算尺寸
        invalidate();
    } else {
        // 取消option action
        if (mOptionActionBtn) {
            mOptionActionBtn->hide();
            mOptionActionBtn->deleteLater();
            mOptionActionBtn = nullptr;
            // 标记需要重新计算尺寸
            invalidate();
        }
    }
}

/**
 * \if ENGLISH
 * @brief Checks if an option action is set
 * @return true if an option action exists; otherwise false
 * \endif
 *
 * \if CHINESE
 * @brief 检查是否设置了选项action
 * @return 如果存在选项action则返回true；否则返回false
 * \endif
 */
bool SARibbonPanelLayout::isHaveOptionAction() const
{
    return (mOptionActionBtn != nullptr);
}

/**
 * \if ENGLISH
 * @brief Retrieves the item at the specified index
 * @param index The index of the item
 * @return The layout item, or nullptr if index is invalid
 * \endif
 *
 * \if CHINESE
 * @brief 获取指定索引处的项目
 * @param index 项目的索引
 * @return 布局项目，如果索引无效则返回nullptr
 * \endif
 */
QLayoutItem* SARibbonPanelLayout::itemAt(int index) const
{
    if ((index < 0) || (index >= mItems.count())) {
        return (nullptr);
    }
    return (mItems.at(index));
}

/**
 * \if ENGLISH
 * @brief Removes and returns the item at the specified index
 * @param index The index of the item to remove
 * @return The removed layout item, or nullptr if index is invalid
 * \endif
 *
 * \if CHINESE
 * @brief 移除并返回指定索引处的项目
 * @param index 要移除的项目的索引
 * @return 被移除的布局项目，如果索引无效则返回nullptr
 * \endif
 */
QLayoutItem* SARibbonPanelLayout::takeAt(int index)
{
    if ((index < 0) || (index >= mItems.count())) {
        return (nullptr);
    }
    SARibbonPanelItem* item = mItems.takeAt(index);

    QWidgetAction* widgetAction = qobject_cast< QWidgetAction* >(item->action);

    if ((widgetAction != 0) && item->customWidget) {
        widgetAction->releaseWidget(item->widget());
    } else {
        // destroy the QToolButton/QToolBarSeparator
        item->widget()->hide();
        item->widget()->deleteLater();
    }
    // Remove from cache to prevent stale entries
    mButtonSizeHintCache.remove(item->widget());

    invalidate();
    return (item);
}

/**
 * \if ENGLISH
 * @brief Gets the number of items in the layout
 * @return The item count
 * \endif
 *
 * \if CHINESE
 * @brief 获取布局中项目的数量
 * @return 项目数量
 * \endif
 */
int SARibbonPanelLayout::count() const
{
    return (mItems.count());
}

/**
 * \if ENGLISH
 * @brief Checks if the layout is empty
 * @return true if the layout has no items; otherwise false
 * \endif
 *
 * \if CHINESE
 * @brief 检查布局是否为空
 * @return 如果布局没有项目则返回true；否则返回false
 * \endif
 */
bool SARibbonPanelLayout::isEmpty() const
{

    return (mItems.isEmpty());
}

/**
 * \if ENGLISH
 * @brief Invalidates the layout, marking it as dirty
 *
 * This forces a recalculation of the layout geometry on the next update.
 *
 * \endif
 *
 * \if CHINESE
 * @brief 使布局失效，将其标记为“脏”
 *
 * 这会强制在下次更新时重新计算布局几何形状。
 *
 * \endif
 */
void SARibbonPanelLayout::invalidate()
{
#if SARibbonPanelLayout_DEBUG_PRINT
    // 注意：布局构造/析构早期也会触发invalidate，此时面板可能处于半构造状态，
    // 严禁访问面板成员函数（如panelName()会解引用尚未初始化的d_ptr），只取objectName()
    QWidget* pw = parentWidget();
    qDebug() << "[seq" << ++s_p_debug_seq << "] SARibbonPanelLayout::invalidate() [" << this << "] panel=" << pw
             << " obj=\"" << (pw ? pw->objectName() : QString()) << "\", inDoLayout=" << mInDoLayout
             << (mInDoLayout ? "  <== invalidate DURING doLayout (loop fuel!)" : "");
#endif
    mDirty = true;
    mButtonSizeHintCache.clear();
    mButtonSizeHintCacheLargeHeight = -1;
    QLayout::invalidate();
}

/**
 * \if ENGLISH
 * @brief Returns the directions in which the layout can expand
 * @return The expanding directions (always Qt::Horizontal for this layout)
 * \endif
 *
 * \if CHINESE
 * @brief 返回布局可以扩展的方向
 * @return 扩展方向（此布局始终为Qt::Horizontal）
 * \endif
 */
Qt::Orientations SARibbonPanelLayout::expandingDirections() const
{
    return (Qt::Horizontal);
}

/**
 * \if ENGLISH
 * @brief Gets the minimum size of the layout
 * @return The minimum size
 * \endif
 *
 * \if CHINESE
 * @brief 获取布局的最小尺寸
 * @return 最小尺寸
 * \endif
 */
QSize SARibbonPanelLayout::minimumSize() const
{
    if (mDirty) {
        const_cast< SARibbonPanelLayout* >(this)->updateGeomArray();
    }
    return (mSizeHint);
}

/**
 * \if ENGLISH
 * @brief Gets the size hint of the layout
 * @return The size hint
 * \endif
 *
 * \if CHINESE
 * @brief 获取布局的尺寸提示
 * @return 尺寸提示
 * \endif
 */
QSize SARibbonPanelLayout::sizeHint() const
{
    if (mDirty) {
        const_cast< SARibbonPanelLayout* >(this)->updateGeomArray();
    }
#if SARibbonPanelLayout_DEBUG_PRINT
    if (SARibbonPanel* panel = ribbonPanel()) {
        qDebug() << "| |-SARibbonPanelLayout sizeHint,sizeHint = " << mSizeHint;
    }
#endif
    return (mSizeHint);
}

/**
 * \if ENGLISH
 * @brief Retrieves the SARibbonPanelItem associated with an action
 * @param action The action to query
 * @return The associated item, or nullptr if not found
 * \endif
 *
 * \if CHINESE
 * @brief 获取与action关联的SARibbonPanelItem
 * @param action 要查询的action
 * @return 关联的项目，如果未找到则返回nullptr
 * \endif
 */
SARibbonPanelItem* SARibbonPanelLayout::panelItem(QAction* action) const
{
    int index = indexByAction(action);

    if (index >= 0) {
        return (mItems[ index ]);
    }
    return (nullptr);
}

/**
 * \if ENGLISH
 * @brief Gets the last item added to the layout
 * @return The last item, or nullptr if the layout is empty
 * \endif
 *
 * \if CHINESE
 * @brief 获取最后添加到布局的项目
 * @return 最后一个项目，如果布局为空则返回nullptr
 * \endif
 */
SARibbonPanelItem* SARibbonPanelLayout::lastItem() const
{
    if (mItems.isEmpty()) {
        return (nullptr);
    }
    return (mItems.last());
}

/**
 * \if ENGLISH
 * @brief Gets the widget associated with the last item
 * @return The widget, or nullptr if not found
 * \endif
 *
 * \if CHINESE
 * @brief 获取与最后一个项目关联的窗口部件
 * @return 窗口部件，如果未找到则返回nullptr
 * \endif
 */
QWidget* SARibbonPanelLayout::lastWidget() const
{
    SARibbonPanelItem* item = lastItem();

    if (item) {
        return (item->widget());
    }
    return (nullptr);
}

/**
 * \if ENGLISH
 * @brief Moves an item from one index to another
 * @param from The current index of the item
 * @param to The new index for the item
 * \endif
 *
 * \if CHINESE
 * @brief 将一个项目从一个索引移动到另一个索引
 * @param from 项目的当前索引
 * @param to 项目的新索引
 * \endif
 */
void SARibbonPanelLayout::move(int from, int to)
{
    if (from == to) {
        return;
    }
    if (to < 0) {
        to = 0;
    }
    if (to >= count()) {
        to = count() - 1;
    }
    mItems.move(from, to);
    invalidate();
}

/**
 * \if ENGLISH
 * @brief Checks if the layout needs to be relayouted
 * @return true if the layout is dirty and needs relayouting, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 判断是否需要重新布局
 * @return 如果布局需要重新布局则返回true，否则返回false
 * \endif
 */
bool SARibbonPanelLayout::isDirty() const
{
    return (mDirty);
}

/**
 * \if ENGLISH
 * @brief Updates the geometry array using the current geometry
 * \endif
 *
 * \if CHINESE
 * @brief 使用当前几何形状更新几何数组
 * \endif
 */
void SARibbonPanelLayout::updateGeomArray()
{
    // 优先使用最近一次setGeometry传入的矩形：QLayout::geometry()在部分路径下可能返回无效矩形，
    // 而布局高度必须与真正排布子控件时使用的高度保持一致
    if (mLastLayoutRect.width() > 0 && mLastLayoutRect.height() > 0) {
        updateGeomArray(mLastLayoutRect);
    } else {
        updateGeomArray(geometry());
    }
}

/**
 * \if ENGLISH
 * @brief Invalidate all cached button sizeHints
 * @details Clears the entire button sizeHint cache, forcing recalculation on next updateGeomArray call
 * \endif
 *
 * \if CHINESE
 * @brief 使所有缓存的按钮sizeHint失效
 * @details 清除整个按钮sizeHint缓存，下次调用updateGeomArray时将重新计算
 * \endif
 */
void SARibbonPanelLayout::invalidateButtonSizeHintCache()
{
    mButtonSizeHintCache.clear();
}

/**
 * \if ENGLISH
 * @brief Invalidate cached sizeHint for a specific widget
 * @param w The widget whose cached sizeHint should be removed
 * \endif
 *
 * \if CHINESE
 * @brief 使指定窗口部件的缓存sizeHint失效
 * @param w 要移除缓存sizeHint的窗口部件
 * \endif
 */
void SARibbonPanelLayout::invalidateButtonSizeHintCache(QWidget* w)
{
    mButtonSizeHintCache.remove(w);
}

/**
 * \if ENGLISH
 * @brief Lays out all actions
 * \endif
 *
 * \if CHINESE
 * @brief 布局所有action
 * \endif
 */
void SARibbonPanelLayout::doLayout()
{
#if SARibbonPanelLayout_DEBUG_PRINT
    ++s_p_doLayoutDepth;
    struct DebugDoLayoutGuard
    {
        ~DebugDoLayoutGuard()
        {
            --s_p_doLayoutDepth;
        }
    } debugGuard;
    // doLayout执行时面板必然已构造完成，但统一使用objectName避免任何半构造访问风险
    QWidget* debugPanel = parentWidget();
    qDebug() << "[seq" << ++s_p_debug_seq << "] --> SARibbonPanelLayout::doLayout() [" << this << "] panel=" << debugPanel
             << " obj=\"" << (debugPanel ? debugPanel->objectName() : QString()) << "\", dirty=" << mDirty
             << ", doLayoutDepth=" << s_p_doLayoutDepth;
#endif
    // 重入守卫标志：本函数内对子控件执行show()/hide()时，Qt会同步向上activate本布局，
    // setGeometry()检测到此标志后会跳过该同步重入（几何已是目标值，Qt随后会投递LayoutRequest）
    struct InDoLayoutGuard
    {
        SARibbonPanelLayout* self;
        ~InDoLayoutGuard()
        {
            self->mInDoLayout = false;
        }
    } inDoLayoutGuard { this };
    mInDoLayout = true;
    if (isDirty()) {
        updateGeomArray();
    }
    QWidget* par = parentWidget();
    if (!par) {
        return;
    }
    QList< QWidget* > showWidgets, hideWidgets;
    for (SARibbonPanelItem* item : sa_as_const(mItems)) {
        if (item->isEmpty()) {
            hideWidgets << item->widget();
        } else {
            // 在category发现item->setGeometry有点奇怪的现象，这里统一使用item->widget->setgeo
            // item->setGeometry(item->itemWillSetGeometry);
            if (item->widget()) {
                item->widget()->setGeometry(item->itemWillSetGeometry);
            }
            showWidgets << item->widget();
        }
    }

    // 不在上面那里进行show和hide因为这会触发SARibbonPanelLayout的重绘，导致循环绘制，非常影响效率
    // 注意：必须用isHidden()判断而不能用isVisible()。isVisible()受祖先控件可见性影响，
    // 当布局发生在窗口显示之前时isVisible()恒为false，会跳过hide()导致控件未打上显式隐藏标记，
    // 窗口显示后该控件将携带旧几何残留显示
    for (QWidget* w : sa_as_const(showWidgets)) {
        if (w->isHidden()) {
#if SARibbonPanelLayout_DEBUG_PRINT
            // 真实的hidden->show迁移会触发QWidgetPrivate::setVisible->updateGeometry_helper(true)
            // ->同步invalidate父布局(本布局)并触发activate重入，这是循环的燃料
            qDebug() << "[seq" << ++s_p_debug_seq << "]     show(" << w->metaObject()->className() << ",\""
                     << w->objectName() << "\") " << w;
#endif
            w->show();
        }
    }
    for (QWidget* w : sa_as_const(hideWidgets)) {
        if (!w->isHidden()) {
#if SARibbonPanelLayout_DEBUG_PRINT
            qDebug() << "[seq" << ++s_p_debug_seq << "]     hide(" << w->metaObject()->className() << ",\""
                     << w->objectName() << "\") " << w;
#endif
            w->hide();
        }
    }

    // 布局label
    if (mTitleLabel) {
        if (isEnableShowPanelTitle()) {
            mTitleLabel->setGeometry(mTitleLabelGeometry);
            if (!mTitleLabel->isVisibleTo(par)) {
                mTitleLabel->show();
            }
        } else {
            if (mTitleLabel->isVisibleTo(par)) {
                mTitleLabel->hide();
            }
        }
    }
    // 布局m_optionActionBtn
    if (mOptionActionBtn) {
        if (!mOptionActionBtn->isVisibleTo(par)) {
            mOptionActionBtn->show();
        }
        mOptionActionBtn->setGeometry(mOptionActionBtnGeometry);
        mOptionActionBtn->setIconSize(QSize(mOptionActionBtnGeometry.width(), mOptionActionBtnGeometry.height()));
    }
}

/**
 * \if ENGLISH
 * @brief Converts an action to an item
 *
 * This function references QToolBarItem *QToolBarLayout::createItem(QAction *action)
 *
 * For regular QAction, this function creates a SARibbonToolButton. The type of SARibbonToolButton
 * is determined by SARibbonPanelItem::RowProportion.
 *
 * @param action The action to convert
 * @param rp Row proportion
 * @return The converted SARibbonPanelItem
 * @note Each SARibbonPanelItem will eventually carry a widget. If a QWidgetAction is passed,
 * it will directly use the widget carried by QWidgetAction. Otherwise, it will internally generate a SARibbonToolButton.
 * \endif
 *
 * \if CHINESE
 * @brief 把action转换为item
 *
 * 此函数参考QToolBarItem *QToolBarLayout::createItem(QAction *action)
 *
 * 对于普通QAction，此函数会创建SARibbonToolButton，SARibbonToolButton的类型参考SARibbonPanelItem::RowProportion，
 * @param action 要转换的action
 * @param rp 行高占比情况
 * @return 转换的SARibbonPanelItem
 * @note 每个SARibbonPanelItem最终都会携带一个widget，传入的是QWidgetAction的话，会直接使用QWidgetAction带的widget，
 * 否则会内部生成一个SARibbonToolButton
 * \endif
 */
SARibbonPanelItem* SARibbonPanelLayout::createItem(QAction* action, SARibbonPanelItem::RowProportion rp)
{
    bool customWidget    = false;
    QWidget* widget      = nullptr;
    SARibbonPanel* panel = qobject_cast< SARibbonPanel* >(parentWidget());

    if (!panel) {
        // 在没有panel这个函数会返回nullptr
        return (nullptr);
    }
    if (QWidgetAction* widgetAction = qobject_cast< QWidgetAction* >(action)) {
        widget = widgetAction->requestWidget(panel);
        if (widget != nullptr) {
            widget->setAttribute(Qt::WA_LayoutUsesWidgetRect);
            customWidget =
                true;  // 标记为true，在移除的时候是不会对这个窗口进行删除，false默认会进行删除如SARibbonSeparatorWidget和SARibbonToolButton
            // 明确设置父对象，确保 releaseWidget 时能正确工作
            widget->setParent(panel);
        }
    } else if (action->isSeparator()) {
        SARibbonSeparatorWidget* sep = RibbonSubElementFactory->createRibbonSeparatorWidget(panel);
        widget                       = sep;
    }
    // 不是widget，自动生成SARibbonToolbutton
    if (!widget) {
        SARibbonToolButton::RibbonButtonType buttonType =
            ((rp == SARibbonPanelItem::Large) ? SARibbonToolButton::LargeButton : SARibbonToolButton::SmallButton);

        SARibbonToolButton* button = RibbonSubElementFactory->createRibbonToolButton(panel);
        button->setFocusPolicy(Qt::NoFocus);
        button->setButtonType(buttonType);
        button->setDefaultAction(action);
        button->setIconSize(mSmallToolButtonIconSize);
        button->setLargeIconSize(mLargeToolButtonIconSize);
        button->setEnableWordWrap(isEnableWordWrap());
        button->setButtonMaximumAspectRatio(mButtonMaximumAspectRatio);
        button->setLargeButtonMinimumWidthRatio(mLargeButtonMinWidthRatio);
        // 属性设置
        QToolButton::ToolButtonPopupMode popMode = SARibbonPanel::getActionToolButtonPopupModeProperty(action);
        button->setPopupMode(popMode);
        // 根据QAction的属性设置按钮的大小

        QObject::connect(button, &SARibbonToolButton::triggered, panel, &SARibbonPanel::actionTriggered);
        // automation 标识同步（issue #121）：action 有 objectName 则继承，否则以 action 文本兜底；
        // 用户在按钮上手工设置的名字仅在 action 两个来源都为空时保留
        if (!action->objectName().isEmpty()) {
            button->setObjectName(action->objectName());
        } else if (!action->text().isEmpty()) {
            button->setObjectName(action->text());
        }
        if (button->accessibleName().isEmpty() && !action->text().isEmpty()) {
            button->setAccessibleName(action->text());
        }
        widget = button;
    }
    // 这时总会有widget
    widget->hide();
    SARibbonPanelItem* result = new SARibbonPanelItem(widget);

    result->rowProportion = rp;
    result->customWidget  = customWidget;
    result->action        = action;
    return (result);
}

/**
 * \if ENGLISH
 * @brief Updates the geometry array
 * @param setrect The rectangle to update
 * \endif
 *
 * \if CHINESE
 * @brief 更新尺寸
 * @param setrect 要更新的矩形
 * \endif
 */
void SARibbonPanelLayout::updateGeomArray(const QRect& setrect)
{
    SARibbonPanel* panel = qobject_cast< SARibbonPanel* >(parentWidget());

    if (!panel) {
        return;
    }

    const int height     = setrect.height();
    const QMargins& mag  = contentsMargins();
    const int spacing    = this->spacing();
    const int spacingRow = 1;  // 高度间距，也就是行间距，不同行之间的距离
    int x                = mag.left();
    const int yBegin     = mag.top();
    int titleH           = (mTitleHeight >= 0) ? mTitleHeight : 0;  // 防止负数影响
    int titleSpace       = (mTitleHeight >= 0) ? mTitleSpace : 0;   // 对于没有标题的情况，spacing就不生效
    if (!isEnableShowPanelTitle()) {
        titleH     = 0;
        titleSpace = 0;
    }
    // 获取panel的布局模式 3行或者2行
    //  rowcount 是ribbon的行，有2行和3行两种
    const short rowCount = (panel->panelLayoutMode() == SARibbonPanel::ThreeRowMode) ? 3
                      : (panel->panelLayoutMode() == SARibbonPanel::TwoRowMode) ? 2
                      : 1;
    // largeHeight是对应large占比的高度。setrect无效时（布局尚未获得几何）用panel控件高度兜底，
    // 保证首次sizeHint仍然能按字号推算出合理的大按钮高度
    const int layoutHeight = (height > 0) ? height : panel->height();
    const int largeHeight  = qMax(layoutHeight - mag.bottom() - mag.top() - titleH - titleSpace, 2);  // 大按钮高度不小于2

    mLargeHeight       = largeHeight;
    mHasLayoutGeometry = (setrect.width() > 0 && height > 0);
    // sizeHint缓存和大按钮高度绑定：高度变化（panel首次获得真实几何、调整category高度或
    // panel标题高度等）时必须丢弃缓存，否则按钮宽度会一直沿用旧高度算出来的结果
    if (largeHeight != mButtonSizeHintCacheLargeHeight) {
        mButtonSizeHintCache.clear();
        mButtonSizeHintCacheLargeHeight = largeHeight;
    }
    // 计算smallHeight的高度
    const int smallHeight = qMax((largeHeight - (rowCount - 1) * spacingRow) / rowCount, 1);
    // Medium行的y位置
    const int yMediumRow0 = (2 == rowCount) ? yBegin : (yBegin + ((largeHeight - 2 * smallHeight) / 3));
    const int yMediumRow1 = (2 == rowCount) ? (yBegin + smallHeight + spacingRow)
                                            : (yBegin + ((largeHeight - 2 * smallHeight) / 3) * 2 + smallHeight);
    // Small行的y位置
    const int ySmallRow0 = yBegin;
    const int ySmallRow1 = yBegin + smallHeight + spacingRow;
    const int ySmallRow2 = yBegin + 2 * (smallHeight + spacingRow);
    // row用于记录下个item应该属于第几行，item->rowIndex用于记录当前处于第几行，
    // item->rowIndex主要用于SARibbonPanelItem::Medium
    short row  = 0;
    int column = 0;
    // 记录每列最大的宽度
    int columMaxWidth = 0;
    // 记录总宽度
    int totalWidth = 0;

    int itemCount = mItems.count();

#if SARibbonPanelLayout_DEBUG_PRINT
    QString debug_print__log__;
#endif
    // 本列第一、二行占比
    SARibbonPanelItem::RowProportion thisColumnRP0 = SARibbonPanelItem::None;
    SARibbonPanelItem* lastGeomItem                = nullptr;  // 记录最后一个设置位置的item
    for (int i = 0; i < itemCount; ++i) {
        SARibbonPanelItem* item = mItems.at(i);
        if (item->isEmpty()) {
            // 如果是hide就直接跳过
            item->rowIndex    = -1;
            item->columnIndex = -1;
            continue;
        }
        // 当开始新的一列时，重置列宽
        if (row == 0) {
            columMaxWidth = 0;
        }
        // Use cached sizeHint to avoid repeated recalculations during resize
        QSize hint;
        QWidget* hintWidget = item->widget();
        auto cacheIt = mButtonSizeHintCache.find(hintWidget);
        if (cacheIt != mButtonSizeHintCache.end()) {
            hint = cacheIt.value();
        } else {
            hint = item->sizeHint();
            mButtonSizeHintCache[hintWidget] = hint;
        }
        // SingleRowMode：所有item在同一行，横向排列
        if (1 == rowCount) {
            item->rowIndex            = 0;
            item->columnIndex         = column;
            item->itemWillSetGeometry = QRect(x, yBegin, hint.width(), smallHeight);
            columMaxWidth             = hint.width();
            x += (columMaxWidth + spacing);
            row           = 0;
            columMaxWidth = 0;
            ++column;
            lastGeomItem = item;
            continue;
        }
#if SARibbonPanelLayout_DEBUG_PRINT
        if (SARibbonToolButton* tb = qobject_cast< SARibbonToolButton* >(item->widget())) {
            auto ss__ = tb->sizeHint();
            debug_print__log__ += QString("| | |-[%1]SARibbonToolButton.sizeHint=(%2,%3),ButtonText=%4\n")
                                      .arg(i)
                                      .arg(ss__.width())
                                      .arg(ss__.height())
                                      .arg(tb->text());
        }
#endif
        Qt::Orientations exp = item->expandingDirections();
        SARibbonPanelItem::RowProportion rp = item->rowProportion;
        if (SARibbonPanelItem::None == rp) {
            // 为定义行占比但是垂直扩展，就定义为Large占比，否则就是small占比
            if (exp & Qt::Vertical) {
                rp = SARibbonPanelItem::Large;
            } else {
                rp = SARibbonPanelItem::Small;
            }
        }
        // 开始根据占比和layoutmode来布局
        switch (rp) {
        case SARibbonPanelItem::Large: {
            // ！！在Large，如果不是处于新列的第一行，就需要进行换列处理
            // 把large一直设置在下一列的开始
            if (row != 0) {
                x += (columMaxWidth + spacing);
                ++column;
            }
            //
            item->rowIndex            = 0;
            item->columnIndex         = column;
            item->itemWillSetGeometry = QRect(x, yBegin, hint.width(), largeHeight);
            columMaxWidth             = hint.width();
            // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
            x += (columMaxWidth + spacing);
            row           = 0;
            columMaxWidth = 0;
            ++column;
        } break;

        case SARibbonPanelItem::Medium: {
            // 2行模式下Medium和small等价
            if (2 == rowCount) {
                if (0 == row) {
                    item->rowIndex            = 0;
                    item->columnIndex         = column;
                    item->itemWillSetGeometry = QRect(x, yMediumRow0, hint.width(), smallHeight);
                    thisColumnRP0             = SARibbonPanelItem::Medium;
                    columMaxWidth             = hint.width();
                    // 下个row为1
                    row = 1;
                    // x不变
                } else {
                    item->rowIndex            = 1;
                    item->columnIndex         = column;
                    item->itemWillSetGeometry = QRect(x, yMediumRow1, hint.width(), smallHeight);
                    // 和上个进行比较得到最长宽度
                    columMaxWidth = qMax(columMaxWidth, hint.width());
                    // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
                    x += (columMaxWidth + spacing);
                    row           = 0;
                    columMaxWidth = 0;
                    ++column;
                }
            } else {
                // 3行模式
                if (0 == row) {
                    item->rowIndex            = 0;
                    item->columnIndex         = column;
                    item->itemWillSetGeometry = QRect(x, yMediumRow0, hint.width(), smallHeight);
                    thisColumnRP0             = SARibbonPanelItem::Medium;
                    columMaxWidth             = hint.width();
                    row                       = 1;
                    // x不变
                } else if (1 == row) {
                    item->rowIndex            = 1;
                    item->columnIndex         = column;
                    item->itemWillSetGeometry = QRect(x, yMediumRow1, hint.width(), smallHeight);
                    columMaxWidth             = qMax(columMaxWidth, hint.width());
                    // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
                    x += (columMaxWidth + spacing);
                    row           = 0;
                    columMaxWidth = 0;
                    ++column;
                } else {
                    // 这种模式一般情况会发生在当前列前两行是Small，添加了一个Medium
                    // 这时需要先换列
                    // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
                    x += (columMaxWidth + spacing);
                    ++column;
                    // 换列后此时等价于0 == row
                    item->rowIndex            = 0;
                    item->columnIndex         = column;
                    item->itemWillSetGeometry = QRect(x, yMediumRow0, hint.width(), smallHeight);
                    thisColumnRP0             = SARibbonPanelItem::Medium;
                    columMaxWidth             = hint.width();
                    row                       = 1;
                }
            }
        } break;

        case SARibbonPanelItem::Small: {
            if (0 == row) {
                // 第一行
                item->rowIndex            = 0;
                item->columnIndex         = column;
                item->itemWillSetGeometry = QRect(x, ySmallRow0, hint.width(), smallHeight);
                thisColumnRP0             = SARibbonPanelItem::Small;
                columMaxWidth             = hint.width();
                // 下个row为1
                row = 1;
                // x不变
            } else if (1 == row) {
                // 第二行
                item->rowIndex            = 1;
                item->columnIndex         = column;
                item->itemWillSetGeometry = QRect(x, ySmallRow1, hint.width(), smallHeight);
                if ((3 == rowCount) && (SARibbonPanelItem::Medium == thisColumnRP0)) {
                    // 三行模式，并且第一行是Medium
                    item->itemWillSetGeometry = QRect(x, yMediumRow1, hint.width(), smallHeight);
                }
                // 和上个进行比较得到最长宽度
                columMaxWidth = qMax(columMaxWidth, hint.width());
                // 这里要看两行还是三行，确定是否要换列
                if (2 == rowCount) {
                    // 两行模式，换列
                    // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
                    x += (columMaxWidth + spacing);
                    row           = 0;
                    columMaxWidth = 0;
                    ++column;
                } else {
                    // 三行模式，继续增加行数
                    row = 2;
                    // x不变
                }
                if ((3 == rowCount) && (SARibbonPanelItem::Medium == thisColumnRP0)) {
                    // 三行模式，并且第一行是Medium，换列
                    // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
                    x += (columMaxWidth + spacing);
                    row           = 0;
                    columMaxWidth = 0;
                    ++column;
                }
            } else {
                // 第三行
                item->rowIndex            = 2;
                item->columnIndex         = column;
                item->itemWillSetGeometry = QRect(x, ySmallRow2, hint.width(), smallHeight);
                // 和上个进行比较得到最长宽度
                columMaxWidth = qMax(columMaxWidth, hint.width());
                // 换列，x自动递增到下个坐标，列数增加，行数归零，最大列宽归零
                x += (columMaxWidth + spacing);
                row           = 0;
                columMaxWidth = 0;
                ++column;
            }
        } break;

        default:
            // 不可能出现
            break;
        }
        lastGeomItem = item;
    }
    // 最后一个元素，更新列数
    //  2022-06-20 此句本来在循环里面，如果最后一个元素隐藏，会导致无法到达此判断导致异常
    if (lastGeomItem) {  // 最后一个元素，更新totalWidth
        if (lastGeomItem->columnIndex != column) {
            // 说明最后一个元素处于最后位置，触发了换列，此时真实列数需要减1，直接等于column索引
            mColumnCount = column;
            // 由于最后一个元素触发了换列，x值是新一列的位置，直接作为totalWidth要减去已经加入的spacing
            totalWidth = x - spacing + mag.right();
        } else {
            // 说明最后一个元素处于非最后位置，没有触发下一个换列，此时真实列数等于column索引+1
            mColumnCount = column + 1;
            // 由于最后一个元素未触发换列，需要计算totalWidth
            totalWidth = x + columMaxWidth + mag.right();
        }
    }

    // 在设置完所有窗口后，再设置扩展属性的窗口
    if (totalWidth < setrect.width() && (setrect.width() - totalWidth) > 10) {
        // 说明可以设置扩展属性的窗口
        recalcExpandGeomArray(setrect);
    }
    // 布局label
    const int yTitleBegin      = qMax(height - mag.bottom() - titleH, 1);
    bool isTitleWidthThanPanel = false;
    if (isEnableShowPanelTitle() && mTitleLabel) {
        mTitleLabelGeometry.setRect(mag.left(), yTitleBegin, setrect.width() - mag.left() - mag.right(), titleH);
        // 这里要确认标题宽度是否大于totalWidth，如果大于，则要把标题的宽度作为totalwidth
        QFontMetrics fm = mTitleLabel->fontMetrics();
        int textWidth   = SA::compat::horizontalAdvance(fm, panel->panelName());
        textWidth += 4;
        if (totalWidth < textWidth) {
            totalWidth            = textWidth;
            isTitleWidthThanPanel = true;  // 说明标题的长度大于按钮布局的长度
        }
    }
    // 布局optionActionButton

    if (isHaveOptionAction()) {
        QSize optBtnSize = optionActionButtonSize();
        if (isEnableShowPanelTitle()) {
            // 有标题
            mOptionActionBtnGeometry.setRect(
                mTitleLabelGeometry.right() - mTitleLabelGeometry.height(),
                mTitleLabelGeometry.y(),
                mTitleLabelGeometry.height(),
                mTitleLabelGeometry.height()
            );

            // 特殊情况，如果panel的标题长度大于totalWidth，那么说明totalWidth比较短
            // 这时候，optionActionBtn的宽度要加上到标题宽度上
            if (isTitleWidthThanPanel) {
                // 由于文字是居中对齐，因此要扩展2个按钮的宽度
                totalWidth += (2 * titleH);
            }
        } else {
            // 无标题
            mOptionActionBtnGeometry.setRect(
                setrect.right() - optBtnSize.width() - mag.right(),
                setrect.bottom() - optBtnSize.height() - mag.bottom(),
                optBtnSize.width(),
                optBtnSize.height()
            );
            totalWidth += optBtnSize.width();
        }
    }

    /**
     * \if ENGLISH
     * @brief Handle RTL mirroring for all layout elements
     * @details In RTL mode, all x coordinates are mirrored horizontally across the panel width.
     *          Button columns are reversed, option button moves to the left, and title aligns right.
     * \endif
     * 
     * \if CHINESE
     * @brief 处理所有布局元素的RTL镜像
     * @details 在RTL模式下，所有x坐标沿面板宽度水平镜像。按钮列反转，选项按钮移动到左侧，标题右对齐。
     * \endif
     */
    if (SA::saIsRTL()) {
        // Mirror all panel items' x coordinates
        for (SARibbonPanelItem* item : sa_as_const(mItems)) {
            if (!item->isEmpty()) {
                int mirroredX = SA::saMirrorX(
                    item->itemWillSetGeometry.x(),
                    setrect.width(),
                    item->itemWillSetGeometry.width()
                );
                item->itemWillSetGeometry.moveLeft(mirroredX);
            }
        }

        // Mirror option button position
        if (isHaveOptionAction()) {
            int mirroredOptX = SA::saMirrorX(
                mOptionActionBtnGeometry.x(),
                setrect.width(),
                mOptionActionBtnGeometry.width()
            );
            mOptionActionBtnGeometry.moveLeft(mirroredOptX);
        }

        // Adjust title alignment for RTL
        if (mTitleLabel && isEnableShowPanelTitle()) {
            mTitleLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        }
    } else {
        // Reset title alignment to center for LTR
        if (mTitleLabel && isEnableShowPanelTitle()) {
            mTitleLabel->setAlignment(Qt::AlignCenter | Qt::AlignVCenter);
        }
    }
    // 刷新sizeHint
    int heightHint  = SARibbonPanel::panelHeightHint(panel->fontMetrics(), panel->panelLayoutMode(), titleH);
    this->mSizeHint = QSize(totalWidth, heightHint);
    mDirty = false;
#if SARibbonPanelLayout_DEBUG_PRINT
    qDebug() << "| |-SARibbonPanelLayout updateGeomArray(" << setrect << "),panel name = " << panel->panelName()
             << "\n| | |-size hint =" << this->mSizeHint  //
             << "\n| | |-totalWidth=" << totalWidth        //
             << "\n| | |-last x=" << x                     //
             << "\n| | |-columMaxWidth=" << columMaxWidth  //
             << "\n| | |-spacing=" << spacing              //
             << "\n| | |-mag=" << mag                      //
             << "\n| | |-largeHeight=" << largeHeight      //
             << "\n| | |-smallHeight=" << smallHeight      //
        ;
    qDebug().noquote() << debug_print__log__;
#endif
}

/**
 * \if ENGLISH
 * @brief Recalculates the expand geometry array
 * @param setrect The rectangle to recalculate
 * @details This optimized version collects column width info and expand items in a single pass,
 *          eliminating the O(m*n) columnWidthInfo() calls. Uses a flag on items instead of
 *          QList::contains() for O(1) membership check.
 * \endif
 *
 * \if CHINESE
 * @brief 重新计算扩展几何数组
 * @param setrect 要重新计算的矩形
 * @details 优化版本：单次遍历同时收集列宽信息和可扩展item，消除 O(m*n) 的 columnWidthInfo() 调用。
 *          使用 item 上的标志位替代 QList::contains() 实现 O(1) 成员判断。
 * \endif
 */
void SARibbonPanelLayout::recalcExpandGeomArray(const QRect& setrect)
{
    // 计算能扩展的尺寸
    int expandwidth = setrect.width() - this->mSizeHint.width();

    if (expandwidth <= 1) {
        // 没有必要设置
        return;
    }
    // 列扩展信息
    struct _columnExpandInfo
    {
        int oldColumnWidth      = 0;   ///< 原来的列宽
        int columnMaximumWidth  = -1;  ///< 列的最大宽度
        int columnExpandedWidth = 0;   ///< 扩展后列的宽度
        int columnStretch       = 0;   ///< 列内可扩展 item 的 stretch factor 之和（0 表示参与均分）
        QList< SARibbonPanelItem* > expandItems;
    };

    // Step 1: 单次遍历同时收集列宽信息和可扩展item
    // 原代码先收集可扩展item，再对每个可扩展列调用 columnWidthInfo() 全量遍历
    // 优化后合并为一次遍历，消除 O(m*n) 嵌套遍历
    QMap< int, _columnExpandInfo > columnExpandInfo;

    for (SARibbonPanelItem* item : sa_as_const(mItems)) {
        if (item->isEmpty()) {
            continue;
        }
        QMap< int, _columnExpandInfo >::iterator ci = columnExpandInfo.find(item->columnIndex);
        if (ci == columnExpandInfo.end()) {
            ci = columnExpandInfo.insert(item->columnIndex, _columnExpandInfo());
        }
        // 收集列宽信息（替代 columnWidthInfo() 调用）
        ci.value().oldColumnWidth     = qMax(ci.value().oldColumnWidth, item->itemWillSetGeometry.width());
        ci.value().columnMaximumWidth = qMax(ci.value().columnMaximumWidth, item->widget()->maximumWidth());
        // 收集可扩展item并设置标志位
        if (item->expandingDirections() & Qt::Horizontal) {
            ci.value().expandItems.append(item);
            item->isExpandItem = true;
            // 汇总列内 SARibbonGallery 的拉伸系数（issue #47）；非 gallery 的可扩展 item 不计权重
            if (SARibbonGallery* gallery = qobject_cast< SARibbonGallery* >(item->widget())) {
                ci.value().columnStretch += gallery->stretchFactor();
            }
        }
    }

    // 移除无可扩展item的列，并验证列宽有效性
    for (QMap< int, _columnExpandInfo >::iterator i = columnExpandInfo.begin(); i != columnExpandInfo.end();) {
        if (i.value().expandItems.isEmpty()) {
            i = columnExpandInfo.erase(i);
        } else if ((i.value().oldColumnWidth <= 0) || (i.value().oldColumnWidth > i.value().columnMaximumWidth)) {
            // 重置无效列中item的标志位
            for (SARibbonPanelItem* item : sa_as_const(i.value().expandItems)) {
                item->isExpandItem = false;
            }
            i = columnExpandInfo.erase(i);
        } else {
            ++i;
        }
    }

    if (columnExpandInfo.isEmpty()) {
        // 没有需要扩展的就退出
        return;
    }

    // Step 2: 计算扩展后的列宽（直接使用预收集的列宽信息，无需调用 columnWidthInfo()）
    // 权重分配（issue #47）：全部列的 columnStretch 为 0 时退回均分增量（保持既有行为）；
    // 任一列设置过 stretchFactor 后，按"各列原宽之和 + 增量"的总宽度做加权分配，
    // 使最终宽度比接近权重比；系数为 0 的列退回原宽（不参与增量分配），
    // 整数除法的余数按权重从小到大依次补 1px，避免小权重被饿死
    int totalStretch = 0;
    int oldWidthSum  = 0;
    for (const _columnExpandInfo& info : columnExpandInfo) {
        totalStretch += info.columnStretch;
        oldWidthSum += info.oldColumnWidth;
    }

    QMap< int, int > columnExpandWidth;  // columnIndex -> 本列分得的增量宽度
    if (totalStretch <= 0) {
        // 全部为 0：均分（既有行为），余数从第一列开始依次补 1px
        const int colCount = columnExpandInfo.size();
        const int base     = expandwidth / colCount;
        int remainder      = expandwidth - base * colCount;
        for (auto i = columnExpandInfo.begin(); i != columnExpandInfo.end(); ++i) {
            columnExpandWidth[ i.key() ] = base + (remainder-- > 0 ? 1 : 0);
        }
    } else {
        // 有权重：对总宽度（原宽之和 + 增量）加权，最终宽度 ≈ 总宽 × 权重/权重和
        const int totalDistributable = oldWidthSum + expandwidth;
        int remainder                = totalDistributable;
        for (auto i = columnExpandInfo.begin(); i != columnExpandInfo.end(); ++i) {
            const int target = (i.value().columnStretch > 0)
                                   ? (i.value().columnStretch * totalDistributable) / totalStretch
                                   : i.value().oldColumnWidth;  // 0 权重列保持原宽
            const int share  = qBound(0, target - i.value().oldColumnWidth, expandwidth);
            columnExpandWidth[ i.key() ] = share;
            remainder -= (i.value().oldColumnWidth + share);
        }
        // 余数/超发补偿：按权重从小到大依次调整 1px，保证总宽不超发也不遗漏
        QList< QPair< int, int > > sortable;  // (stretch, columnIndex)
        for (auto i = columnExpandInfo.begin(); i != columnExpandInfo.end(); ++i) {
            if (i.value().columnStretch > 0) {
                sortable.append(qMakePair(i.value().columnStretch, i.key()));
            }
        }
        std::sort(sortable.begin(), sortable.end());
        int idx = 0;
        while (remainder > 0 && !sortable.isEmpty()) {
            ++columnExpandWidth[ sortable.at(idx % sortable.size()).second ];
            --remainder;
            ++idx;
        }
        idx = 0;
        while (remainder < 0 && !sortable.isEmpty()) {
            const int col = sortable.at(idx % sortable.size()).second;
            if (columnExpandWidth[ col ] > 0) {
                --columnExpandWidth[ col ];
                ++remainder;
            }
            ++idx;
            if (idx > 4 * sortable.size() * (expandwidth + oldWidthSum + 1)) {
                break;  // 防御性退出，避免理论上的死循环
            }
        }
    }

    for (QMap< int, _columnExpandInfo >::iterator i = columnExpandInfo.begin(); i != columnExpandInfo.end(); ++i) {
        int colwidth = i.value().oldColumnWidth + columnExpandWidth[ i.key() ];  // 先扩展了
        if (colwidth >= i.value().columnMaximumWidth) {
            // 过最大宽度要求
            i.value().columnExpandedWidth = i.value().columnMaximumWidth;
        } else {
            i.value().columnExpandedWidth = colwidth;
        }
    }

    // Step 3: 重新调整尺寸（使用标志位替代 contains() 调用，O(1) 判断）
    // 由于会涉及其他列的变更，因此需要所有都遍历一下
    for (auto i = columnExpandInfo.begin(); i != columnExpandInfo.end(); ++i) {
        int moveXLen = i.value().columnExpandedWidth - i.value().oldColumnWidth;
        for (SARibbonPanelItem* item : sa_as_const(mItems)) {
            if (item->isEmpty() || (item->columnIndex < i.key())) {
                // 之前的列不用管
                continue;
            }
            if (item->columnIndex == i.key()) {
                // 此列的扩展：使用标志位判断（替代 contains()）
                if (item->isExpandItem) {
                    item->itemWillSetGeometry.setWidth(i.value().columnExpandedWidth);
                    item->isExpandItem = false;  // 重置标志位
                } else {
                    // 此列不扩展的模块保持原来的尺寸
                    continue;
                }
            } else {
                // 后面的移动
                item->itemWillSetGeometry.moveLeft(item->itemWillSetGeometry.x() + moveXLen);
            }
        }
    }
#if SARibbonPanelLayout_DEBUG_PRINT
    qDebug() << "| |-SARibbonPanelLayout recalcExpandGeomArray(" << setrect << ") panelName="
             << (ribbonPanel() ? ribbonPanel()->panelName() : QString())  //
             << ",expandwidth=" << expandwidth                            //
        ;
#endif
}

/**
 * \if ENGLISH
 * @brief Calculates the width and maximum width of the window based on the column index
 * @param colindex Column index
 * @param width Returns -1 if the column does not exist
 * @param maximum Returns -1 if the column does not exist
 * \endif
 *
 * \if CHINESE
 * @brief 根据列数，计算窗口的宽度，以及最大宽度
 * @param colindex 列索引
 * @param width 如果传入没有这个列，返回-1
 * @param maximum 如果传入没有这个列，返回-1
 * \endif
 */
void SARibbonPanelLayout::columnWidthInfo(int colindex, int& width, int& maximum) const
{
    width   = -1;
    maximum = -1;
    for (SARibbonPanelItem* item : mItems) {
        if (!item->isEmpty() && (item->columnIndex == colindex)) {
            width   = qMax(width, item->itemWillSetGeometry.width());
            maximum = qMax(maximum, item->widget()->maximumWidth());
        }
    }
}

/**
 * \if ENGLISH
 * @brief Gets the panel's title label
 * @return A pointer to the SARibbonPanelLabel
 * \endif
 *
 * \if CHINESE
 * @brief 获取面板的标题标签
 * @return 指向SARibbonPanelLabel的指针
 * \endif
 */
SARibbonPanelLabel* SARibbonPanelLayout::panelTitleLabel() const
{
    return mTitleLabel;
}

/**
 * \if ENGLISH
 * @brief Sets the default icon size for tool buttons
 * @param smallSize Small icon size
 * @param largeSize Large icon size
 * @sa toolButtonIconSize
 * \endif
 *
 * \if CHINESE
 * @brief 设置工具按钮的默认图标尺寸
 * @param smallSize 小图标尺寸
 * @param largeSize 大图标尺寸
 * @sa toolButtonIconSize
 * \endif
 */
void SARibbonPanelLayout::setToolButtonIconSize(const QSize& smallSize, const QSize& largeSize)
{
    mSmallToolButtonIconSize = smallSize;
    mLargeToolButtonIconSize = largeSize;
}

/**
 * \if ENGLISH
 * @brief Gets the default icon size for tool buttons
 * @return The current icon size
 * @sa setToolButtonIconSize
 * \endif
 *
 * \if CHINESE
 * @brief 获取工具按钮的默认图标尺寸
 * @return 当前的图标尺寸
 * @sa setToolButtonIconSize
 * \endif
 */
QPair< QSize, QSize > SARibbonPanelLayout::toolButtonIconSize() const
{
    return qMakePair(mSmallToolButtonIconSize, mLargeToolButtonIconSize);
}

/**
 * \if ENGLISH
 * @brief Sets the large button icon size
 * @param largeSize Large icon size
 * \endif
 *
 * \if CHINESE
 * @brief 设置大按钮图标尺寸
 * @param largeSize 大图标尺寸
 * \endif
 */
void SARibbonPanelLayout::setLargeIconSize(const QSize& largeSize)
{
    mLargeToolButtonIconSize = largeSize;
}

/**
 * \if ENGLISH
 * @brief Gets the large button icon size
 * @return Large icon size
 * \endif
 *
 * \if CHINESE
 * @brief 大按钮图标尺寸
 * @return 大图标尺寸
 * \endif
 */
QSize SARibbonPanelLayout::largeIconSize() const
{
    return mLargeToolButtonIconSize;
}

/**
 * \if ENGLISH
 * @brief Sets the small button icon size
 * @param largeSize Small icon size
 * \endif
 *
 * \if CHINESE
 * @brief 设置小按钮图标尺寸
 * @param largeSize 小图标尺寸
 * \endif
 */
void SARibbonPanelLayout::setSmallIconSize(const QSize& largeSize)
{
    mSmallToolButtonIconSize = largeSize;
}

/**
 * \if ENGLISH
 * @brief Gets the small button icon size
 * @return Small icon size
 * \endif
 *
 * \if CHINESE
 * @brief 小按钮图标尺寸
 * @return 小图标尺寸
 * \endif
 */
QSize SARibbonPanelLayout::smallIconSize() const
{
    return mSmallToolButtonIconSize;
}

/**
 * \if ENGLISH
 * @brief Gets the size of the option action button
 * @return The button's size
 * \endif
 *
 * \if CHINESE
 * @brief 获取选项action按钮的尺寸
 * @return 按钮的尺寸
 * \endif
 */
QSize SARibbonPanelLayout::optionActionButtonSize() const
{
    return (isEnableShowPanelTitle() ? QSize(12, 12) : QSize(mTitleHeight, mTitleHeight));
}

/**
 * \if ENGLISH
 * @brief Sets the panel's title label
 * @param newTitleLabel The new title label widget
 * \endif
 *
 * \if CHINESE
 * @brief 设置面板的标题标签
 * @param newTitleLabel 新的标题标签窗口部件
 * \endif
 */
void SARibbonPanelLayout::setPanelTitleLabel(SARibbonPanelLabel* newTitleLabel)
{
    mTitleLabel = newTitleLabel;
    // 确保m_optionActionBtn在label之上
    if (mOptionActionBtn) {
        if (mTitleLabel) {
            mTitleLabel->stackUnder(mOptionActionBtn);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Calculates the maximum width this layout can use when the panel is expanding
 *
 * The expanding panel is stretched by @ref SARibbonCategoryLayout to the whole leftover
 * space of the category. Layout content however may have its own width ceiling
 * (`QWidget::maximumWidth()`), e.g. a gallery limited by @ref SARibbonGallery::setMaximumWidth.
 * Width beyond that ceiling only becomes blank space inside the panel, so the category
 * layout needs this value to know how much width the content can really absorb.
 *
 * @return Maximum usable width, or 0 when at least one expandable column is unlimited
 *         (default `QWidget::maximumWidth()`), which keeps the legacy behavior
 * \endif
 *
 * \if CHINESE
 * @brief 计算 panel 扩展时本布局最多能用到的宽度
 *
 * 可扩展 panel 的宽度会被 @ref SARibbonCategoryLayout 拉伸到 category 的全部剩余空间，
 * 但布局内容自身可能有宽度上限（`QWidget::maximumWidth()`，例如用
 * @ref SARibbonGallery::setMaximumWidth 限宽的 gallery）。超出上限的宽度只会在 panel
 * 内部变成空白，因此 category 布局需要这个值来判断内容还能吸收多少宽度。
 *
 * @return 可用的最大宽度；只要有一个可扩展列不受限（`QWidget::maximumWidth()` 为默认值）
 *         就返回 0，表示不限宽（保持既有行为）
 * \endif
 */
int SARibbonPanelLayout::maximumExpandedWidth() const
{
    if (mDirty) {
        const_cast< SARibbonPanelLayout* >(this)->updateGeomArray();
    }
    // 按列汇总：提示布局下的列宽 + 该列内容能达到的最大宽度（与 recalcExpandGeomArray 同口径）
    struct _columnLimit
    {
        int hintWidth { 0 };       ///< 该列在提示布局下的宽度
        int maxWidth { 0 };        ///< 该列内容能达到的最大宽度
        bool canExpand { false };  ///< 该列是否含可水平扩展的 item
    };
    QMap< int, _columnLimit > columns;
    for (SARibbonPanelItem* item : sa_as_const(mItems)) {
        if (item->isEmpty() || item->columnIndex < 0 || nullptr == item->widget()) {
            continue;
        }
        _columnLimit& c = columns[ item->columnIndex ];
        // 列宽必须取稳定的 sizeHint：itemWillSetSetGeometry 会被上一次重排写成“扩展后”的宽度，
        // 用它当作提示宽度会让上限在两次布局之间来回抖动（扩展 → 上限变小 → 收回 → 再扩展）
        c.hintWidth = qMax(c.hintWidth, item->sizeHint().width());
        c.maxWidth  = qMax(c.maxWidth, item->widget()->maximumWidth());
        if (item->expandingDirections() & Qt::Horizontal) {
            c.canExpand = true;
        }
    }
    if (columns.isEmpty()) {
        return 0;
    }
    int extraWidth = 0;
    for (const _columnLimit& c : columns) {
        if (!c.canExpand) {
            continue;
        }
        if (c.maxWidth >= QWIDGETSIZE_MAX) {
            // 有不受限的可扩展列：panel 想多宽就能多宽
            return 0;
        }
        extraWidth += qMax(0, c.maxWidth - c.hintWidth);
    }
    if (extraWidth <= 0) {
        // 内容无法再扩展，返回提示宽度，调用方据此不会再分配额外宽度
        return mSizeHint.width();
    }
    // mSizeHint 已含边距、间隔与标题占位，这里只叠加「列还能长多少」
    return mSizeHint.width() + extraWidth;
}

/**
 * \if ENGLISH
 * @brief Checks if word wrap is enabled
 * @return true if word wrap is enabled, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 是否允许文字换行
 * @return 如果允许文字换行则返回true，否则返回false
 * \endif
 */
bool SARibbonPanelLayout::isEnableWordWrap() const
{
    return mEnableWordWrap;
}

/**
 * \if ENGLISH
 * @brief Sets whether word wrap is enabled
 * @param on If true, word wrap is enabled
 * \endif
 *
 * \if CHINESE
 * @brief 设置文字允许换行
 * @param on 如果为true，则允许文字换行
 * \endif
 */
void SARibbonPanelLayout::setEnableWordWrap(bool on)
{
    mEnableWordWrap = on;
    // 遍历所有SARibbonToolButton
    for (SARibbonPanelItem* item : sa_as_const(mItems)) {
        if (!item) {
            continue;
        }
        if (SARibbonToolButton* toolbtn = qobject_cast< SARibbonToolButton* >(item->widget())) {
            toolbtn->setEnableWordWrap(on);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Sets the maximum button aspect ratio, which determines the maximum width of the button
 *
 * The maximum width of the button is button height * this coefficient. For example, if the button height is h, then the maximum button width is maxw = h * buttonMaximumAspectRatio
 * If the text cannot be fully displayed at this width, the button will not continue to expand horizontally, and ... will be used to replace the text that is not fully displayed
 *
 * @param fac Aspect ratio factor
 * @see buttonMaximumAspectRatio
 *
 * @note Users should not call @ref SARibbonPanelLayout::setButtonMaximumAspectRatio to set it,
 * but instead call @ref SARibbonBar::setButtonMaximumAspectRatio to set the aspect ratio
 * \endif
 *
 * \if CHINESE
 * @brief 设置按钮最大宽高比，这个系数决定按钮的最大宽度
 *
 * 按钮的最大宽度为按钮高度*此系数，例如按钮高度为h，那么按钮最大宽度maxw=h*buttonMaximumAspectRatio
 * 如果在此宽度下文字还无法完全显示，那么按钮将不会继续横向扩展，将使用...替代未完全显示的文字
 *
 * @param fac 宽高比系数
 * @see buttonMaximumAspectRatio
 *
 * @note 用户不应该调用@ref SARibbonPanelLayout::setButtonMaximumAspectRatio 来设置，
 * 而是调用@ref SARibbonBar::setButtonMaximumAspectRatio 设置宽高比
 * \endif
 */
void SARibbonPanelLayout::setButtonMaximumAspectRatio(qreal fac)
{
    mButtonMaximumAspectRatio = fac;
    // 遍历所有SARibbonToolButton
    for (SARibbonPanelItem* item : sa_as_const(mItems)) {
        if (!item) {
            continue;
        }
        if (SARibbonToolButton* toolbtn = qobject_cast< SARibbonToolButton* >(item->widget())) {
            toolbtn->setButtonMaximumAspectRatio(fac);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Gets the maximum button aspect ratio, which determines the maximum width of the button
 * @return The maximum button aspect ratio
 * @see setButtonMaximumAspectRatio
 * \endif
 *
 * \if CHINESE
 * @brief 按钮最大宽高比，这个系数决定按钮的最大宽度
 * @return 按钮最大宽高比
 * @see setButtonMaximumAspectRatio
 * \endif
 */
qreal SARibbonPanelLayout::buttonMaximumAspectRatio() const
{
    return mButtonMaximumAspectRatio;
}

/**
 * \if ENGLISH
 * @brief Sets the minimum width ratio of large buttons (relative to button height), this coefficient determines the minimum width of large buttons
 *
 * The minimum width of a large button is button height * this coefficient. For example, if the button height is h,
 * then the minimum button width is minw = h * largeButtonMinimumWidthRatio.
 * When the text is short (e.g., two characters), the text width may be smaller than this minimum, causing the button
 * to look wider than necessary. Lowering this coefficient makes short-text buttons more compact.
 *
 * @param fac Minimum width ratio, <= 0 means only the icon width is kept as the lower bound
 * @see largeButtonMinimumWidthRatio
 *
 * @note Users should not call @ref SARibbonPanelLayout::setLargeButtonMinimumWidthRatio to set it,
 * but instead call @ref SARibbonBar::setLargeButtonMinimumWidthRatio to set the ratio
 * \endif
 *
 * \if CHINESE
 * @brief 设置大按钮最小宽度比例（相对于按钮高度），这个系数决定大按钮的最小宽度
 *
 * 大按钮的最小宽度为按钮高度*此系数，例如按钮高度为h，那么按钮最小宽度minw=h*largeButtonMinimumWidthRatio
 * 当文字较短（如两个汉字）时，文字宽度可能小于此最小值，导致按钮显得过宽，调小此系数可以让短文字按钮更紧凑
 *
 * @param fac 最小宽度比例，<=0 表示仅以icon宽度作为下限
 * @see largeButtonMinimumWidthRatio
 *
 * @note 用户不应该调用@ref SARibbonPanelLayout::setLargeButtonMinimumWidthRatio 来设置，
 * 而是调用@ref SARibbonBar::setLargeButtonMinimumWidthRatio 设置
 * \endif
 */
void SARibbonPanelLayout::setLargeButtonMinimumWidthRatio(qreal fac)
{
    mLargeButtonMinWidthRatio = fac;
    // 遍历所有SARibbonToolButton
    for (SARibbonPanelItem* item : sa_as_const(mItems)) {
        if (!item) {
            continue;
        }
        if (SARibbonToolButton* toolbtn = qobject_cast< SARibbonToolButton* >(item->widget())) {
            toolbtn->setLargeButtonMinimumWidthRatio(fac);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Gets the minimum width ratio of large buttons (relative to button height)
 * @return The minimum width ratio
 * @see setLargeButtonMinimumWidthRatio
 * \endif
 *
 * \if CHINESE
 * @brief 获取大按钮最小宽度比例（相对于按钮高度）
 * @return 最小宽度比例
 * @see setLargeButtonMinimumWidthRatio
 * \endif
 */
qreal SARibbonPanelLayout::largeButtonMinimumWidthRatio() const
{
    return mLargeButtonMinWidthRatio;
}

/**
 * \if ENGLISH
 * @brief Gets the spacing between the title and the buttons
 * @return The current spacing value
 * @sa setPanelTitleSpace
 * \endif
 *
 * \if CHINESE
 * @brief 获取标题与按钮之间的间距
 * @return 当前的间距值
 * @sa setPanelTitleSpace
 * \endif
 */
int SARibbonPanelLayout::panelTitleSpace() const
{
    return mTitleSpace;
}

/**
 * \if ENGLISH
 * @brief Sets the spacing between the title and the buttons
 * @param newTitleSpace The new spacing value
 * @sa panelTitleSpace
 * \endif
 *
 * \if CHINESE
 * @brief 设置标题与按钮之间的间距
 * @param newTitleSpace 新的间距值
 * @sa panelTitleSpace
 * \endif
 */
void SARibbonPanelLayout::setPanelTitleSpace(int newTitleSpace)
{
    if (mTitleSpace == newTitleSpace) {
        return;
    }
    mTitleSpace = newTitleSpace;
    invalidate();
}

/**
 * \if ENGLISH
 * @brief Gets the height of the panel's title
 * @return The current title height
 * @sa setPanelTitleHeight
 * \endif
 *
 * \if CHINESE
 * @brief 获取面板标题的高度
 * @return 当前的标题高度
 * @sa setPanelTitleHeight
 * \endif
 */
int SARibbonPanelLayout::panelTitleHeight() const
{
    return mTitleHeight;
}

/**
 * \if ENGLISH
 * @brief Sets the height of the panel's title
 * @param newTitleHeight The new title height
 * @sa panelTitleHeight
 * \endif
 *
 * \if CHINESE
 * @brief 设置面板标题的高度
 * @param newTitleHeight 新的标题高度
 * @sa panelTitleHeight
 * \endif
 */
void SARibbonPanelLayout::setPanelTitleHeight(int newTitleHeight)
{
    if (mTitleHeight == newTitleHeight) {
        return;
    }
    mTitleHeight = newTitleHeight;
    invalidate();
}

/**
 * @brief Checks if the panel's title is enabled for display / 检查面板标题是否启用显示
 * @return true if the title is enabled; otherwise false / 如果标题启用则返回true；否则返回false
 * @sa setEnableShowPanelTitle
 */
bool SARibbonPanelLayout::isEnableShowPanelTitle() const
{
    return mEnableShowTitle;
}

/**
 * @brief Sets whether the panel's title is enabled for display / 设置面板标题是否启用显示
 * @param on If true, the title is enabled / 如果为true，则启用标题
 * @sa isEnableShowPanelTitle
 */
void SARibbonPanelLayout::setEnableShowPanelTitle(bool on)
{
    if (mEnableShowTitle == on) {
        return;
    }
    mEnableShowTitle = on;
    invalidate();
}

/**
 * @brief Gets the height of large buttons / 获取大按钮的高度
 * @return The large button height / 大按钮高度
 */
int SARibbonPanelLayout::largeButtonHeight() const
{
    return mLargeHeight;
}

/**
 * @brief Checks whether largeButtonHeight() comes from a real layout pass / 判断大按钮高度是否来自一次有效布局
 *
 * @return true if the layout has been laid out with a valid size / 布局已按有效尺寸完成排布时返回true
 */
bool SARibbonPanelLayout::hasLayoutGeometry() const
{
    return mHasLayoutGeometry;
}

void SARibbonPanelLayout::setGeometry(const QRect& rect)
{
    // 重入守卫：doLayout()对子控件执行show()时，QWidgetPrivate::setVisible会同步invalidate
    // 本布局并立即调用QLayout::activate()->doResize()->setGeometry()，形成重排循环。
    // 此时当前几何即为目标几何，本次同步重入直接跳过；布局已标记为脏，Qt投递的
    // LayoutRequest事件会再做一次干净的重排，无需在此同步执行
    if (mInDoLayout) {
#if SARibbonPanelLayout_DEBUG_PRINT
        qWarning() << "[GUARD] SARibbonPanelLayout::setGeometry skipped re-entrant call from doLayout (panel="
                   << parentWidget() << ", rect=" << rect << ")";
#endif
        return;
    }
    QRect old = geometry();
#if SARibbonPanelLayout_DEBUG_PRINT
    QWidget* pw = parentWidget();
    qDebug() << "[seq" << ++s_p_debug_seq << "] SARibbonPanelLayout::setGeometry(" << rect << ") [" << this << "] panel=" << pw
             << " obj=\"" << (pw ? pw->objectName() : QString()) << "\", old=" << old << ", sameRect=" << (old == rect)
             << ", dirty=" << mDirty;
#endif
    // 几何未变且布局不脏时才可跳过；布局脏（如action显隐变化触发invalidate）时即使几何
    // 相同也必须重新执行doLayout，否则显隐/位置变化不会被应用
    if ((old == rect) && !isDirty()) {
        return;
    }
    if (rect.width() <= 0 || rect.height() <= 0) {
        return;
    }
    mLastLayoutRect = rect;
    QLayout::setGeometry(rect);
    mDirty = false;
    updateGeomArray(rect);
    doLayout();
}
