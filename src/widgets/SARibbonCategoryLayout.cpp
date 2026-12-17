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
// plan-02 S6: the struct moved into core as SARibbonCategorySizeHints (engine input
// carrier); the collector stays here (separator size hints are widget queries)
using SizeHintCollection = SARibbon::Core::SARibbonCategorySizeHints;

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
    SizeHintCollection collectSizeHints();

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
SizeHintCollection SARibbonCategoryLayout::PrivateData::collectSizeHints()
{
    SizeHintCollection result;
    const int itemCount = mItemList.size();
    result.panelSizes.resize(itemCount);
    result.separatorSizes.resize(itemCount);
    result.compressedPanelWidths.resize(itemCount);
    result.canCompress.resize(itemCount);

    QMargins mag = q_ptr->contentsMargins();
    if (!mag.isNull()) {
        result.totalWidth += (mag.left() + mag.right());
    }
#if SARibbonCategoryLayout_DEBUG_PRINT
    int debug_i__ = 0;
    QString debug_collectSizeHints__;
#endif
    for (int i = 0; i < itemCount; ++i) {
        SARibbonCategoryLayoutItem* item = mItemList[ i ];
        SARibbonPanel* panel             = item->toPanelWidget();
        // 压缩面板在 category 中被隐藏，但 isHidden() 已按“已应用压缩态”放行，
        // 因此这里仍按面板原始 sizeHint 计算自然宽度
        if (item->isHidden() || (nullptr == panel)) {
// 如果是hide就直接跳过
#if SARibbonCategoryLayout_DEBUG_PRINT
            ++debug_i__;
            debug_collectSizeHints__ +=
                QString("   [%1](%2)is empty skip\n").arg(debug_i__).arg(item->toPanelWidget()->panelName());
#endif
            continue;
        }
        QSize panelSize = panel->sizeHint();
        QSize SeparatorSize(0, 0);
        if (item->separatorWidget) {
            SeparatorSize = item->separatorWidget->sizeHint();
        }
        result.panelSizes[ i ]     = panelSize;
        result.separatorSizes[ i ] = SeparatorSize;
        result.totalWidth += panelSize.width();
        result.totalWidth += SeparatorSize.width();
        if (panel->isExpanding()) {
            ++result.canExpandingCount;
        }
        // 压缩按钮的宽度：只有允许压缩的面板才需要创建按钮；宽度在引擎里用于压缩收益计算
        if (panel->isCanCompress()) {
            const int compressedWidth = q_ptr->compressedButtonWidth(item);
            if (compressedWidth > 0) {
                result.compressedPanelWidths[ i ] = compressedWidth;
                result.canCompress[ i ]           = true;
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
    // 计划 02 S6 Step B：算法体已纯搬移至 core 的 SARibbonCategoryLayoutEngine
    // （机械替换表见引擎 cpp 头部注释），本函数为适配器壳：
    // 收集 Input -> 调引擎 -> 回写状态 + 执行 widget 副作用（隐藏分割线 hide；
    // 外部调用路径 SARibbonCategory::updateItemGeometry 依赖本壳的副作用，NOTES B12-2）
    SARibbon::Core::SARibbonCategoryLayoutEngine::Input input;
    input.categoryWidth = category->width();
    input.margins       = contentsMargins();
    input.height        = category->height();
    input.y             = 0;
    input.alignment     = categoryAlignment();
    input.isRTL         = SA::saIsRTL();
    input.xBase         = d_ptr->mXBase;
    input.sizeHints     = d_ptr->collectSizeHints();
    // 面板压缩：决策在 core 引擎完成，本适配器只提供配置、压缩顺序与压缩按钮宽度
    input.compressionEnabled   = d_ptr->mCompressionEnabled;
    input.compressionHysteresis = d_ptr->mCompressionHysteresis;
    if (d_ptr->mCompressionEnabled && !d_ptr->mPanelCollapseOrder.isEmpty()) {
        for (SARibbonPanel* panel : sa_as_const(d_ptr->mPanelCollapseOrder)) {
            for (int i = 0; i < d_ptr->mItemList.size(); ++i) {
                if (d_ptr->mItemList[ i ]->toPanelWidget() == panel) {
                    input.compressionOrder.append(i);
                    break;
                }
            }
        }
    }

    QVector< SARibbon::Core::SARibbonAbstractCategoryItem* > items;
    items.reserve(d_ptr->mItemList.size());
    for (SARibbonCategoryLayoutItem* i : d_ptr->mItemList) {
        items.append(i);
    }

    SARibbon::Core::SARibbonCategoryLayoutEngine::Result r = mCategoryLayoutEngine.layout(items, input);

    // 回写 2.x 状态
    d_ptr->mXBase                = r.newXBase;
    d_ptr->mTotalWidth           = r.totalWidth;
    mCachedSizeHint              = r.sizeHint;
    mCachedMinSizeHint           = r.minSizeHint;
    d_ptr->mIsRightScrollBtnShow = r.scrollFlags.showRight;
    d_ptr->mIsLeftScrollBtnShow  = r.scrollFlags.showLeft;

    // 面板恢复展开后，承载它的弹出窗口已经没有意义
    if (d_ptr->mPanelPopup && d_ptr->mPanelPopup->hostedPanel()) {
        SARibbonPanel* popupPanel = d_ptr->mPanelPopup->hostedPanel();
        bool stillCompressed      = false;
        for (SARibbonCategoryLayoutItem* item : sa_as_const(d_ptr->mItemList)) {
            if (item->toPanelWidget() == popupPanel) {
                stillCompressed = item->resultCompressed;
                break;
            }
        }
        if (!stillCompressed) {
            d_ptr->mPanelPopup->closePanel();
        }
    }

    // widget 副作用：隐藏项的分割线 hide（2.x 在函数体内执行，留在壳内；
    // doLayout 的批处理照旧，两条路径幂等）
    for (SARibbonCategoryLayoutItem* item : d_ptr->mItemList) {
        if (item->isHidden() && item->separatorWidget) {
            item->separatorWidget->hide();
        }
    }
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
    // 滚动按钮矩形（含 RTL 左右互换）由 core 纯函数给出，QML 前端共用同一份几何
    // （计划 04 WS-A3，§4-4 禁止双实现条款）
    const SARibbon::Core::SARibbonScrollButtonRects btnRects =
        SARibbon::Core::scrollButtonRects(category->width(), category->height(), SA::saIsRTL());
    d_ptr->mLeftScrollBtn->setGeometry(btnRects.left);
    d_ptr->mRightScrollBtn->setGeometry(btnRects.right);
    QList< QWidget* > showWidgets, hideWidgets;
#if SARibbonCategoryLayout_DEBUG_PRINT
    int debug_i__(0);
#endif
    // 先确定最后一个可见项的索引：其分割线不显示（避免最右侧出现悬空分割线）
    int lastVisibleIndex = -1;
    const int itemsize   = d_ptr->mItemList.size();
    for (int i = itemsize - 1; i >= 0; --i) {
        if (!d_ptr->mItemList[ i ]->isHidden()) {
            lastVisibleIndex = i;
            break;
        }
    }
    SARibbonPanelPopup* panelPopup = d_ptr->mPanelPopup.data();
    for (int i = 0; i < itemsize; ++i) {
        SARibbonCategoryLayoutItem* item = d_ptr->mItemList[ i ];
        if (item->isHidden()) {
            item->isCompressed = false;
            hideWidgets << item->widget();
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
        if (item->resultCompressed) {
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
        item->isCompressed = item->resultCompressed;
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
    // 目标位置钳制走 core 纯函数（与 QML 前端共用，§4-4 禁止双实现条款）：
    // LTR 下 mXBase ∈ [availableWidth-totalWidth, 0]，RTL 下 ∈ [0, totalWidth-availableWidth]
    const int availableWidth     = categoryContentSize().width();
    d_ptr->mTargetScrollPosition = SARibbon::Core::clampScrollOffset(targetX, d_ptr->mTotalWidth, availableWidth, SA::saIsRTL());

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
    // 计划 02 S6-3：标志判定收敛为 core 单一纯函数（原 2.x 双实现之一，
    // 与 updateGeometryArr 内的判定语义等价，NOTES B12-1）
    SARibbon::Core::SARibbonScrollFlags f = SARibbon::Core::scrollButtonFlags(
        d_ptr->mTotalWidth, categoryContentSize().width(), d_ptr->mXBase, SA::saIsRTL());
    d_ptr->mIsRightScrollBtnShow = f.showRight;
    d_ptr->mIsLeftScrollBtnShow  = f.showLeft;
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
        if (!item->isHidden()) {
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
    // 计划 02 S6-3：钳制逻辑纯搬移至 core 的 clampScrollOffset（带 isRTL 入参）
    const int availableWidth = categoryContentSize().width();
    const int newXBase       = SARibbon::Core::clampScrollOffset(
        pos, d_ptr->mTotalWidth, availableWidth, SA::saIsRTL());
    if (d_ptr->mXBase != newXBase) {
        updateScrollOffset(newXBase);
        if (parentWidget()) {
            parentWidget()->update();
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
        // 动画时长与缓动曲线取自 core 常量，QML 前端共用（计划 04 WS-A3）
        d_ptr->mScrollAnimation->setDuration(SARibbon::Core::SCROLL_ANIMATION_DURATION);
        d_ptr->mScrollAnimation->setEasingCurve(QEasingCurve::OutQuad);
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
    // 步长（可视区宽度一半）与 RTL 符号翻转由 core 纯函数给出，QML 前端共用
    scrollByAnimate(SARibbon::Core::scrollButtonStep(category->width(), true, SA::saIsRTL()));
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
    // 步长（可视区宽度一半）与 RTL 符号翻转由 core 纯函数给出，QML 前端共用
    scrollByAnimate(SARibbon::Core::scrollButtonStep(category->width(), false, SA::saIsRTL()));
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
 * @details The layout always compresses the minimum number of panels that frees enough width. When
 *          several choices collapse the same number of panels, panels in this list win in the given
 *          order; the remaining panels are preferred from right to left. Panels that are not part of
 *          the category are ignored.
 * @param order Panels in compression priority order
 * \endif
 *
 * \if CHINESE
 * @brief 设置面板压缩顺序
 * @details 布局始终只压缩「放得下所需的最少数量」的面板。若多种选择压缩的数量相同，列表中的面板
 *          按给定顺序优先，其余面板从右向左优先；不属于当前 category 的面板会被忽略。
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
        QWidget* parent      = parentWidget();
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
    syncCompressedButtonStyle(item->compressedButton);
    return item->compressedButton;
}

/**
 * \if ENGLISH
 * @brief Push the category's current button style onto a compressed panel button
 * @details The compressed button is a child of the category, not of a panel, so the category style
 *          propagation (word wrap, icon-right-text, aspect ratios, icon sizes) never reaches it on
 *          its own. Without this sync a two-row ribbon keeps a two-line wrapped caption on the
 *          compressed button, which looks like a three-row button squeezed into a two-row ribbon.
 *          The style is re-applied on every layout pass (compressedButtonWidth() goes through
 *          ensureCompressedButton()), so switching the ribbon style at runtime also updates the
 *          compressed buttons. Setters are called only when the value actually differs: each of
 *          them invalidates the size hint and posts a LayoutRequest.
 * \endif
 *
 * \if CHINESE
 * @brief 把 category 当前的按钮样式同步到压缩面板按钮
 * @details 压缩按钮挂在 category 下，不是 panel 的子控件，category 的样式下发（换行、图标右侧文字、
 *          宽高比、图标尺寸）不会自动到达它。缺少这步同步时，两行模式下的压缩按钮仍按两行文字排版，
 *          看起来像一个三行按钮塞进了两行丝带。样式在每次布局时重新同步（compressedButtonWidth()
 *          经由 ensureCompressedButton()），因此运行期切换 ribbon 样式也会更新已存在的压缩按钮。
 *          只在取值不同时调用 setter：setter 会使 sizeHint 失效并投递 LayoutRequest。
 * @param button 要同步的压缩按钮
 * \endif
 */
void SARibbonCategoryLayout::syncCompressedButtonStyle(SARibbonPanelCompressedButton* button)
{
    if (nullptr == button) {
        return;
    }
    SARibbonCategory* category = ribbonCategory();
    if (nullptr == category) {
        return;
    }
    if (button->isEnableWordWrap() != category->isEnableWordWrap()) {
        button->setEnableWordWrap(category->isEnableWordWrap());
    }
    if (button->isEnableIconRightText() != category->isEnableIconRightText()) {
        button->setEnableIconRightText(category->isEnableIconRightText());
    }
    if (!qFuzzyCompare(button->buttonMaximumAspectRatio(), category->buttonMaximumAspectRatio())) {
        button->setButtonMaximumAspectRatio(category->buttonMaximumAspectRatio());
    }
    if (!qFuzzyCompare(button->largeButtonMinimumWidthRatio(), category->largeButtonMinimumWidthRatio())) {
        button->setLargeButtonMinimumWidthRatio(category->largeButtonMinimumWidthRatio());
    }
    bool iconSizeChanged = false;
    if (button->largeIconSize() != category->panelLargeIconSize()) {
        button->setLargeIconSize(category->panelLargeIconSize());
        iconSizeChanged = true;
    }
    if (button->smallIconSize() != category->panelSmallIconSize()) {
        button->setSmallIconSize(category->panelSmallIconSize());
        iconSizeChanged = true;
    }
    if (iconSizeChanged) {
        // setLargeIconSize() 不刷新缓存，统一在这里让下一次 sizeHint() 重算
        button->invalidateSizeHint();
    }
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

SARibbonCategoryLayoutItem::SARibbonCategoryLayoutItem(SARibbonPanel* w)
    : QWidgetItem(w), mWillSetGeometry(resultGeometry), mWillSetSeparatorGeometry(resultSeparatorGeometry)
{
    separatorWidget  = nullptr;
    compressedButton = nullptr;
    isCompressed     = false;
    resultCompressed = false;
}

SARibbonCategoryLayoutItem::~SARibbonCategoryLayoutItem()
{
}

SARibbonPanel* SARibbonCategoryLayoutItem::toPanelWidget()
{
    return qobject_cast< SARibbonPanel* >(widget());
}

// plan-02 S6：契约实现——isHidden 用 QWidgetItem::isEmpty 默认语义（控件隐藏且非窗口，
// 与 Panel 侧 action 可见性语义不同，两个布局各按各自 2.x 语义实现，不得统一）。
// 压缩面板被布局主动隐藏，但由压缩按钮占位，必须视为仍参与布局，否则压缩态会在下一轮
// 布局中被丢弃（对应 dev-2.0 isItemActive()）。
bool SARibbonCategoryLayoutItem::isHidden() const
{
    return isEmpty() && !isCompressed;
}

// plan-02 S6：契约实现——expandingDirections 精确映射 SARibbonPanel::isExpanding
// （2.x 的判定源是 sizePolicy 的水平策略）
Qt::Orientations SARibbonCategoryLayoutItem::expandingDirections() const
{
    // Qt5 QLayoutItem::widget() is non-const (Qt6 adds a const overload)
    QWidget* w = const_cast< SARibbonCategoryLayoutItem* >(this)->widget();
    if (SARibbonPanel* p = qobject_cast< SARibbonPanel* >(w)) {
        return p->isExpanding() ? Qt::Horizontal : Qt::Orientations();
    }
    return Qt::Orientations();
}

// plan-02 S6：契约 applyGeometry：转 QWidgetItem::setGeometry
void SARibbonCategoryLayoutItem::applyGeometry(const QRect& rect)
{
    setGeometry(rect);
}

// 契约实现——可扩展 panel 的内容宽度上限，直接转 SARibbonPanel::maximumExpandedWidth()
// （0 表示不限宽；非 SARibbonPanel 的 item 按不限宽处理，保持既有“吃满剩余宽度”行为）
int SARibbonCategoryLayoutItem::maximumExpandedWidth() const
{
    // Qt5 QLayoutItem::widget() is non-const (Qt6 adds a const overload)
    QWidget* w = const_cast< SARibbonCategoryLayoutItem* >(this)->widget();
    if (SARibbonPanel* p = qobject_cast< SARibbonPanel* >(w)) {
        return p->maximumExpandedWidth();
    }
    return 0;
}

// plan-02 S6：双基类同名虚函数消歧（转 QWidgetItem 实现）
QSize SARibbonCategoryLayoutItem::sizeHint() const
{
    return QWidgetItem::sizeHint();
}
