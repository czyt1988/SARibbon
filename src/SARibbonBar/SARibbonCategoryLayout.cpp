#include "SARibbonCategoryLayout.h"
#include <QLayoutItem>
#include "SARibbonPanel.h"
#include "SARibbonElementManager.h"
#include "SARibbonPanelCompressedButton.h"
#include "SARibbonPanelPopup.h"
#include "SARibbonSeparatorWidget.h"
#include "SARibbonUtil.h"
#include <QApplication>
#include <QPropertyAnimation>
#include <QSet>
#include <QTimer>

#ifndef SARibbonCategoryLayout_DEBUG_PRINT
#define SARibbonCategoryLayout_DEBUG_PRINT 0
#endif
#if SARibbonCategoryLayout_DEBUG_PRINT
#include <QDebug>
static int s_debug_seq = 0;  ///< 全局调用序号，用于日志关联与观察循环是否持续增长
#endif
/**
 * \if ENGLISH
 * @brief Struct to hold collected size hint data from a single pass
 * @details This struct is used by collectSizeHints() to return total width, expanding panel count,
 *          and per-item size hints in a single traversal
 * \endif
 *
 * \if CHINESE
 * @brief 单次遍历收集的 sizeHint 数据结构
 * @details 此结构体供 collectSizeHints() 使用，在单次遍历中返回总宽度、可扩展面板数量和每个 item 的 sizeHint
 * \endif
 */
struct SizeHintCollection
{
    int totalWidth { 0 };            ///< Total width including margins
    int canExpandingCount { 0 };     ///< Number of expanding panels
    QVector<QSize> panelSizes;       ///< Per-item panel size hints
    QVector<QSize> separatorSizes;   ///< Per-item separator size hints
};

/**
 * \if ENGLISH
 * @brief Checks whether a layout item takes part in the layout
 * @details A compressed panel is hidden in the category, so QWidgetItem::isEmpty() reports true even
 *          though the item is represented by its compressed button. The compressed state therefore has
 *          to be taken into account before the regular hidden-widget check.
 * \endif
 *
 * \if CHINESE
 * @brief 判断布局项是否参与布局
 * @details 压缩后的面板在 category 中被隐藏，QWidgetItem::isEmpty() 会返回 true，但它仍由压缩按钮
 *          占位。因此必须先考虑压缩状态，再做常规的隐藏判断。
 * \endif
 */
bool isItemActive(const SARibbonCategoryLayoutItem* item)
{
    return (!item->isEmpty()) || item->isCompressed;
}

/**
 * \if ENGLISH
 * @brief Private data class for SARibbonCategoryLayout
 * @details This class holds private data for SARibbonCategoryLayout to implement the PIMPL idiom.
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonCategoryLayout 的私有数据类
 * @details 此类持有 SARibbonCategoryLayout 的私有数据，实现 PIMPL 设计模式。
 * \endif
 */
class SARibbonCategoryLayout::PrivateData
{
    SA_RIBBON_DECLARE_PUBLIC(SARibbonCategoryLayout)
public:
    PrivateData(SARibbonCategoryLayout* p);

    /**
     * \if ENGLISH
     * @brief Collect size hints from all items in a single pass
     * @return Struct containing total width, expanding panel count, and per-item size hints
     * \endif
     *
     * \if CHINESE
     * @brief 单次遍历收集所有 item 的 sizeHint
     * @return 包含总宽度、可扩展面板数量和每个 item 的 sizeHint 的结构体
     * \endif
     */
    SizeHintCollection collectSizeHints() const;
    // 构建面板压缩顺序：先显式顺序，再按从右到左补齐剩余面板
    QList< int > buildCompressionOrder() const;
    // 当前已压缩且仍处于压缩顺序前缀中的面板数量，用于回弹死区判断
    int previousCollapsedCount(const QList< int >& candidates) const;

public:
    bool mDirty { true };
    bool mIsRightScrollBtnShow { false };                       ///< 标记右滚动按钮是否需要显示
    bool mIsLeftScrollBtnShow { false };                        ///< 标记左滚动按钮是否需要显示
    SARibbonCategoryScrollButton* mLeftScrollBtn { nullptr };   ///< 在区域无法显示时显示的按钮
    SARibbonCategoryScrollButton* mRightScrollBtn { nullptr };  ///< 在区域无法显示时显示的按钮
    int mTotalWidth { 0 };
    int mXBase { 0 };
    QSize mSizeHint;
    QSize mMinSizeHint;
    QList< SARibbonCategoryLayoutItem* > mItemList;
    SARibbonAlignment mCategoryAlignment { SARibbonAlignment::AlignLeft };  ///< 对齐方式
    // 面板压缩相关
    bool mCompressionEnabled { true };              ///< 面板宽度不足时是否压缩成按钮
    int mCompressionHysteresis { 24 };              ///< 展开回弹死区，避免临界宽度来回抖动
    QList< SARibbonPanel* > mPanelCollapseOrder;    ///< 用户指定的优先压缩顺序
    QPointer< SARibbonPanelPopup > mPanelPopup;     ///< 承载压缩面板的弹出窗口
    QPointer< QWidget > mExtractingWidget;          ///< 正被移入弹出窗口的面板，Qt 的自动删项需放行
    // 动画相关
    QPropertyAnimation* mScrollAnimation { nullptr };
    int mTargetScrollPosition { 0 };
    bool mInDoLayout { false };  ///< doLayout执行期间为true；子控件show()会让Qt同步activate本布局造成重入，用此标志跳过
#if SARibbonCategoryLayout_DEBUG_PRINT
    // 调试插桩：重入深度、doLayout是否在栈上、setGeometry收到相同rect的连续次数
    int mDebugReentryDepth { 0 };
    bool mDebugInDoLayout { false };
    int mDebugSameRectCount { 0 };
    QRect mDebugLastRect;
#endif
};

//=============================================================
// SARibbonCategoryLayoutPrivate
//=============================================================

SARibbonCategoryLayout::PrivateData::PrivateData(SARibbonCategoryLayout* p) : q_ptr(p)
{
}

/**
 * \if ENGLISH
 * @brief Collect size hints from all items in a single pass
 * @details This method traverses mItemList once to collect total width, expanding panel count,
 *          and per-item panel/separator size hints, eliminating the need for a separate
 *          totalSizeHintWidth() call followed by per-item sizeHint() calls in updateGeometryArr()
 * @return Struct containing all collected data
 * \endif
 *
 * \if CHINESE
 * @brief 单次遍历收集所有 item 的 sizeHint
 * @details 此方法遍历 mItemList 一次，收集总宽度、可扩展面板数量和每个 item 的面板/分隔符 sizeHint，
 *          消除 updateGeometryArr() 中先调用 totalSizeHintWidth() 再逐个调用 sizeHint() 的双重遍历
 * @return 包含所有收集数据的结构体
 * \endif
 */
SizeHintCollection SARibbonCategoryLayout::PrivateData::collectSizeHints() const
{
    SizeHintCollection result;
    result.panelSizes.resize(mItemList.size());
    result.separatorSizes.resize(mItemList.size());

    QMargins mag = q_ptr->contentsMargins();
    if (!mag.isNull()) {
        result.totalWidth += (mag.left() + mag.right());
    }
#if SARibbonCategoryLayout_DEBUG_PRINT
    int debug_i__ = 0;
    QString debug_collectSizeHints__;
#endif
    for (int i = 0; i < mItemList.size(); ++i) {
        SARibbonCategoryLayoutItem* item = mItemList[ i ];
        if (!isItemActive(item)) {
// 如果是hide就直接跳过
#if SARibbonCategoryLayout_DEBUG_PRINT
            ++debug_i__;
            debug_collectSizeHints__ +=
                QString("   [%1](%2)is empty skip\n").arg(debug_i__).arg(item->toPanelWidget()->panelName());
#endif
            continue;
        }
        QSize panelSize = item->widget()->sizeHint();
        QSize SeparatorSize(0, 0);
        if (item->separatorWidget) {
            SeparatorSize = item->separatorWidget->sizeHint();
        }
        result.panelSizes[ i ]     = panelSize;
        result.separatorSizes[ i ] = SeparatorSize;
        result.totalWidth += panelSize.width();
        result.totalWidth += SeparatorSize.width();
        if (SARibbonPanel* p = qobject_cast< SARibbonPanel* >(item->widget())) {
            if (p->isExpanding()) {
                ++result.canExpandingCount;
            }
        }
#if SARibbonCategoryLayout_DEBUG_PRINT
        ++debug_i__;
        debug_collectSizeHints__ += QString("|-[%1]panelSize=(%2,%3),SeparatorSize=(%4,%5),name=(%6) \n")
                                        .arg(debug_i__)
                                        .arg(panelSize.width())
                                        .arg(panelSize.height())
                                        .arg(SeparatorSize.width())
                                        .arg(SeparatorSize.height())
                                        .arg(item->toPanelWidget()->panelName());
#endif
    }
#if SARibbonCategoryLayout_DEBUG_PRINT
    qDebug() << "SARibbonCategoryLayout.collectSizeHints: totalWidth=" << result.totalWidth
             << ", canExpandingCount=" << result.canExpandingCount;
    qDebug().noquote() << debug_collectSizeHints__;
#endif
    return result;
}

/**
 * \if ENGLISH
 * @brief Builds the panel compression order
 * @details Panels listed by setPanelCollapseOrder() come first, in the given order. All remaining panels
 *          follow from right to left, which is the behaviour of Office, MFC and WPF ribbons. Only panels
 *          that may compress and are currently part of the layout are included.
 * \endif
 *
 * \if CHINESE
 * @brief 构建面板压缩顺序
 * @details 通过 setPanelCollapseOrder() 指定的面板按给定顺序优先压缩，其余面板从右往左补齐，
 *          这与 Office、MFC、WPF ribbon 的行为一致。只有允许压缩且当前仍在布局中的面板会加入顺序表。
 * \endif
 */
QList< int > SARibbonCategoryLayout::PrivateData::buildCompressionOrder() const
{
    QList< int > order;
    QSet< int > used;
    // 1. 用户显式顺序优先
    for (SARibbonPanel* panel : mPanelCollapseOrder) {
        if ((nullptr == panel) || !panel->isCanCompress()) {
            continue;
        }
        for (int i = 0; i < mItemList.size(); ++i) {
            if (used.contains(i)) {
                continue;
            }
            SARibbonCategoryLayoutItem* item = mItemList[ i ];
            if ((item->toPanelWidget() != panel) || !isItemActive(item)) {
                continue;
            }
            order.append(i);
            used.insert(i);
            break;
        }
    }
    // 2. 其余面板从右往左压缩
    for (int i = mItemList.size() - 1; i >= 0; --i) {
        if (used.contains(i)) {
            continue;
        }
        SARibbonCategoryLayoutItem* item = mItemList[ i ];
        SARibbonPanel* panel             = item->toPanelWidget();
        if ((nullptr == panel) || !isItemActive(item) || !panel->isCanCompress()) {
            continue;
        }
        order.append(i);
    }
    return order;
}

/**
 * \if ENGLISH
 * @brief Counts the compressed panels at the front of the compression order
 * \endif
 *
 * \if CHINESE
 * @brief 统计压缩顺序前缀中已处于压缩状态的面板数量
 * \endif
 */
int SARibbonCategoryLayout::PrivateData::previousCollapsedCount(const QList< int >& candidates) const
{
    int count = 0;
    for (int index : candidates) {
        if (!mItemList[ index ]->isCompressed) {
            break;
        }
        ++count;
    }
    return count;
}

//=============================================================
// SARibbonCategoryLayout
//=============================================================

SARibbonCategoryLayout::SARibbonCategoryLayout(SARibbonCategory* parent)
    : QLayout(parent), d_ptr(new SARibbonCategoryLayout::PrivateData(this))
{
    setContentsMargins(1, 1, 1, 1);
    d_ptr->mLeftScrollBtn  = new SARibbonCategoryScrollButton(Qt::LeftArrow, parent);
    d_ptr->mRightScrollBtn = new SARibbonCategoryScrollButton(Qt::RightArrow, parent);
    d_ptr->mLeftScrollBtn->setVisible(false);
    d_ptr->mRightScrollBtn->setVisible(false);
    connect(d_ptr->mLeftScrollBtn, &QToolButton::clicked, this, &SARibbonCategoryLayout::onLeftScrollButtonClicked);
    connect(d_ptr->mRightScrollBtn, &QToolButton::clicked, this, &SARibbonCategoryLayout::onRightScrollButtonClicked);
    setupAnimateScroll();
}

SARibbonCategoryLayout::~SARibbonCategoryLayout()
{
    // 若某个被压缩的面板正在弹出窗口中显示，先关闭弹窗把面板归还，再析构布局项
    if (d_ptr->mPanelPopup) {
        d_ptr->mPanelPopup->closePanel();
    }
    while (auto item = takePanelItem(0)) {
        if (item->separatorWidget) {
            item->separatorWidget->deleteLater();
        }
        delete item;
    }
}

SARibbonCategory* SARibbonCategoryLayout::ribbonCategory() const
{
    return (qobject_cast< SARibbonCategory* >(parentWidget()));
}

void SARibbonCategoryLayout::addItem(QLayoutItem* item)
{
    Q_UNUSED(item);
    qWarning() << tr("in SARibbonCategoryLayout cannot addItem,use addPanel instead");
    invalidate();
}

/**
 * \if ENGLISH
 * @brief Return the layout item for the panel at the specified index
 * @param index Index of the panel
 * @return Layout item for the panel, or nullptr if index is out of range
 * @note Note that panels are paired with separators, but this function only returns the layout for the panel itself
 * \endif
 *
 * \if CHINESE
 * @brief 返回panel的layout
 * @param index 索引
 * @return panel对应的layout，若索引超出范围则返回nullptr
 * @note 注意，panel是和分割线一起的，但这个只返回一个panel对应的layout
 * \endif
 */
QLayoutItem* SARibbonCategoryLayout::itemAt(int index) const
{
    SARibbonCategoryLayoutItem* item = d_ptr->mItemList.value(index, nullptr);

    return (item);
}

/**
 * \if ENGLISH
 * @brief Take the layout item at the specified index
 * @param index Index of the layout item to take
 * @return The taken layout item, or nullptr if index is out of range
 * \endif
 *
 * \if CHINESE
 * @brief 提取layout
 * @param index 要提取的layout索引
 * @return 提取的layout项，若索引超出范围则返回nullptr
 * \endif
 */
QLayoutItem* SARibbonCategoryLayout::takeAt(int index)
{
    // QWidget 把布局管理的子控件 reparent 走时会向父布局派发 ChildRemoved，QLayout 的默认处理会
    // 调用 takeAt() 并把返回的 item 直接 delete。压缩面板弹出时正是有意的 reparent，必须拒绝交出
    // 这个 item，否则布局项（以及压缩按钮）会被 Qt 回收，弹窗关闭后无法还原。
    if (d_ptr->mExtractingWidget) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList.value(index, nullptr);
        if (item && (item->widget() == d_ptr->mExtractingWidget)) {
            return nullptr;
        }
    }
    QLayoutItem* r = takePanelItem(index);
    invalidate();
    return r;
}

SARibbonCategoryLayoutItem* SARibbonCategoryLayout::takePanelItem(int index)
{
    if ((index >= 0) && (index < d_ptr->mItemList.size())) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList.takeAt(index);
        // 被压缩的面板可能正由弹出窗口承载，先关闭弹窗把面板归还给 category
        if (d_ptr->mPanelPopup && item->toPanelWidget() && d_ptr->mPanelPopup->isShowing(item->toPanelWidget())) {
            d_ptr->mPanelPopup->closePanel();
        }
        if (item->widget()) {
            item->widget()->hide();
        }
        if (item->separatorWidget) {
            item->separatorWidget->hide();
        }
        if (item->compressedButton) {
            item->compressedButton->hide();
            item->compressedButton->deleteLater();
            item->compressedButton = nullptr;
        }
        return (item);
    }
    return (nullptr);
}

SARibbonCategoryLayoutItem* SARibbonCategoryLayout::takePanelItem(SARibbonPanel* panel)
{
    for (int i = 0; i < d_ptr->mItemList.size(); ++i) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ i ];
        if (item->widget() == panel) {
            return (takePanelItem(i));
        }
    }
    return (nullptr);
}

/**
 * \if ENGLISH
 * @brief Remove a panel and its corresponding separator
 * @param panel The panel to remove
 * @return True if the panel was successfully removed, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 移除panel，对应的分割线也会删除
 * @param panel 要移除的panel
 * @return 成功移除返回true，否则返回false
 * \endif
 */
bool SARibbonCategoryLayout::takePanel(SARibbonPanel* panel)
{
    SARibbonCategoryLayoutItem* i = takePanelItem(panel);
    if (i) {
        SARibbonSeparatorWidget* sp = i->separatorWidget;
        if (sp) {
            sp->deleteLater();
        }
        delete i;
        invalidate();
        return true;
    }
    return false;
}

int SARibbonCategoryLayout::count() const
{
    return (d_ptr->mItemList.size());
}

void SARibbonCategoryLayout::addPanel(SARibbonPanel* panel)
{
    insertPanel(d_ptr->mItemList.count(), panel);
}

/**
 * \if ENGLISH
 * @brief Insert a panel at the specified index
 * @param index Index where the panel should be inserted
 * @param panel The panel to insert
 * @note In SARibbonCategoryLayout, each panel is paired with a separator
 * \endif
 *
 * \if CHINESE
 * @brief 插入一个panel
 * @param index 索引
 * @param panel 要插入的panel
 * @note 在SARibbonCategoryLayout的布局中，一个panel会携带一个分割线
 * \endif
 */
void SARibbonCategoryLayout::insertPanel(int index, SARibbonPanel* panel)
{
    index                            = qMax(0, index);
    index                            = qMin(d_ptr->mItemList.count(), index);
    SARibbonCategoryLayoutItem* item = new SARibbonCategoryLayoutItem(panel);

    // 分割线
    item->separatorWidget = RibbonSubElementFactory->createRibbonSeparatorWidget(parentWidget());
    // 插入list中
    d_ptr->mItemList.insert(index, item);
    // 标记需要重新计算尺寸
    invalidate();
}

QSize SARibbonCategoryLayout::sizeHint() const
{
    if (mCachedSizeHint.isNull()) {
        const_cast< SARibbonCategoryLayout* >(this)->updateGeometryArr();
    }
    return mCachedSizeHint;
}

QSize SARibbonCategoryLayout::minimumSize() const
{
    if (mCachedMinSizeHint.isNull()) {
        const_cast< SARibbonCategoryLayout* >(this)->updateGeometryArr();
    }
    return mCachedMinSizeHint;
}

/**
 * \if ENGLISH
 * @brief SARibbonCategory fills the entire stacked widget
 * @return Expanding directions (horizontal and vertical)
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonCategory充满整个stacked widget
 * @return 扩展方向（水平和垂直）
 * \endif
 */
Qt::Orientations SARibbonCategoryLayout::expandingDirections() const
{
    return (Qt::Horizontal | Qt::Vertical);
}

void SARibbonCategoryLayout::invalidate()
{
#if SARibbonCategoryLayout_DEBUG_PRINT
    // 记录invalidate来源；doLayout在栈上时发生的invalidate是循环的燃料，
    // 典型来源：doLayout->show()->QWidgetPrivate::setVisible->updateGeometry_helper->父布局invalidate。
    // 注意：invalidate可能在category半构造/半析构时触发，只取QObject级信息（objectName），勿调categoryName()
    QWidget* debugCat = parentWidget();
    qDebug() << "[seq" << ++s_debug_seq << "] SARibbonCategoryLayout::invalidate() [" << this << "] category=" << debugCat
             << " obj=\"" << (debugCat ? debugCat->objectName() : QString()) << "\", reentryDepth="
             << d_ptr->mDebugReentryDepth << ", inDoLayout=" << d_ptr->mDebugInDoLayout
             << (d_ptr->mDebugInDoLayout ? "  <== invalidate DURING doLayout (loop fuel!)" : "");
#endif
    mCachedSizeHint    = QSize();
    mCachedMinSizeHint = QSize();
    d_ptr->mDirty      = true;
    QLayout::invalidate();
}
/**
 * \if ENGLISH
 * @brief Get the content size of the category (margins subtracted)
 * @return Content size of the category
 * \endif
 *
 * \if CHINESE
 * @brief category的内容尺寸（把margins减去）
 * @return category的内容尺寸
 * \endif
 */
QSize SARibbonCategoryLayout::categoryContentSize() const
{
    SARibbonCategory* category = ribbonCategory();
    QSize s                    = category->size();
    QMargins mag               = contentsMargins();
    if (!mag.isNull()) {
        s.rheight() -= (mag.top() + mag.bottom());
        s.rwidth() -= (mag.right() + mag.left());
    }
    return (s);
}

/**
 * \if ENGLISH
 * @brief Update geometry of the layout
 * @details This function calculates the layout geometry, including panel positions, sizes, and scroll button visibility
 * \endif
 *
 * \if CHINESE
 * @brief 更新尺寸
 * @details 此函数计算布局几何，包括面板位置、大小和滚动按钮可见性
 * \endif
 */
void SARibbonCategoryLayout::updateGeometryArr()
{
    SARibbonCategory* category = ribbonCategory();
    if (nullptr == category) {
        return;
    }
    int categoryWidth = category->width();
    QMargins mag      = contentsMargins();
    int height        = category->height();
    int y             = 0;

    if (!mag.isNull()) {
        y = mag.top();
        height -= (mag.top() + mag.bottom());
        // categoryWidth不能把mag减去，减去后会导致categoryWidth不是实际的categoryWidth
        // categoryWidth -= (mag.right() + mag.left());
    }
    // 单次遍历收集 sizeHint，避免后续重复调用
    SizeHintCollection hints = d_ptr->collectSizeHints();

    const int itemCount = d_ptr->mItemList.size();
    QVector< int > naturalPanelWidths(itemCount, 0);
    QVector< int > separatorWidths(itemCount, 0);
    QVector< int > compressedWidths(itemCount, 0);
    QVector< int > compressionSavings(itemCount, 0);
    QVector< bool > compressed(itemCount, false);

    int naturalTotal = 0;
    for (int i = 0; i < itemCount; ++i) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ i ];
        if (!isItemActive(item)) {
            continue;
        }
        // 压缩面板在 category 中被隐藏，collectSizeHints 已按面板原始 sizeHint 计算自然宽度，
        // 这里保留自然宽度用于判断“压缩后能省多少”，不能直接取当前几何。
        naturalPanelWidths[ i ] = hints.panelSizes[ i ].width();
        separatorWidths[ i ]    = hints.separatorSizes[ i ].width();
        naturalTotal += naturalPanelWidths[ i ] + separatorWidths[ i ];
    }

    // == 面板压缩决策 ==
    // 决策阶段只读写“计划”数据（压缩标志/目标宽度），不改动任何子控件显隐；真正的显隐统一在
    // doLayout() 中应用，这样不会在布局计算内部触发 show()/hide() 造成自身重入（见 setGeometry 守卫）。
    if (d_ptr->mCompressionEnabled && (categoryWidth > 0)) {
        const QList< int > order = d_ptr->buildCompressionOrder();
        QList< int > candidates;
        for (int index : order) {
            SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ index ];
            SARibbonPanel* panel             = item->toPanelWidget();
            if ((nullptr == panel) || !panel->isCanCompress() || !isItemActive(item)) {
                continue;
            }
            const int buttonWidth = compressedButtonWidth(item);
            const int saving      = naturalPanelWidths[ index ] - buttonWidth;
            // 压缩后不比原来窄就没有意义（wxWidgets 的 minimised size 自洽性保护）
            if ((buttonWidth <= 0) || (saving <= 0)) {
                continue;
            }
            candidates.append(index);
            compressedWidths[ index ]    = buttonWidth;
            compressionSavings[ index ] = saving;
        }
        if (candidates.isEmpty()) {
            // Nothing to do; keep all panels expanded.
        } else {
            // 当前宽度下最少需要压缩多少个面板
            auto collapsedCountForWidth = [ & ](int width) -> int {
                int w = naturalTotal;
                int n = 0;
                for (int index : sa_as_const(candidates)) {
                    if (w <= width) {
                        break;
                    }
                    w -= compressionSavings[ index ];
                    ++n;
                }
                return n;
            };
            int target         = collapsedCountForWidth(categoryWidth);
            const int previous = d_ptr->previousCollapsedCount(candidates);
            if (target < previous) {
                // 展开回弹：只有宽度多出死区时才把面板恢复为完整显示，避免临界宽度附近来回抖动。
                // （收缩立即生效，回弹需要额外空间，这是成熟 ribbon 实现共同的防抖做法）
                target = qMin(previous,
                              collapsedCountForWidth(qMax(0, categoryWidth - d_ptr->mCompressionHysteresis)));
            }
            for (int i = 0; i < target; ++i) {
                compressed[ candidates[ i ] ] = true;
            }
        }
    }

    // 应用压缩状态，得到最终宽度
    int total = 0;
    for (int i = 0; i < itemCount; ++i) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ i ];
        if (!isItemActive(item)) {
            item->plannedCompressed         = false;
            item->mWillSetGeometry          = QRect(0, 0, 0, 0);
            item->mWillSetSeparatorGeometry = QRect(0, 0, 0, 0);
            continue;
        }
        item->plannedCompressed = compressed[ i ];
        if (item->plannedCompressed) {
            total += compressedWidths[ i ] + separatorWidths[ i ];
        } else {
            total += naturalPanelWidths[ i ] + separatorWidths[ i ];
        }
    }

    // 弹出面板随压缩状态变化关闭：面板恢复展开后，popup 已经无意义
    if (d_ptr->mPanelPopup && d_ptr->mPanelPopup->hostedPanel()) {
        SARibbonPanel* popupPanel = d_ptr->mPanelPopup->hostedPanel();
        bool stillCompressed      = false;
        for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
            if (item->toPanelWidget() == popupPanel) {
                stillCompressed = item->plannedCompressed;
                break;
            }
        }
        if (!stillCompressed) {
            d_ptr->mPanelPopup->closePanel();
        }
    }

    // 扩展的宽度
    int expandWidth = 0;

    // 判断是否需要滚动：压缩到极限仍放不下时保留原有的滚动策略（先压缩、后滚动）
    bool needsScrolling = (total > categoryWidth);

#if SARibbonCategoryLayout_DEBUG_PRINT
    qDebug() << "[seq" << ++s_debug_seq << "] SARibbonCategoryLayout::updateGeometryArr"   //
             << "\n  |-category name=" << category->categoryName()                         //
             << "\n  |-category height=" << height                                          //
             << "\n  |-naturalTotal=" << naturalTotal                                       //
             << "\n  |-total=" << total                                                     //
             << "\n  |-y=" << y                                                             //
             << "\n  |-expandWidth:" << expandWidth                                         //
             << "\n  |-mag=" << mag;
#endif

    if (needsScrolling) {
        if (SA::saIsRTL()) {
            // RTL: mXBase ranges from 0 (start, rightmost) to total-categoryWidth (end, leftmost)
            const int maxBase = total - categoryWidth;
            if (0 == d_ptr->mXBase) {
                // At start (rightmost), can scroll left only
                d_ptr->mIsRightScrollBtnShow = false;
                d_ptr->mIsLeftScrollBtnShow  = true;
            } else if (d_ptr->mXBase >= maxBase) {
                // At end (leftmost), can scroll right only
                d_ptr->mIsRightScrollBtnShow = true;
                d_ptr->mIsLeftScrollBtnShow  = false;
            } else {
                // In between: both buttons
                d_ptr->mIsRightScrollBtnShow = true;
                d_ptr->mIsLeftScrollBtnShow  = true;
            }
        } else {
            // LTR: mXBase ranges from categoryWidth-total (negative, end, rightmost) to 0 (start, leftmost)
            if (0 == d_ptr->mXBase) {
                // Already moved to leftmost, can scroll right
                d_ptr->mIsRightScrollBtnShow = true;
                d_ptr->mIsLeftScrollBtnShow  = false;
            } else if (d_ptr->mXBase <= (categoryWidth - total)) {
                // Already moved to rightmost, can scroll left
                d_ptr->mIsRightScrollBtnShow = false;
                d_ptr->mIsLeftScrollBtnShow  = true;
            } else {
                // In between: both buttons
                d_ptr->mIsRightScrollBtnShow = true;
                d_ptr->mIsLeftScrollBtnShow  = true;
            }
        }
    } else {
        // 说明total 小于 categoryWidth
        d_ptr->mIsRightScrollBtnShow = false;
        d_ptr->mIsLeftScrollBtnShow  = false;
        // 这个是避免一开始totalWidth > categorySize.width()，通过滚动按钮调整了m_d->mBaseX
        // 随之调整了窗体尺寸，调整后totalWidth < categorySize.width()导致category在原来位置
        // 无法显示，必须这里把mBaseX设置为0

        d_ptr->mXBase = 0;

        // 计算可扩展的宽度：只有未压缩且自身允许扩展的面板参与分摊
        int expandingCount = 0;
        for (int i = 0; i < itemCount; ++i) {
            if (!isItemActive(d_ptr->mItemList[ i ]) || compressed[ i ]) {
                continue;
            }
            SARibbonPanel* p = d_ptr->mItemList[ i ]->toPanelWidget();
            if (p && p->isExpanding()) {
                ++expandingCount;
            }
        }
        if (expandingCount > 0) {
            expandWidth = (categoryWidth - total) / expandingCount;
        } else {
            expandWidth = 0;
        }
    }
    int x = d_ptr->mXBase + mag.left();
    if (!needsScrolling && (0 == expandWidth)) {
        // Alignment offset when no scrolling needed and no expanding panels
        SARibbonAlignment align = categoryAlignment();
        if (align == SARibbonAlignment::AlignCenter) {
            // Center alignment: panels centered within category width
            x = (categoryWidth - total) / 2;
        } else if (align == SARibbonAlignment::AlignRight) {
            // Right alignment: panels start from right edge
            x = categoryWidth - total;
        }
        // AlignLeft: x = d_ptr->mXBase (default, starts from left edge)
    }
    total = 0;  // total重新计算
    // 先按照sizeHint设置所有的尺寸，使用 collectSizeHints 收集的结果避免重复调用 sizeHint()
    for (int i = 0; i < itemCount; ++i) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ i ];
        if (!isItemActive(item)) {
            // 如果是hide就直接跳过
            if (item->separatorWidget) {
                // panel hide分割线也要hide
                item->separatorWidget->hide();
            }
            item->mWillSetGeometry          = QRect(0, 0, 0, 0);
            item->mWillSetSeparatorGeometry = QRect(0, 0, 0, 0);
            continue;
        }
        SARibbonPanel* p = item->toPanelWidget();
        if (nullptr == p) {
            qDebug() << "unknow widget in SARibbonCategoryLayout";
            continue;
        }
        // 使用 collectSizeHints 收集的 sizeHint，避免重复调用
        QSize panelSize =
            item->plannedCompressed ? QSize(compressedWidths[ i ], hints.panelSizes[ i ].height()) : hints.panelSizes[ i ];
        QSize SeparatorSize = hints.separatorSizes[ i ];
        if (!item->plannedCompressed && p->isExpanding()) {
            // 可扩展 panel 分摊剩余宽度；但内容可能有宽度上限（如限宽的 gallery），
            // 超过内容上限的部分只会在 panel 内部留白，所以增量要按内容能吸收的上限截断
            // （maximumExpandedWidth() 返回 0 表示内容不受限，保持原有的“吃满剩余宽度”行为）
            int extraWidth = expandWidth;
            if (const int maximumWidth = p->maximumExpandedWidth()) {
                extraWidth = qBound(0, maximumWidth - panelSize.width(), expandWidth);
            }
            panelSize.setWidth(panelSize.width() + extraWidth);
        }
        int w = panelSize.width();

        item->mWillSetGeometry = QRect(x, y, w, height);
        x += w;
        total += w;
        w                               = SeparatorSize.width();
        item->mWillSetSeparatorGeometry = QRect(x, y, w, height);
        x += w;
        total += w;
    }
    d_ptr->mTotalWidth      = total;
    mCachedSizeHint         = QSize(d_ptr->mTotalWidth, height);
    mCachedMinSizeHint      = QSize(categoryWidth, height);

    // RTL mirroring: mirror panel and separator x-coordinates
    if (SA::saIsRTL()) {
        for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
            if (isItemActive(item)) {
                // Mirror panel geometry
                QRect panelGeo     = item->mWillSetGeometry;
                int mirroredX      = SA::saMirrorX(panelGeo.x(), categoryWidth, panelGeo.width());
                item->mWillSetGeometry = QRect(mirroredX, panelGeo.y(), panelGeo.width(), panelGeo.height());

                // Mirror separator geometry
                QRect sepGeo       = item->mWillSetSeparatorGeometry;
                int mirroredSepX   = SA::saMirrorX(sepGeo.x(), categoryWidth, sepGeo.width());
                item->mWillSetSeparatorGeometry = QRect(mirroredSepX, sepGeo.y(), sepGeo.width(), sepGeo.height());
            }
        }
    }
#if SARibbonCategoryLayout_DEBUG_PRINT
    qDebug() << "  SARibbonCategoryLayout updateGeometryArr,SizeHint=" << mCachedSizeHint
             << ",Category name=" << category->categoryName();
#endif
}

/**
 * \if ENGLISH
 * @brief Execute layout adjustment
 * @details This function applies the calculated geometry to the widgets, including panels, separators, and scroll buttons
 * \endif
 *
 * \if CHINESE
 * @brief 执行layout调整
 * @details 此函数将计算好的几何应用到 widgets，包括面板、分隔符和滚动按钮
 * \endif
 */
void SARibbonCategoryLayout::doLayout()
{
#if SARibbonCategoryLayout_DEBUG_PRINT
    ++d_ptr->mDebugReentryDepth;
    qDebug() << "[seq" << ++s_debug_seq << "] --> SARibbonCategoryLayout::doLayout() [" << this << "] category=" << parentWidget()
             << ", dirty=" << d_ptr->mDirty
             << ", reentryDepth=" << d_ptr->mDebugReentryDepth;
    struct DebugDoLayoutGuard
    {
        SARibbonCategoryLayout::PrivateData* d;
        ~DebugDoLayoutGuard()
        {
            --d->mDebugReentryDepth;
        }
    } debugGuard { d_ptr.get() };
#endif
    // 重入守卫标志：本函数内对子panel执行show()/hide()时，Qt会同步向上activate本布局，
    // setGeometry()检测到此标志后会跳过该同步重入（几何已是目标值，Qt随后会投递LayoutRequest）
    struct InDoLayoutGuard
    {
        SARibbonCategoryLayout::PrivateData* d;
        ~InDoLayoutGuard()
        {
            d->mInDoLayout = false;
        }
    } inDoLayoutGuard { d_ptr.get() };
    d_ptr->mInDoLayout = true;
    if (d_ptr->mDirty) {
        updateGeometryArr();
    }
    if (d_ptr->mItemList.isEmpty()) {
        if (!d_ptr->mLeftScrollBtn->isHidden()) {
            d_ptr->mLeftScrollBtn->hide();
        }
        if (!d_ptr->mRightScrollBtn->isHidden()) {
            d_ptr->mRightScrollBtn->hide();
        }
        return;
    }
    SARibbonCategory* category = ribbonCategory();
    // Scroll button positions: in RTL, swap left/right button positions
    if (SA::saIsRTL()) {
        d_ptr->mLeftScrollBtn->setGeometry(category->width() - 12, 0, 12, category->height());
        d_ptr->mRightScrollBtn->setGeometry(0, 0, 12, category->height());
    } else {
        d_ptr->mLeftScrollBtn->setGeometry(0, 0, 12, category->height());
        d_ptr->mRightScrollBtn->setGeometry(category->width() - 12, 0, 12, category->height());
    }
    QList< QWidget* > showWidgets, hideWidgets;
#if SARibbonCategoryLayout_DEBUG_PRINT
    int debug_i__(0);
#endif
    // 先确定最后一个可见项的索引：其分割线不显示（避免最右侧出现悬空分割线）
    int lastVisibleIndex = -1;
    const int itemsize   = d_ptr->mItemList.size();
    for (int i = itemsize - 1; i >= 0; --i) {
        if (isItemActive(d_ptr->mItemList[ i ])) {
            lastVisibleIndex = i;
            break;
        }
    }
    SARibbonPanelPopup* panelPopup = d_ptr->mPanelPopup.data();
    for (int i = 0; i < itemsize; ++i) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ i ];
        if (!isItemActive(item)) {
            item->isCompressed = false;
            // 非活动项：面板、压缩按钮、分割线全部隐藏（每控件只进一个列表，避免显隐死循环）
            if (item->widget()) {
                hideWidgets << item->widget();
            }
            if (item->compressedButton) {
                hideWidgets << item->compressedButton;
            }
            if (item->separatorWidget) {
                hideWidgets << item->separatorWidget;
            }
#if SARibbonCategoryLayout_DEBUG_PRINT
            qDebug() << "  |-[" << debug_i__ << "]panelName(" << item->toPanelWidget()->panelName() << ",will hide";
            ++debug_i__;
#endif
            continue;
        }
        SARibbonPanel* panel = item->toPanelWidget();
        // 弹出窗口打开时面板已经重新挂到 popup 下，不能再改它的几何或显隐，否则弹窗内容会消失
        const bool inPopup = (nullptr != panelPopup) && (nullptr != panel) && panelPopup->isShowing(panel);
        if (item->plannedCompressed) {
            // 压缩态：面板隐藏，由一个带图标和名称的按钮占位
            if ((nullptr != panel) && !inPopup) {
                hideWidgets << panel;
            }
            if (item->compressedButton) {
                item->compressedButton->setGeometry(item->mWillSetGeometry);
                showWidgets << item->compressedButton;
            }
        } else {
            if (item->compressedButton) {
                hideWidgets << item->compressedButton;
            }
            if (panel) {
                //! 这里不能用item->setGeometry(item->mWillSetGeometry);这样会得到一个很奇怪的显示效果
                //! 就是窗口的最左边不会移出去，而是把最右边压缩，
                panel->setGeometry(item->mWillSetGeometry);
                showWidgets << panel;
            }
        }
        item->isCompressed = item->plannedCompressed;
        if (item->separatorWidget) {
            item->separatorWidget->setGeometry(item->mWillSetSeparatorGeometry);
            // 每个控件的显隐决策必须唯一（QToolBarLayout语义）：同一轮布局内一个控件
            // 只进show或hide一个列表。最后可见项的分割线只hide，其余分割线只show。
            // 若同一分割线先进show列表又进hide列表，每轮布局都会先show再hide产生一次真实
            // 显隐迁移，而真实迁移会同步invalidate本布局并触发Qt立即activate重排，形成
            // doLayout->show->activate->doLayout的死循环
            if (i == lastVisibleIndex) {
                hideWidgets << item->separatorWidget;
            } else {
                showWidgets << item->separatorWidget;
            }
        }
#if SARibbonCategoryLayout_DEBUG_PRINT
        qDebug() << "  |-[" << debug_i__ << "]panelName(" << item->toPanelWidget()->panelName()
                 << "),compressed:" << item->isCompressed << ",willSetGeometry:" << item->mWillSetGeometry
                 << ",WillSetSeparatorGeometry:" << item->mWillSetSeparatorGeometry;
        ++debug_i__;
#endif
    }

    d_ptr->mRightScrollBtn->setVisible(d_ptr->mIsRightScrollBtnShow);
    d_ptr->mLeftScrollBtn->setVisible(d_ptr->mIsLeftScrollBtnShow);
    if (d_ptr->mIsRightScrollBtnShow) {
        d_ptr->mRightScrollBtn->raise();
    }
    if (d_ptr->mIsLeftScrollBtnShow) {
        d_ptr->mLeftScrollBtn->raise();
    }
    // 不在上面那里进行show和hide因为这会触发SARibbonPanelLayout的重绘，导致循环绘制，非常影响效率
    // 注意：必须用isHidden()判断而不能用isVisible()。isVisible()受祖先控件可见性影响，
    // 当布局发生在窗口显示之前时isVisible()恒为false，会跳过hide()导致控件未打上显式隐藏标记，
    // 窗口显示后该控件将携带旧几何残留显示
    for (QWidget* w : sa_as_const(showWidgets)) {
        if (w->isHidden()) {
#if SARibbonCategoryLayout_DEBUG_PRINT
            // 真实的hidden->show迁移会触发QWidgetPrivate::setVisible->updateGeometry_helper(true)
            // ->同步invalidate父布局(本布局)并触发activate重入，这是循环的燃料
            qDebug() << "[seq" << ++s_debug_seq << "]     show(" << w->metaObject()->className() << ",\"" << w->objectName()
                     << "\") " << w << ", will sync-invalidate THIS layout via updateGeometry_helper";
#endif
            w->show();
        }
    }
    for (QWidget* w : sa_as_const(hideWidgets)) {
        if (!w->isHidden()) {
#if SARibbonCategoryLayout_DEBUG_PRINT
            qDebug() << "[seq" << ++s_debug_seq << "]     hide(" << w->metaObject()->className() << ",\"" << w->objectName()
                     << "\") " << w;
#endif
            w->hide();
        }
    }
}

/**
 * \if ENGLISH
 * @brief Return all panels
 * @return List of all panels in the layout
 * \endif
 *
 * \if CHINESE
 * @brief 返回所有panels
 * @return 布局中所有panel的列表
 * \endif
 */
QList< SARibbonPanel* > SARibbonCategoryLayout::panels() const
{
    QList< SARibbonPanel* > res;

    for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
        SARibbonPanel* p = item->toPanelWidget();
        res.append(p);
    }
    return (res);
}

/**
 * \if ENGLISH
 * @brief Find a panel by its object name
 * @param objname Object name of the panel to find
 * @return Panel with the specified object name, or nullptr if not found
 * \endif
 *
 * \if CHINESE
 * @brief 通过ObjectName查找panel
 * @param objname 要查找的panel的objectName
 * @return 找到的panel，若未找到则返回nullptr
 * \endif
 */
SARibbonPanel* SARibbonCategoryLayout::panelByObjectName(const QString& objname) const
{
    for (SARibbonCategoryLayoutItem* item : d_ptr->mItemList) {
        if (SARibbonPanel* panel = item->toPanelWidget()) {
            if (panel->objectName() == objname) {
                return panel;
            }
        }
    }
    return nullptr;
}

/**
 * \if ENGLISH
 * @brief Find a panel by its name
 * @param panelname Name of the panel to find
 * @return First panel with the specified name, or nullptr if not found
 * @note If there are multiple panels with the same name, only the first one will be returned
 * \endif
 *
 * \if CHINESE
 * @brief 通过名字查找panel
 * @param panelname 要查找的panel的名称
 * @return 找到的panel，若未找到则返回nullptr
 * @note 如果有重名，只会返回第一个符合条件的
 * \endif
 */
SARibbonPanel* SARibbonCategoryLayout::panelByName(const QString& panelname) const
{
    for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
        if (SARibbonPanel* panel = item->toPanelWidget()) {
            if (panel->panelName() == panelname) {
                return (panel);
            }
        }
    }
    return (nullptr);
}

/**
 * \if ENGLISH
 * @brief Find a panel by its index
 * @param i Index of the panel to find
 * @return Panel at the specified index, or nullptr if index is out of range
 * \endif
 *
 * \if CHINESE
 * @brief 通过索引找到panel，如果超过索引范围，会返回nullptr
 * @param i 要查找的panel的索引
 * @return 找到的panel，若索引超出范围则返回nullptr
 * \endif
 */
SARibbonPanel* SARibbonCategoryLayout::panelByIndex(int i) const
{
    if (i >= 0 && i < d_ptr->mItemList.size()) {
        return d_ptr->mItemList[ i ]->toPanelWidget();
    }
    return nullptr;
}

/**
 * \if ENGLISH
 * @brief Move a panel from one position to another
 * @param from Current index of the panel
 * @param to New index of the panel
 * \endif
 *
 * \if CHINESE
 * @brief 移动panel
 * @param from panel的当前索引
 * @param to panel的新索引
 * \endif
 */
void SARibbonCategoryLayout::movePanel(int from, int to)
{
    d_ptr->mItemList.move(from, to);
    doLayout();
}

/**
 * \if ENGLISH
 * @brief Return the number of panels
 * @return Number of panels in the layout
 * \endif
 *
 * \if CHINESE
 * @brief 返回panel的个数
 * @return 布局中panel的数量
 * \endif
 */
int SARibbonCategoryLayout::panelCount() const
{
    return d_ptr->mItemList.size();
}

/**
 * \if ENGLISH
 * @brief Find the index of a panel
 * @param p Panel to find
 * @return Index of the panel, or -1 if not found
 * \endif
 *
 * \if CHINESE
 * @brief 查找panel对应的索引
 * @param p 要查找的panel
 * @return panel的索引，若未找到则返回-1
 * \endif
 */
int SARibbonCategoryLayout::panelIndex(SARibbonPanel* p) const
{
    int c = panelCount();

    for (int i = 0; i < c; ++i) {
        if (d_ptr->mItemList[ i ]->toPanelWidget() == p) {
            return (i);
        }
    }
    return (-1);
}

/**
 * \if ENGLISH
 * @brief Get all panels
 * @return List of all panels in the layout
 * \endif
 *
 * \if CHINESE
 * @brief 获取所有的panel
 * @return 布局中所有panel的列表
 * \endif
 */
QList< SARibbonPanel* > SARibbonCategoryLayout::panelList() const
{
    QList< SARibbonPanel* > res;

    for (SARibbonCategoryLayoutItem* i : sa_as_const(d_ptr->mItemList)) {
        if (SARibbonPanel* p = i->toPanelWidget()) {
            res.append(p);
        }
    }
    return (res);
}

/**
 * \if ENGLISH
 * @brief Execute scrolling
 * @param px Scroll distance in pixels
 * @details In LTR mode, positive px scrolls right (decreases mXBase), negative scrolls left. In RTL mode, positive px scrolls right (increases mXBase), negative scrolls left.
 * \endif
 *
 * \if CHINESE
 * @brief 执行滚动
 * @param px 滚动的像素距离
 * @details 在 LTR 模式下，正 px 向右滚动（减小 mXBase），负 px 向左滚动。在 RTL 模式下，正 px 向右滚动（增加 mXBase），负 px 向左滚动。
 * \endif
 */
void SARibbonCategoryLayout::scroll(int px)
{
    // Calculate new position
    int targetX = d_ptr->mXBase + px;
    // Set position directly
    scrollTo(targetX);
}

/**
 * \if ENGLISH
 * @brief Scroll to a specified position
 * @param targetX Target scroll position in pixels
 * @details Delegates to setScrollPosition() which handles RTL boundary bounds.
 * \endif
 *
 * \if CHINESE
 * @brief 滚动到指定位置
 * @param targetX 目标滚动位置（像素）
 * @details 委托给 setScrollPosition()，该函数处理 RTL 边界限制。
 * \endif
 */
void SARibbonCategoryLayout::scrollTo(int targetX)
{
    setScrollPosition(targetX);
}

/**
 * \if ENGLISH
 * @brief Animate scrolling by a specified distance
 * @param px Scroll distance in pixels
 * @details Boundary checking is handled by scrollToByAnimate(), which applies RTL-specific bounds when saIsRTL() is true.
 * \endif
 *
 * \if CHINESE
 * @brief 带动画的滚动
 * @param px 滚动的像素距离
 * @details 边界检查由 scrollToByAnimate() 处理，当 saIsRTL() 为 true 时会应用 RTL 特定边界。
 * \endif
 */
void SARibbonCategoryLayout::scrollByAnimate(int px)
{
    int targetX = d_ptr->mXBase + px;
    scrollToByAnimate(targetX);
}

/**
 * \if ENGLISH
 * @brief Animate scrolling to a specified position
 * @param targetX Target scroll position in pixels
 * @details In LTR mode, targetX is bounded to [availableWidth-totalWidth, 0]. In RTL mode, targetX is bounded to [0, totalWidth-availableWidth].
 * \endif
 *
 * \if CHINESE
 * @brief 滚动到指定位置，带动画
 * @param targetX 目标滚动位置（像素）
 * @details 在 LTR 模式下，targetX 被限制在 [availableWidth-totalWidth, 0]。在 RTL 模式下，targetX 被限制在 [0, totalWidth-availableWidth]。
 * \endif
 */
void SARibbonCategoryLayout::scrollToByAnimate(int targetX)
{
    QPropertyAnimation* animation = d_ptr->mScrollAnimation;
    if (!animation) {
        scrollTo(targetX);
        return;
    }
    if (isAnimatingScroll() && targetX == d_ptr->mTargetScrollPosition) {
        return;  // Already at target position
    }
    // Calculate boundaries
    if (SA::saIsRTL()) {
        // RTL: mXBase ranges from 0 (start) to totalWidth-availableWidth (end)
        const int availableWidth     = categoryContentSize().width();
        const int maxBase            = qMax(0, d_ptr->mTotalWidth - availableWidth);
        d_ptr->mTargetScrollPosition = qBound(0, targetX, maxBase);
    } else {
        // LTR: mXBase ranges from availableWidth-totalWidth (min) to 0 (max)
        const int availableWidth     = categoryContentSize().width();
        const int minBase            = qMin(availableWidth - d_ptr->mTotalWidth, 0);
        d_ptr->mTargetScrollPosition = qBound(minBase, targetX, 0);
    }

    // If animation is running, stop current animation
    if (animation->state() == QPropertyAnimation::Running) {
        animation->stop();
    }

    // Set animation parameters
    animation->setStartValue(d_ptr->mXBase);
    animation->setEndValue(d_ptr->mTargetScrollPosition);
    animation->start();
}

/**
 * \if ENGLISH
 * @brief Get the current scroll position
 * @return Current scroll position in pixels
 * \endif
 *
 * \if CHINESE
 * @brief 滚动后的位置
 * @return 当前滚动位置（像素）
 * \endif
 */
int SARibbonCategoryLayout::scrollPosition() const
{
    return d_ptr->mXBase;
}

/**
 * \if ENGLISH
 * @brief Update scroll button visibility flags based on current scroll position
 * @details This is a lightweight alternative to updateGeometryArr() when only the scroll position has changed.
 *          It avoids calling sizeHint() on every panel by reusing the cached mTotalWidth.
 * \endif
 *
 * \if CHINESE
 * @brief 根据当前滚动位置更新滚动按钮可见性标志
 * @details 这是 updateGeometryArr() 的轻量级替代方案，仅当滚动位置改变时使用。
 *          通过复用缓存的 mTotalWidth 避免对每个面板调用 sizeHint()。
 * \endif
 */
void SARibbonCategoryLayout::updateScrollButtonVisibility()
{
    const int categoryWidth   = categoryContentSize().width();
    const int total           = d_ptr->mTotalWidth;
    const bool needsScrolling = (total > categoryWidth);

    if (!needsScrolling) {
        d_ptr->mIsRightScrollBtnShow = false;
        d_ptr->mIsLeftScrollBtnShow  = false;
        return;
    }
    if (SA::saIsRTL()) {
        // RTL: mXBase ranges from 0 (start, rightmost) to total-categoryWidth (end, leftmost)
        const int maxBase = qMax(0, total - categoryWidth);
        if (0 == d_ptr->mXBase) {
            d_ptr->mIsRightScrollBtnShow = false;
            d_ptr->mIsLeftScrollBtnShow  = true;
        } else if (d_ptr->mXBase >= maxBase) {
            d_ptr->mIsRightScrollBtnShow = true;
            d_ptr->mIsLeftScrollBtnShow  = false;
        } else {
            d_ptr->mIsRightScrollBtnShow = true;
            d_ptr->mIsLeftScrollBtnShow  = true;
        }
    } else {
        // LTR: mXBase ranges from categoryWidth-total (negative, end) to 0 (start, leftmost)
        if (0 == d_ptr->mXBase) {
            d_ptr->mIsRightScrollBtnShow = true;
            d_ptr->mIsLeftScrollBtnShow  = false;
        } else if (d_ptr->mXBase <= (categoryWidth - total)) {
            d_ptr->mIsRightScrollBtnShow = false;
            d_ptr->mIsLeftScrollBtnShow  = true;
        } else {
            d_ptr->mIsRightScrollBtnShow = true;
            d_ptr->mIsLeftScrollBtnShow  = true;
        }
    }
}

/**
 * \if ENGLISH
 * @brief Update scroll offset by translating pre-calculated geometries
 * @param newXBase New scroll position
 * @details This method avoids full layout recalculation by translating existing mWillSetGeometry values.
 *          If the layout is dirty (mDirty == true), it falls back to full updateGeometryArr() recalculation.
 *          This is used by setScrollPosition() during scroll animation to avoid per-frame invalidate().
 * \endif
 *
 * \if CHINESE
 * @brief 通过平移已计算的几何来更新滚动偏移
 * @param newXBase 新的滚动位置
 * @details 此方法通过平移已有的 mWillSetGeometry 值来避免全量布局重算。
 *          如果布局已标记为脏（mDirty == true），则回退到完整的 updateGeometryArr() 重算路径。
 *          供 setScrollPosition() 在滚动动画期间使用，避免每帧调用 invalidate()。
 * \endif
 */
void SARibbonCategoryLayout::updateScrollOffset(int newXBase)
{
    // If layout is dirty, fall back to full recalculation path
    if (d_ptr->mDirty) {
        d_ptr->mXBase = newXBase;
        d_ptr->mDirty = false;
        updateGeometryArr();
        doLayout();
        return;
    }
    // Calculate offset delta
    const int delta = newXBase - d_ptr->mXBase;
    if (0 == delta) {
        return;
    }
    // Update scroll position
    d_ptr->mXBase = newXBase;
    // Translate pre-calculated geometries by delta
    // In RTL mode, mWillSetGeometry contains mirrored coordinates, so negate delta
    const int actualDelta = SA::saIsRTL() ? -delta : delta;
    for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
        if (isItemActive(item)) {
            item->mWillSetGeometry.translate(actualDelta, 0);
            item->mWillSetSeparatorGeometry.translate(actualDelta, 0);
        }
    }
    // Update scroll button visibility for new position
    updateScrollButtonVisibility();
    // Apply translated geometries (mDirty is false, so doLayout skips updateGeometryArr)
    doLayout();
}

/**
 * \if ENGLISH
 * @brief Set the scroll position
 * @param pos New scroll position in pixels
 * @details In LTR mode, mXBase ranges from [availableWidth-totalWidth, 0] (negative values). In RTL mode, mXBase ranges from [0, totalWidth-availableWidth] (positive values).
 *          Uses updateScrollOffset() to avoid full layout recalculation during scroll animation.
 * \endif
 *
 * \if CHINESE
 * @brief 设置滚动位置
 * @param pos 新的滚动位置（像素）
 * @details 在 LTR 模式下，mXBase 范围为 [availableWidth-totalWidth, 0]（负值）。在 RTL 模式下，mXBase 范围为 [0, totalWidth-availableWidth]（正值）。
 *          使用 updateScrollOffset() 避免滚动动画期间的全量布局重算。
 * \endif
 */
void SARibbonCategoryLayout::setScrollPosition(int pos)
{
    // Boundary check
    const int availableWidth = categoryContentSize().width();
    if (SA::saIsRTL()) {
        // RTL: mXBase ranges from 0 (start, rightmost) to totalWidth-availableWidth (end, leftmost)
        const int maxBase  = qMax(0, d_ptr->mTotalWidth - availableWidth);
        const int newXBase = qBound(0, pos, maxBase);

        if (d_ptr->mXBase != newXBase) {
            updateScrollOffset(newXBase);
            if (parentWidget()) {
                parentWidget()->update();
            }
        }
    } else {
        // LTR: mXBase ranges from availableWidth-totalWidth (negative, end) to 0 (start, leftmost)
        const int minBase  = qMin(availableWidth - d_ptr->mTotalWidth, 0);
        const int newXBase = qBound(minBase, pos, 0);

        if (d_ptr->mXBase != newXBase) {
            updateScrollOffset(newXBase);
            if (parentWidget()) {
                parentWidget()->update();
            }
        }
    }
}

/**
 * \if ENGLISH
 * @brief Check if scrolling animation is in progress
 * @return True if scrolling animation is running, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 判断是否在滚动动画中
 * @return 滚动动画正在进行返回true，否则返回false
 * \endif
 */
bool SARibbonCategoryLayout::isAnimatingScroll() const
{
    return d_ptr->mScrollAnimation->state() == QPropertyAnimation::Running;
}

/**
 * \if ENGLISH
 * @brief Check if the layout has been scrolled
 * @return True if the layout has been scrolled (mXBase != 0), false otherwise
 * @details In LTR, mXBase is non-zero (negative) when scrolled. In RTL, mXBase is non-zero (positive) when scrolled.
 * \endif
 *
 * \if CHINESE
 * @brief 判断是否滚动过
 * @return 布局已滚动返回true，否则返回false
 * @details 在 LTR 模式下，mXBase 非零（负值）表示已滚动。在 RTL 模式下，mXBase 非零（正值）表示已滚动。
 * \endif
 */
bool SARibbonCategoryLayout::isScrolled() const
{
    return (d_ptr->mXBase != 0);
}

/**
 * \if ENGLISH
 * @brief Get the total width of the content
 * @return Total width of the content, which may be greater or less than the size.width
 * \endif
 *
 * \if CHINESE
 * @brief 这个宽度是实际内容的宽度，有可能大于size.width，也有可能小于
 * @return 实际内容的总宽度
 * \endif
 */
int SARibbonCategoryLayout::categoryTotalWidth() const
{
    return d_ptr->mTotalWidth;
}

/**
 * \if ENGLISH
 * @brief Set the alignment of the category
 * @param al Alignment type
 * @note Center alignment will center the panels
 * \endif
 *
 * \if CHINESE
 * @brief 设置Category的对齐方式
 * @param al 对齐方式
 * @note 居中对齐会让panel以居中进行对齐
 * \endif
 */
void SARibbonCategoryLayout::setCategoryAlignment(SARibbonAlignment al)
{
    if (d_ptr->mCategoryAlignment != al) {
        d_ptr->mCategoryAlignment = al;
        invalidate();
    }
}

/**
 * \if ENGLISH
 * @brief Get the alignment of the category
 * @return Current alignment of the category
 * \endif
 *
 * \if CHINESE
 * @brief Category的对齐方式
 * @return 当前Category的对齐方式
 * \endif
 */
SARibbonAlignment SARibbonCategoryLayout::categoryAlignment() const
{
    return d_ptr->mCategoryAlignment;
}

/**
 * \if ENGLISH
 * @brief Set the duration of the animation
 * @param duration Duration in milliseconds
 * @note Minimum duration is 50ms
 * \endif
 *
 * \if CHINESE
 * @brief 设置动画的持续时间
 * @param duration 毫秒
 * @note 最小50ms
 * \endif
 */
void SARibbonCategoryLayout::setAnimationDuration(int duration)
{
    if (d_ptr->mScrollAnimation) {
        d_ptr->mScrollAnimation->setDuration(qMax(50, duration));  // 最小50ms
    }
}

/**
 * \if ENGLISH
 * @brief Get the duration of the animation
 * @return Animation duration in milliseconds, or -1 if animation is not set
 * @note Default duration is 300ms
 * \endif
 *
 * \if CHINESE
 * @brief 动画的持续时间，默认300ms
 * @return 动画持续时间（毫秒），如果没有设置动画，返回-1
 * \endif
 */
int SARibbonCategoryLayout::animationDuration() const
{
    if (d_ptr->mScrollAnimation) {
        return d_ptr->mScrollAnimation->duration();
    }
    return -1;
}

void SARibbonCategoryLayout::setupAnimateScroll()
{
    if (!d_ptr->mScrollAnimation) {
        // 初始化滚动动画
        d_ptr->mScrollAnimation = new QPropertyAnimation(this, "scrollPosition", this);
        d_ptr->mScrollAnimation->setDuration(300);                       // 动画时长300ms
        d_ptr->mScrollAnimation->setEasingCurve(QEasingCurve::OutQuad);  // 缓动曲线
        d_ptr->mTargetScrollPosition = d_ptr->mXBase;
    }
}

/**
 * \if ENGLISH
 * @brief Handle left scroll button click
 * @details In LTR mode, scrolls panels to the right (reveals right-side hidden panels). In RTL mode, reverses direction to scroll left.
 * \endif
 *
 * \if CHINESE
 * @brief 处理左滚动按钮点击
 * @details 在 LTR 模式下，将面板向右滚动（显示右侧隐藏的面板）。在 RTL 模式下，反向滚动（向左）。
 * \endif
 */
void SARibbonCategoryLayout::onLeftScrollButtonClicked()
{
    SARibbonCategory* category = qobject_cast< SARibbonCategory* >(parentWidget());
    int width                  = category->width();
    width /= 2;
    // In RTL mode, reverse scroll direction: left button scrolls left instead of right
    if (SA::saIsRTL()) {
        scrollByAnimate(-width);
    } else {
        scrollByAnimate(width);
    }
}

/**
 * \if ENGLISH
 * @brief Handle right scroll button click
 * @details In LTR mode, scrolls panels to the left (reveals left-side hidden panels). In RTL mode, reverses direction to scroll right.
 * \endif
 *
 * \if CHINESE
 * @brief 处理右滚动按钮点击
 * @details 在 LTR 模式下，将面板向左滚动（显示左侧隐藏的面板）。在 RTL 模式下，反向滚动（向右）。
 * \endif
 */
void SARibbonCategoryLayout::onRightScrollButtonClicked()
{
    SARibbonCategory* category = qobject_cast< SARibbonCategory* >(parentWidget());
    int width                  = category->width();
    width /= 2;
    // In RTL mode, reverse scroll direction: right button scrolls right instead of left
    if (SA::saIsRTL()) {
        scrollByAnimate(width);
    } else {
        scrollByAnimate(-width);
    }
}

void SARibbonCategoryLayout::setGeometry(const QRect& rect)
{
    // 重入守卫：doLayout()对子panel执行show()时，QWidgetPrivate::setVisible会同步
    // invalidate本布局并立即调用QLayout::activate()->doResize()->setGeometry()，形成
    // doLayout->show->setGeometry->doLayout的循环（该循环曾导致每帧数千次重排）。
    // 此时当前几何即为目标几何，本次同步重入直接跳过；布局已标记为脏，Qt投递的
    // LayoutRequest事件会再做一次干净的重排，无需在此同步执行
    if (d_ptr->mInDoLayout) {
#if SARibbonCategoryLayout_DEBUG_PRINT
        qWarning() << "[GUARD] SARibbonCategoryLayout::setGeometry skipped re-entrant call from doLayout (category="
                   << parentWidget() << ", rect=" << rect << ")";
#endif
        return;
    }
    QRect old = geometry();
#if SARibbonCategoryLayout_DEBUG_PRINT
    const bool sameRect = (old == rect);
    if (sameRect) {
        ++d_ptr->mDebugSameRectCount;
    } else {
        d_ptr->mDebugSameRectCount = 0;
        d_ptr->mDebugLastRect      = rect;
    }
    qDebug() << "[seq" << ++s_debug_seq << "] SARibbonCategoryLayout::setGeometry(" << rect << ") [" << this
             << "] category=" << parentWidget() << ", old=" << old << ", sameRect=" << sameRect
             << ", sameRectCount=" << d_ptr->mDebugSameRectCount << ", dirty=" << d_ptr->mDirty
             << ", reentryDepth=" << d_ptr->mDebugReentryDepth;
#endif
    // 几何未变且布局不脏时才可跳过；布局脏（如panel显隐变化触发invalidate）时即使几何
    // 相同也必须重新执行doLayout，否则显隐/位置变化不会被应用
    if ((old == rect) && !d_ptr->mDirty) {
        return;
    }
    QLayout::setGeometry(rect);
    d_ptr->mDirty = false;
    updateGeometryArr();
    doLayout();
}

/**
 * \if ENGLISH
 * @brief Enable or disable panel compression
 * @details When enabled (the default), panels that do not fit in the category width are replaced by one
 *          large button showing the panel icon and name; clicking the button opens the panel in a popup.
 *          When disabled, the previous horizontal scrolling behaviour is used unchanged.
 * @param on True to enable panel compression
 * \endif
 *
 * \if CHINESE
 * @brief 启用或关闭面板压缩
 * @details 开启（默认）时，在 category 宽度内显示不下的面板会被替换为一个显示面板图标和名称的大按钮，
 *          点击按钮会以弹出窗口的形式显示面板内容；关闭时保持原有的水平滚动策略。
 * @param on 传入 true 开启面板压缩
 * \endif
 */
void SARibbonCategoryLayout::setPanelCompressionEnabled(bool on)
{
    if (d_ptr->mCompressionEnabled == on) {
        return;
    }
    d_ptr->mCompressionEnabled = on;
    if (!on && d_ptr->mPanelPopup) {
        d_ptr->mPanelPopup->closePanel();
    }
    invalidate();
    if (QWidget* p = parentWidget()) {
        p->updateGeometry();
    }
}

bool SARibbonCategoryLayout::isPanelCompressionEnabled() const
{
    return d_ptr->mCompressionEnabled;
}

/**
 * \if ENGLISH
 * @brief Sets the order in which panels are compressed
 * @details Panels in the list are compressed first, in the given order; the remaining panels are
 *          compressed from right to left. Panels that are not part of the category are ignored.
 * @param order Panels in compression priority order
 * \endif
 *
 * \if CHINESE
 * @brief 设置面板压缩顺序
 * @details 列表中的面板按给定顺序优先压缩，其余面板从右向左压缩；不属于当前 category 的面板会被忽略。
 * @param order 按压缩优先级排列的面板
 * \endif
 */
void SARibbonCategoryLayout::setPanelCollapseOrder(const QList< SARibbonPanel* >& order)
{
    if (d_ptr->mPanelCollapseOrder == order) {
        return;
    }
    d_ptr->mPanelCollapseOrder = order;
    invalidate();
    if (QWidget* p = parentWidget()) {
        p->updateGeometry();
    }
}

QList< SARibbonPanel* > SARibbonCategoryLayout::panelCollapseOrder() const
{
    return d_ptr->mPanelCollapseOrder;
}

bool SARibbonCategoryLayout::isPanelCompressed(SARibbonPanel* panel) const
{
    if (nullptr == panel) {
        return false;
    }
    for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
        if (item->toPanelWidget() == panel) {
            return item->isCompressed;
        }
    }
    return false;
}

void SARibbonCategoryLayout::showCompressedPanelPopup(SARibbonPanel* panel)
{
    QWidget* parent = parentWidget();
    if ((nullptr == parent) || (nullptr == panel)) {
        return;
    }
    SARibbonCategoryLayoutItem* item = nullptr;
    for (SARibbonCategoryLayoutItem* i : sa_as_const(d_ptr->mItemList)) {
        if (i->toPanelWidget() == panel) {
            item = i;
            break;
        }
    }
    if ((nullptr == item) || !item->isCompressed || (nullptr == item->compressedButton)) {
        return;
    }
    const QRect anchor(item->compressedButton->mapToGlobal(QPoint(0, 0)), item->compressedButton->size());
    const QMargins mag      = contentsMargins();
    const int contentHeight = qMax(1, parent->height() - mag.top() - mag.bottom());
    QPointer< SARibbonPanelCompressedButton > buttonGuard(item->compressedButton);
    // 在按钮的 mouseReleaseEvent 里直接 show() 一个 Qt::Popup，会被同一次 release 事件当作
    // “点击外部”立即关闭。延迟到事件循环下一轮再弹出，既有菜单的行为。
    QTimer::singleShot(0, this, [ this, panel, anchor, contentHeight, buttonGuard ]() {
        QWidget* popupParent = parentWidget();
        if ((nullptr == popupParent) || nullptr == panel || buttonGuard.isNull()) {
            return;
        }
        // 延迟到下一轮事件循环期间面板可能已经被展开或移除，只有仍处于压缩态时才弹出
        SARibbonCategoryLayoutItem* currentItem = nullptr;
        for (SARibbonCategoryLayoutItem* i : sa_as_const(d_ptr->mItemList)) {
            if (i->toPanelWidget() == panel) {
                currentItem = i;
                break;
            }
        }
        if ((nullptr == currentItem) || !currentItem->isCompressed
            || (currentItem->compressedButton != buttonGuard.data())) {
            return;
        }
        if (nullptr == d_ptr->mPanelPopup) {
            d_ptr->mPanelPopup = new SARibbonPanelPopup(popupParent);
            connect(d_ptr->mPanelPopup, &SARibbonPanelPopup::panelClosed, this, [ this ]() {
                for (SARibbonCategoryLayoutItem* i : sa_as_const(d_ptr->mItemList)) {
                    if (i->compressedButton) {
                        i->compressedButton->setDown(false);
                    }
                }
            });
        }
        // 面板即将被 reparent 到弹窗：先放行 Qt 的自动删项，见 takeAt() 的说明
        d_ptr->mExtractingWidget = panel;
        d_ptr->mPanelPopup->showForPanel(panel, anchor, contentHeight);
        d_ptr->mExtractingWidget = nullptr;
        if (!buttonGuard.isNull() && d_ptr->mPanelPopup->isShowing(panel)) {
            buttonGuard->setDown(true);
        }
    });
}

SARibbonPanelCompressedButton* SARibbonCategoryLayout::ensureCompressedButton(SARibbonCategoryLayoutItem* item)
{
    if (nullptr == item) {
        return nullptr;
    }
    if (nullptr == item->compressedButton) {
        QWidget* parent = parentWidget();
        SARibbonPanel* panel = item->toPanelWidget();
        if ((nullptr == parent) || (nullptr == panel)) {
            return nullptr;
        }
        SARibbonPanelCompressedButton* button = RibbonSubElementFactory->createRibbonPanelCompressedButton(parent);
        item->compressedButton                = button;
        button->setPanel(panel);
        connect(button, &QToolButton::clicked, this, [ this, panel ]() { showCompressedPanelPopup(panel); });
        // 面板的图标/名称/可压缩性变化都会影响压缩按钮和压缩决策
        connect(panel, &SARibbonPanel::panelIconChanged, this, [ this ](const QIcon&) { invalidate(); });
        connect(panel, &SARibbonPanel::panelNameChanged, this, [ this ](const QString&) { invalidate(); });
        connect(panel, &SARibbonPanel::canCompressChanged, this, [ this ](bool) { invalidate(); });
    } else {
        item->compressedButton->setPanel(item->toPanelWidget());
    }
    return item->compressedButton;
}

int SARibbonCategoryLayout::compressedButtonWidth(SARibbonCategoryLayoutItem* item)
{
    SARibbonPanelCompressedButton* button = ensureCompressedButton(item);
    if (nullptr == button) {
        return 0;
    }
    return button->sizeHint().width();
}

//=============================================================
// SARibbonCategoryLayoutItem
//=============================================================

SARibbonCategoryLayoutItem::SARibbonCategoryLayoutItem(SARibbonPanel* w) : QWidgetItem(w)
{
    separatorWidget  = nullptr;
    compressedButton = nullptr;
    isCompressed     = false;
    plannedCompressed = false;
}

SARibbonCategoryLayoutItem::~SARibbonCategoryLayoutItem()
{
}

SARibbonPanel* SARibbonCategoryLayoutItem::toPanelWidget()
{
    return qobject_cast< SARibbonPanel* >(widget());
}
