#ifndef SARIBBONBARREGION_H
#define SARIBBONBARREGION_H
#include <SARibbonCore/SARibbonCoreGlobal.h>
#include <QMargins>
#include <QRect>
#include <QSize>
#include <QVector>
#include <Qt>

namespace SARibbon
{
namespace Core
{

/**
 * \if ENGLISH
 * @brief The four places on a ribbon bar where controls can be attached
 * @details The bar has up to two rows: the title row (top) and the tab row
 * (bottom). In compact style both rows merge into one. Each row has a leading
 * and a trailing end.
 * \endif
 *
 * \if CHINESE
 * @brief Ribbon bar 上可以挂控件的四个区域
 * @details bar 最多有两行：标题行（上）与标签行（下）。紧凑样式下两行合并为一行。
 * 每行有起始端与终止端。
 * \endif
 */
enum class SARibbonBarRegion
{
    TitleRowLeading,   ///< Title row leading end (right end in right-to-left layouts)
    TitleRowTrailing,  ///< Title row trailing end (left end in right-to-left layouts)
    TabRowLeading,     ///< Tab row leading end
    TabRowTrailing     ///< Tab row trailing end
};

/**
 * \if ENGLISH
 * @brief Width policy of the tab bar inside its row
 * \endif
 *
 * \if CHINESE
 * @brief 标签栏在其行内的宽度策略
 * \endif
 */
enum class SARibbonBarTabBarScalePolicy
{
    Fill,       ///< Take all remaining width in the row (default)
    FitContent  ///< Shrink to the tab content's minimum width
};

/**
 * \if ENGLISH
 * @brief Pure geometry solver for the four ribbon bar regions (plan 08 S1)
 * @details Inputs are widget metrics pre-collected by the caller; this class
 * never touches a QWidget and never includes QAction. The solver lays the
 * leading regions from the leading edge, the trailing regions from the
 * trailing edge (so the last entry stays flush with the border), and gives
 * the remaining middle band to the tab bar. Both front ends (widgets and QML)
 * call solve() so the placement rules exist exactly once.
 * \endif
 *
 * \if CHINESE
 * @brief 四个 ribbon bar 区域的纯几何求解器（计划 08 S1）
 * @details 输入全部由调用方预先采集，本类不接触任何 QWidget，也不 include QAction。
 * 起始端区域从起始边顺序摆放，终止端区域从终止边反向摆放（保证最后一个条目贴边），
 * 中间剩余带宽交给标签栏。widgets 与 QML 两个前端都调用 solve()，摆放规则只有一份。
 * @note titleTextRect 由已算好的条目矩形直接求空白带；宽松样式下上下文标签
 * 对标题区的挤压仍由 widgets 侧调用 SARibbonBarGeometryEngine::layoutTitleRect 精修——
 * 上下文标签矩形不在 5.3 节的冻结输入里。
 * \endif
 */
class SA_RIBBON_CORE_EXPORT SARibbonBarRegionLayoutEngine
{
public:
    /// One widget entry to place; only the width participates in placement
    struct Item
    {
        QSize size;
        int rowSpan { 1 };  ///< Number of rows occupied; only a vertically expanded application button is 2
    };

    struct Input
    {
        QRect barRect;                  ///< Whole ribbon bar rectangle
        QMargins border;                ///< Contents margins
        bool tabsOnTitleRow { false };  ///< Compact style: tab row merged into the title row
        bool rightToLeft { false };     ///< Right-to-left layout
        int titleRowHeight { 0 };
        int tabRowHeight { 0 };
        int spacing { 0 };         ///< Horizontal gap between adjacent controls
        int verticalInset { 1 };   ///< Pixels a control is inset from the top and bottom of its row

        QVector< Item > items[ 4 ];  ///< Index = SARibbonBarRegion enum value, order = visual order

        bool tabBarVisible { true };
        int tabBarMinimumWidth { 0 };  ///< Minimum width of the tab bar (used as-is by FitContent)
        SARibbonBarTabBarScalePolicy tabBarScale { SARibbonBarTabBarScalePolicy::Fill };
        Qt::Alignment tabBarAlignment { Qt::AlignLeft };
    };

    struct Output
    {
        QVector< QRect > itemRects[ 4 ];  ///< Same index/order as Input::items
        QRect tabBarRect;
        QRect titleTextRect;  ///< Free area available to the window title
        int minimumWidth { 0 };  ///< Minimum bar width, every entry accounted for
    };

    static Output solve(const Input& input);
};

}
}

#endif  // SARIBBONBARREGION_H
