#include "SARibbonBar.h"
#include <QPointer>
#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QHash>
#include <QHoverEvent>
#include <QLinearGradient>
#include <QPainter>
#include <QResizeEvent>
#include <QScreen>
#include <QGuiApplication>
#include <QSet>
#include <QStyleOptionMenuItem>
#include <QTimer>
#include <QVariant>
#include <QDateTime>
#include <algorithm>
#include "SARibbonUtil.h"
#include "SARibbonAccessoryBar.h"
#include "SARibbonElementManager.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonStackedWidget.h"
#include "SARibbonTabBar.h"
#include "SARibbonApplicationButton.h"
#include <SARibbonCore/SARibbonBarGeometryEngine.h>
#include <SARibbonCore/SARibbonBarRegion.h>
#include <SARibbonCore/SARibbonMetrics.h>
#include "SARibbonButtonRow.h"
#include "SARibbonTitleIconWidget.h"
#include "SARibbonMainWindow.h"
#include "SARibbonMdiControlsStyle.h"
#include "SARibbonSystemButtonBar.h"
#include "SARibbonQt5Compat.hpp"
#include "SARibbonKeyTipController_p.h"
#include <SARibbonCore/SARibbonKeyTip.h>

#ifndef SARIBBONBAR_DEBUG_PRINT
#define SARIBBONBAR_DEBUG_PRINT 0
#endif
#if SARIBBONBAR_DEBUG_PRINT
#ifndef SARIBBONBAR_HELP_DRAW_RECT
#define SARIBBONBAR_HELP_DRAW_RECT(p, rect)                                                                            \
    do {                                                                                                               \
        p.save();                                                                                                      \
        QPen _pen(Qt::DashDotDotLine);                                                                                 \
        _pen.setColor(QColor(219, 26, 59));                                                                            \
        p.setPen(_pen);                                                                                                \
        p.setBrush(QBrush());                                                                                          \
        p.drawRect(rect);                                                                                              \
        p.restore();                                                                                                   \
    } while (0)
#endif
#endif
class _SAContextCategoryManagerData
{
public:
    SARibbonContextCategory* contextCategory;
    QList< int > tabPageIndex;
    bool operator==(const SARibbonContextCategory* contextPage)
    {
        return (this->contextCategory == contextPage);
    }
};

/**
 * @brief 隐藏category时保存的数据
 */
class _SARibbonHiddenCategoryData
{
public:
    SARibbonCategory* category { nullptr };
    int originalIndex { -1 };  ///< 隐藏前的tab索引，用于恢复显示时的位置参考
};

class SARibbonBar::PrivateData
{
    SA_RIBBON_DECLARE_PUBLIC(SARibbonBar)
public:
    QPointer< QAbstractButton > mApplicationButton;
    QPointer< SARibbonTabBar > mRibbonTabBar;
    QPointer< SARibbonStackedWidget > mStackedContainerWidget;
    QPointer< SARibbonAccessoryBar > mAccessoryBar;  ///< 在tab bar右边的按钮群
    QPointer< SARibbonQuickAccessBar > mQuickAccessBar;       ///< 快速响应栏
    QPointer< SARibbonTitleIconWidget > mTitleIconWidget;     ///< 标题栏图标

    QAction* mMinimumCategoryButtonAction { nullptr };  ///< 隐藏面板按钮action
    QIcon mMinimumModeButtonNormalIcon;   ///< 正常模式下隐藏面板按钮的图标，为空时使用style的标准图标
    QIcon mMinimumModeButtonMinimumIcon;  ///< 最小模式下隐藏面板按钮的图标，为空时使用style的标准图标
    QList< _SAContextCategoryManagerData > mCurrentShowingContextCategory;
    QList< SARibbonContextCategory* > mContextCategoryList;  ///< 存放所有的上下文标签
    QList< _SARibbonHiddenCategoryData > mHidedCategory;
    qint64 mTabBarLastClickTime { 0 };  ///< 记录tabbar点击的上次点击时间戳，tabbar无法区分双击单击，双击必定触发单击，因此需要此把快速单击去掉
    SARibbonBar::RibbonStyles mRibbonStyle { SARibbonBar::RibbonStyleLooseThreeRow };  ///< ribbon的风格
    SARibbonBar::RibbonMode mCurrentRibbonMode { SARibbonBar::NormalRibbonMode };      ///< 记录当前模式
    QList< QColor > mContextCategoryColorList;                                         ///< contextCategory的色系
    int mContextCategoryColorListIndex { -1 };                                         ///< 记录contextCategory色系索引
    QColor mTitleTextColor;  ///< 标题文字颜色,默认无效，无效的情况下和SARibbonBar的qss:color属性一致
    QColor mTabBarBaseLineColor { QColor(186, 201, 219) };                ///< tabbar 底部会绘制一条线条，定义线条颜色
    QColor mContextCategoryTitleTextColor { Qt::black };                  ///< 记录Context category的标题字体颜色
    Qt::Alignment mTitleAlignment { Qt::AlignCenter };                     ///< 标题对齐方式
    bool mIsTitleVisible { true };                                        ///< 标题是否显示
    QBrush mTitleBackgroundBrush { Qt::NoBrush };                         ///< 标题的背景颜色
    SARibbonAlignment mRibbonAlignment { SARibbonAlignment::AlignLeft };  ///< 对齐方式
    SARibbonPanel::PanelLayoutMode mDefaultPanelLayoutMode { SARibbonPanel::ThreeRowMode };  ///< 默认的PanelLayoutMode
    bool mEnableShowPanelTitle { true };                         ///< 是否允许panel的标题栏显示
    bool mPanelCompressionEnabled { true };                      ///< 面板宽度不足时是否压缩成按钮
    bool mEnableIconRightText { false };                         ///< 鏄惁鍚敤鍥炬爣鍙充晶鏂囧瓧妯″紡
    int mPanelSpacing { 0 };                                     ///< panel的spacing
    QSize mPanelSmallToolButtonSize { 20, 20 };                  ///< 记录panel的默认图标大小
    QSize mPanelLargeToolButtonSize { 32, 32 };                  ///< 记录panel的大图标尺寸
    SARibbonMainWindowStyles mMainWindowStyle;                   ///< 记录MainWindow的样式
    FpContextCategoryHighlight mFpContextHighlight { nullptr };  ///< 上下文标签高亮
    bool mEnableTabDoubleClickToMinimumMode { true };            ///< 是否允许tab双击激活ribbon的最小化模式
    bool mEnableWordWrap { true };                               ///< 是否允许文字换行
    qreal buttonMaximumAspectRatio { 1.4 };                      ///< 按钮的最大宽高比
    qreal largeButtonMinimumWidthRatio { 0.6 };                  ///< 大按钮最小宽度比例（相对于高度）
    int mUpdateDepth { 0 };                                      ///< 批量更新嵌套深度，>0 时跳过遍历
    bool mPendingWordWrapChange { false };                       ///< 待刷新的 wordWrap 变更
    bool mPendingShowPanelTitleChange { false };                 ///< 待刷新的 showPanelTitle 变更
    bool mPendingPanelLayoutModeChange { false };                ///< 待刷新的 panelLayoutMode 变更
    bool mPendingIconRightTextChange { false };                  ///< 待刷新的 iconRightText 变更
    bool mPendingPanelCompressionChange { false };               ///< 待刷新的 panelCompression 变更
    QTimer mRelayoutTimer;                                      ///< 延迟合并 relayout 请求的定时器

    // ---- region model (plan 08 S3) ----
    SARibbon::Core::SARibbonMetrics metrics;                        ///< measured row heights (moved from the deleted layout class)
    QRect mTitleRect;                                              ///< window title free area, filled by layoutTitleRect()
    bool mTabsOnTitle { false };                                   ///< compact: tab row merged into the title row
    bool mApplicationButtonVerticalExpansion { false };            ///< application button spans both rows
    bool mTitleIconWasVisibleBeforeExpansion { true };             ///< restore the title icon when expansion is turned off
    SARibbon::Core::SARibbonBarTabBarScalePolicy mTabBarScalePolicy {
        SARibbon::Core::SARibbonBarTabBarScalePolicy::Fill
    };                                                                ///< explicit tab bar width policy
    bool mTabBarScalePolicyExplicit { false };                      ///< true after setTabBarScalePolicy()
    bool mDoingBarLayout { false };                                ///< re-entrancy guard for doBarLayout()
    bool mForceCategoryStyle { false };                            ///< setRibbonStyle pushes the style to all categories exactly once
    QList< QPointer< SARibbonButtonRow > > mUserRows[ 4 ];         ///< user rows per region, visual order
    QHash< QAction*, QString > mActionKeyTips;                     ///< per-bar action placement tips (never written to QAction)
    QSet< QAction* > mKeyTipConnectedActions;                      ///< actions with one destroyed connection
    QString mApplicationButtonKeyTip;                              ///< application button placement tip
    bool mKeyTipsEnabled { true };                                 ///< Key Tips feature switch
    bool mKeyTipsActive { false };                                 ///< whether Key Tips are currently displayed
    QPointer< SARibbonKeyTipController > mKeyTipController;        ///< app event filter + overlay owner
public:
    PrivateData(SARibbonBar* par) : q_ptr(par)
    {
        mContextCategoryColorList = SARibbonBar::defaultContextCategoryColorList();
        mFpContextHighlight       = [](const QColor& c) -> QColor { return SA::makeColorVibrant(c); };
        mRelayoutTimer.setSingleShot(true);
        QObject::connect(&mRelayoutTimer, &QTimer::timeout, par, [this]() { this->relayout(); });
    }
    void init();
    // 创建QuickAccessBar
    SARibbonQuickAccessBar* createQuickAccessBar();
    // 创建右边工具栏
    SARibbonAccessoryBar* createAccessoryBar();
    // 创建标题栏图标
    SARibbonTitleIconWidget* createTitleIconWidget();
    // 设置一个ApplicationButton
    void setApplicationButton(QAbstractButton* btn);

    bool isContainContextCategoryInList(SARibbonContextCategory* contextCategory);

    void setMinimumMode();

    void setNormalMode();

    void updateMinimumModeButtonIcon();

    QColor getContextCategoryColor();

    void updateTabData();
    // 从tabData获取category指针
    SARibbonCategory* categoryFromTab(int tabIndex) const;
    // 设置tab的category数据
    void setCategoryToTab(int tabIndex, SARibbonCategory* category);
    // 根据category指针查找tab索引，O(n)
    int tabIndexForCategory(const SARibbonCategory* category) const;
    // 根据category在stacked widget中的顺序，计算正确的tab插入位置
    int calcCategoryInsertTabIndex(SARibbonCategory* category) const;
    // 是否使用ribbon边框，如果不是，将影响布局方式
    bool isUseRibbonFrame() const;
    // 计算上下文标签的标题矩形，矩形位置相对于SARibbonBar
    QRect calcContextCategoryTitleRect(const _SAContextCategoryManagerData& contextData);

    // 重新布局
    void relayout();

    // ---- region model (plan 08 S3) ----
    // Re-estimate row metrics and fix the bar height (former layout resetSize)
    void resetSize();
    // Feed style/font inputs into SARibbonMetrics (former layout estimateSizeHint)
    void estimateSizeHint();
    // The single geometry authority: build the region input, call core solve(), apply rects
    void doBarLayout();
    // Position the stacked container below the tab bar (former layout method)
    void layoutStackedContainerWidget();
    // Recompute the window title free area (former layout method)
    void layoutTitleRect();
    // Ask the categories to re-layout inside the stacked container
    void layoutCategory();
    // Minimum width of the tab bar including its margins
    int calcMinTabBarWidth() const;
    // Effective tab bar width policy (explicit setter wins)
    SARibbon::Core::SARibbonBarTabBarScalePolicy effectiveTabBarScalePolicy() const;
    // Row heights (former layout getters)
    int titleBarHeight() const;
    int tabBarHeight() const;
    int categoryHeight() const;
    int panelTitleHeight() const;
    // Tallest content hosted by the title-row button rows (0 when empty)
    int titleRowContentHeight() const;
    // Main bar heights (former layout methods)
    int minimumModeMainBarHeight() const;
    int normalModeMainBarHeight() const;
    // Region user rows and their accessors
    QList< SARibbonButtonRow* > userRows(SARibbon::Core::SARibbonBarRegion region) const;
    void addUserRow(SARibbonButtonRow* row, SARibbon::Core::SARibbonBarRegion region);
    bool removeUserRow(SARibbonButtonRow* row);

    // 把stacked widget的当前页同步到tabbar的当前索引
    void syncCurrentCategory();

    // 初始化新的父对象
    void initNewParent(QWidget* par);
};

void SARibbonBar::PrivateData::estimateSizeHint()
{
    QStyle* style = q_ptr->style();
    metrics.setStylePixelMetrics(style->pixelMetric(QStyle::PM_TabBarBaseHeight),
                                 style->pixelMetric(QStyle::PM_TabBarTabHSpace),
                                 style->pixelMetric(QStyle::PM_TabBarTabOverlap),
                                 style->pixelMetric(QStyle::PM_TitleBarHeight));
    metrics.setFontMetrics(q_ptr->fontMetrics());
    // Keep the 2.x recommendation cap: never ask for more than 80% of the screen.
    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        metrics.maxMinWidth = int(screen->availableGeometry().width() * 0.8);
    }
    metrics.estimateSizeHint(q_ptr->isThreeRowStyle(), q_ptr->isSingleRowStyle());
}

void SARibbonBar::PrivateData::resetSize()
{
    estimateSizeHint();
    // A hosted title-row widget may need more room than the font-derived default
    // (High Contrast's 2px borders make the search editor taller than the default
    // title row). Reserve the region solver's 1px row inset plus 2px of breathing
    // room per side; a caller-fixed title height always wins.
    if (!metrics.hasUserDefinedTitleBarHeight()) {
        constexpr int rowInset     = 1;
        constexpr int rowBreathing = 2;
        const int contentHeight    = titleRowContentHeight();
        if (contentHeight > 0) {
            metrics.titleBarHeight =
                qMax(metrics.titleBarHeight, contentHeight + 2 * (rowInset + rowBreathing));
        }
    }
    int mainBarHeight = SARibbon::Core::SARibbonMetrics::calcMainBarHeight(metrics.getActualTabBarHeight(),
                                                                          metrics.getActualTitleBarHeight(),
                                                                          metrics.getActualCategoryHeight(),
                                                                          mTabsOnTitle,
                                                                          q_ptr->currentRibbonState()
                                                                              == SARibbonBar::MinimumRibbonMode);
    if (q_ptr->maximumHeight() < mainBarHeight) {
        q_ptr->setMaximumHeight(QWIDGETSIZE_MAX);
    }
    const int oldHeight = q_ptr->height();
    q_ptr->setFixedHeight(mainBarHeight);
    metrics.minHeight = mainBarHeight;
    if (oldHeight == mainBarHeight) {
        // Height did not change: no resizeEvent will fire, so lay out explicitly.
        doBarLayout();
    }
}

void SARibbonBar::PrivateData::layoutTitleRect()
{
    SARibbon::Core::SARibbonBarGeometryEngine::TitleRectInput input;
    input.isRTL               = SA::saIsRTL();
    input.isCompactStyle      = q_ptr->isCompactStyle();
    input.ribbonWidth         = q_ptr->width();
    input.border              = q_ptr->contentsMargins();
    input.validTitleBarHeight = metrics.getActualTitleBarHeight();
    input.tabBarGeometry      = mRibbonTabBar ? mRibbonTabBar->geometry() : QRect();
    input.hasQuickAccessBar   = (mQuickAccessBar && mQuickAccessBar->isVisibleTo(q_ptr));
    if (input.hasQuickAccessBar) {
        input.quickAccessBarGeometry = mQuickAccessBar->geometry();
    }
    if (SARibbonSystemButtonBar* sysBar = q_ptr->findChild< SARibbonSystemButtonBar* >(QStringLiteral("objSARibbonSystemButtonBar"))) {
        if (sysBar->isVisibleTo(q_ptr)) {
            input.systemButtonSize = sysBar->size();
        }
    }
    const QList< int > visibleContextIndex = q_ptr->currentVisibleContextCategoryTabIndexs();
    input.hasContextTabs                   = !visibleContextIndex.empty();
    if (input.hasContextTabs && mRibbonTabBar) {
        input.contextFirstTabRect = mRibbonTabBar->tabRect(visibleContextIndex.first());
        input.contextLastTabRect  = mRibbonTabBar->tabRect(visibleContextIndex.last());
    }
    mTitleRect = SARibbon::Core::SARibbonBarGeometryEngine::layoutTitleRect(input);
}

void SARibbonBar::PrivateData::layoutStackedContainerWidget()
{
    if (!mStackedContainerWidget || !mRibbonTabBar) {
        return;
    }
    const QMargins border = q_ptr->contentsMargins();
    const QRect tabGeometry = mRibbonTabBar->geometry();
    int x = border.left();
    int y = tabGeometry.bottom() + 1;
    int w = q_ptr->width() - border.left() - border.right();
    int h = metrics.getActualCategoryHeight();
    if (mStackedContainerWidget->isPopupMode()) {
        const QPoint absPosition = q_ptr->mapToGlobal(QPoint(x, y));
        x                        = absPosition.x();
        y                        = absPosition.y();
    }
    mStackedContainerWidget->setNormalGeometry(QRect(x, y, w, h));
}

void SARibbonBar::PrivateData::layoutCategory()
{
    if (mStackedContainerWidget) {
        mStackedContainerWidget->layoutRequestInnerWidgets();
    }
}

int SARibbonBar::PrivateData::calcMinTabBarWidth() const
{
    if (!mRibbonTabBar) {
        return 0;
    }
    const QMargins mg = mRibbonTabBar->tabMargin();
    return mRibbonTabBar->sizeHint().width() + mg.left() + mg.right();
}

SARibbon::Core::SARibbonBarTabBarScalePolicy SARibbonBar::PrivateData::effectiveTabBarScalePolicy() const
{
    if (mTabBarScalePolicyExplicit) {
        return mTabBarScalePolicy;
    }
    // Pre-refactor behavior: the loose style fills the row when left aligned and
    // shrinks to content otherwise; the compact style always shrinks (otherwise
    // the tab bar would cover the title text).
    if (q_ptr->isCompactStyle()) {
        return SARibbon::Core::SARibbonBarTabBarScalePolicy::FitContent;
    }
    return (mRibbonAlignment == SARibbonAlignment::AlignLeft)
               ? SARibbon::Core::SARibbonBarTabBarScalePolicy::Fill
               : SARibbon::Core::SARibbonBarTabBarScalePolicy::FitContent;
}

int SARibbonBar::PrivateData::titleBarHeight() const
{
    return metrics.getActualTitleBarHeight();
}

int SARibbonBar::PrivateData::tabBarHeight() const
{
    return metrics.getActualTabBarHeight();
}

int SARibbonBar::PrivateData::categoryHeight() const
{
    return metrics.getActualCategoryHeight();
}

int SARibbonBar::PrivateData::panelTitleHeight() const
{
    return metrics.panelTitleHeight;
}

int SARibbonBar::PrivateData::titleRowContentHeight() const
{
    int contentHeight = 0;
    auto consider     = [&](const SARibbonButtonRow* row) {
        if (row && row->isVisibleTo(q_ptr)) {
            // Only hosted widgets (QWidgetAction) impose a real minimum: the
            // generated tool buttons are designed to shrink into the row and
            // must not inflate the title bar from their style padding.
            contentHeight = qMax(contentHeight, row->hostedWidgetMinimumHeight());
        }
    };
    consider(mQuickAccessBar.data());
    for (SARibbonButtonRow* row : userRows(SARibbon::Core::SARibbonBarRegion::TitleRowLeading)) {
        consider(row);
    }
    for (SARibbonButtonRow* row : userRows(SARibbon::Core::SARibbonBarRegion::TitleRowTrailing)) {
        consider(row);
    }
    return contentHeight;
}

int SARibbonBar::PrivateData::minimumModeMainBarHeight() const
{
    return SARibbon::Core::SARibbonMetrics::calcMainBarHeight(metrics.getActualTabBarHeight(),
                                                              metrics.getActualTitleBarHeight(),
                                                              metrics.getActualCategoryHeight(),
                                                              mTabsOnTitle,
                                                              true);
}

int SARibbonBar::PrivateData::normalModeMainBarHeight() const
{
    return SARibbon::Core::SARibbonMetrics::calcMainBarHeight(metrics.getActualTabBarHeight(),
                                                              metrics.getActualTitleBarHeight(),
                                                              metrics.getActualCategoryHeight(),
                                                              mTabsOnTitle,
                                                              false);
}

QList< SARibbonButtonRow* > SARibbonBar::PrivateData::userRows(SARibbon::Core::SARibbonBarRegion region) const
{
    QList< SARibbonButtonRow* > rows;
    const int index = int(region);
    if (index < 0 || index >= 4) {
        return rows;
    }
    for (const QPointer< SARibbonButtonRow >& row : mUserRows[ index ]) {
        if (row) {
            rows.append(row.data());
        }
    }
    return rows;
}

void SARibbonBar::PrivateData::addUserRow(SARibbonButtonRow* row, SARibbon::Core::SARibbonBarRegion region)
{
    const int index = int(region);
    if (!row || index < 0 || index >= 4) {
        return;
    }
    for (const QPointer< SARibbonButtonRow >& existing : mUserRows[ index ]) {
        if (existing == row) {
            return;
        }
    }
    if (row->parentWidget() != q_ptr) {
        row->setParent(q_ptr);
    }
    mUserRows[ index ].append(row);
    row->show();
    Q_EMIT q_ptr->regionWidgetsChanged();
    doBarLayout();
}

bool SARibbonBar::PrivateData::removeUserRow(SARibbonButtonRow* row)
{
    if (!row) {
        return false;
    }
    bool removed = false;
    for (int region = 0; region < 4; ++region) {
        for (int i = mUserRows[ region ].size() - 1; i >= 0; --i) {
            if (mUserRows[ region ].at(i) == row) {
                mUserRows[ region ].removeAt(i);
                removed = true;
            }
        }
    }
    if (removed) {
        row->hide();
        Q_EMIT q_ptr->regionWidgetsChanged();
        doBarLayout();
    }
    return removed;
}

void SARibbonBar::PrivateData::doBarLayout()
{
    if (mDoingBarLayout || !mRibbonTabBar || q_ptr->width() <= 0) {
        return;
    }
    mDoingBarLayout = true;

    // We are the menu bar, so QMdiArea moves the private QMdi::ControllerWidget of a
    // maximized sub window into this bar's corner. Qt6's Windows style paints those theme
    // parts at half resolution and scales the result up for large requests (the QTBUG-75927
    // workaround), which renders the minimize/restore/close glyphs blurry. The proxy style
    // replaces them with vector glyphs. This runs before the visibility filter below on
    // purpose: Qt may set the corner widget before it becomes visible, and a later layout
    // pass is not guaranteed, so a hidden corner widget still has to be patched. The
    // apply-to-widget guard makes it a no-op after the first time.
    SARibbonMdiControlsStyle::applyToMdiControllerWidget(q_ptr->cornerWidget(Qt::TopLeftCorner));
    SARibbonMdiControlsStyle::applyToMdiControllerWidget(q_ptr->cornerWidget(Qt::TopRightCorner));

    // ---- 1. Build the region table: fixed roles plus the user rows ----
    enum Role
    {
        RoleCorner = 0,
        RoleTitleIcon,
        RoleApplicationButton,
        RoleButtonRow,
        RoleSystemButton
    };
    struct Entry
    {
        QWidget* widget { nullptr };
        int role { RoleButtonRow };
        int rowSpan { 1 };
        int fixedWidth { -1 };
    };
    QVector< Entry > built[ 4 ];  // index = SARibbonBarRegion enum value
    auto push = [&](SARibbon::Core::SARibbonBarRegion region, QWidget* w, int role, int rowSpan = 1) {
        if (!w || !w->isVisibleTo(q_ptr)) {
            return;
        }
        Entry entry;
        entry.widget  = w;
        entry.role    = role;
        entry.rowSpan = rowSpan;
        built[ int(region) ].append(entry);
    };
    auto pushUserRows = [&](SARibbon::Core::SARibbonBarRegion region) {
        for (SARibbonButtonRow* row : userRows(region)) {
            if (row && row->isVisibleTo(q_ptr)) {
                Entry entry;
                entry.widget = row;
                entry.role   = RoleButtonRow;
                built[ int(region) ].append(entry);
            }
        }
    };

    using Region = SARibbon::Core::SARibbonBarRegion;
    const bool compact  = q_ptr->isCompactStyle();
    const bool merged   = mTabsOnTitle;
    const bool vertical = mApplicationButtonVerticalExpansion;

    push(Region::TitleRowLeading, q_ptr->cornerWidget(Qt::TopLeftCorner), RoleCorner);
    if (!vertical) {
        push(Region::TitleRowLeading, mTitleIconWidget.data(), RoleTitleIcon);
    }
    if (compact || vertical) {
        push(Region::TitleRowLeading, mApplicationButton.data(), RoleApplicationButton, vertical ? 2 : 1);
    }
    if (!compact) {
        push(Region::TitleRowLeading, mQuickAccessBar.data(), RoleButtonRow);
    }
    pushUserRows(Region::TitleRowLeading);

    if (!compact && !vertical) {
        push(Region::TabRowLeading, mApplicationButton.data(), RoleApplicationButton);
    }
    pushUserRows(Region::TabRowLeading);

    if (compact) {
        push(Region::TabRowTrailing, mQuickAccessBar.data(), RoleButtonRow);
    }
    pushUserRows(Region::TabRowTrailing);
    push(Region::TabRowTrailing, mAccessoryBar.data(), RoleButtonRow);
    push(Region::TabRowTrailing, q_ptr->cornerWidget(Qt::TopRightCorner), RoleCorner);

    pushUserRows(Region::TitleRowTrailing);
    if (q_ptr->isUseRibbonFrame()) {
        // S4: the system button bar is a normal entry of the title row trailing
        // region, always last. All styles reserve its width (defect C).
        if (SARibbonSystemButtonBar* sysBar =
                q_ptr->findChild< SARibbonSystemButtonBar* >(QStringLiteral("objSARibbonSystemButtonBar"))) {
            push(Region::TitleRowTrailing, sysBar, RoleSystemButton);
        }
    }

    const int titleH  = qMax(metrics.getActualTitleBarHeight(), 0);
    const int tabH    = qMax(metrics.getActualTabBarHeight(), 0);
    const int inset   = 1;
    const int spacing = 2;

    // A vertically expanded application button spans both rows, so the OTHER row
    // has to reserve the same width — otherwise the tab row starts under the
    // button and the tab bar/its first tabs draw on top of it (2.x parity). The
    // condition follows the actual merged state (tabOnTitle), not the style: the
    // two are independent public properties.
    if (!merged && vertical && mApplicationButton) {
        const int appHeight = qMax(titleH + tabH - 2 * inset, 0);
        QSize appSize       = SA::scaleSizeByHeight(mApplicationButton->sizeHint(), appHeight, 1.5);
        appSize.setWidth(qMax(appSize.width(), mApplicationButton->minimumWidth()));
        Entry spacer;
        spacer.widget     = nullptr;
        spacer.role       = RoleButtonRow;
        spacer.rowSpan    = 1;
        spacer.fixedWidth = appSize.width();
        built[ int(Region::TabRowLeading) ].prepend(spacer);
    }

    // ---- 2. Build the core solver input ----
    auto targetHeight = [&](int regionIndex, int rowSpan) {
        if (merged) {
            return qMax(titleH - 2 * inset, 0);
        }
        if (rowSpan >= 2) {
            return qMax(titleH + tabH - 2 * inset, 0);
        }
        if (regionIndex == int(Region::TabRowLeading) || regionIndex == int(Region::TabRowTrailing)) {
            return qMax(tabH - 2 * inset, 0);
        }
        return qMax(titleH - 2 * inset, 0);
    };

    SARibbon::Core::SARibbonBarRegionLayoutEngine::Input input;
    input.barRect        = q_ptr->rect();
    input.border         = q_ptr->contentsMargins();
    input.tabsOnTitleRow = merged;
    input.rightToLeft    = SA::saIsRTL();
    input.titleRowHeight = titleH;
    input.tabRowHeight   = tabH;
    input.spacing        = spacing;
    input.verticalInset  = inset;
    input.tabBarVisible  = !mRibbonTabBar->isHidden();
    input.tabBarMinimumWidth = calcMinTabBarWidth();
    input.tabBarScale        = effectiveTabBarScalePolicy();
    switch (mRibbonAlignment) {
    case SARibbonAlignment::AlignRight:
        input.tabBarAlignment = Qt::AlignRight;
        break;
    case SARibbonAlignment::AlignCenter:
        input.tabBarAlignment = Qt::AlignHCenter;
        break;
    default:
        input.tabBarAlignment = Qt::AlignLeft;
        break;
    }

    QVector< QWidget* > regionWidgets[ 4 ];
    for (int region = 0; region < 4; ++region) {
        for (const Entry& entry : built[ region ]) {
            SARibbon::Core::SARibbonBarRegionLayoutEngine::Item item;
            const int height = targetHeight(region, entry.rowSpan);
            if (entry.widget) {
                const QSize hint = entry.widget->sizeHint();
                QSize size;
                switch (entry.role) {
                case RoleApplicationButton:
                    // The application button carries a text caption (Office's "File"), so
                    // its width must follow sizeHint: the 1.5 aspect clamp alone shrinks a
                    // normal tab-row button below the caption width and QToolButton elides
                    // it to "...". Keep the clamp as a lower bound candidate so expanded
                    // button still scales, but never go below the requested width.
                    size = SA::scaleSizeByHeight(hint, height, 1.5);
                    size.setWidth(qMax(size.width(), hint.width()));
                    break;
                case RoleTitleIcon:
                    size = hint;
                    size.scale(height, height, Qt::KeepAspectRatio);
                    break;
                case RoleCorner:
                    size = SA::scaleSizeByHeight(hint, height);
                    break;
                default:
                    // Toolbar-like rows: width is the sizeHint, height comes from the row.
                    size = QSize(hint.width(), height);
                    break;
                }
                // Defect E: QWidget::setGeometry clamps to minimumWidth/minimumHeight,
                // so the solver must use the sizes the widget will actually get.
                size.setWidth(qMax(size.width(), entry.widget->minimumWidth()));
                item.size = size;
            } else {
                item.size = QSize(qMax(entry.fixedWidth, 0), height);
            }
            item.rowSpan = entry.rowSpan;
            input.items[ region ].append(item);
            regionWidgets[ region ].append(entry.widget);
        }
    }

    // ---- 3. One solve() call, then one loop that applies the rectangles ----
    const SARibbon::Core::SARibbonBarRegionLayoutEngine::Output output =
        SARibbon::Core::SARibbonBarRegionLayoutEngine::solve(input);
    // Window buttons are the one exception to the bar's content margins: they are
    // the OS caption buttons and must reach the window corner (full title height,
    // flush edge) or the close fill looks detached from the frame.
    SARibbonSystemButtonBar* systemBar = nullptr;
    if (q_ptr->isUseRibbonFrame()) {
        systemBar = q_ptr->findChild< SARibbonSystemButtonBar* >(QStringLiteral("objSARibbonSystemButtonBar"));
    }
    for (int region = 0; region < 4; ++region) {
        const int count = qMin(regionWidgets[ region ].size(), output.itemRects[ region ].size());
        for (int i = 0; i < count; ++i) {
            QWidget* widget = regionWidgets[ region ].at(i);
            if (widget) {
                QRect r = output.itemRects[ region ].at(i);
                if (widget == systemBar) {
                    r.setTop(0);
                    r.setHeight(titleH);
                    if (SA::saIsRTL()) {
                        r.moveLeft(0);
                    } else {
                        r.moveRight(q_ptr->width() - 1);
                    }
                }
                widget->setGeometry(r);
            }
        }
    }
    if (input.tabBarVisible) {
        mRibbonTabBar->setGeometry(output.tabBarRect);
    }
    if (metrics.minWidth != output.minimumWidth) {
        metrics.minWidth = output.minimumWidth;
        // The parent layout caches minimumSizeHint; a width-only change does not
        // fire a resize event, so notify it explicitly.
        q_ptr->updateGeometry();
    }

    layoutTitleRect();
    layoutStackedContainerWidget();

    mDoingBarLayout = false;
}

void SARibbonBar::PrivateData::init()
{
    q_ptr->setNativeMenuBar(false);

    // 3.0: no application button is built by default. The button is an optional
    // command entry (Office-style "File" button) and an empty one only adds a
    // meaningless block to the title row; applications opt in through
    // setApplicationButton(). The region table simply skips a null button.
    mRibbonTabBar = RibbonSubElementFactory->createRibbonTabBar(q_ptr);
    mRibbonTabBar->setObjectName(QStringLiteral("objSARibbonTabBar"));
    mRibbonTabBar->setDrawBase(false);
    q_ptr->connect(mRibbonTabBar.data(), &QTabBar::currentChanged, q_ptr, &SARibbonBar::onCurrentRibbonTabChanged);
    q_ptr->connect(mRibbonTabBar.data(), &QTabBar::tabBarClicked, q_ptr, &SARibbonBar::onCurrentRibbonTabClicked);
    q_ptr->connect(mRibbonTabBar.data(), &QTabBar::tabBarDoubleClicked, q_ptr, &SARibbonBar::onCurrentRibbonTabDoubleClicked);
    q_ptr->connect(mRibbonTabBar.data(), &QTabBar::tabMoved, q_ptr, &SARibbonBar::onTabMoved);
    //
    mStackedContainerWidget = RibbonSubElementFactory->createRibbonStackedWidget(q_ptr);
    mStackedContainerWidget->setObjectName(QStringLiteral("objSARibbonStackedContainerWidget"));
    q_ptr->connect(mStackedContainerWidget.data(), &SARibbonStackedWidget::hidWindow, q_ptr, &SARibbonBar::onStackWidgetHided);
    // 捕获事件，在popmode时必须用到
    mStackedContainerWidget->installEventFilter(q_ptr);
    // 快速工具栏
    createQuickAccessBar();
    // 右侧工具栏
    createAccessoryBar();
    // 创建图标窗口
    createTitleIconWidget();
    setNormalMode();

    q_ptr->setRibbonStyle(RibbonStyleLooseThreeRow);
    q_ptr->ensurePolished();
    mKeyTipController = new SARibbonKeyTipController(q_ptr);
}

SARibbonQuickAccessBar* SARibbonBar::PrivateData::createQuickAccessBar()
{
    mQuickAccessBar = RibbonSubElementFactory->createQuickAccessBar(q_ptr);
    mQuickAccessBar->setObjectName(QStringLiteral("objSARibbonQuickAccessBar"));
    mQuickAccessBar->setIconSize(QSize(18, 18));
    return mQuickAccessBar.data();
}

SARibbonAccessoryBar* SARibbonBar::PrivateData::createAccessoryBar()
{
    mAccessoryBar = RibbonSubElementFactory->createAccessoryBar(q_ptr);
    mAccessoryBar->setObjectName(QStringLiteral("objSARibbonAccessoryBar"));
    mAccessoryBar->setIconSize(QSize(18, 18));
    return mAccessoryBar.data();
}

SARibbonTitleIconWidget* SARibbonBar::PrivateData::createTitleIconWidget()
{
    mTitleIconWidget = RibbonSubElementFactory->createRibbonTitleIconWidget(q_ptr);
    return mTitleIconWidget.data();
}

/**
 * \if ENGLISH
 * @brief Apply the application button. The bar takes ownership; nullptr clears it.
 * \endif
 *
 * \if CHINESE
 * @brief 设置应用按钮。所有权归bar，nullptr表示清除
 * \endif
 */
void SARibbonBar::PrivateData::setApplicationButton(QAbstractButton* btn)
{
    if (mApplicationButton) {
        mApplicationButton->hide();
        mApplicationButton->deleteLater();
    }
    if (btn) {
        if (btn->parent() != q_ptr) {
            btn->setParent(q_ptr);
        }
        if (btn->objectName().isEmpty()) {
            btn->setObjectName(QStringLiteral("SARibbonApplicationButton"));
        }
        btn->setVisible(true);
        btn->show();
        q_ptr->connect(btn, &QAbstractButton::clicked, q_ptr, &SARibbonBar::applicationButtonClicked);
    }
    mApplicationButton = btn;
}

bool SARibbonBar::PrivateData::isContainContextCategoryInList(SARibbonContextCategory* contextCategory)
{
    for (int i = 0; i < mCurrentShowingContextCategory.size(); ++i) {
        if (mCurrentShowingContextCategory[ i ] == contextCategory) {
            return (true);
        }
    }
    return (false);
}

/**
 * @brief 设置最小模式
 */
void SARibbonBar::PrivateData::setMinimumMode()
{
    mCurrentRibbonMode = SARibbonBar::MinimumRibbonMode;
    mStackedContainerWidget->setPopupMode();
    mStackedContainerWidget->setFocusPolicy(Qt::NoFocus);
    mStackedContainerWidget->clearFocus();
    mRibbonTabBar->setFocus();
    mStackedContainerWidget->hide();
    resetSize();
    layoutStackedContainerWidget();
}

/**
 * @brief 按当前模式更新隐藏面板按钮的图标
 *
 * Updates the minimum mode button's icon for the current mode: the icon set by
 * SARibbonBar::setMinimumModeButtonIcon, or the style's standard icon when none is set.
 */
void SARibbonBar::PrivateData::updateMinimumModeButtonIcon()
{
    if (!mMinimumCategoryButtonAction) {
        return;
    }
    const bool isMinimum = q_ptr->isMinimumMode();
    QIcon icon           = isMinimum ? mMinimumModeButtonMinimumIcon : mMinimumModeButtonNormalIcon;
    if (icon.isNull()) {
        icon = q_ptr->style()->standardIcon(isMinimum ? QStyle::SP_TitleBarUnshadeButton : QStyle::SP_TitleBarShadeButton,
                                            nullptr);
    }
    mMinimumCategoryButtonAction->setIcon(icon);
}

/**
 * @brief 设置正常模式
 */
void SARibbonBar::PrivateData::setNormalMode()
{
    mCurrentRibbonMode = SARibbonBar::NormalRibbonMode;
    mStackedContainerWidget->setNormalMode();
    mStackedContainerWidget->setFocus();
    mStackedContainerWidget->show();
    resetSize();
    layoutStackedContainerWidget();
}

/**
 * @brief 获取ContextCategory的color
 * @return
 */
QColor SARibbonBar::PrivateData::getContextCategoryColor()
{
    if (mContextCategoryColorList.isEmpty()) {
        mContextCategoryColorListIndex = -1;
        return (QColor());
    }
    ++mContextCategoryColorListIndex;
    if ((mContextCategoryColorListIndex >= mContextCategoryColorList.size()) || (mContextCategoryColorListIndex < 0)) {
        mContextCategoryColorListIndex = 0;
    }
    return (mContextCategoryColorList.at(mContextCategoryColorListIndex));
}

/**
 * @brief 更新上下文标签的tab索引信息
 *
 * 当tab发生增删移动时，上下文标签管理的tab索引会失效，需要重新刷新
 */
void SARibbonBar::PrivateData::updateTabData()
{
    int tabcount = mRibbonTabBar->count();
    // 刷新ContextCategory的tab索引信息
    for (_SAContextCategoryManagerData& cd : mCurrentShowingContextCategory) {
        cd.tabPageIndex.clear();
        for (int i = 0; i < cd.contextCategory->categoryCount(); ++i) {
            SARibbonCategory* category = cd.contextCategory->categoryPage(i);
            int foundIndex             = tabIndexForCategory(category);
            cd.tabPageIndex.append(foundIndex);
        }
    }
}

/**
 * @brief 从tabData中获取SARibbonCategory指针
 * @param tabIndex tab索引
 * @return category指针，如果无效返回nullptr
 */
SARibbonCategory* SARibbonBar::PrivateData::categoryFromTab(int tabIndex) const
{
    QVariant var = mRibbonTabBar->tabData(tabIndex);
    if (var.isValid()) {
        return reinterpret_cast< SARibbonCategory* >(var.value< quintptr >());
    }
    return nullptr;
}

/**
 * @brief 将category指针存入tab的tabData中
 * @param tabIndex tab索引
 * @param category category指针
 */
void SARibbonBar::PrivateData::setCategoryToTab(int tabIndex, SARibbonCategory* category)
{
    mRibbonTabBar->setTabData(tabIndex, QVariant::fromValue(reinterpret_cast< quintptr >(category)));
}

/**
 * @brief 根据category指针查找对应的tab索引
 * @param category category指针
 * @return tab索引，未找到返回-1
 */
int SARibbonBar::PrivateData::tabIndexForCategory(const SARibbonCategory* category) const
{
    int tabcount = mRibbonTabBar->count();
    for (int i = 0; i < tabcount; ++i) {
        if (categoryFromTab(i) == category) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief 根据category在stacked widget中的顺序，计算正确的tab插入位置
 *
 * 当批量隐藏/显示category时，原先保存的originalIndex可能已不正确（因为其他tab也被移除/插入了）。
 * 此方法通过stacked widget的顺序（即category的逻辑顺序）来计算正确的插入位置。
 * @param category 要插入的category
 * @return 应该插入的tab索引
 */
int SARibbonBar::PrivateData::calcCategoryInsertTabIndex(SARibbonCategory* category) const
{
    int stackIndex = mStackedContainerWidget->indexOf(category);
    if (stackIndex < 0) {
        return mRibbonTabBar->count();
    }
    // 遍历stacked widget中在此category之前的所有widget
    // 找到最后一个当前可见（有tab）的category，插入位置为其tab索引+1
    // O(stack + tabs): build the category -> tab index map once instead of
    // calling tabIndexForCategory (O(tabs)) inside the stack loop.
    QHash< const SARibbonCategory*, int > tabIndexByCategory;
    const int tabCount = mRibbonTabBar->count();
    tabIndexByCategory.reserve(tabCount);
    for (int i = 0; i < tabCount; ++i) {
        if (const SARibbonCategory* c = categoryFromTab(i)) {
            tabIndexByCategory.insert(c, i);
        }
    }
    int insertPos = 0;
    for (int i = 0; i < stackIndex; ++i) {
        SARibbonCategory* c = qobject_cast< SARibbonCategory* >(mStackedContainerWidget->widget(i));
        if (!c) {
            continue;
        }
        const auto it = tabIndexByCategory.constFind(c);
        if (it != tabIndexByCategory.constEnd()) {
            insertPos = it.value() + 1;
        }
    }
    return insertPos;
}

/**
 * @brief 获取当前tabbar的样式
 */
bool SARibbonBar::PrivateData::isUseRibbonFrame() const
{
    return mMainWindowStyle.testFlag(SARibbonMainWindowStyleFlag::UseRibbonFrame);
}

QRect SARibbonBar::PrivateData::calcContextCategoryTitleRect(const _SAContextCategoryManagerData& contextData)
{
    QRect contextTitleRect;
    SARibbonTabBar* ribbonTabBar = mRibbonTabBar.data();
    const QMargins border        = q_ptr->contentsMargins();
    const QList< int >& indexs   = contextData.tabPageIndex;
    if (!indexs.isEmpty()) {
        contextTitleRect = ribbonTabBar->tabRect(indexs.first());
        QRect endRect    = ribbonTabBar->tabRect(indexs.last());
        contextTitleRect.setRight(endRect.right());
        contextTitleRect.translate(ribbonTabBar->x(), ribbonTabBar->y());
        contextTitleRect.setHeight(ribbonTabBar->height() - 1);  // 减1像素，避免tabbar基线覆盖
        contextTitleRect -= ribbonTabBar->tabMargin();
        // 把区域顶部扩展到窗口顶部
        contextTitleRect.setTop(border.top());
    }
    return contextTitleRect;
}

void SARibbonBar::PrivateData::relayout()
{
    doBarLayout();
#if SARIBBONBAR_DEBUG_PRINT
    qDebug() << "SARibbonBar relayout";
#endif
}

/**
 * @brief 把stacked widget的当前页同步到tabbar的当前索引
 *
 * QTabBar在insertTab/removeTab时会在函数内部同步发出currentChanged信号，
 * 而insertTab之后才会调用setCategoryToTab写入category指针，
 * 因此onCurrentRibbonTabChanged在tabbar从空变为非空时无法解析出category，
 * stacked widget的页面不会被切换（issue #160）。
 * 建立tab和category的映射后需要调用此函数补一次同步。
 */
void SARibbonBar::PrivateData::syncCurrentCategory()
{
    const int index = mRibbonTabBar->currentIndex();
    if (index < 0) {
        return;
    }
    SARibbonCategory* category = categoryFromTab(index);
    if (category && mStackedContainerWidget->currentWidget() != category) {
        mStackedContainerWidget->setCurrentWidget(category);
    }
}

void SARibbonBar::PrivateData::initNewParent(QWidget* par)
{
    if (!par) {
        return;
    }
    q_ptr->connect(par, &QWidget::windowTitleChanged, q_ptr, &SARibbonBar::onWindowTitleChanged);
    q_ptr->connect(par, &QWidget::windowIconChanged, q_ptr, &SARibbonBar::onWindowIconChanged);
    // 父窗口发生了改变，一般就是加入到了MainWindow中，这时要同步父窗口的信息到图标
    SARibbonTitleIconWidget* titleIcon = q_ptr->titleIconWidget();
    if (!titleIcon) {
        return;
    }

    if (q_ptr->isApplicationButtonVerticalExpansion()) {
        titleIcon->hide();
        return;
    }

    // 非垂直展开模式：尝试设置为 MainWindow 的图标
    if (auto* mainwindow = qobject_cast< SARibbonMainWindow* >(par)) {
        int th = q_ptr->titleBarHeight();
        titleIcon->setWidget(mainwindow);
        titleIcon->setIcon(mainwindow->windowIcon());
        // Modern caption icons are small (16-20px); a title-height icon turns the
        // window logo into the loudest element of the header.
        const int iconSide = qBound(16, th - 10, 20);
        titleIcon->setIconSize(QSize(iconSide, iconSide));
        titleIcon->show();
        titleIcon->raise();
    } else {
        titleIcon->hide();
    }
}

//===================================================
// SARibbonBar
//===================================================

/**
 * \if ENGLISH
 * @brief SARibbonBar constructor
 * @param parent Parent widget
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonBar构造函数
 * @param parent 父窗口
 * \endif
 */
SARibbonBar::SARibbonBar(QWidget* parent) : QMenuBar(parent), d_ptr(new SARibbonBar::PrivateData(this))
{
    d_ptr->init();
    d_ptr->initNewParent(parent);
}

SARibbonBar::~SARibbonBar()
{
    if (d_ptr && d_ptr->mKeyTipController) {
        d_ptr->mKeyTipController->detach();
    }
}

/**
 * \if ENGLISH
 * @brief Check if the ribbon style is two-row mode
 * @param s Ribbon style
 * @return true if it's two-row style, false if it's three-row style
 * \endif
 *
 * \if CHINESE
 * @brief 判断样式是否为2行
 * @param s  ribbon样式
 * @return 2行返回true，返回false代表当前是3行
 * \endif
 */
bool SARibbonBar::isTwoRowStyle(RibbonStyles s)
{
    return s.testFlag(SARibbonBar::RibbonStyleTwoRow);
}

/**
 * \if ENGLISH
 * @brief Check if the ribbon style is three-row mode
 * @param s Ribbon style
 * @return true if it's three-row style, false if it's two-row style
 * \endif
 *
 * \if CHINESE
 * @brief 判断样式是否为3行
 * @param s  ribbon样式
 * @return 3行返回true，返回false代表当前是2行
 * \endif
 */
bool SARibbonBar::isThreeRowStyle(RibbonStyles s)
{
    return s.testFlag(SARibbonBar::RibbonStyleThreeRow);
}

/**
 * \if ENGLISH
 * @brief Check if the ribbon style is loose (with title bar)
 * @param s Ribbon style
 * @return true if it's loose style, false if it's compact style
 * \endif
 *
 * \if CHINESE
 * @brief 判断是否是宽松样式
 * @param s  ribbon样式
 * @return 宽松样式（带标题栏）返回true，否则就是紧凑样式
 * \endif
 */
bool SARibbonBar::isLooseStyle(SARibbonBar::RibbonStyles s)
{
    return s.testFlag(SARibbonBar::RibbonStyleLoose);
}

/**
 * \if ENGLISH
 * @brief Check if the ribbon style is compact (without title bar)
 * @param s Ribbon style
 * @return true if it's compact style, false if it's loose style
 * \endif
 *
 * \if CHINESE
 * @brief 判断是否是紧凑样式
 * @param s  ribbon样式
 * @return 紧凑样式（不带标题栏）返回true，否则就是宽松样式
 * \endif
 */
bool SARibbonBar::isCompactStyle(RibbonStyles s)
{
    return s.testFlag(SARibbonBar::RibbonStyleCompact);
}

/**
 * \if ENGLISH
 * @brief Check if the ribbon style is single-row mode
 * @param s Ribbon style
 * @return true if it's single-row style
 * \endif
 *
 * \if CHINESE
 * @brief 判断样式是否为单行模式
 * @param s ribbon样式
 * @return 单行返回true
 * \endif
 */
bool SARibbonBar::isSingleRowStyle(RibbonStyles s)
{
    return s.testFlag(SARibbonBar::RibbonStyleSingleRow);
}

/**
 * \if ENGLISH
 * @brief Get version information
 * @return {SA_RIBBON_BAR_VERSION_MAJ}.{SA_RIBBON_BAR_VERSION_MIN}.{SA_RIBBON_BAR_VERSION_PAT}
 * \endif
 *
 * \if CHINESE
 * @brief 获取版本信息
 * @return {SA_RIBBON_BAR_VERSION_MAJ}.{SA_RIBBON_BAR_VERSION_MIN}.{SA_RIBBON_BAR_VERSION_PAT}
 * \endif
 */
QString SARibbonBar::versionString()
{
    return QString("%1.%2.%3").arg(SA_RIBBON_BAR_VERSION_MAJ).arg(SA_RIBBON_BAR_VERSION_MIN).arg(SA_RIBBON_BAR_VERSION_PAT);
}

/**
 * \if ENGLISH
 * @brief Get default context category color list
 * @return Default context category color list
 * \endif
 *
 * \if CHINESE
 * @brief 获取默认的上下文标签颜色列表
 * @return 默认的上下文标签颜色列表
 * \endif
 */
QList< QColor > SARibbonBar::defaultContextCategoryColorList()
{
    QList< QColor > res;
    res                           //
        << QColor(206, 232, 252)  // 蓝
        << QColor(253, 238, 179)  // 黄
        << QColor(212, 255, 174)  // 绿
        << QColor(255, 196, 214)  // 红
        << QColor(255, 216, 153)  // 橙
        << QColor(255, 224, 243)  // 玫红
        ;
    return res;
}

/**
 * \if ENGLISH
 * @brief Static function to support high DPI
 *
 * @note This function needs to be called in the main function before QApplication is created
 * @code
 * int main(int argc, char* argv[]){
 *    SARibbonBar::initHighDpi();
 *    QApplication a(argc, argv);
 *    ...
 * }
 * @endcode
 * \endif
 *
 * \if CHINESE
 * @brief 提供高分屏的支持静态函数
 *
 * @note 此函数需要在main函数，QApplication生成之前调用
 * @code
 * int main(int argc, char* argv[]){
 *    SARibbonBar::initHighDpi();
 *    QApplication a(argc, argv);
 *    ...
 * }
 * @endcode
 * \endif
 */
void SARibbonBar::initHighDpi()
{
#if (QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)) && (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
#if (QT_VERSION >= QT_VERSION_CHECK(5, 14, 0))
    // 在有些时候，无法显示分割线，是由于PassThrough导致的
    QApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
}

/**
 * \if ENGLISH
 * @brief Get application button
 * @return The application button, or nullptr when the application did not opt in
 * @details No application button is created by default. Applications that want the
 * Office-style "File" entry create a SARibbonApplicationButton (or any QAbstractButton)
 * and install it with setApplicationButton().
 * @sa setApplicationButton, SARibbonApplicationButton
 * \endif
 *
 * \if CHINESE
 * @brief 返回applicationButton
 * @return 应用按钮，若应用没有启用则为nullptr
 * @details 默认不会创建应用按钮。需要Office式“文件”入口的应用自行创建
 * SARibbonApplicationButton（或任意QAbstractButton），并通过 setApplicationButton() 安装。
 * @sa setApplicationButton, SARibbonApplicationButton
 * \endif
 */
QAbstractButton* SARibbonBar::applicationButton()
{
    return (d_ptr->mApplicationButton.data());
}

/**
 * \if ENGLISH
 * @brief Set the application button, pass nullptr to hide it
 *
 * No application button exists by default, so this call is what enables it. Passing
 * nullptr removes the button again.
 *
 * @note The ownership of applicationButton belongs to SARibbonBar, do not delete applicationButton externally
 * @param btn Application button pointer, typically a @ref SARibbonApplicationButton,
 * for which SA has already applied the style
 * \endif
 *
 * \if CHINESE
 * @brief 设置applicationButton，传入nullptr即隐藏
 *
 * 默认没有applicationButton，调用此函数才会启用它；再次传入nullptr可移除。
 *
 * @note applicationButton的所有权归SARibbonBar所有，不要在外部对applicationButton进行delete操作
 * @param btn applicationButton指针，通常传入 @ref SARibbonApplicationButton，
 * SA已经对SARibbonApplicationButton进行了样式设置
 * \endif
 */
void SARibbonBar::setApplicationButton(QAbstractButton* btn)
{
    if (d_ptr->mKeyTipController) {
        d_ptr->mKeyTipController->dismiss();
    }
    d_ptr->setApplicationButton(btn);
    d_ptr->relayout();
}

/**
 * \if ENGLISH
 * @brief Check whether Key Tips are enabled for this bar
 * \endif
 *
 * \if CHINESE
 * @brief 检查此 bar 是否启用 Key Tips
 * \endif
 */
bool SARibbonBar::isKeyTipsEnabled() const
{
    return d_ptr->mKeyTipsEnabled;
}

/**
 * \if ENGLISH
 * @brief Enable or disable Key Tips for this bar
 * @details Disabling cancels any pending or active Key Tip state immediately.
 * With no root candidates the bar never claims Alt even while enabled.
 * \endif
 *
 * \if CHINESE
 * @brief 启用或禁用此 bar 的 Key Tips
 * @details 禁用时立即取消挂起或活动的 Key Tip 状态；启用但根层无候选项时同样不认领 Alt。
 * \endif
 */
void SARibbonBar::setKeyTipsEnabled(bool on)
{
    SA_D(d);
    if (d->mKeyTipsEnabled == on) {
        return;
    }
    d->mKeyTipsEnabled = on;
    if (d->mKeyTipController) {
        d->mKeyTipController->onEnabledChanged();
    }
    Q_EMIT keyTipsEnabledChanged(on);
}

/**
 * \if ENGLISH
 * @brief Check whether Key Tips are currently displayed
 * \endif
 *
 * \if CHINESE
 * @brief 检查当前是否正在显示 Key Tips
 * \endif
 */
bool SARibbonBar::isKeyTipsActive() const
{
    return d_ptr->mKeyTipsActive;
}

/**
 * \if ENGLISH
 * @brief Set the Key Tip label of an action in this bar's own placement table
 * @details The normalized label is stored on the bar, never on the QAction.
 * An empty label clears the mapping; invalid text returns false and leaves
 * the previous mapping intact.
 * \endif
 *
 * \if CHINESE
 * @brief 在此 bar 自己的放置表中设置 action 的 Key Tip 标签
 * @details 规范化后的标签存储在 bar 上，绝不写入 QAction。空串清除映射；
 * 非法文本返回 false 并保留旧映射。
 * \endif
 */
bool SARibbonBar::setActionKeyTip(QAction* action, const QString& keyTip)
{
    if (!action) {
        qWarning() << "SARibbonBar::setActionKeyTip: action is null";
        return false;
    }
    QString normalized;
    if (!SARibbon::Core::SARibbonKeyTip::normalize(keyTip, &normalized)) {
        qWarning().noquote() << "SARibbonBar::setActionKeyTip: invalid Key Tip" << keyTip
                             << "- expected 1-3 ASCII letters or digits";
        return false;
    }
    SA_D(d);
    if (normalized.isEmpty()) {
        d->mActionKeyTips.remove(action);
        return true;
    }
    if (d->mActionKeyTips.value(action) == normalized) {
        return true;
    }
    d->mActionKeyTips.insert(action, normalized);
    if (!d->mKeyTipConnectedActions.contains(action)) {
        d->mKeyTipConnectedActions.insert(action);
        QObject::connect(action, &QObject::destroyed, this, [ d, action ]() {
            d->mActionKeyTips.remove(action);
            d->mKeyTipConnectedActions.remove(action);
        });
    }
    return true;
}

/**
 * \if ENGLISH
 * @brief Set the application button's placement Key Tip
 * @details Empty clears it; invalid text is rejected with a warning and the
 * previous value stays in effect.
 * \endif
 *
 * \if CHINESE
 * @brief 设置应用按钮的放置 Key Tip
 * @details 空串清除；非法文本告警拒绝并保留旧值。
 * \endif
 */
void SARibbonBar::setApplicationButtonKeyTip(const QString& keyTip)
{
    QString normalized;
    if (!SARibbon::Core::SARibbonKeyTip::normalize(keyTip, &normalized)) {
        qWarning().noquote() << "SARibbonBar::setApplicationButtonKeyTip: invalid Key Tip" << keyTip
                             << "- expected 1-3 ASCII letters or digits";
        return;
    }
    d_ptr->mApplicationButtonKeyTip = normalized;
}

/**
 * \if ENGLISH
 * @brief Get the application button's placement Key Tip
 * \endif
 *
 * \if CHINESE
 * @brief 获取应用按钮的放置 Key Tip
 * \endif
 */
QString SARibbonBar::applicationButtonKeyTip() const
{
    return d_ptr->mApplicationButtonKeyTip;
}

QString SARibbonBar::keyTipForAction(QAction* action) const
{
    return d_ptr->mActionKeyTips.value(action);
}

void SARibbonBar::setKeyTipsActiveInternal(bool active)
{
    SA_D(d);
    if (d->mKeyTipsActive == active) {
        return;
    }
    d->mKeyTipsActive = active;
    Q_EMIT keyTipsActiveChanged(active);
}

/**
 * \if ENGLISH
 * @brief Get tab bar
 * @return SARibbonTabBar pointer
 * @sa SARibbonTabBar
 * \endif
 *
 * \if CHINESE
 * @brief 返回tabbar
 * @return SARibbonTabBar指针
 * @sa SARibbonTabBar
 * \endif
 */
SARibbonTabBar* SARibbonBar::ribbonTabBar()
{
    return (d_ptr->mRibbonTabBar);
}

/**
 * \if ENGLISH
 * @brief Add a category page
 * To delete, simply use delete, SARibbonBar will handle it
 * @param title Category name, by default SARibbonCategory's object name is also set to title
 * @return Returns a window container, can add other controls in Category
 * @sa SARibbonCategory
 * \endif
 *
 * \if CHINESE
 * @brief 添加一个标签
 * 如果需要删除，直接delete即可，SARibbonBar会对其进行处理
 * @param title 标签名字，默认情况下SARibbonCategory的object name也被设置为title
 * @return 返回一个窗口容器，在Category里可以添加其他控件
 * @sa SARibbonCategory
 * \endif
 */
SARibbonCategory* SARibbonBar::addCategoryPage(const QString& title)
{
    SARibbonCategory* category = RibbonSubElementFactory->createRibbonCategory(this);

    category->setObjectName(title);
    category->setCategoryName(title);

    addCategoryPage(category);
    return (category);
}

/**
 * \if ENGLISH
 * @brief Add a category page
 * @param category SARibbonCategory pointer
 * \endif
 *
 * \if CHINESE
 * @brief 添加一个标签
 * @param category SARibbonCategory指针
 * \endif
 */
void SARibbonBar::addCategoryPage(SARibbonCategory* category)
{
    if (nullptr == category) {
        return;
    }
    int index = d_ptr->mRibbonTabBar->count();
    insertCategoryPage(category, index);
}

/**
 * \if ENGLISH
 * @brief For Qt Designer use
 * @param category Widget pointer
 * \endif
 *
 * \if CHINESE
 * @brief qtdesigner专用
 * @param category 窗口指针
 * \endif
 */
void SARibbonBar::addCategoryPage(QWidget* category)
{
    SARibbonCategory* c = qobject_cast< SARibbonCategory* >(category);

    if (c) {
        addCategoryPage(c);
    }
}

/**
 * \if ENGLISH
 * @brief Add a category at specified index, if current category count is less than index, it will be inserted at the end
 * @param title Category title
 * @param index Category position
 * @return SARibbonCategory pointer
 * \endif
 *
 * \if CHINESE
 * @brief 添加一个category，category的位置在index，如果当前category数量少于index，将插入到最后
 * @param title category的标题
 * @param index category的位置
 * @return SARibbonCategory指针
 * \endif
 */
SARibbonCategory* SARibbonBar::insertCategoryPage(const QString& title, int index)
{
    SARibbonCategory* category = RibbonSubElementFactory->createRibbonCategory(this);

    category->setObjectName(title);
    category->setCategoryName(title);
    insertCategoryPage(category, index);
    return (category);
}

/**
 * \if ENGLISH
 * @brief Push the current ribbon style state to one category
 * @details The setters used to be inlined in insertCategoryPage(), but a category can also arrive through a
 *          context category (a plugin adds its context tab after the ribbon style was already applied).
 *          Keeping the state push in one place makes sure every category, regular or context, honours the
 *          current style.
 * @param category Category to update, ignored when null
 * \endif
 *
 * \if CHINESE
 * @brief 把当前丝带样式状态下发给一个 category
 * @details 以前这些 setter 内联在 insertCategoryPage() 里；但 category 也可能通过上下文标签进来
 *          （插件在丝带样式设置之后才加自己的上下文标签）。集中成一处，保证普通标签与上下文标签
 *          都遵守当前样式。
 * @param category 要更新的 category，空指针时忽略
 * \endif
 */
void SARibbonBar::applyRibbonStyleToCategory(SARibbonCategory* category)
{
    if (nullptr == category) {
        return;
    }
    category->setPanelLayoutMode(panelLayoutMode());
    category->setPanelSpacing(panelSpacing());
    category->setPanelCompressionEnabled(isPanelCompressionEnabled());
    category->setPanelLargeIconSize(panelLargeIconSize());
    category->setPanelSmallIconSize(panelSmallIconSize());
    category->setEnableWordWrap(isEnableWordWrap());
    category->setEnableShowPanelTitle(isEnableShowPanelTitle());
    category->setEnableIconRightText(isEnableIconRightText());
    category->setButtonMaximumAspectRatio(buttonMaximumAspectRatio());
    category->setLargeButtonMinimumWidthRatio(largeButtonMinimumWidthRatio());
    category->setPanelTitleHeight(panelTitleHeight());
}

/**
 * \if ENGLISH
 * @brief Insert a category
 * @param category SARibbonCategory pointer
 * @param index Insert position, if out of range, will be inserted at the end
 * \endif
 *
 * \if CHINESE
 * @brief 插入一个category
 * @param category SARibbonCategory指针
 * @param index 插入的位置，如果超出范围，将默认插入到最后
 * \endif
 */
void SARibbonBar::insertCategoryPage(SARibbonCategory* category, int index)
{
    if (nullptr == category) {
        return;
    }
    applyRibbonStyleToCategory(category);

    int i = d_ptr->mRibbonTabBar->insertTab(index, category->categoryName());

    d_ptr->setCategoryToTab(i, category);
    d_ptr->mStackedContainerWidget->insertWidget(index, category);
    // tabbar为空时insertTab会同步发出currentChanged，此时tabData还未写入，页面需要在此补同步
    d_ptr->syncCurrentCategory();
    // 更新上下文标签的索引信息
    d_ptr->updateTabData();
    connect(category, &QWidget::windowTitleChanged, this, &SARibbonBar::onCategoryWindowTitleChanged);
    connect(category, &SARibbonCategory::actionTriggered, this, &SARibbonBar::actionTriggered);
    d_ptr->relayout();
}

/**
 * \if ENGLISH
 * @brief Find category by name
 * @param title Category name, the title of the tab
 * @return Returns nullptr if not found, returns the first found name if there are duplicates, so try to avoid duplicate labels
 * @note Due to translation and other reasons, title may change, so if you want to find category by fixed content, you should use @ref categoryByObjectName
 * @see categoryByObjectName
 * \endif
 *
 * \if CHINESE
 * @brief 通过名字查找Category
 * @param title Category的名字，既标签的标题
 * @return 如果没有找到，将返回nullptr，如果有重名，将返回第一个查询到的名字，因此，尽量避免重名标签
 * @note 由于翻译等原因，可能title会变化，因此如果想通过固定内容查找category，应该使用 @ref categoryByObjectName
 * @see categoryByObjectName
 * \endif
 */
SARibbonCategory* SARibbonBar::categoryByName(const QString& title) const
{
    int c = d_ptr->mStackedContainerWidget->count();

    for (int i = 0; i < c; ++i) {
        SARibbonCategory* w = qobject_cast< SARibbonCategory* >(d_ptr->mStackedContainerWidget->widget(i));
        if (w) {
            if (w->categoryName() == title) {
                return (w);
            }
        }
    }
    return (nullptr);
}

/**
 * \if ENGLISH
 * @brief Find category by object name
 * @param objname Object name
 * @return Returns nullptr if not found, returns the first found name if there are same object names, so try to avoid duplicate object names
 * @see categoryByName
 * \endif
 *
 * \if CHINESE
 * @brief 通过ObjectName查找Category
 * @param objname 对象名
 * @return 如果没有找到，将返回nullptr，如果有同样的ObjectName，将返回第一个查询到的名字，因此，尽量避免ObjectName重名
 * @see categoryByName
 * \endif
 */
SARibbonCategory* SARibbonBar::categoryByObjectName(const QString& objname) const
{
    int c = d_ptr->mStackedContainerWidget->count();

    for (int i = 0; i < c; ++i) {
        SARibbonCategory* w = qobject_cast< SARibbonCategory* >(d_ptr->mStackedContainerWidget->widget(i));
        if (w) {
            if (w->objectName() == objname) {
                return (w);
            }
        }
    }
    return (nullptr);
}

/**
 * \if ENGLISH
 * @brief Find category by index, returns nullptr if out of index range
 * @param index Index
 * @return Returns nullptr if out of index range
 * @note If there are context categories at this time, context labels will also be returned
 * @note The category found by index must be a visible category, hidden labels via @ref hideCategory cannot be found by index
 * @note You can find all added labels via @ref categoryByObjectName,
 * if you want to get all labels managed by ribbonbar, you can get them through function @ref categoryPages
 * @see categoryIndex categoryByObjectName categoryByName
 * \endif
 *
 * \if CHINESE
 * @brief 通过索引找到category，如果超过索引范围，会返回nullptr
 * @param index 索引
 * @return 如果超过索引范围，会返回nullptr
 * @note 如果此时有上下文标签，上下文的标签也会返回
 * @note 通过索引查找的category必须是visible状态的category，如果通过@ref hideCategory 隐藏的标签，通过索引是找不到的
 * @note 通过@ref categoryByObjectName 可以找到所有加入过的标签，
 * 如果想得到ribbonbar管理的所有标签，可以通过函数@ref categoryPages 得到
 * @see categoryIndex categoryByObjectName categoryByName
 * \endif
 */
SARibbonCategory* SARibbonBar::categoryByIndex(int index) const
{
    return d_ptr->categoryFromTab(index);
}

/**
 * \if ENGLISH
 * @brief Hide category, not delete or remove, just hide
 * @param category SARibbonCategory pointer
 * \endif
 *
 * \if CHINESE
 * @brief 隐藏category,并不会删除或者取走，只是隐藏
 * @param category SARibbonCategory指针
 * \endif
 */
void SARibbonBar::hideCategory(SARibbonCategory* category)
{
    int tabIndex = d_ptr->tabIndexForCategory(category);
    if (tabIndex >= 0) {
        _SARibbonHiddenCategoryData hiddenData;
        hiddenData.category      = category;
        hiddenData.originalIndex = tabIndex;
        d_ptr->mHidedCategory.append(hiddenData);
        d_ptr->mRibbonTabBar->removeTab(tabIndex);
        // 注意Category隐藏后，context的位置就会发生变化，需要更新
        d_ptr->updateTabData();
        /**
         * \if ENGLISH
         * @brief Fix issue #147: Force layout refresh and repaint after hiding category to avoid display anomalies when batch hiding/showing categories
         * \endif
         *
         * \if CHINESE
         * @brief 修复 #147 问题：隐藏category后强制刷新布局并重绘，避免批量隐藏/显示category后出现显示异常
         * \endif
         */
        d_ptr->relayout();
        update();
    }
}

/**
 * \if ENGLISH
 * @brief Show hidden category
 * @param category SARibbonCategory pointer
 * \endif
 *
 * \if CHINESE
 * @brief 显示被隐藏的category
 * @param category SARibbonCategory指针
 * \endif
 */
void SARibbonBar::showCategory(SARibbonCategory* category)
{
    for (auto i = d_ptr->mHidedCategory.begin(); i != d_ptr->mHidedCategory.end(); ++i) {
        if (i->category == category) {
            // 根据stacked widget的逻辑顺序计算正确的插入位置
            int insertPos = d_ptr->calcCategoryInsertTabIndex(i->category);
            int index     = d_ptr->mRibbonTabBar->insertTab(insertPos, i->category->categoryName());
            d_ptr->setCategoryToTab(index, i->category);
            d_ptr->mHidedCategory.erase(i);  // 移除
            // 更新上下文标签的索引信息
            d_ptr->updateTabData();
            /**
             * \if ENGLISH
             * @brief Fix issue #147: Force layout refresh and repaint before raising category to avoid display anomalies when batch hiding/showing categories
             * \endif
             *
             * \if CHINESE
             * @brief 修复 #147 问题：显示category前强制刷新布局并重绘，避免批量隐藏/显示category后出现显示异常
             * \endif
             */
            d_ptr->relayout();
            update();
            raiseCategory(category);
            return;
        }
    }
    raiseCategory(category);
}

/**
 * \if ENGLISH
 * @brief Batch set multiple categories visible or hidden, only triggers one relayout at the end for better performance
 * @param[in] categories List of SARibbonCategory pointers to operate on
 * @param[in] visible True to show categories, false to hide them
 * @details This function is optimized for batch operations, avoiding multiple relayout calls that would occur when
 *          calling hideCategory/showCategory repeatedly for multiple categories. It performs all tab operations first,
 *          then calls updateTabData, relayout and update only once at the end.
 * \endif
 * 
 * \if CHINESE
 * @brief 批量设置多个分类的显示或隐藏状态，仅在最后触发一次布局刷新以提升性能
 * @param[in] categories 要操作的SARibbonCategory指针列表
 * @param[in] visible 为true时显示分类，为false时隐藏分类
 * @details 此函数针对批量操作进行了优化，避免了对多个分类重复调用hideCategory/showCategory时会出现的多次布局刷新。
 *          它首先执行所有标签操作，然后在最后仅调用一次updateTabData、relayout和update。
 * \endif
 */
void SARibbonBar::setCategoriesVisible(const QList<SARibbonCategory*>& categories, bool visible)
{
    if (visible) {
        // Show all categories in batch
        for (auto* category : categories) {
            // Find in mHidedCategory list
            for (auto i = d_ptr->mHidedCategory.begin(); i != d_ptr->mHidedCategory.end(); ++i) {
                if (i->category == category) {
                    int insertPos = d_ptr->calcCategoryInsertTabIndex(i->category);
                    int index = d_ptr->mRibbonTabBar->insertTab(insertPos, i->category->categoryName());
                    d_ptr->setCategoryToTab(index, i->category);
                    d_ptr->mHidedCategory.erase(i);
                    break;
                }
            }
        }
    } else {
        // Hide all categories in batch
        for (auto* category : categories) {
            int tabIndex = d_ptr->tabIndexForCategory(category);
            if (tabIndex >= 0) {
                _SARibbonHiddenCategoryData hiddenData;
                hiddenData.category = category;
                hiddenData.originalIndex = tabIndex;
                d_ptr->mHidedCategory.append(hiddenData);
                d_ptr->mRibbonTabBar->removeTab(tabIndex);
            }
        }
    }
    // Only update tab data and relayout ONCE at the end
    d_ptr->updateTabData();
    // tabbar为空时第一个tab的currentChanged先于setCategoryToTab发出，页面需要补同步
    d_ptr->syncCurrentCategory();
    d_ptr->relayout();
    update();
}

/**
 * \if ENGLISH
 * @brief Check if this category is visible, i.e., the tabbar has this category
 * @param c SARibbonCategory pointer
 * @return True if category is visible
 * \endif
 *
 * \if CHINESE
 * @brief 判断这个category是否在显示状态，也就是tabbar有这个category
 * @param c SARibbonCategory指针
 * @return 如果category可见返回true
 * \endif
 */
bool SARibbonBar::isCategoryVisible(const SARibbonCategory* c) const
{
    int tabindex = categoryIndex(c);

    return (tabindex >= 0);
}

/**
 * \if ENGLISH
 * @brief Get category index
 * @param c SARibbonCategory pointer
 * @return Returns -1 if not found
 * \endif
 *
 * \if CHINESE
 * @brief 获取category的索引
 * @param c SARibbonCategory指针
 * @return 如果找不到，返回-1
 * \endif
 */
int SARibbonBar::categoryIndex(const SARibbonCategory* c) const
{
    return d_ptr->tabIndexForCategory(c);
}

/**
 * \if ENGLISH
 * @brief Move a category from from index to to index
 * @param from Source index
 * @param to Target index
 * \endif
 *
 * \if CHINESE
 * @brief 移动一个Category从from index到to index
 * @param from 源索引
 * @param to 目标索引
 * \endif
 */
void SARibbonBar::moveCategory(int from, int to)
{
    d_ptr->mRibbonTabBar->moveTab(from, to);
    // 这时要刷新所有tabdata的index信息
    d_ptr->updateTabData();
    // 这里会触发tabMoved信号，在tabMoved信号中调整stacked里窗口的位置
}

/**
 * \if ENGLISH
 * @brief Get all currently displayed SARibbonCategory, including SARibbonCategory of hidden SARibbonContextCategory
 *
 * @param getAll Whether to include all categories including context categories
 * @return List of SARibbonCategory pointers
 * \endif
 *
 * \if CHINESE
 * @brief 获取当前显示的所有的SARibbonCategory，包含未显示的SARibbonContextCategory的SARibbonCategory也一并返回
 *
 * @param getAll 是否包含所有类别，包括上下文类别
 * @return SARibbonCategory指针列表
 * \endif
 */
QList< SARibbonCategory* > SARibbonBar::categoryPages(bool getAll) const
{
    int c = d_ptr->mStackedContainerWidget->count();
    QList< SARibbonCategory* > res;

    for (int i = 0; i < c; ++i) {
        SARibbonCategory* w = qobject_cast< SARibbonCategory* >(d_ptr->mStackedContainerWidget->widget(i));
        if (w) {
            if (!getAll && w->isContextCategory()) {
                // 不是getall且是上下文时跳过
                continue;
            }
            res.append(w);
        }
    }
    return (res);
}

/**
 * \if ENGLISH
 * @brief Remove SARibbonCategory
 *
 * SARibbonBar will not delete SARibbonCategory*, but this SARibbonCategory will be detached from SARibbonBar's management
 * It表现为tabbar will be removed, panel will be removed, after using this function, you can delete SARibbonCategory
 * @param category SARibbonCategory pointer
 * \endif
 *
 * \if CHINESE
 * @brief 移除SARibbonCategory
 *
 * SARibbonBar不会delete SARibbonCategory*，但这个SARibbonCategory会脱离SARibbonBar的管理
 * 表现在tabbar会移除，面板会移除，使用此函数后可以对SARibbonCategory进行delete
 * @param category SARibbonCategory指针
 * \endif
 */
void SARibbonBar::removeCategory(SARibbonCategory* category)
{
    int index     = tabIndex(category);
    bool isupdate = false;
    if (index >= 0) {
        d_ptr->mRibbonTabBar->removeTab(index);
        isupdate = true;
    }
    d_ptr->mStackedContainerWidget->removeWidget(category);
    // 同时验证这个category是否是contexcategory里的

    for (SARibbonContextCategory* c : sa_as_const(d_ptr->mContextCategoryList)) {
        c->takeCategory(category);
    }
    // 从隐藏列表中移除，避免悬空指针
    d_ptr->mHidedCategory.erase(
        std::remove_if(d_ptr->mHidedCategory.begin(),
                       d_ptr->mHidedCategory.end(),
                       [ category ](const _SARibbonHiddenCategoryData& item) { return item.category == category; }),
        d_ptr->mHidedCategory.end());
    // 这时要刷新所有tabdata的index信息
    if (isupdate) {
        d_ptr->updateTabData();
    }
    // 移除完后需要重新布局
    layout()->activate();
}

/**
 * \if ENGLISH
 * @brief Add context category
 *
 * Context category is a tag triggered in special cases, needs to be triggered manually by the user
 *
 * Call @ref SARibbonContextCategory::addCategoryPage to add SARibbonCategory in context category,
 * SARibbonCategory added in context category will only be displayed when context category is displayed
 * @param title Context category title, will be displayed in Office mode, not displayed in WPS mode. By default, SARibbonContextCategory's object name is also set to title
 * @param color Context category color, if set to empty QColor(), will use SARibbonBar's default color system
 * @param id Context category id for searching
 * @return Returns context category pointer
 * @note SARibbonBar has the management right of SARibbonContextCategory, users avoid directly delete externally, if you want to delete, call @ref destroyContextCategory function
 * \endif
 *
 * \if CHINESE
 * @brief 添加上下文标签
 *
 * 上下文标签是特殊时候触发的标签，需要用户手动触发
 *
 * 调用@ref SARibbonContextCategory::addCategoryPage 可在上下文标签中添加SARibbonCategory，
 * 在上下文标签添加的SARibbonCategory，只有在上下文标签显示的时候才会显示
 * @param title 上下文标签的标题，在Office模式下会显示，在wps模式下不显示。默认情况下SARibbonContextCategory的object name也被设置为title
 * @param color 上下文标签的颜色，如果指定为空QColor(),将会使用SARibbonBar的默认色系
 * @param id 上下文标签的id，以便进行查找
 * @return 返回上下文标签指针
 * @note SARibbonBar拥有SARibbonContextCategory的管理权，用户避免在外部直接delete,如果要删除，调用@ref destroyContextCategory 函数
 * \endif
 */
SARibbonContextCategory* SARibbonBar::addContextCategory(const QString& title, const QColor& color, const QVariant& id)
{
    SARibbonContextCategory* context = RibbonSubElementFactory->createRibbonContextCategory(this);

    context->setObjectName(title);
    context->setContextTitle(title);
    context->setId(id);
    context->setContextColor(color.isValid() ? color : d_ptr->getContextCategoryColor());
    addContextCategory(context);
    return (context);
}

/**
 * \if ENGLISH
 * @brief Add context category
 * @param context SARibbonContextCategory pointer
 * \endif
 *
 * \if CHINESE
 * @brief 添加上下文标签
 * @param context SARibbonContextCategory指针
 * \endif
 */
void SARibbonBar::addContextCategory(SARibbonContextCategory* context)
{
    if (nullptr == context) {
        return;
    }
    connect(context, &SARibbonContextCategory::categoryPageAdded, this, &SARibbonBar::onContextsCategoryPageAdded);
    connect(context, &SARibbonContextCategory::categoryTitleChanged, this, &SARibbonBar::onContextsCategoryCategoryNameChanged);
    // remove并没有绑定，主要是remove后在stacked里也不会显示，remove且delete的话，stacked里也会删除
    // 如果当前SARibbonContextCategory有category，先插入stackwidget中
    for (int i = 0; i < context->categoryCount(); ++i) {
        if (SARibbonCategory* category = context->categoryPage(i)) {
            d_ptr->mStackedContainerWidget->addWidget(category);
        }
    }
    d_ptr->mContextCategoryList.append(context);
}

/**
 * \if ENGLISH
 * @brief Show context category
 * @param context Context category pointer
 * \endif
 *
 * \if CHINESE
 * @brief 显示上下文标签
 * @param context 上下文标签指针
 * \endif
 */
void SARibbonBar::showContextCategory(SARibbonContextCategory* context)
{
    if (isContextCategoryVisible(context)) {
        return;
    }
    _SAContextCategoryManagerData contextCategoryData;

    contextCategoryData.contextCategory = context;
    for (int i = 0; i < context->categoryCount(); ++i) {
        SARibbonCategory* category = context->categoryPage(i);
        // 显示上下文标签前再下发一次完整样式（行模式/换行/面板标题/图标右文字），重复设置不会有多余操作
        applyRibbonStyleToCategory(category);
        category->updateItemGeometry();
        // 切换模式后会改变高度，上下文标签显示时要保证显示出来
        int index = d_ptr->mRibbonTabBar->addTab(category->categoryName());
        contextCategoryData.tabPageIndex.append(index);
        d_ptr->setCategoryToTab(index, category);
    }
    d_ptr->mCurrentShowingContextCategory.append(contextCategoryData);
    // 由于上下文都是在最后追加，不需要调用updateTabData();
    // tabbar为空时第一个tab的currentChanged先于setCategoryToTab发出，页面需要补同步
    d_ptr->syncCurrentCategory();

    d_ptr->relayout();

    // 重新布局完后需要重绘,因为上下文标签涉及窗口的绘制
    update();
}

/**
 * \if ENGLISH
 * @brief Hide context category
 * @param context Context category pointer
 * \endif
 *
 * \if CHINESE
 * @brief 隐藏上下文标签
 * @param context 上下文标签指针
 * \endif
 */
void SARibbonBar::hideContextCategory(SARibbonContextCategory* context)
{
    bool needResize = false;

    for (int i = 0; i < d_ptr->mCurrentShowingContextCategory.size(); ++i) {
        if (d_ptr->mCurrentShowingContextCategory[ i ].contextCategory == context) {
            const QList< int >& indexs = d_ptr->mCurrentShowingContextCategory[ i ].tabPageIndex;
            for (int j = indexs.size() - 1; j >= 0; --j) {
                d_ptr->mRibbonTabBar->removeTab(indexs[ j ]);
            }
            // 注意，再删除ContextCategory后，tab的序号就会改变，这时，这个tab后面的都要调整它的序号
            needResize = true;
            d_ptr->mCurrentShowingContextCategory.removeAt(i);
            break;
        }
    }
    if (needResize) {
        d_ptr->updateTabData();
        d_ptr->relayout();
        // 重新布局完后需要重绘
        update();
    }
}

/**
 * \if ENGLISH
 * @brief Check if context category is in display state
 * @param context Context category pointer
 * @return Returns true if in display state
 * @sa setContextCategoryVisible
 * \endif
 *
 * \if CHINESE
 * @brief 判断上下文是否在显示状态
 * @param context 上下文标签指针
 * @return 在显示状态返回true
 * @sa setContextCategoryVisible
 * \endif
 */
bool SARibbonBar::isContextCategoryVisible(SARibbonContextCategory* context)
{
    return (d_ptr->isContainContextCategoryInList(context));
}

/**
 * \if ENGLISH
 * @brief Set context category display state
 *
 * The current display state of context category can be judged by @ref isContextCategoryVisible
 * @param context Context category
 * @param visible Display state, true for display
 * \endif
 *
 * \if CHINESE
 * @brief 设置上下文标签的显示状态
 *
 * 上下文标签的当前显示状态可通过 @ref isContextCategoryVisible 进行判断
 * @param context 上下文标签
 * @param visible 显示状态，true为显示
 * \endif
 */
void SARibbonBar::setContextCategoryVisible(SARibbonContextCategory* context, bool visible)
{
    if (nullptr == context) {
        return;
    }
    if (visible) {
        showContextCategory(context);
    } else {
        hideContextCategory(context);
    }
}

/**
 * \if ENGLISH
 * @brief Get all context categories
 * @return Returns context category list
 * \endif
 *
 * \if CHINESE
 * @brief 获取所有的上下文标签
 * @return 返回上下文标签列表
 * \endif
 */
QList< SARibbonContextCategory* > SARibbonBar::contextCategoryList() const
{
    return (d_ptr->mContextCategoryList);
}

/**
 * \if ENGLISH
 * @brief Destroy context category, SARibbonCategory of context category will also be destroyed
 * @param context Context category pointer to be destroyed
 * \endif
 *
 * \if CHINESE
 * @brief 销毁上下文标签，上下文标签的SARibbonCategory也会随之销毁
 * @param context 需要销毁的上下文标签指针
 * \endif
 */
void SARibbonBar::destroyContextCategory(SARibbonContextCategory* context)
{
    if (nullptr == context) {
        return;
    }
    //! 1、如果上下文标签显示中，先隐藏
    if (isContextCategoryVisible(context)) {
        hideContextCategory(context);
    }
    //! 2、删除上下文标签的相关内容
    d_ptr->mContextCategoryList.removeAll(context);
    //!
    QList< SARibbonCategory* > res = context->categoryList();

    for (SARibbonCategory* c : sa_as_const(res)) {
        c->hide();
        c->deleteLater();
    }
    context->deleteLater();
    d_ptr->relayout();
}

/**
 * \if ENGLISH
 * @brief Get current visible context category tab indexes
 * @return The returned indexes are sorted and deduplicated
 * \endif
 *
 * \if CHINESE
 * @brief 获取当前可见的上下文标签的tab索引
 * @return 返回的索引是经过排序且去重的
 * \endif
 */
QList< int > SARibbonBar::currentVisibleContextCategoryTabIndexs() const
{
    QList< int > res;
    for (const _SAContextCategoryManagerData& data : sa_as_const(d_ptr->mCurrentShowingContextCategory)) {
        res += data.tabPageIndex;
    }
    if (res.size() > 1) {
        // 1. 排序
        std::sort(res.begin(), res.end());
        // 2. 去重
        auto last = std::unique(res.begin(), res.end());
        res.erase(last, res.end());
    }
    return res;
}

/**
 * \if ENGLISH
 * @brief Set to minimum/normal mode
 *
 * In hidden mode, only tabbar is displayed, content is not displayed, default state is display mode
 *
 * By default, double-clicking tabbar will switch between hidden and display mode, if you want to disable this function,
 * you can override @ref onCurrentRibbonTabDoubleClicked function, do not do any processing for the function
 *
 * @param isMinimum When parameter is true, switch to Minimum mode
 * @see This function will change @ref RibbonState state, you can check the current state through @ref
 * currentRibbonState function
 * \endif
 *
 * \if CHINESE
 * @brief 设置为最小/正常模式
 *
 * 隐藏模式下，只会显示tabbar，不会显示内容，默认状态是显示模式
 *
 * 默认下双击tabbar会切换隐藏显示模式，如果想禁用此功能，可以重载 @ref onCurrentRibbonTabDoubleClicked
 * 函数，不对函数进行任何处理即可
 *
 * @param isMinimum 参数为true时，切换为Minimum模式
 * @see 此函数会改变@ref RibbonState 状态，通过@ref currentRibbonState 函数可以查看当前状态
 * \endif
 */
void SARibbonBar::setMinimumMode(bool isMinimum)
{
#if SARIBBONBAR_DEBUG_PRINT
    qDebug() << "SARibbonBar::setHideMode " << isMinimum;
#endif
    // Key Tips own a popup preview in minimum mode; let the controller collapse it
    // before the stacked widget changes window flags/focus. Entering minimum mode
    // keeps cancelling any active Key Tips, as before.
    if (d_ptr->mKeyTipController) {
        d_ptr->mKeyTipController->onRibbonModeChanged(isMinimum);
    }
    if (isMinimum) {
        d_ptr->setMinimumMode();
    } else {
        d_ptr->setNormalMode();
    }
    // 任何途径（按钮、双击tab、代码调用）切换模式都更新按钮图标
    d_ptr->updateMinimumModeButtonIcon();
    // 发射信号
    Q_EMIT ribbonModeChanged(isMinimum ? MinimumRibbonMode : NormalRibbonMode);
}

/**
 * \if ENGLISH
 * @brief Check if current ribbon is in hidden mode
 * @return True if in minimum mode
 * \endif
 *
 * \if CHINESE
 * @brief 当前ribbon是否是隐藏模式
 * @return 如果是最小模式返回true
 * \endif
 */
bool SARibbonBar::isMinimumMode() const
{
    return (d_ptr->mStackedContainerWidget->isPopupMode());
}

/**
 * \if ENGLISH
 * @brief Show hide ribbon button
 * @param isShow Whether to show the button
 * \endif
 *
 * \if CHINESE
 * @brief 显示隐藏ribbon的按钮
 * @param isShow 是否显示按钮
 * \endif
 */
void SARibbonBar::showMinimumModeButton(bool isShow)
{
    SA_D(d);
    if (isShow && !(d->mMinimumCategoryButtonAction)) {
        accessoryBar();

        d->mMinimumCategoryButtonAction = new QAction(this);
        d->updateMinimumModeButtonIcon();
        // setMinimumMode updates the icon
        connect(d->mMinimumCategoryButtonAction, &QAction::triggered, this, [ this ]() {
            this->setMinimumMode(!isMinimumMode());
        });
        if (d->mAccessoryBar) {
            d->mAccessoryBar->addAction(d->mMinimumCategoryButtonAction);
        }
    }

    if (d->mMinimumCategoryButtonAction) {
        d->mMinimumCategoryButtonAction->setVisible(isShow);
    }
}

/**
 * \if ENGLISH
 * @brief Check if hide ribbon button is shown
 * @return True if the button is shown
 * \endif
 *
 * \if CHINESE
 * @brief 是否显示隐藏ribbon按钮
 * @return 如果按钮显示返回true
 * \endif
 */
bool SARibbonBar::isMinimumModeButtonVisible() const
{
    return (d_ptr->mMinimumCategoryButtonAction && d_ptr->mMinimumCategoryButtonAction->isVisible());
}

/**
 * \if ENGLISH
 * @brief Get hide ribbon corresponding action
 * @return QAction pointer for minimum mode
 * \endif
 *
 * \if CHINESE
 * @brief 隐藏ribbon对应的action
 * @return 最小模式对应的QAction指针
 * \endif
 */
QAction* SARibbonBar::minimumModeAction() const
{
    return d_ptr->mMinimumCategoryButtonAction;
}

/**
 * \if ENGLISH
 * @brief Set the icons of the minimum mode button
 *
 * The button shows @a normalModeIcon while the ribbon is expanded (a click collapses it) and
 * @a minimumModeIcon while it is collapsed (a click expands it).  The icon follows every mode
 * change, including a double click on a tab.  A null icon keeps the style's standard icon.
 * @param normalModeIcon Icon shown in normal mode
 * @param minimumModeIcon Icon shown in minimum mode
 * \endif
 *
 * \if CHINESE
 * @brief 设置隐藏面板按钮的图标
 *
 * 正常模式下显示@a normalModeIcon（点击后隐藏面板），最小模式下显示@a minimumModeIcon（点击后显示面板）。
 * 任何模式切换（包括双击tab）都会更新图标。图标为空时使用style的标准图标
 * @param normalModeIcon 正常模式下的图标
 * @param minimumModeIcon 最小模式下的图标
 * \endif
 */
void SARibbonBar::setMinimumModeButtonIcon(const QIcon& normalModeIcon, const QIcon& minimumModeIcon)
{
    d_ptr->mMinimumModeButtonNormalIcon  = normalModeIcon;
    d_ptr->mMinimumModeButtonMinimumIcon = minimumModeIcon;
    d_ptr->updateMinimumModeButtonIcon();
}

/**
 * \if ENGLISH
 * @brief Check if tab double click is allowed to enter ribbon minimum mode
 * @return True if enabled
 * \endif
 *
 * \if CHINESE
 * @brief 是否允许tab双击后进入ribbon的最小模式
 * @return 如果允许返回true
 * \endif
 */
bool SARibbonBar::isEnableTabDoubleClickToMinimumMode() const
{
    return d_ptr->mEnableTabDoubleClickToMinimumMode;
}

/**
 * \if ENGLISH
 * @brief Set whether to allow tab double click to enter ribbon minimum mode, this property is enabled by default
 * @param on Whether to enable
 * \endif
 *
 * \if CHINESE
 * @brief 设置是否允许tab双击后，ribbon进入最小化模式，此属性默认开启
 * @param on 是否开启
 * \endif
 */
void SARibbonBar::setTabDoubleClickToMinimumMode(bool on)
{
    d_ptr->mEnableTabDoubleClickToMinimumMode = on;
}

/**
 * \if ENGLISH
 * @brief Current ribbon state (normal|minimized)
 * @return Current ribbon mode
 * \endif
 *
 * \if CHINESE
 * @brief 当前ribbon的状态（正常|最小化）
 * @return 当前ribbon模式
 * \endif
 */
SARibbonBar::RibbonMode SARibbonBar::currentRibbonState() const
{
    return (d_ptr->mCurrentRibbonMode);
}

/**
 * \if ENGLISH
 * @brief tabBar height
 * @return tabBar height
 * \endif
 *
 * \if CHINESE
 * @brief tabBar的高度
 * @return tabBar高度
 * \endif
 */
int SARibbonBar::tabBarHeight() const
{
    return d_ptr->tabBarHeight();
}

/**
 * \if ENGLISH
 * @brief Set tabbar height
 *
 * After user calls setTabBarHeight, the user-set height will be used instead of the automatically calculated height, and
 * the tabbar height will not be recalculated according to font and other information
 *
 * @note Note that in RibbonStyleCompact** mode, the tabbar height must be less than or equal to the titlebar height, otherwise it will display abnormally
 * @note This function will not automatically refresh, if you need to refresh, you need to call @ref updateRibbonGeometry after calling this function
 * @param h Tabbar height
 * @param resizeByNow Whether to resize immediately
 * \endif
 *
 * \if CHINESE
 * @brief 设置tabbar的高度
 *
 * 用户调用setTabBarHeight后，将使用用户设定的高度，而不使用自动计算的高度，这时tabbar高度不会跟随字体等信息重新计算
 *
 * @note 注意，在RibbonStyleCompact**模式下，tabbar高度要保证小于等于titlebar高度，否则会显示异常
 * @note 此函数不会自动刷新，如果需要刷新调用此函数后需要调用@ref updateRibbonGeometry
 * @param h tabbar高度
 * @param resizeByNow 是否立即调整大小
 * \endif
 */
void SARibbonBar::setTabBarHeight(int h, bool resizeByNow)
{
    SA_D(d);
    const int oldHeight = d->tabBarHeight();
    if (oldHeight == h) {
        return;
    }
    d->metrics.setTabBarHeight(h);
    if (resizeByNow) {
        d->resetSize();
    }
}

/**
 * \if ENGLISH
 * @brief Get title bar height
 * @sa setTitleBarHeight
 * @return Title bar height
 * \endif
 *
 * \if CHINESE
 * @brief 返回标题栏高度
 * @sa setTitleBarHeight
 * @return 标题栏高度
 * \endif
 */
int SARibbonBar::titleBarHeight() const
{
    return d_ptr->titleBarHeight();
}

/**
 * \if ENGLISH
 * @brief Set title bar height
 * @sa titleBarHeight
 * @note This operation will emit @ref titleBarHeightChanged signal
 * @param h Title bar height
 * @param resizeByNow Whether to resize immediately
 * \endif
 *
 * \if CHINESE
 * @brief 设置标题栏的高度
 * @sa titleBarHeight
 * @note 此操作会发射@ref titleBarHeightChanged 信号
 * @param h 标题栏高度
 * @param resizeByNow 是否立即调整大小
 * \endif
 */
void SARibbonBar::setTitleBarHeight(int h, bool resizeByNow)
{
    SA_D(d);
    const int oldHeight = d->titleBarHeight();
    if (oldHeight == h) {
        return;
    }
    d->metrics.setTitleBarHeight(h);
    if (d->mTitleIconWidget) {
        const int iconSide = qBound(16, d->metrics.getActualTitleBarHeight() - 10, 20);
        d->mTitleIconWidget->setIconSize(QSize(iconSide, iconSide));
    }
    if (resizeByNow) {
        d->resetSize();
        d->doBarLayout();
    }
    Q_EMIT titleBarHeightChanged(oldHeight, h);
}

/**
 * \if ENGLISH
 * @brief category height
 * @return category height
 * \endif
 *
 * \if CHINESE
 * @brief category的高度
 * @return category高度
 * \endif
 */
int SARibbonBar::categoryHeight() const
{
    return d_ptr->mStackedContainerWidget->height();
}

/**
 * \if ENGLISH
 * @brief Set category height
 * @param h Category height
 * @param resizeByNow Whether to resize immediately
 * \endif
 *
 * \if CHINESE
 * @brief 设置category的高度
 * @param h category高度
 * @param resizeByNow 是否立即调整大小
 * \endif
 */
void SARibbonBar::setCategoryHeight(int h, bool resizeByNow)
{
    SA_D(d);
    const int oldHeight = d->categoryHeight();
    if (oldHeight == h) {
        return;
    }
    d->metrics.setCategoryHeight(h);
    if (resizeByNow) {
        d->resetSize();
    }
}

/**
 * \if ENGLISH
 * @brief Slot for window title changed
 * @param title New window title
 * \endif
 *
 * \if CHINESE
 * @brief 窗口标题改变的槽函数
 * @param title 新的窗口标题
 * \endif
 */
void SARibbonBar::onWindowTitleChanged(const QString& title)
{
    Q_UNUSED(title);
    // 仅更新标题区域，避免全量重绘
    update(getWindowTitleRect());
}

/**
 * \if ENGLISH
 * @brief Slot for window icon changed
 * @param i New window icon
 * \endif
 *
 * \if CHINESE
 * @brief 窗口图标改变的槽函数
 * @param i 新的窗口图标
 * \endif
 */
void SARibbonBar::onWindowIconChanged(const QIcon& i)
{
    if (d_ptr->mTitleIconWidget) {
        d_ptr->mTitleIconWidget->setIcon(i);
    }
}

/**
 * \if ENGLISH
 * @brief Slot for category name changed
 * @param title New category title
 * \endif
 *
 * \if CHINESE
 * @brief category的名字发生改变触发
 * @param title 新的category标题
 * \endif
 */
void SARibbonBar::onCategoryWindowTitleChanged(const QString& title)
{
    // 全部更新一遍
    Q_UNUSED(title);
    updateCategoryTitleToTabName();
}

/**
 * \if ENGLISH
 * @brief Slot for ribbon display interface hidden
 * \endif
 *
 * \if CHINESE
 * @brief ribbon的显示界面隐藏
 * \endif
 */
void SARibbonBar::onStackWidgetHided()
{
}

/**
 * \if ENGLISH
 * @brief Show the non-modal minimum-mode popup preview (Key Tips and tab switches)
 * @details The stacked content widget is a Qt::Popup top-level in minimum mode. This
 * helper lays it out below the tab bar, focuses it and shows it with a plain show()
 * so no nested modal event loop is entered. It is a no-op outside minimum mode or when
 * the popup is already visible, which makes it safe to call for both a tab switch
 * (already shown by onCurrentRibbonTabChanged) and re-selecting the current tab.
 * \endif
 *
 * \if CHINESE
 * @brief 显示非模态最小化弹出预览（供 Key Tips 与页签切换复用）
 * @details 最小模式下堆叠内容控件是 Qt::Popup 顶层窗口。此函数把它布局到页签栏下方、
 * 设置焦点并用普通 show() 显示，不进入嵌套模态事件循环。非最小模式或弹窗已经可见时为空操作，
 * 因此既可用于切换页签（onCurrentRibbonTabChanged 已显示），也可用于重选当前页签。
 * \endif
 */
void SARibbonBar::showMinimumModeKeyTipPreview()
{
    SA_D(d);
    QPointer< SARibbonBar > self(this);
    if (!isMinimumMode() || !d->mStackedContainerWidget || !d->mRibbonTabBar) {
        return;
    }
    if (d->mStackedContainerWidget->isVisible() || !d->mStackedContainerWidget->isPopupMode()) {
        return;
    }
    // 在stackedContainerWidget弹出前，先给tabbar一个QHoverEvent,让tabbar知道鼠标已经移开
    QPoint pos = d->mRibbonTabBar->mapFromGlobal(QCursor::pos());
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QHoverEvent ehl(QEvent::HoverLeave, pos, pos);
#else
    QHoverEvent ehl(QEvent::HoverLeave, QPointF(pos), QPointF(pos));
#endif
    QApplication::sendEvent(d->mRibbonTabBar, &ehl);
    d->layoutStackedContainerWidget();
    d->mStackedContainerWidget->setFocus();
    if (d->mKeyTipController) {
        d->mKeyTipController->onExternalPreviewShown();
    }
    // The notification above can run user slots that destroy the bar/controller.
    if (self && d->mStackedContainerWidget) {
        d->mStackedContainerWidget->show();
    }
}

/**
 * \if ENGLISH
 * @brief Hide the minimum-mode preview popup
 * @details Only the popup is hidden; the Key Tips controller restores focus and main
 * window activation afterwards (and skips that when the dismissal came from losing
 * the foreground). The minimum mode itself is untouched: the stacked widget stays in
 * popup mode and isMinimumMode() remains true.
 * \endif
 *
 * \if CHINESE
 * @brief 隐藏最小化预览弹窗
 * @details 只隐藏弹窗；焦点与主窗口激活由 Key Tips 控制器随后恢复（若退出原因是失去前台，
 * 则跳过恢复）。最小化模式本身不变：堆叠控件仍处于弹出模式，isMinimumMode() 保持为 true。
 * \endif
 */
void SARibbonBar::hideMinimumModeKeyTipPreview()
{
    SA_D(d);
    if (!d->mStackedContainerWidget) {
        return;
    }
    if (d->mStackedContainerWidget->isVisible()) {
        d->mStackedContainerWidget->hide();
    }
}

/**
 * \if ENGLISH
 * @brief Slot for tab change triggered
 * @param index New tab index
 * \endif
 *
 * \if CHINESE
 * @brief 标签切换触发槽函数
 * @param index 新的标签索引
 * \endif
 */
void SARibbonBar::onCurrentRibbonTabChanged(int index)
{
    SARibbonCategory* category = d_ptr->categoryFromTab(index);

    if (!category) {
        return;
    }
    if (d_ptr->mStackedContainerWidget->currentWidget() != category) {
        d_ptr->mStackedContainerWidget->setCurrentWidget(category);
    }
    Q_EMIT currentRibbonTabChanged(index);
    if (isMinimumMode()) {
        d_ptr->mRibbonTabBar->clearFocus();
        showMinimumModeKeyTipPreview();
    }
}

/**
 * \if ENGLISH
 * @brief ribbon tab bar click
 *
 * This implementation must pass the QEvent::MouseButtonDblClick event of stackedwidget to tabbar in eventfilter,
 * otherwise double click will become two single clicks
 *
 * Click event is only used to respond when clicking the same tab
 * @param index Tab index
 * \endif
 *
 * \if CHINESE
 * @brief ribbon tab bar单击
 *
 * 此实现必须在eventfilter中传递stackedwidget的QEvent::MouseButtonDblClick事件到tabbar中，否则会导致双击变两次单击
 *
 * 单击事件仅用于响应点击同一个tab时
 * @param index 标签索引
 * \endif
 */
void SARibbonBar::onCurrentRibbonTabClicked(int index)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (d_ptr->mTabBarLastClickTime > 0 && ((now - d_ptr->mTabBarLastClickTime) < QApplication::doubleClickInterval())) {
        return;
    }
    d_ptr->mTabBarLastClickTime = now;
    if (index != d_ptr->mRibbonTabBar->currentIndex()) {
        // 点击的标签不一致通过changed槽去处理
        return;
    }
    if (isMinimumMode()) {
        if (!d_ptr->mStackedContainerWidget->isVisible()) {
            if (d_ptr->mStackedContainerWidget->isPopupMode()) {
                QPoint pos = d_ptr->mRibbonTabBar->mapFromGlobal(QCursor::pos());
// 在stackedContainerWidget弹出前，先给tabbar一个QHoverEvent,让tabbar知道鼠标已经移开
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
                QHoverEvent ehl(QEvent::HoverLeave, pos, pos);
#else
                QHoverEvent ehl(QEvent::HoverLeave, QPointF(pos), QPointF(pos));
#endif
                QApplication::sendEvent(d_ptr->mRibbonTabBar, &ehl);
                // 弹出前都调整一下位置，避免移动后位置异常
                d_ptr->layoutStackedContainerWidget();
                d_ptr->mStackedContainerWidget->exec();
            }
        }
    }
}

/**
 * \if ENGLISH
 * @brief ribbon tab bar double click
 *
 * By default, double click will switch between minimum and normal mode
 * @param index Tab index
 * \endif
 *
 * \if CHINESE
 * @brief ribbon tab bar双击
 *
 * 默认情况下双击会切换最小和正常模式
 * @param index 标签索引
 * \endif
 */
void SARibbonBar::onCurrentRibbonTabDoubleClicked(int index)
{
    Q_UNUSED(index);
    d_ptr->mTabBarLastClickTime = QDateTime::currentMSecsSinceEpoch();  // 更新时间
    if (isEnableTabDoubleClickToMinimumMode()) {
        setMinimumMode(!isMinimumMode());
    }
}

/**
 * \if ENGLISH
 * @brief Slot for contexts category page added
 * @param category Added SARibbonCategory
 * \endif
 *
 * \if CHINESE
 * @brief 上下文标签页面添加的槽函数
 * @param category 添加的SARibbonCategory
 * \endif
 */
void SARibbonBar::onContextsCategoryPageAdded(SARibbonCategory* category)
{
    Q_ASSERT_X(category != nullptr, "onContextsCategoryPageAdded", "add nullptr page");
    // 上下文标签里的 category 是插件在丝带样式设置之后才加进来的，必须补一次样式下发，
    // 否则它会按自己的默认值（3 行 + 文字换行）排版，与当前 2 行样式的高度对不上
    applyRibbonStyleToCategory(category);
    category->updateItemGeometry();
    d_ptr->mStackedContainerWidget->addWidget(category);  // 这里stackedWidget用append，其他地方都应该使用insert
}

/**
 * \if ENGLISH
 * @brief Slot for contexts category name changed
 * @param category Category whose name changed
 * @param title New category title
 * \endif
 *
 * \if CHINESE
 * @brief 上下文标签管理的标签的名字发生变换
 * @param category 名字发生变化的category
 * @param title 新的category标题
 * \endif
 */
void SARibbonBar::onContextsCategoryCategoryNameChanged(SARibbonCategory* category, const QString& title)
{
    Q_UNUSED(category);
    Q_UNUSED(title);
    updateCategoryTitleToTabName();
}

/**
 * \if ENGLISH
 * @brief Slot for tab moved signal
 * @param from Original tab index
 * @param to New tab index
 * \endif
 *
 * \if CHINESE
 * @brief 标签移动的信号
 * @param from 原始标签索引
 * @param to 新标签索引
 * \endif
 */
void SARibbonBar::onTabMoved(int from, int to)
{
    const QSignalBlocker blocker(d_ptr->mStackedContainerWidget);
    // 调整stacked widget的顺序，调整顺序是为了调用categoryPages函数返回的QList<SARibbonCategory *>顺序和tabbar一致
    d_ptr->mStackedContainerWidget->moveWidget(from, to);
}

/**
 * \if ENGLISH
 * @brief Find tabbar index by SARibbonCategory* pointer
 *
 * @param obj SARibbonCategory corresponding QObject pointer
 * @return Returns -1 if not found
 * @note This function does not call any methods of SARibbonCategory*, so it can be called in the destroyed slot of SARibbonCategory
 * \endif
 *
 * \if CHINESE
 * @brief 根据SARibbonCategory*指针查找tabbar的index
 *
 * @param obj SARibbonCategory对应的QObject指针
 * @return 如果没有找到，返回-1
 * @note 此函数不会调用SARibbonCategory*的任何方法，因此可以在SARibbonCategory的destroyed槽中调用
 * \endif
 */
int SARibbonBar::tabIndex(SARibbonCategory* obj)
{
    int idx = d_ptr->tabIndexForCategory(obj);
    if (idx >= 0) {
        return idx;
    }
    // 如果找不到就从stackedwidget中找

    return (-1);
}

/**
 * \if ENGLISH
 * @brief Synchronize ribbonbar content into each category
 * @param autoUpdate Whether to automatically update layout
 * \endif
 *
 * \if CHINESE
 * @brief 把ribbonbar的内容，同步进各个category中
 * @param autoUpdate 是否自动更新布局
 * \endif
 */
void SARibbonBar::synchronousCategoryData(bool autoUpdate)
{
    iterateCategory([ this ](SARibbonCategory* c) -> bool {
        c->setEnableShowPanelTitle(this->isEnableShowPanelTitle());
        c->setPanelTitleHeight(this->panelTitleHeight());
        c->setCategoryAlignment(this->ribbonAlignment());
        c->setPanelLayoutMode(this->panelLayoutMode());
        return true;
    });
    if (autoUpdate) {
        d_ptr->relayout();
        d_ptr->layoutCategory();
    }
}

/**
 * \if ENGLISH
 * @brief Convert window title text to display text, mainly replacing [*] placeholder
 * @param title Original window title
 * @return If [*] placeholder exists, replace it according to the parent window's isWindowModified state: if isWindowModified
 * is true, [*] is replaced with *, if isWindowModified is false, [*] is replaced with empty string
 * \endif
 *
 * \if CHINESE
 * @brief 把窗口标题文字转换为显示的文字，这里主要针对[*]占位符进行替换
 * @param title 原始窗口标题
 * @return 如果存在[*]占位符，则根据父窗口的isWindowModified状态进行文字的替换，isWindowModified为true，[*]替换为*，isWindowModified为false，[*]替换为空
 * \endif
 */
QString SARibbonBar::toDisplayTitleText(const QString& title) const
{
    if (!title.contains("[*]")) {
        return title;
    }
    QWidget* w = parentWidget();
    if (!w) {
        return title;
    }
    QString res = title;
    if (w->isWindowModified()) {
        res.replace("[*]", "*");
    } else {
        res.replace("[*]", "");
    }
    return res;
}

/**
 * \if ENGLISH
 * @brief Get title display area
 * @return Title display area rectangle
 * \endif
 *
 * \if CHINESE
 * @brief 获取标题显示的区域
 * @return 标题显示的区域
 * \endif
 */
QRect SARibbonBar::getWindowTitleRect() const
{
    return d_ptr->mTitleRect;
}

/**
 * \if ENGLISH
 * @brief Get the accessory button row at the tab row trailing end, creating it on first use
 * @return Accessory button row pointer
 * \endif
 *
 * \if CHINESE
 * @brief 获取标签行右端的附加按钮排，首次调用时创建
 * @return 附加按钮排指针
 * \endif
 */
SARibbonAccessoryBar* SARibbonBar::accessoryBar()
{
    SA_D(d);
    if (!(d->mAccessoryBar)) {
        d->createAccessoryBar();
    }
    d->mAccessoryBar->show();
    return d->mAccessoryBar.data();
}

/**
 * \if ENGLISH
 * @brief Create a button row and attach it to the region's user segment
 * @param region Target region
 * @return The created button row
 * \endif
 *
 * \if CHINESE
 * @brief 新建一根按钮排并挂到区域的用户段
 * @param region 目标区域
 * @return 新建的按钮排
 * \endif
 */
SARibbonButtonRow* SARibbonBar::addButtonRow(SARibbon::Core::SARibbonBarRegion region)
{
    SARibbonButtonRow* row = RibbonSubElementFactory->createButtonRow(this);
    addButtonRow(row, region);
    return row;
}

/**
 * \if ENGLISH
 * @brief Attach an existing button row to the region's user segment
 * @param row Button row to attach
 * @param region Target region
 * \endif
 *
 * \if CHINESE
 * @brief 把已有按钮排挂到区域的用户段
 * @param row 要挂载的按钮排
 * @param region 目标区域
 * \endif
 */
void SARibbonBar::addButtonRow(SARibbonButtonRow* row, SARibbon::Core::SARibbonBarRegion region)
{
    d_ptr->addUserRow(row, region);
}

/**
 * \if ENGLISH
 * @brief Detach a button row from the bar (the row is not deleted)
 * @param row Button row to detach
 * @return True when the row was attached
 * \endif
 *
 * \if CHINESE
 * @brief 从 bar 上摘下一根按钮排（不删除该排）
 * @param row 要摘下的按钮排
 * @return 曾经挂载返回 true
 * \endif
 */
bool SARibbonBar::removeButtonRow(SARibbonButtonRow* row)
{
    return d_ptr->removeUserRow(row);
}

/**
 * \if ENGLISH
 * @brief Get the user button rows of a region in visual order
 * @param region Target region
 * @return Attached user rows
 * \endif
 *
 * \if CHINESE
 * @brief 按视觉顺序返回区域的用户按钮排
 * @param region 目标区域
 * @return 已挂载的用户按钮排
 * \endif
 */
QList< SARibbonButtonRow* > SARibbonBar::buttonRows(SARibbon::Core::SARibbonBarRegion region) const
{
    return d_ptr->userRows(region);
}

QList< QWidget* > SARibbonBar::regionHitTestWidgets() const
{
    QList< QWidget* > widgets;
    auto append = [&widgets](QWidget* w) {
        if (w) {
            widgets.append(w);
        }
    };
    append(cornerWidget(Qt::TopLeftCorner));
    append(d_ptr->mTitleIconWidget.data());
    append(d_ptr->mApplicationButton.data());
    append(d_ptr->mQuickAccessBar.data());
    append(d_ptr->mRibbonTabBar.data());
    append(d_ptr->mAccessoryBar.data());
    append(cornerWidget(Qt::TopRightCorner));
    append(findChild< SARibbonSystemButtonBar* >(QStringLiteral("objSARibbonSystemButtonBar")));
    using Region = SARibbon::Core::SARibbonBarRegion;
    for (Region region : { Region::TitleRowLeading,
                           Region::TitleRowTrailing,
                           Region::TabRowLeading,
                           Region::TabRowTrailing }) {
        for (SARibbonButtonRow* row : d_ptr->userRows(region)) {
            append(row);
        }
    }
    return widgets;
}

/**
 * \if ENGLISH
 * @brief Get the tab bar width policy
 * @return Explicit policy or the style-derived default
 * \endif
 *
 * \if CHINESE
 * @brief 获取标签栏宽度策略
 * @return 显式设置值，或按样式推导的默认值
 * \endif
 */
SARibbon::Core::SARibbonBarTabBarScalePolicy SARibbonBar::tabBarScalePolicy() const
{
    return d_ptr->effectiveTabBarScalePolicy();
}

/**
 * \if ENGLISH
 * @brief Set the tab bar width policy
 * @param policy Fill or FitContent
 * \endif
 *
 * \if CHINESE
 * @brief 设置标签栏宽度策略
 * @param policy Fill 或 FitContent
 * \endif
 */
void SARibbonBar::setTabBarScalePolicy(SARibbon::Core::SARibbonBarTabBarScalePolicy policy)
{
    SA_D(d);
    d->mTabBarScalePolicy         = policy;
    d->mTabBarScalePolicyExplicit = true;
    d->doBarLayout();
}

QSize SARibbonBar::sizeHint() const
{
    int width = d_ptr->metrics.minWidth;
    if (d_ptr->metrics.maxMinWidth > 0) {
        width = qMin(width, d_ptr->metrics.maxMinWidth);
    }
    return QSize(width, d_ptr->metrics.minHeight);
}

QSize SARibbonBar::minimumSizeHint() const
{
    int width = d_ptr->metrics.minWidth;
    if (d_ptr->metrics.maxMinWidth > 0) {
        width = qMin(width, d_ptr->metrics.maxMinWidth);
    }
    return QSize(width, d_ptr->metrics.minHeight);
}

void SARibbonBar::resizeEvent(QResizeEvent* e)
{
    // Deliberately do not call QMenuBar::resizeEvent(): QMenuBar repositions its
    // corner widgets there, which fights the region table (plan 08 S3, defect F).
    QWidget::resizeEvent(e);
    d_ptr->doBarLayout();
}

bool SARibbonBar::event(QEvent* e)
{
    // Corner widgets are added through the non-virtual QMenuBar::setCornerWidget(),
    // so the only notification we get is a child event. Coalesce those into one
    // deferred relayout instead of laying out on every ChildAdded.
    if (e->type() == QEvent::ChildAdded || e->type() == QEvent::ChildRemoved) {
        // A maximized MDI sub window parks its controller widget in the corner right now;
        // patch its style before Qt shows it so the first frame is already sharp and a
        // possible missing relayout cannot leave the blurry theme parts in place.
        SARibbonMdiControlsStyle::applyToMdiControllerWidget(cornerWidget(Qt::TopLeftCorner));
        SARibbonMdiControlsStyle::applyToMdiControllerWidget(cornerWidget(Qt::TopRightCorner));
        if (width() > 0) {
            d_ptr->mRelayoutTimer.start(0);
        }
        // Emit even before the bar has a size: the main window registers its
        // frameless hit-test widgets now (a corner widget added before show() would
        // otherwise stay a drag area forever).
        Q_EMIT regionWidgetsChanged();
    }
    return QMenuBar::event(e);
}

/**
 * \if ENGLISH
 * @brief Activate the QuickAccessBar
 * @return Returns the activated QuickAccessBar pointer
 * \endif
 *
 * \if CHINESE
 * @brief 激活QuickAccessBar
 * @return 返回激活的QuickAccessBar指针
 * \endif
 */
SARibbonQuickAccessBar* SARibbonBar::activeQuickAccessBar()
{
    SARibbonQuickAccessBar* bar = quickAccessBar();
    if (!bar) {
        bar = d_ptr->createQuickAccessBar();
    }
    bar->show();
    return bar;
}

/**
 * \if ENGLISH
 * @brief Get the QuickAccessBar pointer
 * @return Returns the QuickAccessBar pointer
 * \endif
 *
 * \if CHINESE
 * @brief 获取QuickAccessBar指针
 * @return 返回QuickAccessBar指针
 * \endif
 */
SARibbonQuickAccessBar* SARibbonBar::quickAccessBar()
{
    return (d_ptr->mQuickAccessBar.data());
}

/**
 * \if ENGLISH
 * @brief Get the title icon widget
 * @return Returns the title icon widget pointer
 * \endif
 *
 * \if CHINESE
 * @brief 获取标题栏窗口
 * @return 返回标题栏窗口指针
 * \endif
 */
SARibbonTitleIconWidget* SARibbonBar::titleIconWidget() const
{
    return (d_ptr->mTitleIconWidget.data());
}

/**
 * \if ENGLISH
 * @brief Set title icon visibility
 * @param on Whether to show the title icon
 * \endif
 *
 * \if CHINESE
 * @brief 设置标题图标可见性
 * @param on 是否可见
 * \endif
 */
void SARibbonBar::setTitleIconVisible(bool on)
{
    SARibbonTitleIconWidget* w = titleIconWidget();
    if (w) {
        w->setVisible(on);
        // Keep the expansion round-trip from resurrecting an icon the user hid.
        d_ptr->mTitleIconWasVisibleBeforeExpansion = on;
    }
}

/**
 * \if ENGLISH
 * @brief Check if title icon is visible
 * @return True if title icon is visible
 * \endif
 *
 * \if CHINESE
 * @brief 标题图标是否可见
 * @return 标题图标是否可见
 * \endif
 */
bool SARibbonBar::isTitleIconVisible() const
{
    SARibbonTitleIconWidget* w = titleIconWidget();
    if (w) {
        return w->isVisibleTo(this);
    }
    return false;
}

/**
 * \if ENGLISH
 * @brief Set the ribbon bar style
 * This function will reset all elements, including button layout
 * Especially when changing from three-row to two-row mode, there are many reset operations
 * @note This function will automatically trigger ResizeEvent, no need to call manually
 * @note By default, two-row mode does not wrap text. If you want to wrap text in two-row mode,
 * call SARibbonToolButton::setEnableWordWrap(true) after calling SARibbonBar::setRibbonStyle,
 * and then call updateRibbonElementGeometry() to refresh the layout
 * @param v Style, see @ref SARibbonBar::RibbonStyle
 * \endif
 *
 * \if CHINESE
 * @brief 设置ribbonbar的风格，此函数会重新设置所有元素，包括button的布局方式，
 * 尤其是从三行变到两行的过程，重设的内容较多
 * @note 此函数会自动触发ResizeEvent，不需要手动调用
 * @note 默认情况下2行模式不换行,如果想在两行模式换行，在调用SARibbonBar::setRibbonStyle后，再SARibbonToolButton::setEnableWordWrap(true)
 * ,同时再调用updateRibbonElementGeometry()刷新布局
 * @param v 样式，见@ref SARibbonBar::RibbonStyle
 * \endif
 */
void SARibbonBar::setRibbonStyle(SARibbonBar::RibbonStyles v)
{
    // 先幅值给变量
    d_ptr->mRibbonStyle = v;
#if SARIBBONBAR_DEBUG_PRINT
    qDebug() << "setRibbonStyle(" << v << ")"                //
             << "\n  isThreeRowStyle=" << isThreeRowStyle()  //
             << "\n  isTwoRowStyle=" << isTwoRowStyle()      //
             << "\n  isLooseStyle=" << isLooseStyle()        //
             << "\n  isCompactStyle=" << isCompactStyle()    //
        ;
#endif
    // 批量更新：所有 setter 仅设值不遍历，endUpdate 执行单次遍历 + relayout
    d_ptr->mForceCategoryStyle = true;
    beginUpdate();
    // 执行判断——SingleRow需优先判断，因其不含ThreeRow/TwoRow位标记
    if (isSingleRowStyle(v)) {
        setEnableWordWrap(false);
        setTabOnTitle(isCompactStyle());
        setEnableShowPanelTitle(false);
        setPanelLayoutMode(SARibbonPanel::SingleRowMode);
        setEnableIconRightText(true);
    } else if (isThreeRowStyle(v)) {
        setEnableWordWrap(true);
        setTabOnTitle(isCompactStyle());
        setEnableShowPanelTitle(true);
        setPanelLayoutMode(SARibbonPanel::ThreeRowMode);
        setEnableIconRightText(false);
    } else {
        setEnableWordWrap(false);
        setTabOnTitle(isCompactStyle());
        setEnableShowPanelTitle(false);
        setPanelLayoutMode(SARibbonPanel::TwoRowMode);
        setEnableIconRightText(false);
    }
    endUpdate();  // 此处执行单次遍历 + 单次 relayout

    Q_EMIT ribbonStyleChanged(d_ptr->mRibbonStyle);
}

/**
 * \if ENGLISH
 * @brief Get the current ribbon style
 * @return Returns the current ribbon style
 * \endif
 *
 * \if CHINESE
 * @brief 返回当前ribbon的风格
 * @return 返回当前ribbon的风格
 * \endif
 */
SARibbonBar::RibbonStyles SARibbonBar::currentRibbonStyle() const
{
    return (d_ptr->mRibbonStyle);
}

/**
 * \if ENGLISH
 * @brief Begin batch update mode
 * @details When in batch update mode, property setters (setEnableWordWrap, setEnableShowPanelTitle,
 *          setPanelLayoutMode, setEnableIconRightText) only update their stored values and defer
 *          category iteration. The actual iteration happens once in endUpdate().
 *          beginUpdate/endUpdate calls can be nested; only the outermost endUpdate triggers the flush.
 * \endif
 *
 * \if CHINESE
 * @brief 开始批量更新模式
 * @details 在批量更新模式下，属性设置函数（setEnableWordWrap、setEnableShowPanelTitle、
 *          setPanelLayoutMode、setEnableIconRightText）仅更新存储值，推迟 category 遍历。
 *          实际遍历在 endUpdate() 中一次性完成。
 *          beginUpdate/endUpdate 可嵌套调用，仅最外层的 endUpdate 触发刷新。
 * \endif
 */
void SARibbonBar::beginUpdate()
{
    SA_D(d);
    ++d->mUpdateDepth;
}

/**
 * \if ENGLISH
 * @brief End batch update mode and flush all pending changes
 * @details Decrements the update depth counter. When the counter reaches zero (outermost endUpdate),
 *          performs a single iterateCategory pass that applies all pending property changes at once,
 *          then calls updateRibbonGeometry() for a single relayout + item geometry update.
 *          This reduces N property changes from N*iterateCategory to 1*iterateCategory.
 * \endif
 *
 * \if CHINESE
 * @brief 结束批量更新模式并刷新所有待处理变更
 * @details 递减更新深度计数器。当计数器归零时（最外层的 endUpdate），
 *          执行一次 iterateCategory 遍历，一次性应用所有待处理的属性变更，
 *          然后调用 updateRibbonGeometry() 进行单次 relayout 和 item geometry 更新。
 *          这将 N 次属性变更的 N*iterateCategory 减少为 1*iterateCategory。
 * \endif
 */
void SARibbonBar::endUpdate()
{
    SA_D(d);
    if (d->mUpdateDepth == 0) {
        return;
    }
    if (--d->mUpdateDepth > 0) {
        return;
    }
    // Only flush when the outermost endUpdate is reached
    const bool hasWordWrap        = d->mPendingWordWrapChange;
    const bool hasShowPanelTitle  = d->mPendingShowPanelTitleChange;
    const bool hasPanelLayoutMode = d->mPendingPanelLayoutModeChange;
    const bool hasIconRightText    = d->mPendingIconRightTextChange;
    const bool hasPanelCompression = d->mPendingPanelCompressionChange;
    // setRibbonStyle sets this flag: the style must reach every category even when
    // the bar's property values already matched the target (the batch setters then
    // enqueue nothing). This keeps the whole style switch to ONE category pass.
    const bool forceCategoryStyle = d->mForceCategoryStyle;

    // Reset pending flags unconditionally
    d->mPendingWordWrapChange        = false;
    d->mPendingShowPanelTitleChange  = false;
    d->mPendingPanelLayoutModeChange = false;
    d->mPendingIconRightTextChange   = false;
    d->mPendingPanelCompressionChange = false;
    d->mForceCategoryStyle           = false;

    // Single iteration applying all pending property changes
    if (forceCategoryStyle || hasWordWrap || hasShowPanelTitle || hasPanelLayoutMode || hasIconRightText
        || hasPanelCompression) {
        iterateCategory([ this,
                          forceCategoryStyle,
                          hasWordWrap,
                          hasShowPanelTitle,
                          hasPanelLayoutMode,
                          hasIconRightText,
                          hasPanelCompression ](SARibbonCategory* c) -> bool {
            if (forceCategoryStyle) {
                applyRibbonStyleToCategory(c);
                c->updateItemGeometry();
                return true;
            }
            if (hasWordWrap) {
                c->setEnableWordWrap(isEnableWordWrap());
            }
            if (hasShowPanelTitle) {
                c->setEnableShowPanelTitle(isEnableShowPanelTitle());
            }
            if (hasPanelLayoutMode) {
                c->setPanelLayoutMode(panelLayoutMode());
            }
            if (hasIconRightText) {
                c->setEnableIconRightText(isEnableIconRightText());
            }
            if (hasPanelCompression) {
                c->setPanelCompressionEnabled(isPanelCompressionEnabled());
            }
            return true;
        });
    }

    // 面板布局模式（行数）变化：在重新布局之前发一次信号，嵌在面板里的控件可以在本次
    // relayout 之前重算 sizeHint，避免「先按旧宽度排一遍、再被信号纠正」的二次重排
    if (hasPanelLayoutMode) {
        Q_EMIT panelLayoutModeChanged(panelLayoutMode());
    }
    if (hasPanelCompression) {
        Q_EMIT panelCompressionEnabledChanged(isPanelCompressionEnabled());
    }

    // Single relayout + item geometry update
    d_ptr->resetSize();
    // resetSize may not trigger doBarLayout if the height didn't change (e.g. setTabOnTitle
    // already called resetSize during the batch). Force a relayout so that items are
    // repositioned based on the updated category properties.
    d_ptr->relayout();
    iterateCategory([](SARibbonCategory* c) -> bool {
        c->updateItemGeometry();
        return true;
    });
    updateGeometry();
}

/**
 * \if ENGLISH
 * @brief Switch to the corresponding tab
 * @param index Tab index
 * \endif
 *
 * \if CHINESE
 * @brief 切换到对应标签
 * @param index 标签索引
 * \endif
 */
void SARibbonBar::setCurrentIndex(int index)
{
    d_ptr->mRibbonTabBar->setCurrentIndex(index);
    // onCurrentRibbonTabChanged(index);
    // index本来就是当前索引时不会发出currentChanged，这里补一次页面同步
    d_ptr->syncCurrentCategory();
}

/**
 * \if ENGLISH
 * @brief Get the current tab index
 * @return Current index
 * \endif
 *
 * \if CHINESE
 * @brief 返回当前的tab索引
 * @return 当前的索引
 * \endif
 */
int SARibbonBar::currentIndex()
{
    return (d_ptr->mRibbonTabBar->currentIndex());
}

/**
 * \if ENGLISH
 * @brief Ensure the category is displayed and switch to the corresponding tab
 * @param category Category pointer
 * \endif
 *
 * \if CHINESE
 * @brief 确保标签显示出来，tab并切换到对应页
 * @param category 标签指针
 * \endif
 */
void SARibbonBar::raiseCategory(SARibbonCategory* category)
{
    int idx = d_ptr->tabIndexForCategory(category);
    if (idx >= 0) {
        d_ptr->mRibbonTabBar->setCurrentIndex(idx);
        // idx本来就是当前索引时setCurrentIndex不会发出currentChanged，这里补一次页面同步
        d_ptr->syncCurrentCategory();
    }
}

/**
 * \if ENGLISH
 * @brief Check if the current style is two-row
 * @return True if the current style is two-row
 * \endif
 *
 * \if CHINESE
 * @brief 判断当前的样式是否为2行
 * @return 当前样式是否为2行
 * \endif
 */
bool SARibbonBar::isTwoRowStyle() const
{
    return (SARibbonBar::isTwoRowStyle(currentRibbonStyle()));
}

/**
 * \if ENGLISH
 * @brief Check if the current style is three-row
 * @return True if the current style is three-row
 * \endif
 *
 * \if CHINESE
 * @brief 判断当前的样式是否为3行
 * @return 当前样式是否为3行
 * \endif
 */
bool SARibbonBar::isThreeRowStyle() const
{
    return (SARibbonBar::isThreeRowStyle(currentRibbonStyle()));
}

/**
 * \if ENGLISH
 * @brief Check if the current style is loose
 * @return True if the current style is loose
 * \endif
 *
 * \if CHINESE
 * @brief 判断当前的样式是否为宽松样式
 * @return 当前样式是否为宽松样式
 * \endif
 */
bool SARibbonBar::isLooseStyle() const
{
    return (SARibbonBar::isLooseStyle(currentRibbonStyle()));
}

/**
 * \if ENGLISH
 * @brief Check if the current style is compact
 * @return True if the current style is compact
 * \endif
 *
 * \if CHINESE
 * @brief 判断当前的样式是否为紧凑样式
 * @return 当前样式是否为紧凑样式
 * \endif
 */
bool SARibbonBar::isCompactStyle() const
{
    return (SARibbonBar::isCompactStyle(currentRibbonStyle()));
}

bool SARibbonBar::isSingleRowStyle() const
{
    return isSingleRowStyle(currentRibbonStyle());
}

/**
 * \if ENGLISH
 * @brief Set the title text color
 *
 * The title is the mainwindow's windowTitle. If you want to set the title, directly call SARibbonMainWindow::setWindowTitle
 *
 * If you don't set the title color, it defaults to the SARibbonBar's qss color property
 * @param clr Title text color
 * @note This function does not refresh. Please call repaint manually to refresh
 * \endif
 *
 * \if CHINESE
 * @brief 设置标题的文字颜色
 *
 * 标题是mainwindow的windowTitle，如果要设置标题，直接调用SARibbonMainWindow::setWindowTitle 进行设置
 *
 * 如果不设置标题颜色，默认是SARibbonBar的qss的color属性
 * @param clr 标题文字颜色
 * @note 此函数不会刷新，刷新请自行调用repaint
 * \endif
 */
void SARibbonBar::setWindowTitleTextColor(const QColor& clr)
{
    d_ptr->mTitleTextColor = clr;
}

/**
 * \if ENGLISH
 * @brief Get the title text color
 * @return If an invalid color is returned (!QColor::isValid()), it means no color was manually set,
 * and the color will follow the SARibbonBar's qss text color
 * \endif
 *
 * \if CHINESE
 * @brief 获取标题的文字颜色
 * @return 如果返回的是无效颜色，!QColor::isValid()，说明没有手动设置颜色，颜色将跟随SARibbonBar的qss的文字颜色
 * \endif
 */
QColor SARibbonBar::windowTitleTextColor() const
{
    return d_ptr->mTitleTextColor;
}

/**
 * \if ENGLISH
 * @brief Set the tabbar baseline color
 * A line is drawn at the bottom of the tabbar, this interface defines the line color
 * @param clr Baseline color
 * \endif
 *
 * \if CHINESE
 * @brief tabbar 底部会绘制一条线条，此接口定义线条颜色
 * @param clr 基线颜色
 * \endif
 */
void SARibbonBar::setTabBarBaseLineColor(const QColor& clr)
{
    d_ptr->mTabBarBaseLineColor = clr;
}

/**
 * \if ENGLISH
 * @brief Get the tabbar baseline color
 * @return Tabbar baseline color
 * \endif
 *
 * \if CHINESE
 * @brief 获取tabbar底部基线颜色
 * @return tabbar底部基线颜色
 * \endif
 */
QColor SARibbonBar::tabBarBaseLineColor() const
{
    return d_ptr->mTabBarBaseLineColor;
}

/**
 * \if ENGLISH
 * @brief Update ribbon layout data
 * This function is suitable for some critical size changes, triggering the layout of elements below the ribbon
 *
 * @note This function is slow to call, avoid calling in high-speed scenarios
 * \endif
 *
 * \if CHINESE
 * @brief 更新ribbon的布局数据，此函数适用于一些关键性尺寸变化，换起ribbon下面元素的布局
 *
 * @note 此函数调用较慢，避免在高速要求场合调用
 * \endif
 */
void SARibbonBar::updateRibbonGeometry()
{
    SA_D(d);
    d->resetSize();
    iterateCategory([](SARibbonCategory* c) -> bool {
        c->updateItemGeometry();
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get SARibbonPanel layout mode
 * @return Current panel layout mode
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonPanel的布局模式
 * @return 当前面板布局模式
 * \endif
 */
SARibbonPanel::PanelLayoutMode SARibbonBar::panelLayoutMode() const
{
    return d_ptr->mDefaultPanelLayoutMode;
}

/**
 * \if ENGLISH
 * @brief Set SARibbonPanel layout mode
 * @param m Panel layout mode
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonPanel的布局模式设置
 * @param m 面板布局模式
 * \endif
 */
void SARibbonBar::setPanelLayoutMode(SARibbonPanel::PanelLayoutMode m)
{
    SA_D(d);
    if (d->mDefaultPanelLayoutMode == m) {
        return;
    }
    d->mDefaultPanelLayoutMode = m;
    if (d->mUpdateDepth > 0) {
        d->mPendingPanelLayoutModeChange = true;
        return;
    }
    // 设置布局时，让布局重新计算高度
    d_ptr->resetSize();
    iterateCategory([ m ](SARibbonCategory* c) -> bool {
        c->setPanelLayoutMode(m);
        return true;
    });
    // 面板布局模式（行数）已下发给所有 category，此时发出信号让嵌入控件先调整自身尺寸，
    // 后续由 Qt 触发的重新布局即可拿到新的 sizeHint
    Q_EMIT panelLayoutModeChanged(m);
}

/**
 * \if ENGLISH
 * @brief Set tab on title
 * This can omit the title area
 * @param on Whether to set tab on title
 * \endif
 *
 * \if CHINESE
 * @brief 设置tab在title上面，这样可以省略title区域
 * @param on 是否设置tab在title上面
 * \endif
 */
void SARibbonBar::setTabOnTitle(bool on)
{
    SA_D(d);
    if (d->mTabsOnTitle == on) {
        return;
    }
    d->mTabsOnTitle = on;
    // Inside a batch (setRibbonStyle) endUpdate performs the single layout pass.
    if (d->mUpdateDepth > 0) {
        return;
    }
    d->resetSize();
    d->doBarLayout();
}

/**
 * \if ENGLISH
 * @brief Check if tab is on title
 * @return True if tab is on title
 * \endif
 *
 * \if CHINESE
 * @brief tab是否在title上面
 * @return tab是否在title上面
 * \endif
 */
bool SARibbonBar::isTabOnTitle() const
{
    return d_ptr->mTabsOnTitle;
}

/**
 * \if ENGLISH
 * @brief Set window title alignment
 * @param al Alignment for window title
 * \endif
 *
 * \if CHINESE
 * @brief 设置标题的对齐方式
 * @param al 标题的对齐方式
 * \endif
 */
void SARibbonBar::setWindowTitleAlignment(Qt::Alignment al)
{
    d_ptr->mTitleAlignment = al;
    update();
}

/**
 * \if ENGLISH
 * @brief Get window title alignment
 * @return Window title alignment
 * \endif
 *
 * \if CHINESE
 * @brief 获取标题的对齐方式
 * @return 标题的对齐方式
 * \endif
 */
Qt::Alignment SARibbonBar::windowTitleAlignment() const
{
    return d_ptr->mTitleAlignment;
}

/**
 * \if ENGLISH
 * @brief Set ribbon bar button text word wrap enabled
 * @param on Whether to enable word wrap
 * \endif
 *
 * \if CHINESE
 * @brief 设置ribbonbar的按钮文字允许换行
 * @param on 是否允许换行
 * \endif
 */
void SARibbonBar::setEnableWordWrap(bool on)
{
    SA_D(d);
    if (d->mEnableWordWrap == on) {
        return;
    }
    d->mEnableWordWrap = on;
    if (d->mUpdateDepth > 0) {
        d->mPendingWordWrapChange = true;
        return;
    }
    iterateCategory([ on ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setEnableWordWrap(on);
        }
        return true;
    });
    updateGeometry();
}

/**
 * \if ENGLISH
 * @brief Check if word wrap is enabled
 * @return True if word wrap is enabled
 * \endif
 *
 * \if CHINESE
 * @brief 判断是否允许换行
 * @return 是否允许换行
 * \endif
 */
bool SARibbonBar::isEnableWordWrap() const
{
    return d_ptr->mEnableWordWrap;
}

/**
 * \if ENGLISH
 * @brief Set button maximum aspect ratio
 * This coefficient determines the maximum width of the button
 *
 * The maximum width of the button is button height * this coefficient, for example, if the button height is h,
 * then the maximum button width maxw = h * buttonMaximumAspectRatio
 * If the text still cannot be fully displayed at this width, the button will not continue to expand horizontally,
 * and will use ... to replace the text that is not fully displayed
 *
 * @see buttonMaximumAspectRatio
 * @param fac Maximum aspect ratio
 * \endif
 *
 * \if CHINESE
 * @brief 设置按钮最大宽高比，这个系数决定按钮的最大宽度
 *
 * 按钮的最大宽度为按钮高度*此系数，例如按钮高度为h，那么按钮最大宽度maxw=h*buttonMaximumAspectRatio
 * 如果在此宽度下文字还无法完全显示，那么按钮将不会继续横向扩展，将使用...替代未完全显示的文字
 *
 * @see buttonMaximumAspectRatio
 * @param fac 最大宽高比
 * \endif
 */
void SARibbonBar::setButtonMaximumAspectRatio(qreal fac)
{
    d_ptr->buttonMaximumAspectRatio = fac;
    iterateCategory([ fac ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setButtonMaximumAspectRatio(fac);
        }
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get button maximum aspect ratio
 * This coefficient determines the maximum width of the button
 * @return Button maximum aspect ratio
 * @see setButtonMaximumAspectRatio
 * \endif
 *
 * \if CHINESE
 * @brief 按钮最大宽高比，这个系数决定按钮的最大宽度
 * @return 按钮最大宽高比
 * @see setButtonMaximumAspectRatio
 * \endif
 */
qreal SARibbonBar::buttonMaximumAspectRatio() const
{
    return d_ptr->buttonMaximumAspectRatio;
}

/**
 * \if ENGLISH
 * @brief Set minimum width ratio of large buttons (relative to button height)
 * This coefficient determines the minimum width of large buttons
 *
 * The minimum width of a large button is button height * this coefficient. For example, if the button height is h,
 * then the minimum button width minw = h * largeButtonMinimumWidthRatio
 * When the text is short (e.g., two characters), the text width may be smaller than this minimum, causing the button
 * to look wider than necessary. Lowering this coefficient makes short-text buttons more compact.
 *
 * @see largeButtonMinimumWidthRatio
 * @param fac Minimum width ratio, <= 0 means only the icon width is kept as the lower bound
 * \endif
 *
 * \if CHINESE
 * @brief 设置大按钮最小宽度比例（相对于按钮高度）
 * 这个系数决定大按钮的最小宽度
 *
 * 大按钮的最小宽度为按钮高度*此系数，例如按钮高度为h，那么按钮最小宽度minw=h*largeButtonMinimumWidthRatio
 * 当文字较短（如两个汉字）时，文字宽度可能小于此最小值，导致按钮显得过宽，调小此系数可以让短文字按钮更紧凑
 *
 * @see largeButtonMinimumWidthRatio
 * @param fac 最小宽度比例，<=0 表示仅以icon宽度作为下限
 * \endif
 */
void SARibbonBar::setLargeButtonMinimumWidthRatio(qreal fac)
{
    d_ptr->largeButtonMinimumWidthRatio = fac;
    iterateCategory([ fac ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setLargeButtonMinimumWidthRatio(fac);
        }
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get minimum width ratio of large buttons (relative to button height)
 * This coefficient determines the minimum width of large buttons
 * @return Minimum width ratio
 * @see setLargeButtonMinimumWidthRatio
 * \endif
 *
 * \if CHINESE
 * @brief 获取大按钮最小宽度比例（相对于按钮高度）
 * 这个系数决定大按钮的最小宽度
 * @return 最小宽度比例
 * @see setLargeButtonMinimumWidthRatio
 * \endif
 */
qreal SARibbonBar::largeButtonMinimumWidthRatio() const
{
    return d_ptr->largeButtonMinimumWidthRatio;
}

/**
 * \if ENGLISH
 * @brief Get panel title bar height
 * @return Panel title bar height
 * \endif
 *
 * \if CHINESE
 * @brief panel标题栏的高度
 * @return panel标题栏的高度
 * \endif
 */
int SARibbonBar::panelTitleHeight() const
{
    return d_ptr->panelTitleHeight();
}

/**
 * \if ENGLISH
 * @brief Set panel title bar height
 * @param h Panel title bar height
 * \endif
 *
 * \if CHINESE
 * @brief 设置panel的高度
 * @param h panel标题栏的高度
 * \endif
 */
void SARibbonBar::setPanelTitleHeight(int h)
{
    d_ptr->metrics.panelTitleHeight = h;
    iterateCategory([ h ](SARibbonCategory* c) -> bool {
        c->setPanelTitleHeight(h);
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Check if panel title bar is enabled
 * @return True if panel title bar is enabled
 * \endif
 *
 * \if CHINESE
 * @brief 是否panel显示标题栏
 * @return 是否显示panel标题栏
 * \endif
 */
bool SARibbonBar::isEnableShowPanelTitle() const
{
return d_ptr->mEnableShowPanelTitle;
}

/**
 * \if ENGLISH
 * @brief Set panel title bar enabled
 * @param on Whether to enable panel title bar
 * \endif
 *
 * \if CHINESE
 * @brief 设置显示panel标题
 * @param on 是否显示panel标题
 * \endif
 */
void SARibbonBar::setEnableShowPanelTitle(bool on)
{
    SA_D(d);
    if (d->mEnableShowPanelTitle == on) {
        return;
    }
    d->mEnableShowPanelTitle = on;
    if (d->mUpdateDepth > 0) {
        d->mPendingShowPanelTitleChange = true;
        return;
    }
    iterateCategory([ on ](SARibbonCategory* c) -> bool {
        c->setEnableShowPanelTitle(on);
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Set whether button text is displayed to the right of the icon
 * @param on If true, buttons will show text to the right of the icon (horizontal layout).
 *           If false, buttons use the default vertical layout (icon above, text below).
 * @details This property cascades to all categories, panels, and toolbuttons.
 *           When setRibbonStyle is called with a SingleRow style, this is automatically set to true.
 * \endif
 *
 * \if CHINESE
 * @brief 设置按钮文字是否显示在图标右侧
 * @param on 如果为 true，按钮将显示图标在左、文字在右的水平布局。
 *           如果为 false，按钮使用默认的垂直布局（图标在上，文字在下）。
 * @details 此属性会级联传递到所有 category、panel 和 toolbutton。
 *           当 setRibbonStyle 设置为 SingleRow 样式时，此属性会自动设置为 true。
 * \endif
 */
void SARibbonBar::setEnableIconRightText(bool on)
{
    SA_D(d);
    if (d->mEnableIconRightText == on) {
        return;
    }
    d->mEnableIconRightText = on;
    if (d->mUpdateDepth > 0) {
        d->mPendingIconRightTextChange = true;
        return;
    }
    iterateCategory([on](SARibbonCategory* cat) {
        cat->setEnableIconRightText(on);
        return true;
    });
    updateRibbonGeometry();
}

/**
 * \if ENGLISH
 * @brief Check if icon-right-text mode is enabled
 * @return true if icon-right-text mode is enabled
 * \endif
 *
 * \if CHINESE
 * @brief 检查图标右侧文字模式是否启用
 * @return 如果启用图标右侧文字模式返回 true
 * \endif
 */
bool SARibbonBar::isEnableIconRightText() const
{
    SA_DC(d);
    return d->mEnableIconRightText;
}

/**
 * \if ENGLISH
 * @brief Set panel spacing
 * @param n Panel spacing
 * \endif
 *
 * \if CHINESE
 * @brief 设置panel的spacing
 * @param n panel的间距
 * \endif
 */
void SARibbonBar::setPanelSpacing(int n)
{
    d_ptr->mPanelSpacing = n;
    // 同步当前被SARibbonBar管理的SARibbonCategory的PanelSpacing
    iterateCategory([ n ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setPanelSpacing(n);
        }
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get panel spacing
 * @return Panel spacing
 * \endif
 *
 * \if CHINESE
 * @brief panel的spacing
 * @return panel的间距
 * \endif
 */
int SARibbonBar::panelSpacing() const
{
    return d_ptr->mPanelSpacing;
}

/**
 * \if ENGLISH
 * @brief Enable or disable panel compression
 * @details When enabled (the default), a panel that does not fit in the category width is replaced by a
 *          large button showing the panel icon (see SARibbonPanel::panelIcon) and name; clicking the
 *          button opens the panel in a popup. The minimum number of panels needed to make the category
 *          fit is compressed (several panels may be compressed when no single one frees enough width);
 *          among equally small choices the right-most panel wins, unless an explicit collapse order
 *          says otherwise. Horizontal scrolling remains the fallback when even compressed panels do
 *          not fit. When disabled, only scrolling is used.
 * @param on True to enable panel compression
 * \endif
 *
 * \if CHINESE
 * @brief 启用或关闭面板压缩
 * @details 开启（默认）时，在 category 宽度内显示不下的面板会被替换为一个显示面板图标
 *          （见 SARibbonPanel::panelIcon）和名称的大按钮，点击按钮以弹出窗口显示面板内容。
 *          引擎只压缩「让 category 放得下所需的最少数量」的面板（单个面板节省的宽度不够时才会
 *          压多个）；同等数量下优先压缩更靠右的面板，除非用户通过压缩顺序另行指定。
 *          即使全部压缩仍放不下时，仍回退到原有的水平滚动策略。关闭时只使用滚动。
 * @param on 传入 true 开启面板压缩
 * \endif
 */
void SARibbonBar::setPanelCompressionEnabled(bool on)
{
    SA_D(d);
    if (d->mPanelCompressionEnabled == on) {
        return;
    }
    d->mPanelCompressionEnabled = on;
    if (d->mUpdateDepth > 0) {
        d->mPendingPanelCompressionChange = true;
        return;
    }
    iterateCategory([ on ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setPanelCompressionEnabled(on);
        }
        return true;
    });
    Q_EMIT panelCompressionEnabledChanged(on);
}

/**
 * \if ENGLISH
 * @brief Check whether panel compression is enabled
 * @return True if panels may be compressed into buttons when they do not fit
 * \endif
 *
 * \if CHINESE
 * @brief 检查面板压缩是否开启
 * @return 面板在宽度不足时允许压缩成按钮时返回 true
 * \endif
 */
bool SARibbonBar::isPanelCompressionEnabled() const
{
    return d_ptr->mPanelCompressionEnabled;
}

/**
 * \if ENGLISH
 * @brief Set panel tool button icon size
 * Large action is not affected by this size
 * @param smallSize Small icon size
 * @param largeSize Large icon size
 * \endif
 *
 * \if CHINESE
 * @brief 设置panel按钮的icon尺寸，large action不受此尺寸影响
 * @param smallSize 小图标尺寸
 * @param largeSize 大图标尺寸
 * \endif
 */
void SARibbonBar::setPanelToolButtonIconSize(const QSize& smallSize, const QSize& largeSize)
{
    d_ptr->mPanelSmallToolButtonSize = smallSize;
    d_ptr->mPanelLargeToolButtonSize = largeSize;
    // 同步当前被SARibbonBar管理的SARibbonCategory的PanelSpacing
    iterateCategory([ smallSize, largeSize ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setPanelToolButtonIconSize(smallSize, largeSize);
        }
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get panel tool button icon size
 * Large action is not affected by this size
 *
 * @note Panel buttons refer to the function buttons at the bottom right of the panel
 * @return Pair of small and large icon sizes
 * \endif
 *
 * \if CHINESE
 * @brief panel按钮的icon尺寸，large action不受此尺寸影响
 *
 * @note panel按钮是指panel右下角的功能按钮
 * @return 小图标和大图标尺寸的配对
 * \endif
 */
QPair< QSize, QSize > SARibbonBar::panelToolButtonIconSize() const
{
    return qMakePair(d_ptr->mPanelSmallToolButtonSize, d_ptr->mPanelLargeToolButtonSize);
}

/**
 * \if ENGLISH
 * @brief Set panel large icon size
 * @param largeSize Large icon size
 * \endif
 *
 * \if CHINESE
 * @brief 设置panel的大按钮图标尺寸
 * @param largeSize 大按钮图标尺寸
 * \endif
 */
void SARibbonBar::setPanelLargeIconSize(const QSize& largeSize)
{
    d_ptr->mPanelLargeToolButtonSize = largeSize;
    // 同步当前被SARibbonBar管理的SARibbonCategory的PanelSpacing
    iterateCategory([ largeSize ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setPanelLargeIconSize(largeSize);
        }
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get panel large icon size
 * @return Panel large icon size
 * \endif
 *
 * \if CHINESE
 * @brief panel的大按钮图标尺寸
 * @return panel的大按钮图标尺寸
 * \endif
 */
QSize SARibbonBar::panelLargeIconSize() const
{
    return d_ptr->mPanelLargeToolButtonSize;
}

/**
 * \if ENGLISH
 * @brief Set panel small icon size
 * @param smallSize Small icon size
 * \endif
 *
 * \if CHINESE
 * @brief 设置panel的小按钮图标尺寸
 * @param smallSize 小按钮图标尺寸
 * \endif
 */
void SARibbonBar::setPanelSmallIconSize(const QSize& smallSize)
{
    d_ptr->mPanelSmallToolButtonSize = smallSize;
    // 同步当前被SARibbonBar管理的SARibbonCategory的PanelSpacing
    iterateCategory([ smallSize ](SARibbonCategory* category) -> bool {
        if (category) {
            category->setPanelSmallIconSize(smallSize);
        }
        return true;
    });
}

/**
 * \if ENGLISH
 * @brief Get panel small icon size
 * @return Panel small icon size
 * \endif
 *
 * \if CHINESE
 * @brief panel的小按钮图标尺寸
 * @return panel的小按钮图标尺寸
 * \endif
 */
QSize SARibbonBar::panelSmallIconSize() const
{
    return d_ptr->mPanelSmallToolButtonSize;
}

/**
 * \if ENGLISH
 * @brief Get ribbon bar internal StackedWidget
 * All categories are placed in the StackedWidget
 * @return Ribbon stacked widget pointer
 * \endif
 *
 * \if CHINESE
 * @brief ribbonbar内部的StackedWidget
 * 所有的category都放置在StackedWidget中
 * @return  ribbon stacked widget指针
 * \endif
 */
SARibbonStackedWidget* SARibbonBar::ribbonStackedWidget()
{
    return d_ptr->mStackedContainerWidget;
}

/**
 * \if ENGLISH
 * @brief Set title visibility
 * @param on Whether to show the title
 * \endif
 *
 * \if CHINESE
 * @brief 设置是否显示标题
 * @param on 是否显示标题
 * \endif
 */
void SARibbonBar::setTitleVisible(bool on)
{
    d_ptr->mIsTitleVisible = on;
}

/**
 * \if ENGLISH
 * @brief Check if title is visible
 * @return True if title is visible
 * \endif
 *
 * \if CHINESE
 * @brief 判断标题是否显示
 * @return 标题是否显示
 * \endif
 */
bool SARibbonBar::isTitleVisible() const
{
    return d_ptr->mIsTitleVisible;
}

/**
 * \if ENGLISH
 * @brief Set window title background brush
 *
 * If no color is needed, set Qt::NoBrush
 * @param bk Background brush
 * \endif
 *
 * \if CHINESE
 * @brief 设置标题栏的背景颜色
 *
 * 如果不需要颜色，设置Qt::NoBrush
 * @param bk 背景颜色
 * \endif
 */
void SARibbonBar::setWindowTitleBackgroundBrush(const QBrush& bk)
{
    d_ptr->mTitleBackgroundBrush = bk;
}

/**
 * \if ENGLISH
 * @brief Get window title background brush
 *
 * When the color is Qt::NoBrush, it means no background color
 * @default Qt::NoBrush
 * @return Window title background brush
 * \endif
 *
 * \if CHINESE
 * @brief 标题栏的背景颜色
 *
 * 颜色为Qt::NoBrush时，代表没有背景颜色
 * @default Qt::NoBrush
 * @return 标题栏的背景颜色
 * \endif
 */
QBrush SARibbonBar::windowTitleBackgroundBrush() const
{
    return d_ptr->mTitleBackgroundBrush;
}

/**
 * \if ENGLISH
 * @brief Set context category color list
 *
 * When context categories are displayed, colors are taken from this list for label rendering
 * @param cls Context category color list
 * \endif
 *
 * \if CHINESE
 * @brief 设置上下文标签的颜色列表
 *
 * 上下文标签显示的时候，会从颜色列表中取颜色进行标签的渲染
 * @param cls 上下文标签颜色列表
 * \endif
 */
void SARibbonBar::setContextCategoryColorList(const QList< QColor >& cls)
{
    d_ptr->mContextCategoryColorList = cls;
    if (d_ptr->mContextCategoryColorList.isEmpty()) {
        d_ptr->mContextCategoryColorList = defaultContextCategoryColorList();
    }
    d_ptr->mContextCategoryColorListIndex = -1;
    // 这时需要对已经显示的contextCategoryData的颜色进行重新设置
    for (SARibbonContextCategory* c : sa_as_const(d_ptr->mContextCategoryList)) {
        c->setContextColor(d_ptr->getContextCategoryColor());
    }
}

/**
 * \if ENGLISH
 * @brief Get context category color list
 * @return Context category color list
 * \endif
 *
 * \if CHINESE
 * @brief 获取上下文标签的颜色列表
 * @return 上下文标签的颜色列表
 * \endif
 */
QList< QColor > SARibbonBar::contextCategoryColorList() const
{
    return d_ptr->mContextCategoryColorList;
}

/**
 * \if ENGLISH
 * @brief Set context category title text color
 * @param clr Context category title text color
 * \endif
 *
 * \if CHINESE
 * @brief 设置contextCategory 标题的颜色
 * @param clr contextCategory 标题的颜色
 * \endif
 */
void SARibbonBar::setContextCategoryTitleTextColor(const QColor& clr)
{
    d_ptr->mContextCategoryTitleTextColor = clr;
}

/**
 * \if ENGLISH
 * @brief Get context category title text color
 * @return Context category title text color
 * \endif
 *
 * \if CHINESE
 * @brief contextCategory 标题的颜色
 * @return contextCategory 标题的颜色
 * \endif
 */
QColor SARibbonBar::contextCategoryTitleTextColor() const
{
    return d_ptr->mContextCategoryTitleTextColor;
}

/**
 * \if ENGLISH
 * @brief Set context category color highlight function
 * Set a function pointer that takes the context category's set color as input
 * and outputs a highlight color, which is used to draw the highlighted parts of the context category,
 * such as the top horizontal line
 * @param fp Context category color highlight function
 * \endif
 *
 * \if CHINESE
 * @brief 设置一个函数指针，函数指针输入上下文标签设定的颜色，输出一个高亮颜色，高亮颜色用于绘制上下文标签的高亮部位，例如最顶部的横线
 * @param fp 上下文标签颜色高亮函数
 * \endif
 */
void SARibbonBar::setContextCategoryColorHighLight(FpContextCategoryHighlight fp)
{
    d_ptr->mFpContextHighlight = fp;
}

/**
 * \if ENGLISH
 * @brief Set ribbon alignment
 * @param al Ribbon alignment
 * \endif
 *
 * \if CHINESE
 * @brief 设置ribbon的对齐方式
 * @param al 对齐方式
 * \endif
 */
void SARibbonBar::setRibbonAlignment(SARibbonAlignment al)
{
    if (d_ptr->mRibbonAlignment != al) {
        d_ptr->mRibbonAlignment = al;
        synchronousCategoryData();
        updateRibbonGeometry();
    }
}

/**
 * \if ENGLISH
 * @brief Get ribbon alignment
 * @return Current ribbon alignment
 * \endif
 *
 * \if CHINESE
 * @brief ribbon的对齐方式
 * @return 当前的对齐方式
 * \endif
 */
SARibbonAlignment SARibbonBar::ribbonAlignment() const
{
    return d_ptr->mRibbonAlignment;
}

/**
 * \if ENGLISH
 * @brief Iterate through all categories in SARibbonBar and execute the function pointer bool(SARibbonCategory*)
 * @param fp Function pointer, returns false to stop iteration
 * @return Returns false if iteration was interrupted by a callback returning false
 * \endif
 *
 * \if CHINESE
 * @brief 此函数会遍历SARibbonBar下的所有Category，执行函数指针bool(SARibbonCategory*)
 * @param fp 函数指针返回false则停止迭代
 * @return 返回false代表没有迭代完所有的category，中途接收到回调函数的false返回而中断迭代
 * \endif
 */
bool SARibbonBar::iterateCategory(FpCategoryIterate fp) const
{
    SA_DC(d);
    // Iterate the stacked pages directly: categoryPages(true) would allocate a
    // fresh QList on every call (S6: no per-call container rebuild).
    const int count = d->mStackedContainerWidget->count();
    for (int i = 0; i < count; ++i) {
        SARibbonCategory* c = qobject_cast< SARibbonCategory* >(d->mStackedContainerWidget->widget(i));
        if (c && !fp(c)) {
            return false;
        }
    }
    return true;
}

/**
 * \if ENGLISH
 * @brief Iterate through all categories and panels in SARibbonBar and execute the function pointer bool(SARibbonPanel*)
 * @param fp Function pointer, returns false to stop iteration
 * @return Returns false if iteration was interrupted by a callback returning false
 * \endif
 *
 * \if CHINESE
 * @brief 此函数会遍历SARibbonBar下的所有Category,并迭代所有的panel，执行函数指针bool(SARibbonPanel*)
 * @param fp 函数指针返回false则停止迭代
 * @return 返回false代表没有迭代完所有的category，中途接收到回调函数的false返回而中断迭代
 * \endif
 */
bool SARibbonBar::iteratePanel(FpPanelIterate fp) const
{
    const QList< SARibbonCategory* > cs = categoryPages(true);
    for (SARibbonCategory* c : cs) {
        if (!c->iteratePanel(fp)) {
            return false;
        }
    }
    return true;
}

/**
 * \if ENGLISH
 * @brief Set corner widget visibility, for MDI windows, there will be TopLeftCorner and TopRightCorner widgets
 * @param on Whether to show the corner widget
 * @param c Corner position
 * \endif
 *
 * \if CHINESE
 * @brief 设置边角widget可见性，对于mdi窗口，会出现TopLeftCorner和TopRightCorner两个corner widget
 * @param on 是否可见
 * @param c 边角位置
 * \endif
 */
void SARibbonBar::setCornerWidgetVisible(bool on, Qt::Corner c)
{
    if (QWidget* w = cornerWidget(c)) {
        w->setVisible(on);
    }
}

/**
 * \if ENGLISH
 * @brief Set ApplicationButton vertical expansion, allowing it to occupy both title bar and tab bar height
 * @param on Whether to enable vertical expansion
 * \endif
 *
 * \if CHINESE
 * @brief 设置ApplicationButton垂直方向扩充，这样ApplicationButton能占用标题栏和tab栏两个栏的高度
 * @param on 是否启用垂直扩充
 * \endif
 */
void SARibbonBar::setApplicationButtonVerticalExpansion(bool on)
{
    SA_D(d);
    if (d->mApplicationButtonVerticalExpansion == on) {
        return;
    }
    d->mApplicationButtonVerticalExpansion = on;
    if (on && d->mTitleIconWidget) {
        // Remember the user's own visibility choice, then hide the icon while the
        // application button spans both rows.
        d->mTitleIconWasVisibleBeforeExpansion = d->mTitleIconWidget->isVisibleTo(this);
        d->mTitleIconWidget->setVisible(false);
    } else if (!on && d->mTitleIconWidget && d->mTitleIconWasVisibleBeforeExpansion) {
        d->mTitleIconWidget->setVisible(true);
    }
    d->doBarLayout();
}

/**
 * \if ENGLISH
 * @brief Check if ApplicationButton is vertically expanded
 *
 * Default is false
 * @return True if ApplicationButton is vertically expanded
 * \endif
 *
 * \if CHINESE
 * @brief applicationButton是否是在垂直方向扩充
 *
 * 默认为false
 * @return 是否在垂直方向扩充
 * \endif
 */
bool SARibbonBar::isApplicationButtonVerticalExpansion() const
{
    return d_ptr->mApplicationButtonVerticalExpansion;
}

/**
 * \if ENGLISH
 * @brief Iterate through all panels and get their actions
 * @return List of all actions in all panels
 * \endif
 *
 * \if CHINESE
 * @brief 此函数会遍历所有panel，并获取它下面的action
 * @return 所有panel下的action列表
 * \endif
 */
QList< QAction* > SARibbonBar::allActions() const
{
    QList< QAction* > res;
    auto fp = [ &res ](SARibbonPanel* panel) -> bool {
        res += panel->actions();
        return true;
    };
    iteratePanel(fp);
    return res;
}

/**
 * \if ENGLISH
 * @brief Check if currently using borderless frame instead of native border
 * @return True if using ribbon frame
 * \endif
 *
 * \if CHINESE
 * @brief 判断当前是否使用的是无边框，而不是native边框
 * @return 是否使用的是无边框
 * \endif
 */
bool SARibbonBar::isUseRibbonFrame() const
{
    return d_ptr->isUseRibbonFrame();
}

/**
 * \if ENGLISH
 * @brief SARibbonBar::eventFilter
 * @param obj Object being filtered
 * @param e Event being filtered
 * @return True if the event was handled
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonBar::eventFilter
 * @param obj 被过滤的对象
 * @param e 被过滤的事件
 * @return 如果事件被处理返回true
 * \endif
 */
bool SARibbonBar::eventFilter(QObject* obj, QEvent* e)
{
    if (obj) {
        // 调整多文档时在窗口模式下的按钮更新
        if ((obj == cornerWidget(Qt::TopLeftCorner)) || (obj == cornerWidget(Qt::TopRightCorner))) {
            /**
             * \if ENGLISH
             * Fix #123: Handle QEvent::WindowStateChange to refresh corner widget when MDI window is maximized or restored
             * \endif
             *
             * \if CHINESE
             * 修复 #123: 处理 QEvent::WindowStateChange 事件，确保MDI窗口最大化/还原时 corner widget 正确刷新
             * \endif
             */
            if (QEvent::WindowActivate == e->type()) {
                // 窗口激活是首帧关键路径，同步 relayout 避免首帧布局未结算导致的闪现
                d_ptr->relayout();
            } else if ((QEvent::UpdateLater == e->type()) || (QEvent::MouseButtonRelease == e->type())
                       || (QEvent::WindowStateChange == e->type())) {
                // 使用延迟定时器合并多次 relayout 请求，避免 MDI 场景下连续触发
                d_ptr->mRelayoutTimer.start(0);
            }
        } else if (obj == d_ptr->mStackedContainerWidget) {
            // 在stack 是popup模式时，点击的是stackedContainerWidget区域外的时候，如果是在ribbonTabBar上点击
            // 那么忽略掉这次点击，把点击下发到ribbonTabBar,这样可以避免stackedContainerWidget在点击ribbonTabBar后
            // 隐藏又显示，出现闪烁
            if ((QEvent::MouseButtonPress == e->type()) || (QEvent::MouseButtonDblClick == e->type())) {
                if (d_ptr->mStackedContainerWidget->isPopupMode()) {
                    QMouseEvent* mouseEvent = static_cast< QMouseEvent* >(e);
                    if (!d_ptr->mStackedContainerWidget->rect().contains(mouseEvent->pos())) {
                        QPoint golPos          = SA::compat::eventGlobalPos(mouseEvent);
                        QWidget* clickedWidget = QApplication::widgetAt(golPos);
                        if (clickedWidget == d_ptr->mRibbonTabBar) {
                            const QPoint targetPoint = clickedWidget->mapFromGlobal(golPos);
                            QMouseEvent* evPress     = new QMouseEvent(mouseEvent->type(),
                                                                   targetPoint,
                                                                   golPos,
                                                                   mouseEvent->button(),
                                                                   mouseEvent->buttons(),
                                                                   mouseEvent->modifiers());
                            QApplication::postEvent(clickedWidget, evPress);
                            return (true);
                        }
                    }
                }
            }
        }
    }
    return (QMenuBar::eventFilter(obj, e));
}

/**
 * \if ENGLISH
 * @brief Reset tabbar width according to conditions, mainly for WPS mode
 *
 * Calculate the minimum tabbar width based on the actual tab sizes to avoid tabbar occupying the entire top bar
 * This allows mouse events to reach the mainwindow for operations like dragging
 * @return Minimum tabbar width
 * \endif
 *
 * \if CHINESE
 * @brief 根据情况重置tabbar的宽度，主要针对wps模式
 *
 * 为了把tabbar没有tab的部分不占用，这里的宽度需要根据tab的size来进行设置，让tabbar的长度刚刚好，这样能让出
 * mainwindow的空间，接受鼠标事件，从而实现拖动等操作，否则tabbar占用整个顶栏，鼠标无法点击到mainwindow
 * @return 最小tabbar宽度
 * \endif
 */
int SARibbonBar::calcMinTabBarWidth() const
{
    // 20200831
    // tabBarWidth的宽度原来为endX - x;，现需要根据实际进行调整
    // 为了把tabbar没有tab的部分不占用，这里的宽度需要根据tab的size来进行设置，让tabbar的长度刚刚好，这样能让出
    // mainwindow的空间，接受鼠标事件，从而实现拖动等操作，否则tabbar占用整个顶栏，鼠标无法点击到mainwindow
    // 计算tab所占用的宽度
    const QMargins& mg = d_ptr->mRibbonTabBar->tabMargin();
    return d_ptr->mRibbonTabBar->sizeHint().width() + (mg.left() + mg.right());
}

/**
 * \if ENGLISH
 * @brief Height in normal mode
 *
 * SARibbonBar::height and mainBarHeight may not be equal, this happens in RibbonState::MinimumRibbonMode
 * @return Height
 * \endif
 *
 * \if CHINESE
 * @brief 正常模式下的高度
 *
 * 有可能SARibbonBar::height和mainBarHeight不相等，这种情况发生在RibbonState::MinimumRibbonMode状态下
 * @return 高度
 * \endif
 */
int SARibbonBar::normalModeMainBarHeight() const
{
    return d_ptr->normalModeMainBarHeight();
}

/**
 * \if ENGLISH
 * @brief Height in minimum mode
 * @return Height
 * \endif
 *
 * \if CHINESE
 * @brief 最小模式下的高度
 * @return 高度
 * \endif
 */
int SARibbonBar::minimumModeMainBarHeight() const
{
    return d_ptr->minimumModeMainBarHeight();
}

/**
 * \if ENGLISH
 * @brief Update all category titles corresponding to tab names
 *
 * This function matches all category names with tabs and resets tab names if they don't match
 * @endif
 *
 * \if CHINESE
 * @brief 更新所有的category title对应的tab名
 *
 * 此函数会对所有的category的名字和tab进行匹配，如果匹配不上会重新设置tab名
 * \endif
 */
void SARibbonBar::updateCategoryTitleToTabName()
{
    SARibbonTabBar* tab = d_ptr->mRibbonTabBar;
    for (int i = 0; i < tab->count(); ++i) {
        // 鉴于tab不会很多，不考虑效率问题
        SARibbonCategory* category = d_ptr->categoryFromTab(i);
        if (category && category->categoryName() != tab->tabText(i)) {
            tab->setTabText(i, category->categoryName());
        }
    }
    update();  ///< 使用 update() 而非 repaint()，让 Qt 合并重绘请求
}

/**
 * \if ENGLISH
 * @brief Set system button group size
 * @param s System button group size
 * \endif
 *
 * \if CHINESE
 * @brief 告知WindowButtonGroup的尺寸
 * @param s 系统按钮组尺寸
 * \endif
 */

/**
 * @brief 更新标题栏的区域位置
 */
// void SARibbonBar::updateTitleRect()
// {
// 	if (!d_ptr->isUseRibbonFrame()) {
// 		d_ptr->mTitleRect = QRect();
// 	}
// 	SARibbonQuickAccessBar* quickAccessBar = d_ptr->mQuickAccessBar.data();
// 	SARibbonTabBar* ribbonTabBar           = d_ptr->mRibbonTabBar.data();
// 	const QMargins border                  = contentsMargins();
// 	const int validTitleBarHeight          = titleBarHeight();
// 	// 计算标题栏区域
// 	if (isCompactStyle()) {
// 		// 两行紧凑模式
// 		int titleStart = ribbonTabBar->geometry().right();
// 		int titleWidth = quickAccessBar->x() - titleStart;
// 		if (titleWidth > 10) {
// 			d_ptr->mTitleRect = QRect(titleStart, border.top(), titleWidth, validTitleBarHeight);
// 		} else {
// 			d_ptr->mTitleRect = QRect();
// 		}
// 	} else {
// 		// 三行宽松模式
// 		const QList< _SAContextCategoryManagerData >& contextCategoryDataList = d_ptr->mCurrentShowingContextCategory;
// 		// 记录当前上下文标签的最右和最左端
// 		int contextRegionLeft  = width();
// 		int contextRegionRight = -1;
// 		for (const _SAContextCategoryManagerData& contextData : contextCategoryDataList) {
// 			QRect contextTitleRect = d_ptr->calcContextCategoryTitleRect(contextData);
// 			// 更新上下文标签的范围，用于控制标题栏的显示
// 			if (contextTitleRect.left() < contextRegionLeft) {
// 				contextRegionLeft = contextTitleRect.left();
// 			}
// 			if (contextTitleRect.right() > contextRegionRight) {
// 				contextRegionRight = contextTitleRect.right();
// 			}
// 		}
// 		int x1 = border.left();
// 		if (d_ptr->mQuickAccessBar) {
// 			x1 = d_ptr->mQuickAccessBar->geometry().right();
// 			x1 += 1;
// 		}
// 		int x2 = width() - d_ptr->mSystemButtonSize.width() - border.right();
// 		if (contextRegionRight < 0) {
// 			//!说明没有上下文标签，contextRegionRight就是默认值-1

// 			d_ptr->mTitleRect = QRect(QPoint(x1, border.top()), QPoint(x2, validTitleBarHeight + border.top()));
// 		} else {
// 			//! 说明有上下文标签，上下文标签会把标题区域切分为两部分，这时候要找出一个更大的标题区域显示标题
// 			int leftwidth  = contextRegionLeft - x1;   // 计算出上下文标签左边标题栏的宽度
// 			int rightwidth = x2 - contextRegionRight;  // 计算出上下文标签右边标题栏的宽度
// 			if (rightwidth > leftwidth) {
// 				// 说明右边的区域大一点，标题显示在右，显示在右边需要减去windowbutton宽度
// 				d_ptr->mTitleRect =
// 					QRect(QPoint(contextRegionRight, border.top()), QPoint(x2, validTitleBarHeight + border.top()));
// 			} else {
// 				// 说明左边的大一点
// 				d_ptr->mTitleRect =
// 					QRect(QPoint(x1, border.top()), QPoint(contextRegionLeft, validTitleBarHeight + border.top()));
// 			}
// 		}
// 	}
// }

/**
 * \if ENGLISH
 * @brief Set main window styles
 * @param s Main window styles
 * \endif
 *
 * \if CHINESE
 * @brief SARibbonBar::setMainWindowStyles
 * @param s 主窗口样式
 * \endif
 */
void SARibbonBar::setMainWindowStyles(SARibbonMainWindowStyles s)
{
    d_ptr->mMainWindowStyle = s;
}

void SARibbonBar::paintEvent(QPaintEvent* e)
{
    // 裁剪绘制区域：仅重绘 QPaintEvent::rect() 指定的范围
    const QRect paintRect = e->rect();
    if (isLooseStyle()) {
        paintInLooseStyle(paintRect);
    } else {
        paintInCompactStyle(paintRect);
    }
#if SARIBBONBAR_DEBUG_PRINT
    QPainter p(this);
    if (d_ptr->mQuickAccessBar) {
        SARIBBONBAR_HELP_DRAW_RECT(p, d_ptr->mQuickAccessBar->geometry());
    }
    if (d_ptr->mRibbonTabBar) {
        SARIBBONBAR_HELP_DRAW_RECT(p, d_ptr->mRibbonTabBar->geometry());
    }
    if (d_ptr->mStackedContainerWidget) {
        SARIBBONBAR_HELP_DRAW_RECT(p, d_ptr->mStackedContainerWidget->geometry());
    }
    if (d_ptr->mAccessoryBar) {
        SARIBBONBAR_HELP_DRAW_RECT(p, d_ptr->mAccessoryBar->geometry());
    }
#endif
}

void SARibbonBar::paintInLooseStyle(const QRect& paintRect)
{
    QPainter p(this);

    //! 1.绘制tabbar下的基线，这个函数仅仅对office2013主题有用，大部分主题都不绘制基线
    // 仅当重绘区域与 tabbar 底部线相交时才绘制
    if (d_ptr->mRibbonTabBar) {
        const int lineY          = d_ptr->mRibbonTabBar->geometry().bottom();
        const QMargins border    = contentsMargins();
        const QRect lineRegion(border.left(), lineY, width() - border.left() - border.right(), 1);
        if (paintRect.intersects(lineRegion)) {
            paintTabbarBaseLine(p);
        }
    }

    //! 2.显示上下文标签
    const QList< _SAContextCategoryManagerData >& contextCategoryDataList = d_ptr->mCurrentShowingContextCategory;
    for (const _SAContextCategoryManagerData& contextData : contextCategoryDataList) {
        QRect contextTitleRect = d_ptr->calcContextCategoryTitleRect(contextData);
        if (!contextData.tabPageIndex.isEmpty() && paintRect.intersects(contextTitleRect)) {
            // 绘制
            paintContextCategoryTab(p,
                                    contextData.contextCategory->contextTitle(),
                                    contextTitleRect,
                                    contextData.contextCategory->contextColor());
        }
    }

    //! 3.显示标题等
    if (d_ptr->isUseRibbonFrame()) {
        QWidget* parWindow = parentWidget();
        if (parWindow && isTitleVisible()) {
            QRect titleRect = getWindowTitleRect();
            if (paintRect.intersects(titleRect)) {
                paintWindowTitle(p, toDisplayTitleText(parWindow->windowTitle()), titleRect);
            }
        }
    }
}

void SARibbonBar::paintInCompactStyle(const QRect& paintRect)
{
    QPainter p(this);

    //! 1.绘制tabbar下的基线，这个函数仅仅对office2013主题有用，大部分主题都不绘制基线
    // 仅当重绘区域与 tabbar 底部线相交时才绘制
    if (d_ptr->mRibbonTabBar) {
        const int lineY          = d_ptr->mRibbonTabBar->geometry().bottom();
        const QMargins border    = contentsMargins();
        const QRect lineRegion(border.left(), lineY, width() - border.left() - border.right(), 1);
        if (paintRect.intersects(lineRegion)) {
            paintTabbarBaseLine(p);
        }
    }

    //! 显示上下文标签

    const QList< _SAContextCategoryManagerData >& contextCategoryDataList = d_ptr->mCurrentShowingContextCategory;
    for (const _SAContextCategoryManagerData& contextData : contextCategoryDataList) {
        QRect contextTitleRect = d_ptr->calcContextCategoryTitleRect(contextData);
        if (!contextData.tabPageIndex.isEmpty() && paintRect.intersects(contextTitleRect)) {
            // 绘制
            paintContextCategoryTab(p,
                                    contextData.contextCategory->contextTitle(),
                                    contextTitleRect,
                                    contextData.contextCategory->contextColor());
        }
    }

    //! 显示标题等
    if (d_ptr->isUseRibbonFrame()) {
        QWidget* parWindow = parentWidget();
        if (parWindow && isTitleVisible()) {
            QRect titleRect = getWindowTitleRect();
            if (paintRect.intersects(titleRect)) {
                paintWindowTitle(p, toDisplayTitleText(parWindow->windowTitle()), titleRect);
            }
        }
    }
}

// void SARibbonBar::resizeStackedContainerWidget()
// {
// 	QMargins border                   = contentsMargins();
// 	const QRect& ribbonTabBarGeometry = d_ptr->mRibbonTabBar->geometry();

// 	int x = border.left();
// 	int y = ribbonTabBarGeometry.bottom() + 1;
// 	int w = width() - border.left() - border.right();
// 	int h = d_ptr->categoryHeight();
// 	if (d_ptr->mStackedContainerWidget->isPopupMode()) {
// 		// 弹出模式时，位置为全局位置
// 		QPoint absPosition = mapToGlobal(QPoint(x, y));
// 		x                  = absPosition.x();
// 		y                  = absPosition.y();
// 	}
// 	d_ptr->mStackedContainerWidget->setFixedSize(QSize(w, h));
// 	d_ptr->mStackedContainerWidget->setGeometry(x, y, w, h);
// }

/**
 * \if ENGLISH
 * @brief Refresh all ContextCategoryManagerData, called when a single Category is deleted
 * \endif
 *
 * \if CHINESE
 * @brief 刷新所有ContextCategoryManagerData，这个在单独一个Category删除时调用
 * \endif
 */
void SARibbonBar::updateContextCategoryManagerData()
{
    for (_SAContextCategoryManagerData& cd : d_ptr->mCurrentShowingContextCategory) {
        cd.tabPageIndex.clear();
        for (int i = 0; i < cd.contextCategory->categoryCount(); ++i) {
            SARibbonCategory* category = cd.contextCategory->categoryPage(i);
            int foundIndex             = d_ptr->tabIndexForCategory(category);
            cd.tabPageIndex.append(foundIndex);
        }
    }
}

/**
 * \if ENGLISH
 * @brief Draw context category tab background
 * @param painter QPainter for drawing
 * @param title Context category title
 * @param contextRect Context category drawing area
 * @param color Context category color
 * \endif
 *
 * \if CHINESE
 * @brief 绘制上下文标签的背景
 * @param painter 绘图QPainter
 * @param title 上下文标签的title
 * @param contextRect 上下文标签的绘制区域
 * @param color 上下文标签赋予的颜色
 * \endif
 */
void SARibbonBar::paintContextCategoryTab(QPainter& painter, const QString& title, const QRect& contextRect, const QColor& color)
{
    // 绘制上下文标签
    // 首先有5像素的实体粗线位于顶部
    painter.save();
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRect(contextRect);
    const int contextLineWidth = 5;
    // 绘制很线
    QColor highlightColor = color;
    if (d_ptr->mFpContextHighlight) {
        highlightColor = d_ptr->mFpContextHighlight(color);
    }
    painter.fillRect(QRect(contextRect.x(), contextRect.y(), contextRect.width(), contextLineWidth), highlightColor);

    // 只有在office模式下才需要绘制标题
    if (isLooseStyle()) {
        if (!title.isEmpty()) {
            QRect textRect = QRect(contextRect.x(),
                                   contextRect.y() + contextLineWidth,
                                   contextRect.width(),
                                   contextRect.height() - contextLineWidth - d_ptr->mRibbonTabBar->height());
            painter.setPen(contextCategoryTitleTextColor());
            QFontMetrics fontMetrics(painter.font());
            painter.drawText(textRect, Qt::AlignCenter, fontMetrics.elidedText(title, Qt::ElideRight, textRect.width()));
        }
    }
    painter.restore();
}

/**
 * \if ENGLISH
 * @brief Override moveEvent to adjust stackedContainerWidget position in popup mode when moving
 * @param event Move event
 * \endif
 *
 * \if CHINESE
 * @brief 重写moveevent是为了在移动时调整isPopupMode状态下的stackedContainerWidget位置
 * @param event 移动事件
 * \endif
 */
void SARibbonBar::moveEvent(QMoveEvent* e)
{
    if (d_ptr->mStackedContainerWidget) {
        if (d_ptr->mStackedContainerWidget->isPopupMode()) {
            // 弹出模式时，窗口发生了移动，同步调整StackedContainerWidget的位置
            d_ptr->layoutStackedContainerWidget();
        }
    }
    QMenuBar::moveEvent(e);
}

/**
 * \if ENGLISH
 * @brief Track font changes and other events
 * @param event Event
 * \endif
 *
 * \if CHINESE
 * @brief 跟踪字体改变
 * @param event 事件
 * \endif
 */
void SARibbonBar::changeEvent(QEvent* e)
{
    if (nullptr == e) {
        return;
    }
    switch (e->type()) {
    case QEvent::FontChange: {
        // 先调用父类，让 Qt 字体继承机制自动传播到无显式字体的子控件，
        // 不再使用 findChildren + setFont 全量遍历（会破坏 Qt 字体继承机制）
        QMenuBar::changeEvent(e);
        // 字体改变总体布局调整
        d_ptr->resetSize();
        // 字体变化可能只改变行高而不改变取整后的总高度，此时也必须让布局重新执行，
        // 否则 category/panel 会保留旧字体的几何（panel 可能高于可见区，导致大按钮按
        // 旧高度判断换行而溢出，尤其出现在 225% 等非整数 DPI 缩放的主流流程中）
        d_ptr->doBarLayout();
        // category/panel的布局同样需要重排，确保panel几何与新字号一致
        iterateCategory([](SARibbonCategory* c) -> bool {
            if (QLayout* cly = c->layout()) {
                cly->invalidate();
            }
            return true;
        });
        return; // 已调用父类处理，不再走末尾的 QMenuBar::changeEvent(e)
    }
    case QEvent::StyleChange: {
        updateRibbonGeometry();
    } break;
    case QEvent::LayoutDirectionChange: {
        // 布局方向改变（如 LTR→RTL），触发完整 Ribbon 几何更新
        updateRibbonGeometry();
    } break;
    case QEvent::ParentChange: {
        //! 这种是针对先 new 一个对象，再设置到 MainWindow 的情况，例如
        //! SARibbonBar* ribbon = new SARibbonBar();
        //! mainwinodw->setRibbonBar(ribbon);
        //!
        //! 这种方式，构造的时候由于没有设置父窗口，因此，如果在构造函数绑定信号槽就有可能绑定不上（parent 为空）
        //! 所以在事件里绑定
        d_ptr->initNewParent(parentWidget());
    } break;
    default:
        break;
    }
    QMenuBar::changeEvent(e);
}

/**
 * \if ENGLISH
 * @brief Draw baseline under tabbar, this method is only needed in office2013 mode
 * @param painter QPainter for drawing
 * \endif
 *
 * \if CHINESE
 * @brief 绘制tabbar下的基准线，这个方法仅仅在office2013模式下需要
 * @param painter 绘图QPainter
 * \endif
 */
void SARibbonBar::paintTabbarBaseLine(QPainter& painter)
{
    if (!d_ptr->mTabBarBaseLineColor.isValid()) {
        return;
    }
    painter.save();
    // 在tabbar下绘制一条线
    const int lineY = d_ptr->mRibbonTabBar->geometry().bottom();
    QPen pen(d_ptr->mTabBarBaseLineColor);
    QMargins border = contentsMargins();

    pen.setWidth(1);
    pen.setStyle(Qt::SolidLine);
    painter.setPen(pen);
    painter.drawLine(QPoint(border.left(), lineY), QPoint(width() - border.right() - 1, lineY));
    painter.restore();
}

/**
 * \if ENGLISH
 * @brief Draw title bar
 * @param painter QPainter for drawing
 * @param title Title text
 * @param titleRegion Title display region
 * \endif
 *
 * \if CHINESE
 * @brief 绘制标题栏
 * @param painter 绘图QPainter
 * @param title 标题
 * @param titleRegion 标题显示区域
 * \endif
 */
void SARibbonBar::paintWindowTitle(QPainter& painter, const QString& title, const QRect& titleRegion)
{
    // 如果标题不显示直接跳出
    if (!isTitleVisible()) {
        return;
    }
    painter.save();
    // 先绘制背景
    if (d_ptr->mTitleBackgroundBrush != Qt::NoBrush) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(d_ptr->mTitleBackgroundBrush);
        painter.drawRect(titleRegion);
    }
    // 再绘制文本
    if (d_ptr->mTitleTextColor.isValid()) {
        painter.setPen(d_ptr->mTitleTextColor);
    } else {
        painter.setPen(palette().color(QPalette::WindowText));
    }

    painter.drawText(titleRegion, d_ptr->mTitleAlignment, title);
    painter.restore();
}
