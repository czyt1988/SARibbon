#include "SARibbonGallery.h"
#include <QIcon>
#include <QApplication>
#include <QResizeEvent>
#include <QDebug>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QLabel>
#include <QSizeGrip>
#include <QActionGroup>
#include <QScreen>
#include <QStyle>
#include <QTimer>
#include <QSet>
#include <QScopedValueRollback>
#include "SARibbonQt5Compat.hpp"
#include "SARibbonElementManager.h"
#include "SARibbonUtil.h"

// 2.x 维护线没有 core 模块：3.0 的 calcGalleryPopupFit 在那边是 widgets/QML
// 共享的 core 函数；这里保留同签名同算法的本地版本，合并回 dev 时以 core 版为准。
namespace
{
struct GalleryPopupGroupMetrics
{
    int itemCount { 0 };
    int cellWidth { 1 };
    int cellHeight { 1 };
    int titleHeight { 0 };
    int viewportInset { 0 };
};

struct GalleryPopupFit
{
    int width { 0 };
    int height { 0 };
    bool fits { false };
};

int galleryPopupContentHeight(const QList< GalleryPopupGroupMetrics >& groups, int gridWidth, int chromeHeight)
{
    int h = qMax(chromeHeight, 0);
    for (const GalleryPopupGroupMetrics& g : groups) {
        const int cellW = qMax(g.cellWidth, 1);
        const int cellH = qMax(g.cellHeight, 1);
        const int count = qMax(g.itemCount, 0);
        const int viewW = qMax(gridWidth - qMax(g.viewportInset, 0), 1);
        const int cols  = qMax(viewW / cellW, 1);
        const int rows  = (count + cols - 1) / cols;
        h += qMax(g.titleHeight, 0) + rows * cellH;
    }
    return h;
}

GalleryPopupFit calcGalleryPopupFit(const QList< GalleryPopupGroupMetrics >& groups,
                                    int chromeWidth,
                                    int chromeHeight,
                                    int minWidth,
                                    int maxWidth,
                                    int heightBudget)
{
    GalleryPopupFit fit;
    const int lo         = qMax(minWidth, 1);
    const int hi         = qMax(maxWidth, lo);
    auto contentHeightAt = [ &groups, chromeWidth, chromeHeight ](int popupWidth) {
        return galleryPopupContentHeight(groups, qMax(popupWidth - chromeWidth, 1), chromeHeight);
    };
    int chosen = hi;
    if (contentHeightAt(lo) <= heightBudget) {
        chosen = lo;
    } else if (contentHeightAt(hi) <= heightBudget) {
        int a = lo;
        int b = hi;
        while (a < b) {
            const int mid = a + (b - a) / 2;
            if (contentHeightAt(mid) <= heightBudget) {
                b = mid;
            } else {
                a = mid + 1;
            }
        }
        chosen = a;
    }
    fit.width  = chosen;
    fit.height = contentHeightAt(chosen);
    fit.fits   = fit.height <= heightBudget;
    return fit;
}
}

#define ICON_ARROW_UP QIcon(":/SARibbon/image/resource/ArrowUp.png")
#define ICON_ARROW_DOWN QIcon(":/SARibbon/image/resource/ArrowDown.png")
#define ICON_ARROW_MORE QIcon(":/SARibbon/image/resource/ArrowMore.png")
/**
 * @brief The SARibbonGalleryPrivate class
 */
class SARibbonGallery::PrivateData
{
    SA_RIBBON_DECLARE_PUBLIC(SARibbonGallery)
public:
    static int sGalleryButtonMaximumWidth;
    SARibbonGalleryButton* mButtonUp { nullptr };
    SARibbonGalleryButton* mButtonDown { nullptr };
    SARibbonGalleryButton* mButtonMore { nullptr };
#if 0
    SARibbonMenu *popupWidget;
#else
    SARibbonGalleryViewport* mPopupWidget { nullptr };
#endif
    SARibbonGalleryGroup* mCurrentViewportGroup { nullptr };
    QBoxLayout* mButtonLayout { nullptr };
    QBoxLayout* mLayout { nullptr };
    bool mSingleRowMode { false };
    int mStretchFactor { 0 };  ///< 面板内水平拉伸系数，0 表示沿用既有均分行为
    PrivateData(SARibbonGallery* p) : q_ptr(p)
    {
    }

    void init()
    {
        mButtonUp   = new SARibbonGalleryButton(q_ptr);
        mButtonDown = new SARibbonGalleryButton(q_ptr);
        mButtonMore = new SARibbonGalleryButton(q_ptr);
        mButtonUp->setToolButtonStyle(Qt::ToolButtonIconOnly);
        mButtonDown->setToolButtonStyle(Qt::ToolButtonIconOnly);
        mButtonMore->setToolButtonStyle(Qt::ToolButtonIconOnly);
        mButtonUp->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        mButtonDown->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        mButtonMore->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        mButtonUp->setObjectName(QStringLiteral("SARibbonGalleryButtonUp"));
        mButtonDown->setObjectName(QStringLiteral("SARibbonGalleryButtonDown"));
        mButtonMore->setObjectName(QStringLiteral("SARibbonGalleryButtonMore"));
        mButtonUp->setMaximumWidth(sGalleryButtonMaximumWidth);
        mButtonDown->setMaximumWidth(sGalleryButtonMaximumWidth);
        mButtonMore->setMaximumWidth(sGalleryButtonMaximumWidth);
        mButtonUp->setIcon(ICON_ARROW_UP);
        mButtonDown->setIcon(ICON_ARROW_DOWN);
        mButtonMore->setIcon(ICON_ARROW_MORE);
        q_ptr->connect(mButtonUp, &QAbstractButton::clicked, q_ptr, &SARibbonGallery::pageUp);
        q_ptr->connect(mButtonDown, &QAbstractButton::clicked, q_ptr, &SARibbonGallery::pageDown);
        q_ptr->connect(mButtonMore, &QAbstractButton::clicked, q_ptr, &SARibbonGallery::showMoreDetail);
        // 信号转发
        q_ptr->connect(q_ptr, &SARibbonGallery::triggered, q_ptr, &SARibbonGallery::onTriggered);
        mPopupWidget          = nullptr;
        mCurrentViewportGroup = nullptr;
        mButtonLayout         = new QBoxLayout(QBoxLayout::TopToBottom);
        mButtonLayout->setSpacing(0);
        mButtonLayout->setContentsMargins(0, 0, 0, 0);
        mButtonLayout->addWidget(mButtonUp);
        mButtonLayout->addWidget(mButtonDown);
        mButtonLayout->addWidget(mButtonMore);
        QBoxLayout::Direction layoutDir = SA::saIsRTL() ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft;
        mLayout                         = new QBoxLayout(layoutDir);
        mLayout->setSpacing(0);
        mLayout->setContentsMargins(0, 0, 0, 0);
        mLayout->addLayout(mButtonLayout);
        mLayout->addStretch();
        q_ptr->setLayout(mLayout);
    }

    bool isValid() const
    {
        return (q_ptr != nullptr);
    }

    void createPopupWidget()
    {
        if (nullptr == mPopupWidget) {
            mPopupWidget = new SARibbonGalleryViewport(q_ptr);
        }
    }

    void setViewPort(const SARibbonGalleryGroup* v)
    {
        if (nullptr == mCurrentViewportGroup) {
            mCurrentViewportGroup = RibbonSubElementFactory->createRibbonGalleryGroup(q_ptr);
            mLayout->addWidget(mCurrentViewportGroup, 1);
        }

        mCurrentViewportGroup->setGalleryGroupStyle(v->galleryGroupStyle());
        mCurrentViewportGroup->setDisplayRow(v->displayRow());
        mCurrentViewportGroup->setSpacing(v->spacing());
        mCurrentViewportGroup->setGridMaximumWidth(v->gridMaximumWidth());
        mCurrentViewportGroup->setGridMinimumWidth(v->gridMinimumWidth());

        mCurrentViewportGroup->recalcGridSize(mCurrentViewportGroup->height());
        mCurrentViewportGroup->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        mCurrentViewportGroup->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        mCurrentViewportGroup->setModel(v->model());
        mCurrentViewportGroup->show();
    }
};

// 静态变量初始化

/**
 * @brief SARibbonGalleryPrivate::sGalleryButtonMaximumWidth
 */
int SARibbonGallery::PrivateData::sGalleryButtonMaximumWidth = 15;

//===================================================
// SARibbonGalleryButton
//===================================================

SARibbonGalleryButton::SARibbonGalleryButton(QWidget* parent) : QToolButton(parent)
{
}

SARibbonGalleryButton::~SARibbonGalleryButton()
{
}
//===================================================
// SARibbonGalleryViewport
//===================================================

SARibbonGalleryViewport::SARibbonGalleryViewport(QWidget* parent) : QScrollArea(parent)
{
    setWindowFlags(Qt::Popup);
    setAttribute(Qt::WA_ShowWithoutActivating);
    m_contentWidget = new QWidget(this);
    m_layout        = new QVBoxLayout(m_contentWidget);
    m_sizeGrip      = new QSizeGrip(this);
    // 配置内容窗口
    m_contentWidget->setObjectName("contentWidget");
    m_contentWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_layout->setSpacing(0);
    m_layout->setContentsMargins(1, 1, 1, 20);  // 底部预留手柄空间
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    // 配置滚动区域
    setWidget(m_contentWidget);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    // 背景色
    QPalette pal = palette();
    pal.setBrush(QPalette::Window, pal.brush(QPalette::Base));
    setPalette(pal);
    m_contentWidget->setPalette(pal);  // 确保视口背景一致
    m_contentWidget->setAutoFillBackground(true);

    // 配置尺寸手柄
    m_sizeGrip->setFixedSize(16, 16);
    m_sizeGrip->setCursor(Qt::SizeFDiagCursor);

    // setCornerWidget(m_sizeGrip);会在滚动条隐藏时也隐藏，导致非滚动条状态无法改变尺寸
    m_sizeGrip->setParent(viewport());  // 手柄挂在 viewport 上
    m_sizeGrip->setFixedSize(16, 16);
    m_sizeGrip->setCursor(Qt::SizeFDiagCursor);
    m_sizeGrip->raise();  // 保证在最上层

    // QSizeGrip 遵守顶层控件的最小尺寸，避免被拖成不可用的尺寸
    setMinimumSize(200, 120);
}

/**
 * @brief 添加窗口不带标题
 * @param w
 */
void SARibbonGalleryViewport::addWidget(QWidget* w)
{
    if (!w) {
        return;
    }
    w->setParent(m_contentWidget);
    w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);
    m_layout->addWidget(w);
    // 确保新添加的部件可见
    QCoreApplication::postEvent(this, new QEvent(QEvent::LayoutRequest));
}

/**
 * @brief 添加窗口，带标题
 * @param w
 * @param title
 */
void SARibbonGalleryViewport::addWidget(QWidget* w, const QString& title)
{
    if (!w) {
        return;
    }

    // 创建标题标签
    QLabel* label = new QLabel(title, m_contentWidget);
    label->setObjectName("titleLabel");
    label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Maximum);

    // 添加到布局
    if (w->parentWidget() != m_contentWidget) {
        w->setParent(m_contentWidget);
    }
    w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_layout->addWidget(label);
    m_layout->addWidget(w);

    // 记录映射关系
    m_widgetToTitleLabel[ w ] = label;

    // 确保新添加的部件可见
    QCoreApplication::postEvent(this, new QEvent(QEvent::LayoutRequest));
}

/**
 * @brief 通过SARibbonGalleryGroup获取对应的标题，用户可以通过此函数设置QLabel的属性
 * @param g
 * @return 如果没有管理group，将返回nullptr
 */
QLabel* SARibbonGalleryViewport::titleLabel(QWidget* w)
{
    return m_widgetToTitleLabel.value(w, nullptr);
}

/**
 * @brief 移除窗口
 * @param w
 */
void SARibbonGalleryViewport::removeWidget(QWidget* w)
{
    if (!w) {
        return;
    }

    // 移除标题标签（如果存在）
    if (QLabel* label = m_widgetToTitleLabel.take(w)) {
        m_layout->removeWidget(label);
        label->deleteLater();
    }

    // 移除主窗口
    m_layout->removeWidget(w);
    w->setParent(nullptr);  // 断开父子关系，由调用者管理

    // 触发布局更新
    QCoreApplication::postEvent(this, new QEvent(QEvent::LayoutRequest));
}

QList< SARibbonGalleryGroup* > SARibbonGalleryViewport::galleryGroupList() const
{
    return m_contentWidget->findChildren< SARibbonGalleryGroup* >(QString(), Qt::FindDirectChildrenOnly);
}

int SARibbonGalleryViewport::galleryHeight() const
{
    if (parent()) {
        if (SARibbonGallery* gallery = qobject_cast< SARibbonGallery* >(parent())) {
            return gallery->height();
        }
    }
    return 40;
}

/**
 * \if ENGLISH
 * @brief Natural content height at the given popup width
 * @param w Popup width (outer window width)
 * @return Height the vertical layout needs so no group is squeezed
 * @details Uses the same width the groups will actually receive: frame,
 *          scroll bar extent and layout margins are subtracted first. Widgets
 *          without a width-dependent height contribute their size hint; a
 *          negative height-for-width falls back to the size hint.
 * \endif
 *
 * \if CHINESE
 * @brief 指定弹窗宽度下的自然内容高度
 * @param w 弹窗宽度（外层窗口宽度）
 * @return 垂直布局所需的完整高度（保证不压缩任何组）
 * @details 扣除边框、滚动条与布局边距，使用各组实际得到的宽度计算；没有
 *          宽度相关高度的控件使用 sizeHint，heightForWidth 返回负值时回退
 *          到 sizeHint。
 * \endif
 */
int SARibbonGalleryViewport::heightHintForWidth(int w) const
{
    const int cw = contentWidthFor(w);
    int h        = 0;
    int visible  = 0;
    for (int i = 0; i < m_layout->count(); ++i) {
        QWidget* widget = m_layout->itemAt(i)->widget();
        if (!widget || widget->isHidden()) {
            continue;
        }
        int wh = 0;
        if (widget->hasHeightForWidth()) {
            wh = widget->heightForWidth(cw);
        }
        if (wh <= 0) {
            wh = widget->sizeHint().height();
        }
        h += wh;
        ++visible;
    }
    const QMargins mag = m_layout->contentsMargins();
    // 这里返回的是弹窗(外层)高度：内容布局高度加上滚动区域边框，再留 1px 余量，
    // 避免因为取整刚好触发滚动条
    h += mag.top() + mag.bottom() + m_layout->spacing() * qMax(visible - 1, 0);
    return h + 2 * frameWidth() + 1;
}

/**
 * \if ENGLISH
 * @brief Width the content widget receives inside a popup of the given width
 * \endif
 *
 * \if CHINESE
 * @brief 指定宽度的弹窗里内容窗口实际得到的宽度
 * \endif
 */
int SARibbonGalleryViewport::contentWidthFor(int popupWidth) const
{
    const QMargins mag = m_layout->contentsMargins();
    // 弹窗可见时以内容窗口的实际宽度为准：滚动条是否出现、边框多宽都已由
    // QScrollArea 落定，预测值哪怕差 1px 也会在列边界上多出一行
    if (isVisible() && m_contentWidget && m_contentWidget->width() > 0) {
        return qMax(m_contentWidget->width() - mag.left() - mag.right(), 1);
    }
    // 不可见时按最坏情况预留滚动条宽度：无论滚动条当前是否出现，网格列数与
    // 内容高度都从同一宽度推导，避免滚动条显隐导致列数在 0/1 之间来回跳动
    const int w = popupWidth - 2 * frameWidth() - style()->pixelMetric(QStyle::PM_ScrollBarExtent) - mag.left()
                  - mag.right();
    return qMax(w, 1);
}

/**
 * \if ENGLISH
 * @brief Recompute every group's grid metrics from the inline gallery height
 * \param galleryHeight Height of the inline gallery the popup hangs below
 * @details The popup reuses the inline cell size (same item appearance); the
 *          stale metrics were the root cause of the popup being sized before
 *          the groups knew their real height.
 * \endif
 *
 * \if CHINESE
 * @brief 按内联图库高度重新计算所有组的网格度量
 * @param galleryHeight 弹窗所挂靠的内联图库高度
 * @details 弹窗沿用内联单元格尺寸（条目外观一致）；此前弹窗在组的度量
 *          更新之前就被定尺寸，正是内容被压缩的根因。
 * \endif
 */
void SARibbonGalleryViewport::refreshGroupGridMetrics(int galleryHeight)
{
    const QList< SARibbonGalleryGroup* > groups = galleryGroupList();
    for (SARibbonGalleryGroup* group : groups) {
        group->recalcGridSize(galleryHeight);
    }
}

/**
 * \if ENGLISH
 * @brief Pin every group to its natural height at the popup width
 * @param popupWidth Outer popup width
 * @details QVBoxLayout shrinks widgets to their minimum size when the viewport
 *          is shorter than the preferred height, which squeezed every group
 *          into its 70px QListView minimum. Pinning the groups makes the
 *          content widget taller than the viewport instead, so the scroll area
 *          scrolls. Custom widgets only get a minimum so user layouts keep
 *          their expanding behavior.
 * \endif
 *
 * \if CHINESE
 * @brief 把每个组固定在其当前弹窗宽度下的自然高度
 * @param popupWidth 弹窗外层宽度
 * @details 视口高度小于首选高度时 QVBoxLayout 会把控件压到最小尺寸，所有组
 *          因此被压成 QListView 的 70px 最小值。固定组高度后内容窗口高于
 *          视口，滚动区域就会滚动。自定义控件只设最小高度，保留其扩展行为。
 * \endif
 */
void SARibbonGalleryViewport::applyContentMinimums(int popupWidth)
{
    if (m_applyingMinimums) {
        return;
    }
    QScopedValueRollback< bool > guard(m_applyingMinimums, true);
    const int cw = contentWidthFor(popupWidth);
    int total    = 0;
    int visible  = 0;
    for (int i = 0; i < m_layout->count(); ++i) {
        QWidget* widget = m_layout->itemAt(i)->widget();
        if (!widget || widget->isHidden()) {
            continue;
        }
        int wh = 0;
        if (widget->hasHeightForWidth()) {
            wh = widget->heightForWidth(cw);
        }
        if (wh <= 0) {
            wh = widget->sizeHint().height();
        }
        wh = qMax(wh, widget->minimumSizeHint().height());
        if (qobject_cast< SARibbonGalleryGroup* >(widget)) {
            // 组的高度必须精确等于自然高度，多出的空间留在底部，不能拉伸
            widget->setFixedHeight(wh);
        } else {
            widget->setMinimumHeight(wh);
        }
        total += wh;
        ++visible;
    }
    const QMargins mag = m_layout->contentsMargins();
    // 内容窗口的最小高度只算布局本身，滚动区域边框由弹窗高度承担
    total += mag.top() + mag.bottom() + m_layout->spacing() * qMax(visible - 1, 0);
    m_contentWidget->setMinimumHeight(total);
}

/**
 * \if ENGLISH
 * @brief Smallest popup width that keeps one grid column visible
 * \endif
 *
 * \if CHINESE
 * @brief 至少能显示一列网格的最小弹窗宽度
 * \endif
 */
int SARibbonGalleryViewport::contentMinimumWidth() const
{
    int w = 0;
    for (int i = 0; i < m_layout->count(); ++i) {
        QWidget* widget = m_layout->itemAt(i)->widget();
        if (!widget || widget->isHidden()) {
            continue;
        }
        int ww = widget->minimumSizeHint().width();
        if (SARibbonGalleryGroup* group = qobject_cast< SARibbonGalleryGroup* >(widget)) {
            ww = qMax(ww, group->gridSize().width() + 2 * group->frameWidth());
        }
        w = qMax(w, ww);
    }
    const QMargins mag = m_layout->contentsMargins();
    return w + mag.left() + mag.right() + 2 * frameWidth() + style()->pixelMetric(QStyle::PM_ScrollBarExtent);
}

/**
 * \if ENGLISH
 * @brief Shrink the popup height to the real content height once the layout settled
 * @details While the popup is hidden the content width has to be predicted, which
 *          can reserve one column too few and make the fit taller than needed.
 *          After show the content widget reports its real width, so this pass
 *          replaces the prediction with the exact natural height. A remembered
 *          user size always wins and is left untouched.
 * \endif
 *
 * \if CHINESE
 * @brief 布局稳定后把弹窗高度收拢到真实内容高度
 * @details 弹窗不可见时内容宽度只能预测，可能少算一列而把高度估大。显示后
 *          内容窗口给出真实宽度，本函数用精确自然高度替换预测值。记住的
 *          用户尺寸优先，不会被改动。
 * \endif
 */
void SARibbonGalleryViewport::refitPopupToContent()
{
    if (!isVisible() || m_hasUserSize || m_maxPopupHeight <= 0) {
        return;
    }
    refreshGroupGridMetrics(galleryHeight());
    applyContentMinimums(width());
    const int natural = heightHintForWidth(width());
    const int minH    = qMin(120, m_maxPopupHeight);
    // 只收拢、不放大：显示时的高度已经由“下方/上方可用空间”夹紧过，
    // 这里若按自然高度长回去，会把翻到上方的弹窗重新顶出锚点
    const int allowedH = m_lastProgrammaticSize.isValid() ? m_lastProgrammaticSize.height() : height();
    const int newH     = qBound(minH, qMin(natural, allowedH), allowedH);
    if (newH != height()) {
        // 先更新基准尺寸再 resize：resizeEvent 会把与基准不同的尺寸当成用户拖动，
        // 程序收拢高度不能触发这条判定
        m_lastProgrammaticSize = QSize(width(), newH);
        resize(width(), newH);
    }
    // 程序行为结束后把基准对齐到最终尺寸，关闭时不会误判成用户调整
    m_lastProgrammaticSize = size();
}

/**
 * \if ENGLISH
 * @brief Remember the current size when it differs from the last programmatic size
 * @details Called when the popup hides: a grip drag is the only way the size can
 *          differ from the size popupGeometry calculated, so this is where a
 *          user size is captured without racing the show path.
 * \endif
 *
 * \if CHINESE
 * @brief 当前尺寸与最近一次程序计算尺寸不同时记住它
 * @details 在弹窗隐藏时调用：尺寸只可能通过手柄拖动偏离 popupGeometry 计算
 *          的结果，因此在这里捕获用户尺寸不会和显示流程竞态。
 * \endif
 */
void SARibbonGalleryViewport::captureUserSizeIfChanged()
{
    if (!isVisible()) {
        return;
    }
    if (m_lastProgrammaticSize.isValid() && size() == m_lastProgrammaticSize) {
        return;
    }
    m_userSize    = size();
    m_hasUserSize = true;
}

/**
 * \if ENGLISH
 * @brief Compute the popup geometry for the given rectangles
 * @param anchorRect The gallery rectangle in global coordinates
 * @param ribbonRect The enclosing ribbon bar rectangle in global coordinates
 * @param availableRect The screen available geometry (task bar excluded)
 * @return Geometry to apply before show()
 * @details The width is the narrowest one whose natural content fits the
 *          available height (core calcGalleryPopupFit), so many items widen the
 *          popup instead of stacking into a tall squeezed column. Height and
 *          position are clamped to the screen; below the ribbon is preferred,
 *          above it is the fallback. A remembered user size wins over the
 *          fitted size but is still clamped to the screen.
 * \endif
 *
 * \if CHINESE
 * @brief 计算弹窗几何
 * @param anchorRect 图库在全局坐标下的矩形
 * @param ribbonRect 所属 RibbonBar 在全局坐标下的矩形
 * @param availableRect 屏幕可用区域（不含任务栏）
 * @return show() 之前应设置的几何
 * @details 宽度取“自然内容能落进可用高度”的最窄值（core
 *          calcGalleryPopupFit），内容多时弹窗变宽，而不是堆成又高又窄的
 *          一列。高度与位置夹紧到屏幕内；优先 Ribbon 下方，放不下再翻到
 *          上方。记住的用户尺寸优先于拟合尺寸，但仍夹紧到屏幕内。
 * \endif
 */
QRect SARibbonGalleryViewport::popupGeometry(const QRect& anchorRect, const QRect& ribbonRect, const QRect& availableRect)
{
    refreshGroupGridMetrics(galleryHeight());

    const int edgeMargin = 4;
    const int minWidth   = qMax(200, contentMinimumWidth());
    const int maxWidth   = qMax(minWidth, availableRect.width() - 2 * edgeMargin);
    const int maxHeight  = qMax(120, availableRect.height() - 2 * edgeMargin);
    const int minHeight  = qMin(120, maxHeight);

    // 垂直可用空间先算：宽度拟合只能使用“下方或上方”中较大的一侧，
    // 不能按整屏高度选宽度，否则窗口在屏幕下半部时会选出一个放不下的弹窗
    const int gap        = 2;
    const int belowY     = ribbonRect.bottom() + 1 + gap;
    const int belowSpace = availableRect.bottom() + 1 - belowY;
    const int aboveY     = ribbonRect.top() - gap;
    const int aboveSpace = aboveY - availableRect.top();
    const int sideBudget = qMax(minHeight, qMax(belowSpace, aboveSpace) - edgeMargin);
    const int fitBudget  = qMin(maxHeight, sideBudget);

    const QMargins mag = m_layout->contentsMargins();
    const int chromeWidth = mag.left() + mag.right() + 2 * frameWidth() + style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    int chromeHeight          = mag.top() + mag.bottom() + 2 * frameWidth() + 1;
    const int visibleChildren = [ this ]() {
        int n = 0;
        for (int i = 0; i < m_layout->count(); ++i) {
            QWidget* widget = m_layout->itemAt(i)->widget();
            if (widget && !widget->isHidden()) {
                ++n;
            }
        }
        return n;
    }();
    chromeHeight += m_layout->spacing() * qMax(visibleChildren - 1, 0);

    QList< GalleryPopupGroupMetrics > metrics;
    QSet< QLabel* > titleLabels;
    for (QLabel* label : m_widgetToTitleLabel) {
        titleLabels.insert(label);
    }
    for (int i = 0; i < m_layout->count(); ++i) {
        QWidget* widget = m_layout->itemAt(i)->widget();
        if (!widget || widget->isHidden()) {
            continue;
        }
        if (SARibbonGalleryGroup* group = qobject_cast< SARibbonGalleryGroup* >(widget)) {
            GalleryPopupGroupMetrics m;
            m.itemCount     = group->model() ? group->model()->rowCount(QModelIndex()) : 0;
            m.cellWidth     = qMax(group->gridSize().width(), 1);
            m.cellHeight    = qMax(group->gridSize().height(), 1);
            m.viewportInset = 2 * group->frameWidth();
            if (QLabel* title = titleLabel(group)) {
                m.titleHeight = title->sizeHint().height();
            }
            metrics.append(m);
        } else if (!titleLabels.contains(qobject_cast< QLabel* >(widget))) {
            // 自定义节不参与列数计算，高度整体计入固定开销；组标题的高度已经
            // 计入对应 group 的 titleHeight，不能在这里重复加一次
            chromeHeight += widget->sizeHint().height();
        }
    }

    int w = 0;
    int h = 0;
    if (m_hasUserSize && m_userSize.isValid()) {
        w = qBound(minWidth, m_userSize.width(), maxWidth);
        h = qBound(minHeight, m_userSize.height(), maxHeight);
    } else {
        // 先按“舒适高度”（可用侧空间的 85%）找宽度：内容能放下时不要顶满，
        // 更宽更扁的弹窗比又窄又高的一列更好用；舒适预算放不下时才用满可用高度
        const int comfortHeight = qMax(qMin(240, fitBudget), fitBudget * 85 / 100);
        GalleryPopupFit fit = calcGalleryPopupFit(metrics, chromeWidth, chromeHeight, minWidth, maxWidth, comfortHeight);
        if (!fit.fits) {
            fit = calcGalleryPopupFit(metrics, chromeWidth, chromeHeight, minWidth, maxWidth, fitBudget);
        }
        w = fit.width;
        h = qBound(minHeight, heightHintForWidth(w), maxHeight);
    }

    // 水平位置：LTR 与图库左缘对齐；RTL 与右缘对齐（弹窗向左展开）
    int x = SA::saIsRTL() ? (anchorRect.right() + 1 - w) : anchorRect.left();
    x     = qBound(availableRect.left() + edgeMargin, x, availableRect.right() + 1 - w - edgeMargin);

    // 垂直位置：优先 Ribbon 下方；上方放得下就翻上去；都放不下时用空间大的一侧并滚动
    int y = belowY;
    if (h <= belowSpace) {
        y = belowY;
    } else if (h <= aboveSpace) {
        y = aboveY - h;
    } else if (belowSpace >= aboveSpace) {
        h = qBound(minHeight, belowSpace - edgeMargin, maxHeight);
        y = belowY;
    } else {
        h = qBound(minHeight, aboveSpace - edgeMargin, maxHeight);
        y = aboveY - h;
    }
    y = qBound(availableRect.top() + edgeMargin, y, availableRect.bottom() + 1 - h - edgeMargin);

    m_maxPopupHeight       = maxHeight;
    m_lastProgrammaticSize = QSize(w, h);
    applyContentMinimums(w);
    return QRect(x, y, w, h);
}

/**
 * \if ENGLISH
 * @brief Remembered popup size, invalid when the user never resized it
 * \endif
 *
 * \if CHINESE
 * @brief 记住的弹窗尺寸；用户从未调整过大小时为无效 QSize
 * \endif
 */
QSize SARibbonGalleryViewport::userPopupSize() const
{
    return m_hasUserSize ? m_userSize : QSize();
}

/**
 * \if ENGLISH
 * @brief Remember a popup size for the following popups
 * @details Use it to restore a size persisted by the application; the size is
 *          clamped to the screen on every show.
 * \endif
 *
 * \if CHINESE
 * @brief 记住一个弹窗尺寸供后续弹出使用
 * @details 应用若要自行持久化尺寸，可在下次显示前调用；每次显示仍会夹紧到
 *          屏幕内。
 * \endif
 */
void SARibbonGalleryViewport::setUserPopupSize(const QSize& size)
{
    if (!size.isValid() || size.width() <= 0 || size.height() <= 0) {
        clearUserPopupSize();
        return;
    }
    m_userSize    = size;
    m_hasUserSize = true;
}

/**
 * \if ENGLISH
 * @brief Forget the remembered popup size
 * \endif
 *
 * \if CHINESE
 * @brief 清除记住的弹窗尺寸
 * \endif
 */
void SARibbonGalleryViewport::clearUserPopupSize()
{
    m_userSize    = QSize();
    m_hasUserSize = false;
}

/**
 * \if ENGLISH
 * @brief Whether a user popup size is remembered
 * \endif
 *
 * \if CHINESE
 * @brief 是否记住了用户弹窗尺寸
 * \endif
 */
bool SARibbonGalleryViewport::hasUserPopupSize() const
{
    return m_hasUserSize;
}

/**
 * @brief widget的标题改变
 * @param g
 * @param title
 */
void SARibbonGalleryViewport::onTitleChanged(QWidget* w, const QString& title)
{
    if (QLabel* label = titleLabel(w)) {
        label->setText(title);
    }
}

bool SARibbonGalleryViewport::eventFilter(QObject* o, QEvent* e)
{
    if (e->type() == QEvent::MouseButtonPress) {
        auto* me = static_cast< QMouseEvent* >(e);
        if (isVisible()) {  // 一定要加是否可见
            if (!rect().contains(mapFromGlobal(SA::compat::eventGlobalPos(me)))) {
                close();
                return true;  // 防止继续传递
            }
        }
    }
    return QScrollArea::eventFilter(o, e);
}

/**
 * \if ENGLISH
 * @brief Handle show events for the gallery viewport
 * @param e Show event
 * @details Installs an application-wide event filter to capture outside clicks,
 *          and recalculates grid sizes for all gallery groups to ensure correct
 *          sizing when the popup becomes visible.
 * \endif
 *
 * \if CHINESE
 * @brief 处理图库视口的显示事件
 * @param e 显示事件
 * @details 安装应用级事件过滤器以捕获外部点击，
 *          并重新计算所有图库组的grid尺寸，确保弹窗显示时尺寸正确。
 * \endif
 */
void SARibbonGalleryViewport::showEvent(QShowEvent* e)
{
    QScrollArea::showEvent(e);
    qApp->installEventFilter(this);  // 监听整个应用的所有事件
    // 弹窗显示时重新计算所有组的网格尺寸，确保内容度量与布局基于同一次结果
    refreshGroupGridMetrics(galleryHeight());
    applyContentMinimums(width());
    // 本次显示采用程序尺寸作为基准；用户拖动手柄造成的偏离在关闭时另记
    m_lastProgrammaticSize = size();
    // 内容窗口在本次 show 的布局完成后才拿到真实宽度，下一轮事件循环再收拢高度
    QTimer::singleShot(0, this, &SARibbonGalleryViewport::refitPopupToContent);
}

void SARibbonGalleryViewport::hideEvent(QHideEvent* e)
{
    // 手柄拖动是尺寸偏离程序计算值的唯一途径，关闭时把用户尺寸记下来
    captureUserSizeIfChanged();
    qApp->removeEventFilter(this);  // 隐藏后不监听,避免监听太多
    QScrollArea::hideEvent(e);
}

/**
 * \if ENGLISH
 * @brief Handle resize events for the gallery viewport
 * @param e Resize event
 * @details Updates the position of the size grip, positioning it at bottom-right for LTR and bottom-left for RTL.
 * \endif
 *
 * \if CHINESE
 * @brief 处理图库视口的调整大小事件
 * @param e 调整大小事件
 * @details 更新尺寸手柄的位置，LTR时位于右下角，RTL时位于左下角。
 * \endif
 */
void SARibbonGalleryViewport::resizeEvent(QResizeEvent* e)
{
    QScrollArea::resizeEvent(e);
    const int gripSize = 16;
    int x;
    if (SA::saIsRTL()) {
        x = 0;
    } else {
        x = viewport()->width() - gripSize;
    }
    const int y = viewport()->height() - gripSize;
    m_sizeGrip->move(x, y);
    m_sizeGrip->raise();  // 再保险一次
    // 宽度变化会改变每组列数与自然高度，必须同步固定高度，
    // 否则用户把弹窗拖窄后 QVBoxLayout 又会把组压扁
    applyContentMinimums(width());
    // 可见状态下偏离程序尺寸的唯一来源就是手柄拖动；立刻记住它，
    // 这样待执行的 refitPopupToContent 不会再覆盖用户刚拖出的尺寸
    if (isVisible() && m_lastProgrammaticSize.isValid() && size() != m_lastProgrammaticSize) {
        m_userSize    = size();
        m_hasUserSize = true;
    }
}

//===================================================
// SARibbonGallery
//===================================================

/**
 * \if ENGLISH
 * @brief Constructor for SARibbonGallery
 * @param parent Parent widget
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonGallery构造函数
 * @param parent 父窗口部件
 * \endif
 */
SARibbonGallery::SARibbonGallery(QWidget* parent) : QFrame(parent), d_ptr(new SARibbonGallery::PrivateData(this))
{
    d_ptr->init();
    setFrameShape(QFrame::Box);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumWidth(200);
}

/**
 * \if ENGLISH
 * @brief Destructor for SARibbonGallery
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonGallery析构函数
 * \endif
 */
SARibbonGallery::~SARibbonGallery()
{
}

/**
 * \if ENGLISH
 * @brief Get a blank SARibbonGalleryGroup
 * @return Pointer to the created SARibbonGalleryGroup
 * @details Creates and returns a new empty gallery group. The group is automatically added to the gallery.
 * \endif
 *
 * \if CHINESE
 * @brief 获取一个空白SARibbonGalleryGroup
 * @return 创建的SARibbonGalleryGroup指针
 * @details 创建并返回一个新的空白图库组。该组会自动添加到图库中。
 * \endif
 */
SARibbonGalleryGroup* SARibbonGallery::addGalleryGroup()
{
    SARibbonGalleryGroup* group = RibbonSubElementFactory->createRibbonGalleryGroup(this);
    addGalleryGroup(group);
    return (group);
}

/**
 * @brief 添加一组SARibbonGalleryGroup
 * @param group
 */
/**
 * \if ENGLISH
 * @brief Add an existing SARibbonGalleryGroup to the gallery
 * @param group Pointer to the gallery group to add
 * @details Adds a pre-existing gallery group to the gallery. The group will be displayed in the popup viewport.
 * \endif
 *
 * \if CHINESE
 * @brief 添加一个已存在的SARibbonGalleryGroup到图库
 * @param group 要添加的图库组指针
 * @details 将已存在的图库组添加到图库中。该组将在弹出视口中显示。
 * \endif
 */
void SARibbonGallery::addGalleryGroup(SARibbonGalleryGroup* group)
{
    group->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    // 弹窗里的组由外层 QScrollArea 负责滚动，组自身不再出现内部滚动条：
    // 组被固定为自然高度后内部滚动条只会遮住最后一列/最后一行
    group->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    group->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    SARibbonGalleryViewport* viewport = ensureGetPopupViewPort();
    viewport->addWidget(group, group->groupTitle());
    connect(group, &QAbstractItemView::clicked, this, &SARibbonGallery::onItemClicked);
    connect(group, &SARibbonGalleryGroup::groupTitleChanged, this, [ group, viewport ](const QString& t) {
        viewport->onTitleChanged(group, t);
    });
    connect(group, &SARibbonGalleryGroup::triggered, this, &SARibbonGallery::triggered);
    connect(group, &SARibbonGalleryGroup::hovered, this, &SARibbonGallery::hovered);
    if (!currentViewGroup()) {
        // 当前没有viewgroup才设置
        setCurrentViewGroup(group);
    }
}

/**
 * @brief 添加一组actions
 * @param title actions组的名字
 * @param actions
 * @return 返回SARibbonGalleryGroup，用户可以通过修改SARibbonGalleryGroup属性控制其显示方法
 */
/**
 * \if ENGLISH
 * @brief Quickly add a set of actions as a gallery group
 * @param title Title for the gallery group
 * @param actions List of actions to add to the group
 * @return Pointer to the created SARibbonGalleryGroup
 * @details Creates a new gallery group with the specified title and adds the provided actions to it.
 * \endif
 *
 * \if CHINESE
 * @brief 快速添加一组动作作为图库组
 * @param title 图库组标题
 * @param actions 要添加到组中的动作列表
 * @return 创建的SARibbonGalleryGroup指针
 * @details 创建一个具有指定标题的新图库组，并将提供的动作添加到其中。
 * \endif
 */
SARibbonGalleryGroup* SARibbonGallery::addCategoryActions(const QString& title, QList< QAction* > actions)
{
    SARibbonGalleryGroup* group = RibbonSubElementFactory->createRibbonGalleryGroup(this);
    if (!title.isEmpty()) {
        group->setGroupTitle(title);
    }
    group->addActionItemList(actions);
    addGalleryGroup(group);
    return (group);
}

/**
 * \if ENGLISH
 * @brief Set the currently displayed gallery group
 * @param group Pointer to the gallery group to display
 * @details Sets which gallery group should be displayed in the main gallery view (not the popup).
 * \endif
 *
 * \if CHINESE
 * @brief 设置当前显示的图库组
 * @param group 要显示的图库组指针
 * @details 设置哪个图库组应该在主图库视图中显示（非弹出窗口）。
 * \endif
 */
void SARibbonGallery::setCurrentViewGroup(SARibbonGalleryGroup* group)
{
    d_ptr->setViewPort(group);
    QApplication::postEvent(this, new QResizeEvent(size(), size()));
}

/**
 * \if ENGLISH
 * @brief Get the currently displayed gallery group
 * @return Pointer to the current gallery group, or nullptr if none is set
 * \endif
 *
 * \if CHINESE
 * @brief 获取当前显示的图库组
 * @return 当前图库组指针，如果未设置则返回nullptr
 * \endif
 */
SARibbonGalleryGroup* SARibbonGallery::currentViewGroup() const
{
    return (d_ptr->mCurrentViewportGroup);
}

/**
 * @brief 获取弹出窗口
 * @return
 */
/**
 * \if ENGLISH
 * @brief Get the popup viewport widget
 * @return Pointer to the popup viewport, or nullptr if not created yet
 * @details The popup viewport displays all gallery groups when the "more" button is clicked.
 * \endif
 *
 * \if CHINESE
 * @brief 获取弹出视口部件
 * @return 弹出视口指针，如果尚未创建则返回nullptr
 * @details 弹出视口在点击"更多"按钮时显示所有图库组。
 * \endif
 */
SARibbonGalleryViewport* SARibbonGallery::getPopupViewPort() const
{
    return d_ptr->mPopupWidget;
}

/**
 * @brief 设置最右边三个控制按钮的最大宽度（默认15）
 * @param w
 */
/**
 * \if ENGLISH
 * @brief Set the maximum width for gallery control buttons
 * @param w Maximum width in pixels
 * @details Sets the maximum width for the up, down, and more buttons on the gallery.
 * \endif
 *
 * \if CHINESE
 * @brief 设置图库控制按钮的最大宽度
 * @param w 最大宽度（像素）
 * @details 设置图库上、下和更多按钮的最大宽度。
 * \endif
 */
void SARibbonGallery::setGalleryButtonMaximumWidth(int w)
{
    SARibbonGallery::PrivateData::sGalleryButtonMaximumWidth = w;
}

/**
 * \if ENGLISH
 * @brief Set single-row display mode for gallery
 * @param on True to enable single-row mode, false to restore normal mode
 * @details In single-row mode, the scroll up/down buttons are hidden and only the dropdown
 *          "more" button remains visible. The button layout direction changes from vertical
 *          (TopToBottom) to horizontal (LeftToRight or RightToLeft depending on layout direction),
 *          so the dropdown button sits beside the gallery content instead of stacked vertically.
 *          When disabled, all three buttons are shown and the layout direction is restored to
 *          TopToBottom.
 * \endif
 *
 * \if CHINESE
 * @brief 设置图库的单行显示模式
 * @param on true启用单行模式，false恢复普通模式
 * @details 在单行模式下，上翻和下翻按钮被隐藏，仅保留下拉"更多"按钮可见。
 *          按钮布局方向从垂直（TopToBottom）变为水平（LeftToRight或RightToLeft，取决于布局方向），
 *          使下拉按钮与图库内容并排显示而非垂直堆叠。
 *          禁用时，恢复显示三个按钮并将布局方向恢复为TopToBottom。
 * \endif
 */
void SARibbonGallery::setSingleRowMode(bool on)
{
    d_ptr->mSingleRowMode = on;
    if (on) {
        d_ptr->mButtonUp->setVisible(false);
        d_ptr->mButtonDown->setVisible(false);
        d_ptr->mButtonMore->setVisible(true);
        QBoxLayout::Direction buttonDir = SA::saIsRTL() ? QBoxLayout::RightToLeft : QBoxLayout::LeftToRight;
        d_ptr->mButtonLayout->setDirection(buttonDir);
    } else {
        d_ptr->mButtonUp->setVisible(true);
        d_ptr->mButtonDown->setVisible(true);
        d_ptr->mButtonMore->setVisible(true);
        d_ptr->mButtonLayout->setDirection(QBoxLayout::TopToBottom);
    }
    d_ptr->mButtonLayout->update();
}

/**
 * \if ENGLISH
 * @brief Check if gallery is in single-row mode
 * @return True if single-row mode is active, false otherwise
 * \endif
 *
 * \if CHINESE
 * @brief 检查图库是否处于单行模式
 * @return 如果单行模式激活则返回true，否则返回false
 * \endif
 */
bool SARibbonGallery::isSingleRowMode() const
{
    return d_ptr->mSingleRowMode;
}

/**
 * \if ENGLISH
 * @brief Get the horizontal stretch factor of the gallery inside its panel
 * @return Stretch factor, 0 by default (0 keeps the legacy equal-share behavior)
 * \endif
 *
 * \if CHINESE
 * @brief 获取图库在面板内的水平拉伸系数
 * @return 拉伸系数，默认 0（0 表示沿用既有的均分行为）
 * \endif
 */
int SARibbonGallery::stretchFactor() const
{
    return d_ptr->mStretchFactor;
}

/**
 * \if ENGLISH
 * @brief Set the horizontal stretch factor of the gallery inside its panel
 * @param factor Stretch factor; 0 keeps the legacy equal-share behavior, >0 joins the weighted
 *               distribution together with other galleries in the same panel (a factor of 0 makes
 *               the gallery opt out of the extra width distribution)
 * @details Changing the factor triggers updateGeometry() and invalidates the parent panel's layout
 * \endif
 *
 * \if CHINESE
 * @brief 设置图库在面板内的水平拉伸系数
 * @param factor 拉伸系数；0 保持既有均分行为，>0 时与同面板内其他图库按权重分配额外宽度
 *               （系数为 0 的图库不参与额外宽度的分配）
 * @details 系数变化会触发 updateGeometry() 并使父面板布局失效
 * \endif
 */
void SARibbonGallery::setStretchFactor(int factor)
{
    if (factor < 0) {
        factor = 0;
    }
    if (d_ptr->mStretchFactor == factor) {
        return;
    }
    d_ptr->mStretchFactor = factor;
    Q_EMIT stretchFactorChanged(factor);
    updateGeometry();
    // 请求父面板重新布局
    if (QWidget* p = parentWidget()) {
        if (QLayout* pl = p->layout()) {
            pl->invalidate();
        } else {
            p->updateGeometry();
        }
    }
}

/**
 * @brief 上翻页
 */
/**
 * \if ENGLISH
 * @brief Scroll down one page in the current gallery group
 * @details Scrolls the current gallery group view down by one page (if a scrollbar is present).
 * \endif
 *
 * \if CHINESE
 * @brief 在当前图库组中向下滚动一页
 * @details 将当前图库组视图向下滚动一页（如果存在滚动条）。
 * \endif
 */
void SARibbonGallery::pageDown()
{
    if (d_ptr->mCurrentViewportGroup) {
        QScrollBar* vscrollBar = d_ptr->mCurrentViewportGroup->verticalScrollBar();
        if (!vscrollBar) {
            return;
        }
        int v = vscrollBar->value();
        v += vscrollBar->pageStep();
        vscrollBar->setValue(v);
    }
}

/**
 * @brief 下翻页
 */
/**
 * \if ENGLISH
 * @brief Scroll up one page in the current gallery group
 * @details Scrolls the current gallery group view up by one page (if a scrollbar is present).
 * \endif
 *
 * \if CHINESE
 * @brief 在当前图库组中向上滚动一页
 * @details 将当前图库组视图向上滚动一页（如果存在滚动条）。
 * \endif
 */
void SARibbonGallery::pageUp()
{
    if (d_ptr->mCurrentViewportGroup) {
        QScrollBar* vscrollBar = d_ptr->mCurrentViewportGroup->verticalScrollBar();
        if (!vscrollBar) {
            return;
        }
        int v = vscrollBar->value();
        v -= vscrollBar->pageStep();
        vscrollBar->setValue(v);
    }
}

/**
 * @brief 显示更多触发，默认弹出内部管理的SARibbonGalleryViewport，用户可重载此函数实现自定义的弹出
 */
/**
 * \if ENGLISH
 * @brief Show the popup viewport with all gallery groups
 * @details Displays the popup viewport containing all gallery groups when the "more" button is clicked.
 *          Users can override this function to implement custom popup behavior.
 * \endif
 *
 * \if CHINESE
 * @brief 显示包含所有图库组的弹出视口
 * @details 当点击"更多"按钮时，显示包含所有图库组的弹出视口。
 *          用户可以重写此函数以实现自定义的弹出行为。
 * \endif
 */
void SARibbonGallery::showMoreDetail()
{
    if (Q_UNLIKELY(!d_ptr->mPopupWidget))
        return;

    // 下拉锚在整个 Ribbon 下方，不覆盖 Ribbon；下方空间不足时再翻到上方
    const QRect anchor(mapToGlobal(QPoint(0, 0)), size());
    QRect ribbonRect  = anchor;
    QWidget* ancestor = this;
    while (ancestor->parentWidget()) {
        ancestor = ancestor->parentWidget();
        if (QByteArray(ancestor->metaObject()->className()).contains("SARibbonBar")) {
            ribbonRect = QRect(ancestor->mapToGlobal(QPoint(0, 0)), ancestor->size());
            break;
        }
    }
    const QScreen* scr = QGuiApplication::screenAt(anchor.center());
    if (!scr)  // 罕见情况：跨屏拖动后原屏幕消失
        scr = QGuiApplication::primaryScreen();
    const QRect avail = scr ? scr->availableGeometry() : QRect(0, 0, 1024, 768);

    // 尺寸与位置全部由视口按内容、窗口与屏幕计算；用户拖过手柄时沿用用户尺寸
    const QRect geo = d_ptr->mPopupWidget->popupGeometry(anchor, ribbonRect, avail);
    d_ptr->mPopupWidget->setGeometry(geo);
    d_ptr->mPopupWidget->show();
}

/**
 * \if ENGLISH
 * @brief Slot called when an item in a gallery group is clicked
 * @param index Model index of the clicked item
 * @details Handles item click events from gallery groups and triggers the corresponding action.
 * \endif
 *
 * \if CHINESE
 * @brief 当图库组中的项目被点击时调用的槽函数
 * @param index 被点击项目的模型索引
 * @details 处理来自图库组的项目点击事件并触发相应的动作。
 * \endif
 */
void SARibbonGallery::onItemClicked(const QModelIndex& index)
{
    QObject* obj                = sender();
    SARibbonGalleryGroup* group = qobject_cast< SARibbonGalleryGroup* >(obj);
    if (group) {
        setCurrentViewGroup(group);
        SARibbonGalleryGroup* curGroup = currentViewGroup();
        curGroup->scrollTo(index);
        curGroup->setCurrentIndex(index);
    }
}

/**
 * \if ENGLISH
 * @brief Slot called when an action is triggered from the gallery
 * @param action Pointer to the triggered action
 * @details Handles action trigger events and closes the popup viewport if it's open.
 * \endif
 *
 * \if CHINESE
 * @brief 当从图库触发动作时调用的槽函数
 * @param action 被触发动作的指针
 * @details 处理动作触发事件，并在弹出视口打开时关闭它。
 * \endif
 */
void SARibbonGallery::onTriggered(QAction* action)
{
    Q_UNUSED(action);
    // 点击后关闭弹出窗口
    if (d_ptr->mPopupWidget) {
        if (d_ptr->mPopupWidget->isVisible()) {
            d_ptr->mPopupWidget->hide();
        }
    }
}

SARibbonGalleryViewport* SARibbonGallery::ensureGetPopupViewPort()
{
    if (nullptr == d_ptr->mPopupWidget) {
        d_ptr->createPopupWidget();
    }
    return (d_ptr->mPopupWidget);
}

/**
 * \if ENGLISH
 * @brief Handle resize events for the gallery
 * @param event Resize event
 * @details Updates the layout of gallery groups when the gallery is resized.
 * \endif
 *
 * \if CHINESE
 * @brief 处理图库的调整大小事件
 * @param event 调整大小事件
 * @details 在图库调整大小时更新图库组的布局。
 * \endif
 */
void SARibbonGallery::resizeEvent(QResizeEvent* event)
{
    QFrame::resizeEvent(event);
    // 对SARibbonGalleryViewport所有SARibbonGalleryGroup重置尺寸
    int h = layout()->contentsRect().height();
    if (d_ptr->mCurrentViewportGroup) {
        h = d_ptr->mCurrentViewportGroup->height();
        d_ptr->mCurrentViewportGroup->recalcGridSize();
    }
    // 尺寸变化后必须重新计算gridsize，但仅在弹窗可见时才执行
    // 弹窗一旦创建就持久存在，关闭后仍会触发冗余重算
    if (d_ptr->mPopupWidget && d_ptr->mPopupWidget->isVisible()) {
        const QList< SARibbonGalleryGroup* > groups = d_ptr->mPopupWidget->galleryGroupList();
        for (SARibbonGalleryGroup* group : groups) {
            group->recalcGridSize(h);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Handle change events for the gallery
 * @param event Change event
 * @details Updates the layout direction when layout direction changes.
 * \endif
 *
 * \if CHINESE
 * @brief 处理图库的更改事件
 * @param event 更改事件
 * @details 在布局方向更改时更新布局方向。
 * \endif
 */
void SARibbonGallery::changeEvent(QEvent* event)
{
    QFrame::changeEvent(event);
    if (event->type() == QEvent::LayoutDirectionChange) {
        QBoxLayout::Direction layoutDir = SA::saIsRTL() ? QBoxLayout::LeftToRight : QBoxLayout::RightToLeft;
        d_ptr->mLayout->setDirection(layoutDir);
        if (d_ptr->mSingleRowMode) {
            QBoxLayout::Direction buttonDir = SA::saIsRTL() ? QBoxLayout::RightToLeft : QBoxLayout::LeftToRight;
            d_ptr->mButtonLayout->setDirection(buttonDir);
            d_ptr->mButtonLayout->update();
        }
        if (d_ptr->mPopupWidget) {
            d_ptr->mPopupWidget->update();
        }
    }
}
